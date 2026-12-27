#include "Editor.h"
using namespace tl; using juce::String; using juce::Rectangle; using juce::Colour;

// The guide to the commands of the last column of a track. It shows what each does, puts it on the step of the cursor, and says what is there now.
struct CommandsView : juce::Component, private juce::Timer
{
    explicit CommandsView (Processor& q) : p (q)
    {
        port.setViewedComponent (&page, false); port.setScrollBarsShown (true, false); addAndMakeVisible (port); for (auto* b : { &hear, &clear, &one, &two }) addAndMakeVisible (b); for (auto* k : { &amount, &other }) addAndMakeVisible (k);
        for (auto& i : fxInfos()) for (int v : i.tries) { auto* b = tries.add (new Btn (i.cmd == 'B' ? "Put it on this step" : letter (i.cmd) + hex2 (v))); b->setTooltip (fxSays (i.cmd, v)); b->onClick = [this, c = i.cmd, v] { put (c, v); }; page.addAndMakeVisible (b); }
        for (auto* b : { &arp, &roll, &plain }) page.addAndMakeVisible (b); auto keys = [this] (int mode) { return [this, mode] { if (p.ui.inst < (int) p.song().instruments.size() && p.song().instruments[(size_t) p.ui.inst]) p.editInstrument (p.ui.inst, [mode] (Instrument& i) { i.keys.mode = mode; if (mode == keysArp) i.keys.grid = true; }); }; }; arp.onClick = keys (keysArp); roll.onClick = keys (keysRepeat); plain.onClick = keys (keysNormal);
        arp.setTooltip ("Also turns on Grid notes too, so that notes in the pattern go through it"); hear.onClick = [this] { p.spaceBar (p.engine.playing ? 0 : at()); }; clear.onClick = [this] { put (0, 0); };
        one.onClick = [this] { second = false; seen = {}; timerCallback(); }; two.onClick = [this] { second = true; if (! p.song().tracks[(size_t) p.ui.track].twoFx) p.edit ([t = (size_t) p.ui.track] (Song& s) { s.tracks[t].twoFx = true; }); seen = {}; timerCallback(); }; two.setTooltip ("A step can have two commands. This opens the second column on this track");
        for (int k = 0; k < 2; ++k) { auto& n = k ? other : amount; n.nameW = 56; n.valueW = 40; n.colour = col::fx; n.wheel = 1 / 15.0f; n.setTooltip ("Drag it and hear the difference"); n.onTouch = [this] (bool on) { if (on) p.pushUndo(); }; n.text = [this] (float v) { return digits() ? String::toHexString (juce::roundToInt (v * 15)).toUpperCase() : hex2 (juce::roundToInt (v * 255)); }; n.onChange = [this, k] (float v) { const auto [c, was] = now(); if (c == 0) return; const int d = juce::roundToInt (v * 15); put (c, ! digits() ? juce::roundToInt (v * 255) : k == 0 ? (d << 4) | (was & 15) : (was & 0xf0) | d, false); }; }
        startTimerHz (12); setSize (780, 720); timerCallback();
    }
    static String letter (char c) { return String::charToString ((juce::juce_wchar) c); }
    int at() const { return juce::jlimit (0, p.pattern().lines - 1, p.ui.line); } const Fx& all() const { return p.pattern().tracks[(size_t) p.ui.track].fx[(size_t) at()]; } std::pair<char, int> now() const { const auto& f = all(); return second ? std::pair (f.cmd2, f.val2) : std::pair (f.cmd, f.val); }
    const FxInfo* info() const { for (auto& i : fxInfos()) if (i.cmd == now().first) return &i; return nullptr; } bool digits() const { const auto* i = info(); return i != nullptr && i->first != nullptr; }
    void put (char c, int v, bool undoable = true) { const int line = at(); p.editTrack (p.ui.track, [&] (PatternTrack& t, int) { auto& f = t.fx[(size_t) line]; if (second) { f.cmd2 = c; f.val2 = v; } else { f.cmd = c; f.val = v; } }, undoable); timerCallback(); repaint(); }
    void timerCallback() override
    {
        const auto& f = all(); const auto [c, v] = now(); const auto& is = p.song().instruments; const int mode = p.ui.inst < (int) is.size() && is[(size_t) p.ui.inst] ? is[(size_t) p.ui.inst]->keys.mode : -1; String s; for (int x : { p.ui.track, at(), (int) f.cmd, f.val, (int) f.cmd2, f.val2, mode, p.ui.inst, p.engine.playing ? 1 : 0, p.pattern().tracks[(size_t) p.ui.track].cell (at(), 0).note }) s << x << " "; if (s == seen) return; seen = s;
        const auto* i = info(); const bool two2 = digits(); amount.name = two2 ? i->first : "Number"; other.name = two2 ? i->second : ""; other.setVisible (two2); amount.setEnabled (c != 0 && c != 'B'); amount.wheel = two2 ? 1 / 15.0f : 1 / 255.0f; if (! amount.held) amount.value = two2 ? (float) (v >> 4) / 15.0f : (float) v / 255.0f; if (! other.held) other.value = (float) (v & 15) / 15.0f; amount.repaint(); other.repaint();
        one.setToggleState (! second, juce::dontSendNotification); two.setToggleState (second, juce::dontSendNotification); clear.setEnabled (c != 0); hear.setButtonText (p.engine.playing ? "Stop" : "Play from here"); int k = 0; for (auto& q : fxInfos()) for (int x : q.tries) tries[k++]->setToggleState (c == q.cmd && v == x, juce::dontSendNotification);
        arp.setToggleState (mode == keysArp, juce::dontSendNotification); roll.setToggleState (mode == keysRepeat, juce::dontSendNotification); plain.setToggleState (mode == keysNormal, juce::dontSendNotification); for (auto* b : { &arp, &roll, &plain }) b->setEnabled (mode >= 0); repaint(); page.repaint();
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (14, 10); head = r.removeFromTop (66); r.removeFromTop (4); auto b = r.removeFromTop (26); for (auto [x, w] : std::initializer_list<std::pair<Btn*, int>> { { &hear, 110 }, { &one, 96 }, { &two, 96 }, { &clear, 64 } }) { x->setBounds (b.removeFromLeft (w)); b.removeFromLeft (5); } b.removeFromLeft (8); const int half = b.getWidth() / 2; amount.setBounds (b.removeFromLeft (half).withTrimmedRight (8)); other.setBounds (b); r.removeFromTop (12); port.setBounds (r);
        const int w = r.getWidth() - 14; int y = 0, k = 0; page.rows.clear(); for (auto& i : fxInfos()) { page.rows.push_back ({ y, &i }); int x = 60; for (int n = 0; n < (int) i.tries.size(); ++n) { auto* c = tries[k++]; const int cw = i.cmd == 'B' ? 170 : 56; c->setBounds (x, y + 66, cw, 24); x += cw + 5; } y += 102; }
        page.arpY = y; plain.setBounds (60, y + 68, 110, 26); roll.setBounds (176, y + 68, 110, 26); arp.setBounds (292, y + 68, 110, 26); y += 114; page.typeY = y; page.setSize (w, y + 150);
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::panel); const auto& f = all(); auto r = head; const auto& tr = p.song().tracks[(size_t) p.ui.track]; const auto& c = p.pattern().tracks[(size_t) p.ui.track].cell (at(), 0); g.setColour (col::dim); g.setFont (sans (13)); g.drawText ("On this step:  " + tr.name + ", step " + String (at()) + (c.note >= 0 ? ",  " + noteName (c.note) : ",  no note"), r.removeFromTop (18), juce::Justification::centredLeft);
        auto say = [&] (char k, int v, bool lit) { if (k == 0) return; g.setFont (sans (17, true)); g.setColour (lit ? juce::Colours::white : col::dim); g.drawFittedText (letter (k) + hex2 (v) + "   " + fxSays (k, v), r.removeFromTop (23), juce::Justification::centredLeft, 1, 0.6f); }; say (f.cmd, f.val, ! second); say (f.cmd2, f.val2, second); if (! f.any()) { g.setFont (sans (17, true)); g.setColour (col::dim); g.drawText ("No command here. Press one below to try it", r.removeFromTop (23), juce::Justification::centredLeft); }
    }
    struct Page : juce::Component
    {
        std::vector<std::pair<int, const FxInfo*>> rows; int arpY = 0, typeY = 0;
        void paint (juce::Graphics& g) override
        {
            auto entry = [&] (int y, const String& sign, const String& name, const String& about, int lines) { g.setColour (col::line); g.fillRect (0, y, getWidth(), 1); if (sign.isNotEmpty()) { g.setColour (col::fx); g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 30, juce::Font::bold))); g.drawText (sign, 8, y + 8, 44, 40, juce::Justification::centredLeft); } g.setColour (juce::Colours::white); g.setFont (sans (16, true)); g.drawText (name, 60, y + 7, getWidth() - 70, 20, juce::Justification::centredLeft); g.setColour (col::text.withAlpha (0.85f)); g.setFont (sans (14)); g.drawFittedText (about, 60, y + 27, getWidth() - 70, 18 * lines, juce::Justification::topLeft, lines, 1.0f); };
            for (auto& [y, i] : rows) entry (y, letter (i->cmd), i->name, i->about, 2);
            entry (arpY, {}, "Arps and rolls you hold", "These belong to the instrument, not to a step. Arp plays the notes of a chord one after another, and on a sliced sample its slices. Repeat plays a held note again and again. Their settings are on the Sound tab.", 2);
            entry (typeY, {}, "Typing them", "Turn on Rec / edit and put the cursor in the last column of a track, after its notes. Type the letter, then two digits. They count in sixteens: 40 is a quarter, 80 a half, C0 three quarters. Delete clears it. A command works on all of the track's note columns. Retrigger, cut and maybe work with every instrument. Start from and backwards need a sample. Slides, arp, vibrato, tremolo and fades work on samples, drum pads and the modular synth, not on VST instruments or the SuperCollider library. Glide needs a sample or the modular synth.", 6);
        }
    };
    Processor& p; Page page; juce::Viewport port; juce::OwnedArray<Btn> tries; Btn hear { "Play from here" }, clear { "Clear" }, one { "1st command" }, two { "2nd command" }, arp { "Arp" }, roll { "Repeat" }, plain { "Neither" }; Knob amount, other; Rectangle<int> head; String seen; bool second = false;
};
juce::Component* makeCommandsView (Processor& p) { return new CommandsView (p); }
