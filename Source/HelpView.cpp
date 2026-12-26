#include "Editor.h"
#include "Help.h"
using namespace tl; using juce::String; using juce::Rectangle; using juce::Colour;
static juce::Font mono (float h) { return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), h, juce::Font::plain)); }

// ---------------------------------------------------------------- suggestions while you type, and what a call takes
struct CodeBox::Suggest : juce::Component
{
    explicit Suggest (CodeBox& b) : box (b) { setWantsKeyboardFocus (false); setMouseClickGrabsKeyboardFocus (false); }
    static constexpr int rowH = 22, rows = 9;
    void paint (juce::Graphics& g) override
    {
        g.fillAll (Colour (0xff202020)); g.setColour (col::cursor); g.drawRect (getLocalBounds()); int y = 1;
        if (hint.args.size() > 0)
        {
            juce::AttributedString a; const auto f = mono (14); a.append (hint.name + "(", f, col::dim.brighter (0.4f)); for (int i = 0; i < hint.args.size(); ++i) { a.append (hint.args[i], f, i == hint.at ? Colour (0xff62d272) : col::text); if (i < hint.args.size() - 1) a.append (", ", f, col::dim); } a.append (")", f, col::dim.brighter (0.4f));
            a.draw (g, Rectangle<int> (8, y + 3, getWidth() - 16, hintH - 5).toFloat()); y += hintH;
        }
        for (int i = first; i < std::min (first + rows, (int) items.size()); ++i, y += rowH)
        {
            const auto& it = items[(size_t) i]; if (i == sel) { g.setColour (col::cursor.withAlpha (0.55f)); g.fillRect (1, y, getWidth() - 2, rowH); } g.setFont (mono (14)); g.setColour (col::text); const int w = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), it.text) + 22; g.drawText (it.text, 8, y, getWidth() - 16, rowH, juce::Justification::centredLeft);
            g.setColour (Colour (0xffa8a8a8)); g.setFont (sans (13)); g.drawText (it.note, w, y, getWidth() - w - 8, rowH, juce::Justification::centredRight);
        }
        if (! items.empty()) { g.setColour (Colour (0xffa8a8a8)); g.setFont (sans (12)); g.drawText ("Tab: take it    Up / Down: choose    Esc: close    Ctrl+D: help", 8, y, getWidth() - 16, 20, juce::Justification::centredLeft); }
    }
    void mouseDown (const juce::MouseEvent& e) override { const int i = first + (e.y - 1 - (hint.args.size() > 0 ? hintH : 0)) / rowH; if (i >= first && i < std::min (first + rows, (int) items.size())) { sel = i; box.takeSuggestion(); } }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { move (w.deltaY > 0 ? -1 : 1); }
    void move (int by) { if (items.empty()) return; sel = juce::jlimit (0, (int) items.size() - 1, sel + by); picked = true; if (sel < first) first = sel; if (sel >= first + rows) first = sel - rows + 1; repaint(); }
    void place()
    {
        auto* top = box.getTopLevelComponent(); if (top == nullptr || (items.empty() && hint.args.isEmpty()) || ! box.isShowing()) { setVisible (false); return; }
        if (getParentComponent() != top) top->addChildComponent (this); const auto at = top->getLocalArea (&box, box.getCaretRectangleForCharIndex (box.getCaretPosition())); int w = items.empty() ? 0 : 520;
        if (hint.args.size() > 0) { const int full = juce::GlyphArrangement::getStringWidthInt (mono (14), hint.name + "(" + hint.args.joinIntoString (", ") + ")") + 24; w = std::max (w, std::min (full, 640)); hintH = 26 + 18 * ((full - 25) / std::max (1, w - 16)); } else hintH = 0;
        w = std::min (w, top->getWidth() - 8); const int h = 2 + hintH + (items.empty() ? 0 : rowH * std::min (rows, (int) items.size()) + 20); const int x = juce::jlimit (4, std::max (4, top->getWidth() - w - 4), at.getX()); int y = at.getBottom() + 3; if (y + h > top->getHeight() - 2) y = at.getY() - h - 3;
        setBounds (x, std::max (2, y), w, h); setVisible (true); toFront (false); repaint();
    }
    CodeBox& box; std::vector<Symbols::Item> items; Symbols::Hint hint; String prefix; int sel = 0, first = 0, hintH = 0; bool picked = false;
};
CodeBox::~CodeBox() = default;
void CodeBox::hideSuggestions() { if (suggest) { suggest->items.clear(); suggest->hint = {}; suggest->setVisible (false); } }
void CodeBox::caretPositionMoved() { juce::CodeEditorComponent::caretPositionMoved(); if (hasKeyboardFocus (true)) { juce::Component::SafePointer<CodeBox> me (this); juce::MessageManager::callAsync ([me] { if (me) me->updateSuggestions(); }); } }
void CodeBox::focusLost (FocusChangeType t) { hideSuggestions(); juce::CodeEditorComponent::focusLost (t); }
void CodeBox::updateSuggestions()
{
    const bool typing = std::exchange (typed, false); if (isReadOnly() || ! hasKeyboardFocus (true) || getHighlightedRegion().getLength() > 0) { hideSuggestions(); return; }
    const int at = getCaretPosition(); auto before = doc.getTextBetween (juce::CodeDocument::Position (doc, std::max (0, at - 20000)), juce::CodeDocument::Position (doc, at)); if (! suggest) suggest = std::make_shared<Suggest> (*this); auto& s = *suggest; const auto n = Symbols::shared();
    if (typing) { s.items = n->complete (before, s.prefix, names ? names() : juce::StringArray()); s.sel = s.first = 0; s.picked = false; } else s.items.clear(); s.hint = n->hint (before); s.place();
}
void CodeBox::takeSuggestion()
{
    if (! suggest || suggest->items.empty()) return; const auto it = suggest->items[(size_t) suggest->sel]; const int len = suggest->prefix.length(), at = getCaretPosition(); suggest->items.clear();
    const auto next = doc.getTextBetween (juce::CodeDocument::Position (doc, at), juce::CodeDocument::Position (doc, at + 1)); setHighlightedRegion ({ at - len, at }); insertTextAtCaret (it.text + (it.call && next != "(" ? "(" : "")); typed = false; updateSuggestions();
}
bool CodeBox::suggestKey (const juce::KeyPress& k)
{
    using K = juce::KeyPress; if (! suggest || ! suggest->isVisible()) return false; const int c = k.getKeyCode(); const bool plain = ! k.getModifiers().isAnyModifierKeyDown();
    if (c == K::escapeKey) { hideSuggestions(); return true; } if (suggest->items.empty() || ! plain) return false;
    if (c == K::upKey || c == K::downKey) { suggest->move (c == K::upKey ? -1 : 1); return true; } if (c == K::tabKey || (c == K::returnKey && suggest->picked)) { takeSuggestion(); return true; } return false; // Enter still means a new line until you choose with the arrows
}
String CodeBox::wordAtCaret() { if (const auto s = getTextInRange (getHighlightedRegion()).trim(); s.isNotEmpty() && s.length() < 60) return s; const auto c = getCaretPos(); return wordAt (doc.getLine (c.getLineNumber()), c.getIndexInLine()); }

// ---------------------------------------------------------------- the help window
struct HelpView : juce::Component, juce::ListBoxModel
{
    struct Text : juce::Component // a paragraph whose links can be pressed
    {
        Text (HelpView& v, HelpBlock b) : view (v), block (std::move (b)) {}
        float size() const { using K = HelpBlock; switch (block.kind) { case K::title: return 28; case K::section: return 22; case K::subsection: return 18; case K::summary: return 17; case K::method: return 16; default: return 15.5f; } }
        int layoutFor (int w)
        {
            using K = HelpBlock; juce::AttributedString a; a.setWordWrap (juce::AttributedString::byWord); a.setLineSpacing (3); const float h = size(); const bool head = block.kind == K::title || block.kind == K::section || block.kind == K::subsection, code = block.kind == K::method; const Colour ink = code ? Colour (0xff8fbcff) : block.kind == K::argument ? Colour (0xff62d272) : block.kind == K::summary ? Colour (0xffc8c8c8) : col::text;
            for (auto& r : block.runs) { auto f = r.style == HelpRun::code || code || block.kind == K::argument ? mono (h) : sans (h); if (head || r.style == HelpRun::bold) f = f.boldened(); if (r.style == HelpRun::italic) f = f.italicised(); if (r.style == HelpRun::link) f = f.withStyle (juce::Font::underlined); a.append (r.text, f, r.style == HelpRun::link ? Colour (0xff8fbcff) : r.style == HelpRun::code ? Colour (0xffffb27a) : ink); }
            const int pad = block.kind == K::note ? 12 : 0; layout.createLayout (a, (float) (w - pad * 2)); return (int) std::ceil (layout.getHeight()) + pad * 2 + 2;
        }
        int inset() const { return block.kind == HelpBlock::note ? 12 : 0; }
        void paint (juce::Graphics& g) override { if (block.kind == HelpBlock::note) { g.setColour (Colour (0xff2b2b2b)); g.fillRect (getLocalBounds()); g.setColour (Colour (0xffe0b040)); g.fillRect (0, 0, 3, getHeight()); } layout.draw (g, getLocalBounds().reduced (inset()).toFloat()); if (block.kind == HelpBlock::section) { g.setColour (col::line); g.fillRect (0, getHeight() - 1, getWidth(), 1); } }
        const HelpRun* linkAt (juce::Point<int> q) const
        {
            const auto p = q.toFloat() - juce::Point<float> ((float) inset(), (float) inset()); for (auto& l : layout) if (l.getLineBounds().contains (p)) for (auto* r : l.runs) for (int i = 0; i < r->glyphs.size(); ++i) { const auto& gl = r->glyphs.getReference (i); const float x = l.lineOrigin.x + gl.anchor.x; if (p.x >= x && p.x < x + gl.width) { int at = r->stringRange.getStart() + i; for (auto& k : block.runs) { if (at < k.text.length()) return k.style == HelpRun::link ? &k : nullptr; at -= k.text.length(); } } }
            return nullptr;
        }
        void mouseMove (const juce::MouseEvent& e) override { setMouseCursor (linkAt (e.getPosition()) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
        void mouseUp (const juce::MouseEvent& e) override { if (auto* l = linkAt (e.getPosition())) { juce::Component::SafePointer<HelpView> v (&view); juce::MessageManager::callAsync ([v, t = l->target] { if (v) v->go (t); }); } }
        HelpView& view; HelpBlock block; juce::TextLayout layout;
    };
    struct Example : juce::Component
    {
        struct Box : CodeBox { void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { if (auto* v = findParentComponentOfClass<juce::Viewport>()) v->mouseWheelMove (e.getEventRelativeTo (v), w); } }; // the page scrolls, not the example
        Example (HelpView& v, const String& c) : view (v), lines (juce::StringArray::fromLines (c).size())
        {
            addAndMakeVisible (box); addAndMakeVisible (run); addAndMakeVisible (copy); box.loadContent (c); box.setLineNumbersShown (false); box.setScrollbarThickness (8); box.setFont (mono (15)); box.onRun = box.onEval = [this] { play(); }; box.onPanic = [this] { view.p.code.eval ("CmdPeriod.run"); }; box.onHelp = [this] (const String& w) { view.go (w); }; box.onLeave = [this] { view.search.grabKeyboardFocus(); }; run.onClick = [this] { play(); };
            copy.onClick = [this] { juce::SystemClipboard::copyTextToClipboard (box.doc.getAllContent()); }; run.setTooltip ("Runs the ( block ) or the line the cursor is on. Click a line first to choose it");
        }
        int layoutFor (int) const { return (int) std::ceil ((float) (lines + 1) * (float) box.getLineHeight()) + 40; }
        void resized() override { auto r = getLocalBounds(); auto t = r.removeFromBottom (30).withTrimmedTop (4); run.setBounds (t.removeFromLeft (70)); t.removeFromLeft (4); copy.setBounds (t.removeFromLeft (70)); box.setBounds (r); }
        void play() // from the cursor on, the first line that holds code
        {
            int l = box.getCaretPos().getLineNumber(); const int n = box.doc.getNumLines(); auto blank = [&] (int i) { const auto t = box.doc.getLine (i).trim(); return t.isEmpty() || t.startsWith ("//"); }; if (box.getHighlightedRegion().isEmpty()) { while (l < n - 1 && blank (l)) ++l; box.moveCaretTo (juce::CodeDocument::Position (box.doc, l, 0), false); } view.run (box.block());
        }
        HelpView& view; Box box; Btn run { "Run", col::code }, copy { "Copy" }; int lines;
    };

    explicit HelpView (Processor& q) : p (q), index (HelpIndex::build (CodeBridge::helpFolders()))
    {
        for (juce::Component* c : { (juce::Component*) &search, (juce::Component*) &list, (juce::Component*) &port, (juce::Component*) &back, (juce::Component*) &fwd, (juce::Component*) &stop }) addAndMakeVisible (c);
        search.setTextToShowWhenEmpty ("Search help", col::dim.brighter (0.3f)); search.setFont (sans (16)); search.onTextChange = [this] { found = index.search (search.getText()); addMethods(); list.updateContent(); list.deselectAllRows(); list.repaint(); }; search.onReturnKey = [this] { if (! found.isEmpty()) go (found[std::max (0, list.getSelectedRow())]); };
        list.setModel (this); list.setRowHeight (24); list.setColour (juce::ListBox::backgroundColourId, Colour (0xff141414)); port.setViewedComponent (&page, false); port.setScrollBarsShown (true, false); back.onClick = [this] { if (at > 0) { --at; show (trail[at]); } }; fwd.onClick = [this] { if (at < trail.size() - 1) { ++at; show (trail[at]); } }; stop.onClick = [this] { p.code.eval ("CmdPeriod.run"); };
        found = index.search ({}); list.updateContent(); go (index.pages.empty() ? String() : "Help");
    }
    ~HelpView() override { list.setModel (nullptr); }
    void addMethods() { const auto w = search.getText().trim(); if (w.length() < 2) return; const auto n = Symbols::shared(); int k = 0; for (auto m = n->methods.lower_bound (w); m != n->methods.end() && m->first.startsWith (w) && k < 40; ++m, ++k) found.add ("." + m->first); }
    void run (const String& c) { if (p.code.state != CodeBridge::ready) { if (p.code.state == CodeBridge::failed) p.code.shutdown(); if (p.code.state != CodeBridge::starting) p.startCode(); juce::Component::SafePointer<HelpView> me (this); if (++tries < 80) juce::Timer::callAfterDelay (250, [me, c] { if (me) me->run (c); }); return; } tries = 0; p.code.eval (c); } // waits for SuperCollider when it has to start first
    int getNumRows() override { return found.size(); }
    void paintListBoxItem (int i, juce::Graphics& g, int w, int h, bool on) override { if (i >= found.size()) return; if (on) g.fillAll (col::cursor.withAlpha (0.5f)); const auto n = found[i].fromLastOccurrenceOf ("/", false, false), k = found[i].upToFirstOccurrenceOf ("/", false, false); g.setColour (col::text); g.setFont (sans (15)); g.drawText (n, 8, 0, w - 16, h, juce::Justification::centredLeft); if (k != "Classes") { g.setColour (Colour (0xff9a9a9a)); g.setFont (sans (12)); g.drawText (found[i].startsWith (".") ? "method" : k, 8, 0, w - 16, h, juce::Justification::centredRight); } }
    void listBoxItemClicked (int i, const juce::MouseEvent&) override { if (i < found.size()) go (found[i]); } void returnKeyPressed (int i) override { if (i < found.size()) go (found[i]); }
    void go (const String& what)
    {
        if (what.startsWith ("#")) { const auto w = what.substring (1).trimCharactersAtStart (".*-"); for (auto& c : blocks) if (auto* t = dynamic_cast<Text*> (c.get())) if ((t->block.kind == HelpBlock::method || t->block.kind == HelpBlock::section || t->block.kind == HelpBlock::subsection) && t->block.all().containsIgnoreCase (w)) { port.setViewPosition (0, t->getY() - 8); return; } return; }
        if (what.startsWith ("http")) return; while (trail.size() > at + 1) trail.remove (trail.size() - 1); trail.add (what); at = trail.size() - 1; show (what);
    }
    void show (const String& what)
    {
        blocks.clear(); page.removeAllChildren(); const auto n = Symbols::shared(); auto name = what; const auto key = what.startsWith (".") ? String() : index.find (what); std::vector<HelpBlock> b; auto say = [&] (HelpBlock::Kind k, const String& t, int in = 0) { HelpBlock x; x.kind = k; x.indent = in; x.runs.push_back ({ t, HelpRun::plain, {} }); b.push_back (x); };
        if (key.isNotEmpty())
        {
            b = readHelp (index.pages[key].loadFileAsString()); name = key.fromLastOccurrenceOf ("/", false, false); const bool cls = n->classes.count (name) > 0; bool own = true;
            for (auto& x : b) { if (x.kind == HelpBlock::section) own = x.all() != "Instance methods" && (own || x.all() == "Class methods"); if (x.kind == HelpBlock::method && cls) { auto all = juce::StringArray::fromTokens (x.all(), ",", ""); all.trim(); juce::StringArray full; for (auto& m : all) { const auto* f = n->find (name, m, own); full.add ((own ? name + "." : ".") + m + (f && f->args.isNotEmpty() ? "(" + f->args + ")" : String())); } x.runs = { { full.joinIntoString ("\n"), HelpRun::plain, {} } }; } }
        }
        else if (const auto c = n->classes.find (name); c != n->classes.end())
        {
            say (HelpBlock::title, name); { HelpBlock x; x.runs = { { "This class has no help page. Here is what it can do. It is a kind of ", HelpRun::plain, {} }, { c->second.super, HelpRun::link, c->second.super }, { ".", HelpRun::plain, {} } }; b.push_back (x); }
            if (! c->second.own.empty()) { say (HelpBlock::section, "Class methods"); for (auto& f : c->second.own) say (HelpBlock::method, name + "." + f.name + (f.args.isEmpty() ? String() : "(" + f.args + ")")); } if (! c->second.inst.empty()) { say (HelpBlock::section, "Instance methods"); for (auto& f : c->second.inst) say (HelpBlock::method, "." + f.name + (f.args.isEmpty() ? String() : "(" + f.args + ")")); }
        }
        else if (const auto m = n->methods.find (name.trimCharactersAtStart (".")); m != n->methods.end())
        {
            say (HelpBlock::title, "." + m->first); say (HelpBlock::text, "These classes understand it. Press one for its help."); for (auto& x : m->second) { HelpBlock y; y.kind = HelpBlock::item; y.runs = { { x.first, HelpRun::link, x.first }, { x.second.isEmpty() ? String() : "   (" + x.second + ")", HelpRun::code, {} } }; b.push_back (y); }
        }
        else if (index.pages.empty()) { say (HelpBlock::title, "SuperCollider help"); say (HelpBlock::text, "The help pages come with SuperCollider, which was not found on this computer. Install it from supercollider.github.io and open this window again."); }
        else { say (HelpBlock::title, what.isEmpty() ? "Help" : what); say (HelpBlock::text, "There is no help page with this name. Try the search on the left."); }
        for (auto& x : b) { std::unique_ptr<juce::Component> c; if (x.kind == HelpBlock::code) c = std::make_unique<Example> (*this, x.all()); else c = std::make_unique<Text> (*this, x); page.addAndMakeVisible (*c); indents.set (c.get(), x.indent); blocks.push_back (std::move (c)); }
        back.setEnabled (at > 0); fwd.setEnabled (at < trail.size() - 1); resized(); port.setViewPosition (0, 0);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (8); auto l = r.removeFromLeft (juce::jlimit (150, 240, r.getWidth() / 4)); r.removeFromLeft (8); search.setBounds (l.removeFromTop (28)); l.removeFromTop (6); list.setBounds (l); auto t = r.removeFromTop (28); back.setBounds (t.removeFromLeft (64)); t.removeFromLeft (4); fwd.setBounds (t.removeFromLeft (80)); stop.setBounds (t.removeFromRight (100)); r.removeFromTop (6); port.setBounds (r);
        const int w = std::min (820, r.getWidth() - 34); int y = 10; for (auto& c : blocks) { const int in = 12 + indents[c.get()] * 18, bw = w - in; int h = 0; if (auto* x = dynamic_cast<Text*> (c.get())) { const auto k = x->block.kind; y += k == HelpBlock::section ? 22 : k == HelpBlock::subsection || k == HelpBlock::method ? 12 : 0; h = x->layoutFor (bw); if (k == HelpBlock::section) h += 6; } else h = static_cast<Example*> (c.get())->layoutFor (bw); c->setBounds (in, y, bw, h); y += h + 8; } page.setSize (std::max (1, r.getWidth() - 12), std::max (y + 30, r.getHeight()));
    }
    void paint (juce::Graphics& g) override { g.fillAll (col::panel); g.setColour (Colour (0xff1c1c1c)); g.fillRect (port.getBounds()); }
    Processor& p; HelpIndex index; juce::TextEditor search; juce::ListBox list; juce::Viewport port; juce::Component page; std::vector<std::unique_ptr<juce::Component>> blocks; juce::HashMap<juce::Component*, int> indents; juce::StringArray found, trail; int at = -1, tries = 0; Btn back { "Back" }, fwd { "Forward" }, stop { "Stop sound" };
};
juce::Component* makeHelpView (Processor& p) { return new HelpView (p); }
void showHelp (Processor& p, const String& word) { if (auto* w = openWindow (p, helpWindow)) if (auto* v = dynamic_cast<HelpView*> (w->getContentComponent())) if (word.isNotEmpty()) v->go (word); }
juce::StringArray codeNames (Processor& p) // ~names of buffers and \names of samples
{
    juce::StringArray out; for (auto& n : p.code.sampleNames()) out.add ("\\" + n); return out;
}
