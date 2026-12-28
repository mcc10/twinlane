#include "Editor.h"
using namespace tl; using juce::String; using juce::Rectangle; using juce::PopupMenu;

LibraryView::LibraryView (Processor& q, std::function<void (int)> a, int onPad) : pad (onPad), p (q), automate (std::move (a))
{
    for (auto* b : { &setA, &setB }) addAndMakeVisible (b); addAndMakeVisible (morph); setA.setTooltip ("Keeps the settings as they are now as one end of the morph"); setB.setTooltip ("Keeps the settings as they are now as the other end"); setA.onClick = [this] { keep (0); }; setB.onClick = [this] { keep (1); }; morph.name = "Morph"; morph.nameW = 52; morph.valueW = 44; morph.colour = col::inst; morph.text = [] (float v) { return String (juce::roundToInt (v * 100)) + "%"; }; morph.setTooltip ("Slides every setting from A to B. Set A, change the sound, set B, then slide"); morph.onTouch = [this] (bool d) { if (d) p.pushUndo(); };
    morph.onChange = [this] (float v) { const auto* l = patch(); if (l == nullptr) return; const auto e = ends[l->name]; if (e[0].size() != l->v.size() || e[1].size() != l->v.size()) return; change ([&] (LibPatch& x) { for (size_t i = 0; i < x.v.size(); ++i) x.v[i] = e[0][i] + (e[1][i] - e[0][i]) * v; }, false); };
    for (auto* b : { &pick, &prev, &next, &dice, &reset, &code }) addAndMakeVisible (b); addAndMakeVisible (port); port.setViewedComponent (&inner, false); port.setScrollBarsShown (true, false); port.setScrollBarThickness (9);
    pick.setTooltip ("Choose another synth. The notes stay as they are"); prev.setTooltip ("The one before, to try them one after another"); next.setTooltip ("The next one"); dice.setTooltip ("Moves every setting a little way at random. Undo brings it back");
    pick.onClick = [this] { menu (p, [this] (int k) { choose (k); }).showMenuAsync (PopupMenu::Options().withTargetComponent (pick)); }; prev.onClick = [this] { step (-1); }; next.onClick = [this] { step (1); };
    code.setTooltip ("Open the SuperCollider code of this synth, with the same sliders beside it. Undo brings this back"); code.onClick = [this] { if (! p.libraryToCode (p.ui.inst)) juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "No code to open", "The file this synth was made from is not there any more."); }; code.setVisible (pad < 0);
    reset.onClick = [this] { change ([] (LibPatch& l) { l = *makeLibrary (l.index)->lib; }); };
    dice.onClick = [this] { change ([] (LibPatch& l) { auto& r = juce::Random::getSystemRandom(); for (auto& v : l.v) v = juce::jlimit (0.0f, 1.0f, v + (r.nextFloat() - 0.5f) * 0.35f); }); };
    addChildComponent (level); level.setVisible (pad < 0); level.name = "Level"; level.nameW = 60; level.valueW = 70; level.colour = col::inst; level.reset = 0.4f; level.text = [] (float v) { return v < 0.001f ? String ("silent") : String (juce::Decibels::gainToDecibels (v * 2 / 0.8f), 1) + " dB"; };
    level.onTouch = [this] (bool d) { if (d) p.pushUndo(); }; level.onChange = [this] (float v) { p.editInstrument (p.ui.inst, [v] (Instrument& i) { i.gain = v * 2; }, false); };
}
const LibPatch* LibraryView::patch() const { const auto& v = p.song().instruments; if (p.ui.inst >= (int) v.size() || ! v[(size_t) p.ui.inst]) return nullptr; const auto& i = *v[(size_t) p.ui.inst]; return pad < 0 ? i.lib.get() : i.rack ? i.rack->pads[(size_t) pad].lib.get() : nullptr; }
void LibraryView::change (const std::function<void (LibPatch&)>& f, bool undoable)
{
    if (patch() == nullptr) return; auto n = std::make_shared<LibPatch> (*patch()); f (*n);
    p.editInstrument (p.ui.inst, [&] (Instrument& i) { if (pad < 0) { i.lib = n; return; } auto r = std::make_shared<Rack> (*i.rack); r->pads[(size_t) pad].lib = n; i.rack = r; }, undoable);
}
// My synths as they lie on the disk: a submenu for each folder, and for each file that holds several. A list that is still long is cut up by letter.
struct SynthTree
{
    std::map<String, SynthTree> below; std::vector<std::pair<String, int>> here; bool file = false;
    void add (const String& path, const String& label, int k) { SynthTree* t = this; for (auto& s : juce::StringArray::fromTokens (path, "/", "")) t = &t->below[s]; t->file = true; t->here.push_back ({ label, k }); }
    static void list (PopupMenu& m, std::vector<std::pair<String, int>> v, const std::function<void (int)>& chosen)
    {
        std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.first.compareNatural (b.first) < 0; }); const size_t n = v.size(), step = 18; auto put = [&] (PopupMenu& to, size_t i) { to.addItem (v[i].first, [chosen, k = v[i].second] { chosen (k); }); };
        if (n <= 24) { for (size_t i = 0; i < n; ++i) put (m, i); return; } for (size_t a = 0; a < n; a += step) { PopupMenu s; const size_t b = std::min (n, a + step); for (size_t i = a; i < b; ++i) put (s, i); m.addSubMenu (v[a].first.substring (0, 14) + "  to  " + v[b - 1].first.substring (0, 14), s); }
    }
    void fill (PopupMenu& m, const std::function<void (int)>& chosen) const
    {
        std::vector<std::pair<String, int>> singles; for (auto& [n, t] : below) { if (t.file) continue; PopupMenu s; t.fill (s, chosen); m.addSubMenu (n, s); }
        for (auto& [n, t] : below) if (t.file) { if (t.here.size() == 1) singles.push_back (t.here[0]); else { PopupMenu s; list (s, t.here, chosen); m.addSubMenu (n.upToLastOccurrenceOf (".", false, false), s); } }
        list (m, singles, chosen);
    }
};
PopupMenu LibraryView::menu (Processor& p, std::function<void (int)> chosen)
{
    PopupMenu m, sub, mine; String bank; const auto& l = synthLibrary(); auto close = [&] { if (bank.isNotEmpty() && bank != "mine") m.addSubMenu (bank.substring (0, 1).toUpperCase() + bank.substring (1), sub); sub = {}; }; auto* q = &p;
    {
        SynthTree tree; juce::StringArray files; int own = 0; for (int k = 0; k < (int) l.size(); ++k) if (l[(size_t) k].user && ! l[(size_t) k].hidden) { tree.add (l[(size_t) k].source, l[(size_t) k].label, k); files.addIfNotAlreadyThere (l[(size_t) k].source); ++own; }
        tree.fill (mine, chosen); if (own == 0) mine.addItem (p.mySynths.pending() ? "Reading them..." : "None yet. Put .scd files with SynthDefs in the folder", false, false, [] {});
        if (own > 0)
        {
            mine.addSeparator(); PopupMenu tidy; std::map<String, PopupMenu> from; files.sortNatural(); const auto dirs = UserSynths::folders(); auto move = [q] (const String& f, const String& d) { if (const auto why = q->mySynths.move (f, d); why.isNotEmpty()) tell ("Not moved", why); };
            for (auto& f : files) { if (! UserSynths::folder().getChildFile (f).existsAsFile()) continue; PopupMenu to; const auto at = f.contains ("/") ? f.upToLastOccurrenceOf ("/", false, false) : String(); to.addItem ("My synths itself", at.isNotEmpty(), at.isEmpty(), [=] { move (f, {}); }); for (auto& d : dirs) to.addItem (d, d != at, d == at, [=] { move (f, d); }); to.addSeparator(); to.addItem ("New folder...", [=] { ask ("New folder", "The file " + f.fromLastOccurrenceOf ("/", false, false) + " goes into it", {}, [=] (String n) { n = juce::File::createLegalFileName (n.trim()); if (n.isNotEmpty()) move (f, n); }); }); from[at].addSubMenu (f.fromLastOccurrenceOf ("/", false, false), to); }
            for (auto& [d, x] : from) tidy.addSubMenu (d.isEmpty() ? String ("My synths itself") : d, x);
            mine.addSubMenu ("Move a file to a folder", tidy);
        }
    }
    if (! p.mySynths.errors.empty()) { PopupMenu bad; for (auto& e : p.mySynths.errors) bad.addItem (e.first + ":  " + e.second.substring (0, 90), false, false, [] {}); mine.addSubMenu ("Could not be read (" + String (p.mySynths.errors.size()) + ")", bad); } mine.addSeparator();
    mine.addItem ("Open the folder", [q]
    {
        const auto d = UserSynths::folder(); if (! d.isDirectory()) { d.createDirectory(); d.getChildFile ("my first synths.scd").replaceWithText ("// Every SynthDef in this folder shows up in Twinlane under My synths.\n// Save the file and it is there. freq, amp, pan, gate and out are taken care of; each other argument becomes a slider.\n\nSynthDef(\\myKick, { |out = 0, freq = 50, amp = 0.8, pan = 0, punch = 6, decay = 0.4, drive = 0.2|\n\tvar pitch = XLine.kr(freq * punch, freq, 0.06);\n\tvar sig = SinOsc.ar(pitch) * Env.perc(0.001, decay).kr(2);\n\tsig = (sig * (1 + (drive * 8))).tanh;\n\tOut.ar(out, Pan2.ar(sig, pan, amp));\n}).add;\n\nSynthDef(\\myWobble, { |out = 0, freq = 55, amp = 0.5, pan = 0, gate = 1, rate = 3, cutoff = 1800, rq = 0.3, release = 0.1|\n\tvar sig = Saw.ar(freq * [1, 1.006]).sum + Pulse.ar(freq / 2, 0.4);\n\tsig = RLPF.ar(sig, LFTri.kr(rate).exprange(120, cutoff), rq);\n\tsig = sig * Env.asr(0.01, 1, release).kr(2, gate);\n\tOut.ar(out, Pan2.ar(sig.tanh, pan, amp));\n}).add;\n", false, false, "\n"); q->mySynths.look(); } d.startAsProcess();
    });
    mine.addItem ("Use another folder...", [q] { static std::unique_ptr<juce::FileChooser> chooser; chooser = std::make_unique<juce::FileChooser> ("A folder with your SynthDefs (.scd files)", UserSynths::folder()); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [q] (const juce::FileChooser& c) { if (c.getResult().isDirectory()) { settings().setValue ("synthFolder", c.getResult().getFullPathName()); userSynthFolder() = c.getResult().getFullPathName(); q->mySynths.look(); } }); });
    m.addSubMenu ("My synths", mine); m.addSeparator();
    for (int k = 0; k < (int) l.size(); ++k) { const auto& s = l[(size_t) k]; if (s.user) continue; if (s.bank != bank) { close(); bank = s.bank; } sub.addItem (s.label, [chosen, k] { chosen (k); }); } close(); return m;
}
void LibraryView::choose (int k) { if (pad >= 0) { change ([k] (LibPatch& l) { l = *makeLibrary (k)->lib; }); refresh(); return; } p.editInstrument (p.ui.inst, [k] (Instrument& i) { const auto n = makeLibrary (k); i.name = n->name; i.lib = n->lib; i.oneShot = n->oneShot; }); }
void LibraryView::keep (int side) // one end of the morph; it stays with the sound's name
{
    const auto* l = patch(); if (l == nullptr) return; ends[l->name][(size_t) side] = l->v; juce::StringArray q; for (float x : l->v) q.add (String (x, 4)); settings().setValue ("morph" + String (side) + " " + l->name, q.joinIntoString (" ")); morph.value = (float) side; morph.repaint(); refresh();
}
void LibraryView::step (int by) { if (const auto* l = patch()) { const auto& all = synthLibrary(); const int n = (int) all.size(); int k = l->index; do k = (k + by + n) % n; while (all[(size_t) k].hidden && k != l->index); choose (k); } }
void LibraryView::refresh()
{
    const auto* l = patch(); if (l == nullptr) return; const auto& s = synthLibrary()[(size_t) l->index]; const String now = s.name + "/" + String (p.ui.inst);
    if (now != built)
    {
        built = now; knobs.clear(); pick.setButtonText (s.label); for (int k = 0; k < 2; ++k) if (auto& e = ends[s.name][(size_t) k]; e.empty()) { for (auto& x : juce::StringArray::fromTokens (settings().getValue ("morph" + String (k) + " " + s.name), " ", "")) e.push_back (x.getFloatValue()); if (e.size() != l->v.size()) e.clear(); }
        for (size_t i = 0; i < s.params.size() && i < l->v.size(); ++i)
        {
            const auto& q = s.params[i]; auto k = std::make_unique<Knob>(); const int key = synKey (p.ui.inst, (int) i / 6, (int) i % 6); k->name = q.label; k->colour = col::inst; k->reset = q.knob (q.reset); k->text = [&q] (float v) { return q.text (v); }; if (q.curve == LibParam::steps) k->wheel = 1 / std::max (1.0f, q.hi - q.lo);
            if (pad >= 0) { k->onTouch = [this] (bool d) { if (d) p.pushUndo(); }; k->onChange = [this, i] (float v) { change ([=] (LibPatch& x) { if (i < x.v.size()) x.v[i] = v; }, false); }; }
            else { k->onTouch = [this, key] (bool d) { p.touch (p.ui.track, key, d); }; k->onChange = [this, key] (float v) { p.setParam (p.ui.track, key, v); }; k->onMenu = [this, key] { automate (key); }; } inner.addAndMakeVisible (*k); knobs.push_back (std::move (k));
        }
        layout(); port.setViewPosition (0, 0); repaint();
    }
    const auto& pt = p.pattern().tracks[(size_t) p.ui.track]; const double line = p.engine.trackLine[(size_t) p.ui.track];
    for (size_t i = 0; i < knobs.size(); ++i) { const auto& c = pt.curves[synKey (p.ui.inst, (int) i / 6, (int) i % 6)]; if (! knobs[i]->held) { const bool a = pad < 0 && ! c.empty(); float x = p.engine.playing && a ? evalCurve (c, line) : l->v[i]; const bool moved = pad < 0 && p.lfoAt (-1, synKey (p.ui.inst, (int) i / 6, (int) i % 6), x); knobs[i]->set (x, a || moved); } }
    { const auto& e = ends[s.name]; morph.setEnabled (! e[0].empty() && ! e[1].empty()); morph.setAlpha (morph.isEnabled() ? 1.0f : 0.4f); setA.setToggleState (! e[0].empty(), juce::dontSendNotification); setB.setToggleState (! e[1].empty(), juce::dontSendNotification); }
    if (! level.held) level.set (p.song().instruments[(size_t) p.ui.inst]->gain / 2);
}
void LibraryView::layout() { const int w = port.getWidth() - 10; int y = 0; for (auto& k : knobs) { k->setBounds (0, y, w, kRow - 2); y += kRow; } inner.setSize (std::max (1, w), std::max (1, y)); }
void LibraryView::resized()
{
    auto r = getLocalBounds(); auto a = r.removeFromTop (26); prev.setBounds (a.removeFromLeft (28)); a.removeFromLeft (3); reset.setBounds (a.removeFromRight (54)); a.removeFromRight (3); dice.setBounds (a.removeFromRight (64)); a.removeFromRight (3); if (pad < 0) { code.setBounds (a.removeFromRight (50)); a.removeFromRight (3); } next.setBounds (a.removeFromRight (28)); a.removeFromRight (3); pick.setBounds (a);
    r.removeFromTop (38); { auto q = r.removeFromTop (kRowSmall); setA.setBounds (q.removeFromLeft (52)); q.removeFromLeft (4); setB.setBounds (q.removeFromRight (52)); q.removeFromRight (4); morph.setBounds (q); r.removeFromTop (4); } if (pad < 0) { level.setBounds (r.removeFromTop (kRowSmall)); r.removeFromTop (6); } port.setBounds (r); layout();
}
void LibraryView::paint (juce::Graphics& g)
{
    g.fillAll (col::panel); const auto* l = patch(); if (l == nullptr) return; const auto& s = synthLibrary()[(size_t) l->index]; auto r = getLocalBounds().withTrimmedTop (28).removeFromTop (34).reduced (2, 0); g.setFont (sans (12)); g.setColour (col::dim);
    g.drawFittedText (s.source + ", " + s.bank + (s.gate < 0 ? ". Rings out by itself, however long the note is" : ". Holds for as long as the note does") + (s.credit.isNotEmpty() ? "\nBy " + s.credit : String()), r, juce::Justification::centredLeft, 2, 0.8f);
}
