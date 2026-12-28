#include "Editor.h"
#include "Help.h"
#include "Manual.h"
#include "UserSynths.h"
#include <BinaryData.h>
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
    const int at = getCaretPosition(); auto before = doc.getTextBetween (juce::CodeDocument::Position (doc, std::max (0, at - 20000)), juce::CodeDocument::Position (doc, at)); if (! suggest) suggest = std::make_shared<Suggest> (*this); auto& s = *suggest; const auto n = Symbols::shared(); if (lang == cs) { const auto& m = Manual::csound(); if (typing) { s.items = m.complete (before, s.prefix, doc.getAllContent()); s.sel = s.first = 0; s.picked = false; } else s.items.clear(); s.hint = m.hint (before); s.place(); return; }
    if (lang == ck) { const auto& m = Manual::chuck(); const auto all = doc.getAllContent(); if (typing) { s.items = m.completeCk (before, s.prefix, all); s.sel = s.first = 0; s.picked = false; } else s.items.clear(); s.hint = m.hintCk (before, all); s.place(); return; }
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
        struct Box : CodeBox { explicit Box (int l) : CodeBox (l) {} void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { if (auto* v = findParentComponentOfClass<juce::Viewport>()) v->mouseWheelMove (e.getEventRelativeTo (v), w); } }; // the page scrolls, not the example
        Example (HelpView& v, const String& c, bool piece) : view (v), part (piece), box (v.lang == 1 ? CodeBox::cs : v.lang == 3 ? CodeBox::ck : CodeBox::sc), lines (juce::StringArray::fromLines (c).size())
        {
            addAndMakeVisible (box); if (! part) addAndMakeVisible (run); addChildComponent (out); out.setMultiLine (true, false); out.setReadOnly (true); out.setFont (mono (14)); out.setColour (juce::TextEditor::backgroundColourId, Colour (0xff141414)); out.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack); out.setColour (juce::TextEditor::textColourId, col::text); addAndMakeVisible (copy); box.loadContent (c); box.setLineNumbersShown (false); box.setScrollbarThickness (8); box.setFont (mono (15)); box.onRun = box.onEval = [this] { play(); }; box.onPanic = [this] { view.silence(); }; box.onHelp = [this] (const String& w) { view.go (w); }; box.onLeave = [this] { view.search.grabKeyboardFocus(); }; run.onClick = [this] { play(); };
            copy.onClick = [this] { juce::SystemClipboard::copyTextToClipboard (box.doc.getAllContent()); }; run.setTooltip ("Runs the ( block ) or the line the cursor is on. Click a line first to choose it");
        }
        int layoutFor (int) const { return (int) std::ceil ((float) (lines + 1) * (float) box.getLineHeight()) + 40 + tall(); }
        int tall() const { return out.isVisible() ? 8 + 18 * juce::jlimit (1, 12, juce::StringArray::fromLines (out.getText()).size() + 1) : 0; }
        void show (const String& t, bool bad = false) { out.setColour (juce::TextEditor::textColourId, bad ? col::rec : col::text); out.setText (t, false); out.applyColourToAllText (bad ? col::rec : col::text); out.setVisible (t.isNotEmpty()); view.resized(); }
        void resized() override { auto r = getLocalBounds(); if (out.isVisible()) out.setBounds (r.removeFromBottom (tall()).withTrimmedTop (4)); auto t = r.removeFromBottom (30).withTrimmedTop (4); if (! part) { run.setBounds (t.removeFromLeft (70)); t.removeFromLeft (4); } copy.setBounds (t.removeFromLeft (70)); box.setBounds (r); }
        void play() // from the cursor on, the first line that holds code
        {
            if (part) return; if (const auto all = box.doc.getAllContent(); view.lang == 0 && all.contains ("{ |in|") && box.getHighlightedRegion().isEmpty()) return view.run (tryEffect (all)); if (const auto all = box.doc.getAllContent(); view.lang == 0 && all.contains ("SynthDef") && all.contains (").add;\n\nPbind(") && box.getHighlightedRegion().isEmpty()) return view.run (tryInstrument (all)); if (view.lang == 1 || view.lang == 3) return view.hearAlone (box.doc.getAllContent(), this); int l = box.getCaretPos().getLineNumber(); const int n = box.doc.getNumLines(); auto blank = [&] (int i) { const auto t = box.doc.getLine (i).trim(); return t.isEmpty() || t.startsWith ("//"); }; if (box.getHighlightedRegion().isEmpty()) { while (l < n - 1 && blank (l)) ++l; box.moveCaretTo (juce::CodeDocument::Position (box.doc, l, 0), false); } view.run (box.block());
        }
        HelpView& view; const bool part; juce::TextEditor out; Box box; Btn run { "Run", col::code }, copy { "Copy" }; int lines;
    };

    explicit HelpView (Processor& q) : p (q), index (HelpIndex::build (CodeBridge::helpFolders()))
    {
        for (juce::Component* c : { (juce::Component*) &search, (juce::Component*) &list, (juce::Component*) &port, (juce::Component*) &back, (juce::Component*) &fwd, (juce::Component*) &stop, (juce::Component*) &scB, (juce::Component*) &csB, (juce::Component*) &pdB, (juce::Component*) &ckB }) addAndMakeVisible (c); scB.onClick = [this] { choose (0); }; csB.onClick = [this] { choose (1); }; pdB.onClick = [this] { choose (2); }; ckB.onClick = [this] { choose (3); }; scB.setToggleState (true, juce::dontSendNotification);
        search.setTextToShowWhenEmpty ("Search help", col::dim.brighter (0.3f)); search.setFont (sans (16)); search.onTextChange = [this] { if (const auto* m = manual()) found = m->search (search.getText()); else { found = index.search (search.getText()); guides (search.getText()); addMethods(); } list.updateContent(); list.deselectAllRows(); list.repaint(); }; search.onReturnKey = [this] { if (! found.isEmpty()) go (found[std::max (0, list.getSelectedRow())]); };
        list.setModel (this); list.setRowHeight (24); list.setColour (juce::ListBox::backgroundColourId, Colour (0xff141414)); port.setViewedComponent (&page, false); port.setScrollBarsShown (true, false); back.onClick = [this] { if (at > 0) { --at; show (trail[at]); } }; fwd.onClick = [this] { if (at < trail.size() - 1) { ++at; show (trail[at]); } }; stop.onClick = [this] { silence(); };
        { found = index.search ({}); guides ({}); } list.updateContent(); go (index.pages.empty() ? String() : "Help");
    }
    ~HelpView() override { list.setModel (nullptr); }
    const Manual* manual() const { return lang == 1 ? &Manual::csound() : lang == 2 ? &Manual::pd() : lang == 3 ? &Manual::chuck() : nullptr; }
    void silence() { if (lang == 0) p.code.eval ("CmdPeriod.run"); ++job; p.engine.audition (nullptr); }
    void choose (int l, const String& word = {}) // which language's help
    {
        if (l != lang) { lang = l; trail.clear(); at = -1; for (auto* b : { &scB, &csB, &pdB, &ckB }) b->setToggleState ((b == &scB ? 0 : b == &csB ? 1 : b == &pdB ? 2 : 3) == lang, juce::dontSendNotification); search.setText ({}, false); if (const auto* m = manual()) found = m->search ({}); else { found = index.search ({}); guides ({}); } list.updateContent(); list.deselectAllRows(); list.repaint(); if (word.isEmpty()) go ({}); } if (word.isNotEmpty()) go (word);
    }
    // An example of Csound or ChucK is worked out apart from everything else, then played. That is why it starts a moment later and lasts at most half a minute.
    void hearAlone (const String& csd, Example* from)
    {
        const int mine = ++job; const double rate = p.rate(); juce::Component::SafePointer<HelpView> me (this); juce::Component::SafePointer<Example> ex (from); const auto home = manualSounds(); from->show ({}); stop.setButtonText ("Working..."); const bool chuck = lang == 3; juce::Thread::launch ([me, ex, home, csd, mine, rate, chuck]
        {
            const auto* l = patchLanguage (chuck ? "ck" : "cs"); const bool listens = chuck && csd.contains ("adc"); auto core = l->make (csd, home, rate); auto s = std::make_shared<SampleData>(); s->rate = rate; s->name = "Example"; const int most = (int) (rate * 30) / 64 * 64; s->audio.setSize (2, most); s->audio.clear(); int n = 0, quiet = 0; bool keys = chuck && csd.contains ("void note"); for (auto* w : { "cpsmidi", "notnum", "veloc", "ampmidi", "octmidi", "pchmidi", "midinoteon" }) keys |= csd.contains (w); if (! core->broken) for (int note = 0, wait = 0; n + 64 <= most; n += 64) { if (keys && n >= wait && note < 16) { static const int tune[] { 48, 55, 60, 64, 67, 72, 64, 60 }; const int k = tune[note / 2]; core->midi (note % 2 ? 0x80 : 0x90, k, note % 2 ? 0 : 100); wait = n + (int) (rate * (note % 2 ? 0.05 : 0.4)); ++note; } if (listens) for (int c = 0; c < 2; ++c) for (int i = 0; i < 64; ++i) { static const float hz[] { 196, 262, 311, 392 }; const double t = (n + i) / rate, u = std::fmod (t, 0.5); s->audio.setSample (c, n + i, (float) (0.35 * std::exp (-u * 6) * std::sin (6.283185 * hz[(int) (t * 2) % 4] * u + 2 * std::exp (-u * 9) * std::sin (6.283185 * hz[(int) (t * 2) % 4] * 2 * u)))); }
                core->run (s->audio.getWritePointer (0, n), s->audio.getWritePointer (1, n), 64); quiet = s->audio.getMagnitude (n, 64) > 1.0e-4f ? 0 : quiet + 64; if (quiet > (int) (rate * (listens ? 30 : chuck ? 4 : 3)) || (core->broken)) break; if (n % 48000 == 0 && (me == nullptr || me->job != mine)) return; }
            const float m = s->audio.getMagnitude (0, n); if (m > 1) s->audio.applyGain (0.9f / m); s->audio.setSize (2, std::max (64, n), true); s->buildPeaks(); juce::MessageManager::callAsync ([me, ex, mine, s, m, bad = core->broken ? core->problem : String(), said = (listens ? "It listens to the input, so it was given a few plucked notes.\n" : "") + core->printed()] { if (me == nullptr || me->job != mine) return; me->stop.setButtonText ("Stop sound"); if (ex) ex->show (bad.isNotEmpty() ? "It does not run here.  " + bad : said.isNotEmpty() ? said.substring (0, 6000) : m < 1.0e-4f ? String ("Silent by itself: it waits for a controller, or for sound coming in.") : String(), bad.isNotEmpty()); if (m >= 1.0e-4f) me->p.engine.audition (s); });
        });
    }
    void addMethods() { const auto w = search.getText().trim(); if (w.length() < 2) return; const auto n = Symbols::shared(); int k = 0; for (auto m = n->methods.lower_bound (w); m != n->methods.end() && m->first.startsWith (w) && k < 40; ++m, ++k) found.add ("." + m->first); }
    void run (const String& c) { if (p.code.state != CodeBridge::ready) { if (p.code.state == CodeBridge::failed) p.code.shutdown(); if (p.code.state != CodeBridge::starting) p.startCode(); juce::Component::SafePointer<HelpView> me (this); if (++tries < 80) juce::Timer::callAfterDelay (250, [me, c] { if (me) me->run (c); }); return; } tries = 0; p.code.eval (c); } // waits for SuperCollider when it has to start first
    int getNumRows() override { return found.size(); }
    void paintListBoxItem (int i, juce::Graphics& g, int w, int h, bool on) override { if (i >= found.size()) return; if (on) g.fillAll (col::cursor.withAlpha (0.5f)); const auto n = lang == 0 ? found[i].fromLastOccurrenceOf ("/", false, false) : found[i], k = found[i].upToFirstOccurrenceOf ("/", false, false); g.setColour (col::text); g.setFont (sans (15)); g.drawText (n, 8, 0, w - 16, h, juce::Justification::centredLeft); if (lang == 0 && k != "Classes") { g.setColour (Colour (0xff9a9a9a)); g.setFont (sans (12)); g.drawText (found[i].startsWith (".") ? "method" : k, 8, 0, w - 16, h, juce::Justification::centredRight); } }
    void listBoxItemClicked (int i, const juce::MouseEvent&) override { if (i < found.size()) go (found[i]); } void returnKeyPressed (int i) override { if (i < found.size()) go (found[i]); }
    void go (const String& what)
    {
        if (what.startsWith ("#")) { const auto w = what.substring (1).trimCharactersAtStart (".*-"); for (auto& c : blocks) if (auto* t = dynamic_cast<Text*> (c.get())) if ((t->block.kind == HelpBlock::method || t->block.kind == HelpBlock::section || t->block.kind == HelpBlock::subsection) && t->block.all().containsIgnoreCase (w)) { port.setViewPosition (0, t->getY() - 8); return; } return; }
        if (what.startsWith ("http")) return; while (trail.size() > at + 1) trail.remove (trail.size() - 1); trail.add (what); at = trail.size() - 1; show (what);
    }
    void show (const String& what)
    {
        blocks.clear(); page.removeAllChildren(); const auto n = Symbols::shared(); if (const auto* m = manual()) { auto b = m->read (what); if (b.empty()) b = front (what); fillPage (b); return; } if (auto b = instruments (what); ! b.empty()) { fillPage (b); return; } auto name = what; const auto key = what.startsWith (".") ? String() : index.find (what); std::vector<HelpBlock> b; auto say = [&] (HelpBlock::Kind k, const String& t, int in = 0) { HelpBlock x; x.kind = k; x.indent = in; x.runs.push_back ({ t, HelpRun::plain, {} }); b.push_back (x); };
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
        else if (index.pages.empty()) { say (HelpBlock::title, "SuperCollider help"); say (HelpBlock::text, "The help pages come with SuperCollider, which could not be unpacked. Is the disk full? You can also install SuperCollider from supercollider.github.io and open this window again."); }
        else { say (HelpBlock::title, what.isEmpty() ? "Help" : what); say (HelpBlock::text, "There is no help page with this name. Try the search on the left."); }
        fillPage (b);
    }
    void guides (const String& w) { for (auto* g : { "Effects", "Instruments" }) if (w.isEmpty() || String (g).startsWithIgnoreCase (w)) found.insert (0, "Guides/" + String (g)); } // first in the list
    std::vector<HelpBlock> instruments (const String& what) const; std::vector<HelpBlock> front (const String& what) const; // the first page of Csound, Pd and ChucK
    void fillPage (const std::vector<HelpBlock>& b)
    {
        for (auto& x : b) { std::unique_ptr<juce::Component> c; if (x.kind == HelpBlock::code && lang != 2) c = std::make_unique<Example> (*this, x.all(), x.indent < 0); else c = std::make_unique<Text> (*this, x); page.addAndMakeVisible (*c); indents.set (c.get(), std::max (0, x.indent)); blocks.push_back (std::move (c)); }
        back.setEnabled (at > 0); fwd.setEnabled (at < trail.size() - 1); resized(); port.setViewPosition (0, 0);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (8); auto l = r.removeFromLeft (juce::jlimit (150, 240, r.getWidth() / 4)); r.removeFromLeft (8); { auto z = l.removeFromTop (28); const int q = (z.getWidth() - 12) / 9; scB.setBounds (z.removeFromLeft (q * 2 - 2)); z.removeFromLeft (4); csB.setBounds (z.removeFromLeft (q * 3)); z.removeFromLeft (4); pdB.setBounds (z.removeFromLeft (q * 2 - 2)); z.removeFromLeft (4); ckB.setBounds (z); l.removeFromTop (6); } search.setBounds (l.removeFromTop (28)); l.removeFromTop (6); list.setBounds (l); auto t = r.removeFromTop (28); back.setBounds (t.removeFromLeft (64)); t.removeFromLeft (4); fwd.setBounds (t.removeFromLeft (80)); stop.setBounds (t.removeFromRight (100)); r.removeFromTop (6); port.setBounds (r);
        const int w = std::min (820, r.getWidth() - 34); int y = 10; for (auto& c : blocks) { const int in = 12 + indents[c.get()] * 18, bw = w - in; int h = 0; if (auto* x = dynamic_cast<Text*> (c.get())) { const auto k = x->block.kind; y += k == HelpBlock::section ? 22 : k == HelpBlock::subsection || k == HelpBlock::method ? 12 : 0; h = x->layoutFor (bw); if (k == HelpBlock::section) h += 6; } else h = static_cast<Example*> (c.get())->layoutFor (bw); c->setBounds (in, y, bw, h); y += h + 8; } page.setSize (std::max (1, r.getWidth() - 12), std::max (y + 30, r.getHeight()));
    }
    void paint (juce::Graphics& g) override { g.fillAll (col::panel); g.setColour (Colour (0xff1c1c1c)); g.fillRect (port.getBounds()); }
    Processor& p; HelpIndex index; juce::TextEditor search; juce::ListBox list; juce::Viewport port; juce::Component page; std::vector<std::unique_ptr<juce::Component>> blocks; juce::HashMap<juce::Component*, int> indents; juce::StringArray found, trail; int at = -1, tries = 0, lang = 0; std::atomic<int> job { 0 }; Btn scB { "SC", col::play }, csB { "Csound", col::play }, pdB { "Pd", col::play }, ckB { "ChucK", col::play }; Btn back { "Back" }, fwd { "Forward" }, stop { "Stop sound" };
};
// Instruments for SuperCollider: how to write one, and every one that is there with its code.
static const std::vector<DefText>& builtIn() { static const auto v = [] { auto all = findDefs (String::fromUTF8 (BinaryData::twinlane_scd, BinaryData::twinlane_scdSize)); std::erase_if (all, [] (auto& d) { return ! d.name.startsWith ("cc_") || d.name == "cc_sample"; }); for (auto& d : all) { auto l = juce::StringArray::fromLines (d.code); for (int i = 1; i < l.size(); ++i) if (l[i].startsWith ("\t\t")) l.set (i, l[i].substring (2)); d.code = l.joinIntoString ("\n"); } return all; }(); return v; }
std::vector<HelpBlock> HelpView::instruments (const String& what) const
{
    std::vector<HelpBlock> b; if (what.startsWith ("Guides/")) return instruments (what.substring (7)); const auto word = what.trimCharactersAtStart ("\\").unquoted(); auto say = [&] (HelpBlock::Kind k, std::vector<HelpRun> r) { HelpBlock x; x.kind = k; x.runs = std::move (r); b.push_back (x); }; auto line = [&] (HelpBlock::Kind k, const String& t) { say (k, { { t, HelpRun::plain, {} } }); };
    auto words = [&] (const char* name, const String& t) { say (HelpBlock::item, { { name, HelpRun::code, {} }, { "   " + t, HelpRun::plain, {} } }); }; auto phrase = [] (const String& name) { const bool hit = name == "cc_kick" || name == "cc_snare" || name == "cc_hat"; return ".add;\n\nPbind(\\instrument, \\" + name + ", " + (hit ? String ("\\dur, 1, \\amp, 0.4)") : "\\scale, Scale.minor, \\octave, " + String (name == "cc_bass" ? 3 : 4) + ",\n\t\\degree, Pseq([0, 2, 4, 6], inf), \\dur, 1, \\amp, 0.2)"); };
    const auto& l = synthLibrary();
    for (auto& d : builtIn()) if (word == d.name)
    {
        line (HelpBlock::title, "\\" + d.name); line (HelpBlock::summary, "Comes with Twinlane. It is always loaded, so a block can use it by name."); line (HelpBlock::section, "What it is"); line (HelpBlock::code, "// to make it your own, give it another name in both places\n" + d.code + phrase (d.name)); say (HelpBlock::text, { { "All instruments, and how to write one", HelpRun::link, "Instruments" } }); return b;
    }
    for (int k = 0; k < (int) l.size(); ++k) if (const auto& s = l[(size_t) k]; ! s.hidden && ! s.user && word == s.name && word.isNotEmpty())
    {
        const auto code = libraryBlock (k); if (code.isEmpty()) continue; line (HelpBlock::title, s.label); line (HelpBlock::summary, s.source + ", " + s.bank + (s.credit.isNotEmpty() ? ". By " + s.credit : String()) + (s.gate < 0 ? ". Each note rings out by itself." : ". A note holds for as long as it lasts."));
        line (HelpBlock::text, "The first part defines the sound and the second plays it. Copy both into a block of SuperCollider."); line (HelpBlock::code, code); if (! s.params.empty()) { line (HelpBlock::section, "What you can set"); line (HelpBlock::text, "Add any of these to the Pbind, for example \\" + s.params[0].name + ", " + String (s.params[0].reset, 2) + "."); for (auto& q : s.params) words (("\\" + q.name).toRawUTF8(), String (q.reset, 3).trimCharactersAtEnd ("0").trimCharactersAtEnd (".") + " to begin with"); }
        say (HelpBlock::text, { { "All instruments, and how to write one", HelpRun::link, "Instruments" } }); return b;
    }
    if (what == "Effects")
    {
        line (HelpBlock::title, "Effects"); line (HelpBlock::summary, "An effect block is a function. It gets the channel's sound and gives back another one."); line (HelpBlock::section, "Write your own"); line (HelpBlock::text, "This is a whole block. Run plays a test loop through it. To use it, copy it into an effect block of SuperCollider, or take Your own effect from Examples there."); line (HelpBlock::code, kOwnEffect);
        line (HelpBlock::section, "How it goes"); words ("|in|", "the sound of the channel: its notes, its twinlane and its code. in[0] is left, in[1] right"); words ("the last line", "what you hear. Nothing of the untouched sound is added for you, so mix it in yourself: (in * 0.5) + (wet * 0.5)"); words ("var", "names for things, at the top"); words ("~clock.tempo", "beats a second. 0.75 / ~clock.tempo is three sixteenths in seconds. It is read when the block starts, so press Run again after changing the tempo"); words ("LocalIn, LocalOut", "send the end of an effect back to its beginning"); words ("~get.(\\name, 0)", "a value that another block sends"); 
        line (HelpBlock::text, "Keep feedback below 1 and it dies away. Above 1 it grows. Blocks lower in the channel work on the sound of those above."); say (HelpBlock::text, { { "Good places to look: ", HelpRun::plain, {} }, { "RLPF", HelpRun::link, "RLPF" }, { ", ", HelpRun::plain, {} }, { "CombL", HelpRun::link, "CombL" }, { ", ", HelpRun::plain, {} }, { "DelayC", HelpRun::link, "DelayC" }, { ", ", HelpRun::plain, {} }, { "FreeVerb2", HelpRun::link, "FreeVerb2" }, { ", ", HelpRun::plain, {} }, { "PitchShift", HelpRun::link, "PitchShift" }, { ", ", HelpRun::plain, {} }, { "Compander", HelpRun::link, "Compander" }, { ".", HelpRun::plain, {} } });
        String was; for (auto& e : scEffects()) { if (e.group != was) line (HelpBlock::section, was = e.group); line (HelpBlock::subsection, e.name); line (HelpBlock::text, e.about); line (HelpBlock::code, e.code); } line (HelpBlock::rule, "How to write what makes the sound is on the page Instruments."); say (HelpBlock::text, { { "Instruments", HelpRun::link, "Instruments" } }); return b;
    }
    if (what != "Instruments") return b;
    line (HelpBlock::title, "Instruments"); say (HelpBlock::text, { { "For blocks that change the sound, see ", HelpRun::plain, {} }, { "Effects", HelpRun::link, "Effects" }, { ".", HelpRun::plain, {} } }); line (HelpBlock::summary, "A SynthDef describes a sound. A pattern, such as Pbind, plays notes on it by name."); line (HelpBlock::section, "Write your own"); line (HelpBlock::text, "This is a whole block. Press Run to hear it, or Copy and paste it into a block of SuperCollider on the Code page. It is also in Examples there, as Your own instrument."); line (HelpBlock::code, kOwnInstrument);
    line (HelpBlock::section, "What the names mean"); words ("out", "where the sound goes. Always end with Out.ar(out, ...), so that it reaches its track"); words ("freq", "the pitch in Hz. The pattern works it out from \\degree, \\midinote or \\note"); words ("amp", "how loud, from \\amp"); words ("pan", "left -1, right 1"); words ("gate", "1 while the note is held, then 0. The envelope listens to it"); words ("doneAction: 2", "removes the note once its envelope is over. Without it notes pile up until the computer cannot keep up"); words ("cutoff", "one of its own. Any name you add here can be set from the Pbind in the same way");
    line (HelpBlock::text, "For a sound that dies away by itself, such as a drum, leave out gate and use Env.perc(0.001, 0.3)."); say (HelpBlock::text, { { "More about each part: ", HelpRun::plain, {} }, { "SynthDef", HelpRun::link, "SynthDef" }, { ", ", HelpRun::plain, {} }, { "Env", HelpRun::link, "Env" }, { ", ", HelpRun::plain, {} }, { "EnvGen", HelpRun::link, "EnvGen" }, { ", ", HelpRun::plain, {} }, { "Pbind", HelpRun::link, "Pbind" }, { ".", HelpRun::plain, {} } });
    line (HelpBlock::section, "Always there"); line (HelpBlock::text, "Use these by name in any block, as in \\instrument, \\cc_pad. Press one for its code."); { std::vector<HelpRun> r; for (auto& d : builtIn()) { if (! r.empty()) r.push_back ({ "    ", HelpRun::plain, {} }); r.push_back ({ "\\" + d.name, HelpRun::link, d.name }); } say (HelpBlock::text, r); }
    line (HelpBlock::section, "From the library"); line (HelpBlock::text, "These need their code in your block. Press one to hear it, read it and copy it."); std::map<String, std::vector<HelpRun>> banks; for (auto& s : l) if (! s.hidden && ! s.user && libraryCode (s.name).isNotEmpty()) { auto& r = banks[s.bank.substring (0, 1).toUpperCase() + s.bank.substring (1)]; if (! r.empty()) r.push_back ({ "    ", HelpRun::plain, {} }); r.push_back ({ s.label, HelpRun::link, s.name }); } for (auto& [n, r] : banks) { line (HelpBlock::subsection, n); say (HelpBlock::text, r); }
    line (HelpBlock::rule, "The library is SCLOrkSynths and Sonic Pi's own SuperCollider synths. The writers are named on each page."); return b;
}
std::vector<HelpBlock> HelpView::front (const String& what) const
{
    std::vector<HelpBlock> b; auto say = [&] (HelpBlock::Kind k, std::vector<HelpRun> r, int in = 0) { HelpBlock x; x.kind = k; x.runs = std::move (r); x.indent = in; b.push_back (x); }; auto line = [&] (HelpBlock::Kind k, const String& t) { say (k, { { t, HelpRun::plain, {} } }); }; auto link = [&] (std::initializer_list<const char*> names) { std::vector<HelpRun> r; for (auto* n : names) { r.push_back ({ n, HelpRun::link, n }); r.push_back ({ "   ", HelpRun::plain, {} }); } say (HelpBlock::item, r, 1); };
    if (what.isNotEmpty()) { line (HelpBlock::title, what); line (HelpBlock::text, "There is no page with this name. Search on the left also looks at what each one does: try a word such as delay, filter or string."); return b; }
    if (lang == 1)
    {
        line (HelpBlock::title, "Csound"); line (HelpBlock::summary, String (Manual::csound().pages.size()) + " opcodes: what each does and what it takes. Nearly all have an example you can play here."); line (HelpBlock::section, "How it goes"); line (HelpBlock::text, "An instrument stands between instr and endin. A note starts it, and it makes sound until the note ends. The first letter of a variable says how often it changes: a is sound, k is a control, i is set once when the note starts. The editor colours them red, green and blue.");
        line (HelpBlock::code, "<CsoundSynthesizer>\n<CsInstruments>\ninstr 1\n  asig = vco2:a(0.3, 110)\n  kcut = expseg:k(4000, p3, 100)\n  asig = moogladder(asig, kcut, 0.6)\n  outs asig, asig\nendin\nschedule(1, 0, 3)\n</CsInstruments>\n</CsoundSynthesizer>"); line (HelpBlock::section, "In Twinlane");
        say (HelpBlock::text, { { "Pitch and loudness of the note: ", HelpRun::plain, {} }, { "cpsmidi()", HelpRun::code, {} }, { " and ", HelpRun::plain, {} }, { "veloc:i(0, 1)", HelpRun::code, {} }, { ". Let a note fade with ", HelpRun::plain, {} }, { "linsegr", HelpRun::link, "linsegr" }, { " or ", HelpRun::plain, {} }, { "madsr", HelpRun::link, "madsr" }, { ".", HelpRun::plain, {} } });
        say (HelpBlock::text, { { "A knob: ", HelpRun::plain, {} }, { "chn_k \"cutoff\", 1, 3, 800, 50, 8000 ; Hz", HelpRun::code, {} }, { " at the top, then read it with ", HelpRun::plain, {} }, { "chnget:k(\"cutoff\")", HelpRun::code, {} }, { ". The numbers are 1, the kind (1 whole numbers, 2 even, 3 by octaves), start, lowest, highest.", HelpRun::plain, {} } });
        say (HelpBlock::text, { { "An effect gets its sound with ", HelpRun::plain, {} }, { "ainL, ainR ins", HelpRun::code, {} }, { " and is started once with ", HelpRun::plain, {} }, { "schedule(1, 0, -1)", HelpRun::code, {} }, { ". The song is in the channels ", HelpRun::plain, {} }, { "bpm", HelpRun::code, {} }, { ", ", HelpRun::plain, {} }, { "beat", HelpRun::code, {} }, { " and ", HelpRun::plain, {} }, { "playing", HelpRun::code, {} }, { ".", HelpRun::plain, {} } });
        line (HelpBlock::section, "An effect, to start from"); line (HelpBlock::text, "Copy it into an effect block of Csound. Examples there has more."); line (HelpBlock::code, patchLanguage ("cs")->blankEffect); b.back().indent = -1;
        line (HelpBlock::section, "Good places to start"); line (HelpBlock::subsection, "Waves"); link ({ "poscil", "vco2", "gbuzz", "foscili", "noise", "pluck" }); line (HelpBlock::subsection, "Shapes in time"); link ({ "linseg", "expseg", "madsr", "lfo", "randi", "metro" }); line (HelpBlock::subsection, "Filters"); link ({ "moogladder", "diode_ladder", "K35_lpf", "zdf_2pole", "butlp", "mode" }); line (HelpBlock::subsection, "Space"); link ({ "vdelay3", "reverbsc", "freeverb", "flanger", "phaser1" }); line (HelpBlock::subsection, "Spectra and grains"); link ({ "pvsanal", "pvscale", "pvsfreeze", "partikkel", "grain3", "fof" }); line (HelpBlock::subsection, "Models of instruments"); link ({ "wgpluck2", "wgbow", "wgclar", "barmodel", "prepiano", "marimba" });
        line (HelpBlock::rule, "The pages come from the Canonical Csound Reference Manual, under the GNU Free Documentation License 1.3.");
    }
    else if (lang == 3)
    {
        line (HelpBlock::title, "ChucK"); line (HelpBlock::summary, "Sound where time is part of the code: you say what happens, let some time pass, and say what happens next."); line (HelpBlock::section, "How it goes"); line (HelpBlock::text, "Connect sound generators to dac with arrows. Set their values with arrows too. Then let time pass, and it sounds. Press Run.");
        line (HelpBlock::code, "SinOsc s => dac;\n0.3 => s.gain;\n\n[60, 63, 67, 70, 72] @=> int notes[];\n\nfor (int n : notes)\n{\n    Std.mtof(n) => s.freq;\n    200::ms => now;\n}"); line (HelpBlock::section, "The language, a page for each part"); link ({ "The arrow", "Time", "Numbers and words", "Ifs and loops" }); link ({ "Arrays", "Functions", "Shreds", "Events", "Classes" });
        line (HelpBlock::section, "In Twinlane"); say (HelpBlock::text, { { "Sliders, notes, the time of the song and values shared with other blocks are all on the page ", HelpRun::plain, {} }, { "TL", HelpRun::link, "TL" }, { ".", HelpRun::plain, {} } });
        line (HelpBlock::section, "An effect, to start from"); line (HelpBlock::text, "Copy it into an effect block of ChucK. Examples there has more."); line (HelpBlock::code, patchLanguage ("ck")->blankEffect); b.back().indent = -1;
        line (HelpBlock::section, "Good places to start"); line (HelpBlock::subsection, "Waves and noise"); link ({ "SinOsc", "TriOsc", "SawOsc", "PulseOsc", "Noise", "Blit" }); line (HelpBlock::subsection, "Shapes in time"); link ({ "ADSR", "Envelope", "Step", "Impulse" }); line (HelpBlock::subsection, "Filters"); link ({ "LPF", "HPF", "BPF", "ResonZ", "BiQuad", "Dyno" }); line (HelpBlock::subsection, "Space"); link ({ "Delay", "DelayL", "Echo", "JCRev", "NRev", "Chorus", "PitShift", "Pan2" });
        line (HelpBlock::subsection, "Models of instruments"); link ({ "Mandolin", "StifKarp", "Sitar", "Bowed", "Flute", "Clarinet", "Saxofony", "Brass" }); link ({ "ModalBar", "BandedWG", "Shakers", "Rhodey", "Wurley", "TubeBell", "Moog", "VoicForm" }); line (HelpBlock::subsection, "Samples and grains"); link ({ "SndBuf", "LiSa" }); line (HelpBlock::subsection, "Listening"); link ({ "FFT", "RMS", "Centroid", "ZeroX", "AutoCorr" }); line (HelpBlock::subsection, "Tools"); link ({ "Math", "Std", "Machine", "string" });
        line (HelpBlock::rule, "What each class does, and most examples, come with ChucK, by Ge Wang, Perry R. Cook and others (MIT licence). The pages about the language are Twinlane's.");
    }
    else
    {
        line (HelpBlock::title, "Pure Data"); line (HelpBlock::summary, String (Manual::pd().pages.size()) + " objects: what each does, and what goes in and out. In Pd itself, right-click a box and choose Help for a working example."); line (HelpBlock::section, "How it goes"); line (HelpBlock::text, "Boxes are joined by cords, from an outlet at the bottom of one to an inlet at the top of another. Names that end in ~ carry sound; the others send messages. When several inlets get something, the left one usually sets the box off, so feed it last."); line (HelpBlock::section, "In Twinlane");
        for (auto* t : { "notein gives the notes; dac~ is the way out, adc~ the way in for an effect.", "tl-knob cutoff 50 8000 800 log Hz makes a knob: name, lowest, highest, start. tl-knob~ gives a smooth signal.", "tl-env~ 5 200 0.7 300 is an envelope: attack, decay, sustain, release. Send it the velocity.", "tl-shift~ 12 60 shifts the pitch: semitones, then the window in ms.", "tl-clock 4 counts the sixteenths of the song while it plays. r tl-bpm, r tl-beat and r tl-playing tell the rest." }) line (HelpBlock::item, t);
        line (HelpBlock::section, "Good places to start"); line (HelpBlock::subsection, "Sound"); link ({ "osc~", "phasor~", "noise~", "vcf~", "lop~", "bp~" }); line (HelpBlock::subsection, "Time"); link ({ "metro", "delay", "line~", "vline~", "delwrite~", "delread4~" }); line (HelpBlock::subsection, "Notes and choices"); link ({ "poly", "clone", "mtof", "select", "random", "pack" }); line (HelpBlock::subsection, "Formulas"); link ({ "expr", "expr~", "fexpr~" });
    } return b;
}
juce::Component* makeHelpView (Processor& p) { return new HelpView (p); }
std::function<void (const String&, int)>& helpFromPatch() { static std::function<void (const String&, int)> f; return f; }
void showHelp (Processor& p, const String& word, int language) { if (auto* w = openWindow (p, helpWindow)) if (auto* v = dynamic_cast<HelpView*> (w->getContentComponent())) { if (language > 0) v->choose (language, word); else if (word.isNotEmpty()) v->choose (0, word); } }
juce::StringArray codeNames (Processor& p) // ~names of buffers and \names of samples
{
    juce::StringArray out; for (auto& n : p.code.sampleNames()) out.add ("\\" + n); return out;
}
