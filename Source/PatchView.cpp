#include "Editor.h"
#include "Manual.h"
using namespace tl; using juce::String; using juce::File; using juce::Rectangle; using juce::Colour; using juce::PopupMenu;

// The window of a patch: examples and your own patches on the left, a picture of the patch, its knobs, and the way into its own editor.
namespace
{
struct Item { String title, about; int example = -1; File file; bool head = false; };

struct Picture : juce::Component // the boxes and cords of a Pd patch, read from its file
{
    struct Box { Rectangle<float> r; String text; int kind; }; struct Cord { int a, o, b, i; }; std::vector<Box> boxes; std::vector<Cord> cords; Rectangle<float> all; float zoom = 1;
    void set (const String& text)
    {
        boxes.clear(); cords.clear(); all = {}; int depth = 0; auto lines = juce::StringArray::fromTokens (patchFiles (text)[0].text.replace ("\\;", "\x01").replaceCharacters ("\r\n", "  "), ";", {});
        auto words = [] (const juce::StringArray& s, int from) { auto t = s; t.removeRange (0, from); return t.joinIntoString (" ").replace (" \\,", ",").replace ("\\,", ",").replace ("\\$", "$").replace (" \x01", ";").replace ("\x01", ";").upToFirstOccurrenceOf (", f ", false, false); };
        for (auto& line : lines)
        {
            auto s = juce::StringArray::fromTokens (line.trim(), " ", {}); s.removeEmptyStrings(); if (s.size() < 2) continue; if (s[0] == "#N" && s[1] == "canvas") { ++depth; continue; } if (s[0] != "#X") continue;
            if (s[1] == "restore") { --depth; if (depth != 1) continue; add (s[2].getFloatValue(), s[3].getFloatValue(), words (s, 4).isEmpty() ? "graph" : words (s, 4), 0); continue; } if (depth != 1) continue;
            if (s[1] == "connect") { cords.push_back ({ s[2].getIntValue(), s[3].getIntValue(), s[4].getIntValue(), s[5].getIntValue() }); continue; } if (s[1] == "coords" || s[1] == "array" || s[1] == "f") continue; const int kind = s[1] == "msg" ? 1 : s[1] == "text" ? 2 : s[1] == "floatatom" || s[1] == "symbolatom" || s[1] == "listbox" ? 3 : 0;
            auto t = words (s, 4); if (kind == 3) t = "0"; for (auto* g : { "hsl", "vsl", "nbx", "tgl", "hradio", "vradio", "bng", "vu", "cnv" }) if (kind == 0 && s[4] == g) t = String (g); if (kind == 2 && t.startsWith ("tl-info")) t = t.fromFirstOccurrenceOf (" - ", false, false); add (s[2].getFloatValue(), s[3].getFloatValue(), t, kind);
        }
        for (auto& b : boxes) all = all.isEmpty() ? b.r : all.getUnion (b.r); all = all.expanded (14); fit();
    }
    void add (float x, float y, const String& t, int kind) { const float w = kind == 2 ? std::min (460.0f, 7.3f * (float) t.length() + 8) : std::max (30.0f, 7.3f * (float) t.length() + 10); boxes.push_back ({ { x, y, w, kind == 2 && t.length() > 62 ? 36.0f : 20.0f }, t, kind }); }
    void fit() { if (auto* v = findParentComponentOfClass<juce::Viewport>()) { const float w = (float) v->getWidth(), h = (float) v->getHeight(); zoom = all.isEmpty() ? 1.0f : juce::jlimit (0.62f, 1.25f, std::min (w / all.getWidth(), h / all.getHeight())); setSize (std::max ((int) w - 2, (int) (all.getWidth() * zoom)), std::max ((int) h - 2, (int) (all.getHeight() * zoom))); } repaint(); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (Colour (0xffe9e9e6)); g.addTransform (juce::AffineTransform::translation (-all.getX(), -all.getY()).scaled (zoom)); int outs[2] {}; juce::ignoreUnused (outs); std::vector<int> io (boxes.size(), 1), ii (boxes.size(), 1); for (auto& c : cords) if (c.a < (int) boxes.size() && c.b < (int) boxes.size() && c.a >= 0 && c.b >= 0) { io[(size_t) c.a] = std::max (io[(size_t) c.a], c.o + 1); ii[(size_t) c.b] = std::max (ii[(size_t) c.b], c.i + 1); }
        auto at = [] (const Rectangle<float>& r, int k, int n) { return n < 2 ? r.getX() + 4 : r.getX() + 4 + (r.getWidth() - 8) * (float) k / (float) (n - 1); };
        for (auto& c : cords) if (c.a < (int) boxes.size() && c.b < (int) boxes.size() && c.a >= 0 && c.b >= 0) { const auto& a = boxes[(size_t) c.a]; const auto& b = boxes[(size_t) c.b]; const bool sig = a.text.upToFirstOccurrenceOf (" ", false, false).endsWithChar ('~') || a.text.startsWith ("pd ") || a.text.startsWith ("clone"); g.setColour (sig ? Colour (0xff2c62d6) : Colour (0xff55575c)); g.drawLine (at (a.r, c.o, io[(size_t) c.a]), a.r.getBottom(), at (b.r, c.i, ii[(size_t) c.b]), b.r.getY(), sig ? 1.8f : 1.0f); }
        g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 12.5f, juce::Font::plain)));
        for (auto& b : boxes)
        {
            if (b.kind == 2) { g.setColour (Colour (0xff5a5d63)); g.drawFittedText (b.text, b.r.toNearestInt(), juce::Justification::topLeft, 3, 1.0f); continue; } juce::Path p; if (b.kind == 1) { p.startNewSubPath (b.r.getTopLeft()); p.lineTo (b.r.getRight() + 5, b.r.getY()); p.lineTo (b.r.getRight(), b.r.getY() + 5); p.lineTo (b.r.getRight(), b.r.getBottom() - 5); p.lineTo (b.r.getRight() + 5, b.r.getBottom()); p.lineTo (b.r.getBottomLeft()); p.closeSubPath(); } else p.addRectangle (b.r);
            const bool knob = b.text.startsWith ("tl-knob"); g.setColour (knob ? Colour (0xffcfe0ff) : Colour (0xfffafafa)); g.fillPath (p); g.setColour (Colour (0xff3b3d42)); g.strokePath (p, juce::PathStrokeType (1.0f)); g.drawText (b.text, b.r.translated (5, 0), juce::Justification::centredLeft, false);
        }
    }
};

// Pd itself: where it is, and opening a patch in it with tl-knob within reach
File findPd() { const File own (settings().getValue ("program-pd")); if (own.exists()) return own; for (auto* v : { "ProgramFiles", "ProgramFiles(x86)", "LOCALAPPDATA" }) { const auto base = juce::SystemStats::getEnvironmentVariable (v, {}); if (base.isEmpty()) continue; for (auto* n : { "Pd/bin/pd.exe", "Pd/bin/wish85.exe", "Programs/Pd/bin/pd.exe" }) if (const auto f = File (base).getChildFile (n); f.existsAsFile()) return f; for (auto& d : File (base).findChildFiles (File::findDirectories, false, "Pd*")) if (const auto f = d.getChildFile ("bin/pd.exe"); f.existsAsFile()) return f; } if (File ("/usr/bin/pd").existsAsFile()) return File ("/usr/bin/pd"); return {}; }
}

struct PatchWindow : juce::AudioProcessorEditor, juce::ListBoxModel, juce::FileDragAndDropTarget, juce::Timer
{
    explicit PatchWindow (PatchPlug& q) : juce::AudioProcessorEditor (q), p (q), ins (q.getPluginDescription().isInstrument), typed (q.language().program.isEmpty()), code (CodeBox::cs)
    {
        setLookAndFeel (&look); for (juce::Component* c : { (juce::Component*) &find, (juce::Component*) &list, (juce::Component*) &edit, (juce::Component*) &again, (juce::Component*) &save, (juce::Component*) &back, (juce::Component*) &more, (juce::Component*) &view, (juce::Component*) &knobPort }) addAndMakeVisible (c);
        find.setFont (sans (15)); find.setTextToShowWhenEmpty ("Find a patch", col::dim.brighter (0.3f)); find.onTextChange = [this] { fill(); }; list.setModel (this); list.setRowHeight (25); list.setColour (juce::ListBox::backgroundColourId, col::bg); view.setViewedComponent (&picture, false); knobPort.setViewedComponent (&knobBox, false); knobPort.setScrollBarsShown (true, false);
        edit.setButtonText ("Open in " + p.language().program); edit.onClick = [this] { if (typed) runCode(); else open(); }; helpB.onClick = [this] { if (helpFromPatch()) helpFromPatch() ({}, typed ? 1 : 2); }; addAndMakeVisible (helpB);
        if (typed) { edit.setButtonText ("Run  (Ctrl+Enter)"); addAndMakeVisible (code); view.setVisible (false); code.onRun = code.onEval = [this] { code.block(); runCode(); }; code.onHelp = [this] (const String& w) { const auto& m = Manual::csound(); String word = w; if (! m.has (w)) { const auto h = m.hint (code.doc.getTextBetween ({ code.doc, 0 }, code.getCaretPos())); if (h.name.isNotEmpty()) word = h.name; } if (helpFromPatch()) helpFromPatch() (word, 1); }; code.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 15.0f, juce::Font::plain))); }
        again.onClick = [this] { if (! p.reload()) say ("This patch is not in a file yet. Use Save as new, or Open in " + p.language().program + "."); }; save.onClick = [this] { if (typed && p.file().existsAsFile()) { runCode(); say (p.saveAs (p.file()) ? "Saved to " + p.file().getFullPathName() : String ("It could not be saved there.")); } else saveNew(); }; back.onClick = [this] { if (was.empty()) return; const auto b = was.back(); was.pop_back(); p.load (b.text, b.name, b.file, true); p.another = true; p.knobsChanged = true; }; more.onClick = [this] { menu(); };
        edit.setTooltip (typed ? String ("Plays what is written now. If there is a mistake, the line above says where") : "Edit it in " + p.language().program + ". Every time you save there, it changes here"); helpB.setTooltip (typed ? "Every opcode, with examples. Ctrl+D looks up the word at the cursor" : "Every object of Pd, and what goes in and out"); again.setTooltip ("Read the file again now"); save.setTooltip ("Keep it as a patch of your own"); back.setTooltip ("The patch that was here before you chose another"); fill(); setResizable (true, true); setResizeLimits (720, 420, 2400, 1600); setSize (1020, 620); startTimerHz (20);
    }
    ~PatchWindow() override { setLookAndFeel (nullptr); }
    void runCode() { const auto t = code.doc.getAllContent(); if (t == p.text() && p.problem().isEmpty()) { p.load (t, p.title, p.file(), true); return; } p.load (t, p.title, p.file(), true); p.knobsChanged = true; }
    void say (const String& t) { told = t; toldUntil = juce::Time::getMillisecondCounter() + 9000; repaint(); }
    void timerCallback() override { if (seen != p.version) { seen = p.version; told = {}; if (typed) { if (code.doc.getAllContent() != patchFiles (p.text())[0].text) { code.loadContent (patchFiles (p.text())[0].text); code.doc.clearUndoHistory(); } } else picture.set (p.text()); build(); fillLater = true; repaint(); } if (fillLater) { fillLater = false; fill(); } for (size_t k = 0; k < knobs.size(); ++k) if (! knobs[k]->held) knobs[k]->set (p.knobValue ((int) k)); if (told.isNotEmpty() && juce::Time::getMillisecondCounter() > toldUntil) { told = {}; repaint(); } back.setEnabled (! was.empty()); again.setEnabled (p.file().existsAsFile()); if (typed) { const bool own = p.file().existsAsFile(), fresh = code.doc.getAllContent() != p.text(); save.setButtonText (own ? "Save" : "Save as new"); if (fresh != unrun) { unrun = fresh; edit.setColour (Btn::buttonColourId, fresh ? col::now : col::raised); edit.repaint(); } } }
    void build()
    {
        knobs.clear(); for (int i = 0; i < p.knobCount(); ++i) { auto k = std::make_unique<Knob>(); const auto& q = p.knob (i); k->name = q.name; k->colour = ins ? col::inst : col::play; k->reset = q.knob (q.start); k->value = p.knobValue (i); k->text = [this, i] (float v) { auto* a = p.getParameters()[i]; const auto u = a->getLabel(); return a->getText (v, 20) + (u.isEmpty() ? String() : " " + u); }; k->onChange = [this, i] (float v) { p.setKnob (i, v); }; knobBox.addAndMakeVisible (*k); knobs.push_back (std::move (k)); } resized();
    }
    // ---- the list
    void fill()
    {
        items.clear(); const auto want = find.getText().trim(); auto fits = [&] (const String& a, const String& b, const String& c) { return want.isEmpty() || a.containsIgnoreCase (want) || b.containsIgnoreCase (want) || c.containsIgnoreCase (want); }; const auto root = patchFolder (p.language()); String now;
        for (auto& f : ownPatches (p.language())) { if (p.language().isInstrument (f.loadFileAsString()) != ins) continue; const auto dir = f.getParentDirectory(); String g = "My patches"; if (dir != root && dir.getFileName() != f.getFileNameWithoutExtension()) g << " / " << dir.getRelativePathFrom (root).replaceCharacter ('\\', '/'); if (! fits (f.getFileNameWithoutExtension(), g, {})) continue; if (g != now) { items.push_back ({ g, {}, -1, {}, true }); now = g; } items.push_back ({ f.getFileNameWithoutExtension(), f.getFullPathName(), -1, f, false }); }
        if (items.empty() && want.isEmpty()) { items.push_back ({ "My patches", {}, -1, {}, true }); items.push_back ({ "Save as new puts yours here", {}, -1, {}, false }); } all = p.language().examples(); for (int i = 0; i < (int) all.size(); ++i) { const auto& e = all[(size_t) i]; if (e.instrument != ins || ! fits (e.name, e.group, e.about)) continue; if (e.group != now) { items.push_back ({ e.group, {}, -1, {}, true }); now = e.group; } items.push_back ({ e.name, e.about, i, {}, false }); }
        list.updateContent(); quiet = true; list.deselectAllRows(); for (int i = 0; i < (int) items.size(); ++i) if (! items[(size_t) i].head && ((items[(size_t) i].example >= 0 && p.file() == File() && items[(size_t) i].title == p.title) || (items[(size_t) i].file != File() && items[(size_t) i].file == p.file()))) list.selectRow (i, want.isNotEmpty()); quiet = false; list.repaint();
    }
    int getNumRows() override { return (int) items.size(); } juce::String getTooltipForRow (int r) override { return r >= 0 && r < (int) items.size() ? items[(size_t) r].about : String(); }
    void paintListBoxItem (int r, juce::Graphics& g, int w, int h, bool sel) override { if (r < 0 || r >= (int) items.size()) return; const auto& i = items[(size_t) r]; if (i.head) { g.setColour (col::inst); g.setFont (sans (13, true)); g.drawText (i.title, 8, 3, w - 12, h - 3, juce::Justification::centredLeft); return; } if (sel) { g.setColour (col::cursor); g.fillRect (0, 0, w, h); } const bool can = i.example >= 0 || i.file != File(); g.setColour (can ? col::text : col::dim); g.setFont (sans (15)); g.drawText (i.title, 20, 0, w - 24, h, juce::Justification::centredLeft); }
    void selectedRowsChanged (int r) override { if (! quiet && r >= 0 && r < (int) items.size()) pick (items[(size_t) r]); }
    void keepThis() { was.push_back ({ typed ? code.doc.getAllContent() : p.text(), p.title, p.file() }); if (was.size() > 30) was.erase (was.begin()); }
    void pick (const Item& i) { if (i.example >= 0) { keepThis(); const auto& e = all[(size_t) i.example]; p.load (e.text, e.name, {}, false); } else if (i.file.existsAsFile()) take (i.file); }
    void take (const File& f) { keepThis(); p.load (p.language().gather (f.loadFileAsString(), f.getParentDirectory()), f.getFileNameWithoutExtension(), f, false); }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return f[0].endsWithIgnoreCase ("." + p.language().extension); } void filesDropped (const juce::StringArray& f, int, int) override { take (File (f[0])); }
    // ---- its file
    void open()
    {
        const auto pd = findPd(); const auto f = p.workingCopy(); if (f == File()) { say ("It could not be written to " + patchFolder (p.language()).getFullPathName()); return; } fillLater = true;
        if (pd.existsAsFile() && pd.startAsProcess ("-path \"" + pdLibrary().getFullPathName() + "\" -open \"" + f.getFullPathName() + "\"")) { say ("Opened in Pd. Save there with Ctrl+S and it changes here."); return; }
        for (auto* n : { "tl-knob.pd", "tl-knob~.pd", "tl-env~.pd", "tl-shift~.pd", "tl-clock.pd" }) if (p.text().contains (String (n).dropLastCharacters (3))) pdLibrary().getChildFile (n).copyFileTo (f.getSiblingFile (n));
        PopupMenu m; m.addSectionHeader ("Pure Data was not found on this computer"); m.addItem ("Get it from puredata.info (free)", [] { juce::URL ("https://puredata.info/downloads/pure-data").launchInDefaultBrowser(); }); m.addItem ("Show me where it is...", [this] { choosePd(); }); m.addItem ("Open it with whatever opens .pd files here", [this, f] { if (f.startAsProcess()) say ("Opened. Save there with Ctrl+S and it changes here."); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (edit));
    }
    void choosePd() { chooser = std::make_unique<juce::FileChooser> ("Where is Pd? Choose pd.exe, in its bin folder", File (juce::SystemStats::getEnvironmentVariable ("ProgramFiles", {})), "*.exe"); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) { settings().setValue ("program-pd", c.getResult().getFullPathName()); open(); } }); }
    void saveNew()
    {
        const auto dir = patchFolder (p.language()); dir.createDirectory(); auto name = p.title; const auto end = "." + p.language().extension; for (int n = 2; dir.getChildFile (name + end).exists() || dir.getChildFile (name).exists(); ++n) name = p.title + " " + String (n);
        chooser = std::make_unique<juce::FileChooser> ("Save as a patch of your own. Folders inside this one become groups in the list", dir.getChildFile (name + end), "*" + end); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this, end] (const juce::FileChooser& c) { auto f = c.getResult(); if (f == File()) return; if (! f.hasFileExtension (end)) f = f.withFileExtension (end); if (typed) runCode(); if (! p.saveAs (f)) say ("It could not be written there."); else { fillLater = true; say ("Saved. It is in the list, under My patches."); } });
    }
    void menu()
    {
        PopupMenu m; const auto q = &p; m.addItem ("Open a file...", [this] { chooser = std::make_unique<juce::FileChooser> ("Open a patch", patchFolder (p.language()), "*." + p.language().extension); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) take (c.getResult()); }); });
        m.addItem ("Blank", [this, q] { keepThis(); q->load (q->language().blank (ins), "New patch", {}, false); }); m.addItem ("Put the knobs back where they start", [q] { for (int i = 0; i < q->knobCount(); ++i) q->setKnob (i, q->knob (i).knob (q->knob (i).start)); }); m.addSeparator(); if (typed) m.addItem ("Save as new...", [this] { saveNew(); }); m.addItem ("Show my patches folder", [q] { patchFolder (q->language()).createDirectory(); patchFolder (q->language()).startAsProcess(); }); if (! typed) m.addItem ("Choose where Pd is...", [this] { choosePd(); });
        m.addItem ("How do I make knobs?", [this] { if (typed) say ("At the top:  chn_k \"cutoff\", 1, 3, 800, 50, 8000 ; Hz   then read it with chnget:k(\"cutoff\"). The numbers: 1, kind (1 whole, 2 even, 3 by octaves), start, lowest, highest."); else say ("Put an object  tl-knob cutoff 50 8000 800 log Hz  in the patch: name, lowest, highest, start. tl-knob~ gives a signal. Sliders with a receive name work too."); toldUntil += 30000; }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (more));
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (8); auto l = r.removeFromLeft (216); r.removeFromLeft (8); find.setBounds (l.removeFromTop (28)); l.removeFromTop (6); list.setBounds (l); auto a = r.removeFromTop (28); more.setBounds (a.removeFromRight (34)); a.removeFromRight (4); save.setBounds (a.removeFromRight (104)); a.removeFromRight (4); again.setBounds (a.removeFromRight (72)); a.removeFromRight (4); edit.setBounds (a.removeFromRight (typed ? 130 : 104)); a.removeFromRight (4); helpB.setBounds (a.removeFromRight (52)); a.removeFromRight (4); back.setBounds (a.removeFromRight (60)); a.removeFromRight (8); head = a; note = r.removeFromTop (38); if (typed) r.removeFromTop (2);
        const int cols = r.getWidth() > 620 ? 3 : 2, n = (int) knobs.size(), rows = (n + cols - 1) / cols; const int h = std::min (r.getHeight() / 2, rows * kRow + 4); knobPort.setBounds (r.removeFromBottom (h)); if (h > 0) r.removeFromBottom (6); view.setBounds (r); code.setBounds (r); const int w = (knobPort.getWidth() - 10) / cols; for (int k = 0; k < n; ++k) knobs[(size_t) k]->setBounds ((k % cols) * w, (k / cols) * kRow, w - 10, kRow - 2); knobBox.setSize (std::max (1, w * cols), std::max (1, rows * kRow)); picture.fit();
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::panel); g.setColour (col::text); g.setFont (sans (19, true)); g.drawText (p.title, head, juce::Justification::centredLeft); String t = told, bad = p.problem(); if (t.isEmpty() && bad.isNotEmpty()) { t = bad; if (typed && lineOf (bad) > 0) t = "Line " + String (lineOf (bad)) + ": " + bad.upToLastOccurrenceOf ("line", false, false).trim().trimCharactersAtEnd (",") + "   (click to go there)"; if (p.older()) t << "\nWhat worked before still plays."; } if (t.isEmpty()) { if (p.file() != File()) t = p.file().getFullPathName(); else for (auto& e : p.language().examples()) if (e.name == p.title && e.text == p.text()) { t = e.about; t = t.substring (0, 1).toUpperCase() + t.substring (1); break; } } g.setColour (told.isEmpty() && bad.isNotEmpty() ? col::rec : col::text.withAlpha (0.8f)); g.setFont (sans (14)); g.drawFittedText (t, note.reduced (0, 2), juce::Justification::centredLeft, 2, 0.9f);
    }
    static int lineOf (const String& t) { return t.contains ("line ") ? t.fromLastOccurrenceOf ("line ", false, false).getIntValue() : 0; }
    void mouseDown (const juce::MouseEvent& e) override { if (const int l = lineOf (p.problem()); typed && l > 0 && note.contains (e.getPosition())) { code.moveCaretTo ({ code.doc, l - 1, 0 }, false); code.moveCaretToEndOfLine (true); code.grabKeyboardFocus(); } }
    struct Was { String text, name; File file; }; Look look; PatchPlug& p; const bool ins, typed; CodeBox code; Btn helpB { "Help" }; bool unrun = false; /* typed: the language is text, written here */ juce::TextEditor find; juce::ListBox list; Btn edit { "" }, again { "Reload" }, save { "Save as new" }, back { "Back" }, more { "..." }; juce::Viewport view, knobPort; Picture picture; juce::Component knobBox; std::vector<std::unique_ptr<Knob>> knobs; std::vector<Item> items; std::vector<PatchExample> all; std::vector<Was> was; std::unique_ptr<juce::FileChooser> chooser; juce::TooltipWindow tips { this, 600 }; Rectangle<int> head, note; String told; juce::uint32 toldUntil = 0; int seen = -1; bool quiet = false, fillLater = false;
};
juce::AudioProcessorEditor* tl::PatchPlug::createEditor() { return new PatchWindow (*this); }
