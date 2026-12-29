#include "Editor.h"
#include <set>
using namespace tl; using juce::String; using juce::Rectangle; using juce::PopupMenu;

// The song as blocks. In the top bar it is one row that scrolls; in the overview it wraps, so all of it shows.
SongBar::SongBar (Processor& q, bool all) : p (q), wrap (all)
{
    if (! wrap) for (auto* b : { &less, &more }) addAndMakeVisible (b);
    less.onClick = [this] { scroll (-std::max (1, room() - 1)); }; more.onClick = [this] { scroll (std::max (1, room() - 1)); }; less.setTooltip ("Earlier blocks. The mouse wheel works too"); more.setTooltip ("Later blocks. The mouse wheel works too");
}
static int runAt (const std::vector<Song::Run>& v, int place) { for (int k = 0; k < (int) v.size(); ++k) if (place >= v[(size_t) k].at && place < v[(size_t) k].end()) return k; return -1; }
static std::set<int> runsOf (const std::vector<Song::Run>& v, const std::vector<int>& places) { std::set<int> k; for (int i : places) if (const int r = runAt (v, i); r >= 0) k.insert (r); return k; }
int SongBar::blocks (Processor& p) { return (int) runsOf (p.song().runs(), targets (p)).size(); }
// The places in the song that are chosen, always whole blocks: a pattern that repeats four times is four places.
std::vector<int> SongBar::targets (Processor& p)
{
    auto& v = p.ui.picked; const auto runs = p.song().runs(); auto on = runsOf (runs, v); const int n = (int) p.song().order.size();
    if (on.size() <= 1) // one block: always the one you are on
    {
        const auto& o = p.song().order; const int had = on.empty() ? -1 : runs[(size_t) *on.begin()].at, at = p.engine.songMode ? juce::jlimit (0, n - 1, p.engine.seqPos.load()) : had >= 0 && o[(size_t) had] == p.patternIndex() ? had : (int) (std::find (o.begin(), o.end(), p.patternIndex()) - o.begin());
        on.clear(); if (at < n) on.insert (runAt (runs, at));
    }
    v.clear(); for (int k : on) for (int i = runs[(size_t) k].at; i < runs[(size_t) k].end(); ++i) v.push_back (i); return v;
}
// How many times the chosen blocks play.
void SongBar::repeat (Processor& p, int times, bool undoable)
{
    const auto on = runsOf (p.song().runs(), targets (p)); if (on.empty()) return; const std::vector<int> which (on.begin(), on.end()); const auto before = p.song().runs(); int now = p.engine.seqPos; const int size = (int) p.song().order.size();
    if (times == before[(size_t) which[0]].times && which.size() == 1) return; p.edit ([&] (Song& s) { now = s.repeatBlocks (which, times, now); }, undoable); if ((int) p.song().order.size() == size && which.size() == 1) return tell ("The song is full", "It can hold 999 patterns, repeats included.");
    p.engine.seqPos = now; const auto runs = p.song().runs(); p.ui.picked.clear(); for (int k : which) p.ui.picked.push_back (runs[(size_t) k].at); p.ui.pickFrom = p.ui.picked[0]; p.sendChangeMessage();
}
void SongBar::go (Processor& p, int i)
{
    if (i < 0 || i >= (int) p.song().order.size()) return;
    if (p.engine.songMode) { p.engine.seqPos = i; if (p.engine.playing) p.engine.play(); }
    p.engine.editPattern = p.song().order[(size_t) i]; p.ui.line = std::min (p.ui.line, p.pattern().lines - 1); p.sendChangeMessage();
}
void SongBar::step (Processor& p, int by, bool extend)
{
    const auto v = targets (p); const int n = (int) p.song().order.size(); if (! extend) { const auto runs = p.song().runs(); const int from = v.empty() ? 0 : by > 0 ? v.back() : v.front(), i = runs[(size_t) std::max (0, runAt (runs, juce::jlimit (0, n - 1, from + by)))].at; p.ui.picked = { i }; p.ui.pickFrom = i; go (p, i); return; }
    if (v.empty()) return; if (blocks (p) == 1) p.ui.pickFrom = v[0]; const int end = juce::jlimit (0, n - 1, (p.ui.pickFrom == v.front() ? v.back() : v.front()) + by); p.ui.picked.clear(); for (int i = std::min (end, p.ui.pickFrom); i <= std::max (end, p.ui.pickFrom); ++i) p.ui.picked.push_back (i); p.sendChangeMessage();
}
void SongBar::duplicate (Processor& p, bool fresh)
{
    const auto v = targets (p); if (v.empty()) { const int k = p.patternIndex(); p.edit ([k] (Song& s) { s.patterns.push_back (std::make_shared<Pattern> (*s.patterns[(size_t) k])); s.order.push_back ((int) s.patterns.size() - 1); }); p.ui.picked = { (int) p.song().order.size() - 1 }; go (p, p.ui.picked[0]); return; }
    if (! fresh && blocks (p) == 1) return repeat (p, (int) v.size() + 1);
    int at = 0; p.edit ([&] (Song& s) { at = s.duplicateBlocks (v, fresh); }); if (at < 0) return tell ("The song is full", "It can hold 999 blocks.");
    if (p.engine.songMode && p.engine.playing) { if (p.engine.seqPos >= at) p.engine.seqPos = p.engine.seqPos + (int) v.size(); } else { if (p.engine.songMode) p.engine.seqPos = at; else p.engine.editPattern = p.song().order[(size_t) at]; }
    p.ui.picked.clear(); for (int i = 0; i < (int) v.size(); ++i) p.ui.picked.push_back (at + i); p.ui.pickFrom = at; p.sendChangeMessage();
}
void SongBar::erase (Processor& p)
{
    const auto v = targets (p); const int before = (int) std::count_if (v.begin(), v.end(), [&] (int i) { return i < p.engine.seqPos; }); const bool busy = p.engine.playing && p.engine.recording; int now = p.patternIndex();
    if (v.empty()) { if (std::find (p.song().order.begin(), p.song().order.end(), now) != p.song().order.end()) return; if (busy) return; p.edit ([&] (Song& s) { s.removePattern (now); }); p.engine.editPattern = std::min (now, (int) p.song().patterns.size() - 1); p.sendChangeMessage(); return; }
    std::vector<int> map; p.edit ([&] (Song& s) { map = s.removeBlocks (v, busy); }); // while a take is running the patterns keep their numbers
    p.engine.seqPos = juce::jlimit (0, (int) p.song().order.size() - 1, p.engine.seqPos - before); const int next = std::min (v.front(), (int) p.song().order.size() - 1);
    now = now < (int) map.size() ? map[(size_t) now] : -1; if (now < 0 || v.size() > 0) now = std::find (p.song().order.begin(), p.song().order.end(), now) != p.song().order.end() ? now : p.song().order[(size_t) next]; p.engine.editPattern = now;
    p.ui.picked.clear(); p.ui.picked = { p.engine.songMode ? p.engine.seqPos.load() : next }; if (! p.engine.songMode && p.song().order[(size_t) next] != now) p.ui.picked.clear(); p.ui.line = std::min (p.ui.line, p.pattern().lines - 1); p.sendChangeMessage();
}
void SongBar::move (Processor& p, int by)
{
    const auto on = runsOf (p.song().runs(), targets (p)); std::vector<int> which (on.begin(), on.end()); if (which.empty() || which.front() + by < 0 || which.back() + by >= (int) p.song().runs().size()) return; int now = p.engine.seqPos;
    p.edit ([&] (Song& s) { now = s.moveBlocks (which, by, now); }); p.engine.seqPos = now; p.ui.picked = which; p.ui.pickFrom = which[0]; if (! p.engine.songMode) p.engine.editPattern = p.song().order[(size_t) which[0]]; p.sendChangeMessage();
}

// Loops a block of the song, or lets it go on. In Pattern mode there is no song to stay in, so it turns to Song.
void SongBar::loop (Processor& p, int block, bool on)
{
    const auto runs = p.song().runs(); if (block < 0 || block >= (int) runs.size() || p.song().looped (runs[(size_t) block].at) == on) return; const auto r = runs[(size_t) block]; p.edit ([&] (Song& s) { s.loop (r, on); });
    if (on && ! p.engine.songMode) { const auto& o = p.song().order; const int now = p.patternIndex(); p.engine.seqPos = o[(size_t) r.at] == now ? r.at : (int) std::min (o.size() - 1, (size_t) (std::find (o.begin(), o.end(), now) - o.begin())); p.engine.songMode = true; } p.sendChangeMessage();
}

int SongBar::perRow() const { return std::max (1, getWidth() / cellW()); }
int SongBar::room() const { return std::max (1, (getWidth() - 2 * 20) / cellW()); }
void SongBar::scroll (int by) { left = juce::jlimit (0, std::max (0, (int) p.song().runs().size() - room()), left + by); looked = true; refresh(); }
void SongBar::refresh()
{
    if (! wrap)
    {
        const auto runs = p.song().runs(); const int n = (int) runs.size(), most = std::max (0, n - room()); const auto v = targets (p); const int at = std::max (0, runAt (runs, p.engine.songMode && p.engine.playing ? p.engine.seqPos.load() : v.empty() ? 0 : v.back()));
        if (at != seen) { seen = at; looked = false; } if (! looked) { if (at < left) left = at; else if (at >= left + room()) left = at - room() + 1; } left = juce::jlimit (0, most, left); // follows the song until you scroll away
        less.setVisible (most > 0); more.setVisible (most > 0); less.setEnabled (left > 0); more.setEnabled (left < most);
    }
    else if (const int h = height(); h != getHeight()) setSize (getWidth(), h);
    repaint();
}
int SongBar::height() const { return ((int) p.song().runs().size() + perRow() - 1) / perRow() * rowH; }
void SongBar::resized() { less.setBounds (0, topH, 18, getHeight() - topH); more.setBounds (getWidth() - 18, topH, 18, getHeight() - topH); }
Rectangle<int> SongBar::cell (int i) const { if (wrap) return { i % perRow() * cellW(), i / perRow() * rowH, cellW() - 2, rowH - 2 }; const int x = (int) p.song().runs().size() > getWidth() / cellW() ? 20 : 0; return { x + (i - left) * cellW(), 0, cellW() - 2, getHeight() }; }
int SongBar::blockAt (juce::Point<int> at) const { const int n = (int) p.song().runs().size(); for (int i = wrap ? 0 : left; i < n; ++i) { if (cell (i).expanded (1, 1).contains (at)) return i; if (! wrap && i > left + room() + 2) break; } return -1; }
void SongBar::paint (juce::Graphics& g)
{
    const auto& o = p.song().order; const auto runs = p.song().runs(); const int n = (int) runs.size(), cur = p.patternIndex(), shown = wrap ? n : std::min (n, left + (n > getWidth() / cellW() ? room() : n)), pos = p.engine.seqPos; const auto on = runsOf (runs, targets (p));
    for (int i = wrap ? 0 : left; i < shown; ++i)
    {
        const auto& r = runs[(size_t) i]; auto q = cell (i); const auto ring = q.removeFromTop (loopH); const auto top = q.removeFromTop (timesH);
        { // the loop switch: those that touch are one
            const bool lit = p.song().looped (r.at), next = lit && p.song().looped (r.end()), warm = i == overLoop; auto b = ring.withTrimmedBottom (3); g.setColour (lit ? col::play : col::bg); g.fillRect (next ? b.withWidth (cellW()) : b); if (! lit) { g.setColour (warm ? juce::Colours::white : col::line.brighter (0.3f)); g.drawRect (b); }
            g.setColour (lit ? juce::Colours::black : juce::Colours::white.withAlpha (warm ? 1.0f : 0.5f)); const auto c = b.toFloat().getCentre(); juce::Path a; a.addCentredArc (c.x, c.y, 6.0f, 3.8f, 0, 0.9f, juce::MathConstants<float>::twoPi + 0.1f, true); g.strokePath (a, juce::PathStrokeType (1.5f)); juce::Path t; t.addTriangle (c.x - 0.5f, c.y - 7.0f, c.x - 0.5f, c.y - 0.6f, c.x + 4.4f, c.y - 3.8f); g.fillPath (t);
        } const bool here = p.engine.songMode ? pos >= r.at && pos < r.end() : o[(size_t) r.at] == cur, sel = on.size() > 1 && on.count (i) > 0, busy = here && p.engine.songMode && p.engine.playing && r.times > 1;
        // how often it plays, and while it does, which time this is
        const bool hot = i == over, more = r.times > 1; const auto box = top.withTrimmedBottom (3); g.setColour (more ? col::audio.withAlpha (hot ? 0.75f : 0.5f) : col::bg); g.fillRect (box); g.setColour (hot ? juce::Colours::white : more ? col::audio : col::line.brighter (0.3f)); g.drawRect (box);
        g.setColour (more || hot ? juce::Colours::white : col::text); g.setFont (sans (13, more)); g.drawText (busy ? String (pos - r.at + 1) + "/" + String (r.times) : "x" + String (r.times), box, juce::Justification::centred, false);
        g.setFont (sans (13)); g.setColour (sel ? col::blue.withAlpha (0.75f) : here ? (p.engine.playing ? col::now.brighter (0.4f) : col::cursor) : col::raised); g.fillRect (q); if (sel && here) { g.setColour (p.engine.playing ? col::code : juce::Colours::white); g.drawRect (q, 2); }
        g.setColour (here || sel ? juce::Colours::white : col::text); g.drawText (String (o[(size_t) r.at] + 1), q, juce::Justification::centred);
    }
}
// The row of numbers: click for a list, drag or scroll to change it.
void SongBar::timesMenu (int block)
{
    PopupMenu m; const int now = p.song().runs()[(size_t) block].times; m.addSectionHeader ("Plays this many times"); for (int n : { 1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 24, 32, 64 }) m.addItem (n == 1 ? String ("1   once") : String (n), true, n == now, [this, n] { repeat (p, n); }); if (! p.engine.songMode) { m.addSeparator(); m.addItem ("Repeats count when Song is on, not Pattern", false, false, [] {}); }
    m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (cell (block).withTrimmedTop (loopH).removeFromTop (timesH))));
}
void SongBar::pickForTimes (int i) { const auto runs = p.song().runs(); if (const auto on = runsOf (runs, targets (p)); on.size() > 1 && on.count (i)) return; p.ui.picked = { runs[(size_t) i].at }; p.ui.pickFrom = runs[(size_t) i].at; if (! (p.engine.songMode && p.engine.playing)) go (p, runs[(size_t) i].at); }
void SongBar::mouseMove (const juce::MouseEvent& e) { const int i = blockAt (e.getPosition()), wasLoop = std::exchange (overLoop, i >= 0 && onLoop (i, e.getPosition()) ? i : -1); const int was = std::exchange (over, i >= 0 && onTimes (i, e.getPosition()) ? i : -1); if (over != was || overLoop != wasLoop) { setMouseCursor (over >= 0 || overLoop >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); repaint(); } }
void SongBar::mouseUp (const juce::MouseEvent& e) { looping = -1; const int i = std::exchange (timing, -1); if (i >= 0 && ! e.mouseWasDraggedSinceMouseDown()) timesMenu (i); }
String SongBar::getTooltip() { return overLoop >= 0 ? String (p.song().looped (p.song().runs()[(size_t) std::min (overLoop, (int) p.song().runs().size() - 1)].at) ? "Looped: the song stays here. Click and it goes on after this pattern" : "Loop this pattern. Drag across several to loop them together") : over >= 0 ? "How many times this pattern plays before the song goes on. Click for a list, or drag up and down" : wrap ? String() : "The song. Drag across blocks to choose several, right-click for more. The number above each is how many times it plays"; }
void SongBar::range (int to) { auto& v = p.ui.picked; v.clear(); for (int i = std::min (to, p.ui.pickFrom); i <= std::max (to, p.ui.pickFrom); ++i) v.push_back (i); p.sendChangeMessage(); } // places in the song
void SongBar::mouseDown (const juce::MouseEvent& e)
{
    if (auto* ed = findParentComponentOfClass<Editor>(); ed && ! wrap) ed->grabKeyboardFocus();
    const int block = blockAt (e.getPosition()); drag = block; timing = -1; looping = -1; if (block < 0) return; if (onLoop (block, e.getPosition())) { drag = -1; if (e.mods.isPopupMenu()) { PopupMenu m; m.addItem ("Loop nothing", p.song().anyLoop(), false, [this] { p.edit ([] (Song& s) { s.loops.clear(); }); p.sendChangeMessage(); }); m.showMenuAsync (PopupMenu::Options()); return; } looping = block; loopTo = ! p.song().looped (p.song().runs()[(size_t) block].at); loop (p, block, loopTo); return; } if (onTimes (block, e.getPosition())) { pickForTimes (block); drag = -1; timing = block; timesFrom = p.song().runs()[(size_t) block].times; timesMoved = false; return; }
    const auto runs = p.song().runs(); const int i = runs[(size_t) block].at; auto v = targets (p); const bool in = std::binary_search (v.begin(), v.end(), i);
    if (e.mods.isPopupMenu()) { if (! in) { p.ui.picked = { i }; p.ui.pickFrom = i; go (p, i); } drag = -1; return menu(); }
    if (e.mods.isShiftDown()) { if (blocks (p) == 1) p.ui.pickFrom = v[0]; return range (i); }
    if (e.mods.isCommandDown()) { auto& w = p.ui.picked; if (in) std::erase_if (w, [&] (int x) { return runAt (runs, x) == block; }); else w.push_back (i); std::sort (w.begin(), w.end()); p.ui.pickFrom = i; if (runsOf (runs, w).size() == 1 && ! p.engine.songMode) go (p, w[0]); p.sendChangeMessage(); return; }
    p.ui.picked = { i }; p.ui.pickFrom = i; go (p, i);
}
void SongBar::mouseDrag (const juce::MouseEvent& e) { if (looping >= 0) { if (const int i = blockAt (e.getPosition()); i >= 0 && i != looping) { const int step = i > looping ? 1 : -1; while (looping != i) { looping += step; loop (p, looping, loopTo); } } return; } if (timing >= 0) { const int to = juce::jlimit (1, 99, timesFrom - e.getDistanceFromDragStartY() / 8); if (timing < (int) p.song().runs().size() && to != p.song().runs()[(size_t) timing].times) { repeat (p, to, ! timesMoved); timesMoved = true; } return; } if (drag < 0 || e.mods.isCommandDown() || e.mods.isPopupMenu()) return; if (! wrap && e.x > getWidth() - 18) scroll (1); else if (! wrap && e.x < 18) scroll (-1); if (const int i = blockAt (e.getPosition()); i >= 0 && i != drag) { drag = i; range (p.song().runs()[(size_t) i].at); } }
void SongBar::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { if (const int i = blockAt (e.getPosition()); i >= 0 && onTimes (i, e.getPosition())) { const float d = w.deltaY; if (d == 0) return; pickForTimes (i); return repeat (p, p.song().runs()[(size_t) i].times + (d > 0 ? 1 : -1)); } if (wrap) return juce::Component::mouseWheelMove (e, w); const float d = std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY; scroll (d > 0 ? -2 : 2); }
void SongBar::menu()
{
    const auto v = targets (p); PopupMenu m, set; const String what = blocks (p) > 1 ? " " + String (blocks (p)) + " blocks" : String(); const int n = (int) p.song().order.size(); if (v.empty()) return;
    m.addItem ("Duplicate" + what + " as new patterns", [this] { duplicate (p, true); }); m.addItem (blocks (p) > 1 ? "Repeat" + what + " (the same patterns again)" : String ("Play it once more"), [this] { duplicate (p, false); }); m.addItem ("Delete" + what, [this] { erase (p); }); m.addSeparator();
    m.addItem ("Move earlier", v.front() > 0, false, [this] { move (p, -1); }); m.addItem ("Move later", v.back() + 1 < n, false, [this] { move (p, 1); });
    for (int k = 0; k < (int) p.song().patterns.size(); ++k) set.addItem ("Pattern " + String (k + 1), [this, v, k] { p.edit ([&] (Song& s) { for (int i : v) if (i < (int) s.order.size()) s.order[(size_t) i] = k; }); }); m.addSubMenu ("Change to", set);
    { PopupMenu bars; const auto& pat = *p.song().patterns[(size_t) p.song().order[(size_t) v.front()]]; const int lpb = p.song().lpb; auto put = [this, v] (int steps) { p.edit ([&] (Song& s) { for (int i : v) if (i < (int) s.order.size()) { auto& q = s.patterns[(size_t) s.order[(size_t) i]]; auto x = std::make_shared<Pattern> (*q); x->bar = steps; q = x; } }); }; bars.addItem ("As the song", true, pat.bar == 0, [put] { put (0); }); for (auto [n2, d] : std::initializer_list<std::pair<int, int>> { { 2, 4 }, { 3, 4 }, { 4, 4 }, { 5, 4 }, { 6, 4 }, { 7, 4 }, { 5, 8 }, { 6, 8 }, { 7, 8 }, { 9, 8 }, { 11, 8 }, { 12, 8 }, { 13, 8 }, { 15, 8 } }) if (n2 * lpb * 4 % d == 0) { const int steps = n2 * lpb * 4 / d; bars.addItem (String (n2) + "/" + String (d), true, pat.bar == steps, [put, steps] { put (steps); }); } m.addSubMenu ("Bars in the sheet music", bars); } m.addSeparator();
    m.addItem ("Select all", [this, n] { p.ui.picked.clear(); for (int i = 0; i < n; ++i) p.ui.picked.push_back (i); p.ui.pickFrom = 0; p.sendChangeMessage(); }); m.showMenuAsync (PopupMenu::Options());
}

// The whole song at once, with everything you can do to a selection.
SongPanel::SongPanel (Processor& q) : p (q), bar (q, true)
{
    addAndMakeVisible (port); port.setViewedComponent (&bar, false); port.setScrollBarsShown (true, false); for (auto* b : { &dup, &rep, &early, &late, &del, &all }) addAndMakeVisible (b);
    dup.onClick = [this] { SongBar::duplicate (p, true); }; rep.onClick = [this] { SongBar::duplicate (p, false); }; early.onClick = [this] { SongBar::move (p, -1); }; late.onClick = [this] { SongBar::move (p, 1); }; del.onClick = [this] { SongBar::erase (p); };
    all.onClick = [this] { p.ui.picked.clear(); for (int i = 0; i < (int) p.song().order.size(); ++i) p.ui.picked.push_back (i); p.ui.pickFrom = 0; p.sendChangeMessage(); };
    dup.setTooltip ("Copies that you can change on their own"); rep.setTooltip ("The same patterns again: a change to one changes both"); p.addChangeListener (this); setSize (15 * 40 + 26, 380); refresh();
}
SongPanel::~SongPanel() { p.removeChangeListener (this); }
void SongPanel::refresh() { const auto n = SongBar::blocks (p); const String c = n > 1 ? " " + String (n) : String(); dup.setButtonText ("Duplicate" + c); del.setButtonText ("Delete" + c); bar.setSize (port.getWidth() - 10, bar.getHeight()); bar.refresh(); repaint(); }
void SongPanel::resized() { auto r = getLocalBounds().reduced (8); r.removeFromTop (22); auto b = r.removeFromBottom (27); r.removeFromBottom (6); port.setBounds (r); const int w = (b.getWidth() - 15) / 6; for (auto* x : { &dup, &rep, &early, &late, &del, &all }) { x->setBounds (b.removeFromLeft (w)); b.removeFromLeft (3); } }
void SongPanel::paint (juce::Graphics& g)
{
    g.fillAll (col::panel); g.setFont (sans (13)); g.setColour (col::dim); juce::StringArray spare; const auto& o = p.song().order; for (int k = 0; k < (int) p.song().patterns.size(); ++k) if (std::find (o.begin(), o.end(), k) == o.end()) spare.add (String (k + 1));
    g.drawFittedText ("The number on top is how many times it plays. Drag or Shift+click to select." + (spare.isEmpty() ? String() : "   Not in the song: " + spare.joinIntoString (" ")), getLocalBounds().reduced (10, 8).removeFromTop (18), juce::Justification::centredLeft, 1, 0.8f);
}
