#include "Editor.h"
#include "Font.h"
using namespace tl; using juce::String; using juce::File; using juce::PopupMenu;

BrowserView::BrowserView (Processor& pr, std::function<void (SamplePtr)> l, bool pads) : p (pr), loadTo (std::move (l)), forPads (pads)
{
    for (auto* c : std::initializer_list<juce::Component*> { &up, &place, &star, &autoB, &loadB, &stopB, &vol, &find }) addAndMakeVisible (c);
    up.onClick = [this] { open (folder.getParentDirectory()); }; place.onClick = [this] { places(); }; star.onClick = [this] { toggleBookmark(); };
    autoB.setToggleState (settings().getBoolValue ("autoPlay", true), juce::dontSendNotification); autoB.setTooltip ("Play a sample as soon as you click it");
    autoB.onClick = [this] { autoB.setToggleState (! autoB.getToggleState(), juce::dontSendNotification); settings().setValue ("autoPlay", autoB.getToggleState()); };
    loadB.onClick = [this] { load(); }; addChildComponent (swapB); swapB.setVisible (! forPads); swapB.setTooltip ("On: the file takes the place of the selected instrument, or of the selected pad of a drum rack, and your notes play it. Off: it goes into an empty slot and nothing is lost"); swapB.onClick = [this] { settings().setValue ("browserReplaces", ! replaces()); refresh(); }; refresh(); stopB.onClick = [this] { ++job; p.engine.audition (nullptr); };
    vol.set (settings().getDoubleValue ("auditionVolume", 70)); p.engine.auditionGain = (float) vol.value / 100; vol.onChange = [this] (double v) { p.engine.auditionGain = (float) v / 100; settings().setValue ("auditionVolume", v); };
    find.setTextToShowWhenEmpty ("Filter this folder", col::dim); find.setFont (sans (13)); find.setColour (juce::TextEditor::outlineColourId, col::line); find.onTextChange = [this] { filter(); };
    find.onEscapeKey = [this] { find.clear(); filter(); grabKeyboardFocus(); }; find.onReturnKey = [this] { grabKeyboardFocus(); if (sel < 0) select (0, true); };
    setWantsKeyboardFocus (true);
    File start (settings().getValue ("browserFolder")); if (! start.isDirectory()) start = File::getSpecialLocation (File::userMusicDirectory); if (! start.isDirectory()) start = File::getSpecialLocation (File::userHomeDirectory);
    open (start);
}
BrowserView::~BrowserView() { ++job; pool.removeAllJobs (true, 4000); p.engine.audition (nullptr); }

void BrowserView::open (const File& f)
{
    if (! f.isDirectory()) return;
    folder = f; settings().setValue ("browserFolder", f.getFullPathName()); all.clear(); rows.clear(); sel = -1; top = 0; info = "Reading folder..."; find.setText ({}, false);
    star.setToggleState (bookmarks().contains (f.getFullPathName()), juce::dontSendNotification); repaint();
    pool.addJob ([f, w = juce::Component::SafePointer<BrowserView> (this)] // off the message thread: network and USB folders can be slow
    {
        std::vector<Row> found; const auto wild = audioWildcard() + ";*.mid;*.midi;" + kFonts;
        for (const auto& e : juce::RangedDirectoryIterator (f, false, "*", File::findFilesAndDirectories | File::ignoreHiddenFiles))
        {
            if (e.isDirectory() || juce::WildcardFileFilter (wild, {}, {}).isFileSuitable (e.getFile())) found.push_back ({ e.getFile(), e.isDirectory() });
            if (found.size() >= 20000) break;
        }
        std::sort (found.begin(), found.end(), [] (auto& a, auto& b) { return a.folder != b.folder ? a.folder : a.file.getFileName().compareNatural (b.file.getFileName()) < 0; });
        juce::MessageManager::callAsync ([w, f, found = std::move (found)] { if (w && w->folder == f) { w->all = found; w->filter(); } });
    });
}
void BrowserView::filter()
{
    const auto keep = sel >= 0 && sel < (int) rows.size() ? rows[(size_t) sel].file : File(); const auto t = find.getText().trim(); rows.clear(); sel = -1; int files = 0;
    for (auto& r : all) if (t.isEmpty() || r.file.getFileName().containsIgnoreCase (t)) { if (r.file == keep) sel = (int) rows.size(); rows.push_back (r); files += ! r.folder; }
    info = files == 0 ? String ("No sounds or MIDI here") : String (files) + (files == 1 ? " file" : " files"); top = 0; repaint();
}
void BrowserView::select (int i, bool play)
{
    if (rows.empty()) return;
    sel = juce::jlimit (0, (int) rows.size() - 1, i); const int vis = std::max (1, list.getHeight() / 20);
    if (sel < top) top = sel; else if (sel >= top + vis) top = sel - vis + 1;
    if (play && ! rows[(size_t) sel].folder) hear (rows[(size_t) sel].file);
    repaint();
}
void BrowserView::hear (const File& f)
{
    if (isMidiFile (f.getFullPathName())) { ++job; p.engine.audition (nullptr); info = midiSays (f); repaint(); return; } // it has no sound of its own
    if (isFont (f.getFullPathName())) { ++job; p.engine.audition (nullptr); String wrong; const auto n = (int) fontPresets (f, wrong).size(); info = wrong.isNotEmpty() ? wrong : f.hasFileExtension ("sfz") ? String ("SFZ instrument. Load it to play it") : "SoundFont, " + String (n) + (n == 1 ? " preset" : " presets") + ". Load it to choose one"; repaint(); return; }
    const int mine = ++job;
    pool.addJob ([this, f, mine, w = juce::Component::SafePointer<BrowserView> (this)] // the destructor waits for this job, so `job` is safe to read
    {
        if (job != mine) return; // clicked past it already
        auto s = loadAudioFile (f, 30);
        juce::MessageManager::callAsync ([w, s, mine, name = f.getFileName()]
        {
            if (! w || w->job != mine) return;
            if (s) { w->info = String (s->length() / s->rate, 2) + (s->length() >= s->rate * 30 - 1 ? "+ s  " : " s  ") + String (s->rate / 1000, 1) + " kHz  " + (s->audio.getNumChannels() > 1 ? "stereo" : "mono"); w->p.engine.audition (s); }
            else w->info = "Cannot read " + name;
            w->repaint();
        });
    });
}
void BrowserView::load()
{
    if (sel < 0 || rows[(size_t) sel].folder) return; if (const auto f = rows[(size_t) sel].file.getFullPathName(); isMidiFile (f)) return dropMidi (p, f, p.ui.track); if (isFont (rows[(size_t) sel].file.getFullPathName())) { if (p.openFont) p.openFont (rows[(size_t) sel].file, ! forPads && replaces() ? p.ui.inst : -1); return; }
    if (auto s = loadAudioFile (rows[(size_t) sel].file)) loadTo (s); else tell ("Could not load", rows[(size_t) sel].file.getFileName());
}

juce::StringArray BrowserView::bookmarks() const { auto a = juce::StringArray::fromLines (settings().getValue ("bookmarks")); a.removeEmptyStrings(); return a; }
void BrowserView::toggleBookmark()
{
    auto a = bookmarks(); const auto path = folder.getFullPathName(); if (a.contains (path)) a.removeString (path); else a.add (path);
    settings().setValue ("bookmarks", a.joinIntoString ("\n")); star.setToggleState (a.contains (path), juce::dontSendNotification);
}
void BrowserView::places()
{
    PopupMenu m; const auto marks = bookmarks();
    if (! marks.isEmpty()) { m.addSectionHeader ("Bookmarks"); for (auto& b : marks) m.addItem (File (b).getFileName().isEmpty() ? b : File (b).getFileName(), File (b).isDirectory(), false, [this, b] { open (File (b)); }); m.addSeparator(); }
    for (auto [n, l] : std::initializer_list<std::pair<const char*, File::SpecialLocationType>> { { "Music", File::userMusicDirectory }, { "Documents", File::userDocumentsDirectory }, { "Desktop", File::userDesktopDirectory }, { "Home", File::userHomeDirectory } })
        if (const auto f = File::getSpecialLocation (l); f.isDirectory()) m.addItem (n, [this, f] { open (f); });
    if (const auto d = File::getSpecialLocation (File::userHomeDirectory).getChildFile ("Downloads"); d.isDirectory()) m.addItem ("Downloads", [this, d] { open (d); });
    juce::Array<File> roots; File::findFileSystemRoots (roots); m.addSeparator(); for (auto& f : roots) m.addItem (f.getFullPathName(), [this, f] { open (f); });
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (place));
}

void BrowserView::refresh() // the button says what it will do
{
    if (forPads) { loadB.setTooltip ("Load onto the selected pad (or double-click the file)"); return; } const bool on = replaces(); swapB.setToggleState (on, juce::dontSendNotification); loadB.setToggleState (on, juce::dontSendNotification); const auto& all = p.song().instruments; const auto* i = p.ui.inst < (int) all.size() ? all[(size_t) p.ui.inst].get() : nullptr;
    loadB.setButtonText (! on ? String ("Load") : i && i->rack ? "Replace the pad" : "Replace " + String (p.ui.inst).paddedLeft ('0', 2)); loadB.setTooltip ((on ? i && i->rack ? String ("Puts the file on the selected pad, in place of what is there") : i ? "Puts the file in place of " + i->name + ". Your notes stay and play it" : String ("Puts the file in the selected slot") : i && i->rack ? String ("Loads onto an empty pad of the rack") : String ("Loads into an empty slot")) + ". Double-clicking a file does the same");
}
void BrowserView::resized()
{
    auto r = getLocalBounds().reduced (6); auto a = r.removeFromTop (24); up.setBounds (a.removeFromLeft (40)); a.removeFromLeft (4); place.setBounds (a.removeFromLeft (62)); a.removeFromLeft (4); star.setBounds (a);
    r.removeFromTop (22); find.setBounds (r.removeFromTop (24)); r.removeFromTop (4);
    auto b = r.removeFromBottom (24); autoB.setBounds (b.removeFromLeft (76)); b.removeFromLeft (4); stopB.setBounds (b.removeFromLeft (44)); b.removeFromLeft (4); vol.setBounds (b.removeFromLeft (62)); b.removeFromLeft (4); if (! forPads) { swapB.setBounds (b.removeFromLeft (62)); b.removeFromLeft (4); } loadB.setBounds (b);
    r.removeFromBottom (22); list = r;
}
void BrowserView::paint (juce::Graphics& g)
{
    g.fillAll (col::panel); g.setFont (sans (12)); g.setColour (col::dim);
    g.drawText (folder.getFullPathName(), 8, 31, getWidth() - 16, 20, juce::Justification::centredLeft); g.drawText (info, 8, list.getBottom(), getWidth() - 16, 22, juce::Justification::centredLeft);
    g.setColour (col::bg); g.fillRect (list); g.setFont (sans (13));
    for (int i = top; i < (int) rows.size() && (i - top) * 20 < list.getHeight(); ++i)
    {
        const auto& row = rows[(size_t) i]; auto r = juce::Rectangle<int> (list.getX(), list.getY() + (i - top) * 20, list.getWidth(), 20).getIntersection (list);
        if (i == sel) { g.setColour (hasKeyboardFocus (true) ? col::play : col::line.brighter (0.2f)); g.fillRect (r); }
        const bool dark = i == sel && hasKeyboardFocus (true); auto t = r.reduced (6, 0);
        if (row.folder) { g.setColour (dark ? col::bg : col::play); auto ic = t.removeFromLeft (14); g.fillRect (ic.getX(), r.getY() + 6, 5, 2); g.fillRect (ic.getX(), r.getY() + 8, 10, 7); } else t.removeFromLeft (14);
        g.setColour (dark ? col::bg : row.folder ? col::text : col::note.withAlpha (0.9f)); g.drawText (row.file.getFileName(), t, juce::Justification::centredLeft);
    }
    if ((int) rows.size() * 20 > list.getHeight()) { const float h = (float) list.getHeight(), total = (float) rows.size() * 20; g.setColour (col::line.brighter (0.3f)); g.fillRect ((float) list.getRight() - 4, (float) list.getY() + h * (float) top * 20 / total, 4.0f, std::max (12.0f, h * h / total)); }
}
void BrowserView::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus(); if (! list.contains (e.getPosition())) return;
    const int i = top + (e.y - list.getY()) / 20; if (i >= (int) rows.size()) return;
    select (i, autoB.getToggleState() && ! e.mods.isPopupMenu());
    if (e.mods.isPopupMenu() && ! rows[(size_t) i].folder)
    {
        PopupMenu m; const auto f = rows[(size_t) i].file; if (isMidiFile (f.getFullPathName())) { m.addItem ("Put it on the selected channel", [this] { load(); }); m.addItem ("Show in Explorer", [f] { f.revealToUser(); }); m.showMenuAsync (PopupMenu::Options()); return; } if (isFont (f.getFullPathName())) { m.addItem ("Replace the selected instrument with it", [this, f] { if (p.openFont) p.openFont (f, p.ui.inst); }); m.addItem ("Load into the first empty slot", [this, f] { if (p.openFont) p.openFont (f, -1); }); m.addItem ("Show in Explorer", [f] { f.revealToUser(); }); m.showMenuAsync (PopupMenu::Options()); return; } m.addItem ("Play", [this, f] { hear (f); }); m.addItem ("Load into the selected slot", [this] { load(); });
        m.addItem ("Replace the selected instrument with it", [this, f] { if (auto s = loadAudioFile (f)) p.replaceInstrument (p.ui.inst, makeInstrument (s)); }); m.addItem ("Load into the first empty slot", [this, f] { if (auto s = loadAudioFile (f)) p.addInstrument (makeInstrument (s)); }); m.addItem ("Show in Explorer", [f] { f.revealToUser(); }); m.showMenuAsync (PopupMenu::Options());
    }
}
void BrowserView::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! list.contains (e.getPosition()) || sel < 0) return;
    if (rows[(size_t) sel].folder) open (File (rows[(size_t) sel].file)); else load();
}
void BrowserView::mouseDrag (const juce::MouseEvent& e)
{
    if (e.getDistanceFromDragStart() < 8 || ! list.contains (e.getMouseDownPosition()) || sel < 0 || rows[(size_t) sel].folder) return;
    if (auto* d = juce::DragAndDropContainer::findParentDragContainerFor (this); d != nullptr && ! d->isDragAndDropActive())
    {
        const auto name = rows[(size_t) sel].file.getFileName(); juce::Image im (juce::Image::ARGB, 180, 22, true); { juce::Graphics g (im); g.setColour (col::play); g.fillRoundedRectangle (0, 0, 180, 22, 4); g.setColour (col::bg); g.setFont (sans (13)); g.drawText (name, 8, 0, 164, 22, juce::Justification::centredLeft); }
        d->startDragging (rows[(size_t) sel].file.getFullPathName(), this, juce::ScaledImage (im));
    }
}
void BrowserView::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) { top = juce::jlimit (0, std::max (0, (int) rows.size() - list.getHeight() / 20), top + (w.deltaY > 0 ? -3 : 3)); repaint(); }
bool BrowserView::keyPressed (const juce::KeyPress& k)
{
    using K = juce::KeyPress; const int c = k.getKeyCode(); const bool play = autoB.getToggleState(); if (k.getModifiers().isAltDown()) return false; // Alt with the arrows: the instruments
    if (c == K::downKey) { select (sel + 1, play); return true; } if (c == K::upKey) { select (sel - 1, play); return true; }
    if (c == K::pageDownKey) { select (sel + 15, play); return true; } if (c == K::pageUpKey) { select (sel - 15, play); return true; }
    if (c == K::returnKey && sel >= 0) { if (rows[(size_t) sel].folder) open (File (rows[(size_t) sel].file)); else load(); return true; }
    if (c == K::rightKey && sel >= 0) { if (rows[(size_t) sel].folder) open (File (rows[(size_t) sel].file)); else hear (rows[(size_t) sel].file); return true; }
    if (c == K::leftKey) { open (folder.getParentDirectory()); return true; }
    return false; // Space, note keys and shortcuts carry on to the main window
}
