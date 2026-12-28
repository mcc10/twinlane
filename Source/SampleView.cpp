#include "Editor.h"
#include "SampleEdit.h"
#include "ProjectIO.h"
#include "Kits.h"
using namespace tl; using juce::String; using juce::PopupMenu; using juce::Rectangle; using juce::Colour;

// The sample editor. It shows whatever is selected: the sample in an instrument slot, or on a pad of a drum rack.
static SamplePtr& clipboard() { static SamplePtr s; return s; }

struct SampleView : juce::Component, juce::Timer, juce::ScrollBar::Listener
{
    explicit SampleView (Processor& q) : p (q)
    {
        for (auto* b : { &playB, &loopB, &trimB, &cutB, &copyB, &pasteB, &quietB, &inB, &outB, &normB, &levelB, &revB, &monoB, &rateB, &marksB, &lfoB, &smoothB, &sliceB, &sendB, &saveB, &snapB, &allB, &minusB, &plusB, &undoB, &redoB, &layerB }) addAndMakeVisible (b);
        addAndMakeVisible (bar); bar.setAutoHide (false); bar.addListener (this); setWantsKeyboardFocus (true); snapB.setToggleState (snap, juce::dontSendNotification);
        playB.setTooltip ("Plays the selection, or from the cursor on. Space does the same"); loopB.setTooltip ("Plays the selection round and round while you listen here"); trimB.setTooltip ("Keeps only the selection"); cutB.setTooltip ("Takes the selection out. Delete takes it out without keeping a copy"); copyB.setTooltip ("Ctrl+C"); pasteB.setTooltip ("Puts the copied sound at the cursor, or in place of the selection. It works between slots and pads. Ctrl+V");
        quietB.setTooltip ("Silences the selection without changing the length"); inB.setTooltip ("Over the selection, or from the beginning to the cursor"); outB.setTooltip ("Over the selection, or from the cursor to the end"); normB.setTooltip ("As loud as it goes without clipping: the selection, or everything"); levelB.setTooltip ("Louder or softer: the selection, or everything"); revB.setTooltip ("Turns the selection, or everything, back to front");
        marksB.setTooltip ("Start, end and loop from the selection. You can also drag the flags along the top"); smoothB.setTooltip ("Blends the end of the loop into its start so it goes round without a click"); sliceB.setTooltip ("Adds a slice at the cursor. Double-click a slice to select it"); sendB.setTooltip ("Copies the selection to the next empty pad or slot"); saveB.setTooltip ("Saves the selection, or everything, as a WAV file"); snapB.setTooltip ("Edges go to the nearest place where the sound crosses zero, which avoids clicks"); layerB.setTooltip ("Which of this pad's samples you are editing");
        playB.onClick = [this] { play(); }; loopB.onClick = [this] { looping = ! looping; loopB.setToggleState (looping, juce::dontSendNotification); if (playing) { play(); play(); } };
        trimB.onClick = [this] { trim(); }; cutB.onClick = [this] { copy(); cut(); }; copyB.onClick = [this] { copy(); }; pasteB.onClick = [this] { paste(); };
        quietB.onClick = [this] { put (wave::silence (*s, a, b)); }; normB.onClick = [this] { auto [x, y] = part(); put (wave::normalise (*s, x, y)); }; revB.onClick = [this] { auto [x, y] = part(); put (wave::reverse (*s, x, y)); };
        inB.onClick = [this] { put (wave::fade (*s, b > a ? a : 0, b, true)); }; outB.onClick = [this] { put (wave::fade (*s, a, b > a ? b : s->length(), false)); };
        levelB.onClick = [this] { PopupMenu m; for (int db : { 12, 6, 3, 1, -1, -3, -6, -12 }) m.addItem ((db > 0 ? "+" : "") + String (db) + " dB", [this, db] { if (! s) return; auto [x, y] = part(); put (wave::gain (*s, x, y, juce::Decibels::decibelsToGain ((float) db))); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (levelB)); };
        rateB.setTooltip ("The sample rate: lower is darker and rougher, as in old samplers. Undo brings the sound back"); rateB.onClick = [this] { if (! s) return; PopupMenu m, rough; for (int r : { 48000, 44100, 32000, 22050, 16000, 11025, 8000, 4000 }) { const bool here = std::abs (s->rate - r) < 1; const auto n = String (r) + " Hz" + (r == 44100 ? "   (CD)" : ""); m.addItem (n, ! here, here, [this, r] { setRate (r, false); }); if (r < 44100) rough.addItem (n, (double) r < s->rate, here, [this, r] { setRate (r, true); }); } m.addSeparator(); m.addSubMenu ("Rough, with the ringing of old samplers", rough); m.showMenuAsync (PopupMenu::Options().withTargetComponent (rateB)); };
        monoB.onClick = [this] { PopupMenu m; const char* const n[] = { "Both sides together", "Left side only", "Right side only" }; for (int i = 0; i < 3; ++i) m.addItem (n[i], [this, i] { if (s) put (wave::mono (*s, i)); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (monoB)); };
        marksB.onClick = [this] { marksMenu(); }; lfoB.setTooltip ("Move the start, the end or the loop with an LFO. The white lines show where it has them"); lfoB.onClick = [this] { lfoPointsMenu (p, p.ui.inst, pad() ? p.ui.pad : -1, &lfoB); }; smoothB.onClick = [this] { smooth(); }; sliceB.onClick = [this] { slice(); }; sendB.onClick = [this] { send(); }; saveB.onClick = [this] { save(); };
        snapB.onClick = [this] { snap = ! snap; snapB.setToggleState (snap, juce::dontSendNotification); }; allB.onClick = [this] { zoomTo (0, len()); }; plusB.onClick = [this] { zoom (0.5, middle()); }; minusB.onClick = [this] { zoom (2, middle()); };
        undoB.onClick = [this] { p.undo(); }; redoB.onClick = [this] { p.redo(); };
        layerB.onClick = [this] { if (auto* x = pad()) { p.ui.layer = (p.ui.layer + 1) % (1 + (int) x->more.size()); look(); } };
        look(); startTimerHz (30);
    }
    ~SampleView() override { if (playing) p.engine.audition (nullptr); }

    // ---- what is being edited
    const Instrument* inst() const { const auto& v = p.song().instruments; return p.ui.inst >= 0 && p.ui.inst < (int) v.size() ? v[(size_t) p.ui.inst].get() : nullptr; }
    const Pad* pad() const { auto* i = inst(); return i && i->rack ? &i->rack->pads[(size_t) juce::jlimit (0, kPads - 1, p.ui.pad)] : nullptr; }
    SamplePtr current() const
    {
        auto* i = inst(); if (! i) return {}; if (auto* x = pad()) return p.ui.layer > 0 && p.ui.layer <= (int) x->more.size() ? x->more[(size_t) p.ui.layer - 1].sample : x->sample;
        return i->synth || i->lib || i->plugin || i->zones ? SamplePtr() : i->sample;
    }
    void look() // follows the selection, undo, new recordings and so on
    {
        const int k = pad() ? p.ui.pad : -1; const bool moved = p.ui.inst != slot || k != padWas; if (moved && k != padWas && ! p.ui.keepLayer) p.ui.layer = 0; p.ui.keepLayer = false; if (auto* x = pad()) p.ui.layer = std::min (p.ui.layer, (int) x->more.size()); else p.ui.layer = 0;
        const bool other = moved || p.ui.layer != layerWas; auto now = current();
        if (now != s || other)
        {
            const int was = len(); s = now; if (playing) stop(); peaks();
            if (other || was == 0) { a = b = 0; from = 0; span = len(); } else { a = std::min (a, len()); b = std::min (b, len()); if (span >= was - 0.5 || span > len()) { from = 0; span = len(); } from = juce::jlimit (0.0, len() - span, from); }
            slot = p.ui.inst; padWas = k; layerWas = p.ui.layer;
        }
        const bool on = s != nullptr && len() > 1, sel = on && b > a, isPad = pad() != nullptr;
        for (auto* c : { &playB, &normB, &levelB, &revB, &monoB, &rateB, &marksB, &lfoB, &saveB, &allB, &minusB, &plusB }) c->setEnabled (on); for (auto* c : { &trimB, &cutB, &copyB, &quietB, &sendB }) c->setEnabled (sel);
        inB.setEnabled (sel || (on && a > 0)); outB.setEnabled (sel || (on && a < len())); pasteB.setEnabled (on && clipboard()); sliceB.setEnabled (on && ! isPad); smoothB.setEnabled (on && loops()); monoB.setVisible (true); if (on) monoB.setEnabled (s->audio.getNumChannels() > 1);
        sendB.setButtonText (isPad ? "To next pad" : "To new slot"); playB.setButtonText (playing ? "Stop" : "Play"); playB.setToggleState (playing, juce::dontSendNotification); layerB.setVisible (isPad && ! pad()->more.empty()); if (isPad) layerB.setButtonText ("Layer " + String (p.ui.layer + 1) + " of " + String (1 + (int) pad()->more.size()));
        bar.setRangeLimits (0, std::max (1, len())); bar.setCurrentRange (from, std::max (1.0, span), juce::dontSendNotification); repaint();
    }
    int len() const { return s ? s->length() : 0; }
    bool loops() const { if (auto* x = pad()) return x->loop && p.ui.layer == 0; auto* i = inst(); return i && i->loop != loopOff; }
    std::pair<int, int> part() const { return b > a ? std::pair<int, int> (a, b) : std::pair<int, int> (0, len()); }

    // ---- changing it
    void change (const std::function<void (Instrument&)>& f, bool undoable = true) { p.editInstrument (p.ui.inst, f, undoable); }
    void put (const wave::Edit& e)
    {
        if (! e.sample) return; const size_t k = (size_t) p.ui.pad; const int l = p.ui.layer; // the slot's own copy; other slots with the same sound keep theirs
        change ([&] (Instrument& i) { if (i.rack) { auto r = std::make_shared<Rack> (*i.rack); wave::apply (r->pads[k], e, l); i.rack = r; } else wave::apply (i, e); }); look();
    }
    void cut() { if (b <= a) return; const int at = a; auto e = wave::cut (*s, a, b); if (! e.sample) return tell ("Nothing would be left", "Clear the pad or remove the instrument instead."); b = a; put (e); a = b = std::min (at, len()); look(); }
    void trim() { if (b <= a) return; auto e = wave::trim (*s, a, b); if (! e.sample) return tell ("Too short", "Select a little more."); put (e); a = b = 0; from = 0; span = len(); look(); }
    void setRate (int r, bool rough) { if (! s) return; const double k = r / s->rate; auto e = wave::atRate (*s, r, rough); if (! e.sample) return tell ("Too short", "There would be nothing left of it at that rate."); const int x = a, y = b; put (e); a = std::min (len(), (int) (x * k)); b = std::min (len(), (int) (y * k)); from = 0; span = len(); look(); }
    void copy() { if (s && b > a) { clipboard() = wave::copy (*s, a, b); look(); } }
    void paste() { if (! s || ! clipboard()) return; const int at = a; auto e = wave::paste (*s, a, std::max (a, b), *clipboard()); const int n = e.added; const bool whole = span >= len() - 0.5; put (e); a = at; b = at + n; if (whole) { from = 0; span = len(); } look(); }
    void smooth()
    {
        const auto* x = pad(); const auto* i = inst(); if (! s || ! i) return; const double lo = x ? x->start : std::max (i->loopStart, i->start), hi = x ? x->end : std::min (i->loopEnd, i->end);
        auto e = wave::smoothLoop (*s, (int) (lo * len()), (int) (hi * len()), 0.05); if (e.sample) put (e); else tell ("No room before the loop", "Smoothing blends in the sound just before the loop starts. Move the loop's start a little later and try again.");
    }
    void slice() { const int at = near (a); if (! s || at < 64 || at > len() - 64) return; change ([at] (Instrument& i) { auto& v = i.slices; if (v.empty()) v.push_back (0); for (int x : v) if (std::abs (x - at) < 64) return; v.push_back (at); std::sort (v.begin(), v.end()); }); look(); }
    void send()
    {
        auto d = std::make_shared<SampleData> (*wave::copy (*s, a, b)); d->name = s->name + " part";
        if (auto* x = pad())
        {
            const auto& all = inst()->rack->pads; int to = -1; for (int k = 1; k < kPads && to < 0; ++k) if (! all[(size_t) ((p.ui.pad + k) % kPads)].sounds()) to = (p.ui.pad + k) % kPads; if (to < 0) return tell ("Every pad is full", "Clear one first."); juce::ignoreUnused (x);
            change ([&] (Instrument& i) { auto r = std::make_shared<Rack> (*i.rack); auto& y = r->pads[(size_t) to]; y = {}; y.sample = d; y.name = d->name; i.rack = r; }); said = "Copied to pad " + padName (to);
        }
        else { const int was = p.ui.inst, k = p.addInstrument (makeInstrument (d)); if (k < 0) return tell ("No empty slot", "Remove an instrument first."); p.selectInstrument (was); said = "Copied to slot " + hex2 (k); }
        saidAt = juce::Time::getMillisecondCounter(); look();
    }
    void save()
    {
        auto [x, y] = part(); auto d = wave::copy (*s, x, y); chooser = std::make_unique<juce::FileChooser> ("Save the sample", juce::File (settings().getValue ("sampleFolder")).getChildFile (juce::File::createLegalFileName (s->name) + ".wav"), "*.wav");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [d] (const juce::FileChooser& c) { auto f = c.getResult(); if (f == juce::File()) return; f = f.withFileExtension ("wav"); settings().setValue ("sampleFolder", f.getParentDirectory().getFullPathName()); if (! writeWav (f, d->audio, d->rate)) tell ("Could not save", f.getFullPathName()); });
    }
    void marksMenu()
    {
        PopupMenu m; const bool sel = b > a, main = p.ui.layer == 0; const double x = (double) a / std::max (1, len()), y = (double) b / std::max (1, len());
        if (pad())
        {
            auto set = [this] (std::function<void (Pad&)> f) { return [this, f] { const auto k = (size_t) p.ui.pad; change ([&] (Instrument& i) { auto r = std::make_shared<Rack> (*i.rack); f (r->pads[k]); i.rack = r; }); look(); }; };
            m.addItem ("Play only the selection", sel && main, false, set ([x, y] (Pad& q) { q.start = x; q.end = y; })); m.addItem ("Loop the selection", sel && main, false, set ([x, y] (Pad& q) { q.start = x; q.end = y; q.loop = true; if (q.mode == padOneShot) q.mode = padGate; })); m.addItem ("Play all of it, no loop", main, false, set ([] (Pad& q) { q.start = 0; q.end = 1; q.loop = false; }));
        }
        else
        {
            auto set = [this] (std::function<void (Instrument&)> f) { return [this, f] { change (f); look(); }; };
            m.addItem ("Play only the selection", sel, false, set ([x, y] (Instrument& i) { i.start = x; i.end = y; })); m.addItem ("Loop the selection", sel, false, set ([x, y] (Instrument& i) { i.loopStart = x; i.loopEnd = y; if (i.loop == loopOff) i.loop = loopForward; i.start = std::min (i.start, x); i.end = std::max (i.end, y); }));
            m.addItem ("Play all of it, no loop", set ([] (Instrument& i) { i.start = 0; i.end = 1; i.loopStart = 0; i.loopEnd = 1; i.loop = loopOff; })); m.addItem ("Remove all slices", ! inst()->slices.empty(), false, set ([] (Instrument& i) { i.slices.clear(); }));
        }
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (marksB));
    }

    // ---- listening
    void play() { if (playing) return stop(); if (! s) return; const int x = a, y = b > a ? b : len(); if (y - x < 2) return; heardFrom = x; playing = true; p.engine.audition (wave::copy (*s, x, y), looping); began = juce::Time::getMillisecondCounter(); look(); }
    void stop() { playing = false; p.engine.audition (nullptr); repaint(); playB.setButtonText ("Play"); playB.setToggleState (false, juce::dontSendNotification); }
    int keyOf (int which2) const { return pad() ? padPointKey (p.ui.inst, p.ui.pad, which2) : pointKey (p.ui.inst, which2); }
    void timerCallback() override
    {
        { std::array<double, 4> now { -1, -1, -1, -1 }; if (s && inst()) for (int k = 0; k < (pad() ? 2 : 4); ++k) now[(size_t) k] = p.pointNow (keyOf (k)); if (now != now4) { now4 = now; repaint(); } }
        if (playing) { if (! p.engine.auditioning && juce::Time::getMillisecondCounter() - began > 250) playing = false; look(); }
        else if (current() != s || p.ui.inst != slot || (pad() ? p.ui.pad : -1) != padWas || p.ui.layer != layerWas || inst() != seen || said.isNotEmpty()) look();
        seen = inst(); if (said.isNotEmpty() && juce::Time::getMillisecondCounter() - saidAt > 3000) { said = {}; repaint(); }
    }

    // ---- the picture
    double middle() const { return b > a ? (a + b) / 2.0 : from + span / 2; }
    void zoomTo (double x, double w) { span = juce::jlimit (std::min (16.0, (double) std::max (1, len())), (double) std::max (1, len()), w); from = juce::jlimit (0.0, std::max (0.0, len() - span), x); look(); }
    void zoom (double by, double at) { const double r = span > 0 ? (at - from) / span : 0, w = juce::jlimit (16.0, (double) std::max (16, len()), span * by); zoomTo (at - r * w, w); }
    void scrollBarMoved (juce::ScrollBar*, double at) override { from = juce::jlimit (0.0, std::max (0.0, len() - span), at); repaint(); }
    double xOf (double f) const { return view.getX() + (f - from) / std::max (1.0, span) * view.getWidth(); }
    int frameAt (double x) const { return juce::jlimit (0, len(), (int) std::lround (from + (x - view.getX()) / std::max (1, view.getWidth()) * span)); }
    int near (int f) const { return snap && s ? wave::nearZero (*s, f) : f; }
    void peaks()
    {
        for (int c = 0; c < 2; ++c) { low[c].clear(); high[c].clear(); } if (! s) return; const int n = len();
        for (int c = 0; c < std::min (2, s->audio.getNumChannels()); ++c) { auto* d = s->audio.getReadPointer (c); low[c].resize ((size_t) (n / 64 + 1), 0); high[c] = low[c]; for (int i = 0; i < n; i += 64) { const auto r = juce::FloatVectorOperations::findMinAndMax (d + i, std::min (64, n - i)); low[c][(size_t) i / 64] = r.getStart(); high[c][(size_t) i / 64] = r.getEnd(); } }
    }
    struct Flag { int what; double at; const char* name; Colour c; };
    std::vector<Flag> flags() const
    {
        std::vector<Flag> v; const auto* i = inst(); if (! i || ! s || p.ui.layer > 0) return v; const auto* x = pad(); v.push_back ({ 0, x ? x->start : i->start, "Start", col::play }); v.push_back ({ 1, x ? x->end : i->end, "End", col::play });
        if (! x && i->loop != loopOff) { v.push_back ({ 2, i->loopStart, "Loop", col::audio }); v.push_back ({ 3, i->loopEnd, "Loop end", col::audio }); } return v;
    }
    Rectangle<int> flagBox (const Flag& f) const { const int w = f.what == 3 ? 58 : 38, x = juce::roundToInt (xOf (f.at * len())); return { f.what % 2 ? x - w : x, strip.getY() + (f.what >= 2 ? 17 : 0), w, 16 }; } // starts to the right of their line, ends to the left
    static String time (double sec) { return sec < 1 ? String (sec * 1000, 1) + " ms" : String (sec, 3) + " s"; }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::panel); auto t = title; g.setColour (col::text); g.setFont (sans (15, true)); const auto* x = pad(); const auto* i = inst();
        g.drawText (i ? (x ? "Pad " + padName (p.ui.pad) + "   " : hex2 (p.ui.inst) + "   ") + (s ? s->name : i->name) : String ("No instrument"), t.removeFromLeft (t.getWidth() * 2 / 5), juce::Justification::centredLeft);
        g.setFont (sans (13)); g.setColour (said.isNotEmpty() ? col::audio : col::dim);
        if (s) g.drawText (said.isNotEmpty() ? said : b > a ? "Selected " + time ((b - a) / s->rate) + "   from " + time (a / s->rate) : "Cursor " + time (a / s->rate) + "   of " + time (len() / s->rate) + "   " + String (s->rate / 1000, 1) + " kHz " + (s->audio.getNumChannels() > 1 ? "stereo" : "mono"), t, juce::Justification::centredRight);
        g.setColour (col::bg); g.fillRect (view.withTop (strip.getY()));
        if (! s || len() < 2) { g.setColour (col::dim); g.setFont (sans (14)); g.drawFittedText (! i ? "Pick an instrument with a sample, or a pad on a drum rack." : x ? "This pad has no sample. Load or record one, or pick another pad." : "This instrument has no single sample to edit.", view.reduced (20), juce::Justification::centred, 3); return; }
        g.saveState(); g.reduceClipRegion (view.withTop (strip.getY())); const int ch = std::min (2, s->audio.getNumChannels()), n = len(); const double per = span / std::max (1, view.getWidth());
        if (b > a) { g.setColour (col::cursor.withAlpha (0.45f)); const float l = (float) xOf (a), r = (float) xOf (b); g.fillRect (l, (float) view.getY(), std::max (1.0f, r - l), (float) view.getHeight()); }
        for (int c = 0; c < ch; ++c)
        {
            auto lane = view.toFloat(); const float h = lane.getHeight() / (float) ch; lane = lane.withHeight (h).translated (0, h * (float) c); const float mid = lane.getCentreY(), k = h * 0.47f; g.setColour (col::line); g.drawHorizontalLine ((int) mid, lane.getX(), lane.getRight()); g.setColour (col::inst); auto* d = s->audio.getReadPointer (c);
            if (per > 2)
                for (int px = 0; px < view.getWidth(); ++px)
                {
                    const int f = juce::jlimit (0, n - 1, (int) (from + px * per)), e = juce::jlimit (f + 1, n, (int) (from + (px + 1) * per) + 1); float lo, hi;
                    if (per >= 128) { lo = 1; hi = -1; for (int q = f / 64; q <= (e - 1) / 64; ++q) { lo = std::min (lo, low[c][(size_t) q]); hi = std::max (hi, high[c][(size_t) q]); } } else { const auto r = juce::FloatVectorOperations::findMinAndMax (d + f, e - f); lo = r.getStart(); hi = r.getEnd(); }
                    lo = juce::jlimit (-1.0f, 1.0f, lo); hi = juce::jlimit (-1.0f, 1.0f, hi); g.fillRect ((float) (view.getX() + px), mid - hi * k, 1.0f, std::max (1.0f, (hi - lo) * k));
                }
            else
            {
                juce::Path w; const int f0 = std::max (0, (int) from - 1), f1 = std::min (n, (int) (from + span) + 2); for (int f = f0; f < f1; ++f) { const juce::Point<float> at ((float) xOf (f), mid - juce::jlimit (-1.0f, 1.0f, d[f]) * k); if (f == f0) w.startNewSubPath (at); else w.lineTo (at); if (per < 0.15) g.fillEllipse (at.x - 2.5f, at.y - 2.5f, 5, 5); } g.strokePath (w, juce::PathStrokeType (1.5f));
            }
        }
        if (! x) for (size_t q = 1; q < i->slices.size(); ++q) { g.setColour (col::text.withAlpha (0.7f)); const auto sx = (float) xOf (i->slices[q]); g.drawVerticalLine ((int) sx, (float) view.getY(), (float) view.getBottom()); g.setFont (sans (11)); g.drawText (String ((int) q + 1), (int) sx + 3, view.getY() + 2, 30, 12, juce::Justification::centredLeft); }
        const auto all = flags(); for (auto& f : all) if (now4[(size_t) f.what] >= 0) { const float mx = (float) xOf (now4[(size_t) f.what] * n); g.setColour (juce::Colours::white); g.fillRect (mx - 1, (float) strip.getY(), 2.0f, (float) (view.getBottom() - strip.getY())); } if (all.size() > 1) { g.setColour (col::bg.withAlpha (0.65f)); const float l = (float) xOf (all[0].at * n), r = (float) xOf (all[1].at * n); if (l > (float) view.getX()) g.fillRect ((float) view.getX(), (float) view.getY(), l - (float) view.getX(), (float) view.getHeight()); if (r < (float) view.getRight()) g.fillRect (r, (float) view.getY(), (float) view.getRight() - r, (float) view.getHeight()); } // what is not heard is dimmed
        for (auto& f : all) { auto box = flagBox (f); g.setColour (f.c); g.fillRect (box); g.fillRect (f.what % 2 ? box.getRight() - 1 : box.getX(), box.getY(), 1, view.getBottom() - box.getY()); g.setColour (col::bg); g.setFont (sans (12, true)); g.drawText (f.name, box, juce::Justification::centred); }
        g.setColour (juce::Colours::white); if (b <= a) g.fillRect ((float) xOf (a), (float) view.getY(), 1.0f, (float) view.getHeight());
        if (playing) { g.setColour (col::number); g.fillRect ((float) xOf (heardFrom + p.engine.auditionAt.load()), (float) view.getY(), 2.0f, (float) view.getHeight()); }
        g.restoreState();
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (8); title = r.removeFromTop (24); layerB.setBounds (title.removeFromRight (110)); if (! layerB.isVisible()) title = title.withRight (r.getRight()); r.removeFromTop (4);
        auto row = [&] (std::initializer_list<Btn*> v) { auto q = r.removeFromTop (27); r.removeFromTop (4); int n = (int) v.size(); for (auto* x : v) { x->setBounds (q.removeFromLeft ((q.getWidth() - 4 * (n - 1)) / n)); q.removeFromLeft (4); --n; } };
        row ({ &playB, &loopB, &trimB, &cutB, &copyB, &pasteB, &quietB, &undoB, &redoB }); row ({ &inB, &outB, &normB, &levelB, &revB, &monoB, &rateB, &sendB, &saveB }); row ({ &marksB, &lfoB, &smoothB, &sliceB, &snapB, &minusB, &plusB, &allB });
        r.removeFromTop (2); bar.setBounds (r.removeFromBottom (14)); r.removeFromBottom (3); strip = r.removeFromTop (34); view = r;
    }

    // ---- mouse and keys
    void mouseDown (const juce::MouseEvent& e) override
    {
        grabKeyboardFocus(); hold = none; if (! s || e.y < strip.getY() || e.y > view.getBottom()) return; const auto v = flags();
        for (auto f = v.rbegin(); f != v.rend(); ++f) if (flagBox (*f).contains (e.getPosition())) { if (p.linkLfo >= 0) { p.addLfoTarget (std::exchange (p.linkLfo, -1), p.ui.track, keyOf (f->what)); p.sendChangeMessage(); return; } if (e.mods.isAltDown()) { lfoPointsMenu (p, p.ui.inst, pad() ? p.ui.pad : -1, &lfoB); return; } hold = flag; which = f->what; p.touch (p.ui.track, keyOf (which), true); return; }
        if (! view.contains (e.getPosition())) return; const int at = near (frameAt (e.x));
        if (e.mods.isShiftDown()) { anchor = std::abs (at - a) < std::abs (at - b) ? b : a; hold = select; mouseDrag (e); return; }
        if (b > a) { if (std::abs (e.x - xOf (a)) < 5) { anchor = b; hold = select; return; } if (std::abs (e.x - xOf (b)) < 5) { anchor = a; hold = select; return; } } // an edge of the selection
        anchor = a = b = at; hold = select; look();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (hold == none || ! s) return; if (e.x < view.getX()) from = std::max (0.0, from - span * 0.02); else if (e.x > view.getRight()) from = juce::jlimit (0.0, std::max (0.0, len() - span), from + span * 0.02);
        const int at = near (frameAt (juce::jlimit (view.getX(), view.getRight(), e.x)));
        if (hold == select) { a = std::min (anchor, at); b = std::max (anchor, at); return look(); }
        p.setParam (p.ui.track, keyOf (which), (float) ((double) at / len())); look();
    }
    void mouseUp (const juce::MouseEvent&) override { if (hold == flag) p.touch (p.ui.track, keyOf (which), false); hold = none; }
    void mouseMove (const juce::MouseEvent& e) override
    {
        bool edge = b > a && view.contains (e.getPosition()) && (std::abs (e.x - xOf (a)) < 5 || std::abs (e.x - xOf (b)) < 5); for (auto& f : flags()) edge = edge || flagBox (f).contains (e.getPosition()); setMouseCursor (edge ? juce::MouseCursor::LeftRightResizeCursor : view.contains (e.getPosition()) ? juce::MouseCursor::IBeamCursor : juce::MouseCursor::NormalCursor);
    }
    void mouseDoubleClick (const juce::MouseEvent& e) override // the slice under the mouse, or everything
    {
        if (! s || ! view.contains (e.getPosition())) return; a = 0; b = len(); if (const auto* i = inst(); i && ! i->rack && i->slices.size() > 1) for (int x : i->slices) { if (x <= frameAt (e.x)) a = x; else { b = x; break; } } hold = none; look();
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (! s) return; const float d = std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY; if (e.mods.isShiftDown() || std::abs (w.deltaX) > std::abs (w.deltaY)) zoomTo (from - d * span * 0.5, span); else zoom (std::pow (2.0, -d * 2), from + (double) (e.x - view.getX()) / std::max (1, view.getWidth()) * span);
    }
    bool keyPressed (const juce::KeyPress& k) override
    {
        using K = juce::KeyPress; const int raw = k.getKeyCode(), c = raw >= 'a' && raw <= 'z' ? raw - 32 : raw; const bool ctrl = k.getModifiers().isCommandDown();
        if (ctrl && c == 'Z') { if (k.getModifiers().isShiftDown()) p.redo(); else p.undo(); return true; } if (ctrl && c == 'Y') { p.redo(); return true; } if (! s) return false;
        if (k == K::spaceKey) play(); else if (ctrl && c == 'C') copy(); else if (ctrl && c == 'X') { copy(); cut(); } else if (ctrl && c == 'V') paste(); else if (ctrl && c == 'T') trim(); else if (ctrl && c == 'A') { a = 0; b = len(); look(); }
        else if (c == K::deleteKey || c == K::backspaceKey) cut(); else if (c == K::escapeKey) { b = a; look(); } else if (c == K::homeKey) { a = b = 0; from = 0; look(); } else if (c == K::endKey) { a = b = len(); zoomTo (len() - span, span); }
        else if (c == '+' || c == '=' || c == K::numberPadAdd) zoom (0.5, middle()); else if (c == '-' || c == K::numberPadSubtract) zoom (2, middle()); else return false; return true;
    }

    std::array<double, 4> now4 { -1, -1, -1, -1 }; enum { none, select, flag }; Processor& p; SamplePtr s; const Instrument* seen = nullptr; int slot = -2, padWas = -2, layerWas = 0, a = 0, b = 0, anchor = 0, hold = none, which = 0, heardFrom = 0; double from = 0, span = 0; bool snap = true, looping = false, playing = false; juce::uint32 began = 0, saidAt = 0; String said;
    std::vector<float> low[2], high[2]; Rectangle<int> title, strip, view; juce::ScrollBar bar { false }; std::unique_ptr<juce::FileChooser> chooser;
    Btn playB { "Play", col::play }, loopB { "Repeat" }, trimB { "Trim" }, cutB { "Cut" }, copyB { "Copy" }, pasteB { "Paste" }, quietB { "Silence" }, undoB { "Undo" }, redoB { "Redo" }, inB { "Fade in" }, outB { "Fade out" }, normB { "Normalise" }, levelB { "Level" }, revB { "Reverse" }, monoB { "Mono" }, rateB { "Rate" }, sendB { "To new slot" }, saveB { "Save WAV" }, marksB { "Start, end, loop" }, lfoB { "LFO", col::fx }, smoothB { "Smooth loop" }, sliceB { "Slice here" }, snapB { "Snap to zero" }, minusB { "Zoom out" }, plusB { "Zoom in" }, allB { "See all" }, layerB { "" };
};
juce::Component* makeSampleView (Processor& p) { return new SampleView (p); }
void editSample (Processor& p, int layer) { p.ui.layer = layer; p.ui.keepLayer = true; openWindow (p, sampleWindow); }
