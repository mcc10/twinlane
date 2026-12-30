#include "Editor.h"
#include "Generators.h"
#include "GuitarHand.h"
#include "MidiIn.h"
#include "Roll.h"
using namespace tl; using juce::String; using juce::Rectangle; using juce::PopupMenu; using juce::Colour;

// The piano roll: the notes of the chosen channel in the pattern in view, pitch up and time across. It writes into the grid's own steps.
struct RollView : juce::Component, private juce::Timer, private juce::ScrollBar::Listener
{
    using Key = std::pair<int, int>; // line and column
    static constexpr int rulerH = 22, velH = 76, barH = 13;
    // In the Code page it shows a clip of the stack instead of the grid: which gives its channel and place there.
    std::function<std::pair<int, int>()> which; int clipLine = 0; bool inClip() const { return which != nullptr; } int chan() const { return inClip() ? which().first : p.ui.track; } int page() const { return inClip() ? which().second : p.patternIndex(); }
    const StackClip& part() const { static const StackClip none; const auto [c, r] = which(); const auto* x = c >= 0 && c < kTracks ? p.song().tracks[(size_t) c].code.part (r) : nullptr; return x != nullptr && ! x->sound ? *x : none; }
    explicit RollView (Processor& q, std::function<std::pair<int, int>()> w = {}) : which (std::move (w)), p (q)
    {
        for (auto* c : { (juce::Component*) &chanB, (juce::Component*) &prevB, (juce::Component*) &patB, (juce::Component*) &nextB, (juce::Component*) &instB, (juce::Component*) &snapB, (juce::Component*) &scaleB, (juce::Component*) &foldB, (juce::Component*) &othersB, (juce::Component*) &helpB, (juce::Component*) &hBar, (juce::Component*) &vBar }) addAndMakeVisible (c);
        setWantsKeyboardFocus (true); hBar.setAutoHide (false); vBar.setAutoHide (false); hBar.addListener (this); vBar.addListener (this);
        chanB.setTooltip ("The channel you see. It is the one chosen in the main window"); chanB.onClick = [this] { PopupMenu m; for (int t : p.song().layout) m.addItem (nameOf (t), true, t == p.ui.track, [this, t] { p.selectTrack (t); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (chanB)); };
        patB.setTooltip ("The pattern you see"); prevB.setTooltip ("The pattern before"); nextB.setTooltip ("The next pattern"); patB.onClick = [this] { PopupMenu m; const int n = (int) p.song().patterns.size(); for (int i = 0; i < std::min (n, 200); ++i) m.addItem ("Pattern " + String (i + 1), true, i == p.patternIndex(), [this, i] { go (i); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (patB)); }; prevB.onClick = [this] { go (p.patternIndex() - 1); }; nextB.onClick = [this] { go (p.patternIndex() + 1); };
        instB.setTooltip ("The instrument that new notes get"); instB.onClick = [this] { PopupMenu m; const auto& v = p.song().instruments; for (int i = 0; i < (int) v.size(); ++i) if (v[(size_t) i]) m.addItem (instText (i), true, i == inst, [this, i] { p.selectInstrument (i); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (instB)); };
        snapB.setTooltip ("What notes jump to as you draw and move them. Hold Alt to be free of it"); snapB.onClick = [this] { PopupMenu m; const auto v = snaps(); for (int i = 0; i < (int) v.size(); ++i) m.addItem (v[(size_t) i].first, true, i == snap, [this, i] { snap = i; settings().setValue ("rollSnap", i); repaint(); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (snapB)); };
        scaleB.setTooltip ("Darkens the notes outside a scale. You can still use them"); scaleB.onClick = [this] { scaleMenu(); };
        foldB.setTooltip ("Shows only the rows that have notes"); foldB.onClick = [this] { fold = ! fold; settings().setValue ("rollFold", fold); seenKey = {}; }; othersB.setTooltip ("Shows the notes of the other channels in grey, to write against"); othersB.onClick = [this] { others = ! others; settings().setValue ("rollOthers", others); repaint(); };
        helpB.onClick = [this] { tell ("Piano roll", "Click an empty place: a note. Drag as you click: its length.\nDrag a note to move it, or its right end to make it longer.\nRight-click a note, or drag over several with the right button: delete.\nShift+drag: choose several. Ctrl+drag: copies.\nBelow: drag up and down for how hard each note is played.\n\nArrows move what is chosen (Shift+up or down: an octave). Q puts it on the snap. Ctrl+A, C, X, V, D and Z work as usual. Space plays.\n\nWheel: up and down. Shift+wheel: sideways. Ctrl+wheel: wider or narrower. Alt+wheel: higher or lower rows."); };
        const auto& s = settings(); snap = s.getIntValue ("rollSnap", 2); fold = s.getBoolValue ("rollFold"); others = s.getBoolValue ("rollOthers"); root = juce::jlimit (-1, 11, s.getIntValue ("rollRoot", -1)); scale = s.getIntValue ("rollScale"); rowH = juce::jlimit (8, 30, s.getIntValue ("rollRow", 14)); setSize (1000, 620); makeRows(); startTimerHz (30); timerCallback();
    }
    ~RollView() override { hear (-1); } void lookAndFeelChanged() override { if (inClip() && isTimerRunning()) timerCallback(); } // another clip is shown

    // ---- what is there
    const Pattern& pat() const { return p.pattern(); } const PatternTrack& lane() const { return inClip() ? part().body : pat().tracks[(size_t) p.ui.track]; } int lines() const { return inClip() ? part().lines : pat().lines; } int lpb() const { return std::max (1, p.song().lpb); }
    String nameOf (int t) const { return String (p.song().posOf (t) + 1) + "  " + p.song().tracks[(size_t) t].name; } String instText (int i) const { const auto& v = p.song().instruments; return String (i).paddedLeft ('0', 2) + "  " + (i >= 0 && i < (int) v.size() && v[(size_t) i] ? v[(size_t) i]->name : String ("empty")); }
    const Instrument* rack() const { const auto& v = p.song().instruments; return inst >= 0 && inst < (int) v.size() && v[(size_t) inst] && v[(size_t) inst]->rack ? v[(size_t) inst].get() : nullptr; }
    std::vector<std::pair<String, double>> snaps() const { const double b = lpb(); return { { "Bar", b * std::max (0.25, p.song().sheet.beats * 4.0 / std::max (1, p.song().sheet.unit)) }, { "Beat", b }, { "Step", 1 }, { "Half a step", 0.5 }, { "Quarter of a step", 0.25 }, { "Beat in three", b / 3 }, { "Beat in six", b / 6 }, { "Beat in five", b / 5 }, { "Free", 0 } }; }
    double grid (bool free) const { const auto v = snaps(); return free ? 0 : v[(size_t) juce::jlimit (0, (int) v.size() - 1, snap)].second; } static double snapped (double x, double g) { return g > 0 ? std::floor (x / g + 1.0e-6) * g : x; } static double nearest (double x, double g) { return g > 0 ? std::round (x / g) * g : x; }
    void go (int i) { p.engine.songMode = false; p.engine.editPattern = juce::jlimit (0, (int) p.song().patterns.size() - 1, i); p.sendChangeMessage(); }
    void timerCallback() override
    {
        const std::array<const void*, 1> k { inClip() ? (const void*) &part() : p.song().patterns[(size_t) p.patternIndex()].get() }; const int t = chan(), pi = page(); if (t < 0 || t >= kTracks || ! p.song().has (t)) return; const bool elsewhere = t != track || pi != pattern; if (elsewhere || k != seenKey || p.ui.inst != seenInst)
        {
            if (elsewhere) { chosen.clear(); stroke = none; } notes = roll::notes (lane(), lines()); std::erase_if (chosen, [&] (auto& c) { return std::none_of (notes.begin(), notes.end(), [&] (auto& n) { return keyOf (n) == c; }); });
            if (elsewhere) { std::map<int, int> n; for (auto& x : notes) if (x.inst >= 0) ++n[x.inst]; if (n.empty()) for (auto& q : p.song().patterns) { for (auto& c : q->tracks[(size_t) t].cells) if (c.note >= 0 && c.inst >= 0) ++n[c.inst]; if (! n.empty()) break; } inst = p.ui.inst; int most = 0; for (auto& [i, c] : n) if (c > most) { most = c; inst = i; } } else if (p.ui.inst != seenInst) inst = p.ui.inst; const bool first = track < 0; track = t; pattern = pi; seenKey = k; seenInst = p.ui.inst; makeRows(); if (first || elsewhere) centre(); layBars(); repaint();
        }
        if (songWas != p.songsOpened) { songWas = p.songsOpened; track = -1; }
        chanB.setButtonText (nameOf (t)); patB.setButtonText ("Pattern " + String (pi + 1)); instB.setButtonText (instText (inst)); snapB.setButtonText ("Snap: " + snaps()[(size_t) juce::jlimit (0, 8, snap)].first.toLowerCase()); static const char* const names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; scaleB.setButtonText (root < 0 ? String ("Scale: off") : String (names[root]) + " " + genScales()[juce::jlimit (0, genScales().size() - 1, scale)]); foldB.setToggleState (fold, juce::dontSendNotification); othersB.setToggleState (others, juce::dontSendNotification); prevB.setEnabled (pi > 0); nextB.setEnabled (pi + 1 < (int) p.song().patterns.size());
        const double h = inClip() ? (p.engine.partRow[(size_t) t] == pi ? p.engine.partPos[(size_t) t].load() : -1) : p.engine.playing ? p.engine.trackLine[(size_t) t].load() : -1; if (h != head) { head = h; if (h >= 0 && stroke == none) { const double w = seenLines(); if (h < x0 || h > x0 + w) { x0 = juce::jlimit (0.0, std::max (0.0, lines() - w), h); layBars(); } } repaint(); }
        if (soundUntil != 0 && juce::Time::getMillisecondCounter() > soundUntil && stroke == none) hear (-1);
    }
    void makeRows()
    {
        rows.clear(); std::set<int> used; for (auto& n : notes) used.insert (n.cell.note); if (const auto* r = rack()) { std::set<int> had; for (int k = kPads; --k >= 0;) { const auto& x = r->rack->pads[(size_t) k]; const int n = r->rack->notes[(size_t) k]; if (n < 0 || (x.sample == nullptr && x.name.isEmpty() && used.count (n) == 0) || (fold && used.count (n) == 0)) continue; rows.push_back (n); had.insert (n); } for (int n : used) if (had.count (n) == 0) rows.insert (rows.begin(), n); if (rows.empty()) for (int k = 16; --k >= 0;) rows.push_back (r->rack->notes[(size_t) k]); }
        else { for (int n = 128; --n >= 0;) if (! fold || used.count (n)) rows.push_back (n); if (rows.empty()) for (int n = 72; n >= 48; --n) rows.push_back (n); }
    }
    void centre() { if (notes.empty()) { y0 = std::max (0, rowOf (72)) * rowH; } else { double m = 0; for (auto& n : notes) m += rowOf (n.cell.note); y0 = m / (double) notes.size() * rowH - area.getHeight() / 2.0; } x0 = 0; px = std::max (px, area.getWidth() / (double) lines()); if (! zoomed) px = juce::jlimit (6.0, 40.0, area.getWidth() / (double) std::max (1, lines())); clip(); }
    void clip() { x0 = juce::jlimit (0.0, std::max (0.0, lines() - seenLines()), x0); y0 = juce::jlimit (0.0, std::max (0.0, (double) rows.size() * rowH - area.getHeight()), y0); }
    double seenLines() const { return area.getWidth() / px; }

    // ---- places
    int keysW() const { return rack() ? 118 : 58; } int rowOf (int note) const { for (int i = 0; i < (int) rows.size(); ++i) if (rows[(size_t) i] == note) return i; for (int i = 0; i < (int) rows.size(); ++i) if (rows[(size_t) i] < note) return i; return (int) rows.size() - 1; }
    float xOf (double line) const { return (float) (area.getX() + (line - x0) * px); } double lineAt (int x) const { return x0 + (x - area.getX()) / px; } int yOf (int row) const { return area.getY() + row * rowH - (int) y0; } int rowAt (int y) const { return juce::jlimit (0, (int) rows.size() - 1, (int) std::floor ((y - area.getY() + y0) / rowH)); } int noteAt (int y) const { return rows[(size_t) rowAt (y)]; }
    static Key keyOf (const roll::Note& n) { return { n.line, n.col }; } bool drums() const { return rack() != nullptr; }
    double shownEnd (const roll::Note& n) const { return drums() && (n.open || n.cell.step.len <= 0) ? std::min (n.end, n.at + 1) : n.end; } // a hit has no length to speak of
    Rectangle<float> boxOf (const roll::Note& n, double dt = 0, int dRow = 0, double dl = 0) const { const int row = juce::jlimit (0, (int) rows.size() - 1, rowOf (n.cell.note) + dRow); const float a = xOf (n.at + dt), b = xOf (std::max (n.at + 1.0 / 64, shownEnd (n) + dl) + dt); return { a, (float) yOf (row) + 1, std::max (3.0f, b - a - 1), (float) rowH - 2 }; }
    int hit (juce::Point<int> q) const { for (int i = (int) notes.size(); --i >= 0;) if (boxOf (notes[(size_t) i]).expanded (1, 1).contains (q.toFloat())) return i; return -1; }
    int velOf (const roll::Note& n) const { const auto i = velNow.find (keyOf (n)); return i != velNow.end() ? i->second : n.cell.vol < 0 ? 127 : n.cell.vol; }

    // ---- sound
    void hear (int note, int vel = 100) { auto send = [this] (juce::MidiMessage m) { p.keys.addMessageToQueue (m.withTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001)); }; if (sounding >= 0) send (juce::MidiMessage::noteOff (1, sounding)); sounding = -1; soundUntil = 0; if (note < 0 || p.engine.recording) return; if (p.ui.inst != inst && inst >= 0) { p.selectInstrument (inst); seenInst = inst; } sounding = note; soundUntil = juce::Time::getMillisecondCounter() + 350; send (juce::MidiMessage::noteOn (1, note, (juce::uint8) juce::jlimit (1, 127, vel))); }

    // ---- changes. All or nothing: a note that finds no room leaves everything as it was
    bool change (const std::function<bool (PatternTrack&, std::set<Key>&)>& f)
    {
        if (inClip()) { auto c = std::make_shared<StackClip> (part()); std::set<Key> now; if (! f (c->body, now)) { say ("No room there: a step holds at most " + String (kCols) + " notes that sound together"); return false; } p.editPart (track, pattern, [&] (const StackClip&) { return c; }); chosen = now; seenKey = {}; timerCallback(); return true; }
        auto q = std::make_shared<Pattern> (pat()); std::set<Key> now; auto& t = q->tracks[(size_t) track]; if (! f (t, now)) { say ("No room there: a step holds at most " + String (kCols) + " notes that sound together"); return false; } int wide = p.song().tracks[(size_t) track].cols; for (int l = 0; l < q->lines; ++l) for (int c = wide; c < kCols; ++c) if (t.cell (l, c).note != kEmpty) wide = c + 1;
        const auto i = (size_t) pattern; const int k = track; p.edit ([&] (Song& s) { s.patterns[i] = q; s.tracks[(size_t) k].cols = wide; }); chosen = now; seenKey = {}; timerCallback(); return true;
    }
    double lengthOf (const roll::Note& n) const { return drums() && n.cell.step.len <= 0 ? 0.0 : n.length(); }
    std::vector<roll::Note> picked() const { std::vector<roll::Note> v; for (auto& n : notes) if (chosen.count (keyOf (n))) v.push_back (n); return v; }
    bool shift (std::vector<roll::Note> v, double dt, int dRow, double dl, bool copy) // the chosen notes, elsewhere
    {
        const int L = lines(); return change ([&] (PatternTrack& t, std::set<Key>& now)
        {
            if (! copy) for (auto& n : v) roll::take (t, L, n.line, n.col); for (auto& n : v) { auto c = n.cell; c.inst = n.inst; c.note = rows[(size_t) juce::jlimit (0, (int) rows.size() - 1, rowOf (n.cell.note) + dRow)]; const double at = juce::jlimit (0.0, L - 1.0 / 256, n.at + dt); double len = lengthOf (n); if (dl != 0) len = std::max (1.0 / 16, (len > 0 ? len : 1) + dl); const int col = roll::put (t, L, at, len, c, n.col); if (col < 0) return false; now.insert ({ (int) (std::lround (at * 256) / 256), col }); } return true;
        });
    }
    void erase (const std::set<Key>& k) { if (k.empty()) return; const int L = lines(); change ([&] (PatternTrack& t, std::set<Key>&) { for (auto& [l, c] : k) roll::take (t, L, l, c); return true; }); }
    void quantise() { const double g = grid (false); auto v = chosen.empty() ? notes : picked(); if (g <= 0 || v.empty()) return; const int L = lines(); const bool all = chosen.empty(); if (change ([&] (PatternTrack& t, std::set<Key>& now) { for (auto& n : v) roll::take (t, L, n.line, n.col); for (auto& n : v) { auto c = n.cell; c.inst = n.inst; double at = nearest (n.at, g); if (at >= L) at -= g; const int col = roll::put (t, L, std::max (0.0, at), lengthOf (n), c, n.col); if (col < 0) return false; now.insert ({ (int) (std::lround (std::max (0.0, at) * 256) / 256), col }); } return true; }) && all) chosen.clear(); }
    void copy() { auto v = picked(); if (v.empty()) return; clipboard = v; const double a = v.front().line; for (auto& n : clipboard) { n.at -= a; n.end -= a; } }
    void paste() // at the playhead or the cursor
    {
        if (clipboard.empty()) return; const double at = p.engine.playing ? std::floor (std::max (0.0, head)) : inClip() ? std::min (clipLine, lines() - 1) : p.ui.line; const int L = lines(); change ([&] (PatternTrack& t, std::set<Key>& now) { for (auto& n : clipboard) { if (n.at + at >= L) continue; auto c = n.cell; c.inst = n.inst; const int col = roll::put (t, L, n.at + at, lengthOf (n), c, n.col); if (col < 0) return false; now.insert ({ (int) (std::lround ((n.at + at) * 256) / 256), col }); } return true; });
    }

    // ---- the mouse
    void mouseDown (const juce::MouseEvent& e) override
    {
        grabKeyboardFocus(); said = {}; from = e.getPosition(); dT = dL = 0; dR = 0; stroke = none; const auto q = e.getPosition();
        if (q.y < area.getY() && q.x >= area.getX()) { stroke = placing; return mouseDrag (e); } if (q.x < area.getX() && area.withX (0).contains (q)) { stroke = keys; return hear (noteAt (q.y)); }
        if (vel.contains (q)) { stroke = bars; return mouseDrag (e); } if (! area.contains (q)) return; const int i = hit (q);
        if (e.mods.isPopupMenu()) { stroke = erasing; gone.clear(); if (i >= 0) gone.insert (keyOf (notes[(size_t) i])); return repaint(); }
        if (i >= 0)
        {
            const auto& n = notes[(size_t) i]; const auto b = boxOf (n); if (e.mods.isShiftDown()) { if (! chosen.erase (keyOf (n))) chosen.insert (keyOf (n)); return repaint(); } if (! chosen.count (keyOf (n))) chosen = { keyOf (n) };
            held = n; stroke = q.x > b.getRight() - std::min (8.0f, b.getWidth() / 3) ? sizing : moving; hear (n.cell.note, velOf (n)); return repaint();
        }
        if (e.mods.isShiftDown()) { stroke = roping; rope = {}; return; }
        const double g = grid (e.mods.isAltDown()); held = {}; held.at = juce::jlimit (0.0, lines() - 1.0 / 256, snapped (lineAt (q.x), g)); held.cell.note = noteAt (q.y); held.cell.inst = held.inst = inst; held.cell.vol = lastVel; held.end = held.at + (drums() ? 1.0 : lastLen > 0 ? lastLen : std::max (1.0, g)); chosen.clear(); stroke = drawing; hear (held.cell.note, lastVel < 0 ? 127 : lastVel); repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const auto q = e.getPosition(); const double g = grid (e.mods.isAltDown()), move = (q.x - from.x) / px; const bool far = q.getDistanceFrom (from) > 3;
        switch (stroke)
        {
            case placing: { const int l = juce::jlimit (0, lines() - 1, (int) lineAt (q.x)); if (inClip()) clipLine = l; else if (l != p.ui.line) { p.ui.line = l; p.sendChangeMessage(); } break; } case keys: if (const int n = noteAt (q.y); n != sounding) hear (n); break;
            case moving: if (! far) break; dT = nearest (held.at + move, g) - held.at; if (e.mods.isShiftDown()) dT = 0; if (const int r = rowAt (q.y) - rowOf (held.cell.note); r != dR) { dR = r; hear (rows[(size_t) juce::jlimit (0, (int) rows.size() - 1, rowOf (held.cell.note) + dR)], velOf (held)); } copying = e.mods.isCommandDown(); break;
            case sizing: if (far) { const double end = nearest (shownEnd (held) + move, g); dL = std::max (end, held.at + (g > 0 ? std::min (g, 1.0) : 1.0 / 16)) - shownEnd (held); } break;
            case drawing: if (far && ! drums()) held.end = std::max (held.at + (g > 0 ? g : 1.0 / 16), g > 0 ? snapped (lineAt (q.x), g) + g : lineAt (q.x)); else if (const int n = noteAt (q.y); drums() && n != held.cell.note) { held.cell.note = n; hear (n); } break;
            case erasing: if (const int i = hit (q); i >= 0) gone.insert (keyOf (notes[(size_t) i])); break;
            case roping: rope = Rectangle<int> (from, q); chosen.clear(); for (auto& n : notes) if (boxOf (n).intersects (rope.toFloat())) chosen.insert (keyOf (n)); break;
            case bars: { const int v = juce::jlimit (1, 127, juce::roundToInt (127.0 * (vel.getBottom() - 4 - q.y) / (vel.getHeight() - 8))); const int a = std::min (q.x, last.x), b = std::max (q.x, last.x); for (auto& n : notes) { const float x = xOf (n.at); const bool near = velNow.empty() && q == from ? std::abs (x - (float) q.x) < 7 : x > (float) std::min (a, q.x) - 5 && x < (float) std::max (b, q.x) + 5; if (near && (chosen.empty() || chosen.count (keyOf (n)))) velNow[keyOf (n)] = v; } lastBar = v; break; }
            case none: break;
        }
        last = q; repaint();
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        const auto was = std::exchange (stroke, none); if (was == keys || was == moving || was == drawing || was == sizing) hear (-1);
        if (was == moving && (dT != 0 || dR != 0)) { const auto v = picked(); shift (v, dT, dR, 0, copying); } if (was == sizing && dL != 0) { lastLen = std::max (1.0 / 16, held.length() + dL); shift (picked(), 0, 0, dL, false); }
        if (was == drawing) { const int L = lines(); const double len = drums() ? 0 : held.length(); if (len > 0) lastLen = len; change ([&] (PatternTrack& t, std::set<Key>& now) { const int c = roll::put (t, L, held.at, len, held.cell); if (c < 0) return false; now.insert ({ (int) held.at, c }); return true; }); }
        if (was == erasing) { const auto g = std::exchange (gone, {}); erase (g); } if (was == bars && ! velNow.empty()) { const auto v = std::exchange (velNow, {}); lastVel = lastBar; const auto keep = chosen; change ([&] (PatternTrack& t, std::set<Key>& now) { for (auto& [k, x] : v) t.cell (k.first, k.second).vol = x; now = keep; return true; }); } dT = dL = 0; dR = 0; copying = false; last = { -9999, 0 }; repaint();
    }
    void mouseMove (const juce::MouseEvent& e) override { const int i = area.contains (e.getPosition()) ? hit (e.getPosition()) : -1; const bool end = i >= 0 && e.x > boxOf (notes[(size_t) i]).getRight() - std::min (8.0f, boxOf (notes[(size_t) i]).getWidth() / 3); setMouseCursor (end ? juce::MouseCursor::LeftRightResizeCursor : i >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor); if (const int r = area.withX (0).withRight (area.getRight()).contains (e.getPosition()) ? rowAt (e.y) : -1; r != overRow) { overRow = r; repaint(); } }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        const float d = w.deltaY != 0 ? w.deltaY : w.deltaX; if (e.mods.isCommandDown()) { const double at = lineAt (e.x); px = juce::jlimit (std::min (6.0, area.getWidth() / (double) lines()), 400.0, px * std::pow (2.0, d * 1.5)); zoomed = true; x0 = at - (e.x - area.getX()) / px; }
        else if (e.mods.isAltDown()) { const double at = (e.y - area.getY() + y0) / rowH; rowH = juce::jlimit (8, 30, rowH + (d > 0 ? 1 : -1)); settings().setValue ("rollRow", rowH); y0 = at * rowH - (e.y - area.getY()); } else if (e.mods.isShiftDown() || (w.deltaY == 0 && w.deltaX != 0)) x0 -= d * seenLines() * 0.6; else y0 -= d * rowH * 12; clip(); layBars(); repaint();
    }
    bool keyPressed (const juce::KeyPress& k) override
    {
        const auto m = k.getModifiers(); const int c = k.getKeyCode() >= 'a' && k.getKeyCode() <= 'z' ? k.getKeyCode() - 32 : k.getKeyCode(); const double g = std::max (1.0 / 16, grid (m.isAltDown())); using K = juce::KeyPress;
        if (m.isCommandDown()) { switch (c) { case 'A': for (auto& n : notes) chosen.insert (keyOf (n)); break; case 'C': copy(); break; case 'X': copy(); erase (std::set<Key> (chosen)); break; case 'V': paste(); break; case 'D': { auto v = picked(); if (v.empty()) break; double a = v.front().at, b = 0; for (auto& n : v) b = std::max (b, shownEnd (n)); const double u = std::max (g, std::ceil ((b - snapped (a, g)) / g - 0.01) * g); if (v.back().at + u >= lines()) say ("There is no room behind them in this pattern"); else shift (v, u, 0, 0, true); break; } case 'Z': m.isShiftDown() ? p.redo() : p.undo(); break; case 'Y': p.redo(); break; default: return false; } repaint(); return true; }
        if (c == K::spaceKey) p.togglePlay(); else if (c == K::deleteKey || c == K::backspaceKey) erase (std::set<Key> (chosen)); else if (c == K::escapeKey) chosen.clear(); else if (c == 'Q') quantise();
        else if ((c == K::upKey || c == K::downKey) && ! chosen.empty()) { const int d = (c == K::upKey ? -1 : 1) * (m.isShiftDown() && ! drums() && ! fold ? 12 : 1); auto v = picked(); for (auto& n : v) if (const int r = rowOf (n.cell.note) + d; r < 0 || r >= (int) rows.size()) return true; if (shift (v, 0, d, 0, false)) hear (rows[(size_t) (rowOf (v.front().cell.note) + d)]); }
        else if ((c == K::leftKey || c == K::rightKey) && ! chosen.empty()) { const double d = c == K::leftKey ? -g : g; auto v = picked(); for (auto& n : v) if (n.at + d < 0 || n.at + d >= lines()) return true; shift (v, d, 0, 0, false); } else return false; repaint(); return true;
    }
    void scaleMenu()
    {
        PopupMenu m, r; static const char* const names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; auto set = [this] (int a, int b) { root = a; scale = b; settings().setValue ("rollRoot", a); settings().setValue ("rollScale", b); repaint(); }; m.addItem ("Off", true, root < 0, [set, s = scale] { set (-1, s); }); m.addSeparator(); for (int i = 0; i < 12; ++i) r.addItem (names[i], true, i == root, [set, i, s = scale] { set (i, s); }); m.addSubMenu ("Key", r); const auto n = genScales(); for (int i = 0; i < n.size(); ++i) m.addItem (n[i], true, root >= 0 && i == scale, [set, i, a = std::max (0, root)] { set (a, i); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (scaleB));
    }
    void say (const String& s) { said = s; saidAt = juce::Time::getMillisecondCounter(); repaint(); }

    // ---- the look
    void scrollBarMoved (juce::ScrollBar* b, double v) override { (b == &hBar ? x0 : y0) = v; repaint(); }
    void layBars() { hBar.setRangeLimits (0, std::max ((double) lines(), seenLines()), juce::dontSendNotification); hBar.setCurrentRange (x0, seenLines(), juce::dontSendNotification); const double all = (double) rows.size() * rowH; vBar.setRangeLimits (0, std::max (all, (double) area.getHeight()), juce::dontSendNotification); vBar.setCurrentRange (y0, area.getHeight(), juce::dontSendNotification); }
    void resized() override
    {
        auto r = getLocalBounds(); auto t = r.removeFromTop (34).reduced (6, 4); auto put = [&] (juce::Component& c, int w) { c.setBounds (t.removeFromLeft (w)); t.removeFromLeft (4); }; const double k = std::min (1.0, (t.getWidth() - 40.0) / 924); auto w = [k] (int x) { return (int) (x * k); }; for (auto* b : { &chanB, &prevB, &patB, &nextB, &othersB }) b->setVisible (! inClip()); if (! inClip()) { put (chanB, w (150)); put (prevB, w (26)); put (patB, w (92)); put (nextB, w (26)); } put (instB, w (170)); put (snapB, w (150)); put (scaleB, w (130)); put (foldB, w (52)); if (! inClip()) put (othersB, w (64)); put (helpB, w (24));
        foot = r.removeFromBottom (20); hBar.setBounds (r.removeFromBottom (barH).withTrimmedLeft (keysW()).withTrimmedRight (barH)); auto v = r.removeFromBottom (velH); auto right = r.removeFromRight (barH); r.removeFromTop (rulerH); vBar.setBounds (right.withTrimmedTop (rulerH)); vel = v.withTrimmedLeft (keysW()).withTrimmedRight (barH); area = r.withTrimmedLeft (keysW()); if (track >= 0) { clip(); layBars(); }
    }
    void paint (juce::Graphics& g) override
    {
        if (vel.getX() != keysW()) { resized(); } g.fillAll (col::panel); const int L = lines(), beat = lpb(), bar = std::max (1, juce::roundToInt (snaps()[0].second)); const bool r = drums(); const auto mask = keyMask (root, scale); const auto* k = rack(); const float end = std::min ((float) area.getRight(), xOf (L));
        {
            juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (area); g.setColour (Colour (0xff101113)); g.fillRect (area); for (int i = rowAt (area.getY()); i < (int) rows.size() && yOf (i) < area.getBottom(); ++i) { const int n = rows[(size_t) i], pc = n % 12; const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10, out = ! r && root >= 0 && ! ((mask >> pc) & 1); g.setColour (i == overRow ? Colour (0xff34363c) : out ? Colour (0xff121315) : r ? (i % 2 ? Colour (0xff1c1d20) : Colour (0xff222327)) : black ? Colour (0xff1b1c1f) : Colour (0xff26272b)); g.fillRect ((float) area.getX(), (float) yOf (i), end - (float) area.getX(), (float) rowH - 1); if (! r && root >= 0 && pc == root) { g.setColour (col::play.withAlpha (0.16f)); g.fillRect ((float) area.getX(), (float) yOf (i), end - (float) area.getX(), (float) rowH - 1); } }
            const double sn = grid (false); if (sn > 0 && sn * px >= 7) { g.setColour (juce::Colours::white.withAlpha (0.055f)); for (double x = std::floor (x0 / sn) * sn; x < std::min ((double) L, x0 + seenLines()); x += sn) g.fillRect (xOf (x), (float) area.getY(), 1.0f, (float) area.getHeight()); } for (int l = (int) x0 / beat * beat; l < std::min ((double) L, x0 + seenLines() + 1); l += beat) if (l % bar == 0 || beat * px > 5) { g.setColour (juce::Colours::white.withAlpha (l % bar == 0 ? 0.3f : 0.12f)); g.fillRect (xOf (l), (float) area.getY(), 1.0f, (float) area.getHeight()); }
            if (others && ! r && ! inClip()) for (int t : p.song().layout) if (t != track) for (auto& n : roll::notes (pat().tracks[(size_t) t], L)) { const auto& v = p.song().instruments; if (n.inst >= 0 && n.inst < (int) v.size() && v[(size_t) n.inst] && v[(size_t) n.inst]->rack) continue; auto b = boxOf (n); if (std::find (rows.begin(), rows.end(), n.cell.note) == rows.end()) continue; g.setColour (juce::Colours::white.withAlpha (0.13f)); g.fillRect (b); }
            auto draw = [&] (const roll::Note& n, Rectangle<float> b, bool on, float a) { const float v = (float) velOf (n) / 127.0f; const auto c = (on ? Colour (0xffffb03a) : n.inst >= 0 && inst >= 0 && n.inst != inst ? Colour (0xff9a7bff) : col::play).withMultipliedBrightness (0.5f + 0.5f * v).withMultipliedAlpha (a); g.setColour (c); g.fillRoundedRectangle (b, 2); if (n.open && ! r) { const float w = std::min (40.0f, b.getWidth() * 0.6f); g.setGradientFill ({ Colour (0x00101113), b.getRight() - w, 0, Colour (0xd0101113), b.getRight(), 0, false }); g.fillRect (b.withLeft (b.getRight() - w)); } g.setColour (juce::Colours::black.withAlpha (0.55f * a)); g.drawRoundedRectangle (b.reduced (0.5f), 2, 1); if (rowH >= 12 && b.getWidth() > 26) { g.setColour (juce::Colours::white.withAlpha (a)); g.setFont (sans (11)); g.drawText (r && k ? drumShort (*k, n.cell.note) : noteName (n.cell.note), b.reduced (4, 0), juce::Justification::centredLeft, false); } };
            for (auto& n : notes) { const bool on = chosen.count (keyOf (n)) > 0, lifted = on && (stroke == moving || stroke == sizing) && (dT != 0 || dR != 0 || dL != 0); if (! lifted) draw (n, boxOf (n), on, gone.count (keyOf (n)) ? 0.2f : 1.0f); else { if (stroke == moving && copying) draw (n, boxOf (n), false, 1); draw (n, boxOf (n, dT, dR, dL), true, 1); } } if (stroke == drawing) draw (held, { xOf (held.at), (float) yOf (rowOf (held.cell.note)) + 1, std::max (3.0f, (float) (held.length() * px) - 1), (float) rowH - 2 }, true, 0.9f);
            if (stroke == roping && ! rope.isEmpty()) { g.setColour (juce::Colours::white.withAlpha (0.12f)); g.fillRect (rope); g.setColour (juce::Colours::white.withAlpha (0.6f)); g.drawRect (rope); } if (head >= 0) { g.setColour (col::audio); g.fillRect (xOf (head), (float) area.getY(), 2.0f, (float) area.getHeight()); }
        }
        { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (0, area.getY(), area.getX(), area.getHeight()); const int W = keysW() - 2; for (int i = rowAt (area.getY()); i < (int) rows.size() && yOf (i) < area.getBottom(); ++i) { const int n = rows[(size_t) i], pc = n % 12, y = yOf (i); if (r && k) { const int pad = k->rack->padFor (n); g.setColour (i == overRow ? col::raised.brighter (0.1f) : col::raised); g.fillRect (0, y, W, rowH - 1); g.setColour (col::text); g.setFont (sans ((float) std::min (13, rowH - 1))); g.drawFittedText (pad >= 0 && k->rack->pads[(size_t) pad].name.isNotEmpty() ? k->rack->pads[(size_t) pad].name : noteName (n), 5, y, W - 8, rowH - 1, juce::Justification::centredLeft, 1, 0.7f); continue; } const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; g.setColour (n == sounding ? col::play : black ? Colour (0xff1a1a1c) : Colour (0xffe4e4e6)); g.fillRect (0, y, W, rowH - 1); if (pc == 0 || fold || rowH >= 18 || i == overRow) { g.setColour (black || n == sounding ? juce::Colours::white : juce::Colours::black); g.setFont (sans ((float) std::min (12, rowH), pc == 0)); g.drawText (noteName (n), 0, y, W - 5, rowH - 1, juce::Justification::centredRight, false); } } }
        { juce::Graphics::ScopedSaveState s (g); Rectangle<int> q (area.getX(), area.getY() - rulerH, area.getWidth(), rulerH); g.reduceClipRegion (q); g.setColour (col::bg); g.fillRect (q); g.setFont (sans (12)); const int each = beat * px >= 34 ? beat : bar; for (int l = (int) x0 / each * each; l < std::min ((double) L, x0 + seenLines() + 1); l += each) { const float x = xOf (l); g.setColour (l % bar == 0 ? col::text : col::dim); g.fillRect (x, (float) q.getBottom() - 6, 1.0f, 6.0f); g.drawText (String (l / bar + 1) + (each == beat ? "." + String (l % bar / beat + 1) : String()), (int) x + 3, q.getY(), 46, q.getHeight() - 3, juce::Justification::centredLeft, false); } g.setColour (col::cursor.brighter (0.3f)); const float x = xOf (inClip() ? clipLine : p.ui.line); juce::Path t; t.addTriangle (x - 5, (float) q.getBottom() - 9, x + 5, (float) q.getBottom() - 9, x, (float) q.getBottom()); g.fillPath (t); }
        { juce::Graphics::ScopedSaveState s (g); g.setColour (col::dim); g.setFont (sans (12)); g.drawFittedText ("Velocity", 4, vel.getY() + 4, keysW() - 8, 18, juce::Justification::centredLeft, 1, 0.7f); g.reduceClipRegion (vel); g.setColour (Colour (0xff141517)); g.fillRect (vel); g.setColour (col::line); g.fillRect (vel.getX(), vel.getY(), vel.getWidth(), 1); for (auto& n : notes) { const float h = (float) velOf (n) / 127.0f * ((float) vel.getHeight() - 8), x = xOf (n.at); const bool on = chosen.count (keyOf (n)) > 0; g.setColour (on ? Colour (0xffffb03a) : chosen.empty() ? col::vol : col::vol.withAlpha (0.4f)); g.fillRect (x, (float) vel.getBottom() - 4 - h, 3.0f, h); g.fillEllipse (x - 2, (float) vel.getBottom() - 7 - h, 7, 7); } if (stroke == bars) { g.setColour (juce::Colours::white); g.setFont (sans (13, true)); g.drawText (String (lastBar), last.x + 10, vel.getY() + 2, 40, 18, juce::Justification::centredLeft); } }
        if (saidAt != 0 && juce::Time::getMillisecondCounter() - saidAt > 6000) { said = {}; saidAt = 0; } g.setFont (sans (13)); g.setColour (said.isNotEmpty() ? col::rec.brighter (0.2f) : col::dim); g.drawFittedText (said.isNotEmpty() ? said : ! chosen.empty() ? String ((int) chosen.size()) + (chosen.size() == 1 ? " note chosen" : " notes chosen") : "Click: a note. Drag: move or lengthen. Right-click: delete. Shift+drag: choose several. ? for the rest", foot.reduced (8, 0), juce::Justification::centredLeft, 1, 0.8f);
    }

    Processor& p; Btn chanB { "" }, prevB { "<" }, patB { "" }, nextB { ">" }, instB { "", col::inst }, snapB { "" }, scaleB { "" }, foldB { "Fold" }, othersB { "Others" }, helpB { "?" }; juce::ScrollBar hBar { false }, vBar { true };
    enum Stroke { none, moving, sizing, drawing, erasing, roping, bars, placing, keys } stroke = none; std::vector<roll::Note> notes, clipboard; std::vector<int> rows; std::set<Key> chosen, gone; std::map<Key, int> velNow; roll::Note held; Rectangle<int> area, vel, foot, rope; juce::Point<int> from, last { -9999, 0 };
    int track = -1, pattern = -1, inst = 0, seenInst = -1, snap = 2, root = -1, scale = 0, rowH = 14, dR = 0, sounding = -1, lastVel = -1, lastBar = 0, overRow = -1, songWas = 0; std::array<const void*, 1> seenKey {}; double px = 16, x0 = 0, y0 = 0, dT = 0, dL = 0, head = -1, lastLen = 0; bool fold = false, others = false, copying = false, zoomed = false; juce::uint32 soundUntil = 0, saidAt = 0; String said;
};
juce::Component* makeRollView (Processor& p) { return new RollView (p); } juce::Component* makeClipRoll (Processor& p, std::function<std::pair<int, int>()> which) { return new RollView (p, std::move (which)); }
