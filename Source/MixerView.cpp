#include "Editor.h"
using namespace tl; using juce::String; using juce::Rectangle; using juce::Colour;

// Every fader side by side: tracks, groups, returns and the master.
static constexpr int stripW = 78;
MixerView::MixerView (Processor& q) : p (q) { addAndMakeVisible (bar); bar.setAutoHide (false); bar.addListener (this); }
static float dbOf (float v) { return v <= 0.0001f ? -100.0f : 40 * std::log10 (v / 0.8f); }                 // a fader at 0.8 is 0 dB
float MixerView::yOf (float v) const { return (float) fader.getBottom() - v * (float) fader.getHeight(); }
std::vector<MixerView::Strip> MixerView::strips() const
{
    std::vector<Strip> a; const auto& s = p.song(); for (int t : s.layout) a.push_back ({ track, t }); for (int g = 0; g < kGroups; ++g) if (s.groups[(size_t) g].used) a.push_back ({ group, g });
    return a;
}
int MixerView::right() const { const int n = p.song().backs(); return (1 + n) * stripW + (n < kReturns ? 24 : 0); } // the master, the send tracks and the button for another
int MixerView::keyOf (Strip s) const { return s.kind == track ? (int) pVolume : s.kind == group ? kGroupVolKey + s.n : s.kind == back ? kReturnVolKey + s.n : (int) kMasterVolKey; }
float MixerView::setting (Strip s) const { const auto& g = p.song(); return s.kind == track ? g.tracks[(size_t) s.n].params[pVolume] : s.kind == group ? g.groups[(size_t) s.n].level : s.kind == back ? g.returns[(size_t) s.n].level : g.master.level; }
float MixerView::now (Strip s) const // where it really is, with automation and LFOs
{
    float v = setting (s); if (s.kind != track) { p.shown (keyOf (s), v); return v; }
    if (const auto& c = p.pattern().tracks[(size_t) s.n].curves[pVolume]; ! c.empty() && p.engine.playing) v = evalCurve (c, p.engine.trackLine[(size_t) s.n]); p.lfoAt (s.n, pVolume, v); return v;
}
void MixerView::resized() { auto r = getLocalBounds(); bar.setBounds (r.removeFromBottom (16).withTrimmedRight (right() + 10)); area = r; fader = Rectangle<int> (0, 108, stripW, std::max (60, r.getHeight() - 108 - 58)); }
void MixerView::draw (juce::Graphics& g, Strip s, int x)
{
    const auto& m = p.song(); Rectangle<int> r (x, 4, stripW - 4, area.getHeight() - 8); const bool sel = s.kind == track ? s.n == p.ui.track && ! p.ui.master : s.kind == main && p.ui.master; const auto* t = s.kind == track ? &m.tracks[(size_t) s.n] : nullptr;
    g.setColour (sel ? Colour (0xff45474d) : col::bar); g.fillRect (r); const int inGroup = t ? t->group : s.kind == group ? s.n : -1; if (inGroup >= 0) { g.setColour (PatternView::groupColour (m.groups[(size_t) inGroup].colour)); g.fillRect (r.removeFromTop (4)); } else r.removeFromTop (4);
    auto chip = [&] (Rectangle<int> b, const String& w, bool on, Colour c, int act) { g.setColour (on ? c : col::raised); g.fillRoundedRectangle (b.toFloat(), 1.5f); g.setColour (on ? col::bg : col::text); g.setFont (sans (12)); g.drawFittedText (w, b, juce::Justification::centred, 1, 0.8f); hits.push_back ({ b, s, act }); };
    auto q = r.removeFromTop (36).reduced (4, 2); g.setFont (sans (13, true)); g.setColour (t && m.silent (s.n) ? col::dim : juce::Colours::white); g.drawFittedText (t ? String (m.posOf (s.n) + 1) + "  " + t->name : s.kind == group ? m.groups[(size_t) s.n].name : s.kind == back ? m.backName (s.n) : String ("Master"), q, juce::Justification::centredLeft, 2, 0.8f); hits.push_back ({ q, s, name });
    q = r.removeFromTop (22).reduced (3, 1); const bool mute = t ? t->mute : s.kind == group ? m.groups[(size_t) s.n].mute : s.kind == back ? m.returns[(size_t) s.n].mute : m.master.mute; const int third = q.getWidth() / 3; chip (q.removeFromLeft (third).reduced (1, 0), "M", mute, col::rec, muted);
    if (t || s.kind == group) chip (q.removeFromLeft (third).reduced (1, 0), "S", t ? t->solo : m.groups[(size_t) s.n].solo, col::play, soloed); chip (q.reduced (1, 0), "fx", false, col::fx, effects);
    q = r.removeFromTop (30).reduced (6, 3); if (t) // pan
    {
        const float v = t->params[pPan]; g.setColour (col::dim); g.setFont (sans (11)); g.drawText (paramText (pPan, v), q.removeFromTop (12), juce::Justification::centred); auto b = q.withSizeKeepingCentre (q.getWidth(), 6); g.setColour (col::bg); g.fillRect (b); const float cx = (float) b.getCentreX(), px = (float) b.getX() + v * (float) b.getWidth(); g.setColour (col::blue); g.fillRect (std::min (cx, px), (float) b.getY(), std::abs (px - cx), (float) b.getHeight()); g.setColour (juce::Colours::white); g.fillRect (px - 1.5f, (float) b.getY() - 3, 3.0f, 12.0f); hits.push_back ({ b.expanded (4, 8), s, pan });
    }
    const auto f = fader.withX (x); g.setFont (sans (10)); for (int d : { 6, 0, -6, -12, -24, -48 }) { const float v = 0.8f * std::pow (10.0f, (float) d / 40); if (v > 1) continue; const float y = yOf (v); g.setColour (d == 0 ? col::dim : col::line); g.fillRect ((float) x + 20, y, (float) stripW - 30, 1.0f); g.setColour (col::dim); g.drawText (String (d), x + 1, (int) y - 6, 18, 12, juce::Justification::centredRight); }
    const auto& e = p.engine; const float lv = s.kind == track ? e.level[(size_t) s.n].load() : s.kind == group ? e.groupLevel[(size_t) s.n].load() : s.kind == main ? std::max (e.masterPeak[0].load(), e.masterPeak[1].load()) : e.backLevel[(size_t) s.n].load(); auto meter = Rectangle<int> (x + stripW - 20, f.getY(), 8, f.getHeight()); g.setColour (col::bg); g.fillRect (meter); { const float top = yOf (juce::jlimit (0.0f, 1.0f, 0.8f * std::sqrt (lv))); g.setColour (lv >= 1 ? col::rec : col::audio); g.fillRect ((float) meter.getX(), top, 8.0f, (float) f.getBottom() - top); }
    const float set = setting (s), v = now (s), y = yOf (v); const int mid = x + stripW / 2 - 6; g.setColour (col::bg); g.fillRect (mid - 2, f.getY(), 4, f.getHeight()); if (std::abs (v - set) > 0.002f) { g.setColour (col::dim); g.fillRect (mid - 12, (int) yOf (set), 24, 1); } g.setColour (Colour (0xffd8dade)); g.fillRoundedRectangle ((float) mid - 14, y - 7, 28, 14, 2); g.setColour (col::bg); g.fillRect (mid - 14, (int) y, 28, 1); hits.push_back ({ f.withTrimmedRight (22).withTrimmedLeft (18).expanded (0, 8), s, level });
    auto b = Rectangle<int> (x, f.getBottom() + 10, stripW - 4, 20); g.setFont (sans (13, true)); g.setColour (juce::Colours::white); g.drawText (dbOf (v) <= -99 ? String ("-inf") : (dbOf (v) > 0.04f ? "+" : "") + String (dbOf (v), 1), b, juce::Justification::centred); hits.push_back ({ b, s, number });
    b.translate (0, 19); float& pk = peaks[{ s.kind, s.n }]; pk = std::max (pk, lv); { g.setFont (sans (11)); g.setColour (pk >= 1 ? col::rec : col::dim); g.drawText (pk < 0.0001f ? String ("peak -") : "peak " + String (juce::Decibels::gainToDecibels (pk), 1), b, juce::Justification::centred); hits.push_back ({ b, s, peak }); }
}
void MixerView::paint (juce::Graphics& g)
{
    g.fillAll (col::panel); hits.clear(); const auto all = strips(); const int seen = std::max (1, area.getWidth() - right() - 10); if (const auto w = getWidth() - right() - 10; bar.getWidth() != w) resized(); from = juce::jlimit (0, std::max (0, (int) all.size() * stripW - seen), from); bar.setRangeLimits (0, std::max (seen, (int) all.size() * stripW), juce::dontSendNotification); bar.setCurrentRange (from, seen, juce::dontSendNotification);
    { juce::Graphics::ScopedSaveState ss (g); const Rectangle<int> in (0, 0, seen, area.getHeight()); g.reduceClipRegion (in); for (size_t i = 0; i < all.size(); ++i) { const int x = 4 + (int) i * stripW - from; if (x + stripW < 0 || x > seen) continue; const auto first = hits.size(); draw (g, all[i], x); for (size_t k = first; k < hits.size(); ++k) hits[k].r = hits[k].r.getIntersection (in); } }
    g.setColour (juce::Colours::black); g.fillRect (area.getRight() - right() - 8, 0, 3, getHeight()); int x0 = area.getRight() - right() - 1; draw (g, { main, 0 }, x0); for (int c = 0; c < kReturns; ++c) if (p.song().hasBack (c)) draw (g, { back, c }, x0 += stripW);
    if (p.song().backs() < kReturns) { const Rectangle<int> b (x0 + stripW, 4, 19, area.getHeight() - 8); g.setColour (col::raised); g.fillRect (b); g.setColour (col::text); g.setFont (sans (13)); { juce::Graphics::ScopedSaveState ss (g); g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, (float) b.getCentreX(), (float) b.getCentreY())); g.drawText ("+ Send track", b.withSizeKeepingCentre (120, 19), juce::Justification::centred); } hits.push_back ({ b, { back, -1 }, addBack }); }
    { const Rectangle<int> b (area.getRight() - right() - 1, getHeight() - 18, stripW - 4, 17); g.setColour (col::play); g.fillRoundedRectangle (b.toFloat(), 1.5f); g.setColour (col::bg); g.setFont (sans (12)); g.drawText ("Grid", b, juce::Justification::centred); hits.push_back ({ b, { main, 0 }, closeIt }); }
}
void MixerView::mouseDown (const juce::MouseEvent& e)
{
    if (auto* ed = getParentComponent()) ed->grabKeyboardFocus(); held = {}; for (auto& h : std::vector<Hit> (hits)) if (h.r.contains (e.getPosition()))
    {
        if (h.action == closeIt) { if (onClose) onClose(); return; } if (h.action == addBack) { p.addSendTrack(); repaint(); return; } if (h.s.kind == back && h.action == name && e.mods.isPopupMenu()) return p.sendTrackMenu (h.s.n, onEffects);
        const auto s = h.s; const bool left = ! e.mods.isPopupMenu(); if (s.kind == track) p.selectTrack (s.n); else if (s.kind == main) p.selectMaster();
        auto flip = [&] (bool solo) { p.edit ([=] (Song& g) { bool& b = s.kind == track ? (solo ? g.tracks[(size_t) s.n].solo : g.tracks[(size_t) s.n].mute) : s.kind == group ? (solo ? g.groups[(size_t) s.n].solo : g.groups[(size_t) s.n].mute) : s.kind == back ? g.returns[(size_t) s.n].mute : g.master.mute; b = ! b; }); };
        if (h.action == muted) flip (false); else if (h.action == soloed) flip (true); else if (h.action == effects) { if (onEffects) onEffects (s.kind == track ? 0 : s.kind == group ? kGroupChain + s.n : s.kind == back ? kPaths + s.n : kMasterChain); } else if (h.action == peak) peaks.clear();
        else if (h.action == level || h.action == number || h.action == pan) { key = h.action == pan ? (int) pPan : keyOf (s); if (! left || e.mods.isAltDown()) { if (onAutomate) onAutomate (key); return; } held = h; start = h.action == pan ? p.song().tracks[(size_t) s.n].params[pPan] : setting (s); owner = s.kind == track ? s.n : p.ui.track; p.touch (owner, key, true); }
        repaint(); return;
    }
}
void MixerView::mouseDrag (const juce::MouseEvent& e)
{
    if (held.action < 0) return; const bool side = held.action == pan; const float fine = e.mods.isShiftDown() ? 0.15f : 1.0f; float v = start + fine * (side ? (float) e.getDistanceFromDragStartX() / (float) (stripW - 16) : (float) -e.getDistanceFromDragStartY() / (float) fader.getHeight());
    const float rest = side ? 0.5f : 0.8f; if (! e.mods.isShiftDown() && std::abs (v - rest) < 0.012f) v = rest; p.setParam (owner, key, juce::jlimit (0.0f, 1.0f, v)); repaint(); // it catches lightly at 0 dB and the middle
}
void MixerView::mouseUp (const juce::MouseEvent&) { if (held.action >= 0) p.touch (owner, key, false); held = {}; repaint(); }
void MixerView::mouseDoubleClick (const juce::MouseEvent& e)
{
    for (auto& h : std::vector<Hit> (hits)) if (h.r.contains (e.getPosition()))
    {
        if (h.action == name && h.s.kind == track) return ask ("Track name", {}, p.song().tracks[(size_t) h.s.n].name, [q = &p, t = h.s.n] (String w) { q->edit ([&] (Song& s) { s.tracks[(size_t) t].name = w; }); });
        if (h.action == name && h.s.kind == back) return ask ("Send track name", {}, p.song().backName (h.s.n), [q = &p, c = h.s.n] (String w) { q->edit ([&] (Song& s) { s.returns[(size_t) c].name = w.trim(); s.returns[(size_t) c].shown = true; }); }); if (h.action == addBack || h.action == closeIt) return;
        const int k = h.action == pan ? (int) pPan : keyOf (h.s), own = h.s.kind == track ? h.s.n : p.ui.track; auto put = [q = &p, own, k] (float v) { q->touch (own, k, true); q->setParam (own, k, juce::jlimit (0.0f, 1.0f, v)); q->touch (own, k, false); };
        if (h.action == number) return ask ("Level", "In dB, up to +3.9. 0 leaves it as it is.", String (dbOf (setting (h.s)), 1), [put] (String w) { put (0.8f * std::pow (10.0f, w.getFloatValue() / 40)); }); if (h.action == pan) return put (0.5f); if (h.action == level) return put (0.8f);
    }
}
void MixerView::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) { from -= (int) ((std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY) * 300); repaint(); }
String MixerView::getTooltip()
{
    const auto at = getMouseXYRelative(); for (auto& h : hits) if (h.r.contains (at)) switch (h.action) { case level: return "Drag up or down. Shift for fine steps, double-click for 0 dB, Alt+click to automate it"; case number: return "Double-click to type a level in dB"; case pan: return "Pan. Double-click for the middle"; case effects: return "Its effects"; case peak: return "The loudest it has been. Click to start again"; case name: return "Click to select, double-click to rename"; default: return {}; } return {};
}
