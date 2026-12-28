#include "CodeWindow.h"
#include "Help.h"
namespace tv
{
struct Word { String name, hint; }; // what can be suggested, and what goes between its brackets
static const std::vector<Word>& words()
{
    static const auto all = []
    {
        std::vector<Word> v; for (auto& f : Hydra::functions()) { String h; const bool mixes = f.type.startsWith ("combine"); for (auto& [n, d] : f.in) h << (h.isEmpty() ? "" : ", ") << n << (d.isEmpty() ? "" : " = " + d); if (mixes) h = "picture" + (h.isEmpty() ? String() : ", " + h); v.push_back ({ f.name, h }); }
        for (auto& [n, h] : std::initializer_list<std::pair<const char*, const char*>> { { "out", "o0 to o3" }, { "render", "o0 to o3, or nothing for all four" }, { "hush", "" }, { "setFunction", "{ name, type, inputs, glsl }" }, { "smooth", "amount = 1" }, { "fast", "speed = 1" }, { "ease", "'easeInOutCubic'" }, { "offset", "amount = 0.5" }, { "fit", "low = 0, high = 1" }, { "setSmooth", "0 to 1" }, { "setCutoff", "2" }, { "setScale", "10" }, { "setBins", "4" } }) v.push_back ({ n, h });
        for (auto* n : { "o0", "o1", "o2", "o3", "s0", "k1", "k2", "k3", "k4", "time", "beat", "bpm", "speed", "width", "height", "a.fft", "a.vol", "Math.sin", "Math.random", "Math.floor" }) v.push_back ({ n, {} }); std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.name.compareIgnoreCase (b.name) < 0; }); return v;
    }(); return all;
}
struct CodeText : juce::CodeDocument
{
    juce::CPlusPlusCodeTokeniser tokens;
};
struct Writer : private CodeText, public juce::CodeEditorComponent, private juce::ListBoxModel
{
    Writer() : CodeEditorComponent (*this, &tokens)
    {
        setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 16, juce::Font::plain))); setTabSize (2, true); setLineNumbersShown (true); setColour (backgroundColourId, col::bg); setColour (defaultTextColourId, col::text); setColour (highlightColourId, col::blue.withAlpha (0.35f)); setColour (lineNumberBackgroundId, col::panel); setColour (lineNumberTextId, col::dim); setColour (juce::CaretComponent::caretColourId, col::text);
        auto s = juce::CPlusPlusCodeTokeniser().getDefaultColourScheme(); for (auto& [n, c] : std::initializer_list<std::pair<const char*, juce::uint32>> { { "Error", 0xffff8a90 }, { "Comment", 0xff7f8790 }, { "Keyword", 0xff7db4ff }, { "Operator", 0xffc8cace }, { "Identifier", 0xffeeeeee }, { "Integer", 0xffffb86b }, { "Float", 0xffffb86b }, { "String", 0xff8fe08f }, { "Bracket", 0xffc8cace }, { "Punctuation", 0xffc8cace }, { "Preprocessor Text", 0xffc8cace } }) s.set (n, juce::Colour (c)); setColourScheme (s);
        list.setModel (this); list.setRowHeight (22); list.setColour (juce::ListBox::backgroundColourId, col::raised); list.setWantsKeyboardFocus (false); addChildComponent (list);
    }
    ~Writer() override { list.setModel (nullptr); }
    juce::CodeDocument& doc() { return *this; } std::function<void()> onRun; std::vector<int> shown; juce::ListBox list; String typed;
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k.getKeyCode() == juce::KeyPress::returnKey && (k.getModifiers().isCommandDown() || k.getModifiers().isShiftDown())) { hide(); if (onRun) onRun(); return true; }
        if (list.isVisible()) { const int r = list.getSelectedRow(); if (k == juce::KeyPress::escapeKey) { hide(); return true; } if (k == juce::KeyPress::downKey || k == juce::KeyPress::upKey) { list.selectRow (juce::jlimit (0, (int) shown.size() - 1, r + (k == juce::KeyPress::downKey ? 1 : -1))); return true; } if (k == juce::KeyPress::tabKey) { take (std::max (0, r)); return true; } }
        const bool did = CodeEditorComponent::keyPressed (k); if (did) { const auto c = k.getTextCharacter(); if (juce::CharacterFunctions::isLetterOrDigit (c) || c == '.' || k == juce::KeyPress::backspaceKey) look(); else hide(); } return did;
    }
    void mouseDown (const juce::MouseEvent& e) override { hide(); CodeEditorComponent::mouseDown (e); } void focusLost (FocusChangeType t) override { hide(); CodeEditorComponent::focusLost (t); }
    static bool part (juce::juce_wchar c) { return juce::CharacterFunctions::isLetterOrDigit (c) || c == '_'; }
    void look()
    {
        const auto line = doc().getLine (getCaretPos().getLineNumber()).substring (0, getCaretPos().getIndexInLine()); int i = line.length(); while (i > 0 && part (line[i - 1])) --i; typed = line.substring (i); const bool after = i > 0 && line[i - 1] == '.'; shown.clear(); if (typed.isEmpty() || line.substring (0, i).contains ("//") || juce::CharacterFunctions::isDigit (typed[0])) return hide();
        const auto& w = words(); for (int k = 0; k < (int) w.size() && shown.size() < 40; ++k) if (w[(size_t) k].name.startsWithIgnoreCase (typed) && ! (after && w[(size_t) k].name.containsChar ('.'))) shown.push_back (k); if (shown.empty() || (shown.size() == 1 && w[(size_t) shown[0]].name == typed)) return hide(); list.updateContent(); list.selectRow (0); const auto c = getCaretRectangleForCharIndex (getCaretPosition()); const int h = std::min (7, (int) shown.size()) * 22 + 2; list.setBounds (std::max (4, std::min (c.getX(), getWidth() - 330)), c.getBottom() + 3 + h > getHeight() ? c.getY() - h - 3 : c.getBottom() + 3, 320, h); list.setVisible (true); list.repaint();
    }
    void hide() { list.setVisible (false); } void take (int r) { if (r < 0 || r >= (int) shown.size()) return; const auto& w = words()[(size_t) shown[(size_t) r]]; const auto at = getCaretPos(); doc().newTransaction(); doc().replaceSection (at.getPosition() - typed.length(), at.getPosition(), w.name); hide(); }
    int getNumRows() override { return (int) shown.size(); } void listBoxItemClicked (int r, const juce::MouseEvent&) override { take (r); }
    void paintListBoxItem (int r, juce::Graphics& g, int w, int h, bool on) override { if (r >= (int) shown.size()) return; const auto& x = words()[(size_t) shown[(size_t) r]]; if (on) { g.setColour (col::blue); g.fillRect (0, 0, w, h); } g.setColour (on ? col::bg : col::text); g.setFont (sans (14, true)); g.drawText (x.name, 8, 0, w - 16, h, juce::Justification::centredLeft); g.setColour (on ? col::bg : col::dim); g.setFont (sans (12.5f)); g.drawText (x.hint, 118, 0, w - 124, h, juce::Justification::centredLeft); }
    String hint() // inside the brackets of which function the caret is
    {
        const int at = getCaretPosition(); const auto t = doc().getTextBetween ({ doc(), std::max (0, at - 600) }, { doc(), at }); int deep = 0; for (int i = t.length(); --i >= 0;) { const auto c = t[i]; if (c == ')') ++deep; else if (c == '(' && --deep < 0) { int k = i; while (k > 0 && part (t[k - 1])) --k; const auto n = t.substring (k, i); for (auto& w : words()) if (w.name == n) return n + " (" + w.hint + ")"; deep = 0; } } return {};
    }
};
struct CodeWindow::Body : juce::Component, juce::Timer
{
    Body (VideoProcessor& q, Renderer& a) : p (q), r (a)
    {
        for (auto* c : std::initializer_list<juce::Component*> { &writer, &runB, &examplesB, &idleB, &helpB }) addAndMakeVisible (c); writer.onRun = [this] { run(); }; runB.onClick = [this] { run(); }; runB.setTooltip ("Ctrl+Enter"); idleB.onClick = [this] { p.idleOn = ! p.idleOn; }; idleB.setTooltip ("On: the picture goes on moving while the song is stopped, so that you see what you write. When the song plays, it always follows the song"); helpB.onClick = [this] { openHelp (help, "Hydra"); };
        examplesB.onClick = [this] { juce::PopupMenu m; m.addSectionHeader ("It replaces the code here. Ctrl+Z brings that back"); for (auto& e : hydraExamples()) m.addItem (e.name, [this, &e] { writer.doc().newTransaction(); writer.doc().replaceAllContent (String::fromUTF8 (e.code)); run(); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (examplesB)); };
        setSize (720, 460); startTimerHz (12);
    }
    void show (int id) { if (clip == id) return; if (clip) drafts[clip] = writer.doc().getAllContent(); clip = id; const auto q = p.project(); const auto* c = q->find (id); const auto i = drafts.find (id); given = c ? c->text : String(); writer.loadContent (i != drafts.end() ? i->second : given); }
    void run() { const auto t = writer.doc().getAllContent(); given = t; p.edit ([&] (Project& o) { if (auto* c = o.find (clip)) c->text = t; }); drafts.erase (clip); ran = juce::Time::getMillisecondCounter(); }
    void timerCallback() override
    {
        plainDrawing (*this); const auto q = p.project(); if (const auto* c = q->find (p.ui.clip); c && c->kind == kHydra) show (c->id); const auto* c = q->find (clip); setEnabled (c != nullptr && c->kind == kHydra); if (c && c->text != given) { given = c->text; writer.loadContent (given); } // undone, or changed by another
        const auto now = writer.doc().getAllContent(); String t; bool wrong = false; const auto e = r.problem (clip); if (c == nullptr) t = "Choose a Hydra clip, or press + Hydra"; else if (now != c->text) t = "Changed. Press Ctrl+Enter to run it"; else if (e.isNotEmpty()) { wrong = true; const int l = r.problemLine (clip); t = (l > 0 ? "Line " + String (l) + ": " : String()) + e + (e.contains ("OpenGL") || e.contains ("graphics card could") ? "" : ".  What played before goes on"); } else t = c->covers (p.beat()) ? "Running" : "Fine. The song is not at this clip now";
        const auto h = writer.hasKeyboardFocus (true) ? writer.hint() : String(); if (t != said || wrong != bad || h != tip) { said = t; bad = wrong; tip = h; repaint(); } if (idleB.getToggleState() != p.idleOn.load()) idleB.setToggleState (p.idleOn, juce::dontSendNotification);
    }
    void paint (juce::Graphics& g) override { g.fillAll (col::panel); auto f = getLocalBounds().removeFromBottom (52).reduced (10, 4); g.setFont (sans (14)); g.setColour (col::dim); g.drawText (tip, f.removeFromTop (20), juce::Justification::centredLeft); g.setColour (bad ? col::rec : said == "Running" ? col::play : col::text); g.drawFittedText (said, f, juce::Justification::centredLeft, 1, 0.75f); }
    void resized() override { auto b = getLocalBounds(); auto t = b.removeFromTop (36).reduced (6, 5); runB.setBounds (t.removeFromLeft (120)); t.removeFromLeft (4); examplesB.setBounds (t.removeFromLeft (90)); t.removeFromLeft (4); helpB.setBounds (t.removeFromRight (56)); t.removeFromRight (4); idleB.setBounds (t.removeFromRight (230)); b.removeFromBottom (52); writer.setBounds (b); }
    VideoProcessor& p; Renderer& r; Writer writer; Btn runB { "Run  (Ctrl+Enter)", col::play }, examplesB { "Examples" }, idleB { "Moves while the song is stopped" }, helpB { "Help" }; int clip = 0; std::map<int, String> drafts; String given, said, tip; bool bad = false; juce::uint32 ran = 0; std::unique_ptr<HelpWindow> help; juce::TooltipWindow tips { this, 600 };
};
CodeWindow::CodeWindow (VideoProcessor& p, Renderer& r) : DocumentWindow ("Hydra code", col::panel, closeButton) { setLookAndFeel (&look); setUsingNativeTitleBar (true); setContentOwned (body = new Body (p, r), true); setResizable (true, true); setResizeLimits (560, 260, 3000, 2400); centreWithSize (getWidth(), getHeight()); }
CodeWindow::~CodeWindow() { clearContentComponent(); setLookAndFeel (nullptr); }
void CodeWindow::open (int clip) { body->show (clip); setVisible (true); toFront (true); body->writer.grabKeyboardFocus(); }
void CodeWindow::run() { body->run(); } void CodeWindow::type (const String& t) { body->writer.doc().replaceAllContent (t); } String CodeWindow::text() const { return body->writer.doc().getAllContent(); } String CodeWindow::status() const { return body->said; }
} // namespace tv
