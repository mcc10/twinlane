#include "Editor.h"
using namespace tl; using juce::String; using juce::PopupMenu; using juce::Rectangle; using juce::Colour;

RecorderView::RecorderView (Processor& q, PadsView& v) : p (q), pads (v)
{
    for (auto* b : { &to, &from, &start, &length, &rec, &play, &keepB, &again, &nextB, &trimB, &done }) addAndMakeVisible (b); nextPad = settings().getBoolValue ("recNext", true); trim = settings().getBoolValue ("recTrim", true); how = juce::jlimit (0, 2, settings().getIntValue ("recHow")); bars = settings().getIntValue ("recBars");
    auto pick = [this] (Btn& b, juce::StringArray names, std::function<int()> now, std::function<void (int)> set) { b.onClick = [this, &b, names, now, set] { PopupMenu m; for (int i = 0; i < names.size(); ++i) if (names[i].isNotEmpty()) m.addItem (names[i], true, now() == i, [this, set, i] { set (i); refresh(); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (b)); }; };
    to.onClick = [this] { PopupMenu m; if (isRack()) m.addItem ("The selected pad", true, target == thisPad, [this] { target = thisPad; refresh(); }), m.addItem ("The selected pad, as one more layer", true, target == padLayer, [this] { target = padLayer; refresh(); }); else m.addItem ("This slot, replacing what is in it", true, target == thisSlot, [this] { target = thisSlot; refresh(); }); m.addItem ("A new slot", true, target == newSlot, [this] { target = newSlot; refresh(); }); m.addItem ("The selected track's twinlane", true, target == lane, [this] { target = lane; refresh(); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (to)); };
    pick (from, { "Input, stereo (1+2)", "Input 1 only", "Input 2 only", "Twinlane's own sound" }, [this] { return p.engine.captureSource == Engine::fromOutput ? 3 : p.inputMode.load(); }, [this] (int i) { p.engine.captureSource = i == 3 ? Engine::fromOutput : Engine::fromInput; if (i < 3) { p.inputMode = i; settings().setValue ("inputMode", i); } });
    pick (start, { "Start at once", "Start when it hears a sound", "Count in one bar first" }, [this] { return how; }, [this] (int i) { how = i; settings().setValue ("recHow", i); });
    length.onClick = [this] { PopupMenu m; for (int n : { 0, 1, 2, 4, 8 }) m.addItem (n == 0 ? String ("Until I press Stop") : "Stop after " + String (n) + (n == 1 ? " bar" : " bars"), true, bars == n, [this, n] { bars = n; settings().setValue ("recBars", n); refresh(); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (length)); };
    rec.onClick = [this] { toggle(); }; again.onClick = [this] { p.engine.audition (nullptr); p.rec.take = nullptr; toggle(); }; keepB.onClick = [this] { keep(); }; play.onClick = [this] { if (p.engine.auditioning) p.engine.audition (nullptr); else if (p.rec.take) p.engine.audition (p.rec.take); };
    nextB.onClick = [this] { nextPad = ! nextPad; settings().setValue ("recNext", nextPad); refresh(); }; trimB.onClick = [this] { trim = ! trim; settings().setValue ("recTrim", trim); refresh(); }; trimB.setTooltip ("Moves the start point past the silence. Nothing is cut away, so you can move it back"); done.onClick = [this] { p.engine.audition (nullptr); if (onClose) onClose(); };
}
bool RecorderView::isRack() const { const auto& v = p.song().instruments; return p.ui.inst < (int) v.size() && v[(size_t) p.ui.inst] && v[(size_t) p.ui.inst]->rack; }
void RecorderView::opened() { const auto& v = p.song().instruments; target = isRack() ? thisPad : p.ui.inst < (int) v.size() && v[(size_t) p.ui.inst] ? newSlot : thisSlot; refresh(); }
String RecorderView::where() const
{
    const auto& v = p.song().instruments; if ((target == thisPad || target == padLayer) && isRack()) { const auto& x = v[(size_t) p.ui.inst]->rack->pads[(size_t) pads.sel]; return (target == padLayer ? "a new layer on pad " : "pad ") + String::charToString ((juce::juce_wchar) ('A' + pads.sel / 16)) + String (pads.sel % 16 + 1) + (x.name.isNotEmpty() ? "  (" + x.name + ")" : String()); }
    if (target == lane) return "twinlane of track " + String (p.song().posOf (p.ui.track) + 1) + "  " + p.song().tracks[(size_t) p.ui.track].name; if (target == newSlot) { const int k = p.emptySlot (-1); return k < 0 ? String ("nowhere: every slot is full") : "new slot " + String::toHexString (k).paddedLeft ('0', 2).toUpperCase(); } return "slot " + String::toHexString (p.ui.inst).paddedLeft ('0', 2).toUpperCase() + (p.ui.inst < (int) v.size() && v[(size_t) p.ui.inst] ? "  (replaces " + v[(size_t) p.ui.inst]->name + ")" : String());
}
void RecorderView::toggle()
{
    if (p.rec.state != Processor::recIdle) { p.toggleSampleRecord(); return; } if (const auto why = p.inputProblem(); why.isNotEmpty() && p.engine.captureSource == Engine::fromInput) { juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Nothing to record from", why); return; } if (target == newSlot && p.emptySlot (-1) < 0) return; p.recordTake (target == lane, how, bars); refresh();
}
void RecorderView::keep()
{
    const auto t = p.rec.take; if (! t) return; p.engine.audition (nullptr); double begin = 0; if (trim && bars == 0) { const int n = t->length(); int i = 0; for (; i < n; ++i) { float m = 0; for (int c = 0; c < t->audio.getNumChannels(); ++c) m = std::max (m, std::abs (t->audio.getSample (c, i))); if (m > 0.012f) break; } i -= (int) (t->rate * 0.004); if (i > 0 && i < n - 64) begin = (double) i / n; }
    if ((target == thisPad || target == padLayer) && isRack())
    {
        const int pad = pads.sel; if (target == padLayer) { if (p.song().instruments[(size_t) p.ui.inst]->rack->pads[(size_t) pad].more.size() >= 3) { juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "This pad is full", "A pad holds four samples. Choose another pad, or remove a layer."); return; } }
        p.edit ([&] (Song& s) { auto& in = s.instruments[(size_t) p.ui.inst]; auto n = std::make_shared<Instrument> (*in); auto r = std::make_shared<Rack> (*n->rack); auto& x = r->pads[(size_t) pad]; if (target == padLayer && x.sample) { x.more.push_back ({ t, t->name }); n->rack = r; in = n; return; } x.sample = t; x.name = t->name; x.start = begin; x.end = 1; if (x.plays == padSynth) x.plays = padBoth; n->rack = r; in = n; }); if (target == thisPad && nextPad && pad + 1 < kPads) { pads.sel = pad + 1; pads.showSelected(); }
    }
    else { const int k = target == thisSlot && ! isRack() ? p.ui.inst : p.emptySlot (-1); if (k < 0) return; p.edit ([&] (Song& s) { if (k >= (int) s.instruments.size()) s.instruments.resize ((size_t) k + 1); auto n = std::make_shared<Instrument> (*makeInstrument (t)); n->start = begin; s.instruments[(size_t) k] = n; }); p.selectInstrument (k); }
    p.rec.take = nullptr; refresh();
}
void RecorderView::refresh()
{
    if (isRack() ? target == thisSlot : target == thisPad || target == padLayer) target = isRack() ? thisPad : thisSlot; const bool busy = p.rec.state != Processor::recIdle, have = p.rec.take != nullptr; to.setButtonText ("Change..."); const int src = p.engine.captureSource == Engine::fromOutput ? 3 : p.inputMode.load(); from.setButtonText (juce::StringArray { "Input 1+2", "Input 1", "Input 2", "Twinlane's sound" }[src]);
    start.setButtonText (juce::StringArray { "Start at once", "Start on sound", "Count in a bar" }[how]); length.setButtonText (bars == 0 ? String ("Until Stop") : String (bars) + (bars == 1 ? " bar" : " bars")); rec.setButtonText (busy ? "Stop" : "Record"); rec.setToggleState (true, juce::dontSendNotification); play.setEnabled (have && ! busy); keepB.setEnabled (have && ! busy); keepB.setToggleState (have && ! busy, juce::dontSendNotification); again.setEnabled (have && ! busy); for (auto* b : { &to, &from, &start, &length, &done }) b->setEnabled (! busy);
    nextB.setVisible (target == thisPad); nextB.setToggleState (nextPad, juce::dontSendNotification); trimB.setToggleState (trim, juce::dontSendNotification); trimB.setEnabled (bars == 0); repaint();
}
void RecorderView::tick() { const int now = p.rec.state * 2 + (p.rec.take != nullptr); if (now != seen) { seen = now; refresh(); } meter = std::max (meter * 0.85f, p.engine.captureSource == Engine::fromOutput ? p.engine.masterLevel.load() : p.engine.inputLevel.load()); play.setButtonText (p.engine.auditioning && p.rec.take ? "Stop" : "Play"); repaint (bar); if (p.rec.state != Processor::recIdle) { repaint (wave); repaint (title); } }
void RecorderView::resized()
{
    auto r = getLocalBounds().reduced (2, 0); auto t = r.removeFromTop (30); done.setBounds (t.removeFromRight (56)); t.removeFromRight (4); to.setBounds (t.removeFromRight (80)); title = t; r.removeFromTop (6); auto row = [&] (std::initializer_list<Btn*> bs, int h) { auto q = r.removeFromTop (h); const int n = (int) bs.size(), w = (q.getWidth() - 4 * (n - 1)) / n; for (auto* b : bs) { b->setBounds (q.removeFromLeft (w)); q.removeFromLeft (4); } r.removeFromTop (6); };
    row ({ &from, &start, &length }, 27); bar = r.removeFromTop (18); r.removeFromTop (6); auto foot = r.removeFromBottom (27 + 6 + 40); wave = r.withTrimmedBottom (8); r = foot; row ({ &rec, &play, &keepB, &again }, 40); row ({ &nextB, &trimB }, 27);
}
void RecorderView::paint (juce::Graphics& g)
{
    g.fillAll (col::panel); const bool busy = p.rec.state != Processor::recIdle; g.setColour (busy ? col::rec : col::text); g.setFont (sans (16, true)); g.drawFittedText ((busy ? "Recording to " : p.rec.take ? "Keep it in " : "Record to ") + where(), title, juce::Justification::centredLeft, 1, 0.75f);
    g.setColour (col::bg); g.fillRect (bar); { const float db = juce::Decibels::gainToDecibels (meter, -60.0f), w = juce::jlimit (0.0f, 1.0f, (db + 60) / 60); g.setColour (meter > 0.98f ? col::rec : db > -6 ? Colour (0xffe0b040) : Colour (0xff62d272)); g.fillRect (bar.toFloat().withWidth ((float) bar.getWidth() * w)); g.setColour (juce::Colours::white); g.setFont (sans (12)); g.drawText (meter > 0.98f ? "Too loud: turn it down" : meter < 0.001f ? "No sound coming in" : String (juce::roundToInt (db)) + " dB", bar.reduced (6, 0), juce::Justification::centredRight); }
    g.setColour (col::bg); g.fillRect (wave); const float mid = (float) wave.getCentreY(), h = (float) wave.getHeight() * 0.42f; const int W = wave.getWidth(); auto say = [&] (const String& big, const String& small) { g.setColour (juce::Colours::white); g.setFont (sans (30, true)); g.drawText (big, wave.withTrimmedBottom (24), juce::Justification::centred); g.setFont (sans (14)); g.setColour (Colour (0xffb8b8b8)); g.drawText (small, wave.withTrimmedTop (wave.getHeight() / 2 + 14).withHeight (22), juce::Justification::centred); };
    if (busy)
    {
        const auto& l = p.rec.l; const auto& r = p.rec.r; if (p.rec.state == Processor::recWaiting) return say ("Listening", "It starts when you play"); if (l.size() < p.rec.skip) { const double beat = p.rate() * 60 / p.song().bpm; return say (String (std::min (4, (int) ((double) l.size() / beat) + 1)), "Counting in"); }
        const size_t from = std::min (p.rec.from, l.size()), n = l.size() - from, full = std::max ({ p.rec.limit, n, (size_t) (p.rate() * 2) }); g.setColour (col::rec); for (int x = 0; x < W; ++x) { const size_t a = full * (size_t) x / (size_t) W, b = full * (size_t) (x + 1) / (size_t) W; if (a >= n) break; float m = 0; for (size_t k = a; k < std::min (b, n); k += std::max ((size_t) 1, (b - a) / 40)) m = std::max ({ m, std::abs (l[from + k]), std::abs (r[from + k]) }); g.fillRect ((float) (wave.getX() + x), mid - m * h, 1.0f, std::max (1.0f, m * h * 2)); }
        g.setColour (juce::Colours::white); g.setFont (sans (20, true)); g.drawText (String ((double) n / p.rate(), 1) + " s", wave.reduced (8, 4), juce::Justification::topRight); return;
    }
    if (const auto t = p.rec.take)
    {
        const int n = t->length(); g.setColour (col::play); for (int x = 0; x < W; ++x) { const int a = (int) ((juce::int64) n * x / W), b = std::max (a + 1, (int) ((juce::int64) n * (x + 1) / W)); float m = 0; for (int c = 0; c < t->audio.getNumChannels(); ++c) for (int k = a; k < std::min (b, n); k += std::max (1, (b - a) / 40)) m = std::max (m, std::abs (t->audio.getSample (c, k))); g.fillRect ((float) (wave.getX() + x), mid - m * h, 1.0f, std::max (1.0f, m * h * 2)); }
        g.setColour (juce::Colours::white); g.setFont (sans (20, true)); g.drawText (String (n / t->rate, 2) + " s", wave.reduced (8, 4), juce::Justification::topRight); if (t->audio.getMagnitude (0, n) < 0.0005f) { g.setFont (sans (14)); g.drawText ("Silent. Check the input", wave.reduced (8, 6), juce::Justification::bottomLeft); } return;
    }
    say ("Ready", target == lane ? "Stop puts it on the track, where you played it" : "Record, listen, then Keep");
}
