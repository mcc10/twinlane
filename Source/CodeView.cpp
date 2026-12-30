#include "Editor.h"
#include "Tracks.h"
#include "PdEdit.h"
#include "Manual.h"
using namespace tl; using juce::String; using juce::PopupMenu; using juce::Rectangle; using juce::Colour;

// ---------------------------------------------------------------- editor and log
// SuperCollider's words and their colours.
struct ScWords : juce::CodeTokeniser
{
    enum Kind { plain, comment, keyword, className, method, argument, environment, symbol, text, number, op, bracket, kinds };
    static bool letter (juce::juce_wchar c) { return juce::CharacterFunctions::isLetterOrDigit (c) || c == '_'; }
    int readNextToken (juce::CodeDocument::Iterator& i) override
    {
        const bool after = i.peekPreviousChar() == '.'; i.skipWhitespace(); const auto c = i.nextChar(); if (c == 0) return plain;
        if (c == '/' && i.peekNextChar() == '/') { i.skipToEndOfLine(); return comment; }
        if (c == '/' && i.peekNextChar() == '*') { i.skip(); for (int deep = 1; deep > 0 && ! i.isEOF();) { const auto d = i.nextChar(); if (d == '*' && i.peekNextChar() == '/') { i.skip(); --deep; } else if (d == '/' && i.peekNextChar() == '*') { i.skip(); ++deep; } } return comment; } // they can hold each other
        if (c == '"' || c == '\'') { while (! i.isEOF()) { const auto d = i.nextChar(); if (d == '\\') i.skip(); else if (d == c) break; } return c == '"' ? text : symbol; }
        if (c == '\\') { while (letter (i.peekNextChar())) i.skip(); return symbol; } if (c == '$') { if (i.nextChar() == '\\') i.skip(); return text; }
        if (c == '~' && letter (i.peekNextChar())) { while (letter (i.peekNextChar())) i.skip(); return environment; }
        if (juce::CharacterFunctions::isDigit (c)) { bool dot = false; for (;;) { const auto d = i.peekNextChar(); if (letter (d)) { i.skip(); continue; } if (d == '.' && ! dot) { auto ahead = i; ahead.skip(); if (juce::CharacterFunctions::isDigit (ahead.peekNextChar())) { dot = true; i.skip(); continue; } } if ((d == '-' || d == '+') && (i.peekPreviousChar() == 'e' || i.peekPreviousChar() == 'E')) { i.skip(); continue; } break; } return number; }
        if (letter (c))
        {
            String w = String::charToString (c); while (letter (i.peekNextChar())) w << i.nextChar(); static const juce::StringArray keys { "var", "arg", "classvar", "const", "this", "super", "thisProcess", "thisThread", "thisFunction", "thisFunctionDef", "thisMethod", "currentEnvironment", "topEnvironment", "true", "false", "nil", "inf", "pi", "if", "while", "do", "case", "switch", "for", "forBy", "loop", "fork" };
            if (juce::CharacterFunctions::isUpperCase (c)) return className; if (i.peekNextChar() == ':' ) { auto ahead = i; ahead.skip(); if (ahead.peekNextChar() != ':') return argument; } if (after) return method; return keys.contains (w) ? keyword : plain;
        }
        return String ("()[]{}").containsChar (c) ? bracket : op;
    }
    juce::CodeEditorComponent::ColourScheme getDefaultColourScheme() override
    {
        juce::CodeEditorComponent::ColourScheme s; const std::pair<const char*, juce::uint32> set[] = { { "Plain", 0xffeeeeee }, { "Comment", 0xff83868c }, { "Keyword", 0xff4d8dff }, { "Class", 0xff8fbcff }, { "Method", 0xffc3d6f7 }, { "Argument", 0xffa8e6b4 }, { "Environment", 0xffff8f93 }, { "Symbol", 0xff62d272 }, { "String", 0xffffb0b2 }, { "Number", 0xff4fe070 }, { "Operator", 0xffb9bcc2 }, { "Bracket", 0xff6d9dff } }; for (auto& [n, v] : set) s.set (n, Colour (v)); return s;
    }
};
// Csound's. The first letter of a variable says how often it changes, so that is what its colour shows: sound red, control green, once blue.
struct CsWords : ScWords
{
    int readNextToken (juce::CodeDocument::Iterator& i) override
    {
        const bool tag = i.peekPreviousChar() == '<' || (i.peekPreviousChar() == '/'); i.skipWhitespace(); const auto c = i.nextChar(); if (c == 0) return plain;
        if (c == ';' || (c == '/' && i.peekNextChar() == '/')) { i.skipToEndOfLine(); return comment; } if (c == '/' && i.peekNextChar() == '*') { i.skip(); while (! i.isEOF()) if (i.nextChar() == '*' && i.peekNextChar() == '/') { i.skip(); break; } return comment; }
        if (c == '"') { while (! i.isEOF()) { const auto d = i.nextChar(); if (d == '\\') i.skip(); else if (d == '"') break; } return text; } if (c == '$' || c == '#') { while (letter (i.peekNextChar())) i.skip(); return argument; }
        if (juce::CharacterFunctions::isDigit (c) || (c == '.' && juce::CharacterFunctions::isDigit (i.peekNextChar()))) { while (letter (i.peekNextChar()) || i.peekNextChar() == '.' || ((i.peekNextChar() == '-' || i.peekNextChar() == '+') && (i.peekPreviousChar() == 'e' || i.peekPreviousChar() == 'E'))) i.skip(); return number; }
        if (letter (c))
        {
            String w = String::charToString (c); while (letter (i.peekNextChar())) w << i.nextChar(); static const juce::StringArray keys { "instr", "endin", "opcode", "endop", "xin", "xout", "if", "then", "ithen", "kthen", "else", "elseif", "endif", "while", "until", "do", "od", "enduntil", "for", "in", "goto", "igoto", "kgoto", "init", "sr", "kr", "ksmps", "nchnls", "0dbfs", "struct", "switch", "case", "default", "endsw" }; if (tag || w.startsWith ("Cs")) return keyword; if (keys.contains (w)) return keyword;
            if (w.length() > 1 && w[0] == 'p' && w.substring (1).containsOnly ("0123456789")) return symbol; if (Manual::csound().has (w)) return className; const auto r = w[0] == 'g' && w.length() > 1 ? w[1] : w[0]; if (w.length() < 2 && w[0] != 'g') return plain; return r == 'a' ? environment : r == 'k' ? argument : r == 'i' ? method : r == 'S' ? text : r == 'f' ? symbol : plain;
        }
        return String ("()[]{}").containsChar (c) ? bracket : op;
    }
};
struct CkWords : ScWords // ChucK's
{
    int readNextToken (juce::CodeDocument::Iterator& i) override
    {
        const bool after = i.peekPreviousChar() == '.'; i.skipWhitespace(); const auto c = i.nextChar(); if (c == 0) return plain; if (c == '/' && i.peekNextChar() == '/') { i.skipToEndOfLine(); return comment; } if (c == '/' && i.peekNextChar() == '*') { i.skip(); while (! i.isEOF()) if (i.nextChar() == '*' && i.peekNextChar() == '/') { i.skip(); break; } return comment; }
        if (c == '"') { while (! i.isEOF()) { const auto d = i.nextChar(); if (d == '\\') i.skip(); else if (d == '"') break; } return text; } if (c == '=' && i.peekNextChar() == '>') { i.skip(); return environment; } // where things flow
        if (juce::CharacterFunctions::isDigit (c) || (c == '.' && juce::CharacterFunctions::isDigit (i.peekNextChar()))) { while (letter (i.peekNextChar()) || i.peekNextChar() == '.') i.skip(); return number; }
        if (letter (c))
        {
            String w = String::charToString (c); while (letter (i.peekNextChar())) w << i.nextChar(); static const juce::StringArray keys { "int", "float", "time", "dur", "void", "string", "auto", "complex", "polar", "vec3", "vec4", "if", "else", "while", "do", "until", "for", "repeat", "break", "continue", "return", "switch", "fun", "function", "new", "class", "extends", "public", "private", "static", "pure", "this", "super", "null", "NULL", "true", "false", "spork", "global", "external", "const" }, own { "now", "dac", "adc", "blackhole", "me", "samp", "ms", "second", "minute", "hour", "day", "week", "pi", "chout", "cherr", "maybe" };
            if (keys.contains (w)) return keyword; if (own.contains (w) && ! after) return argument; if (juce::CharacterFunctions::isUpperCase (c)) return className; return after ? method : plain;
        }
        return String ("()[]{}").containsChar (c) ? bracket : op;
    }
};
juce::CodeTokeniser& CodeBox::words (int l) { static ScWords t; static CsWords c; static CkWords k; if (l == ck) return k; return l == cs ? (juce::CodeTokeniser&) c : (juce::CodeTokeniser&) t; }
CodeBox::CodeBox (int l) : juce::CodeEditorComponent (doc, &words (l)), lang (l)
{
    setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 16.0f, juce::Font::plain))); setTabSize (4, false); setColour (backgroundColourId, Colour (0xff141414)); setColour (defaultTextColourId, col::text); setColour (lineNumberBackgroundId, col::panel); setColour (lineNumberTextId, col::dim); setColour (highlightColourId, col::cursor.withAlpha (0.45f)); setColour (juce::CaretComponent::caretColourId, col::cursor);
    setColourScheme (words().getDefaultColourScheme());
}
bool CodeBox::keyPressed (const juce::KeyPress& k)
{
    using K = juce::KeyPress; const auto m = k.getModifiers(); if (m.isAltDown() && ! m.isCtrlDown() && k.getKeyCode() >= '0' && k.getKeyCode() <= '9') return false; if (suggestKey (k)) return true;
    if ((k.getKeyCode() == 'D' || k.getKeyCode() == 'd') && m.isCommandDown()) { if (onHelp) onHelp (lang == ck ? Manual::chuck().meant (wordAtCaret(), doc.getAllContent()) : wordAtCaret()); return true; }
    if (k.getKeyCode() == K::returnKey && m.isCommandDown()) { if (onRun) onRun(); return true; }
    if (k.getKeyCode() == K::returnKey && m.isShiftDown()) { if (onEval) onEval(); return true; }
    if (k.getKeyCode() == '.' && m.isCommandDown()) { if (onPanic) onPanic(); return true; }
    if (k.getKeyCode() == K::escapeKey) { if (onLeave) onLeave(); return true; }
    typed = k.getKeyCode() == K::backspaceKey || (k.getTextCharacter() > 32 && ! m.isCommandDown()); return juce::CodeEditorComponent::keyPressed (k);
}
// What Ctrl+Enter means in SuperCollider: the selection, or the ( block ) around the cursor, or the statement on the line. See codeToRun.
String CodeBox::block()
{
    if (lang != sc) { light (getFirstLineOnScreen(), getFirstLineOnScreen() + getNumLinesOnScreen()); return doc.getAllContent(); }
    int a = 0, b = 0; if (const auto r = getHighlightedRegion(); getTextInRange (r).containsNonWhitespaceChars()) { light (juce::CodeDocument::Position (doc, r.getStart()).getLineNumber(), juce::CodeDocument::Position (doc, r.getEnd()).getLineNumber()); return getTextInRange (r); }
    const auto c = codeToRun (doc.getAllContent(), getCaretPos().getLineNumber(), a, b); if (c.isNotEmpty()) { light (a, b); if (a < getFirstLineOnScreen() || a >= getFirstLineOnScreen() + getNumLinesOnScreen()) scrollToLine (std::max (0, a - 2)); } return c;
}
void CodeBox::light (int from, int to)
{
    litFrom = from; litTo = to; const int n = ++litCount; repaint(); juce::Component::SafePointer<CodeBox> me (this); juce::Timer::callAfterDelay (450, [me, n] { if (me != nullptr && me->litCount == n) { me->litFrom = -1; me->repaint(); } });
}
void CodeBox::paintOverChildren (juce::Graphics& g)
{
    if (litFrom < 0) return; const int h = getLineHeight(), y = (litFrom - getFirstLineOnScreen()) * h; g.setColour (col::code.withAlpha (0.22f)); g.fillRect (0, y, getWidth(), (litTo - litFrom + 1) * h);
}
LogBox::LogBox() { setMultiLine (true, true); setReadOnly (true); setScrollbarsShown (true); setCaretVisible (false); setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::plain))); setColour (backgroundColourId, Colour (0xff101010)); setColour (textColourId, col::text.withAlpha (0.85f)); setColour (outlineColourId, col::line); }
void LogBox::show (Processor& p) { if (seen == p.code.logCount) return; seen = p.code.logCount; setText (p.code.log.isNotEmpty() ? p.code.log : juce::String ("What SuperCollider says appears here.\n\nAn instrument is a pattern, Pbind(...), or a sound, { SinOsc.ar(220, 0, 0.1) }.   An effect is { |in| ... } and changes the channel's whole sound.\nPress Examples for something to start from. Pressing Run starts SuperCollider if it is not on."), false); moveCaretToEnd(); }

#include "StackPane.h"
// ---------------------------------------------------------------- the clip launcher
constexpr int colW = 176, rowH2 = 27, sceneW = 112, plusW = 62; // plusW: + and - for channels, after the last track
void CodeView::focus() { if (shown == 3) { if (pane) pane->grabKeyboardFocus(); } else box->grabKeyboardFocus(); }
CodeView::CodeView (Processor& pr) : p (pr)
{
    for (juce::Component* c : { (juce::Component*) &scBox, (juce::Component*) &log, (juce::Component*) &run, (juce::Component*) &stop, (juce::Component*) &when, (juce::Component*) &after, (juce::Component*) &power, (juce::Component*) &examples, (juce::Component*) &insts, (juce::Component*) &loadB, (juce::Component*) &saveB, (juce::Component*) &close, (juce::Component*) &sampleB, (juce::Component*) &sampleHow }) addAndMakeVisible (c); sampleButtons (p, sampleB, sampleHow, [this] { return p.codeGoesTo (ch); }, [this] { const auto& x = p.song().codeOf (ch); return row >= 0 && x.names[(size_t) row].isNotEmpty() ? x.names[(size_t) row] : ch == kMaster ? String ("Master code") : p.song().tracks[(size_t) ch].name + " code"; }, [this] { if (row >= 0) box->onRun(); });
    addChildComponent (csBox); addChildComponent (ckBox); scBox.names = [this] { return codeNames (p); }; scBox.onHelp = [this] (const String& w) { showHelp (p, w); }; csBox.onHelp = [this] (const String& w) { showHelp (p, w, 1); }; ckBox.onHelp = [this] (const String& w) { showHelp (p, w, 3); };
    for (auto* x : { &scBox, &csBox, &ckBox })
    {
        x->onRun = [this] { if (native()) box->block(); store(); p.launchCode (ch, row); }; x->onEval = [this] { if (native()) return box->onRun(); if (p.code.state != CodeBridge::ready) p.startCode(); else { p.code.loose[(size_t) ch] = true; p.code.eval (box->block()); } }; x->onPanic = [this] { if (native()) p.stopCode (ch, row); else p.code.eval ("CmdPeriod.run"); };
        x->onLeave = [this] { store(); if (auto* e = findParentComponentOfClass<juce::AudioProcessorEditor>()) e->grabKeyboardFocus(); };
    }
    stack = std::make_unique<StackPane> (p); stack->load = [this] (int c, int r) { chooseSound (c, r, -1); }; addChildComponent (*stack);
    addAndMakeVisible (bar); bar.setAutoHide (false); bar.addListener (this); run.onClick = [this] { if (shown == 4) p.launchCode (ch, row); else box->onRun(); }; stop.onClick = [this] { p.stopCode (ch, row); }; close.onClick = [this] { if (onClose) onClose(); }; examples.onClick = [this] { samples(); }; insts.setTooltip ("How to write this kind of block, what is there to use, and code to start from"); insts.onClick = [this] { const auto& l = p.song().codeOf (ch).lang[(size_t) std::max (0, row)]; showHelp (p, l.isEmpty() ? String (isFxRow (row) ? "Effects" : "Instruments") : String(), l == "cs" ? 1 : l == "pd" ? 2 : l == "ck" ? 3 : 0); };
    loadB.onClick = [this] { loadMenu(); }; loadB.setTooltip ("Load a patch into this channel: a SuperCollider, Csound, ChucK or Pure Data file, or one of your own. It goes into the selected block if that is empty, otherwise into a new one"); saveB.onClick = [this] { saveBlock(); }; saveB.setTooltip ("Save this block as a file, among your own patches");
    after.setTooltip ("What happens to the clips that are on when the song stops. Come back: the same ones start again with Play. Reset: they are all switched off, and you start from nothing"); after.onClick = [this] { Processor::setClipsReset (! Processor::clipsReset()); refresh(); };
    when.onClick = [this] { auto& q = p.code.quantBars; q = q == 0 ? 1 : q == 1 ? 2 : q == 2 ? 4 : 0; refresh(); }; when.setTooltip ("When a clip starts, counted on its own channel's clock");
    power.setTooltip ("SuperCollider: on or off. Alt+click to choose between the one inside Twinlane and one you installed"); power.onClick = [this]
    {
        if (juce::ModifierKeys::currentModifiers.isAltDown()) return help();
        if (p.code.state == CodeBridge::ready || p.code.state == CodeBridge::starting) { p.code.shutdown(); refresh(); return; }
        if (p.code.state == CodeBridge::missing) return help(); if (p.code.state == CodeBridge::failed) p.code.shutdown(); p.startCode();
    };
}
CodeView::~CodeView() = default;
int CodeView::channelAt (int i) const { const auto& l = p.song().layout; return i < (int) l.size() ? l[(size_t) i] : kMaster; }
void CodeView::store() { if (songWas != p.songsOpened) loaded = false; /* the text is from the song before */ if (loaded && shown != 4 && (row < 0 || p.song().codeOf (ch).part (row) == nullptr) && (ch == kMaster || p.song().has (ch))) p.setCodeText (ch, row, shown == 3 && pd ? patchText : box->doc.getAllContent()); }
bool CodeView::native() const { return shown > 0; }
// The editor for the block's language. For Pure Data it is the patch itself.
void CodeView::showBlock()
{
    const auto& x = p.song().codeOf (ch); const auto& k = x.lang[(size_t) row]; const int was = shown; shown = k == "cs" ? 1 : k == "ck" ? 2 : k == "pd" ? 3 : x.part (row) != nullptr ? 4 : 0; stack->show (ch, shown == 4 ? row : -1); box = shown == 1 ? &csBox : shown == 2 ? &ckBox : &scBox; const auto& t = x.text[(size_t) row];
    if (shown == 3)
    {
        patchText = t; if (! pd || pd->text() != t) { pane.reset(); String e; const auto& l = *patchLanguage ("pd"); auto made = PatchPlug::create (PatchPlug::describe (l, "block", {}, ! isFxRow (row)), p.rate(), e); pd = std::move (made); if (pd) pd->load (t, "block", {}, false); }
        if (! pane && pd) { pane = std::make_unique<PdPane> (*pd); addChildComponent (*pane); pane->onChange = [this] (const String& n) { auto files = patchFiles (patchText); files[0].text = n; patchText = bundle (files); pd->load (patchText, "block", {}, true); store(); if (p.song().codeOf (ch).runs (row)) p.launchCode (ch, row); }; } if (pane) pane->show (patchFiles (t)[0].text);
    }
    else if (shown != 4) box->loadContent (t);
    for (auto* c : { (juce::Component*) &scBox, (juce::Component*) &csBox, (juce::Component*) &ckBox }) c->setVisible (c == box && shown < 3); stack->setVisible (shown == 4); for (auto* c : { (juce::Component*) &examples, (juce::Component*) &insts, (juce::Component*) &saveB, (juce::Component*) &loadB, (juce::Component*) &sampleB, (juce::Component*) &sampleHow }) c->setVisible (shown != 4); run.setButtonText (shown == 4 ? "Start" : "Run  (Ctrl+Enter)"); log.setVisible (shown != 4); if (pane) pane->setVisible (shown == 3); if (was != shown) resized(); resized();
}
void CodeView::open (int c, int r)
{
    store(); songWas = p.songsOpened; ch = c; const auto& x = p.song().codeOf (c); const auto v = x.blocks(); if (r < 0 || std::find (v.begin(), v.end(), r) == v.end()) { r = v.front(); for (int k : v) if (! isFxRow (k) && x.text[(size_t) k].isNotEmpty()) { r = k; break; } if (x.playing >= 0) r = x.playing; } row = r;
    showBlock(); loaded = true; const int i = c == kMaster ? (int) p.song().layout.size() : p.song().posOf (c); const int x0 = i * colW + (c == kMaster ? plusW : 0); scrollX = juce::jlimit (0, std::max (0, x0), scrollX); if (x0 + colW - scrollX > grid.getWidth() && grid.getWidth() > 0) scrollX = x0 + colW - grid.getWidth();
    if (c == kMaster) p.selectMaster(); else p.selectTrack (c); refresh();
}
void CodeView::refresh()
{
    if (songWas != p.songsOpened) { loaded = false; scrollX = scrollY = 0; patchText = {}; open (p.song().layout[0], -1); return; } // a new song, or another one
    if (loaded && ch != kMaster && ! p.song().has (ch)) { loaded = false; open (p.song().layout[0], 0); return; }
    if (loaded) { const auto v = p.song().codeOf (ch).blocks(); if (std::find (v.begin(), v.end(), row) == v.end()) { loaded = false; open (ch, -1); return; } } // the block is gone
    if (rowsWanted() != rowsShown) resized();
    if (loaded) if (const auto& x = p.song().codeOf (ch); x.lang[(size_t) row] != (shown == 1 ? "cs" : shown == 2 ? "ck" : shown == 3 ? "pd" : shown == 4 ? x.lang[(size_t) row].toRawUTF8() : "") || (shown == 4) != (x.part (row) != nullptr) || (shown == 4 ? false : shown == 3 ? patchText != x.text[(size_t) row] : ! box->hasKeyboardFocus (true) && x.text[(size_t) row] != box->doc.getAllContent())) showBlock(); // undo, or another project
    showSampling (p, sampleB, sampleHow); const auto st = p.code.state; power.setButtonText (st == CodeBridge::ready ? "SuperCollider: on" : st == CodeBridge::starting ? "Starting..." : st == CodeBridge::missing ? "Find SuperCollider..." : "Start SuperCollider"); power.setToggleState (st == CodeBridge::ready, juce::dontSendNotification); power.setColour (Btn::buttonOnColourId, col::code);
    const int q = p.code.quantBars; when.setButtonText (q == 0 ? "Start: now" : "Start: every " + String (q) + (q == 1 ? " bar" : " bars")); after.setButtonText (Processor::clipsReset() ? "After Stop: reset" : "After Stop: come back"); tick(); repaint();
}
void CodeView::tick() { log.show (p); repaint (grid.withHeight (grid.getHeight() + 30)); }
int CodeView::widest() const { return ((int) p.song().layout.size() + 1) * colW + plusW; }
int CodeView::tallest() const { size_t n = 0; for (int i = 0; i <= (int) p.song().layout.size(); ++i) n = std::max (n, p.song().codeOf (channelAt (i)).blocks().size()); return (int) n + 1; } // with the + Block under it
int CodeView::rowsWanted() const { return juce::jlimit (4, std::max (4, (getHeight() / 2 - 80) / rowH2), tallest()); }
void CodeView::resized()
{
    rowsShown = rowsWanted(); auto r = getLocalBounds().reduced (8, 4); grid = r.removeFromTop (28 + 22 + rowsShown * rowH2 + rowH2 + 4); this->bar.setBounds (r.removeFromTop (15).withTrimmedRight (sceneW + 6)); r.removeFromTop (3); auto bar = r.removeFromTop (34).withTrimmedBottom (6); run.setBounds (bar.removeFromLeft (140)); bar.removeFromLeft (4); stop.setBounds (bar.removeFromLeft (56)); bar.removeFromLeft (4); when.setBounds (bar.removeFromLeft (140)); bar.removeFromLeft (4); after.setBounds (bar.removeFromLeft (156)); bar.removeFromLeft (4); examples.setBounds (bar.removeFromLeft (90)); bar.removeFromLeft (4 + langWide (p.song().codeOf (ch).lang[(size_t) std::max (0, row)]) + 14); insts.setBounds (bar.removeFromLeft (64)); bar.removeFromLeft (4); loadB.setBounds (bar.removeFromLeft (56)); bar.removeFromLeft (4); saveB.setBounds (bar.removeFromLeft (56)); bar.removeFromLeft (10); sampleB.setBounds (bar.removeFromLeft (92)); bar.removeFromLeft (4); sampleHow.setBounds (bar.removeFromLeft (108));
    close.setBounds (bar.removeFromRight (128)); bar.removeFromRight (4); power.setBounds (bar.removeFromRight (160)); auto l = r.removeFromBottom (std::max (110, r.getHeight() * 3 / 10)); r.removeFromBottom (5); for (auto* c : { &scBox, &csBox, &ckBox }) c->setBounds (r); if (pane) pane->setBounds (r); stack->setBounds (r.withBottom (l.getBottom())); log.setBounds (l);
}
void CodeView::paint (juce::Graphics& g)
{
    { const int seen = std::max (1, grid.getWidth() - sceneW - 6); scrollX = juce::jlimit (0, std::max (0, widest() - seen), scrollX); bar.setRangeLimits (0, std::max (seen, widest()), juce::dontSendNotification); bar.setCurrentRange (scrollX, seen, juce::dontSendNotification); }
    scrollY = juce::jlimit (0, std::max (0, tallest() - rowsShown), scrollY); g.fillAll (col::panel); hits.clear(); const auto& s = p.song(); const int n = (int) s.layout.size() + 1; auto area = grid.withTrimmedRight (sceneW + 6);
    auto cell = [&] (Rectangle<int> q, const String& t, Colour back, Colour ink, bool left = false, int less = 0) { q = q.reduced (1); g.setColour (back); g.fillRect (q); g.setColour (ink); g.setFont (sans (13)); g.drawFittedText (t, q.reduced (5, 0).withTrimmedRight (less), left ? juce::Justification::centredLeft : juce::Justification::centred, 1, 0.75f); };
    {
        juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (area);
        for (int i = 0; i < n; ++i)
        {
            const int c = channelAt (i); const auto& x = s.codeOf (c); if (c == kMaster) // before the master: one more, or one less
            {
                Rectangle<int> z (area.getX() + i * colW - scrollX, area.getY(), plusW - 6, 24); const bool room = s.layout.size() < (size_t) kTracks, some = s.layout.size() > 1; auto b = z.removeFromLeft (26); z.removeFromLeft (4); z.setWidth (26);
                if (b.intersects (area)) { cell (b, "", room ? col::code : col::bar, col::bg); g.setColour (room ? col::bg : col::dim); g.setFont (sans (18, true)); g.drawText ("+", b, juce::Justification::centred); if (room) hits.push_back ({ b.getIntersection (area), 0, -1, addChannel }); }
                if (z.intersects (area)) { cell (z, "", col::raised, col::text); g.setColour (some ? juce::Colours::white : col::dim); g.fillRect (z.getCentreX() - 5, z.getCentreY() - 1, 10, 2); if (some) hits.push_back ({ z.getIntersection (area), ch != kMaster && s.has (ch) ? ch : s.layout.back(), -1, lessChannel }); } // the channel you are on, or the last one
            }
            Rectangle<int> q (area.getX() + i * colW + (c == kMaster ? plusW : 0) - scrollX, area.getY(), colW - 6, area.getHeight()); if (q.getRight() < area.getX() || q.getX() > area.getRight()) continue; const auto first = hits.size();
            auto h = q.removeFromTop (24); cell (h, c == kMaster ? String ("Master") : String (i + 1) + "  " + s.tracks[(size_t) c].name, c == ch ? Colour (0xff545454) : col::bar, (c == kMaster ? s.master.mute : s.silent (c)) ? col::dim : juce::Colours::white, true); { auto line = [&] (int y, float lv, Colour k) { g.setColour (col::bg); g.fillRect (h.getX() + 1, y, h.getWidth() - 2, 2); g.setColour (k); g.fillRect (h.getX() + 1, y, (int) ((float) (h.getWidth() - 2) * std::sqrt (juce::jlimit (0.0f, 1.0f, lv))), 2); }; line (h.getBottom() - 1, p.engine.gridLevel[(size_t) c], col::audio); line (h.getBottom() + 2, p.engine.codeLevel[(size_t) c], col::rec); } /* above: its notes and audio. Below: its code */ if (c != kMaster) { const auto d = h.withTrimmedLeft (h.getWidth() - 26).withTrimmedBottom (3); g.setColour (juce::Colours::white.withAlpha (0.75f)); for (int k = -1; k < 2; ++k) g.fillEllipse ((float) d.getCentreX() + (float) k * 5 - 1.5f, (float) d.getCentreY() - 1.5f, 3, 3); hits.push_back ({ d, c, -1, more }); } hits.push_back ({ h, c, -1, pick });
            { q.removeFromTop (4); auto o = q.removeFromTop (22); const int to = p.codeGoesTo (c); cell (o, "Out: " + (to == c ? String (c == kMaster ? "master" : "this track") : to == kMaster ? String ("Master") : String (s.posOf (to) + 1) + "  " + s.tracks[(size_t) to].name), to == c ? col::panel : col::cursor, to == c ? col::dim : juce::Colours::white, true); if (c != kMaster) hits.push_back ({ o, c, -1, outTo }); }
            const auto stack = x.blocks(); auto rows = q.removeFromTop (rowsShown * rowH2);
            for (int k = scrollY; k <= (int) stack.size() && k < scrollY + rowsShown; ++k)
            {
                auto b = rows.removeFromTop (rowH2); if (dragging && c == overCh && k == overAt) { g.setColour (col::code); g.fillRect (b.getX(), b.getY() - 1, b.getWidth(), 3); } if (k == (int) stack.size()) { cell (b, "+ Block", col::panel, col::dim.brighter (0.2f), true); g.setColour (col::line.withAlpha (0.6f)); g.drawRect (b.reduced (1), 1); hits.push_back ({ b, c, -1, addTo, k }); break; }
                const int r = stack[(size_t) k]; const bool fx = isFxRow (r); const int st = p.code.cells[(size_t) c][(size_t) r]; const bool has = x.text[(size_t) r].containsNonWhitespaceChars(), sel = c == ch && r == row, live = st == CodeBridge::playing;
                auto go = b.removeFromLeft (26); const bool wait = st == CodeBridge::queued && (juce::Time::getMillisecondCounter() / 200) % 2 == 0; const auto lit = fx ? col::inst : col::code;
                cell (go, fx ? (live ? "on" : "fx") : live ? String::charToString (0x25a0) : String::charToString (0x25b6), live || wait ? lit : st == CodeBridge::broken || (st == CodeBridge::waiting && has) ? col::rec : col::raised, live || wait || st == CodeBridge::broken ? col::bg : has ? col::text : col::dim.withAlpha (0.5f)); if (x.runs (r) && has && ! live) { g.setColour (st == CodeBridge::waiting ? col::rec : lit); g.drawRect (go.reduced (1), 2); } // it will run with Play
                hits.push_back ({ go, c, r, live ? halt : launch, k }); if (dragging && c == dragCh && r == dragRow) g.setOpacity (0.4f);
                cell (b, has ? (fx ? x.name (r) : String (r + 1) + "  " + x.name (r)) + (s.launches.empty() || s.launchName (LaunchKey::clip, c, r).isEmpty() ? String() : "  [" + s.launchName (LaunchKey::clip, c, r) + "]") : fx ? String ("effect") : String (r + 1) + "  instrument", has ? (live ? (fx ? Colour (0xff24477f) : col::now) : fx ? Colour (0xff2d3850) : col::raised) : col::beat, has ? juce::Colours::white : col::dim.withAlpha (0.75f), true, has ? langWide (x.lang[(size_t) r], true) + 4 + (sel ? 20 : 0) : 0); hits.push_back ({ b, c, r, pick, k }); if (const auto& l = x.lang[(size_t) r]; l.isNotEmpty() || has) { auto z = b.withTrimmedRight (sel ? 22 : 3); drawLang (g, l, z.removeFromRight (langWide (l, true)), true); }
                if (sel) { g.setColour (col::cursor); g.drawRect (b.reduced (1), 2); auto away = b.removeFromRight (22); const auto z = away.toFloat().withSizeKeepingCentre (8, 8); g.setColour (col::text.withAlpha (0.8f)); g.drawLine ({ z.getTopLeft(), z.getBottomRight() }, 1.4f); g.drawLine ({ z.getTopRight(), z.getBottomLeft() }, 1.4f); hits.insert (hits.end() - 1, { away, c, r, remove, k }); }
            }
            if (scrollY > 0 || scrollY + rowsShown <= (int) stack.size()) { g.setColour (col::dim); g.setFont (sans (11)); g.drawText (scrollY + rowsShown <= (int) stack.size() ? "more below" : "", q.withHeight (3), juce::Justification::centredRight); }
            auto f = q.removeFromTop (rowH2).withTrimmedTop (3); const int part = f.getWidth() / (c == kMaster ? 3 : 4); auto a = f.removeFromLeft (part); { const auto key = s.launchName (LaunchKey::stop, c, 0); cell (a, key.isEmpty() ? String ("Stop") : String::charToString (0x25a0) + " " + key.removeCharacters (" "), col::raised, col::text); } hits.push_back ({ a, c, -1, halt }); a = f.removeFromLeft (part); const bool rolling = p.codeRecording (c); cell (a, rolling ? "Rec on" : "Rec", rolling ? col::rec : col::raised, rolling ? col::bg : col::text); hits.push_back ({ a, c, c == ch ? row : -1, tape }); const bool m = c == kMaster ? s.master.mute : s.tracks[(size_t) c].mute; if (c != kMaster) { const bool so = s.tracks[(size_t) c].solo; a = f.removeFromRight (part); cell (a, "Solo", so ? col::play : col::raised, so ? col::bg : col::text); hits.push_back ({ a, c, -1, soloed }); } cell (f, "Mute", m ? col::rec : col::raised, m ? col::bg : col::text); hits.push_back ({ f, c, -1, muted });
            for (size_t k = first; k < hits.size(); ++k) hits[k].r = hits[k].r.getIntersection (area);
        }
    }
    auto q = grid.withLeft (grid.getRight() - sceneW); cell (q.removeFromTop (24), "Scenes", col::panel, col::dim, true); q.removeFromTop (26);
    { int most = 0; for (int i = 0; i < n; ++i) { int k = 0; for (int r : s.codeOf (channelAt (i)).blocks()) k += ! isFxRow (r); most = std::max (most, k); } auto z = q.removeFromTop ((rowsShown - 1) * rowH2); for (int k = std::min (scrollY, std::max (0, most - rowsShown + 1)); k < most && z.getHeight() >= rowH2; ++k) { auto b = z.removeFromTop (rowH2); { const auto key = s.launchName (LaunchKey::scene, 0, k); cell (b, "Scene " + String (k + 1) + "  " + (key.isEmpty() ? String::charToString (0x25b6) : key), col::raised, col::text); } hits.push_back ({ b, 0, k, scene }); } }
    { auto b = q.removeFromTop (rowH2); const bool on = p.anyCodeRecording(); cell (b, on ? "Stop recording" : "Rec all clips", on ? col::rec : col::raised, on ? col::bg : col::text); hits.push_back ({ b, 0, 0, tapeAll }); }
    auto b = q.removeFromTop (rowH2).withTrimmedTop (3); cell (b, "Stop all clips", col::raised, col::text); hits.push_back ({ b, 0, 0, stopAll });
    if (row >= 0) { const auto& l = s.codeOf (ch).lang[(size_t) row]; const int w = langWide (l); if (const Rectangle<int> z (examples.getRight() + 12, examples.getY(), w, examples.getHeight()); examples.isVisible() && examples.getWidth() > 0) drawLang (g, l, z); } // what the editor below is for
    if (dragging) cell (Rectangle<int> (dragAt.x - 20, dragAt.y - 14, colW - 40, 28), (juce::ModifierKeys::currentModifiers.isCommandDown() ? "+ " : "") + s.codeOf (dragCh).name (dragRow), col::now, juce::Colours::white, true);
}
void CodeView::mouseDown (const juce::MouseEvent& e)
{
    for (auto& h : std::vector<Hit> (hits)) if (h.r.contains (e.getPosition())) { if (e.mods.isPopupMenu() && h.row >= 0 && (h.action == pick || h.action == launch || h.action == halt)) return blockMenu (h.channel, h.row, h.at); if (e.mods.isPopupMenu() && h.row < 0 && h.action == pick) return channelMenu (h.channel); switch (h.action)
    {
        case addTo: return addMenu (h.channel, h.at); case remove: { store(); loaded = false; p.removeBlock (h.channel, h.row); open (h.channel, -1); return; }
        case pick: open (h.channel, h.row); dragCh = -1; if (h.row >= 0) { if (shown != 4) focus(); if (p.song().codeOf (h.channel).text[(size_t) h.row].containsNonWhitespaceChars()) { dragCh = h.channel; dragRow = h.row; } } return;
        case outTo: outMenu (h.channel); return; case more: channelMenu (h.channel); return;
        case lessChannel: return deleteChannel (h.channel, true);
        case addChannel:
        {
            store(); const int t = p.addTrack ((int) p.song().layout.size()); if (t < 0) { tell ("No more channels", "A song can have " + String (kTracks) + " tracks."); return; }
            open (t, -1); const int seen = grid.getWidth() - sceneW - 6, left = p.song().posOf (t) * colW; scrollX = std::max (0, std::max (left + colW * 2 + plusW - seen, std::min (scrollX, left))); repaint(); return; // with the master beside it
        }
        case launch: store(); if (p.song().codeOf (h.channel).text[(size_t) h.row].containsNonWhitespaceChars()) p.launchCode (h.channel, h.row); else open (h.channel, h.row); return;
        case halt: if (h.row >= 0) p.stopCode (h.channel, h.row); else if (e.mods.isPopupMenu()) return launchMenu (LaunchKey::stop, h.channel, 0); else p.stopChannel (h.channel); return;
        case tape: store(); if (const auto why = p.recordCode (h.channel, h.row); why.isNotEmpty()) tell ("Nothing to record", why); return;
        case tapeAll: { bool any = p.anyCodeRecording(); for (int t : p.song().layout) any |= p.song().codeOf (t).playing >= 0; if (any) p.recordAllCode(); else tell ("Nothing to record", "Start some clips first. Rec all code records every channel whose clip is playing."); return; }
        case muted: p.edit ([c = h.channel] (Song& s) { auto& m = c == kMaster ? s.master.mute : s.tracks[(size_t) c].mute; m = ! m; }); return;
        case soloed: soloChannel (h.channel, e.mods.isCommandDown()); return;
        case scene: if (e.mods.isPopupMenu()) return launchMenu (LaunchKey::scene, 0, h.row); store(); p.launchScene (h.row); return; // the same place in every channel's clips
        case stopAll: for (int i = 0; i <= (int) p.song().layout.size(); ++i) for (int r = 0; r < kCodeRows; ++r) if (p.song().codeOf (channelAt (i)).runs (r)) p.stopCode (channelAt (i), r); p.code.eval ("CmdPeriod.run"); return;
        default: return;
    } }
}
// The same solo as in the grid and the mixer. alone: this one and no other
void CodeView::soloChannel (int c, bool alone)
{
    p.edit ([=] (Song& s) { const bool on = ! s.tracks[(size_t) c].solo; bool others = false; for (int t : s.layout) others |= t != c && s.tracks[(size_t) t].solo; if (alone) { for (int t : s.layout) s.tracks[(size_t) t].solo = false; for (auto& g : s.groups) g.solo = false; } s.tracks[(size_t) c].solo = alone ? on || others : on; });
}
// An empty one goes at once. With something in it, or on the grid under it, the minus asks first.
void CodeView::deleteChannel (int c, bool ask)
{
    store(); const auto& s = p.song(); if (c == kMaster || ! s.has (c) || s.layout.size() < 2) return;
    if (ask)
    {
        int notes = 0, clips = 0, blocks = 0; for (int n : notesIn (s.patterns, c)) notes += n; for (auto& q : s.patterns) clips += (int) q->tracks[(size_t) c].clips.size(); for (auto& t : s.codeOf (c).text) blocks += t.containsNonWhitespaceChars(); juce::StringArray in; auto say = [&] (int n, const char* one) { if (n > 0) in.add (String (n) + " " + one + (n == 1 ? "" : "s")); }; say (blocks, "code block"); say (notes, "note"); say (clips, "audio clip");
        if (! in.isEmpty()) { PopupMenu m; m.addSectionHeader (in.joinIntoString (", ") + " in this channel"); m.addItem ("Delete " + String (s.posOf (c) + 1) + " " + s.tracks[(size_t) c].name, [this, c] { deleteChannel (c, false); }); m.addItem ("Keep it", [] {}); m.showMenuAsync (PopupMenu::Options()); return; }
    }
    const int at = s.posOf (c); loaded = false; p.removeTrack (c); const auto& l = p.song().layout; open (l[(size_t) juce::jlimit (0, (int) l.size() - 1, at)], -1); repaint();
}
// A channel is a track of the grid, so what is written there goes with it. Undo brings it all back.
void CodeView::channelMenu (int c)
{
    if (c == kMaster) return; open (c, -1); const auto& s = p.song(); int notes = 0, clips = 0; for (int n : notesIn (s.patterns, c)) notes += n; for (auto& q : s.patterns) clips += (int) q->tracks[(size_t) c].clips.size();
    juce::StringArray too; if (notes > 0) too.add (String (notes) + (notes == 1 ? " note" : " notes")); if (clips > 0) too.add (String (clips) + (clips == 1 ? " audio clip" : " audio clips")); PopupMenu m; m.addSectionHeader (s.tracks[(size_t) c].name);
    m.addItem ("Rename...", [this, c] { ask ("Channel name", {}, p.song().tracks[(size_t) c].name, [this, c] (String n) { if (n.trim().isNotEmpty()) p.edit ([&] (Song& x) { x.tracks[(size_t) c].name = n.trim(); }); }); });
    m.addItem ("Solo", true, s.tracks[(size_t) c].solo, [this, c] { soloChannel (c, false); }); m.addItem ("Solo only this one", [this, c] { p.edit ([=] (Song& x) { for (int t : x.layout) x.tracks[(size_t) t].solo = t == c; for (auto& g : x.groups) g.solo = false; }); }); m.addItem ("No solo", s.soloed(), false, [this] { p.edit ([] (Song& x) { for (auto& t : x.tracks) t.solo = false; for (auto& g : x.groups) g.solo = false; }); }); m.addSeparator();
    const bool room = s.layout.size() < (size_t) kTracks; const int at = s.posOf (c); m.addItem ("Add channel to the right", room, false, [this, at] { store(); const int t = p.addTrack (at + 1); if (t >= 0) open (t, -1); repaint(); }); m.addItem ("Duplicate", room, false, [this, c] { store(); p.duplicateTrack (c); });
    m.addItem ("Move left", at > 0, false, [this, c] { store(); p.moveTrack (c, -1); open (c, -1); repaint(); }); m.addItem ("Move right", at + 1 < (int) s.layout.size(), false, [this, c] { store(); p.moveTrack (c, 1); open (c, -1); repaint(); }); m.addSeparator();
    m.addItem ("Delete channel" + (too.isEmpty() ? String() : ", with its " + too.joinIntoString (" and ") + " in the grid"), s.layout.size() > 1, false, [this, c] { deleteChannel (c, false); }); m.showMenuAsync (PopupMenu::Options());
}
void CodeView::addMenu (int c, int at)
{
    PopupMenu m; const auto& x = p.song().codeOf (c); if (c != kMaster)
    {
        auto add = [this, c, at] (std::function<StackClipPtr()> f, String name) { return [this, c, at, f, name] { store(); const auto k = f(); if (! k) return tell ("Nothing there", "This pattern has " + String (name == "Sound" ? "no audio on this channel's twinlane." : "no notes on this channel.")); const auto& z = p.song().codeOf (c); int into = -1; for (int r : z.blocks()) if (into < 0 && ! isFxRow (r) && ! z.text[(size_t) r].containsNonWhitespaceChars()) into = r; loaded = false; const int r = p.addPart (c, at, k, name, into); open (c, r); }; };
        const bool room = x.freeRow (false) >= 0; PopupMenu n, a; n.addItem ("Empty", add ([] { return stack::emptyNotes (16); }, "Notes")); n.addItem ("With this pattern's notes", add ([this, c] { return stack::notesFrom (p.song(), { p.patternIndex(), c }, 0, p.pattern().lines - 1); }, "Notes"));
        a.addItem ("Empty, to record into", add ([] { return stack::emptySound (16); }, "Sound")); a.addItem ("A sound file...", [this, c, at] { chooseSound (c, -1, at); }); a.addItem ("With this pattern's first twinlane clip", add ([this, c]() -> StackClipPtr { const auto& v = p.pattern().tracks[(size_t) c].clips; const Clip* k = nullptr; for (auto& q : v) if (q.sample && (k == nullptr || q.startLine < k->startLine)) k = &q; return k ? stack::soundFrom (p.song(), c, *k) : nullptr; }, "Sound"));
        m.addSubMenu ("MIDI clip   notes for this channel's instruments", n, room); m.addSubMenu ("Audio clip   a sound that loops or plays once", a, room); m.addSeparator();
    }
    auto put = [this, c, at] (bool fx, String lang, String text, String name) { return [this, c, at, fx, lang, text, name] { store(); loaded = false; int r = -1; const auto& z = p.song().codeOf (c); if (text.isNotEmpty()) for (int k : z.blocks()) if (r < 0 && isFxRow (k) == fx && ! z.text[(size_t) k].containsNonWhitespaceChars()) r = k; if (r >= 0) p.fillBlock (c, r, text, lang, name); else r = p.addBlock (c, fx, at, text, lang, name); open (c, r); if (r >= 0) focus(); }; }; // an empty one of its kind is filled first
    for (const bool fx : { false, true })
    {
        PopupMenu k; k.addItem ("SuperCollider", put (fx, {}, {}, {})); for (auto& l : patchLanguages()) if (l.blocks) { PopupMenu e, own; const auto all = l.blocks(); e.addItem ("Blank", put (fx, l.key, fx ? l.blank (false) : l.blankBlock, l.key == "pd" ? String (fx ? "my effect" : "my patch") : String())); e.addSeparator(); for (auto& q : all) if (q.effect == fx) e.addItem (q.name, put (fx, l.key, q.text, q.name)); k.addSubMenu (l.name, e); }
        m.addSubMenu (fx ? "Effect   changes the channel's sound" : "Instrument   makes sound", k, x.freeRow (fx) >= 0);
    }
    m.showMenuAsync (PopupMenu::Options());
}
void CodeView::learnItems (PopupMenu& m, int does, int c, int r)
{
    const auto key = p.song().launchName (does, c, r); m.addItem (key.isEmpty() ? String ("MIDI learn: a pad, key or button starts it").replace ("starts it", does == LaunchKey::stop ? "stops it" : "starts it") : "MIDI learn again  (now " + key + ")", [this, does, c, r] { p.learnLaunch (does, c, r); }); if (key.isNotEmpty()) m.addItem ("Forget " + key, [this, does, c, r] { p.forgetLaunch (does, c, r); });
}
void CodeView::launchMenu (int does, int c, int r) { PopupMenu m; m.addSectionHeader (does == LaunchKey::scene ? "Scene " + String (r + 1) : "Stop this channel's clips"); m.addItem (does == LaunchKey::scene ? "Start" : "Stop", [this, does, c, r] { store(); if (does == LaunchKey::scene) p.launchScene (r); else p.stopChannel (c); }); learnItems (m, does, c, r); m.showMenuAsync (PopupMenu::Options()); }
void CodeView::blockMenu (int c, int r, int at)
{
    if (p.song().codeOf (c).part (r) != nullptr)
    {
        open (c, r); PopupMenu m; const bool on = p.code.cells[(size_t) c][(size_t) r] == CodeBridge::playing; m.addItem (on ? "Stop" : "Start", [this, c, r, on] { if (on) p.stopCode (c, r); else p.launchCode (c, r); }); m.addItem ("Duplicate", p.song().codeOf (c).freeRow (false) >= 0, false, [this, c, r, at] { const int to = p.moveBlock (c, r, c, at + 1, true); open (c, to); });
        m.addItem ("Rename...", [this, c, r] { ask ("Name of this clip", {}, p.song().codeOf (c).names[(size_t) r], [this, c, r] (String n) { if (n.trim().isNotEmpty()) p.nameBlock (c, r, n.trim()); }); }); if (! p.song().codeOf (c).part (r)->sound) m.addItem (p.notesGoTo (c, r) ? "Stop recording" : "Record what I play into it", [this, c, r] { p.recordNotesTo (c, r); }); learnItems (m, LaunchKey::clip, c, r); m.addSeparator(); m.addItem ("Delete", [this, c, r] { loaded = false; p.removeBlock (c, r); open (c, -1); }); return m.showMenuAsync (PopupMenu::Options());
    }
    store(); open (c, r); PopupMenu m; const bool fx = isFxRow (r), room = p.song().codeOf (c).freeRow (fx) >= 0; m.addItem (p.code.cells[(size_t) c][(size_t) r] == CodeBridge::playing ? (fx ? "Switch off" : "Stop") : (fx ? "Switch on" : "Start"), [this, c, r] { if (p.code.cells[(size_t) c][(size_t) r] == CodeBridge::playing) p.stopCode (c, r); else p.launchCode (c, r); });
    m.addItem ("Duplicate", room, false, [this, c, r, at] { const int to = p.moveBlock (c, r, c, at + 1, true); open (c, to); }); m.addSeparator(); auto add = [this, c, lang = String (p.song().codeOf (c).lang[(size_t) r])] (bool f, int k) { return [this, c, f, k, lang] { store(); loaded = false; const auto* l = lang.isNotEmpty() ? patchLanguage (lang) : nullptr; open (c, p.addBlock (c, f, k, l == nullptr ? String() : f ? l->blank (false) : l->blankBlock, lang)); }; }; { PopupMenu lm; const auto now = p.song().codeOf (c).lang[(size_t) r]; auto to = [this, c, r] (String k) { return [this, c, r, k] { p.stopCode (c, r); p.setBlockLanguage (c, r, k); loaded = false; open (c, r); }; }; lm.addItem ("SuperCollider", true, now.isEmpty(), to ({})); for (auto& l : patchLanguages()) if (l.blocks) lm.addItem (l.name, true, now == l.key, to (l.key)); m.addSubMenu ("Language", lm); } m.addItem ("Rename...", [this, c, r] { ask ("Name of this block", "Leave it empty to use the comment on its first line", p.song().codeOf (c).names[(size_t) r], [this, c, r] (String n) { p.nameBlock (c, r, n.trim()); }); }); m.addItem ("Add an instrument above", add (false, at)); m.addItem ("Add an effect above", add (true, at)); m.addSeparator(); m.addItem ("Delete", [this, c, r] { loaded = false; p.removeBlock (c, r); open (c, -1); }); if (! fx) { m.addSeparator(); learnItems (m, LaunchKey::clip, c, r); } m.showMenuAsync (PopupMenu::Options());
}
void CodeView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragCh < 0 || (! dragging && e.getDistanceFromDragStart() < 7)) return; dragging = true; dragAt = e.getPosition(); overCh = overAt = -1; const auto area = grid.withTrimmedRight (sceneW + 6);
    if (area.contains (dragAt)) { if (dragAt.x > area.getRight() - 24) scrollX += 14; else if (dragAt.x < area.getX() + 24) scrollX -= 14; } // near an edge: the next strips come into view
    for (auto& h : hits) if ((h.action == pick || h.action == launch || h.action == halt || h.action == addTo) && h.at >= 0 && h.r.contains (dragAt)) { overCh = h.channel; overAt = h.at + (h.action != addTo && dragAt.y > h.r.getCentreY()); } repaint();
}
void CodeView::mouseUp (const juce::MouseEvent& e)
{
    const int c = std::exchange (dragCh, -1), r = dragRow, c2 = std::exchange (overCh, -1), at = overAt; if (! std::exchange (dragging, false)) return; repaint(); if (c2 < 0) return; store(); loaded = false; const int to = p.moveBlock (c, r, c2, at, e.mods.isCommandDown()); if (to < 0) tell ("No room", c2 == kMaster && p.song().codeOf (c).part (r) != nullptr ? "The master has no instruments of its own, so MIDI and audio clips stay on channels." : isFxRow (r) ? "A channel holds up to 8 effects." : "A channel holds up to 12 instruments."); open (to < 0 ? c : c2, to < 0 ? r : to);
}
void CodeView::addSound (int c, int r, int at, const juce::File& f)
{
    const auto d = loadAudioFile (f); if (d == nullptr) return tell ("Could not read this sound", f.getFileName()); const auto k = stack::soundFrom (p.song(), c, d); store(); loaded = false; if (r >= 0 && p.song().codeOf (c).part (r) != nullptr && p.song().codeOf (c).part (r)->sound) p.editPart (c, r, [&] (const StackClip& was) -> StackClipPtr { auto n = std::make_shared<StackClip> (*k); n->once = was.once; return n; });
    else { const auto& z = p.song().codeOf (c); int into = -1; for (int q : z.blocks()) if (into < 0 && ! isFxRow (q) && ! z.text[(size_t) q].containsNonWhitespaceChars()) into = q; r = p.addPart (c, at, k, f.getFileNameWithoutExtension(), into); if (r < 0) tell ("No room", "A channel holds up to 12 instruments and clips."); } open (c, r);
}
void CodeView::chooseSound (int c, int r, int at)
{
    chooser = std::make_unique<juce::FileChooser> ("A sound for this clip", juce::File (settings().getValue ("clipFolder")), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg"); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, c, r, at] (const juce::FileChooser& q) { const auto f = q.getResult(); if (! f.existsAsFile()) return; settings().setValue ("clipFolder", f.getParentDirectory().getFullPathName()); addSound (c, r, at, f); });
}
void CodeView::filesDropped (const juce::StringArray& fs, int x, int y) // a sound: into the clip under it, otherwise a new one in that channel
{
    int c = ch, r = shown == 4 ? row : -1, at = -1; for (auto& h : hits) if (h.action == pick || h.action == addTo) if (h.r.contains (x, y)) { c = h.channel; r = h.row; at = h.at; } if (c == kMaster) return; for (auto& f : fs) { addSound (c, r, at, juce::File (f)); r = at = -1; }
}
// Patches from files: your own, listed by language, or any other. The language is the file's.
static const PatchLanguage* languageOf (const juce::File& f) { const auto e = f.getFileExtension().toLowerCase(); return patchLanguage (e == ".pd" ? "pd" : e == ".csd" || e == ".orc" || e == ".udo" ? "cs" : e == ".ck" ? "ck" : "sc"); }
void CodeView::trackerMenu (PopupMenu& m)
{
PopupMenu q; q.addSectionHeader ("Lanes of text, each a synth, all at once"); for (auto& x : tracksExamples()) q.addItem (x.name, [me = juce::Component::SafePointer<CodeView> (this), &x] { if (! me) return; auto& v = *me; const auto& c = v.p.song().codeOf (v.ch); const bool here = v.row >= 0 && ! isFxRow (v.row) && ! c.text[(size_t) v.row].containsNonWhitespaceChars(); int r = v.row; v.loaded = false; if (here) v.p.fillBlock (v.ch, r, x.text, {}, String ("Tracks: ") + x.name); else r = v.p.addBlock (v.ch, false, -1, x.text, {}, String ("Tracks: ") + x.name); if (r < 0) tell ("No room", "A channel holds up to 12 instruments."); v.open (v.ch, r < 0 ? v.row : r); }); m.addSubMenu ("Text tracker", q);
}
void CodeView::loadMenu()
{
    store(); PopupMenu m; auto open2 = [me = juce::Component::SafePointer<CodeView> (this)] (juce::File f) { return [me, f] { if (me) me->loadFile (f); }; };
    m.addItem ("Open a file...", [this] { chooser = std::make_unique<juce::FileChooser> ("Load a patch into this channel", juce::File (settings().getValue ("codeFolder")), "*.scd;*.sc;*.txt;*.csd;*.orc;*.ck;*.pd"); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { const auto f = c.getResult(); if (! f.existsAsFile()) return; settings().setValue ("codeFolder", f.getParentDirectory().getFullPathName()); loadFile (f); }); });
    trackerMenu (m);
    m.addSeparator(); int n = 0; for (auto& l : patchLanguages()) { PopupMenu q; std::map<String, PopupMenu> in; const auto root = patchFolder (l); auto files = ownPatches (l); if (l.key == "cs") for (auto& f : root.findChildFiles (juce::File::findFiles, true, "*.orc")) files.push_back (f); for (auto& f : files) { ++n; const auto dir = f.getParentDirectory(); (dir == root ? q : in[dir.getFileName()]).addItem (f.getFileNameWithoutExtension(), open2 (f)); } for (auto& [name, sub2] : in) q.addSubMenu (name, sub2); m.addSubMenu ("My " + l.name + " patches", q, q.getNumItems() > 0); }
    if (n == 0) m.addItem ("Blocks you save are listed here", false, false, [] {}); m.showMenuAsync (PopupMenu::Options().withTargetComponent (loadB));
}
static bool hearsInput (const String& key, const String& text) // it works on the sound that comes in: an effect
{
    String s; for (auto& q : juce::StringArray::fromLines (text)) s << q.upToFirstOccurrenceOf ("//", false, false).upToFirstOccurrenceOf (key == "cs" ? ";" : "\1", false, false) << " "; if (key == "ck") return s.contains ("adc"); if (key == "pd") return text.contains (" adc~") || text.contains (" inlet~");
    auto words = juce::StringArray::fromTokens (s, " \t,()=+-*/:", ""); return words.contains ("ins") || words.contains ("in") || words.contains ("inch") || words.contains ("inall");
}
void CodeView::loadFile (const juce::File& f)
{
    const auto* l = languageOf (f); if (l == nullptr || f.getSize() > 4000000) return tell ("Could not load", f.getFileName()); auto text = f.loadFileAsString(); if (! text.containsNonWhitespaceChars()) return tell ("Nothing in it", f.getFileName() + " is empty.");
    const bool sc = l->key == "sc"; if (! sc && l->gather) text = l->gather (text, f.getParentDirectory()); store(); const auto& x = p.song().codeOf (ch); const bool here = row >= 0 && ! x.text[(size_t) row].containsNonWhitespaceChars();
    bool plain = false; if (sc) { String s; for (auto& q : juce::StringArray::fromLines (text)) s << q.upToFirstOccurrenceOf ("//", false, false).trim(); s = s.removeCharacters (" \t"); plain = s.startsWith ("{|in|") || s.startsWith ("{|in,") || s.startsWith ("{argin;") || s.startsWith ("{argin,"); } // a function of the sound that comes in
    const bool fx = (here && isFxRow (row)) || (sc ? plain : hearsInput (l->key, text)); const auto key = sc ? String() : l->key, name = f.getFileNameWithoutExtension(); int r = row; loaded = false;
    if (here && isFxRow (row) == fx) p.fillBlock (ch, row, text, key, name); else { const auto stack = x.blocks(); const auto at = std::find (stack.begin(), stack.end(), row); r = p.addBlock (ch, fx, at == stack.end() ? -1 : (int) (at - stack.begin()) + 1, text, key, name); if (r < 0) tell ("No room", fx ? "A channel holds up to 8 effects." : "A channel holds up to 12 instruments."); } open (ch, r < 0 ? row : r);
}
void CodeView::saveBlock()
{
    store(); if (row < 0) return; const auto& x = p.song().codeOf (ch); const auto text = x.text[(size_t) row]; if (! text.containsNonWhitespaceChars()) return tell ("Nothing to save", "This block is empty."); const auto& key = x.lang[(size_t) row]; const auto* l = patchLanguage (key.isEmpty() ? String ("sc") : key); if (l == nullptr) return;
    const auto dir = patchFolder (*l); dir.createDirectory(); const auto end = l->key == "cs" && ! text.contains ("<CsoundSynthesizer>") ? String ("orc") : l->extension.upToFirstOccurrenceOf (";", false, false); const auto name = juce::File::createLegalFileName (x.name (row)).trim(); chooser = std::make_unique<juce::FileChooser> ("Save this block", dir.getChildFile ((name.isEmpty() ? String ("my patch") : name) + "." + end), "*." + end);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this, text, end] (const juce::FileChooser& c) { auto f = c.getResult(); if (f == juce::File()) return; f = f.withFileExtension (end); if (! f.replaceWithText (text)) tell ("Could not save", f.getFullPathName()); });
}
// Which channel this strip's clips are heard through.
void CodeView::outMenu (int c)
{
    PopupMenu m; const int now = p.codeGoesTo (c); m.addSectionHeader ("Play these clips through"); auto set = [this, c] (int to) { return [this, c, to] { p.edit ([=] (Song& s) { s.codeOf (c).to = to; }); }; };
    m.addItem ("This track", true, now == c, set (-1)); m.addSeparator(); for (int t : p.song().layout) if (t != c) m.addItem (String (p.song().posOf (t) + 1) + "  " + p.song().tracks[(size_t) t].name, true, now == t, set (t)); m.addSeparator(); m.addItem ("Master", true, now == kMaster, set (kMaster)); m.showMenuAsync (PopupMenu::Options());
}
void CodeView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { if (! grid.contains (e.getPosition())) return; if (std::abs (w.deltaY) >= std::abs (w.deltaX) && ! e.mods.isShiftDown() && tallest() > rowsShown) { wheel += w.deltaY * 6; const int by = (int) wheel; wheel -= (float) by; scrollY = juce::jlimit (0, tallest() - rowsShown, scrollY - by); repaint(); return; } const float d = std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY; scrollX = juce::jlimit (0, std::max (0, ((int) p.song().layout.size() + 1) * colW - (grid.getWidth() - sceneW - 6)), scrollX - (int) (d * 300)); repaint(); }
void CodeView::help()
{
    PopupMenu m; const auto exe = CodeBridge::findLanguage(); const bool own = CodeBridge::isBuiltIn (exe);
    m.addSectionHeader (own ? "Using the SuperCollider inside Twinlane" : "Using " + exe.getParentDirectory().getFileName());
    m.addItem ("Use the one inside Twinlane, not the installed one", true, CodeBridge::onlyBuiltIn, [this] { CodeBridge::onlyBuiltIn = ! CodeBridge::onlyBuiltIn; settings().setValue ("ownSclang", CodeBridge::onlyBuiltIn); if (CodeBridge::onlyBuiltIn) { CodeBridge::chosenLanguage() = juce::File(); settings().removeValue ("sclang"); } p.code.shutdown(); p.startCode(); });
    m.addItem ("Show me where sclang is...", [this] { static std::unique_ptr<juce::FileChooser> f; f = std::make_unique<juce::FileChooser> ("Find sclang in your SuperCollider folder", juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory), "sclang*"); f->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) { settings().setValue ("sclang", c.getResult().getFullPathName()); CodeBridge::chosenLanguage() = c.getResult(); p.code.shutdown(); p.startCode(); } }); });
    m.addItem ("Download the full SuperCollider, for code that opens windows", [] { juce::URL ("https://supercollider.github.io/downloads").launchInDefaultBrowser(); }); m.addItem ("Look again", [this] { p.code.shutdown(); p.startCode(); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (power));
}
void CodeView::samples()
{
    struct E { const char* name; const char* code; bool fx; }; static const E es[] = {
        { "Break", "// break\nPpar([\n\tPbind(\\instrument, \\cc_kick, \\dur, 0.25,\n\t\t\\amp, Pseq([1,0,0,0, 0,0,0,0, 0,0,1,0, 0,0,0,0] * 0.7, inf)),\n\tPbind(\\instrument, \\cc_snare, \\dur, 0.25,\n\t\t\\amp, Pseq([0,0,0,0, 1,0,0,0.3, 0,0.3,0,0, 1,0,0,0] * 0.5, inf)),\n\tPbind(\\instrument, \\cc_hat, \\dur, 0.5, \\amp, Pwhite(0.08, 0.2))\n])", false },
        { "Random bass walk", "// random walk\nPbind(\\instrument, \\cc_bass, \\scale, Scale.minor, \\octave, 3,\n\t\\degree, Pbrown(-3, 7, 2),\n\t\\dur, Prand([0.25, 0.5], inf), \\amp, 0.35)", false },
        { "Slow chords", "// slow chords\nPbind(\\instrument, \\cc_pad, \\scale, Scale.minor, \\octave, 4,\n\t\\degree, Pseq([[0, 2, 4, 6], [5, 7, 9, 11]], inf),\n\t\\dur, 8, \\legato, 0.9, \\amp, 0.08)", false },
        { "Drone (a synth function)", "// drone\n{\n\tvar f = 55 * [1, 1.005];\n\tLPF.ar(Saw.ar(f), SinOsc.kr(0.1).exprange(200, 1200)) * 0.12\n}", false },
        { "Drum rack beat", "// pads\nPpar([\n\tPbind(\\type, \\pad, \\dur, 0.25,\n\t\t\\pad, Pseq([1,Rest(),Rest(),1, 2,Rest(),1,Rest(), Rest(),Rest(),1,Rest(), 2,Rest(),Rest(),3], inf),\n\t\t\\velocity, 110),\n\tPbind(\\type, \\pad, \\dur, 0.5, \\pad, Pwrand([5, 7], [0.85, 0.15], inf),\n\t\t\\velocity, Pwhite(50, 100))\n])", false } };
    if (native()) { PopupMenu q; const auto* l = patchLanguage (shown == 1 ? "cs" : shown == 2 ? "ck" : "pd"); const bool f = isFxRow (row); q.addSectionHeader (l->name + (f ? ": effects" : ": instruments")); for (auto& e : l->blocks()) if (e.effect == f) q.addItem (e.name, [this, e] { p.setCodeText (ch, row, e.text); p.nameBlock (ch, row, e.name); showBlock(); focus(); }); return q.showMenuAsync (PopupMenu::Options().withTargetComponent (examples)); }
    PopupMenu m; if (! isFxRow (row)) trackerMenu (m); const bool fx = isFxRow (row); m.addSectionHeader (fx ? "Code for this effect" : "Code for this instrument");
    auto put = [this] (String c) { return [this, c] { box->loadContent (c); store(); focus(); }; }; for (auto& e : es) if (e.fx == fx) m.addItem (e.name, put (e.code));
    if (fx) { m.addItem ("Your own effect, to start from", put (kOwnEffect)); String was; for (auto& e : scEffects()) { if (e.group != was) m.addSectionHeader (was = e.group); m.addItem (e.name, put (e.code)); } }
    if (! fx)
    {
        m.addSeparator(); m.addItem ("Your own instrument, to start from", put (kOwnInstrument)); std::map<String, PopupMenu> banks; const auto& l = synthLibrary(); for (int k = 0; k < (int) l.size(); ++k) if (const auto& s = l[(size_t) k]; ! s.hidden && ! s.user && libraryCode (s.name).isNotEmpty()) banks[s.bank.substring (0, 1).toUpperCase() + s.bank.substring (1)].addItem (s.label, [this, k] { box->loadContent (libraryBlock (k)); store(); focus(); });
        PopupMenu lib; for (auto& [n, q] : banks) lib.addSubMenu (n, q); m.addSubMenu ("Library instruments, with their code", lib);
    }
    if (! fx) { m.addSeparator(); PopupMenu mine; int n = 0; for (auto& i : p.song().instruments) if (i && i->sample) { String k; for (auto c : i->name.toStdString()) k += std::isalnum ((unsigned char) c) ? c : '_'; if (k.isEmpty() || ! std::isalpha ((unsigned char) k[0])) k = "s" + k; k = k.substring (0, 1).toLowerCase() + k.substring (1); const int sl = (int) i->slices.size(); const double beats = std::max (1.0, std::pow (2.0, std::round (std::log2 (std::max (1.0, i->sample->length() / i->sample->rate * p.song().bpm / 60))))); ++n;
        mine.addItem (i->name, put (sl > 1 ? "// " + i->name + " chop\nPbind(\\type, \\sample, \\sample, \\" + k + ",\n\t\\slice, Pseq((0.." + String (sl - 1) + "), inf),\n\t\\loopBeats, " + String ((int) beats) + ", \\dur, " + String (std::max (0.125, std::round (beats / sl * 8) / 8)) + ", \\amp, 0.6)" : "// " + i->name + " loop\nPbind(\\type, \\sample, \\sample, \\" + k + ",\n\t\\loopBeats, " + String ((int) beats) + ", \\dur, " + String ((int) beats) + ", \\amp, 0.6)")); } m.addSubMenu ("Play one of your samples", mine, n > 0); }
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (examples));
}
