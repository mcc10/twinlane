#include "Editor.h"
#include "PatternText.h"
using namespace tl; using juce::String; using juce::Rectangle; using juce::PopupMenu;

// The pattern as text, in a window of its own. What you type is on the grid a moment later; what changes on the grid is in the text at once.
struct PatternTextView : juce::Component, private juce::Timer
{
    struct Box : juce::TextEditor
    {
        std::vector<TextError> bad; std::function<void()> onPlay; std::function<void (bool)> onUndo;
        int lineStart (int line) const { const auto s = getText(); int at = 0; while (line-- > 0) { const int n = s.indexOfChar (at, '\n'); if (n < 0) return s.length(); at = n + 1; } return at; }
        void paintOverChildren (juce::Graphics& g) override
        {
            for (auto& e : bad) { const int a = lineStart (e.line), b = std::max (a + 1, lineStart (e.line + 1) - 1); const auto r = getTextBounds ({ a, b }).getBounds(); if (r.isEmpty()) continue; g.setColour (col::rec); for (int x = r.getX(); x < r.getRight(); x += 6) g.fillRect (x, r.getBottom() - 2, 4, 2); g.fillRect (1, r.getY(), 3, r.getHeight()); }
        }
        bool keyPressed (const juce::KeyPress& k) override
        {
            if (k.getModifiers().isCommandDown() && k.getKeyCode() == juce::KeyPress::returnKey) { if (onPlay) onPlay(); return true; }
            if (k.getModifiers().isCommandDown() && (k.getKeyCode() == 'Z' || k.getKeyCode() == 'Y')) { if (onUndo) onUndo (k.getKeyCode() == 'Y' || k.getModifiers().isShiftDown()); return true; } return juce::TextEditor::keyPressed (k);
        }
    };
    explicit PatternTextView (Processor& q) : p (q)
    {
        for (auto* b : { &one, &add, &roll, &play, &help, &inKey, &octDown, &down, &up, &octUp }) addAndMakeVisible (b); addAndMakeVisible (box); box.setMultiLine (true, false); box.setReturnKeyStartsNewLine (true); box.setTabKeyUsedAsCharacter (false); box.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 16.0f, juce::Font::plain))); box.setColour (juce::TextEditor::backgroundColourId, col::bg); box.setColour (juce::TextEditor::outlineColourId, col::line);
        box.onTextChange = [this] { due = juce::Time::getMillisecondCounter() + 220; if (due == 0) due = 1; }; box.onPlay = [this] { apply(); p.spaceBar (0); }; box.onUndo = [this] (bool again) { due = 0; if (again) p.redo(); else p.undo(); seen = nullptr; timerCallback(); };
        one.setTooltip ("On: only the channel that is selected. Off: every channel"); one.onClick = [this] { flush(); settings().setValue ("textOne", ! only()); seen = nullptr; timerCallback(); }; add.setTooltip ("Adds a line to the channel that the cursor is in"); add.onClick = [this] { lineMenu(); };
        roll.setTooltip ("Works out random lines and chances anew"); roll.onClick = [this] { ++dice; before.clear(); apply(); }; play.onClick = [this] { flush(); p.spaceBar (0); }; help.onClick = [this] { showing = ! showing; resized(); repaint(); };
        down.onClick = [this] { move (-1, false); }; up.onClick = [this] { move (1, false); }; octDown.onClick = [this] { move (-1, true); }; octUp.onClick = [this] { move (1, true); }; for (auto* b : { &down, &up }) b->setTooltip ("Moves every note of this channel in this pattern: a semitone, or a step of the scale"); for (auto* b : { &octDown, &octUp }) b->setTooltip ("Moves every note of this channel in this pattern an octave"); inKey.setTooltip ("How far one step is: a semitone, or the next note of a scale");
        inKey.onClick = [this] { PopupMenu m; m.addItem ("Chromatic: one semitone", true, scale < 0, [this] { scale = -1; keep(); }); const char* const n[] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }; for (int s = 0; s < textScales().size(); ++s) { PopupMenu q; for (int k = 0; k < 12; ++k) q.addItem (n[k], true, scale == s && root == k, [this, s, k] { scale = s; root = k; keep(); }); m.addSubMenu (textScales()[s].substring (0, 1).toUpperCase() + textScales()[s].substring (1), q, true, nullptr, scale == s); } m.showMenuAsync (PopupMenu::Options().withTargetComponent (inKey)); };
        scale = juce::jlimit (-1, textScales().size() - 1, settings().getIntValue ("textScale", -1)); root = juce::jlimit (0, 11, settings().getIntValue ("textRoot")); setSize (820, 590); startTimerHz (15); timerCallback();
    }
    ~PatternTextView() override { flush(); }
    bool only() const { return settings().getBoolValue ("textOne", false); } int track() const { return only() ? p.ui.track : -1; }
    void flush() { if (due != 0) apply(); }
    void apply()
    {
        due = 0; const auto text = box.getText(); const int at = shownPattern; if (at < 0 || at >= (int) p.song().patterns.size()) return; std::vector<TextError> bad; const auto now = juce::Time::getMillisecondCounter(); auto trial = p.song();
        if (writePatternText (trial, at, text, before, p.engine.currentInst, dice, bad)) { const bool fresh = now - lastEdit > 1500 || lastEdit == 0; lastEdit = now; p.edit ([&] (Song& s) { s = trial; }, fresh); } // what is typed in one go is one Undo
        seen = p.song().patterns[(size_t) at].get(); if (bad.empty()) before = text; box.bad = bad; box.repaint(); repaint();
    }
    void timerCallback() override
    {
        if (due != 0) { if (juce::Time::getMillisecondCounter() >= due) apply(); return; } const int at = p.patternIndex(); const auto* now = p.song().patterns[(size_t) at].get(); String key; key << at << " " << track() << " " << p.song().lpb; for (int t : p.song().layout) key << "|" << p.song().tracks[(size_t) t].name;
        if (here() != shownFor) repaint(); one.setToggleState (only(), juce::dontSendNotification); play.setButtonText (p.engine.playing ? "Stop" : "Play"); if (now == seen && key == shape) return;
        const bool same = at == shownPattern && key == shape; seen = now; shape = key; shownPattern = at; const auto text = patternText (p.song(), at, track()); if (same && text == patternText2) return; patternText2 = text; const int caret = box.getCaretPosition(); const auto view = box.getText(); if (view != text) { box.setText (text, false); box.setCaretPosition (std::min (caret, text.length())); } before = text; box.bad.clear(); repaint();
    }
    void keep() { settings().setValue ("textScale", scale); settings().setValue ("textRoot", root); repaint(); resized(); }
    // The channel whose text the cursor is in, or the one that is selected
    int here() const { const auto s = box.getText(); const int from = s.substring (0, box.getCaretPosition()).lastIndexOfChar ('['); const int n = from < 0 ? 0 : s.substring (from + 1).getIntValue(); const auto& o = p.song().layout; return n >= 1 && n <= (int) o.size() ? o[(size_t) n - 1] : p.ui.track; }
    void move (int by, bool octave) { flush(); const int t = here(), at = p.patternIndex(); auto trial = p.song(); if (! movePitches (trial, at, t, octave ? by * 12 : by, root, octave ? -1 : scale)) return tell ("That is as far as it goes", "A note would leave the range from C-1 to G9."); p.edit ([&] (Song& s) { s = trial; }); timerCallback(); }
    void lineMenu()
    {
        flush(); const auto s = box.getText(); const int caret = box.getCaretPosition(); int from = s.substring (0, caret).lastIndexOfChar ('['); if (from < 0) from = std::max (0, s.indexOfChar ('[')); const int n = s.substring (from + 1).getIntValue(); const auto& o = p.song().layout; if (n < 1 || n > (int) o.size()) return tell ("Which channel?", "Click in the text under a channel first."); const int t = o[(size_t) n - 1];
        int end = s.indexOfChar (from + 1, '['); if (end < 0) end = s.length(); auto put = [this, end] (const String& line) { return [this, end, line] { auto x = box.getText(); const auto head = x.substring (0, end).trimEnd(), tail = x.substring (end); const auto now = head + "\n" + line; box.setText (now + "\n" + (tail.isEmpty() ? String() : "\n" + tail), true); box.setCaretPosition (now.length()); box.grabKeyboardFocus(); }; };
        PopupMenu m; m.addSectionHeader (p.song().tracks[(size_t) t].name); const auto w = drumWords (p.song(), t, p.engine.currentInst); if (! w.isEmpty()) { PopupMenu d; for (auto& x : w) d.addItem (x, put (x + "  ")); m.addSubMenu ("A drum", d); const auto a = w[0], h = w.contains ("closedhat") ? String ("closedhat") : w[std::min (2, w.size() - 1)]; m.addItem (h + "  every 2 vel 60-100", put (h + "  every 2 vel 60-100")); m.addItem (a + "  euclid 5 16", put (a + "  euclid 5 16")); m.addItem (h + "  random chance 60 fill last", put (h + "  random chance 60 fill last")); }
        else { m.addItem ("notes  C3 - . C3 | Eb3 - G3 .", put ("notes  C3 - . C3  Eb3 - G3 .")); m.addItem ("from C3  0 . +3 . +7 . -2 .   counted in semitones", put ("from C3  0 . +3 . +7 . -2 .")); m.addItem ("from C3 minor  0 1 2 3   counted in the scale", put ("from C3 minor  0 1 2 3")); m.addItem ("notes  Cm7 - - - | Fm9 - - -", put ("notes  Cm7 - - - - - - -  Fm9 - - - - - - -")); m.addItem ("notes  random C minor every 2 chance 70", put ("notes  random C minor every 2 chance 70")); m.addItem ("C3  euclid 5 16", put ("C3  euclid 5 16")); } m.showMenuAsync (PopupMenu::Options().withTargetComponent (add));
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (10, 8); auto a = r.removeFromTop (28); for (auto [b, w] : std::initializer_list<std::pair<Btn*, int>> { { &play, 62 }, { &one, 150 }, { &add, 90 }, { &roll, 90 }, { &help, 60 } }) { b->setBounds (a.removeFromLeft (w)); a.removeFromLeft (5); } title = a.withTrimmedLeft (8); r.removeFromTop (5); a = r.removeFromTop (26); label = a.removeFromLeft (190); for (auto [b, w] : std::initializer_list<std::pair<Btn*, int>> { { &octDown, 84 }, { &down, 60 }, { &up, 60 }, { &octUp, 84 }, { &inKey, 170 } }) { b->setBounds (a.removeFromLeft (w)); a.removeFromLeft (5); } r.removeFromTop (6); foot = r.removeFromBottom (24); guide = showing ? r.removeFromBottom (std::min (268, r.getHeight() * 6 / 10)) : Rectangle<int>(); box.setBounds (r); help.setToggleState (showing, juce::dontSendNotification);
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::panel); g.setFont (sans (14, true)); g.setColour (juce::Colours::white); g.drawText ("Pattern " + String (shownPattern + 1) + ", " + String (p.song().patterns[(size_t) std::min (std::max (0, shownPattern), (int) p.song().patterns.size() - 1)]->lines) + " steps", title, juce::Justification::centredLeft);
        { static const char* const n[] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }; const auto t = scale < 0 ? String ("Steps: semitones") : "Steps: " + String (n[root]) + " " + textScales()[scale]; if (inKey.getButtonText() != t) inKey.setButtonText (t); g.setFont (sans (13)); g.setColour (col::text); shownFor = here(); g.drawFittedText ("Move the notes of " + p.song().tracks[(size_t) shownFor].name, label, juce::Justification::centredLeft, 1, 0.75f); }
        g.setFont (sans (14)); if (! box.bad.empty()) { g.setColour (col::rec.brighter (0.3f)); g.drawFittedText ("Line " + String (box.bad[0].line + 1) + ": " + box.bad[0].what + ". That channel plays on as it was", foot, juce::Justification::centredLeft, 1, 0.75f); } else { g.setColour (col::dim); g.drawFittedText ("Plays as you type.  x hit   X loud   o soft   . nothing   - hold      Ctrl+Enter plays and stops", foot, juce::Justification::centredLeft, 1, 0.75f); }
        if (guide.isEmpty()) return; g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 14.0f, juce::Font::plain))); static const char* const k[][2] = { { "kick   x... x..x ..x. X...", "a drum by its name; also a pitch, such as C3" }, { "hat    x.x.", "a short line begins again until the pattern is full" }, { "snare  ....9..3", "1 to 9 set how loud" }, { "notes  C2 - . Eb2@80", "a held note, a rest, and a note at velocity 80" }, { "notes  C3+E3+G3 -   Cm7 -   F4maj7 -", "chords, by their notes or their name; a number sets the octave" }, { "from C3  0 . +3 . +7 . -2 .", "semitones above or below C3; . is a rest, - alone holds" }, { "from C3 minor  0 1 2 -1@80 0+2+4", "the same in steps of a scale, here C D Eb Bb and a chord" }, { "hat    every 2 vel 60-100 fill last", "every second step, and a fill at the end" }, { "kick   euclid 5 16 shift 2", "five hits spread over sixteen steps" }, { "notes  random C minor every 2 chance 70 octave 2-4", "Roll again gives another" }, { "// anything", "a note to yourself" } };
        int y = guide.getY() + 8; for (auto& l : k) { g.setColour (col::code); g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 14.0f, juce::Font::plain))); g.drawText (l[0], guide.getX() + 4, y, guide.getWidth() * 55 / 100, 22, juce::Justification::centredLeft); g.setColour (col::text); g.setFont (sans (13)); g.drawFittedText (l[1], guide.getX() + 4 + guide.getWidth() * 55 / 100, y, guide.getWidth() * 45 / 100 - 8, 22, juce::Justification::centredLeft, 1, 0.75f); y += 23; }
    }
    Processor& p; Box box; Btn one { "Only this channel" }, add { "+ Line" }, roll { "Roll again" }, play { "Play" }, help { "Guide" }, inKey { "" }, octDown { "Octave -" }, down { "Down" }, up { "Up" }, octUp { "Octave +" }; int scale = -1, root = 0, shownFor = -1; Rectangle<int> label, title, foot, guide; String before, shape { "?" }, patternText2; const Pattern* seen = nullptr; int shownPattern = -1; juce::uint32 due = 0, lastEdit = 0, dice = 1; bool showing = true;
};
juce::Component* makePatternTextView (Processor& p) { return new PatternTextView (p); }
