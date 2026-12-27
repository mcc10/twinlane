#include "Editor.h"
#include "BinaryData.h"
#include "PdEdit.h"
using namespace tl; using juce::String; using juce::PopupMenu; using juce::Rectangle; using juce::Colour;

// The main SuperCollider terminal, playing into the master channel. Its documents are tabs, as in the SuperCollider IDE.
// They are kept in the song. One that came from a file, or was saved to one, also belongs to that file.
static const char* const kHello = "// A full SuperCollider terminal. It plays into the master channel, or the one you choose under To.\n// Ctrl+Enter runs the selection, the ( block ) around the cursor, or the line.\n// On a comment or an empty line it runs the next code below.\n// Ctrl+.  stops all code.   SoundIn.ar([0, 1]) is your audio input.\n// Ctrl+N makes a new document, Ctrl+O opens a file, Ctrl+S saves.\n\n{ SinOsc.ar([220, 221], 0, 0.1) }.play;\n\n(\nPbind(\n\t\\instrument, \\cc_bass, \\scale, Scale.minor, \\octave, 3,\n\t\\degree, Pseq([0, 3, 4, 7], inf), \\dur, 0.5\n).play;\n)\n";

struct Terminal : juce::Component, juce::Timer, juce::KeyListener
{
    struct Doc // an open document
    {
        explicit Doc (const String& l) : lang (l), box (l == "cs" ? CodeBox::cs : l == "ck" ? CodeBox::ck : CodeBox::sc) {}
        const String lang; String name, file, onDisk, patchText; int channel = -1; juce::Time stamp; CodeBox box; std::unique_ptr<PatchPlug> pd; std::unique_ptr<PdPane> pane; // a Pure Data document is the patch itself
        String text() const { return lang == "pd" ? patchText : box.doc.getAllContent(); } juce::Component& view() { return pane ? (juce::Component&) *pane : box; } bool changed() const { return file.isNotEmpty() && text() != onDisk; } String key() const { return title(); }
        String title() const { return file.isNotEmpty() ? juce::File (file).getFileName() : name; }
    };
    struct Tabs : juce::Component, juce::SettableTooltipClient
    {
        explicit Tabs (Terminal& q) : t (q) {}
        int wide (int i) const { return juce::jlimit (70, 220, juce::GlyphArrangement::getStringWidthInt (sans (13), t.docs[i]->title()) + (t.docs[i]->lang.isEmpty() ? 46 : 70)); }
        Rectangle<int> box (int i) const { int x = -shift; for (int k = 0; k < i; ++k) x += wide (k) + 2; return { x, 0, i < t.docs.size() ? wide (i) : 28, getHeight() }; } // the one after the last is the +
        int at (juce::Point<int> q) const { for (int i = 0; i <= t.docs.size(); ++i) if (box (i).contains (q)) return i; return -1; }
        void resized() override { shift = 0; if (t.now >= 0 && t.now < t.docs.size()) show (t.now); }
        void show (int i) { if (getWidth() < 1) return; const auto b = box (i); if (b.getX() < 0) shift += b.getX(); else if (const int over = std::min (b.getRight() + 30, box (t.docs.size()).getRight()) - getWidth(); over > 0) shift += over; shift = std::max (0, std::min (shift, box (t.docs.size()).getRight() + shift - getWidth())); repaint(); }
        void paint (juce::Graphics& g) override
        {
            for (int i = 0; i < t.docs.size(); ++i)
            {
                auto b = box (i); const bool on = i == t.now; g.setColour (on ? col::raised : col::bg); g.fillRect (b); if (t.p.termOf (t.docs[i]->key()) >= 0) { g.setColour (col::now); g.fillRect (b.withTop (b.getBottom() - 3)); } if (on) { g.setColour (col::code); g.fillRect (b.removeFromTop (2)); }
                auto x = b.removeFromRight (22); g.setFont (sans (13)); g.setColour (on ? col::text : col::dim); if (const auto& l = t.docs[i]->lang; l.isNotEmpty()) { auto z = b.removeFromLeft (30).withTrimmedLeft (6).withSizeKeepingCentre (22, 15); g.setColour (l == "pd" ? Colour (0xff3f7fd0) : l == "cs" ? Colour (0xffb5542c) : Colour (0xff8a4fc0)); g.fillRoundedRectangle (z.toFloat(), 2.5f); g.setColour (juce::Colours::white); g.setFont (sans (10.5f, true)); g.drawText (l == "cs" ? "Cs" : l == "ck" ? "Ck" : "Pd", z, juce::Justification::centred); g.setColour (on ? col::text : col::dim); g.setFont (sans (13)); } g.drawText (t.docs[i]->title(), b.withTrimmedLeft (t.docs[i]->lang.isEmpty() ? 10 : 4), juce::Justification::centredLeft);
                const auto c = x.toFloat().withSizeKeepingCentre (8, 8); if (t.docs[i]->changed() && over != i) { g.setColour (col::inst); g.fillEllipse (c); } else { g.setColour (over == i ? col::text : col::dim.withAlpha (0.6f)); g.drawLine ({ c.getTopLeft(), c.getBottomRight() }, 1.4f); g.drawLine ({ c.getTopRight(), c.getBottomLeft() }, 1.4f); }
            }
            g.setColour (col::dim); g.setFont (sans (18)); g.drawText ("+", box (t.docs.size()), juce::Justification::centred);
        }
        void mouseMove (const juce::MouseEvent& e) override { const int i = at (e.getPosition()); if (i != over) { over = i; setTooltip (i >= 0 && i < t.docs.size() ? (t.docs[i]->file.isNotEmpty() ? t.docs[i]->file + (t.docs[i]->changed() ? "  (not saved)" : "") : String ("Kept in the song. Double-click to rename, Ctrl+S to save it as a file")) : i == t.docs.size() ? String ("New document  (Ctrl+N)") : String()); repaint(); } }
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

    explicit Terminal (Processor& q) : p (q)
    {
        for (juce::Component* c : { (juce::Component*) &tabs, (juce::Component*) &log, (juce::Component*) &run, (juce::Component*) &all, (juce::Component*) &stop, (juce::Component*) &sound, (juce::Component*) &clear, (juce::Component*) &open, (juce::Component*) &saveB, (juce::Component*) &synths, (juce::Component*) &power, (juce::Component*) &help, (juce::Component*) &to, (juce::Component*) &halt }) addAndMakeVisible (c);
        sound.setTooltip ("Silences what this terminal plays. It runs on unheard and comes back in its place. Clips are not touched"); sound.onClick = [this] { p.setTerminalOff (! p.terminalOff); }; help.setTooltip ("Or put the cursor on a word and press Ctrl+D"); help.onClick = [this] { if (docs[now]->lang == "ck") { juce::URL ("https://chuck.stanford.edu/doc/reference/ugens.html").launchInDefaultBrowser(); return; } showHelp (p, {}, docs[now]->lang == "cs" ? 1 : docs[now]->lang == "pd" ? 2 : 0); }; open.setTooltip ("Opens files, each in its own tab  (Ctrl+O)"); saveB.setTooltip ("Saves this document as a file  (Ctrl+S, or Ctrl+Shift+S for a new name). All documents are also kept in the song");
        to.setTooltip ("The channel this document plays into: through its fader and effects, and in its tempo. Each document has its own. What plays already stays where it is"); to.onClick = [this] { toMenu(); };
        run.onClick = [this] { runNow(); }; all.onClick = [this] { if (docs[now]->lang.isNotEmpty()) return runNow(); go (box().doc.getAllContent()); }; stop.onClick = [this] { stopAll(); }; halt.setTooltip ("Stops this document. The others play on"); halt.onClick = [this] { p.stopTerm (docs[now]->key()); tabs.repaint(); }; clear.onClick = [this] { p.code.log.clear(); ++p.code.logCount; };
        synths.setTooltip ("Opens the synth workstation: instruments with sliders, presets, morphing and a step sequencer. It is a SuperCollider file, workstation.scd, so you can change it");
        synths.onClick = [this]
        {
            const auto f = settings().getFile().getSiblingFile ("workstation.scd"); if (! f.existsAsFile()) f.replaceWithData (BinaryData::workstation_scd, (size_t) BinaryData::workstation_scdSize); // your own changes to it stay
            go ("\"" + f.getFullPathName().replaceCharacter ('\\', '/') + "\".load;");
        };
        power.onClick = [this] { if (p.code.state == CodeBridge::failed) p.code.shutdown(); p.startCode(); }; open.onClick = [this] { load(); }; saveB.onClick = [this] { save (false); };
        fetch(); if (p.code.state != CodeBridge::ready && docs[now]->lang.isEmpty()) p.startCode(); startTimerHz (15);
    }
    ~Terminal() override { keep(); }
    CodeBox& box() { return docs[now]->box; }

    // ---- documents
    void stopAll() { p.stopTerm(); if (p.code.state == CodeBridge::ready) p.code.eval ("CmdPeriod.run"); tabs.repaint(); }
    void runNow() { auto* d = docs[now]; if (d->lang.isEmpty()) return go (box().block()); if (! d->text().containsNonWhitespaceChars()) return; if (d->lang != "pd") box().block(); keep(); p.playTerm (d->key(), d->lang, d->text(), channel()); tabs.repaint(); }
    void addMenu()
    {
        PopupMenu m; auto me = juce::Component::SafePointer<Terminal> (this); m.addSectionHeader ("New document in"); m.addItem ("SuperCollider   (Ctrl+N)", [me] { if (me) me->add(); }); for (auto& l : patchLanguages()) if (l.blocks) { PopupMenu e; e.addItem ("Blank", [me, k = l.key, t = l.blankBlock] { if (me) me->add (k, {}, t); }); e.addSeparator(); PopupMenu live; for (auto& q : l.blocks()) (q.effect ? live : e).addItem (q.name, [me, k = l.key, q] { if (me) me->add (k, q.name, q.text); }); e.addSeparator(); e.addSubMenu ("Effects, for your audio input", live); m.addSubMenu (l.name, e); } m.showMenuAsync (PopupMenu::Options());
    }
    Doc* make (const String& name, const String& text, const String& file = {}, const String& lang = {})
    {
        auto* d = docs.add (new Doc (lang)); d->name = name; d->file = file; d->onDisk = file.isNotEmpty() ? text : String(); if (file.isNotEmpty()) d->stamp = juce::File (file).getLastModificationTime(); auto& b = d->box; if (lang == "pd") { d->patchText = text; String e; d->pd = PatchPlug::create (PatchPlug::describe (*patchLanguage ("pd"), "document", {}, true), p.rate(), e); d->pd->load (text, "document", {}, false); d->pane = std::make_unique<PdPane> (*d->pd); addChildComponent (*d->pane); d->pane->show (patchFiles (text)[0].text); d->pane->onChange = [this, d] (const String& t) { auto files = patchFiles (d->patchText); files[0].text = t; d->patchText = bundle (files); d->pd->load (d->patchText, "document", {}, true); if (p.termOf (d->key()) >= 0) p.playTerm (d->key(), "pd", d->patchText, d->channel >= 0 && p.song().has (d->channel) ? d->channel : -1); }; return d; } b.loadContent (text); b.doc.clearUndoHistory();
        b.onHelp = [this, lang] (const String& w) { if (lang == "ck") return help.onClick(); showHelp (p, w, lang == "cs" ? 1 : 0); }; if (lang.isEmpty()) b.names = [this] { return codeNames (p); }; b.onRun = b.onEval = [this] { runNow(); }; b.onPanic = [this] { stopAll(); }; b.addKeyListener (this); addChildComponent (b); return d;
    }
    void fetch() // the documents of the song that is open
    {
        docs.clear(); songWas = p.songsOpened; const auto& m = p.song().master;
        for (auto& x : m.docs)
        {
            const juce::File f = juce::File::isAbsolutePath (x.file) ? juce::File (x.file) : juce::File(); const bool there = f.existsAsFile() && f.hasFileExtension ("scd;sc;txt;csd;orc;ck;pd"); const auto disk = there ? read (f) : String();
            const bool clean = x.text.hashCode64() == x.saved; auto* d = make (x.name, there && clean ? disk : x.text, there ? x.file : String(), x.lang); d->channel = x.channel; if (there) d->onDisk = disk; else if (x.file.isNotEmpty()) d->name = f.getFileName(); // a file that is gone: its text is still in the song
        }
        if (docs.isEmpty()) make ("Main", m.notebook.isNotEmpty() ? m.notebook : String::fromUTF8 (kHello)); now = -1; pick (juce::jlimit (0, docs.size() - 1, m.doc));
    }
    static String read (const juce::File& f) { return f.loadFileAsString().replace ("\r\n", "\n"); }
    void pick (int i) { now = juce::jlimit (0, docs.size() - 1, i); for (int k = 0; k < docs.size(); ++k) docs[k]->view().setVisible (k == now); resized(); tabs.show (now); if (auto& v = docs[now]->view(); v.isShowing()) v.grabKeyboardFocus(); }
    void add (const String& lang = {}, const String& called = {}, const String& text = {}) { String n = called; for (auto* d : docs) if (d->name == n) n = {}; for (int k = 1; n.isEmpty(); ++k) { n = "Untitled " + String (k); for (auto* d : docs) if (d->name == n) { n = {}; break; } } make (n, text, {}, lang); pick (docs.size() - 1); keep(); }
    void rename (int i) { if (i < docs.size()) ask ("Document name", {}, docs[i]->name, [me = juce::Component::SafePointer<Terminal> (this), d = docs[i]] (String s) { if (me && me->docs.contains (d) && s.trim().isNotEmpty()) { d->name = s.trim(); me->keep(); me->tabs.repaint(); } }); }
    void close (int i)
    {
        if (i < 0 || i >= docs.size()) return; auto* d = docs[i]; const bool loses = d->file.isNotEmpty() ? d->changed() : d->text().containsNonWhitespaceChars();
        auto gone = [me = juce::Component::SafePointer<Terminal> (this), d] { if (! me) return; const int k = me->docs.indexOf (d); if (k < 0) return; auto was = me->now; me->p.stopTerm (d->key()); me->docs.remove (k); if (me->docs.isEmpty()) me->make ("Untitled 1", {}); me->pick (k < was ? was - 1 : was); me->keep(); };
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
        if (f.getFileExtension().isEmpty()) f = f.withFileExtension (endOf (d)); const auto text = d->text(); if (! f.replaceWithText (text, false, false, "\n")) return tell ("Not saved", f.getFullPathName());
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
    void keep() // into the song
    {
        if (songWas != p.songsOpened) return; std::vector<Song::CodeText> v; for (auto* d : docs) { Song::CodeText x; x.name = d->name; x.lang = d->lang; x.channel = d->channel; x.file = d->file; x.text = d->text(); x.saved = d->file.isNotEmpty() ? d->onDisk.hashCode64() : 0; v.push_back (x); }
        const auto& m = p.song().master; if (v != m.docs || now != m.doc) p.edit ([&] (Song& s) { s.master.docs = v; s.master.doc = now; s.master.notebook = {}; }, false);
    }

    void go (const String& c) { if (! c.containsNonWhitespaceChars()) return; if (p.code.state != CodeBridge::ready) { waiting = c; if (p.code.state != CodeBridge::starting) p.startCode(); return; } waiting = {}; keep(); const int ch = channel(); if (ch < 0) p.code.eval (c); else p.code.eval (c, ch); }
    int channel() const { const int c = now >= 0 && now < docs.size() ? docs[now]->channel : -1; return c >= 0 && p.song().has (c) ? c : -1; } // a track that is gone: the master
    String channelText (int c) const { return c < 0 ? String ("Master") : String (p.song().posOf (c) + 1) + "  " + p.song().tracks[(size_t) c].name; }
    void toMenu()
    {
        PopupMenu m; const int is = channel(); auto put = [me = juce::Component::SafePointer<Terminal> (this)] (int c) { if (me) { me->docs[me->now]->channel = c; me->keep(); } }; m.addSectionHeader ("Play this document into"); m.addItem ("Master", true, is < 0, [put] { put (-1); }); m.addSeparator(); for (int t : p.song().layout) m.addItem (channelText (t), true, is == t, [put, t] { put (t); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (to));
    }
    bool keyPressed (const juce::KeyPress& k, juce::Component*) override
    {
        const auto m = k.getModifiers(); if (! m.isCommandDown()) return false; const int c = k.getKeyCode() >= 'a' && k.getKeyCode() <= 'z' ? k.getKeyCode() - 32 : k.getKeyCode();
        if (c == 'N' || c == 'T') add(); else if (c == 'O') load(); else if (c == 'S') save (m.isShiftDown()); else if (c == 'W') close (now); else if (c == juce::KeyPress::tabKey || c == juce::KeyPress::pageDownKey || c == juce::KeyPress::pageUpKey) { const bool back = c == juce::KeyPress::pageUpKey || (c == juce::KeyPress::tabKey && m.isShiftDown()); pick ((now + (back ? docs.size() - 1 : 1)) % docs.size()); } else return false; return true;
    }
    void timerCallback() override
    {
        if (songWas != p.songsOpened) fetch(); log.show (p); sound.setButtonText (p.terminalOff ? "Off" : "On"); sound.setToggleState (! p.terminalOff, juce::dontSendNotification); const auto s = p.code.state; if (s == CodeBridge::ready && waiting.isNotEmpty()) go (waiting); else if (s == CodeBridge::missing || s == CodeBridge::failed) waiting = {};
        to.setButtonText ("To: " + channelText (channel())); to.setColour (Btn::textColourOffId, channel() < 0 ? col::text : col::inst); run.setButtonText (waiting.isNotEmpty() ? "Runs when ready" : "Run  (Ctrl+Enter)"); { const auto* d = docs[now]; const bool own = d->lang.isNotEmpty(), wantPower = ! own && s != CodeBridge::ready; if (power.isVisible() != wantPower || halt.isVisible() != own) { power.setVisible (wantPower); halt.setVisible (own); all.setVisible (! own); synths.setVisible (! own); resized(); } if (own) { const bool on = p.termOf (d->key()) >= 0; run.setButtonText (on ? "Run again" : "Run  (Ctrl+Enter)"); halt.setEnabled (on); if (on != wasOn) { wasOn = on; tabs.repaint(); } } } power.setEnabled (s != CodeBridge::starting); power.setButtonText (s == CodeBridge::starting ? "Starting..." : s == CodeBridge::missing ? "SuperCollider was not found. Look again" : "Start SuperCollider"); if (++n % 45 == 0) { refreshFiles(); keep(); }
    }
    void resized() override { auto r = getLocalBounds().reduced (8); auto t = r.removeFromTop (32).withTrimmedBottom (6); auto put = [&] (juce::Component& c, int w) { c.setBounds (t.removeFromLeft (w)); t.removeFromLeft (4); }; put (run, 124); if (halt.isVisible()) put (halt, 62); else put (all, 62); put (to, 130); put (sound, 40); put (stop, 118); put (clear, 72); put (open, 52); put (saveB, 52); if (synths.isVisible()) put (synths, 92); put (help, 52); auto tr = r.removeFromTop (26); if (power.isVisible()) power.setBounds (tr.removeFromRight (290).withTrimmedBottom (2)); tabs.setBounds (tr); auto l = r.removeFromBottom (r.getHeight() * 2 / 5); r.removeFromBottom (6); if (now >= 0 && now < docs.size()) docs[now]->view().setBounds (r); log.setBounds (l); }
    void paint (juce::Graphics& g) override { g.fillAll (col::panel); }
    Processor& p; juce::OwnedArray<Doc> docs; int now = 0, songWas = 0; Tabs tabs { *this }; LogBox log; Btn run { "Run  (Ctrl+Enter)", col::code }, all { "Run all" }, stop { "Stop all  (Ctrl+.)" }, sound { "On", col::code }, halt { "Stop" }, clear { "Clear log" }, open { "Open" }, saveB { "Save" }, synths { "Workstation" }, help { "Help" }, power { "" }, to { "" }; std::unique_ptr<juce::FileChooser> chooser; int n = 0; bool wasOn = false; String waiting; // pressed before SuperCollider was up
};
juce::Component* makeTerminal (Processor& p) { return new Terminal (p); }
