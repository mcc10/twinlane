#include "Editor.h"
#include "BinaryData.h"
#include "PdEdit.h"
#include "Patterns.h"
using namespace tl; using juce::String; using juce::PopupMenu; using juce::Rectangle; using juce::Colour;

// The main SuperCollider terminal, playing into the master channel. Its documents are tabs, as in the SuperCollider IDE.
// They are kept in the song. One that came from a file, or was saved to one, also belongs to that file.
static const char* const kHello = "// A full SuperCollider terminal. It plays into the master channel, or the one you choose under To.\n// Ctrl+Enter runs the selection, the ( block ) around the cursor, or the line.\n// On a comment or an empty line it runs the next code below.\n// Ctrl+.  stops all code.   SoundIn.ar([0, 1]) is your audio input.\n// Ctrl+N makes a new document, Ctrl+O opens a file, Ctrl+S saves.\n\n{ SinOsc.ar([220, 221], 0, 0.1) }.play;\n\n(\nPbind(\n\t\\instrument, \\cc_bass, \\scale, Scale.minor, \\octave, 3,\n\t\\degree, Pseq([0, 3, 4, 7], inf), \\dur, 0.5\n).play;\n)\n";

struct Terminal : juce::Component, juce::Timer, juce::KeyListener
{
    struct Doc // an open document
    {
        explicit Doc (const String& l) : lang (l), box (l == "cs" ? CodeBox::cs : l == "ck" ? CodeBox::ck : CodeBox::sc) {}
        const String lang; String name, file, onDisk, patchText; int channel = -1; Song::PatternSetup setup; juce::Time stamp; CodeBox box; std::unique_ptr<PatchPlug> pd; std::unique_ptr<PdPane> pane; // a Pure Data document is the patch itself
        String text() const { return lang == "pd" ? patchText : box.doc.getAllContent(); } juce::Component& view() { return pane ? (juce::Component&) *pane : box; } bool changed() const { return file.isNotEmpty() && text() != onDisk; } String key() const { return title(); }
        String title() const { return file.isNotEmpty() ? juce::File (file).getFileName() : name; }
    };
    struct Tabs : juce::Component, juce::SettableTooltipClient
    {
        explicit Tabs (Terminal& q) : t (q) {}
        int wide (int i) const { return juce::jlimit (70, 170, juce::GlyphArrangement::getStringWidthInt (sans (13), t.docs[i]->title()) + 40) + langWide (t.docs[i]->lang) + 8; }
        Rectangle<int> box (int i) const { int x = -shift; for (int k = 0; k < i; ++k) x += wide (k) + 2; return { x, 0, i < t.docs.size() ? wide (i) : 62, getHeight() }; } // the one after the last is the +
        int at (juce::Point<int> q) const { for (int i = 0; i <= t.docs.size(); ++i) if (box (i).contains (q)) return i; return -1; }
        void resized() override { shift = 0; if (t.now >= 0 && t.now < t.docs.size()) show (t.now); }
        void show (int i) { if (getWidth() < 1) return; const auto b = box (i); if (b.getX() < 0) shift += b.getX(); else if (const int over = std::min (b.getRight() + 66, box (t.docs.size()).getRight()) - getWidth(); over > 0) shift += over; shift = std::max (0, std::min (shift, box (t.docs.size()).getRight() + shift - getWidth())); repaint(); }
        void paint (juce::Graphics& g) override
        {
            for (int i = 0; i < t.docs.size(); ++i)
            {
                auto b = box (i); const bool on = i == t.now; g.setColour (on ? col::raised : col::bg); g.fillRect (b); if (t.runs (t.docs[i])) { g.setColour (t.pat && t.p.patternState (t.docs[i]->key()) == PatternRack::broken ? col::rec : t.pat && t.p.patternState (t.docs[i]->key()) != PatternRack::playing ? col::inst : col::now); g.fillRect (b.withTop (b.getBottom() - 3)); } if (on) { g.setColour (col::code); g.fillRect (b.removeFromTop (2)); }
                auto x = b.removeFromRight (22); g.setFont (sans (13)); g.setColour (on ? col::text : col::dim); { const auto& l = t.docs[i]->lang; const int w = langWide (l); b.removeFromLeft (6); drawLang (g, l, b.removeFromLeft (w)); } g.setColour (on ? col::text : col::dim); g.setFont (sans (13)); g.drawText (t.docs[i]->title(), b.withTrimmedLeft (6), juce::Justification::centredLeft);
                const auto c = x.toFloat().withSizeKeepingCentre (8, 8); if (t.docs[i]->changed() && over != i) { g.setColour (col::inst); g.fillEllipse (c); } else { g.setColour (over == i ? col::text : col::dim.withAlpha (0.6f)); g.drawLine ({ c.getTopLeft(), c.getBottomRight() }, 1.4f); g.drawLine ({ c.getTopRight(), c.getBottomLeft() }, 1.4f); }
            }
            g.setColour (col::text); g.setFont (sans (13)); g.drawText ("+ New", box (t.docs.size()), juce::Justification::centred);
        }
        void mouseMove (const juce::MouseEvent& e) override { const int i = at (e.getPosition()); if (i != over) { over = i; setTooltip (i >= 0 && i < t.docs.size() ? (t.docs[i]->file.isNotEmpty() ? t.docs[i]->file + (t.docs[i]->changed() ? "  (not saved)" : "") : String ("Kept in the song. Double-click to rename, Ctrl+S to save it as a file")) : i == t.docs.size() ? String ("New document in SuperCollider, Pure Data, Csound or ChucK") : String()); repaint(); } }
        void mouseExit (const juce::MouseEvent&) override { over = -1; repaint(); }
        void mouseDown (const juce::MouseEvent& e) override
        {
            held = -1; const int i = at (e.getPosition()); if (i < 0) return; if (i == t.docs.size()) return t.addMenu(); if (e.mods.isMiddleButtonDown() || (! e.mods.isPopupMenu() && e.x > box (i).getRight() - 22)) return t.close (i); t.pick (i); held = i;
            if (e.mods.isPopupMenu()) { held = -1; auto* q = &t; PopupMenu m; m.addItem ("Rename...", t.docs[i]->file.isEmpty(), false, [q, i] { q->rename (i); }); m.addItem ("Save", [q] { q->save (false); }); m.addItem ("Save as...", [q] { q->save (true); }); m.addItem ("Show in Explorer", t.docs[i]->file.isNotEmpty(), false, [q, i] { if (i < q->docs.size()) juce::File (q->docs[i]->file).revealToUser(); }); m.addSeparator(); m.addItem ("Close", [q, i] { q->close (i); }); m.showMenuAsync (PopupMenu::Options()); }
        }
        void mouseDrag (const juce::MouseEvent& e) override { if (held < 0) return; const int i = at ({ e.x, getHeight() / 2 }); if (i < 0 || i >= t.docs.size() || i == held) return; const auto b = box (i); if (i > held ? e.x < b.getRight() - wide (held) : e.x > b.getX() + wide (held)) return; t.docs.move (held, i); held = t.now = i; repaint(); }
        void mouseDoubleClick (const juce::MouseEvent& e) override { const int i = at (e.getPosition()); if (i >= 0 && i < t.docs.size() && t.docs[i]->file.isEmpty()) t.rename (i); }
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { shift = juce::jlimit (0, std::max (0, box (t.docs.size()).getRight() + shift - getWidth()), shift - (int) ((w.deltaY + w.deltaX) * 200)); repaint(); }
        Terminal& t; int over = -1, held = -1, shift = 0;
    };

    Terminal (Processor& q, bool patterns) : p (q), pat (patterns)
    {
        if (pat) patternButtons();
        for (juce::Component* c : { (juce::Component*) &tabs, (juce::Component*) &log, (juce::Component*) &run, (juce::Component*) &all, (juce::Component*) &stop, (juce::Component*) &sound, (juce::Component*) &clear, (juce::Component*) &open, (juce::Component*) &saveB, (juce::Component*) &synths, (juce::Component*) &power, (juce::Component*) &help, (juce::Component*) &to, (juce::Component*) &halt, (juce::Component*) &sampleB, (juce::Component*) &sampleHow }) addAndMakeVisible (c); sampleButtons (p, sampleB, sampleHow, [this] { const int c = channel(); return c < 0 ? (int) kMaster : c; }, [this] { return docs[now]->file.isNotEmpty() ? juce::File (docs[now]->file).getFileNameWithoutExtension() : docs[now]->title(); }, [this] { runNow(); });
        sound.setTooltip ("Silences what this terminal plays. It runs on unheard and comes back in its place. Clips are not touched"); sound.onClick = [this] { p.setTerminalOff (! p.terminalOff); }; help.setTooltip ("Or put the cursor on a word and press Ctrl+D"); help.onClick = [this] { const auto& l = docs[now]->lang; showHelp (p, {}, l == "cs" ? 1 : l == "pd" ? 2 : l == "ck" ? 3 : 0); }; open.setTooltip ("Opens files, each in its own tab  (Ctrl+O)"); saveB.setTooltip ("Saves this document as a file  (Ctrl+S, or Ctrl+Shift+S for a new name). All documents are also kept in the song");
        to.setTooltip ("The channel this document plays into: through its fader and effects, and in its tempo. Each document has its own. What plays already stays where it is"); to.onClick = [this] { toMenu(); };
        run.onClick = [this] { runNow(); }; all.onClick = [this] { if (docs[now]->lang.isNotEmpty()) return runNow(); go (box().doc.getAllContent()); }; stop.onClick = [this] { stopAll(); }; halt.setTooltip ("Stops this document. The others play on"); halt.onClick = [this] { if (pat) p.stopPattern (docs[now]->key()); else p.stopTerm (docs[now]->key()); tabs.repaint(); }; clear.onClick = [this] { p.code.log.clear(); ++p.code.logCount; };
        synths.setTooltip ("Opens the synth workstation: instruments with sliders, presets, morphing and a step sequencer. It is a SuperCollider file, workstation.scd, so you can change it");
        synths.onClick = [this]
        {
            const auto f = settings().getFile().getSiblingFile ("workstation.scd"); if (! f.existsAsFile()) f.replaceWithData (BinaryData::workstation_scd, (size_t) BinaryData::workstation_scdSize); // your own changes to it stay
            go ("\"" + f.getFullPathName().replaceCharacter ('\\', '/') + "\".load;");
        };
        power.onClick = [this] { if (p.code.state == CodeBridge::failed) p.code.shutdown(); p.startCode(); }; open.onClick = [this] { load(); }; saveB.onClick = [this] { save (false); };
        fetch(); if (! pat && p.code.state != CodeBridge::ready && docs[now]->lang.isEmpty()) p.startCode(); startTimerHz (15);
    }
    ~Terminal() override { keep(); }
    CodeBox& box() { return docs[now]->box; }

    // ---- documents
    bool runs (const Doc* d) const { return pat ? p.patternOf (d->key()) >= 0 : p.termOf (d->key()) >= 0; }
    void stopAll() { if (pat) { p.stopPattern(); tabs.repaint(); return; } p.stopTerm(); if (p.code.state == CodeBridge::ready) p.code.eval ("CmdPeriod.run"); tabs.repaint(); }
    void runNow() { auto* d = docs[now]; if (pat) { if (d->text().containsNonWhitespaceChars()) { if (d->lang != "pd") d->box.block(); play (d); } return; } if (d->lang.isEmpty()) return go (box().block()); if (! d->text().containsNonWhitespaceChars()) return; if (d->lang != "pd") box().block(); keep(); p.playTerm (d->key(), d->lang, d->text(), channel()); tabs.repaint(); }
    void addMenu()
    {
        PopupMenu m; auto me = juce::Component::SafePointer<Terminal> (this); if (pat) return patternMenu (tabs, false); m.addSectionHeader ("New document in"); m.addItem ("SuperCollider   (Ctrl+N)", [me] { if (me) me->add(); }); for (auto& l : patchLanguages()) if (l.blocks) { PopupMenu e; e.addItem ("Blank", [me, k = l.key, t = l.blankBlock] { if (me) me->add (k, {}, t); }); e.addSeparator(); PopupMenu live; for (auto& q : l.blocks()) (q.effect ? live : e).addItem (q.name, [me, k = l.key, q] { if (me) me->add (k, q.name, q.text); }); e.addSeparator(); e.addSubMenu ("Effects, for your audio input", live); m.addSubMenu (l.name, e); } m.showMenuAsync (PopupMenu::Options());
    }
    Doc* make (const String& name, const String& text, const String& file = {}, const String& lang = {})
    {
        auto* d = docs.add (new Doc (lang)); d->name = name; d->file = file; d->onDisk = file.isNotEmpty() ? text : String(); if (file.isNotEmpty()) d->stamp = juce::File (file).getLastModificationTime(); auto& b = d->box; if (lang == "pd") { d->patchText = text; String e; d->pd = PatchPlug::create (PatchPlug::describe (*patchLanguage ("pd"), "document", {}, true), p.rate(), e); d->pd->load (text, "document", {}, false); d->pane = std::make_unique<PdPane> (*d->pd); addChildComponent (*d->pane); d->pane->show (patchFiles (text)[0].text); if (pat) d->pd->onPoke = [this, d] (const std::vector<int>& path, int box, bool b, float v) { if (const int i = p.patternOf (d->key()); i >= 0) p.engine.patterns->poke (i, path, box, b, v); }; d->pane->onChange = [this, d] (const String& t) { auto files = patchFiles (d->patchText); files[0].text = t; d->patchText = bundle (files); d->pd->load (d->patchText, "document", {}, true); if (pat) { if (runs (d)) play (d); return; } if (p.termOf (d->key()) >= 0) p.playTerm (d->key(), "pd", d->patchText, d->channel >= 0 && p.song().has (d->channel) ? d->channel : -1); }; return d; } b.loadContent (text); b.doc.clearUndoHistory();
        b.onHelp = [this, lang] (const String& w) { showHelp (p, w, lang == "cs" ? 1 : lang == "ck" ? 3 : 0); }; if (lang.isEmpty()) b.names = [this] { return codeNames (p); }; b.onRun = b.onEval = [this] { runNow(); }; b.onPanic = [this] { stopAll(); }; b.addKeyListener (this); addChildComponent (b); return d;
    }
    void fetch() // the documents of the song that is open
    {
        docs.clear(); songWas = p.songsOpened; const auto& m = p.song().master;
        for (auto& x : pat ? m.patterns : m.docs)
        {
            const juce::File f = juce::File::isAbsolutePath (x.file) ? juce::File (x.file) : juce::File(); const bool there = f.existsAsFile() && f.hasFileExtension ("scd;sc;txt;csd;orc;ck;pd"); const auto disk = there ? read (f) : String();
            const bool clean = x.text.hashCode64() == x.saved; auto* d = make (x.name, there && clean ? disk : x.text, there ? x.file : String(), x.lang); d->channel = x.channel; d->setup = x.setup; if (there) d->onDisk = disk; else if (x.file.isNotEmpty()) d->name = f.getFileName(); // a file that is gone: its text is still in the song
        }
        if (docs.isEmpty() && pat) starter ({}); if (docs.isEmpty()) make ("Main", m.notebook.isNotEmpty() ? m.notebook : String::fromUTF8 (kHello)); now = -1; pick (juce::jlimit (0, docs.size() - 1, pat ? m.patternDoc : m.doc));
    }
    static String read (const juce::File& f) { return f.loadFileAsString().replace ("\r\n", "\n"); }
    void pick (int i) { now = juce::jlimit (0, docs.size() - 1, i); for (int k = 0; k < docs.size(); ++k) docs[k]->view().setVisible (k == now); resized(); tabs.show (now); if (auto& v = docs[now]->view(); v.isShowing()) v.grabKeyboardFocus(); }
    void add (const String& lang = {}, const String& called = {}, const String& text = {}) { String n = called; for (auto* d : docs) if (d->name == n) n = {}; for (int k = 1; n.isEmpty(); ++k) { n = "Untitled " + String (k); for (auto* d : docs) if (d->name == n) { n = {}; break; } } { auto* d = make (n, text, {}, lang); if (pat) fresh (d); } pick (docs.size() - 1); keep(); }
    void rename (int i) { if (i < docs.size()) ask ("Document name", {}, docs[i]->name, [me = juce::Component::SafePointer<Terminal> (this), d = docs[i]] (String s) { if (me && me->docs.contains (d) && s.trim().isNotEmpty()) { String n = s.trim(); if (me->pat) { for (auto* x : me->docs) if (x != d && x->key() == n) n << " 2"; if (me->runs (d)) me->p.stopPattern (d->key()); } d->name = n; me->keep(); me->tabs.repaint(); } }); }
    void close (int i)
    {
        if (i < 0 || i >= docs.size()) return; auto* d = docs[i]; const bool loses = d->file.isNotEmpty() ? d->changed() : d->text().containsNonWhitespaceChars();
        auto gone = [me = juce::Component::SafePointer<Terminal> (this), d] { if (! me) return; const int k = me->docs.indexOf (d); if (k < 0) return; auto was = me->now; if (me->pat) me->p.stopPattern (d->key()); else me->p.stopTerm (d->key()); me->docs.remove (k); if (me->docs.isEmpty()) me->make ("Untitled 1", {}); me->pick (k < was ? was - 1 : was); me->keep(); };
        if (! loses) return gone(); pick (i);
        juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::NoIcon, "Close \"" + d->title() + "\"?", d->file.isNotEmpty() ? "Its latest changes are not saved to the file." : "It is not saved as a file, so its code will be gone.", "Close it", "Keep it", this, juce::ModalCallbackFunction::create ([gone] (int ok) { if (ok == 1) gone(); }));
    }
    void load()
    {
        chooser = std::make_unique<juce::FileChooser> ("Open code", juce::File (settings().getValue ("scFolder")), "*.scd;*.sc;*.txt;*.ck;*.csd;*.orc;*.pd");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems, [this] (const juce::FileChooser& c)
        {
            for (auto& f : c.getResults())
            {
                if (! f.existsAsFile()) continue; settings().setValue ("scFolder", f.getParentDirectory().getFullPathName()); int have = -1; for (int k = 0; k < docs.size(); ++k) if (juce::File::isAbsolutePath (docs[k]->file) && juce::File (docs[k]->file) == f) have = k; if (have >= 0) { pick (have); continue; }
                auto* blank = docs[now]->file.isEmpty() && ! docs[now]->text().containsNonWhitespaceChars() ? docs[now] : nullptr; { const String k = f.hasFileExtension ("ck") ? "ck" : f.hasFileExtension ("csd;orc") ? "cs" : f.hasFileExtension ("pd") ? "pd" : ""; make (f.getFileName(), k == "pd" ? patchLanguage ("pd")->gather (read (f), f.getParentDirectory()) : read (f), f.getFullPathName(), k); } if (blank) docs.removeObject (blank); pick (docs.size() - 1);
            }
            keep();
        });
    }
    static String endOf (const Doc* d) { return d->lang == "ck" ? "ck" : d->lang == "cs" ? (d->text().containsIgnoreCase ("<CsoundSyn") ? "csd" : "orc") : d->lang == "pd" ? "pd" : "scd"; }
    void write (Doc* d, juce::File f)
    {
        if (f.getFileExtension().isEmpty()) f = f.withFileExtension (endOf (d)); const auto text = d->text(); if (pat && f.getFileName() != d->key() && runs (d)) p.stopPattern (d->key()); if (! f.replaceWithText (text, false, false, "\n")) return tell ("Not saved", f.getFullPathName());
        d->file = f.getFullPathName(); d->name = f.getFileName(); d->onDisk = text; d->stamp = f.getLastModificationTime(); settings().setValue ("scFolder", f.getParentDirectory().getFullPathName()); keep(); tabs.show (now);
    }
    void save (bool as)
    {
        auto* d = docs[now]; if (! as && d->file.isNotEmpty()) return write (d, juce::File (d->file)); const auto at = d->file.isNotEmpty() ? juce::File (d->file) : juce::File (settings().getValue ("scFolder")).getChildFile (juce::File::createLegalFileName (d->name) + "." + endOf (d));
        chooser = std::make_unique<juce::FileChooser> ("Save this document", at, "*." + endOf (d)); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this, d] (const juce::FileChooser& c) { if (c.getResult() != juce::File() && docs.contains (d)) write (d, c.getResult()); });
    }
    void refreshFiles() // a file changed by another program is read again, unless you have changes of your own
    {
        for (auto* d : docs) { if (d->file.isEmpty()) continue; const juce::File f (d->file); const auto t = f.getLastModificationTime(); if (! f.existsAsFile() || t == d->stamp) continue; d->stamp = t; const auto s = read (f); if (s == d->onDisk) continue; const bool clean = ! d->changed(); d->onDisk = s; if (clean) { if (d->pane) { d->patchText = s; d->pd->load (s, "document", {}, false); d->pane->show (patchFiles (s)[0].text); } else d->box.doc.replaceAllContent (s); } }
        tabs.repaint();
    }
    static Song::CodeText written (const Doc* d) { Song::CodeText x; x.name = d->name; x.lang = d->lang; x.channel = d->channel; x.setup = d->setup; x.file = d->file; x.text = d->text(); x.saved = d->file.isNotEmpty() ? d->onDisk.hashCode64() : 0; return x; }

    // ---- the Patterns window: the same editor, with what a pattern needs
    void play (Doc* d) { keep(); p.playPattern (written (d)); tabs.repaint(); }
    void change (const std::function<void (Song::PatternSetup&)>& f) { f (docs[now]->setup); keep(); showSetup(); }
    void fresh (Doc* d) { d->channel = p.song().has (p.ui.track) ? p.ui.track : p.song().layout.front(); d->setup.inst = p.ui.inst < (int) p.song().instruments.size() && p.song().instruments[(size_t) p.ui.inst] ? p.ui.inst : -1; }
    void starter (const String& lang) { for (auto& e : patternExamples()) if (e.lang == lang) { fresh (make (freeName (e.name), e.text, {}, lang)); return; } }
    String freeName (String n) const { const String base = n; for (int k = 2;; ++k) { bool have = false; for (auto* d : docs) have |= d->key() == n; if (! have) return n; n = base + " " + String (k); } }
    bool untouched (const Doc* d) const { if (d->file.isNotEmpty()) return false; const auto t = d->text().trim(); if (t.isEmpty()) return true; for (auto& e : patternExamples()) if (e.lang == d->lang && e.text.trim() == t) return true; return false; }
    void example (const PatternExample& e, bool here) // here: in place of this one, if there is nothing of yours in it
    {
        auto* old = docs[now]; const bool swap = here && untouched (old); const auto setup = old->setup; const int channel2 = old->channel; if (swap && runs (old)) p.stopPattern (old->key()); auto* d = make (freeName (e.name), e.text, {}, e.lang); fresh (d); if (swap) { d->setup = setup; d->channel = channel2; docs.move (docs.size() - 1, now); docs.removeObject (old); } pick (docs.indexOf (d)); keep(); showSetup();
    }
    void patternMenu (juce::Component& by, bool here)
    {
        PopupMenu m; auto me = juce::Component::SafePointer<Terminal> (this); m.addSectionHeader (here ? "This pattern in" : "New pattern in"); static const char* const langs[] = { "", "pd", "cs", "ck" }; static const char* const blanks[] = { "Pbind(\n\t\\degree, Pseq([0], inf),\n\t\\dur, 1\n)\n", "#N canvas 200 200 600 360 12;\n#X obj 20 40 r tl-bang;\n#X msg 20 80 60;\n#X obj 20 120 makenote 100 200;\n#X obj 20 160 noteout;\n#X connect 0 0 1 0;\n#X connect 1 0 2 0;\n#X connect 2 0 3 0;\n#X connect 2 1 3 1;\n", "instr bang\n  noteondur2 1, 60, 100, 0.2\nendin\n", "Part p;\nwhile (true) p.step(60, 0.8, 1);\n" };
        for (int i = 0; i < 4; ++i) { PopupMenu q; const String l (langs[i]); q.addItem ("Blank", [me, l, here, b = String (blanks[i])] { if (me) me->example ({ l, "Pattern", b }, here); }); q.addSeparator(); for (auto& e : patternExamples()) if (e.lang == l) q.addItem (e.name, [me, &e, here] { if (me) me->example (e, here); }); m.addSubMenu (i == 0 ? "SuperCollider" : i == 1 ? "Pure Data" : i == 2 ? "Csound" : "ChucK", q); } m.showMenuAsync (PopupMenu::Options().withTargetComponent (by));
    }
    static String beatsText (float b) { return b == 4 ? String ("bar") : b == 1 ? String ("beat") : b > 4 ? String (juce::roundToInt (b / 4)) + " bars" : b > 1 ? String (juce::roundToInt (b)) + " beats" : "1/" + String (juce::roundToInt (4 / b)); }
    String placeText (int c) const { return c < 0 || c == kMaster ? String ("Master") : String (p.song().posOf (c) + 1) + " " + p.song().tracks[(size_t) c].name; }
    void patternButtons()
    {
        for (juce::Component* c : { (juce::Component*) &langB, (juce::Component*) &bangB, (juce::Component*) &bangWhen, (juce::Component*) &plays, (juce::Component*) &syncB, (juce::Component*) &ownB, (juce::Component*) &bpmBox, (juce::Component*) &ratioB, (juce::Component*) &recB, (juce::Component*) &recWhat, (juce::Component*) &says }) addAndMakeVisible (c);
        langB.setTooltip ("The language of this pattern. Another one begins with an example. What you wrote yourself stays in its own tab"); langB.onClick = [this] { patternMenu (langB, true); };
        bangB.setColour (juce::TextButton::buttonColourId, col::inst.withMultipliedBrightness (0.55f));
        bangB.setTooltip ("Sends the pattern a bang. In SuperCollider it runs ~bang or starts the pattern again, in Pure Data it comes out of [r tl-bang], in Csound it starts instr bang, in ChucK it wakes TL.bang() => now. A pattern that does not play yet is started  (Ctrl+B)"); bangB.setTriggeredOnMouseDown (true); bangB.onClick = [this] { keep(); p.bangPattern (written (docs[now])); };
        bangWhen.setTooltip ("When a bang comes: from the button at once or in time, by itself every so many beats of this pattern's clock, or from the notes of a channel"); bangWhen.onClick = [this] { bangMenu(); };
        plays.setTooltip ("The instrument that this pattern plays: a sample, synth, drum rack, piano or plug-in of this song"); plays.onClick = [this]
        {
            PopupMenu m; auto me = juce::Component::SafePointer<Terminal> (this); const int is = docs[now]->setup.inst; auto put = [me] (int i) { if (me) me->change ([i] (auto& s) { s.inst = i; }); }; m.addItem ("The instrument that is selected", true, is < 0, [put] { put (-1); }); m.addSeparator(); const auto& all2 = p.song().instruments; for (int i = 0; i < (int) all2.size(); ++i) if (all2[(size_t) i]) m.addItem (String (i).paddedLeft ('0', 2) + "  " + all2[(size_t) i]->name, true, is == i, [put, i] { put (i); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (plays));
        };
        syncB.setTooltip ("Whose tempo this pattern follows: the master's, or that of a channel with a clock of its own"); syncB.onClick = [this] { PopupMenu m; auto me = juce::Component::SafePointer<Terminal> (this); const int is = p.song().has (docs[now]->setup.clock) ? docs[now]->setup.clock : (int) kMaster; auto put = [me] (int c) { if (me) me->change ([c] (auto& s) { s.clock = c; }); }; m.addSectionHeader ("Follow the tempo of"); m.addItem ("Master", true, is == kMaster, [put] { put (kMaster); }); m.addSeparator(); for (int t : p.song().layout) m.addItem (placeText (t) + "   " + String (p.clockBpm (t), 1), true, is == t, [put, t] { put (t); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (syncB)); };
        ownB.setTooltip ("On: this pattern has a BPM of its own, which you can drag while it plays. It stays tied to what it is synced to: when that gets faster, so does this"); ownB.onClick = [this] { change ([] (auto& s) { s.vary = ! s.vary; }); };
        bpmBox.setTooltip ("Drag or scroll to change the speed while it plays. Double-click to type"); bpmBox.onChange = [this] (double v) { const double base = p.clockBpm (docs[now]->setup.clock); if (base > 0) change ([&] (auto& s) { s.vary = true; s.ratio = (float) juce::jlimit (0.01, 100.0, v / base); }); };
        ratioB.setTooltip ("Its speed as a ratio to what it is synced to"); ratioB.onClick = [this] { PopupMenu m; auto me = juce::Component::SafePointer<Terminal> (this); static const int r[][2] = { { 1, 4 }, { 1, 3 }, { 1, 2 }, { 2, 3 }, { 3, 4 }, { 4, 5 }, { 1, 1 }, { 5, 4 }, { 4, 3 }, { 3, 2 }, { 5, 3 }, { 7, 4 }, { 2, 1 }, { 3, 1 }, { 4, 1 } }; for (auto& x : r) m.addItem (String (x[0]) + ":" + String (x[1]), true, std::abs (docs[now]->setup.speed() - (double) x[0] / x[1]) < 0.0005, [me, a = x[0], b = x[1]] { if (me) me->change ([=] (auto& s) { s.vary = a != b; s.ratio = (float) a / (float) b; }); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (ratioB)); };
        recB.setTooltip ("Records what this pattern plays onto its channel: its notes into the grid, its sound into the twinlane, or both. It begins at the start of a pattern of the song and ends on the end of one. Then the pattern stops and the grid plays it"); recB.onClick = [this] { keep(); if (p.patternRecording()) return p.stopPatternRecord(); if (const auto why = p.recordPatterns ({ written (docs[now]) }); why.isNotEmpty()) tell ("Not recorded", why); };
        recWhat.setTooltip ("What Record keeps, and for how long"); recWhat.onClick = [this] { recordMenu(); }; says.setFont (sans (13)); says.setColour (juce::Label::textColourId, col::dim); says.setMinimumHorizontalScale (0.8f);
    }
    void bangMenu()
    {
        PopupMenu m; auto me = juce::Component::SafePointer<Terminal> (this); const auto s = docs[now]->setup; auto put = [me] (float b) { return [me, b] { if (me) me->change ([b] (auto& q) { q.bang = b; }); }; };
        m.addSectionHeader ("The Bang button"); m.addItem ("At once", true, s.bang == 0, put (0)); for (float b : { 0.25f, 1.0f, 4.0f }) m.addItem ("On the next " + (b == 1 ? String ("beat") : b == 4 ? String ("bar") : beatsText (b)), true, s.bang == -b, put (-b)); m.addSectionHeader ("By itself, every"); for (float b : { 0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 8.0f, 16.0f }) m.addItem (beatsText (b), true, s.bang == b, put (b));
        PopupMenu c; auto from = [me] (int t) { return [me, t] { if (me) me->change ([t] (auto& q) { q.bangFrom = t; }); }; }; c.addItem ("None", true, ! p.song().has (s.bangFrom), from (-1)); c.addSeparator(); for (int t : p.song().layout) c.addItem (placeText (t), t != p.patternChannel (written (docs[now])), s.bangFrom == t, from (t)); m.addSeparator(); m.addSubMenu ("Also from each note of channel", c); m.showMenuAsync (PopupMenu::Options().withTargetComponent (bangWhen));
    }
    void recordMenu()
    {
        PopupMenu m; auto me = juce::Component::SafePointer<Terminal> (this); const auto s = docs[now]->setup; auto what = [me] (int k) { return [me, k] { if (me) me->change ([k] (auto& q) { q.record = k; }); }; }; auto how = [me] (int k) { return [me, k] { if (me) me->change ([k] (auto& q) { q.rounds = k; }); }; };
        m.addItem ("Notes, into the grid (MIDI)", true, s.record == 1, what (1)); m.addItem ("Sound, into the twinlane (audio)", true, s.record == 2, what (2)); m.addItem ("Both", true, s.record == 3, what (3)); m.addSectionHeader ("For"); m.addItem ("One pattern of the song", true, s.rounds == 1, how (1)); for (int k : { 2, 4, 8 }) m.addItem (String (k) + " patterns", true, s.rounds == k, how (k)); m.addItem ("The whole song", true, s.rounds == 0, how (0)); m.addItem ("Until I press it again", true, s.rounds == -1, how (-1));
        m.addSeparator(); m.addItem ("Keep the notes that are there", true, s.keep, [me] { if (me) me->change ([] (auto& q) { q.keep = ! q.keep; }); }); int n = 0; for (auto* d : docs) n += runs (d); m.addItem ("Record all that play (" + String (n) + ")", n > 0 && ! p.patternRecording(), false, [me] { if (! me) return; me->keep(); std::vector<Song::CodeText> v; for (auto* d : me->docs) if (me->runs (d)) v.push_back (written (d)); if (const auto why = me->p.recordPatterns (v); why.isNotEmpty()) tell ("Not recorded", why); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (recWhat));
    }
    void showSetup() // what the buttons say. Called often
    {
        const auto* d = docs[now]; const auto& s = d->setup; const auto& all2 = p.song().instruments; auto text = [] (juce::Button& b, const String& t) { if (b.getButtonText() != t) b.setButtonText (t); }; const int c = p.patternChannel (written (d)), clock = p.song().has (s.clock) ? s.clock : (int) kMaster, state = p.patternState (d->key()); const double base = p.clockBpm (clock);
        text (langB, d->lang == "pd" ? "Pure Data" : d->lang == "cs" ? "Csound" : d->lang == "ck" ? "ChucK" : "SuperCollider"); text (run, state == PatternRack::queued ? "Starts..." : state == PatternRack::armed ? "Waits for Play" : runs (d) ? "Run again" : "Run  (Ctrl+Enter)"); halt.setEnabled (runs (d)); text (to, "To: " + placeText (c)); text (plays, "Plays: " + (s.inst >= 0 && s.inst < (int) all2.size() && all2[(size_t) s.inst] ? String (s.inst).paddedLeft ('0', 2) + " " + all2[(size_t) s.inst]->name : String ("the selected one")));
        text (bangWhen, (s.bang > 0 ? "every " + beatsText (s.bang) : s.bang < 0 ? "on the " + (s.bang == -1 ? String ("beat") : s.bang == -4 ? String ("bar") : beatsText (-s.bang)) : String ("at once")) + (p.song().has (s.bangFrom) ? " + ch " + String (p.song().posOf (s.bangFrom) + 1) : String())); text (syncB, "Sync: " + placeText (clock)); ownB.setToggleState (s.vary, juce::dontSendNotification); if (! bpmBox.isMouseButtonDown()) bpmBox.set (base * s.speed()); bpmBox.setAlpha (s.vary ? 1.0f : 0.6f); text (ratioB, "x " + String (s.speed(), std::abs (s.speed() - std::round (s.speed() * 100) / 100) < 1.0e-4 ? 2 : 3));
        const auto bangs = p.patternBangs (d->key()); if (bangs != bangsWere) { bangsWere = bangs; lit = 3; } bangB.setToggleState (lit > 0 && --lit >= 0, juce::dontSendNotification); recB.setToggleState (p.patternRecording(), juce::dontSendNotification); text (recB, p.patternRecording() ? "Stop recording" : "Record"); text (recWhat, String (s.record == 1 ? "notes" : s.record == 2 ? "audio" : "notes + audio") + (s.rounds == 0 ? ", song" : s.rounds < 0 ? ", free" : ", " + String (s.rounds) + "x"));
        auto e = p.patternError (d->key()); if (e.isEmpty() && p.patternTrouble.first == d->key()) e = p.patternTrouble.second; const auto t = e.isNotEmpty() ? e : p.patternRecordText(); says.setColour (juce::Label::textColourId, e.isNotEmpty() ? col::rec : p.patternRecording() ? col::text : col::dim); says.setText (t, juce::dontSendNotification); says.setTooltip (t);
    }
    void keep() // into the song
    {
        if (songWas != p.songsOpened) return; std::vector<Song::CodeText> v; for (auto* d : docs) v.push_back (written (d)); if (pat) { const auto& m2 = p.song().master; if (v != m2.patterns || now != m2.patternDoc) p.edit ([&] (Song& s) { s.master.patterns = v; s.master.patternDoc = now; }, false); return; }
        const auto& m = p.song().master; if (v != m.docs || now != m.doc) p.edit ([&] (Song& s) { s.master.docs = v; s.master.doc = now; s.master.notebook = {}; }, false);
    }

    void go (const String& c) { if (! c.containsNonWhitespaceChars()) return; if (p.code.state != CodeBridge::ready) { waiting = c; if (p.code.state != CodeBridge::starting) p.startCode(); return; } waiting = {}; keep(); const int ch = channel(); if (ch < 0) p.code.eval (c); else p.code.eval (c, ch); }
    int channel() const { const int c = now >= 0 && now < docs.size() ? docs[now]->channel : -1; return c >= 0 && p.song().has (c) ? c : -1; } // a track that is gone: the master
    String channelText (int c) const { return c < 0 ? String ("Master") : String (p.song().posOf (c) + 1) + "  " + p.song().tracks[(size_t) c].name; }
    void toMenu()
    {
        PopupMenu m; const int is = pat ? p.patternChannel (written (docs[now])) : channel(); auto put = [me = juce::Component::SafePointer<Terminal> (this)] (int c) { if (me) { me->docs[me->now]->channel = c; me->keep(); } }; m.addSectionHeader (pat ? "Play this pattern on" : "Play this document into"); if (! pat) m.addItem ("Master", true, is < 0, [put] { put (-1); }); m.addSeparator(); for (int t : p.song().layout) m.addItem (channelText (t), true, is == t, [put, t] { put (t); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (to));
    }
    bool keyPressed (const juce::KeyPress& k, juce::Component*) override
    {
        const auto m = k.getModifiers(); if (! m.isCommandDown()) return false; const int c = k.getKeyCode() >= 'a' && k.getKeyCode() <= 'z' ? k.getKeyCode() - 32 : k.getKeyCode();
        if (pat && c == 'B') bangB.onClick(); else if (pat && (c == 'N' || c == 'T')) addMenu(); else if (c == 'N' || c == 'T') add(); else if (c == 'O') load(); else if (c == 'S') save (m.isShiftDown()); else if (c == 'W') close (now); else if (c == juce::KeyPress::tabKey || c == juce::KeyPress::pageDownKey || c == juce::KeyPress::pageUpKey) { const bool back = c == juce::KeyPress::pageUpKey || (c == juce::KeyPress::tabKey && m.isShiftDown()); pick ((now + (back ? docs.size() - 1 : 1)) % docs.size()); } else return false; return true;
    }
    void timerCallback() override
    {
        if (songWas != p.songsOpened) fetch(); log.show (p); if (pat) { showSetup(); if (++n % 45 == 0) { refreshFiles(); keep(); } if (n % 8 == 0) tabs.repaint(); return; } sound.setButtonText (p.terminalOff ? "Off" : "On"); sound.setToggleState (! p.terminalOff, juce::dontSendNotification); const auto s = p.code.state; if (s == CodeBridge::ready && waiting.isNotEmpty()) go (waiting); else if (s == CodeBridge::missing || s == CodeBridge::failed) waiting = {};
        showSampling (p, sampleB, sampleHow); to.setButtonText ("To: " + channelText (channel())); to.setColour (Btn::textColourOffId, channel() < 0 ? col::text : col::inst); run.setButtonText (waiting.isNotEmpty() ? "Runs when ready" : "Run  (Ctrl+Enter)"); { const auto* d = docs[now]; const bool own = d->lang.isNotEmpty(), wantPower = ! own && s != CodeBridge::ready; if (power.isVisible() != wantPower || halt.isVisible() != own) { power.setVisible (wantPower); halt.setVisible (own); all.setVisible (! own); synths.setVisible (! own); resized(); } if (own) { const bool on = p.termOf (d->key()) >= 0; run.setButtonText (on ? "Run again" : "Run  (Ctrl+Enter)"); halt.setEnabled (on); if (on != wasOn) { wasOn = on; tabs.repaint(); } } } power.setEnabled (s != CodeBridge::starting); power.setButtonText (s == CodeBridge::starting ? "Starting..." : s == CodeBridge::missing ? "SuperCollider was not found. Look again" : "Start SuperCollider"); if (++n % 45 == 0) { refreshFiles(); keep(); }
    }
    void layPatterns()
    {
        auto r = getLocalBounds().reduced (8); auto line = [&] { return r.removeFromTop (34).withTrimmedBottom (6); }; auto row = [] (Rectangle<int> t, std::initializer_list<std::pair<juce::Component*, int>> all2) { int want = 0; for (auto& x : all2) want += x.second + 4; const double k = std::min (1.0, (double) t.getWidth() / want); for (auto& x : all2) { x.first->setBounds (t.removeFromLeft ((int) (x.second * k))); t.removeFromLeft (4); } };
        row (line(), { { &langB, 104 }, { &run, 124 }, { &halt, 52 }, { &bangB, 86 }, { &bangWhen, 112 }, { &to, 150 }, { &plays, 220 } }); row (line(), { { &syncB, 150 }, { &ownB, 78 }, { &bpmBox, 116 }, { &ratioB, 66 }, { &recB, 116 }, { &recWhat, 122 }, { &says, 250 } }); auto tr = r.removeFromTop (26); for (auto* b : { &help, &saveB, &open }) { b->setBounds (tr.removeFromRight (46).withTrimmedBottom (2)); tr.removeFromRight (4); } stop.setBounds (tr.removeFromRight (112).withTrimmedBottom (2)); tr.removeFromRight (4); tabs.setBounds (tr);
        for (auto* b : { &sound, &synths, &power, &all, &clear, &sampleB, &sampleHow }) b->setVisible (false); auto l = r.removeFromBottom (r.getHeight() / 4); r.removeFromBottom (6); if (now >= 0 && now < docs.size()) docs[now]->view().setBounds (r); log.setBounds (l);
    }
    void resized() override { if (pat) return layPatterns(); auto r = getLocalBounds().reduced (8); auto t = r.removeFromTop (32).withTrimmedBottom (6); auto put = [&] (juce::Component& c, int w) { c.setBounds (t.removeFromLeft (w)); t.removeFromLeft (4); }; put (run, 124); if (halt.isVisible()) put (halt, 62); else put (all, 62); put (to, 130); put (sound, 40); put (stop, 118); put (clear, 72); put (open, 52); put (saveB, 52); if (synths.isVisible()) put (synths, 92); put (help, 52); auto tr = r.removeFromTop (26); if (power.isVisible()) power.setBounds (tr.removeFromRight (290).withTrimmedBottom (2)); sampleHow.setBounds (tr.removeFromRight (108).withTrimmedBottom (2)); tr.removeFromRight (4); sampleB.setBounds (tr.removeFromRight (92).withTrimmedBottom (2)); tr.removeFromRight (6); tabs.setBounds (tr); auto l = r.removeFromBottom (r.getHeight() * 2 / 5); r.removeFromBottom (6); if (now >= 0 && now < docs.size()) docs[now]->view().setBounds (r); log.setBounds (l); }
    void paint (juce::Graphics& g) override { g.fillAll (col::panel); }
    Processor& p; const bool pat; /* the Patterns window */ juce::OwnedArray<Doc> docs; Btn langB { "", col::code }, bangB { "BANG", col::inst }, bangWhen { "" }, plays { "" }, syncB { "" }, ownB { "Own BPM", col::code }, ratioB { "" }, recB { "Record", col::rec }, recWhat { "" }; NumberBox bpmBox { "BPM", 1, 999, 1, 1 }; juce::Label says; juce::uint32 bangsWere = 0; int lit = 0; int now = 0, songWas = 0; Tabs tabs { *this }; LogBox log; Btn run { "Run  (Ctrl+Enter)", col::code }, all { "Run all" }, stop { "Stop all  (Ctrl+.)" }, sound { "On", col::code }, halt { "Stop" }, sampleB { "Record", col::rec }, sampleHow { "" }, clear { "Clear log" }, open { "Open" }, saveB { "Save" }, synths { "Workstation" }, help { "Help" }, power { "" }, to { "" }; std::unique_ptr<juce::FileChooser> chooser; int n = 0; bool wasOn = false; String waiting; // pressed before SuperCollider was up
};
// Record in the code windows: the sound of the code as a sample. Both windows share the settings.
static int sampleBars() { return juce::jlimit (0, 32, settings().getIntValue ("codeBars", 0)); }
void sampleButtons (Processor& p, juce::TextButton& rec, juce::TextButton& how, std::function<int()> channel, std::function<String()> name, std::function<void()> run)
{
    rec.setTooltip ("Records what code plays into this channel, before its effects, as a new sample. If nothing sounds yet it runs the code, and the sample starts with the first sound. Press again to stop"); how.setTooltip ("How long the sample is, and where it goes");
    rec.onClick = [&p, channel, name, run] { if (const auto why = p.sampleCode (channel(), sampleBars(), settings().getBoolValue ("codeToPad"), name(), run); why.isNotEmpty()) tell ("Not recorded", why); };
    how.onClick = [&p, &how] { PopupMenu m; m.addSectionHeader ("Record for"); for (int b : { 0, 1, 2, 4, 8, 16, 32 }) m.addItem (b == 0 ? String ("Until I press Stop") : String (b) + (b == 1 ? " bar, exactly" : " bars, exactly"), true, sampleBars() == b, [b] { settings().setValue ("codeBars", b); }); const bool pad = settings().getBoolValue ("codeToPad"); m.addSectionHeader ("Keep it as"); m.addItem ("A new instrument", true, ! pad || ! p.padChosen(), [] { settings().setValue ("codeToPad", false); }); m.addItem (p.padChosen() ? "The selected drum pad" : "The selected drum pad  (choose a drum rack first)", p.padChosen(), pad && p.padChosen(), [] { settings().setValue ("codeToPad", true); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (how)); };
}
void showSampling (Processor& p, juce::TextButton& rec, juce::TextButton& how)
{
    const bool on = p.samplingCode(), waits = on && (p.rec.state == Processor::recWaiting || p.engine.captureBeats > 0); rec.setButtonText (! on ? String ("Record") : waits ? String ("Waits...") : "Stop  " + String (p.recordedSeconds(), 1) + " s"); rec.setToggleState (on, juce::dontSendNotification); rec.setEnabled (on || p.rec.state == Processor::recIdle); const int b = sampleBars(); how.setButtonText ((b == 0 ? String ("Until Stop") : String (b) + (b == 1 ? " bar" : " bars")) + (settings().getBoolValue ("codeToPad") && p.padChosen() ? ", pad" : ""));
}
juce::Component* makeTerminal (Processor& p) { return new Terminal (p, false); }
juce::Component* makePatterns (Processor& p) { return new Terminal (p, true); }
