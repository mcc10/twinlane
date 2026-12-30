#include "Editor.h"
#include "ClipEdit.h"
#include "Stack.h"
#include "ProjectIO.h"
using namespace tl; using juce::String; using juce::Rectangle; using juce::Colour; using juce::PopupMenu;

// ---------------------------------------------------------------- clips on the twinlanes: choosing, moving and changing them with the mouse and the keys
std::vector<PatternView::Placed> PatternView::chosen() const
{
    std::vector<Placed> v; if (everywhere() && ! everyIn.empty() && ! everyIn.count (p.patternIndex())) return v; if (! clipsOn.empty()) for (int t : p.song().layout) if (! everywhere() || t == everyTrack) for (auto& c : p.pattern().tracks[(size_t) t].clips) if (clipsOn.count (c.id)) v.push_back ({ t, c }); return v;
}
void PatternView::chooseEverywhere (int t) { everyIn.clear(); if (SongBar::blocks (p) > 1) { for (int i : SongBar::targets (p)) everyIn.insert (p.song().order[(size_t) i]); everyIn.insert (p.patternIndex()); } /* several patterns chosen in the song: only those */ clipsOn = clipsEverywhere (p.song(), t, nullptr, everyIn); keepEverywhere (t); twinFocus = true; anchorLine = -1; repaint(); }
// Lays clips over what is there, after taking others away.
void PatternView::put (const std::vector<Placed>& in, const std::set<int>& away)
{
    p.editPattern ([&] (Pattern& q) { takeClips (q, away); for (auto& c : in) q.tracks[(size_t) c.track].overlay (c.clip); });
}
void PatternView::changeChosen (const std::function<void (Clip&, int)>& f, bool undoable) { if (everywhere()) p.edit ([&] (Song& s) { changeEverywhere (s, clipsOn, everyTrack, f, everyIn); }, undoable); else p.editPattern ([&] (Pattern& q) { changeClips (q, clipsOn, f); }, undoable); }

int PatternView::gripAt (juce::Point<int> q, int t, int& index) const
{
    const auto& cs = p.pattern().tracks[(size_t) t].clips; const auto l = lay (t); const int right = l.x + l.trig + l.audio - 4, lines = p.pattern().lines; index = -1;
    for (int i = (int) cs.size(); --i >= 0;) // the handles of a chosen clip first
    {
        const auto& c = cs[(size_t) i]; if (! clipsOn.count (c.id) || q.x < right - 15) continue; const int a = yOf (c.lineAt (c.offset + c.fadeIn)), b = yOf (c.lineAt (c.offset + c.length - c.fadeOut));
        if (q.y >= a && q.y < a + 13 && a + 26 < b + 13) { index = i; return gFadeIn; } if (q.y > b - 13 && q.y <= b) { index = i; return gFadeOut; }
    }
    for (int i = (int) cs.size(); --i >= 0;)
    {
        const auto& c = cs[(size_t) i]; const int a = yOf (c.startLine), b = yOf (c.endLine()); if (q.y < a - 2 || q.y >= b + 3) continue; index = i; const int edge = std::min (5, std::max (1, (b - a) / 4));
        if (q.y < a + edge && clipsOn.count (c.id)) return gStart; if (q.y >= b - edge) return juce::ModifierKeys::currentModifiers.isCommandDown() ? gStretch : gEnd; if (q.y < a || q.y >= b) { index = -1; continue; } return gMove;
    }
    juce::ignoreUnused (lines); return gBand;
}
void PatternView::mouseMove (const juce::MouseEvent& e)
{
    int t = 0, i = -1; const auto z = e.y >= headH ? zoneAt (e.getPosition(), t) : none; const int g = z == audioLane ? gripAt (e.getPosition(), t, i) : gBand;
    setMouseCursor (g == gBand || g == gMove ? juce::MouseCursor::NormalCursor : g == gFadeIn || g == gFadeOut ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::UpDownResizeCursor);
}

bool PatternView::clipDown (const juce::MouseEvent& e, int t, double at)
{
    int i = -1; grip = gripAt (e.getPosition(), t, i); dragMoved = dropOnUp = dragCopy = false; aloneOnUp = 0; dragGrab = at; bandTo = e.getPosition(); const bool more = e.mods.isShiftDown(), ctrl = e.mods.isCommandDown();
    if (i < 0) { if (! more && ! ctrl) clipsOn.clear(); grip = gBand; held.clear(); shown.clear(); return true; }
    if (locked()) { chooseEverywhere (t); grip = gMove; dragCopy = ctrl; held = chosen(); shown = held; return true; }
    const int id = p.pattern().tracks[(size_t) t].clips[(size_t) i].id; const bool was = clipsOn.count (id) > 0;
    if (grip != gMove) { if (! was) clipsOn = { id }; }
    else if (more || ctrl) { if (was) dropOnUp = true; clipsOn.insert (id); dragCopy = ctrl; }
    else if (! was) clipsOn = { id }; else aloneOnUp = id; // a plain click on one of several keeps only that one
    held = chosen(); if (grip != gMove) std::erase_if (held, [id] (auto& x) { return x.clip.id != id; }); shown = held; return true;
}
void PatternView::clipDrag (const juce::MouseEvent& e)
{
    if (! dragMoved && e.getDistanceFromDragStart() < 4) return; dragMoved = true; const double at = lineAt (e.y), lines = p.pattern().lines; const bool free = e.mods.isAltDown(); auto snap = [free] (double x) { return free ? x : std::round (x); };
    if (grip == gBand)
    {
        bandTo = e.getPosition(); const auto box = Rectangle<int> (juce::Point<int> (e.getMouseDownX(), yOf (dragGrab)), bandTo); clipsOn.clear();
        for (int t : p.song().layout) { const auto l = lay (t); if (l.folded || l.audio <= 0 || l.x + l.trig > box.getRight() || l.x + l.trig + l.audio < box.getX()) continue; for (auto& c : p.pattern().tracks[(size_t) t].clips) if (yOf (c.startLine) <= box.getBottom() && yOf (c.endLine()) >= box.getY()) clipsOn.insert (c.id); }
        repaint(); return;
    }
    if (held.empty()) return; shown = held; auto& c = shown[0].clip;
    if (grip == gMove)
    {
        const auto& order = p.song().layout; int t = dragTrack; zoneAt ({ e.x, headH + 1 }, t); int over = p.song().posOf (t) - p.song().posOf (dragTrack), low = 1 << 20, high = 0; double first = 1.0e9, last = 0;
        for (auto& x : held) { const int k = p.song().posOf (x.track); low = std::min (low, k); high = std::max (high, k); first = std::min (first, x.clip.startLine); last = std::max (last, x.clip.startLine); }
        over = juce::jlimit (-low, (int) order.size() - 1 - high, over); double by = snap (first + at - dragGrab) - first; if ((! free && std::abs (at - dragGrab) < 0.5) || (locked() && over != 0)) by = 0; /* locked, another channel does not mean another time */ by = juce::jlimit (-first, std::max (-first, lines - 0.25 - last), by);
        for (auto& x : shown) { const int to = order[(size_t) (p.song().posOf (x.track) + over)]; clipToTrack (x.clip, p.song(), x.track, to); x.track = to; moveClip (x.clip, x.clip.startLine + by); }
    }
    else if (grip == gStart) cutStart (c, snap (at)); else if (grip == gEnd) cutEnd (c, snap (at)); else if (grip == gStretch) stretchClip (c, std::max (c.startLine + 0.25, snap (at)));
    else if (grip == gFadeIn) c.fadeIn = juce::jlimit (0, c.length - c.fadeOut, (int) (c.frameAt (juce::jlimit (c.startLine, c.endLine(), at)) - c.offset)); else c.fadeOut = juce::jlimit (0, c.length - c.fadeIn, (int) (c.offset + c.length - c.frameAt (juce::jlimit (c.startLine, c.endLine(), at))));
    repaint();
}
void PatternView::clipUp()
{
    const auto was = std::exchange (held, {}); auto now = std::exchange (shown, {}); const int g = grip; grip = gBand; repaint();
    if (g == gBand || was.empty()) return; if (! dragMoved) { if (aloneOnUp > 0) clipsOn = { aloneOnUp }; if (dropOnUp && ! was.empty()) { int i = -1; if (gripAt (bandTo, dragTrack, i); i >= 0) clipsOn.erase (p.pattern().tracks[(size_t) dragTrack].clips[(size_t) i].id); } return; }
    if (g == gMove && everywhere()) { const int to = now[0].track; const double by = now[0].clip.startLine - was[0].clip.startLine; p.edit ([&] (Song& s) { moveEverywhere (s, clipsOn, everyTrack, to, by, dragCopy, everyIn); }); keepEverywhere (to); if (to != p.ui.track) p.selectTrack (to); return; }
    std::set<int> away; if (! (dragCopy && g == gMove)) for (auto& x : was) away.insert (x.clip.id); else for (auto& x : now) x.clip.id = newClipId(); clipsOn.clear(); for (auto& x : now) clipsOn.insert (x.clip.id); const int to = now[0].track; put (now, away); if (g == gMove && to != p.ui.track) p.selectTrack (to); // the settings and buttons below follow it
}

void PatternView::drawClips (juce::Graphics& g, int t, Lay l)
{
    const auto& tr = p.song().tracks[(size_t) t]; const auto& pat = p.pattern(); const Rectangle<int> r (l.x + l.trig, yOf (0), l.audio - 4, pat.lines * rowH); const int cx = r.getCentreX(), half = r.getWidth() / 2 - 3, floor = getHeight(); const float dimmed = p.song().plays (t, Song::twin, p.patternIndex()) ? 1.0f : 0.4f;
    auto draw = [&] (const Clip& c, bool on)
    {
        if (! c.sample) return; const double end = c.endLine(); const int a = yOf (c.startLine), b = yOf (end), last = yOf (pat.lines); if (b < headH || a > floor) return; const auto colour = c.mute ? col::dim : col::audio;
        for (int part = 0; part < 2; ++part) // what lies past the end of the pattern is fainter
        {
            const int y0 = std::max (headH, part ? std::max (a, last) : a), y1 = std::min (floor, part ? b : std::min (b, last)); if (y1 <= y0) continue; const float body = part ? 0.07f : on ? 0.32f : 0.20f, wave = part ? (tr.overflow == ovStay ? 0.22f : 0.4f) : c.mute ? 0.45f : 1.0f;
            g.setColour (colour.withAlpha (body * dimmed)); g.fillRect (r.getX() + 1, y0, r.getWidth() - 2, y1 - y0); g.setColour (colour.withAlpha (wave * dimmed));
            for (int y = y0; y < y1; ++y)
            {
                const double line = lineAt (y), f = c.frameAt (line), into = f - c.offset; auto pk = c.sample->range (f, c.frameAt (line + 1.0 / rowH)); float k = c.gain; if (c.fadeIn > 0 && into < c.fadeIn) k *= (float) std::sin (std::max (0.0, into / c.fadeIn) * 1.5708); if (c.fadeOut > 0 && into > c.length - c.fadeOut) k *= (float) std::sin (std::max (0.0, (c.length - into) / c.fadeOut) * 1.5708);
                const int lo = (int) (juce::jlimit (-1.0f, 0.0f, pk.first * k) * (float) half), hi = (int) (juce::jlimit (0.0f, 1.0f, pk.second * k) * (float) half); g.fillRect (cx + lo, y, hi - lo + 1, 1);
            }
        }
        if (a >= headH) { g.setColour (colour.withAlpha (dimmed)); g.fillRect (r.getX() + 1, a, r.getWidth() - 2, 1); }
        if (! on) return; juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (r.getX(), headH, r.getWidth(), floor - headH); g.setColour (juce::Colours::white); g.drawRect (r.getX(), a, r.getWidth(), std::max (2, b - a), 2);
        const float x = (float) r.getRight() - 14; const int ya = yOf (c.lineAt (c.offset + c.fadeIn)), yb = yOf (c.lineAt (c.offset + c.length - c.fadeOut)); g.setColour (juce::Colours::white.withAlpha (0.7f)); if (c.fadeIn > 0) g.drawLine ((float) r.getX() + 2, (float) a, x, (float) ya, 1.2f); if (c.fadeOut > 0) g.drawLine ((float) r.getX() + 2, (float) b, x, (float) yb, 1.2f);
        if (b - a > 30) { g.setColour (juce::Colours::white); g.fillEllipse (x + 2, (float) ya + 3, 9, 9); g.fillEllipse (x + 2, (float) yb - 12, 9, 9); }
    };
    std::set<int> moving; if (! shown.empty() && ! (dragCopy && grip == gMove)) for (auto& x : held) moving.insert (x.clip.id);
    for (auto& c : pat.tracks[(size_t) t].clips) if (! moving.count (c.id)) draw (c, clipsOn.count (c.id) > 0); for (auto& x : shown) if (x.track == t) draw (x.clip, true);
    if (dragZone == audioLane && dragClip >= 0 && grip == gBand && dragMoved && t == p.song().layout.back()) { const auto box = Rectangle<int> (juce::Point<int> (getMouseXYRelative().x, bandTo.y), juce::Point<int> (lay (dragTrack).x + lay (dragTrack).trig, yOf (dragGrab))).getIntersection ({ gutter, headH, gridRight() - gutter, floor - headH }); g.setColour (juce::Colours::white.withAlpha (0.10f)); g.fillRect (box); g.setColour (juce::Colours::white.withAlpha (0.6f)); g.drawRect (box); }
}

// ---- keys and the clipboard
void PatternView::copyClips()
{
    const auto v = chosen(); if (v.empty()) return; board = v; double first = 1.0e9, last = 0; for (auto& x : board) { first = std::min (first, x.clip.startLine); last = std::max (last, x.clip.endLine()); } first = std::floor (first); int low = 1 << 20; for (auto& x : board) low = std::min (low, p.song().posOf (x.track));
    for (auto& x : board) { const int home = p.song().layout[(size_t) low]; clipToTrack (x.clip, p.song(), x.track, home); moveClip (x.clip, x.clip.startLine - first); x.track = p.song().posOf (x.track) - low; } // from here on: counted from the first
    boardLines = std::max (1.0, std::ceil (last - first - 1.0e-6)); boardFrom = p.song().layout[(size_t) low]; boardSpeed = p.song().bpm * p.song().lpb * p.song().tracks[(size_t) boardFrom].twinRatio (p.song().bpm);
}
void PatternView::pasteClips (double at)
{
    if (board.empty()) return; const auto& order = p.song().layout; const int home = here(); std::vector<Placed> in; clipsOn.clear();
    for (auto x : board) { if (home + x.track >= (int) order.size() || at + x.clip.startLine >= p.pattern().lines) continue; const int t = order[(size_t) (home + x.track)]; const double speed = x.clip.warp ? 0 : x.clip.samplesPerLine * boardSpeed / (p.song().bpm * p.song().lpb * p.song().tracks[(size_t) t].twinRatio (p.song().bpm)); if (speed > 0) x.clip.samplesPerLine = speed; x.clip.speed = 0; moveClip (x.clip, at + x.clip.startLine); x.track = t; x.clip.id = newClipId(); clipsOn.insert (x.clip.id); in.push_back (x); }
    if (in.empty()) return; put (in, {}); p.ui.line = std::min (p.pattern().lines - 1, (int) (at + boardLines)); repaint();
}
void PatternView::doubleClips()
{
    const auto v = chosen(); if (v.empty()) return; double first = 1.0e9, last = 0; for (auto& x : v) { first = std::min (first, x.clip.startLine); last = std::max (last, x.clip.endLine()); } const double by = std::max (1.0, std::ceil (last - first - 0.02));
    std::vector<Placed> in; std::set<int> on; for (auto x : v) { if (x.clip.startLine + by >= p.pattern().lines) continue; moveClip (x.clip, x.clip.startLine + by); x.clip.id = newClipId(); on.insert (x.clip.id); in.push_back (x); } if (in.empty()) return tell ("No room", "The copy would begin after the end of the pattern. Make the pattern longer, or paste it into the next one."); clipsOn = on; put (in, {});
}
String PatternView::everyPatternsText() const { return everyIn.empty() ? String ("In all patterns") : "In " + String ((int) everyIn.size()) + " patterns"; }
void PatternView::dropClips() { const int all = everywhereOn(); const auto ids = std::exchange (clipsOn, {}); if (all >= 0) return p.edit ([&] (Song& s) { takeEverywhere (s, ids, all, everyIn); }); p.editPattern ([&] (Pattern& q) { takeClips (q, ids); }); }
void PatternView::splitClips (double at)
{
    std::vector<Placed> in; std::set<int> away; for (auto& x : chosen()) { Clip a, b; if (! splitClip (x.clip, at, a, b)) continue; b.id = newClipId(); away.insert (x.clip.id); in.push_back ({ x.track, a }); in.push_back ({ x.track, b }); clipsOn.erase (x.clip.id); clipsOn.insert (b.id); } if (! in.empty()) put (in, away);
}
void PatternView::nudgeClips (double lines, int tracks)
{
    const auto v = chosen(); const auto& order = p.song().layout; std::vector<Placed> in; std::set<int> away;
    if (everywhere()) { const int k = p.song().posOf (everyTrack) + tracks; if (k < 0 || k >= (int) order.size()) return; const int to = order[(size_t) k]; p.edit ([&] (Song& s) { moveEverywhere (s, clipsOn, everyTrack, to, lines, false, everyIn); }); keepEverywhere (to); if (tracks != 0) p.selectTrack (to); return; }
    for (auto x : v) { const double to = x.clip.startLine + lines; const int k = p.song().posOf (x.track) + tracks; if (to < -1.0e-6 || to >= p.pattern().lines || k < 0 || k >= (int) order.size()) return; clipToTrack (x.clip, p.song(), x.track, order[(size_t) k]); x.track = order[(size_t) k]; moveClip (x.clip, std::max (0.0, to)); away.insert (x.clip.id); in.push_back (x); } put (in, away); if (tracks != 0 && ! in.empty()) p.selectTrack (in[0].track);
}
bool PatternView::clipKey (int code, juce::ModifierKeys m)
{
    using K = juce::KeyPress; if (! twinFocus) return false; const bool any = ! chosen().empty(), ctrl = m.isCommandDown();
    if (ctrl && code == 'V' && ! board.empty()) { pasteClips (p.ui.line); return true; } if (ctrl && code == 'A') { clipsOn.clear(); for (int t : m.isShiftDown() ? p.song().layout : std::vector<int> { p.ui.track }) for (auto& c : p.pattern().tracks[(size_t) t].clips) clipsOn.insert (c.id); repaint(); return true; }
    if (! any) return false; if (ctrl) { if (code == 'C') { copyClips(); return true; } if (code == 'X') { copyClips(); dropClips(); return true; } if (code == 'D') { doubleClips(); return true; } return false; }
    if (code == K::escapeKey) { clipsOn.clear(); repaint(); return true; } if (code == K::deleteKey || code == K::backspaceKey) { dropClips(); return true; } const double by = m.isAltDown() ? 1.0 / 16 : m.isShiftDown() ? p.song().lpb : 1;
    if (code == K::upKey || code == K::downKey) { nudgeClips (code == K::upKey ? -by : by, 0); return true; } if (code == K::leftKey || code == K::rightKey) { nudgeClips (0, code == K::leftKey ? -1 : 1); return true; } if (m.isAnyModifierKeyDown()) return false;
    if (code == 'S') { splitClips (p.ui.line); return true; } if (code == 'M') { const bool to = ! chosen()[0].clip.mute; changeChosen ([to] (Clip& c, int) { c.mute = to; }); return true; } if (code == 'R') { changeChosen ([] (Clip& c, int) { turnClip (c); }); return true; }
    return false;
}

// ---- menus
void PatternView::addTimeItems (PopupMenu& m, int t)
{
    const auto& tr = p.song().tracks[(size_t) t]; auto set = [this, t] (std::function<void (Track&)> f) { return [this, t, f] { p.edit ([&] (Song& s) { f (s.tracks[(size_t) t]); }); }; };
    m.addSectionHeader ("When the tempo changes, the audio"); m.addItem ("Follows the tempo", true, ! tr.twinStay, set ([] (Track& x) { x.twinStay = false; })); m.addItem ("Stays the same", true, tr.twinStay, set ([] (Track& x) { x.twinStay = true; }));
    m.addSectionHeader ("Speed of this twinlane"); m.addItem ("Along with the notes", true, ! tr.twinOwn, set ([] (Track& x) { x.twinOwn = false; })); PopupMenu slow, fast; auto part = [&] (PopupMenu& to, int n, int d) { to.addItem (String (n) + ":" + String (d) + (n == d ? "   the song's own tempo" : ""), true, tr.twinOwn && tr.twinNum == n && tr.twinDen == d, set ([n, d] (Track& x) { x.twinOwn = true; x.twinNum = n; x.twinDen = d; })); };
    part (m, 1, 1); part (m, 1, 2); part (m, 2, 1); for (auto [n, d] : std::initializer_list<std::pair<int, int>> { { 1, 4 }, { 1, 3 }, { 2, 3 }, { 3, 4 }, { 4, 5 }, { 5, 6 }, { 7, 8 } }) part (slow, n, d); for (auto [n, d] : std::initializer_list<std::pair<int, int>> { { 9, 8 }, { 7, 6 }, { 6, 5 }, { 5, 4 }, { 4, 3 }, { 3, 2 }, { 7, 4 }, { 3, 1 }, { 4, 1 } }) part (fast, n, d); m.addSubMenu ("Slower", slow); m.addSubMenu ("Faster", fast);
    m.addItem ("Another fraction...", [this, t] { const auto& x = p.song().tracks[(size_t) t]; ask ("Speed of this twinlane", "As a fraction of the song's tempo, for example 7:5", String (x.twinNum) + ":" + String (x.twinDen), [this, t] (String s) { const int n = s.upToFirstOccurrenceOf (":", false, false).getIntValue(), d = s.contains (":") ? s.fromFirstOccurrenceOf (":", false, false).getIntValue() : 1; if (n > 0 && d > 0) p.edit ([&] (Song& g) { auto& y = g.tracks[(size_t) t]; y.twinOwn = true; y.twinNum = std::min (64, n); y.twinDen = std::min (64, d); }); }); });
    m.addSectionHeader ("When it plays faster or slower"); const char* const names[] { "Like tape: the pitch goes along", "Keep the pitch", "Keep the pitch, for drums" }; for (int k : { (int) stSmooth, (int) stDrums, (int) stTape }) m.addItem (names[k], true, tr.stretch == k, set ([k] (Track& x) { x.stretch = k; }));
}
void PatternView::timeMenu (int t) { PopupMenu m; addTimeItems (m, t); m.showMenuAsync (PopupMenu::Options()); }

void PatternView::clipMenu (int t, double at)
{
    const int i = clipAt (t, at); if (i >= 0) { const int id = p.pattern().tracks[(size_t) t].clips[(size_t) i].id; if (! clipsOn.count (id)) clipsOn = { id }; } else clipsOn.clear(); repaint();
    PopupMenu m; const auto v = chosen(); const bool any = i >= 0; const double line = std::round (at); m.addSectionHeader (any ? (v.size() > 1 ? String ((int) v.size()) + " clips" : v[0].clip.sample->name) : p.song().tracks[(size_t) t].name + ": twinlane"); const auto keep = v;
    if (any)
    {
        m.addItem ("Cut   Ctrl+X", [this] { copyClips(); dropClips(); }); m.addItem ("Copy   Ctrl+C", [this] { copyClips(); }); m.addItem ("Duplicate   Ctrl+D", [this] { doubleClips(); }); m.addItem ("Delete   Del", [this] { dropClips(); }); m.addItem (v[0].clip.mute ? "Unmute   M" : "Mute   M", [this] { clipKey ('M', {}); }); m.addSeparator();
        m.addItem ("Split here", [this, line] { splitClips (line); }); { auto parts = v; std::sort (parts.begin(), parts.end(), [] (auto& a, auto& b) { return a.track != b.track ? a.track < b.track : a.clip.startLine < b.clip.startLine; }); bool ok = parts.size() > 1; auto whole = parts[0]; for (size_t k = 1; k < parts.size() && ok; ++k) ok = parts[k].track == whole.track && joinClips (whole.clip, parts[k].clip); m.addItem ("Join the pieces again", ok, false, [this, whole] { const auto away = std::exchange (clipsOn, { whole.clip.id }); put ({ whole }, away); }); }
        m.addItem ("Reverse   R", [this] { clipKey ('R', {}); }); m.addItem ("Normalise", [this] { changeChosen ([] (Clip& c, int) { levelClip (c, 0.98f); }); });
        PopupMenu fit; const int lpb = p.song().lpb, lines = p.pattern().lines; for (int beats : { 1, 2, 4, 8, 16, 32 }) if (beats * lpb <= std::max (lines, 64)) fit.addItem (String (beats) + (beats == 1 ? " beat" : " beats"), [this, beats, lpb] { changeChosen ([=] (Clip& c, int) { stretchClip (c, c.startLine + beats * lpb); }); }); fit.addItem ("To the end of the pattern", [this, lines] { changeChosen ([=] (Clip& c, int) { stretchClip (c, lines); }); }); fit.addSeparator(); fit.addItem ("Back to the speed it was recorded at", [this] { changeChosen ([this] (Clip& c, int k) { setClipSpeed (c, p.song(), k, 1); }); }); m.addSubMenu ("Stretch to", fit);
        PopupMenu loops; for (int n : { 2, 4, 8 }) loops.addItem (String (n) + " times", [this, n] { const auto all = chosen(); double a = 1.0e9, b = 0; for (auto& x : all) { a = std::min (a, x.clip.startLine); b = std::max (b, x.clip.endLine()); } const double by = std::max (1.0, std::ceil (b - a - 0.02)); std::vector<Placed> in; for (int k = 1; k < n; ++k) for (auto x : all) { if (x.clip.startLine + by * k >= p.pattern().lines) continue; moveClip (x.clip, x.clip.startLine + by * k); x.clip.id = newClipId(); clipsOn.insert (x.clip.id); in.push_back (x); } if (! in.empty()) put (in, {}); }); m.addSubMenu ("Repeat", loops); m.addSeparator();
        m.addSubMenu ("Guitar notes: rules", guitarRulesMenu (p));
        m.addItem (p.listening() > 0 ? "Write its notes in the grid (listening...)" : "Write its notes in the grid (guitar)", [this, keep] { std::vector<SamplePtr> s; for (auto& x : keep) if (std::find (s.begin(), s.end(), x.clip.sample) == s.end()) s.push_back (x.clip.sample); if (! p.findNotes (s, p.engine.currentInst)) tell ("This needs Mercy Suite", "It is a free plug-in that hears the notes in a guitar recording. Install it, then choose Effects > Add effect > VST3 plug-ins > Look for new plug-ins."); }); m.addItem ("Make a clip in the Code page", [this, t, c = v[0].clip] { if (p.addPart (t, -1, stack::soundFrom (p.song(), t, c), c.sample->name) < 0) tell ("No room", "A channel holds up to 12 instruments and clips."); else if (onCode) onCode (t); }); m.addItem ("Send to sampler", [this, keep] { for (auto& x : keep) p.addInstrument (makeInstrument (clipSample (x.clip))); }); m.addItem ("Save as a sound file...", [this, c = v[0].clip] { static std::unique_ptr<juce::FileChooser> f; f = std::make_unique<juce::FileChooser> ("Save the clip", juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile (juce::File::createLegalFileName (c.sample->name) + ".wav"), "*.wav"); f->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting | juce::FileBrowserComponent::canSelectFiles, [c] (const juce::FileChooser& q) { if (const auto file = q.getResult(); file != juce::File()) { const auto s = clipSample (c); if (! writeWav (file.withFileExtension ("wav"), s->audio, s->rate)) tell ("Could not save", file.getFullPathName()); } }); }); m.addSeparator();
    }
    else { m.addItem ("Paste   Ctrl+V", ! board.empty(), false, [this, line] { pasteClips (std::floor (line)); }); m.addItem ("Select all", ! p.pattern().tracks[(size_t) t].clips.empty(), false, [this, t] { p.selectTrack (t); clipKey ('A', juce::ModifierKeys::commandModifier); }); m.addSeparator(); }
    PopupMenu time; addTimeItems (time, t); m.addSubMenu ("Time", time); m.addItem ("Clear twinlane", ! p.pattern().tracks[(size_t) t].clips.empty(), false, [this, t] { clipsOn.clear(); p.editTrack (t, [] (PatternTrack& x, int) { x.clips.clear(); }); }); m.addItem ("Record into the twinlane, not the note lane", true, p.engine.armed[(size_t) t], [this, t] { p.setArmed (t, ! p.engine.armed[(size_t) t]); }); m.addItem ("Record a guitar into the twinlane, and its notes into the grid", true, p.engine.armed[(size_t) t] && p.song().tracks[(size_t) t].recordsNotes(), [this, t] { const bool on = p.engine.armed[(size_t) t] && p.song().tracks[(size_t) t].recordsNotes(); p.recordGuitar (t, ! on); }); m.showMenuAsync (PopupMenu::Options());
}

// ---------------------------------------------------------------- the settings of the chosen clips, along the bottom
static float dbOf (float v) { return std::round ((v * 42 - 24) * 10) / 10; } static double fadeOf (float v, const Clip& c) { return (double) v * v * c.length; } // most of the slider is for short ones
ClipView::ClipView (Processor& q, PatternView& w) : p (q), view (w)
{
    struct D { const char* n; float reset; std::function<String (float)> text; const char* help; };
    const D d[] = { { "Volume", 24 / 42.0f, [] (float v) { return v <= 0.001f ? String ("silent") : String (dbOf (v), 1) + " dB"; }, "How loud the chosen clips are" }, { "Pitch", 0.5f, [] (float v) { const int n = juce::roundToInt (v * 48) - 24; return (n > 0 ? "+" : "") + String (n) + " st"; }, "Tunes the clip in semitones. Its length stays as it is" }, { "Speed", 0.5f, [] (float v) { return "x" + String (std::pow (4.0, v * 2 - 1), 2); }, "How fast it plays, against how it was recorded. The clip gets longer or shorter" },
        { "Fade in", 0, [this] (float v) { const auto c = view.chosenClips(); return c.empty() ? String() : String (juce::roundToInt (fadeOf (v, c[0].clip) / c[0].clip.sample->rate * 1000)) + " ms"; }, "Also with the upper dot on the clip itself" }, { "Fade out", 0, [this] (float v) { const auto c = view.chosenClips(); return c.empty() ? String() : String (juce::roundToInt (fadeOf (v, c[0].clip) / c[0].clip.sample->rate * 1000)) + " ms"; }, "Also with the lower dot on the clip itself" }, { "Starts at", 0, [this] (float v) { return "step " + String (std::round (v * (float) p.pattern().lines * 16) / 16, 2); }, "The line it begins on, in sixteenths of a step" } };
    for (int i = 0; i < 6; ++i)
    {
        auto& k = knobs[(size_t) i]; addAndMakeVisible (k); k.name = d[i].n; k.reset = d[i].reset; k.text = d[i].text; k.setTooltip (d[i].help); k.colour = col::audio; k.nameW = 62; k.valueW = 84; k.centred = i == cPitch || i == cSpeed; k.wheel = i == cPitch ? 1 / 48.0f : i == cGain ? 0.5f / 42 : 0.01f; k.onTouch = [this] (bool on) { if (on) p.pushUndo(); };
        k.onChange = [this, i] (float v) { view.changeChosen ([&] (Clip& c, int t) { switch (i) { case cGain: c.gain = v <= 0.001f ? 0 : juce::Decibels::decibelsToGain (dbOf (v)); break; case cPitch: c.pitch = (float) (juce::roundToInt (v * 48) - 24); break; case cSpeed: setClipSpeed (c, p.song(), t, std::abs (v - 0.5f) < 0.004f ? 1 : std::pow (4.0, v * 2 - 1)); break; case cIn: c.fadeIn = (int) fadeOf (v, c); break; case cOut: c.fadeOut = (int) fadeOf (v, c); break; default: moveClip (c, std::min (p.pattern().lines - 0.25, std::round (v * (float) p.pattern().lines * 16) / 16.0)); } }, false); };
    }
    for (auto* b : { &split, &turn, &loud, &quiet, &twice, &more }) addAndMakeVisible (b); auto key = [this] (int c, int mods = 0) { return [this, c, mods] { view.key (juce::KeyPress (c, mods, 0)); }; }; split.onClick = key ('S'); turn.onClick = key ('R'); quiet.onClick = key ('M'); twice.onClick = [this] { view.doubleClips(); }; loud.onClick = [this] { view.changeChosen ([] (Clip& c, int) { levelClip (c, 0.98f); }); }; more.onClick = [this] { if (const auto c = view.chosenClips(); ! c.empty()) view.clipMenu (c[0].track, c[0].clip.startLine + 0.01); };
    split.setTooltip ("Cuts at the line of the cursor. Click in the clip first to set it.  Key: S"); turn.setTooltip ("Plays it backwards.  Key: R"); loud.setTooltip ("As loud as it goes without clipping"); quiet.setTooltip ("Key: M"); twice.setTooltip ("A copy right behind it.  Keys: Ctrl+D");
}
void ClipView::refresh()
{
    const auto v = view.chosenClips(); if (v.empty()) return; const auto& c = v[0].clip; const float x[] { c.gain <= 0 ? 0.0f : juce::jlimit (0.002f, 1.0f, (juce::Decibels::gainToDecibels (c.gain) + 24) / 42), (c.pitch + 24) / 48, (float) juce::jlimit (0.0, 1.0, std::log (std::max (0.01, clipSpeed (c, p.song(), v[0].track))) / std::log (4.0) / 2 + 0.5), (float) std::sqrt ((double) c.fadeIn / std::max (1, c.length)), (float) std::sqrt ((double) c.fadeOut / std::max (1, c.length)), (float) (c.startLine / p.pattern().lines) };
    for (size_t i = 0; i < 6; ++i) if (! knobs[i].held) knobs[i].set (x[i]); quiet.setToggleState (c.mute, juce::dontSendNotification); repaint();
}
void ClipView::resized()
{
    auto r = getLocalBounds().reduced (8, 4).withTrimmedLeft (122); const int w = r.getWidth() / 3; for (int i = 0; i < 6; ++i) knobs[(size_t) i].setBounds (r.getX() + (i % 3) * w, r.getY() + (i / 3) * kRowSmall, w - 14, kRowSmall - 2);
    auto b = r.withTop (r.getY() + 2 * kRowSmall).withHeight (kRowSmall - 1); const int q = (b.getWidth() - 14) / 6; for (auto* x : { &split, &turn, &loud, &quiet, &twice, &more }) x->setBounds (b.removeFromLeft (q).withTrimmedRight (4));
}
void ClipView::paint (juce::Graphics& g)
{
    g.fillAll (col::panel); const auto v = view.chosenClips(); if (v.empty()) return; const auto& c = v[0].clip; const auto& tr = p.song().tracks[(size_t) v[0].track]; auto r = getLocalBounds().reduced (10, 4).removeFromLeft (112); g.setFont (sans (12)); g.setColour (col::dim); g.drawText (view.everywhere() ? view.everyPatternsText() : v.size() > 1 ? String ((int) v.size()) + " clips" : "Clip", r.removeFromTop (18), juce::Justification::centredLeft);
    g.setFont (sans (14, true)); g.setColour (juce::Colours::white); g.drawFittedText (c.sample->name, r.removeFromTop (28), juce::Justification::centredLeft, 2, 0.75f); g.setFont (sans (12)); g.setColour (col::dim); g.drawFittedText (String (c.length / c.sample->rate, 2) + " s, " + (tr.twinStay ? "stays the same" : "follows tempo") + (tr.twinOwn ? ", " + String (tr.twinNum) + ":" + String (tr.twinDen) : String()), r.removeFromTop (18), juce::Justification::centredLeft, 1, 0.65f);
}
