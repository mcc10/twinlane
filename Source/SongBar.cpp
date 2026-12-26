#include "Editor.h"
using namespace tl; using juce::String; using juce::Rectangle; using juce::PopupMenu;

// The song as blocks. In the top bar it is one row that scrolls; in the overview it wraps, so all of it shows.
SongBar::SongBar (Processor& q, bool all) : p (q), wrap (all)
{
    if (! wrap) for (auto* b : { &less, &more }) addAndMakeVisible (b);
    less.onClick = [this] { scroll (-std::max (1, room() - 1)); }; more.onClick = [this] { scroll (std::max (1, room() - 1)); }; less.setTooltip ("Earlier blocks. The mouse wheel works too"); more.setTooltip ("Later blocks. The mouse wheel works too");
}
std::vector<int> SongBar::targets (Processor& p)
{
    auto& v = p.ui.picked; const int n = (int) p.song().order.size(); std::erase_if (v, [n] (int i) { return i < 0 || i >= n; }); std::sort (v.begin(), v.end());
    if (v.size() <= 1) // one block: always the one you are on
    {
        const auto& o = p.song().order; int at = p.engine.songMode ? juce::jlimit (0, n - 1, p.engine.seqPos.load()) : ! v.empty() && o[(size_t) v[0]] == p.patternIndex() ? v[0] : (int) (std::find (o.begin(), o.end(), p.patternIndex()) - o.begin());
        v.clear(); if (at < n) v.push_back (at);
    }
    return v;
}
void SongBar::go (Processor& p, int i)
{
    if (i < 0 || i >= (int) p.song().order.size()) return;
    if (p.engine.songMode) { p.engine.seqPos = i; if (p.engine.playing) p.engine.play(); }
    p.engine.editPattern = p.song().order[(size_t) i]; p.ui.line = std::min (p.ui.line, p.pattern().lines - 1); p.sendChangeMessage();
}
void SongBar::step (Processor& p, int by, bool extend)
{
    const auto v = targets (p); const int n = (int) p.song().order.size(); if (! extend) { const int from = v.empty() ? 0 : by > 0 ? v.back() : v.front(), i = juce::jlimit (0, n - 1, from + by); p.ui.picked = { i }; p.ui.pickFrom = i; go (p, i); return; }
    if (v.empty()) return; if (v.size() == 1) p.ui.pickFrom = v[0]; const int end = juce::jlimit (0, n - 1, (p.ui.pickFrom == v.front() ? v.back() : v.front()) + by); p.ui.picked.clear(); for (int i = std::min (end, p.ui.pickFrom); i <= std::max (end, p.ui.pickFrom); ++i) p.ui.picked.push_back (i); p.sendChangeMessage();
}
void SongBar::duplicate (Processor& p, bool fresh)
{
    const auto v = targets (p); if (v.empty()) { const int k = p.patternIndex(); p.edit ([k] (Song& s) { s.patterns.push_back (std::make_shared<Pattern> (*s.patterns[(size_t) k])); s.order.push_back ((int) s.patterns.size() - 1); }); p.ui.picked = { (int) p.song().order.size() - 1 }; go (p, p.ui.picked[0]); return; }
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
    auto v = targets (p); const int n = (int) p.song().order.size(); if (v.empty() || v.front() + by < 0 || v.back() + by >= n) return; const int on = p.engine.seqPos; int moved = on;
    p.edit ([&] (Song& s) { auto one = [&] (int i) { std::swap (s.order[(size_t) i], s.order[(size_t) (i + by)]); if (moved == i) moved = i + by; else if (moved == i + by) moved = i; }; if (by < 0) for (int i : v) one (i); else for (auto i = v.rbegin(); i != v.rend(); ++i) one (*i); });
    p.engine.seqPos = moved; for (auto& i : p.ui.picked) i += by; p.ui.pickFrom += by; p.sendChangeMessage();
}

int SongBar::perRow() const { return std::max (1, getWidth() / cellW()); }
int SongBar::room() const { return std::max (1, (getWidth() - 2 * 20) / cellW()); }
void SongBar::scroll (int by) { left = juce::jlimit (0, std::max (0, (int) p.song().order.size() - room()), left + by); looked = true; refresh(); }
void SongBar::refresh()
{
    if (! wrap)
    {
        const int n = (int) p.song().order.size(), most = std::max (0, n - room()); const auto v = targets (p); const int at = p.engine.songMode && p.engine.playing ? p.engine.seqPos.load() : v.empty() ? 0 : v.back();
        if (at != seen) { seen = at; looked = false; } if (! looked) { if (at < left) left = at; else if (at >= left + room()) left = at - room() + 1; } left = juce::jlimit (0, most, left); // follows the song until you scroll away
        less.setVisible (most > 0); more.setVisible (most > 0); less.setEnabled (left > 0); more.setEnabled (left < most);
    }
    else if (const int h = height(); h != getHeight()) setSize (getWidth(), h);
    repaint();
}
int SongBar::height() const { return ((int) p.song().order.size() + perRow() - 1) / perRow() * rowH; }
void SongBar::resized() { less.setBounds (0, 0, 18, getHeight()); more.setBounds (getWidth() - 18, 0, 18, getHeight()); }
Rectangle<int> SongBar::cell (int i) const { if (wrap) return { i % perRow() * cellW(), i / perRow() * rowH, cellW() - 2, rowH - 2 }; const int x = (int) p.song().order.size() > getWidth() / cellW() ? 20 : 0; return { x + (i - left) * cellW(), 0, cellW() - 2, getHeight() }; }
int SongBar::blockAt (juce::Point<int> at) const { for (int i = wrap ? 0 : left; i < (int) p.song().order.size(); ++i) { if (cell (i).expanded (1, 1).contains (at)) return i; if (! wrap && i > left + room() + 2) break; } return -1; }
void SongBar::paint (juce::Graphics& g)
{
    const auto& o = p.song().order; const int cur = p.patternIndex(), shown = wrap ? (int) o.size() : std::min ((int) o.size(), left + ((int) o.size() > getWidth() / cellW() ? room() : (int) o.size())); const auto v = targets (p); g.setFont (sans (13));
    for (int i = wrap ? 0 : left; i < shown; ++i)
    {
        const auto q = cell (i); const bool on = p.engine.songMode ? i == p.engine.seqPos : o[(size_t) i] == cur, sel = v.size() > 1 && std::binary_search (v.begin(), v.end(), i);
        g.setColour (sel ? col::blue.withAlpha (0.75f) : on ? (p.engine.playing ? col::now.brighter (0.4f) : col::cursor) : col::raised); g.fillRect (q); if (sel && on) { g.setColour (p.engine.playing ? col::code : juce::Colours::white); g.drawRect (q, 2); }
        g.setColour (on || sel ? juce::Colours::white : col::text); g.drawText (String (o[(size_t) i] + 1), q, juce::Justification::centred);
        if (wrap && i % 4 == 0) { g.setColour (col::dim); g.setFont (sans (9)); g.drawText (String (i + 1), q.reduced (3, 1), juce::Justification::topLeft); g.setFont (sans (13)); }
    }
}
void SongBar::range (int to) { auto& v = p.ui.picked; v.clear(); for (int i = std::min (to, p.ui.pickFrom); i <= std::max (to, p.ui.pickFrom); ++i) v.push_back (i); p.sendChangeMessage(); }
void SongBar::mouseDown (const juce::MouseEvent& e)
{
    if (auto* ed = findParentComponentOfClass<Editor>(); ed && ! wrap) ed->grabKeyboardFocus();
    const int i = blockAt (e.getPosition()); drag = i; if (i < 0) return; auto v = targets (p); const bool in = std::binary_search (v.begin(), v.end(), i);
    if (e.mods.isPopupMenu()) { if (! in) { p.ui.picked = { i }; p.ui.pickFrom = i; go (p, i); } drag = -1; return menu(); }
    if (e.mods.isShiftDown()) { if (v.size() == 1) p.ui.pickFrom = v[0]; return range (i); }
    if (e.mods.isCommandDown()) { auto& w = p.ui.picked; if (in) std::erase (w, i); else w.push_back (i); std::sort (w.begin(), w.end()); p.ui.pickFrom = i; if (w.size() == 1 && ! p.engine.songMode) go (p, w[0]); p.sendChangeMessage(); return; }
    p.ui.picked = { i }; p.ui.pickFrom = i; go (p, i);
}
void SongBar::mouseDrag (const juce::MouseEvent& e) { if (drag < 0 || e.mods.isCommandDown() || e.mods.isPopupMenu()) return; if (! wrap && e.x > getWidth() - 18) scroll (1); else if (! wrap && e.x < 18) scroll (-1); if (const int i = blockAt (e.getPosition()); i >= 0 && i != drag) { drag = i; range (i); } }
void SongBar::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { if (wrap) return juce::Component::mouseWheelMove (e, w); const float d = std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY; scroll (d > 0 ? -2 : 2); }
void SongBar::menu()
{
    const auto v = targets (p); PopupMenu m, set; const String what = v.size() > 1 ? " " + String (v.size()) + " blocks" : String(); const int n = (int) p.song().order.size(); if (v.empty()) return;
    m.addItem ("Duplicate" + what + " as new patterns", [this] { duplicate (p, true); }); m.addItem ("Repeat" + what + " (the same patterns again)", [this] { duplicate (p, false); }); m.addItem ("Delete" + what, [this] { erase (p); }); m.addSeparator();
    m.addItem ("Move earlier", v.front() > 0, false, [this] { move (p, -1); }); m.addItem ("Move later", v.back() + 1 < n, false, [this] { move (p, 1); });
    for (int k = 0; k < (int) p.song().patterns.size(); ++k) set.addItem ("Pattern " + String (k + 1), [this, v, k] { p.edit ([&] (Song& s) { for (int i : v) if (i < (int) s.order.size()) s.order[(size_t) i] = k; }); }); m.addSubMenu ("Change to", set); m.addSeparator();
    m.addItem ("Select all", [this, n] { p.ui.picked.clear(); for (int i = 0; i < n; ++i) p.ui.picked.push_back (i); p.ui.pickFrom = 0; p.sendChangeMessage(); }); m.showMenuAsync (PopupMenu::Options());
}

// The whole song at once, with everything you can do to a selection.
SongPanel::SongPanel (Processor& q) : p (q), bar (q, true)
{
    addAndMakeVisible (port); port.setViewedComponent (&bar, false); port.setScrollBarsShown (true, false); for (auto* b : { &dup, &rep, &early, &late, &del, &all }) addAndMakeVisible (b);
    dup.onClick = [this] { SongBar::duplicate (p, true); }; rep.onClick = [this] { SongBar::duplicate (p, false); }; early.onClick = [this] { SongBar::move (p, -1); }; late.onClick = [this] { SongBar::move (p, 1); }; del.onClick = [this] { SongBar::erase (p); };
    all.onClick = [this] { p.ui.picked.clear(); for (int i = 0; i < (int) p.song().order.size(); ++i) p.ui.picked.push_back (i); p.ui.pickFrom = 0; p.sendChangeMessage(); };
    dup.setTooltip ("Copies that you can change on their own"); rep.setTooltip ("The same patterns again: a change to one changes both"); p.addChangeListener (this); setSize (16 * 38 + 26, 330); refresh();
}
SongPanel::~SongPanel() { p.removeChangeListener (this); }
void SongPanel::refresh() { const auto n = SongBar::targets (p).size(); const String c = n > 1 ? " " + String (n) : String(); dup.setButtonText ("Duplicate" + c); del.setButtonText ("Delete" + c); bar.setSize (port.getWidth() - 10, bar.getHeight()); bar.refresh(); repaint(); }
void SongPanel::resized() { auto r = getLocalBounds().reduced (8); r.removeFromTop (22); auto b = r.removeFromBottom (27); r.removeFromBottom (6); port.setBounds (r); const int w = (b.getWidth() - 15) / 6; for (auto* x : { &dup, &rep, &early, &late, &del, &all }) { x->setBounds (b.removeFromLeft (w)); b.removeFromLeft (3); } }
void SongPanel::paint (juce::Graphics& g)
{
    g.fillAll (col::panel); g.setFont (sans (13)); g.setColour (col::dim); juce::StringArray spare; const auto& o = p.song().order; for (int k = 0; k < (int) p.song().patterns.size(); ++k) if (std::find (o.begin(), o.end(), k) == o.end()) spare.add (String (k + 1));
    g.drawFittedText ("Drag or Shift+click to select, Ctrl+click to add." + (spare.isEmpty() ? String() : "   Not in the song: " + spare.joinIntoString (" ")), getLocalBounds().reduced (10, 8).removeFromTop (18), juce::Justification::centredLeft, 1, 0.8f);
}
