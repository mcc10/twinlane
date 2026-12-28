#include "Editor.h"
#include "Effects.h"
using namespace tl; using juce::String; using juce::Rectangle; using juce::PopupMenu;

String lengthText (double steps, int lpb);
String lengthText (double steps, int lpb)
{
    const double beats = steps / lpb, bars = beats / 4; auto is = [&] (double b) { return std::abs (beats - b) < 0.001; }; String note;
    if (bars > 0.999 && std::abs (bars - std::round (bars)) < 0.001) note = String ((int) std::round (bars)) + (bars < 1.5 ? " bar" : " bars");
    else for (auto [b, n] : std::initializer_list<std::pair<double, const char*>> { { 1.0 / 16, "1/64" }, { 1.0 / 12, "1/32 triplet" }, { 0.125, "1/32" }, { 0.25, "1/16" }, { 1.0 / 6, "1/16 triplet" }, { 1.0 / 3, "1/8 triplet" }, { 0.375, "dotted 1/16" }, { 0.5, "1/8" }, { 2.0 / 3, "1/4 triplet" }, { 0.75, "dotted 1/8" }, { 1.0, "1/4, a beat" }, { 4.0 / 3, "1/2 triplet" }, { 1.5, "dotted 1/4" }, { 2.0, "1/2" }, { 3.0, "dotted 1/2" } }) if (is (b)) note = n;
    const String s = String (steps, std::abs (steps - std::round (steps)) < 0.001 ? 0 : 2) + (std::abs (steps - 1) < 0.001 ? " step" : " steps"); return note.isEmpty() ? s : note + "  (" + s + ")";
}
static juce::File shapeFolder() { return settings().getFile().getParentDirectory().getChildFile ("my-shapes"); }

LfoView::LfoView (Processor& q) : p (q)
{
    for (auto* b : { &add, &onB, &more, &shapeB, &prev, &next, &stepsB, &lineB, &count, &length, &clock, &restart, &onceB, &link, &cue }) addAndMakeVisible (b); addAndMakeVisible (canvas); addAndMakeVisible (port); port.setViewedComponent (&list, false); port.setScrollBarsShown (true, false); port.setScrollBarThickness (9);
    add.setTooltip ("Another LFO, up to sixteen"); add.onClick = [this] { p.newLfo(); refresh(); };
    onB.onClick = [this] { change ([] (Lfo& l) { l.on = ! l.on; }); }; onB.setTooltip ("Off leaves everything it moves where the controls are set");
    shapeB.setTooltip ("Trance gates, pumping, wobbles, waves, stairs and your own"); shapeB.onClick = [this] { shapeMenu(); }; prev.onClick = [this] { nextShape (-1); }; next.onClick = [this] { nextShape (1); }; prev.setTooltip ("The shape before, to try them while it plays"); next.setTooltip ("The next shape");
    stepsB.onClick = [this] { change ([] (Lfo& l) { l.shape.steps = true; }); }; lineB.onClick = [this] { change ([] (Lfo& l) { l.shape.steps = false; }); };
    count.onClick = [this]
    {
        PopupMenu m; const auto* l = lfo(); if (l == nullptr) return;
        if (l->shape.steps) for (int n : { 2, 3, 4, 6, 8, 12, 16, 24, 32, 64 }) m.addItem (String (n) + " cells", true, (int) l->shape.step.size() == n, [this, n] { change ([n] (Lfo& x) { const auto was = x.shape.step; x.shape.step.resize ((size_t) n); for (size_t i = 0; i < x.shape.step.size(); ++i) x.shape.step[i] = was.empty() ? 1.0f : was[i % was.size()]; }); });
        else for (int n : { 0, 4, 8, 12, 16, 24, 32 }) m.addItem (n == 0 ? String ("Free") : "Snap to " + String (n), true, snap == n, [this, n] { snap = n; refresh(); canvas.repaint(); });
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (count));
    };
    length.onClick = [this]
    {
        PopupMenu m; const auto* l = lfo(); if (l == nullptr) return; const int b = p.song().lpb;
        for (double n : { b / 4.0, b / 3.0, b * 0.5, b * 2 / 3.0, b * 0.75, b * 1.0, b * 4 / 3.0, b * 1.5, b * 2.0, b * 3.0, b * 4.0, b * 8.0, b * 16.0, b * 32.0 }) m.addItem (lengthText (n, b), true, ! l->free && std::abs (l->length - n) < 0.001, [this, n] { change ([n] (Lfo& x) { x.length = n; x.free = false; }); });
        m.addItem ("Another number of steps...", [this] { ask ("One cycle", "How many steps does it take? 3 against a bar of 16 drifts across it", String (lfo() ? lfo()->length : 16), [this] (String t) { const double n = t.getDoubleValue(); if (n >= 0.25 && n <= 1024) change ([n] (Lfo& x) { x.length = n; x.free = false; }); }); });
        m.addSeparator(); m.addItem ("Not in time: set a speed in Hz", true, l->free, [this] { change ([] (Lfo& x) { x.free = ! x.free; }); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (length));
    };
    clock.setTooltip ("Whose steps it counts. A track's clock follows that track's own tempo"); clock.onClick = [this]
    {
        PopupMenu m; const auto* l = lfo(); if (l == nullptr) return; m.addItem ("Master clock", true, l->clock < 0, [this] { change ([] (Lfo& x) { x.clock = -1; }); });
        for (int t : p.song().layout) m.addItem (p.song().tracks[(size_t) t].name + "'s clock", true, l->clock == t, [this, t] { change ([t] (Lfo& x) { x.clock = t; }); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (clock));
    };
    restart.onClick = [this]
    {
        PopupMenu m; const auto* l = lfo(); if (l == nullptr) return; const char* const n[] = { "Never: runs on through the song", "At the start of each pattern", "On every note of its track" };
        for (int i = 0; i < 3; ++i) m.addItem (n[i], true, l->restart == i, [this, i] { change ([i] (Lfo& x) { x.restart = i; if (i != lfoNote) x.once = false; }); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (restart));
    };
    onceB.setTooltip ("Plays through one time for each note and stays at its end, like an envelope you drew"); onceB.onClick = [this] { change ([] (Lfo& x) { x.once = ! x.once; if (x.once) x.restart = lfoNote; }); };
    link.setTooltip ("Then click any control: a volume, an effect, a synth, a plug-in's knob"); link.onClick = [this] { if (p.linkLfo >= 0) p.linkLfo = -1; else targetMenu(); refresh(); };
    more.onClick = [this]
    {
        PopupMenu m; const auto* l = lfo(); if (l == nullptr) return;
        m.addItem ("Rename...", [this] { if (lfo()) ask ("LFO", "Name", lfo()->name, [this] (String t) { change ([t] (Lfo& x) { x.name = t.trim().substring (0, 40); }); }); });
        m.addItem ("Save this shape...", [this] { if (lfo()) ask ("Save the shape", "It is then under My shapes in every song", lfo()->shape.name, [this] (String t) { t = juce::File::createLegalFileName (t.trim()); if (t.isEmpty() || lfo() == nullptr) return; shapeFolder().createDirectory(); shapeFolder().getChildFile (t + ".shape").replaceWithText (lfoShapeText (lfo()->shape)); change ([t] (Lfo& x) { x.shape.name = t; }); }); });
        m.addSeparator(); m.addItem ("Duplicate", p.song().lfos.size() < (size_t) kLfos, false, [this] { p.edit ([this] (Song& s) { if (p.lfoSel < (int) s.lfos.size()) { auto x = s.lfos[(size_t) p.lfoSel]; x.to.clear(); s.lfos.push_back (x); } }); p.lfoSel = (int) p.song().lfos.size() - 1; refresh(); });
        m.addItem ("Delete this LFO", [this] { p.linkLfo = -1; p.edit ([this] (Song& s) { if (p.lfoSel < (int) s.lfos.size()) s.lfos.erase (s.lfos.begin() + p.lfoSel); else return;
            const int gone = p.lfoSel; auto moved = [gone] (int key) { if (! isLfoKey (key)) return key; const int n = (key - kLfoKey) / kLfoParts; return n == gone ? -1 : n > gone ? key - kLfoParts : key; }; // the ones after it have another number now
            for (auto& l : s.lfos) { for (auto& x : l.to) x.key = moved (x.key); std::erase_if (l.to, [] (auto& x) { return x.key < 0; }); }
            for (auto& ref : s.patterns) { std::shared_ptr<Pattern> q; for (int t = 0; t < kTracks; ++t) for (int n = gone; n < kLfos; ++n) for (int part = 0; part < kLfoParts; ++part) if (const int key = lfoKey (n, part); ! std::as_const (ref->tracks[(size_t) t].curves)[key].empty()) { if (! q) q = std::make_shared<Pattern> (*ref); auto& c = q->tracks[(size_t) t].curves; const auto kept = std::as_const (c)[key]; c.erase (key); if (n > gone) c[key - kLfoParts] = kept; } if (q) ref = q; } }); p.lfoSel = std::max (0, std::min (p.lfoSel, (int) p.song().lfos.size() - 1)); refresh(); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (more));
    };
    auto knob = [&] (Knob& k, const char* n, std::function<String (float)> text, float reset, std::function<void (Lfo&, float)> set) { addAndMakeVisible (k); k.name = n; k.text = std::move (text); k.reset = reset; k.nameW = 58; k.valueW = 70; k.onTouch = [this] (bool d) { if (d) p.pushUndo(); }; k.onChange = [this, set] (float v) { change ([&] (Lfo& l) { set (l, v); }, false); }; };
    auto pct = [] (float v) { return String (juce::roundToInt (v * 100)) + "%"; };
    knob (open, "Open", pct, 1, [] (Lfo& l, float v) { l.shape.gate = std::max (0.02f, v); }); knob (fall, "Fall", pct, 0, [] (Lfo& l, float v) { l.shape.fall = v; }); knob (swing, "Swing", pct, 0, [] (Lfo& l, float v) { l.shape.swing = v; });
    knob (smooth, "Smooth", [] (float v) { Lfo l; l.smooth = v; const float ms = l.smoothMs(); return ms <= 0 ? String ("off") : String (ms, ms < 10 ? 1 : 0) + " ms"; }, 0.1f, [] (Lfo& l, float v) { l.smooth = v; });
    knob (phase, "Shift", pct, 0, [] (Lfo& l, float v) { l.phase = v; }); knob (speed, "Speed", [] (float v) { const float h = 0.02f * std::pow (2000.0f, v); return String (h, h < 1 ? 2 : 1) + " Hz"; }, 0.515f, [] (Lfo& l, float v) { l.hz = 0.02f * std::pow (2000.0f, v); });
    knob (amount, "Amount", pct, 1, [] (Lfo& l, float v) { l.amount = v; }); knob (times, "Rate", [] (float v) { return "x" + String (lfoTimes (v), 2); }, 0.5f, [] (Lfo& l, float v) { l.speed = v; }); amount.setTooltip ("How far it takes its controls from where they are set. Alt+click to automate it"); times.setTooltip ("Slower or faster than it is set, from an eighth to eight times. Alt+click to automate it"); times.centred = true;
    amount.onMenu = [this] { if (onAutomate) onAutomate (lfoKey (p.lfoSel, lfoAmount)); }; times.onMenu = [this] { if (onAutomate) onAutomate (lfoKey (p.lfoSel, lfoSpeed)); }; onB.setTooltip ("Off leaves everything it moves where the controls are set. The A beside it: switch it on and off along the song"); cue.setTooltip ("Shows a lane on this track where you draw when this LFO is on: up is on, down is off"); cue.onClick = [this] { if (onAutomate) onAutomate (lfoKey (p.lfoSel, lfoOn)); };
    open.setTooltip ("How much of each step is open"); fall.setTooltip ("How far each step dies away while it is open"); swing.setTooltip ("How late every second step comes"); smooth.setTooltip ("Rounds the corners. Turn it up if a hard gate clicks"); phase.setTooltip ("Starts part of the way through the shape");
}
const Lfo* LfoView::lfo() const { const auto& v = p.song().lfos; return p.lfoSel >= 0 && p.lfoSel < (int) v.size() ? &v[(size_t) p.lfoSel] : nullptr; }
void LfoView::change (const std::function<void (Lfo&)>& f, bool undoable) { p.edit ([&] (Song& s) { if (p.lfoSel >= 0 && p.lfoSel < (int) s.lfos.size()) f (s.lfos[(size_t) p.lfoSel]); }, undoable); refresh(); }

void LfoView::useShape (LfoShape s) { change ([&] (Lfo& l) { l.shape = std::move (s); }); }
static std::vector<LfoShape> myShapes()
{
    std::vector<LfoShape> r; auto files = shapeFolder().findChildFiles (juce::File::findFiles, false, "*.shape"); files.sort(); for (auto& f : files) { LfoShape s; s.name = f.getFileNameWithoutExtension(); if (readLfoShape (f.loadFileAsString(), s)) r.push_back (s); } return r;
}
void LfoView::shapeMenu()
{
    PopupMenu m; const auto* l = lfo(); if (l == nullptr) return; const auto now = l->shape.name;
    for (auto& g : lfoPresets()) { PopupMenu s; bool here = false; for (auto& x : g.second) { here |= x.name == now; s.addItem (x.name, true, x.name == now, [this, x] { useShape (x); }); } m.addSubMenu (g.first, s, true, nullptr, here); }
    PopupMenu mine; for (auto& x : myShapes()) mine.addItem (x.name, true, x.name == now, [this, x] { useShape (x); }); m.addSeparator(); m.addSubMenu ("My shapes", mine, mine.getNumItems() > 0);
    m.addSeparator(); m.addItem ("Upside down", [this] { change ([] (Lfo& x) { for (auto& v : x.shape.step) v = 1 - v; for (auto& q : x.shape.point) q.y = 1 - q.y; }); });
    m.addItem ("Backwards", [this] { change ([] (Lfo& x) { std::reverse (x.shape.step.begin(), x.shape.step.end()); auto& q = x.shape.point; std::reverse (q.begin(), q.end()); for (auto& a : q) a.x = 1 - a.x; for (size_t i = 0; i + 1 < q.size(); ++i) q[i].bend = -q[i + 1].bend; }); });
    m.addItem ("Random", [this] { change ([] (Lfo& x) { auto& r = juce::Random::getSystemRandom(); for (auto& v : x.shape.step) v = r.nextFloat() < 0.35f ? 0.0f : r.nextFloat() < 0.6f ? 1.0f : r.nextFloat(); for (auto& q : x.shape.point) q.y = r.nextFloat(); }); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (shapeB));
}
void LfoView::nextShape (int by)
{
    const auto* l = lfo(); if (l == nullptr) return; std::vector<LfoShape> all; for (auto& g : lfoPresets()) for (auto& x : g.second) all.push_back (x); for (auto& x : myShapes()) all.push_back (x);
    int at = by > 0 ? -1 : 0; for (size_t i = 0; i < all.size(); ++i) if (all[i].name == l->shape.name) at = (int) i; const int n = (int) all.size(); useShape (all[(size_t) ((at + by + n) % n)]);
}
void LfoView::targetMenu()
{
    if (lfo() == nullptr) return; PopupMenu m; const int k = p.lfoSel; m.addItem ("Click the control it should move", [this, k] { p.linkLfo = k; refresh(); }); m.addSeparator();
    auto item = [&] (PopupMenu& to, int t, int key, const String& name) { to.addItem (name, [this, k, t, key] { p.addLfoTarget (k, t, key); refresh(); }); };
    const auto& s = p.song(); auto effects = [&] (PopupMenu& to, int t, const FxChain& c, const String& where) // every effect with all it can be told
    {
        for (auto& x : c) { PopupMenu q; if (x.plugin) { for (int n = 0; n < (int) std::min<size_t> (kPlugKnobs, x.plugin->knobs.size()); ++n) item (q, t, fxKey (x.id, plugSlot (n)), x.plugin->knobs[(size_t) n].name); item (q, t, fxKey (x.id, kMix), "Mix"); } else for (int n = 0; n < fxIds (x.type) * 8; ++n) if (const auto info = p.keyInfo (t, fxKey (x.id, n)); info.exists && info.name.trim() != fxSpec (x.type).name) item (q, t, fxKey (x.id, n), info.name.substring (String (fxSpec (x.type).name).length()).trim()); to.addSubMenu ((x.plugin ? x.plugin->name : String (fxSpec (x.type).name)) + where, q, q.getNumItems() > 0); }
    };
    auto track = [&] (PopupMenu& to, int t)
    {
        for (int q : { (int) pVolume, (int) pPan, (int) pPitch, (int) pCutoff, (int) pReso, (int) pWidth }) item (to, t, q, p.keyInfo (t, q).name); bool any = false; for (int c = kNoteChain; c < kPaths; ++c) any |= ! s.chain (t, c).empty(); if (any) to.addSectionHeader ("Its effects"); for (int c = kNoteChain; c < kPaths; ++c) effects (to, t, s.chain (t, c), c == 0 ? String() : "  (" + chainName (c) + ")");
    };
    const int now = p.ui.track; if (s.has (now)) { m.addSectionHeader (s.tracks[(size_t) now].name + ", the track you are on"); track (m, now); } m.addSectionHeader ("Everything else");
    PopupMenu others; for (int t : s.layout) if (t != now) { PopupMenu q; track (q, t); others.addSubMenu (String (s.posOf (t) + 1) + "  " + s.tracks[(size_t) t].name, q); } m.addSubMenu ("Other tracks", others, others.getNumItems() > 0);
    PopupMenu made; for (int n = 0; n < (int) s.instruments.size(); ++n) if (const auto& in = s.instruments[(size_t) n]; in && in->plugin) { PopupMenu q; for (int z = 0; z < (int) std::min<size_t> (kPlugKnobs, in->plugin->knobs.size()); ++z) item (q, now, synKey (n, z / 6, z % 6), in->plugin->knobs[(size_t) z].name); made.addSubMenu (in->name, q, q.getNumItems() > 0); } m.addSubMenu ("Instruments (Pd, Csound, VST3)", made, made.getNumItems() > 0);
    { PopupMenu q; for (int n = 0; n < (int) s.instruments.size(); ++n) if (s.instruments[(size_t) n]) item (q, now, routeKey (n), s.instruments[(size_t) n]->name); m.addSubMenu ("The channel an instrument plays on", q, q.getNumItems() > 0); }
    { PopupMenu smp; for (int n = 0; n < (int) s.instruments.size(); ++n) if (const auto& in = s.instruments[(size_t) n]; in) { PopupMenu q; static const char* const what[] = { "Start", "End", "Loop start", "Loop end" }; for (int w = 0; w < 4; ++w) if (pointsOf (s.instruments, pointKey (n, w))) item (q, now, pointKey (n, w), what[w]); if (in->rack) for (int c = 0; c < kPads; ++c) if (pointsOf (s.instruments, padPointKey (n, c, 0))) { PopupMenu z; for (int w = 0; w < 2; ++w) item (z, now, padPointKey (n, c, w), what[w]); q.addSubMenu ("Pad " + String (c + 1) + "  " + in->rack->pads[(size_t) c].name, z); } if (q.getNumItems() > 0) smp.addSubMenu (in->name, q); } m.addSubMenu ("Samples: start, end, loop", smp, smp.getNumItems() > 0); }
    PopupMenu pads; for (auto& [c, x] : s.padFx) if (! x.empty()) { PopupMenu q; effects (q, 0, x, {}); const auto& is = s.instruments; const auto slot = (size_t) ((c - kPadChain) / 64); pads.addSubMenu ((slot < is.size() && is[slot] ? is[slot]->name + ", " : String()) + chainName (c), q); } if (pads.getNumItems() > 0) m.addSubMenu ("Drum pads", pads);
    PopupMenu ls; for (int n = 0; n < (int) s.lfos.size(); ++n) { PopupMenu q; if (n != k) item (q, 0, lfoKey (n, lfoOn), "On or off"); item (q, 0, lfoKey (n, lfoSpeed), "Speed"); item (q, 0, lfoKey (n, lfoAmount), "Amount"); ls.addSubMenu ("LFO " + String (n + 1) + "  " + s.lfos[(size_t) n].name + (n == k ? "  (this one)" : ""), q); } m.addSubMenu ("LFOs", ls);
    PopupMenu gs; for (int g = 0; g < kGroups; ++g) if (s.groups[(size_t) g].used) { PopupMenu q; item (q, 0, kGroupVolKey + g, "Volume"); effects (q, 0, s.groups[(size_t) g].fx, {}); gs.addSubMenu (s.groups[(size_t) g].name, q); } if (gs.getNumItems() > 0) m.addSubMenu ("Groups", gs);
    PopupMenu r; for (int n = 0; n < kReturns; ++n) { PopupMenu q; item (q, 0, kReturnVolKey + n, "Volume"); effects (q, 0, s.returns[(size_t) n].fx, {}); r.addSubMenu ("Return " + String (n + 1), q); } m.addSubMenu ("Returns", r); PopupMenu ms; item (ms, 0, kMasterVolKey, "Volume"); effects (ms, 0, s.master.fx, {}); m.addSubMenu ("Master", ms);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (link));
}

struct LfoView::Row : juce::Component
{
    Row (LfoView& v, int k) : view (v), index (k)
    {
        for (auto* n : { &from, &to }) { addAndMakeVisible (n); n->nameW = 58; n->valueW = 84; n->onTouch = [this] (bool d) { if (d) view.p.pushUndo(); }; } from.name = "Lowest"; to.name = "Highest"; from.reset = 0; to.reset = 1; from.setTooltip ("Where the control is when the shape is at the bottom. Double-click the number to type one"); to.setTooltip ("Where the control is when the shape is at the top. It may be below the other one, which turns the shape over");
        from.onChange = [this] (float x) { set ([x] (LfoTarget& t) { t.from = x; }); }; to.onChange = [this] (float x) { set ([x] (LfoTarget& t) { t.to = x; }); };
        addAndMakeVisible (onB); addAndMakeVisible (gone); onB.onClick = [this] { set ([] (LfoTarget& t) { t.on = ! t.on; }); }; gone.setTooltip ("Stop moving this control"); gone.onClick = [this] { juce::MessageManager::callAsync ([v = juce::Component::SafePointer<LfoView> (&view), i = index] { if (v) v->change ([i] (Lfo& l) { if (i < (int) l.to.size()) l.to.erase (l.to.begin() + i); }); }); };
    }
    void set (const std::function<void (LfoTarget&)>& f) { view.change ([&] (Lfo& l) { if (index < (int) l.to.size()) f (l.to[(size_t) index]); }, false); }
    void update()
    {
        const auto* l = view.lfo(); if (l == nullptr || index >= (int) l->to.size()) return; const auto& t = l->to[(size_t) index]; auto& p = view.p; const auto k = p.keyInfo (t.track, t.key);
        const String n = ! k.exists ? String ("(no longer there)") : t.key < kParams || isFxKey (t.key) ? p.whereIs (t.track, t.key) + ":  " + k.name : k.name; if (n != name) { name = n; repaint(); }
        for (auto* x : { &from, &to }) if (! x->text) x->text = [this] (float v) { const auto* q = view.lfo(); return q && index < (int) q->to.size() ? view.p.keyText (q->to[(size_t) index].key, v) : String(); };
        if (t.key != key) { key = t.key; from.repaint(); to.repaint(); } if (! from.held) from.set (t.from); if (! to.held) to.set (t.to); onB.setToggleState (t.on, juce::dontSendNotification); now = t.on && p.engine.lfoDepth[(size_t) p.lfoSel] > 0 ? t.from + (t.to - t.from) * p.engine.lfoValue[(size_t) p.lfoSel] : -1; repaint (0, getHeight() - 5, getWidth(), 4);
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (col::raised.darker (0.45f)); g.fillRoundedRectangle (getLocalBounds().withTrimmedBottom (4).toFloat(), 3); g.setColour (col::text); g.setFont (sans (13, true)); g.drawText (name, getLocalBounds().removeFromTop (26).withTrimmedLeft (8).withTrimmedRight (84), juce::Justification::centredLeft);
        if (now >= 0) { const auto r = Rectangle<float> (8, (float) getHeight() - 8, (float) getWidth() - 16, 2); g.setColour (col::line); g.fillRect (r); g.setColour (col::vol); g.fillRect (r.getX() + now * r.getWidth() - 3, r.getY() - 1, 6.0f, 4.0f); }
    }
    void resized() override { auto r = getLocalBounds().reduced (6, 2); auto a = r.removeFromTop (24); gone.setBounds (a.removeFromRight (24)); a.removeFromRight (3); onB.setBounds (a.removeFromRight (40)); r.removeFromTop (2); from.setBounds (r.removeFromTop (kRowSmall)); to.setBounds (r.removeFromTop (kRowSmall)); }
    static constexpr int kHeight = 88; LfoView& view; int index, key = -1; float now = -1; String name; Knob from, to; Btn onB { "On" }, gone { "x" };
};

LfoView::~LfoView() = default;
void LfoView::refresh()
{
    const int n = (int) p.song().lfos.size(); if (p.lfoSel >= n) p.lfoSel = std::max (0, n - 1); while (picks.size() > n) picks.removeLast(); while (picks.size() < n) { auto* b = picks.add (new Btn ("")); const int k = picks.size() - 1; b->onClick = [this, k] { p.lfoSel = k; if (p.linkLfo >= 0) p.linkLfo = k; refresh(); }; addAndMakeVisible (b); }
    for (int i = 0; i < n; ++i) { picks[i]->setButtonText (String (i + 1)); picks[i]->setTooltip (p.song().lfos[(size_t) i].name); picks[i]->setToggleState (i == p.lfoSel, juce::dontSendNotification); picks[i]->setColour (Btn::textColourOffId, p.song().lfos[(size_t) i].on && ! p.song().lfos[(size_t) i].to.empty() ? col::vol : col::dim); }
    const auto* l = lfo(); const bool any = l != nullptr; add.setButtonText (any ? "+ LFO" : "Make an LFO"); add.setEnabled (n < kLfos);
    for (juce::Component* c : { (juce::Component*) &onB, (juce::Component*) &more, (juce::Component*) &shapeB, (juce::Component*) &prev, (juce::Component*) &next, (juce::Component*) &stepsB, (juce::Component*) &lineB, (juce::Component*) &count, (juce::Component*) &length, (juce::Component*) &clock, (juce::Component*) &restart, (juce::Component*) &onceB, (juce::Component*) &link, (juce::Component*) &canvas, (juce::Component*) &port, (juce::Component*) &smooth, (juce::Component*) &phase, (juce::Component*) &amount, (juce::Component*) &times, (juce::Component*) &cue }) c->setVisible (any);
    for (auto* k : { &open, &fall, &swing }) k->setVisible (any && l->shape.steps); speed.setVisible (any && l->free); if (! any) { rows.clear(); resized(); repaint(); return; }
    auto on = [] (Btn& b, bool v) { b.setToggleState (v, juce::dontSendNotification); }; on (onB, l->on); onB.setButtonText (l->on ? "On" : "Off"); shapeB.setButtonText (l->shape.name.isEmpty() ? String ("Choose a shape") : l->shape.name); on (stepsB, l->shape.steps); on (lineB, ! l->shape.steps); on (onceB, l->once); onceB.setVisible (l->restart == lfoNote);
    count.setButtonText (l->shape.steps ? "Cells: " + String (l->shape.step.size()) : snap ? "Snap to " + String (snap) : String ("No snap")); length.setButtonText (l->free ? String ("Free speed") : lengthText (l->length, p.song().lpb)); clock.setButtonText (l->clock < 0 || ! p.song().has (l->clock) ? String ("Master clock") : p.song().tracks[(size_t) l->clock].name + "'s clock");
    restart.setButtonText (l->restart == lfoRunsOn ? "Runs on" : l->restart == lfoPattern ? "Restarts each pattern" : "Restarts on notes"); const bool linking = p.linkLfo >= 0; link.setButtonText (linking ? "Now click a control. Click here to stop" : "+ Control to move"); on (link, linking);
    for (auto& [k, v] : { std::pair<Knob*, float> { &open, l->shape.gate }, { &fall, l->shape.fall }, { &swing, l->shape.swing }, { &smooth, l->smooth }, { &amount, l->amount }, { &times, l->speed }, { &phase, l->phase }, { &speed, std::log (l->hz / 0.02f) / std::log (2000.0f) } }) if (! k->held) k->set (v);
    while (rows.size() > (int) l->to.size()) rows.removeLast(); while (rows.size() < (int) l->to.size()) list.addAndMakeVisible (rows.add (new Row (*this, rows.size()))); for (auto* r : rows) r->update(); resized(); canvas.repaint(); repaint();
}
void LfoView::tick() { if (lfo() == nullptr) return; for (auto* r : rows) r->update(); canvas.repaint(); if ((p.linkLfo >= 0) != link.getToggleState() || rows.size() != (int) lfo()->to.size()) refresh(); }
void LfoView::resized()
{
    auto r = getLocalBounds().reduced (8, 4); { auto a = r.removeFromTop (28); if (picks.isEmpty()) { add.setBounds (a.removeFromLeft (120)); return; } const int w = std::min (32, (a.getWidth() - 66) / picks.size() - 2); for (auto* b : picks) { b->setBounds (a.removeFromLeft (w)); a.removeFromLeft (2); } a.removeFromLeft (4); add.setBounds (a.removeFromLeft (58)); }
    r.removeFromTop (6); { auto a = r.removeFromTop (26); prev.setBounds (a.removeFromLeft (26)); a.removeFromLeft (3); more.setBounds (a.removeFromRight (30)); a.removeFromRight (3); cue.setBounds (a.removeFromRight (24)); a.removeFromRight (2); onB.setBounds (a.removeFromRight (44)); a.removeFromRight (3); next.setBounds (a.removeFromRight (26)); a.removeFromRight (3); shapeB.setBounds (a); }
    r.removeFromTop (4); canvas.setBounds (r.removeFromTop (juce::jlimit (90, 170, r.getHeight() / 4))); r.removeFromTop (18);
    { auto a = r.removeFromTop (26); stepsB.setBounds (a.removeFromLeft (60)); a.removeFromLeft (3); lineB.setBounds (a.removeFromLeft (60)); a.removeFromLeft (3); count.setBounds (a.removeFromLeft (84)); a.removeFromLeft (3); length.setBounds (a); }
    r.removeFromTop (3); { auto a = r.removeFromTop (26); const bool o = onceB.isVisible(); if (o) { onceB.setBounds (a.removeFromRight (54)); a.removeFromRight (3); } clock.setBounds (a.removeFromLeft (a.getWidth() / 2 - 2)); a.removeFromLeft (3); restart.setBounds (a); } r.removeFromTop (5);
    std::vector<Knob*> ks; for (auto* k : { &open, &fall, &swing, &smooth, &phase, &speed, &amount, &times }) if (k->isVisible()) ks.push_back (k); for (size_t i = 0; i < ks.size(); i += 2) { auto a = r.removeFromTop (kRowSmall); ks[i]->setBounds (a.removeFromLeft (a.getWidth() / 2 - 3)); a.removeFromLeft (6); if (i + 1 < ks.size()) ks[i + 1]->setBounds (a); }
    r.removeFromTop (6); link.setBounds (r.removeFromTop (28)); r.removeFromTop (5); port.setBounds (r); const int w = port.getWidth() - 10; int y = 0; for (auto* x : rows) { x->setBounds (0, y, w, Row::kHeight - 2); y += Row::kHeight; } list.setSize (std::max (1, w), std::max (1, y));
}
void LfoView::paint (juce::Graphics& g)
{
    g.fillAll (col::panel); g.setFont (sans (12)); g.setColour (col::dim); const auto* l = lfo();
    if (l == nullptr) { g.setFont (sans (14)); g.drawFittedText ("An LFO moves controls for you: a trance gate on a volume, a wobble on a filter, a slow rise over eight bars. Make one here, or Alt+click any control and choose LFO.", getLocalBounds().reduced (12).withTrimmedTop (32).removeFromTop (110), juce::Justification::topLeft, 6); return; }
    g.drawText (l->shape.steps ? "Drag across to draw. Click a full cell to shut it. Shift for fine heights" : "Click to add a point, drag it. Double-click removes. Drag a line up or down to bend it", canvas.getBounds().withY (canvas.getBottom() + 1).withHeight (16), juce::Justification::centredLeft);
    if (l->to.empty()) g.drawFittedText ("It moves nothing yet.", port.getBounds().removeFromTop (20), juce::Justification::centredLeft, 1);
}

// ---- the drawing
Rectangle<float> LfoView::Canvas::area() const { return getLocalBounds().toFloat().reduced (6, 8); }
void LfoView::Canvas::paint (juce::Graphics& g)
{
    g.setColour (juce::Colour (0xff101113)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 3); const auto* l = view.lfo(); if (l == nullptr) return; const auto a = area(); const auto& s = l->shape; const int cells = s.steps ? (int) s.step.size() : view.snap ? view.snap : 4, beat = s.steps ? (cells % 3 == 0 && cells % 4 ? 3 : 4) : cells % 3 == 0 ? 3 : 4;
    for (int i = 0; i <= cells; ++i) { g.setColour (col::line.withAlpha (i % beat ? 0.25f : 0.7f)); g.fillRect (a.getX() + a.getWidth() * (float) i / (float) cells, a.getY(), 1.0f, a.getHeight()); } g.setColour (col::line.withAlpha (0.3f)); for (int i = 0; i <= 4; ++i) g.fillRect (a.getX(), a.getY() + a.getHeight() * (float) i / 4, a.getWidth(), 1.0f);
    const auto ink = l->on ? col::blue : col::dim; juce::Path line; const int w = (int) a.getWidth() * 2; for (int i = 0; i <= w; ++i) { const float x = a.getX() + (float) i / 2, y = a.getBottom() - s.at ((double) i / w) * a.getHeight(); if (i == 0) line.startNewSubPath (x, y); else line.lineTo (x, y); }
    auto fill = line; fill.lineTo (a.getRight(), a.getBottom()); fill.lineTo (a.getX(), a.getBottom()); fill.closeSubPath(); g.setColour (ink.withAlpha (0.28f)); g.fillPath (fill); g.setColour (ink); g.strokePath (line, juce::PathStrokeType (2.0f));
    if (! s.steps) for (size_t i = 0; i < s.point.size(); ++i) { const auto c = spot (s.point[i]); g.setColour ((int) i == hold ? juce::Colours::white : ink.brighter (0.4f)); g.fillEllipse (Rectangle<float> (10, 10).withCentre (c)); g.setColour (juce::Colour (0xff101113)); g.fillEllipse (Rectangle<float> (4, 4).withCentre (c)); }
    const auto k = (size_t) view.p.lfoSel; if (l->on) { double x = view.p.engine.lfoPlace[k]; if (! l->once) { x += l->phase; x -= std::floor (x); } const float px = a.getX() + (float) x * a.getWidth(); g.setColour (col::vol.withAlpha (0.7f)); g.fillRect (px, a.getY(), 1.5f, a.getHeight()); g.fillEllipse (Rectangle<float> (8, 8).withCentre ({ px, a.getBottom() - view.p.engine.lfoValue[k] * a.getHeight() })); }
}
juce::Point<float> LfoView::Canvas::spot (const LfoPoint& q) const { const auto a = area(); return { a.getX() + q.x * a.getWidth(), a.getBottom() - q.y * a.getHeight() }; }
void LfoView::Canvas::draw (juce::Point<float> at, bool fine)
{
    const auto a = area(); const auto* l = view.lfo(); if (l == nullptr) return; const int n = (int) l->shape.step.size(); float y = juce::jlimit (0.0f, 1.0f, (a.getBottom() - at.y) / a.getHeight()); if (! fine) y = y > 0.9f ? 1.0f : y < 0.1f ? 0.0f : std::round (y * 20) / 20; if (shutting) y = 0;
    const int i = juce::jlimit (0, n - 1, (int) ((at.x - a.getX()) / a.getWidth() * (float) n)), j = lastStep < 0 ? i : lastStep; lastStep = i; view.change ([=] (Lfo& x) { for (int k = std::min (i, j); k <= std::max (i, j) && k < (int) x.shape.step.size(); ++k) x.shape.step[(size_t) k] = y; x.shape.name = {}; }, false);
}
void LfoView::Canvas::mouseDown (const juce::MouseEvent& e)
{
    const auto* l = view.lfo(); if (l == nullptr) return; view.p.pushUndo(); hold = bending = lastStep = -1; const auto a = area();
    if (l->shape.steps) { const int n = (int) l->shape.step.size(), i = juce::jlimit (0, n - 1, (int) ((e.position.x - a.getX()) / a.getWidth() * (float) n)); shutting = e.mods.isPopupMenu() || (l->shape.step[(size_t) i] > 0.97f && e.position.y < a.getY() + a.getHeight() * 0.5f); draw (e.position, e.mods.isShiftDown()); return; }
    const auto& ps = l->shape.point; float best = 12; for (size_t i = 0; i < ps.size(); ++i) if (const float d = spot (ps[i]).getDistanceFrom (e.position); d < best) { best = d; hold = (int) i; }
    if (hold >= 0) { if (e.mods.isPopupMenu()) mouseDoubleClick (e); return; }
    const float x = juce::jlimit (0.0f, 1.0f, (e.position.x - a.getX()) / a.getWidth()), y = l->shape.at (x), py = a.getBottom() - y * a.getHeight(); int seg = 0; while (seg + 2 < (int) ps.size() && ps[(size_t) seg + 1].x <= x) ++seg;
    if (std::abs (py - e.position.y) < 9 && std::abs (ps[(size_t) seg].y - ps[(size_t) seg + 1].y) > 0.02f) { bending = seg; bendFrom = ps[(size_t) seg].bend; return; }
    if (ps.size() >= 250) return; float px = x; if (view.snap && ! e.mods.isShiftDown()) px = std::round (x * (float) view.snap) / (float) view.snap; const float v = juce::jlimit (0.0f, 1.0f, (a.getBottom() - e.position.y) / a.getHeight());
    view.change ([&] (Lfo& q) { auto& c = q.shape.point; c.insert (c.begin() + seg + 1, { juce::jlimit (c[(size_t) seg].x, c[(size_t) seg + 1].x, px), v, 0 }); q.shape.name = {}; }, false); hold = seg + 1; repaint();
}
void LfoView::Canvas::mouseDrag (const juce::MouseEvent& e)
{
    const auto* l = view.lfo(); if (l == nullptr) return; if (l->shape.steps) { draw (e.position, e.mods.isShiftDown()); return; } const auto a = area();
    if (bending >= 0) { const int i = bending; view.change ([&] (Lfo& q) { auto& c = q.shape.point; if (i + 1 >= (int) c.size()) return; const float up = c[(size_t) i + 1].y >= c[(size_t) i].y ? 1.0f : -1.0f; c[(size_t) i].bend = juce::jlimit (-1.0f, 1.0f, bendFrom + up * (float) e.getDistanceFromDragStartY() / 90); q.shape.name = {}; }, false); return; }
    if (hold < 0) return; const int i = hold; float x = (e.position.x - a.getX()) / a.getWidth(); if (view.snap && ! e.mods.isShiftDown()) x = std::round (x * (float) view.snap) / (float) view.snap; const float y = juce::jlimit (0.0f, 1.0f, (a.getBottom() - e.position.y) / a.getHeight());
    view.change ([&] (Lfo& q) { auto& c = q.shape.point; const int n = (int) c.size(); if (i >= n) return; c[(size_t) i].x = i == 0 ? 0.0f : i == n - 1 ? 1.0f : juce::jlimit (c[(size_t) i - 1].x, c[(size_t) i + 1].x, x); c[(size_t) i].y = y; q.shape.name = {}; }, false);
}
void LfoView::Canvas::mouseUp (const juce::MouseEvent&) { hold = bending = lastStep = -1; shutting = false; repaint(); }
void LfoView::Canvas::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto* l = view.lfo(); if (l == nullptr || l->shape.steps) return; const auto& ps = l->shape.point; for (size_t i = 1; i + 1 < ps.size(); ++i) if (spot (ps[i]).getDistanceFrom (e.position) < 12) { view.change ([i] (Lfo& q) { q.shape.point.erase (q.shape.point.begin() + (long) i); q.shape.name = {}; }, false); hold = -1; return; }
}
