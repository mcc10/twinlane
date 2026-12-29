#include "InstFinder.h"
#include "Editor.h"
#include "ProjectIO.h"
#include "Font.h"
using juce::String; using juce::PopupMenu;

InstFinder::InstFinder (juce::Component& o, const String& where, const PopupMenu& from, std::function<void()> menu, std::function<void()> closed, std::function<void()> heard) : owner (o), title (where), onClosed (std::move (closed)), onHeard (std::move (heard))
{
    flatten (from, {}, all); auto place = [] (const Item& i) { const auto& g = i.group; return g.startsWith ("Twinlane") ? 0 : g.startsWith ("Modular") ? 1 : g.startsWith ("SuperCollider synth") ? 2 : g.startsWith ("VST") ? 3 : g.startsWith ("A copy") ? 5 : 4; }; std::stable_sort (all.begin(), all.end(), [&] (auto& a, auto& b) { return place (a) < place (b); }); for (auto* c : std::initializer_list<juce::Component*> { &find, &list, &shut, &tree }) addAndMakeVisible (c); find.setFont (sans (17)); find.setTextToShowWhenEmpty ("Find an instrument or a sound", col::dim.brighter (0.3f)); find.onTextChange = [this] { fill(); }; find.addKeyListener (this); find.onReturnKey = [this] { go (list.getSelectedRow(), true); }; find.onEscapeKey = [this] { leave(); }; shut.onClick = [this] { leave(); }; tree.onClick = [m = std::move (menu)] { m(); };
    shut.setTooltip ("Keep what is chosen now (Esc)"); tree.setTooltip ("The same as menus"); list.setModel (this); list.setRowHeight (38); list.setColour (juce::ListBox::backgroundColourId, col::bg);
}
void InstFinder::flatten (const PopupMenu& m, const String& path, std::vector<Item>& out)
{
    PopupMenu::MenuItemIterator it (m); while (it.next())
    {
        auto& i = it.getItem(); if (i.isSeparator || i.isSectionHeader || ! i.isEnabled) continue; if (i.subMenu != nullptr) { if (i.text.startsWith ("Move a file") || i.text.startsWith ("Could not be")) continue; flatten (*i.subMenu, path.isEmpty() ? i.text : path + ", " + i.text, out); continue; } if (! i.action) continue;
        Item x; x.title = i.text.upToFirstOccurrenceOf ("   ", false, false).trim(); x.about = i.text.fromFirstOccurrenceOf ("   ", false, false).trim(); x.group = path.isEmpty() ? String ("Twinlane's own") : path; x.act = i.action; x.asks = x.title.endsWith ("...") || x.title.startsWith ("Look for") || x.title == "Open the folder"; x.colour = path.startsWith ("VST") ? col::inst : path.startsWith ("A copy") ? col::vol : path.isEmpty() ? col::fx : col::play; out.push_back (std::move (x));
    }
}
void InstFinder::soundsFrom (const juce::File& folder, std::function<void (juce::File)> chosen)
{
    if (! folder.isDirectory()) return; juce::Component::SafePointer<InstFinder> me (this); const auto wild = tl::audioWildcard() + ";" + tl::kFonts; juce::Thread::launch ([me, folder, wild, chosen]
    {
        std::vector<juce::File> v; const auto t0 = juce::Time::getMillisecondCounter(); for (const auto& e : juce::RangedDirectoryIterator (folder, true, wild, juce::File::findFiles | juce::File::ignoreHiddenFiles)) { v.push_back (e.getFile()); if (v.size() >= 20000 || juce::Time::getMillisecondCounter() - t0 > 8000) break; }
        juce::MessageManager::callAsync ([me, v = std::move (v), folder, chosen] { if (! me) return; for (auto& f : v) { const auto in = f.getParentDirectory() == folder ? String() : f.getParentDirectory().getRelativePathFrom (folder); me->sounds.push_back ({ f.getFileNameWithoutExtension(), "Sounds in " + folder.getFileName(), in.isEmpty() ? f.getFileExtension().substring (1).toUpperCase() : in, [chosen, f] { chosen (f); }, col::vol }); } me->fill(); });
    });
}
std::vector<InstFinder::Item> InstFinder::look (const String& text) const
{
    const auto words = juce::StringArray::fromTokens (text.trim(), " ", {}); auto rank = [&] (const Item& i) { int n = 0; for (auto& w : words) { if (w.isEmpty()) continue; const int k = i.title.startsWithIgnoreCase (w) ? 1 : i.title.containsIgnoreCase (" " + w) ? 2 : i.title.containsIgnoreCase (w) ? 3 : i.group.containsIgnoreCase (w) ? 5 : i.about.containsIgnoreCase (w) ? 6 : 1000; if (k == 1000) return k; n += k; } return n; };
    std::vector<std::pair<int, const Item*>> v; for (auto& i : all) if (const int k = rank (i); k < 1000) v.push_back ({ k, &i }); int n = 0; for (auto& i : sounds) if (const int k = rank (i); k < 1000 && ++n <= 400) v.push_back ({ k * 2 + 1, &i }); std::stable_sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.first < b.first; }); std::vector<Item> r; for (auto& x : v) r.push_back (*x.second); return r;
}
void InstFinder::fill()
{
    find.setTextToShowWhenEmpty (hint, col::dim.brighter (0.3f));     items.clear(); if (find.getText().trim().isNotEmpty()) items = look (find.getText()); else
    {
        juce::StringArray was; was.addTokens (settings().getValue ("recentInst"), "|", ""); String now; if (remembers) for (auto& w : was) for (auto& i : all) if (w.isNotEmpty() && w == i.title) { if (now.isEmpty()) { now = "Lately"; items.push_back ({ now, {}, {}, {}, {}, true }); } items.push_back (i); break; }
        for (auto& i : all) { if (i.group != now) { now = i.group; items.push_back ({ now, {}, {}, {}, {}, true }); } items.push_back (i); } if (! sounds.empty()) items.push_back ({ String (sounds.size()) + " sounds in your folder: type to find one", {}, {}, {}, {}, true });
    }
    list.updateContent(); list.repaint(); int first = 0; while (first < (int) items.size() && items[(size_t) first].head) ++first; if (first < (int) items.size()) list.selectRow (first); else list.deselectAllRows(); if (first <= 1) list.scrollToEnsureRowIsOnscreen (0); repaint();
}
void InstFinder::go (int k, bool close)
{
    if (k < 0 || k >= (int) items.size() || items[(size_t) k].head) return; const auto i = items[(size_t) k]; if (close && last == i.title + i.group) { leave(); return; } // Enter on what plays already: keep it
    juce::StringArray was; was.addTokens (settings().getValue ("recentInst"), "|", ""); was.removeString (i.title); if (! i.asks) was.insert (0, i.title); while (was.size() > 6) was.remove (6); if (remembers) settings().setValue ("recentInst", was.joinIntoString ("|")); last = i.title + i.group; info = i.title; auto act = i.act; act(); if (close || i.asks) leave(); else { if (onHeard) onHeard(); find.grabKeyboardFocus(); repaint(); }
}
void InstFinder::leave() { auto c = onClosed; juce::MessageManager::callAsync ([c, o = juce::Component::SafePointer<juce::Component> (&owner)] { if (o && c) c(); }); }
bool InstFinder::keyPressed (const juce::KeyPress& k, juce::Component*) { const int by = k == juce::KeyPress::downKey ? 1 : k == juce::KeyPress::upKey ? -1 : 0; if (by == 0) return false; int n = list.getSelectedRow() + by; while (n >= 0 && n < (int) items.size() && items[(size_t) n].head) n += by; if (n >= 0 && n < (int) items.size()) list.selectRow (n); return true; }
void InstFinder::paintListBoxItem (int k, juce::Graphics& g, int w, int h, bool on)
{
    if (k < 0 || k >= (int) items.size()) return; const auto& i = items[(size_t) k]; if (i.head) { g.setColour (col::inst); g.setFont (sans (14, true)); g.drawText (i.title, 10, 8, w - 16, h - 10, juce::Justification::centredLeft); return; } if (on) { g.setColour (col::cursor.withAlpha (0.8f)); g.fillRect (0, 0, w, h); } g.setColour (i.colour); g.fillRect (0, 3, 4, h - 6);
    g.setColour (col::text); g.setFont (sans (16)); g.drawText (i.title, 14, 2, w - 20, 20, juce::Justification::centredLeft); g.setColour (col::text.withAlpha (on ? 0.9f : 0.6f)); g.setFont (sans (12.5f)); const bool typed = find.getText().trim().isNotEmpty(); g.drawText (! typed ? i.about : i.about.isEmpty() ? i.group : i.about + "   (" + i.group + ")", 14, 20, w - 20, 16, juce::Justification::centredLeft);
}
void InstFinder::paint (juce::Graphics& g) { g.fillAll (col::panel); g.setColour (col::text); g.setFont (sans (13.5f)); g.drawText (info.isEmpty() ? title : title + ":  " + info, 8, 4, getWidth() - 16, 20, juce::Justification::centredLeft); g.setColour (col::text.withAlpha (0.6f)); g.setFont (sans (12.5f)); g.drawText ("Click to try it, your keyboard plays it. Enter keeps it", 8, getHeight() - 20, getWidth() - 16, 18, juce::Justification::centredLeft); }
void InstFinder::resized() { auto a = getLocalBounds().reduced (8, 0); a.removeFromTop (26); a.removeFromBottom (22); auto t = a.removeFromTop (32); shut.setBounds (t.removeFromRight (56)); t.removeFromRight (4); tree.setBounds (t.removeFromRight (56)); t.removeFromRight (4); find.setBounds (t); a.removeFromTop (5); list.setBounds (a); }
