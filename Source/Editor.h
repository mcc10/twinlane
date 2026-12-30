#pragma once
#include "MidiIn.h"
#include <set>
#include "SongClock.h"
#include "Processor.h"
#include "Patch.h"
#include <map>
struct InstFinder;

// Red, green and blue, each with one job. Blue: chosen or switched on. Green: playing or sounding. Red: recording, muted, wrong, or an effect command.
namespace col
{
const juce::Colour bg { 0xff17181a }, panel { 0xff222326 }, raised { 0xff383a3f }, line { 0xff494c53 }, text { 0xffeeeeee }, dim { 0xff9a9ca2 },
                   beat { 0xff242629 }, bar { 0xff313338 }, number { 0xff4fe070 }, now { 0xff15803a }, cursor { 0xff2c62d6 },
                   note { 0xffffffff }, inst { 0xff7db4ff }, vol { 0xff62d272 }, delay { 0xffa9bfe6 }, fx { 0xffff7277 },
                   play { 0xff4d8dff }, rec { 0xffff4b55 }, audio { 0xff35c46a }, curve { 0xff9fc4ff }, blue { 0xff4d8dff }, code { 0xff57e07f };
}

inline juce::Colour langColour (const juce::String& l) { return l == "pd" ? juce::Colour (0xff3f7fd0) : l == "cs" ? juce::Colour (0xffb5542c) : l == "ck" ? juce::Colour (0xff8a4fc0) : l == "midi" ? juce::Colour (0xff2c62d6) : l == "audio" ? juce::Colour (0xff1f8a4c) : juce::Colour (0xff3a8f5a); }
inline juce::String langName (const juce::String& l, bool brief = false) { return l == "pd" ? (brief ? "Pd" : "Pure Data") : l == "cs" ? "Csound" : l == "ck" ? "ChucK" : l == "midi" ? "MIDI" : l == "audio" ? "Audio" : brief ? "SC" : "SuperCollider"; }
inline juce::Font sans (float h, bool bold = false) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }
inline int langWide (const juce::String& l, bool brief = false) { return juce::GlyphArrangement::getStringWidthInt (sans (11, true), langName (l, brief)) + 10; } // which language a terminal or a block is in, on a colour of its own
inline void drawLang (juce::Graphics& g, const juce::String& l, juce::Rectangle<int> r, bool brief = false) { r = r.withSizeKeepingCentre (langWide (l, brief), 16); g.setColour (langColour (l)); g.fillRoundedRectangle (r.toFloat(), 3); g.setColour (juce::Colours::white); g.setFont (sans (11, true)); g.drawText (langName (l, brief), r, juce::Justification::centred); }
void ask (const juce::String& title, const juce::String& message, const juce::String& initial, std::function<void (juce::String)> done);
void tell (const juce::String& title, const juce::String& message);

struct Look : juce::LookAndFeel_V4
{
    Look();
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return juce::Font (juce::FontOptions (13.0f)); }
};

struct Btn : juce::TextButton
{
    Btn (const juce::String& t, juce::Colour on = col::play) : TextButton (t)
    {
        setColour (buttonOnColourId, on); setWantsKeyboardFocus (false); setMouseClickGrabsKeyboardFocus (false);
    }
    std::function<void()> onMenu; void mouseDown (const juce::MouseEvent& e) override { if (onMenu && e.mods.isPopupMenu()) onMenu(); else TextButton::mouseDown (e); } void mouseUp (const juce::MouseEvent& e) override { if (! (onMenu && e.mods.isPopupMenu())) TextButton::mouseUp (e); }
};

// Drag up/down, scroll, or double-click to type.
struct NumberBox : juce::Component, juce::SettableTooltipClient
{
    NumberBox (juce::String l, double lo_, double hi_, double step_, int dec) : label (std::move (l)), lo (lo_), hi (hi_), step (step_), decimals (dec) { setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }
    juce::String label; double lo, hi, step, value = 0, dragFrom = 0; int decimals;
    std::function<void (double)> onChange;
    void set (double v) { if (v != value) { value = v; repaint(); } }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { dragFrom = value; }
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void push (double v) { v = juce::jlimit (lo, hi, v); if (v != value) { value = v; repaint(); if (onChange) onChange (v); } }
};

// One setting: name, slider and its real value. Tall ones also show the range. Click the value to type one.
struct Knob : juce::Component, juce::SettableTooltipClient
{
    juce::String name; std::function<juce::String (float)> text;
    std::function<void (float)> onChange; std::function<void (bool)> onTouch; std::function<void()> onMenu;
    float value = 0, reset = 0, wheel = 0.01f; bool automated = false, dial = false, centred = false; juce::Colour colour { col::play }; int nameW = 74, valueW = 84, steps = 0; /* so many choices, whose names stand along the bar */
    void set (float v, bool a = false) { if (std::abs (v - value) > 0.0005f || a != automated) { value = v; automated = a; repaint(); } }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void type(); static juce::String clear (juce::String); static bool find (const std::function<juce::String (float)>&, const juce::String& typed, float now, float& out);
    juce::Rectangle<int> valueBox() const, track() const; void change (float v);
    bool held = false; float from = 0; std::unique_ptr<juce::TextEditor> box;
};
constexpr int kRow = 40, kRowSmall = 23;   // a setting with its range, and without

class PatternView : public juce::Component, public juce::FileDragAndDropTarget, public juce::DragAndDropTarget, public juce::TooltipClient, private juce::ScrollBar::Listener
{
public:
    explicit PatternView (Processor&); bool codeCursor() const; bool dropCode() { const bool had = codeCursor(); codeTrack = codeAt = -1; if (had) repaint(); return had; } std::function<void()> onLfo; std::function<void()> onMixer;
    void paint (juce::Graphics&) override; void resized() override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray&, int, int) override;
    bool isInterestedInDragSource (const SourceDetails& d) override { return ! d.description.toString().startsWith ("twinlane-"); }
    void itemDropped (const SourceDetails& d) override { filesDropped (juce::StringArray (d.description.toString()), d.localPosition.x, d.localPosition.y); }
    void tick(); // 30 times a second: paints what moved, and no more
    juce::String getTooltip() override;
    bool key (const juce::KeyPress&);
    void group (bool in); // the picked tracks: into a new group, or out of theirs
    void showCursor();
    void automationMenu (int track, int param); void clockMenu (int); void sendMenu (int);
    std::function<void (int chain)> onSendFx; std::function<void()> onGroupFx, onFx, onGroupAdd; std::function<void (int channel)> onCode;
    static juce::Colour groupColour (int i) { static const juce::uint32 c[] = { 0xff6fa3f5, 0xff5cc47a, 0xffee6a70, 0xff3f74d8, 0xff3a9a58, 0xffc94a55, 0xff9dc2ff, 0xff9ee0ab }; return juce::Colour (c[(size_t) i % 8]); }
private:
    enum Zone { none, trigger, audioLane, codeLane, curveLane };
    struct Lay { int x, trig, audio, curve, w; bool folded; int code = 0; }; // code: the width of the lane that starts code clips, 0 when it is not shown
    struct Hit { juce::Rectangle<int> r; int track, action; };
    enum Act { aMute, aSolo, aClock, aSync, aArm, aSource, aMonitor, aTrig, aAudio, aCodeOn, aScope, aName, aCurve, aStay, aWrap, aSend, aSendTo, aShift, aSendEnd, aLess, aMore, aMenu, aAdd, aGroup, aFx, aCode, mName, mMute, mFx, mLevel, mCode, mSpaceGrid, mSpaceCode, mSpaceBoth, mTerminal, mMixer, gMenu, gFold, gMute, gSolo, gLevel, gFx, gAdd, gAuto, sName, sMute, sFx, sLevel, sAdd, gDot, gSlot = gDot + 64 }; // gDot, gSlot: plus the effect's place in the chain
    Lay lay (int t) const; Lay groupLay (int g) const; int walk (int track, int group, Lay&) const; void groupLane (juce::Graphics&, int g, Lay); void groupCurveMenu (int g); int carrier (int g) const; int dragGroup = -1, slotDrag = -1; juce::Rectangle<int> fader; bool faderDrag = false; int dragOn = 0; int unusedSlot = 0, slotTo = -1; bool slotMoved = false; int fxRowAt (int y, int count) const { return juce::jlimit (0, count, (y - headH - 4 + 10) / 21); }
    int totalWidth() const; void freeze(); void master (juce::Graphics&); int rightW() const { const int n = p.song().backs(); return masterW + n * sendW + (n < tl::kReturns ? 20 : 0); } void sends (juce::Graphics&); int sendDrag = -1; std::array<juce::Rectangle<int>, tl::kReturns> sendFader; int gridRight() const { return getWidth() - rightW(); } juce::String sendText (int) const; int yOf (double line) const; double lineAt (int y) const;
    Zone zoneAt (juce::Point<int>, int& track) const;
    void header (juce::Graphics&, int t, Lay); void muteLane (int t, int lane); static bool perPattern() { return settings().getBoolValue ("mutePattern", false); } void triggers (juce::Graphics&, int t, Lay); void audio (juce::Graphics&, int t, Lay); void codeSteps (juce::Graphics&, int t, Lay); void codeStepMenu (int t, int line), nextClip (int t, int line); std::vector<int> writtenClips (int t) const; int lastClip = 0; bool everyCode = settings().getBoolValue ("codeColumns", false); int codeTrack = -1, codeAt = -1; bool codeWas = false, codeMoved = false; bool codePicked() const; bool moveCode (int to, bool undoable); // the picked step of a code lane; codeWas: it was picked before this click
    void curves (juce::Graphics&, int t, int par, juce::Rectangle<int>, int act, int who);
    void text (juce::Graphics&, const juce::String&, int x, int y, juce::Colour);
    void press (const Hit&, bool right);
    void trackMenu (int); void tracksMenu(); void groupMenu (int); std::vector<int> picked() const; juce::ModifierKeys mods; void bands (juce::Graphics&); int here() const { return p.song().posOf (p.ui.track); } int groupDrag = -1; float groupFrom = 0;
    void triggerMenu (int), curveMenu (int);
    void typePattern (int); void typeChar (juce::juce_wchar); void drawCurve (const juce::MouseEvent&);
    void copySelection(); void paste(); void clearSelection(); juce::Rectangle<int> selection() const; // x = tracks, y = lines
    int clipAt (int t, double line) const;
    // Clips on the twinlanes (ClipView.cpp)
    enum Grip { gMove, gStart, gEnd, gStretch, gFadeIn, gFadeOut, gBand }; struct Placed { int track; tl::Clip clip; };
    std::set<int> everyOn, everyIn; int everyTrack = -1; /* everyIn: only these patterns, or all */ void keepEverywhere (int track) { everyOn = clipsOn; everyTrack = track; }
    std::set<int> clipsOn; bool twinFocus = false, dragCopy = false, dragMoved = false, dropOnUp = false; int grip = gMove, aloneOnUp = 0; std::vector<Placed> held, shown, board; double boardLines = 0, boardSpeed = 1; int boardFrom = 0; juce::Point<int> bandTo; // held: as they were when the mouse went down; shown: as they are now; board: the clipboard
    void drawClips (juce::Graphics&, int t, Lay); bool clipDown (const juce::MouseEvent&, int t, double at); void clipDrag (const juce::MouseEvent&); void clipUp(); int gripAt (juce::Point<int>, int t, int& index) const;
    std::vector<Placed> chosen() const; void put (const std::vector<Placed>&, const std::set<int>& away); bool clipKey (int code, juce::ModifierKeys); void addTimeItems (juce::PopupMenu&, int t); void copyClips(), pasteClips (double at), nudgeClips (double lines, int tracks), splitClips (double at);
public:
    // Everything on one twinlane in all patterns is chosen: what is done to it is done in all of them. Any other choice ends that.
    bool everywhere() const { return everyTrack >= 0 && ! clipsOn.empty() && clipsOn == everyOn; } int everywhereOn() const { return everywhere() ? everyTrack : -1; } void chooseEverywhere (int track); juce::String everyPatternsText() const; bool locked() const { return settings().getBoolValue ("twinLock", false); } int everyPatterns() const { return (int) everyIn.size(); } // locked: whatever clip you take, the rest of its twinlane comes along
    std::vector<Placed> chosenClips() const { return chosen(); } void changeChosen (const std::function<void (tl::Clip&, int track)>&, bool undoable = true); void doubleClips(), dropClips(), clipMenu (int t, double line), timeMenu (int t); void mouseMove (const juce::MouseEvent&) override;
private:
    void scrollBarMoved (juce::ScrollBar*, double v) override { scrollX = (int) v; repaint(); }
public:
    void columns (int track, int by, bool allEmpty);
    void fit() { const int w = totalWidth(); if (w != fitted) { fitted = w; resized(); repaint(); } } // the bar follows what is there
private:
    int fitted = 0;

    Processor& p; juce::ScrollBar bar { false }; int scrollX = 0;
    std::vector<Hit> hits; juce::Font mono; float cw = 8;
    std::map<juce::String, juce::GlyphArrangement> glyphs;
    int anchorLine = -1, anchorTrack = 0;                 // block selection
    std::vector<std::vector<tl::Cell>> clipCells; std::vector<std::vector<tl::Fx>> clipFx;
    int dragClip = -1, dragTrack = 0, dragZone = 0; double dragGrab = 0, dragLine = 0, lastDraw = -1; bool wheelPart = false; float wheelAcc = 0;
    int top = 0; std::array<double, tl::kTracks> heads {}, twins {}; // positions held still until the next tick, so that what is painted in parts fits together
    std::vector<juce::int64> seen; juce::uint32 wholeAt = 0, busyAt = 0; bool ticked = false; int beat = 0; juce::Point<int> mouseWas;
    static constexpr int rowH = 18, gutter = 40, bandH = 20, headRows = 91, masterW = 122, sendW = 66, stride = 18, barH = 16; int headH = headRows; // taller when there are groups
};

// The patch of a modular synth, three ways: input boxes you type in, cables, or the whole patch as text.
class SynthView : public juce::Component
{
public:
    SynthView (Processor&, std::function<void (int key)> automate);
    void paint (juce::Graphics&) override; void resized() override; void refresh();
    juce::PopupMenu presetList (int slot); void presetMenu (juce::Component& at, int slot);            // slot: where the chosen synth goes
private:
    struct Card : juce::Component
    {
        Card (SynthView&, int id, int type); void paint (juce::Graphics&) override; void resized() override; void update(); void menu();
        void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override;
        juce::Point<int> jack (bool out, int port) const; int jackAt (juce::Point<int>, bool& out) const; int width() const, height() const;
        struct Box { std::unique_ptr<juce::TextEditor> text; std::unique_ptr<Btn> list; bool bad = false; };
        void applyBox (int input); bool hasFocusedBox() const { for (auto& b : boxes) if (b.text->hasKeyboardFocus (true)) return true; return false; }
        SynthView& v; int id, type; std::vector<std::unique_ptr<Knob>> knobs; std::vector<Box> boxes; int hold = 0, port = -1; float amountFrom = 0; // hold: 0 nothing, 1 title, 2 cable, 3 amount
    };
    struct Canvas : juce::Component { explicit Canvas (SynthView& s) : v (s) {} void paintOverChildren (juce::Graphics&) override; SynthView& v; };
    const tl::SynthPatch* patch() const; Card* card (int id) const; void layout(); void addMenu(); void jackMenu (int mod, bool out, int port); void connect (int from, int out, int to, int in);
    int slotAt (juce::Point<int>) const;
    Processor& p; std::function<void (int)> automate; Canvas canvas { *this }; juce::Viewport port; std::vector<std::unique_ptr<Card>> cards; juce::String built;
    enum View { asBoxes, asCables, asText }; int view = asText; bool cablesOn = false; void setView (int); void giveFocusBack(); void showText(); void applyText();
    Btn add { "+ Module" }, presets { "Presets" }, size { "..." }, boxB { "Boxes" }, cableB { "Cables" }, textB { "Text" }; int dropAt = -1;
    juce::TextEditor code; juce::String note; bool noteBad = false, typed = false, past = false; int caretWas = -1;
    struct { bool on = false, fromOut = true; int mod = 0, port = 0; juce::Point<int> at; } loose; // the cable in the hand
};

struct CodeDoc { juce::CodeDocument doc; };
struct CodeBox : CodeDoc, juce::CodeEditorComponent // a code editor that knows what Ctrl+Enter means
{
    enum Lang { sc, cs, ck }; explicit CodeBox (int language = sc); const int lang; static juce::CodeTokeniser& words (int language = sc); std::function<void()> onRun, onEval, onLeave, onPanic; juce::String block(); void paintOverChildren (juce::Graphics&) override;
    bool keyPressed (const juce::KeyPress&) override; void caretPositionMoved() override; void focusLost (FocusChangeType) override; ~CodeBox() override;
    std::function<void (const juce::String& word)> onHelp; std::function<juce::StringArray()> names; juce::String wordAtCaret(); void takeSuggestion(); // see HelpView.cpp
private:
    int litFrom = -1, litTo = -1, litCount = 0; void light (int from, int to); // the lines that just ran
    struct Suggest; std::shared_ptr<Suggest> suggest; bool typed = false; void hideSuggestions(); void updateSuggestions(); bool suggestKey (const juce::KeyPress&);
};

// A synth from the library: where it comes from, and a slider for each of its settings.
class LibraryView : public juce::Component
{
public:
    LibraryView (Processor&, std::function<void (int key)> automate, int pad = -1); // with a pad: the synth on that pad of the rack
    void paint (juce::Graphics&) override; void resized() override; void refresh();
    static juce::PopupMenu menu (Processor&, std::function<void (int synth)> chosen); // every synth, by kind
private:
    void change (const std::function<void (tl::LibPatch&)>&, bool undoable = true); const int pad;
    const tl::LibPatch* patch() const; void step (int by); void choose (int synth); void layout();
    Processor& p; std::function<void (int)> automate; juce::Viewport port; juce::Component inner; std::vector<std::unique_ptr<Knob>> knobs; juce::String built; Btn pick { "" }, prev { "<" }, next { ">" }, dice { "Random" }, reset { "Reset" }, code { "Code" }, setA { "Set A" }, setB { "Set B" }; Knob morph; void keep (int side); std::map<juce::String, std::array<std::vector<float>, 2>> ends; Knob level; float colW = 0;
};

// A plug-in instrument: its window, and the knobs that can be automated from here.
void addPluginKnobItems (juce::PopupMenu&, Processor&, int id, const tl::PluginRef&);
class PluginView : public juce::Component
{
public:
    PluginView (Processor&, std::function<void (int key)> automate); void paint (juce::Graphics&) override; void resized() override; void refresh();
private:
    const tl::Instrument* inst() const; void layout();
    Processor& p; std::function<void (int)> automate; Btn openB { "Open its window", col::inst }, knobB { "Knobs..." }; Knob level; juce::Viewport port; juce::Component inner; std::vector<std::unique_ptr<Knob>> knobs; juce::String built;
};

class PadsView;
// Records a sound and lets you hear it before it replaces anything.
// The LFOs: a drawn shape, how fast it goes round, and the controls it moves.
class LfoView : public juce::Component
{
public:
    explicit LfoView (Processor&); ~LfoView() override; void paint (juce::Graphics&) override; void resized() override; void refresh(); void tick();
private:
    struct Row; struct Canvas : juce::Component
    {
        explicit Canvas (LfoView& v) : view (v) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override;
        juce::Rectangle<float> area() const; juce::Point<float> spot (const tl::LfoPoint&) const; void draw (juce::Point<float>, bool fine); LfoView& view; int hold = -1, bending = -1, lastStep = -1; float bendFrom = 0; bool shutting = false;
    };
    const tl::Lfo* lfo() const; void change (const std::function<void (tl::Lfo&)>&, bool undoable = true); void shapeMenu(), targetMenu(), nextShape (int by), useShape (tl::LfoShape);
    Processor& p; int snap = 16; juce::OwnedArray<Btn> picks; public: std::function<void (int key)> onAutomate; private: Btn cue { "A" }; Knob amount, times; Btn add { "+ LFO" }, onB { "On" }, more { "..." }, shapeB { "" }, prev { "<" }, next { ">" }, stepsB { "Steps" }, lineB { "Line" }, count { "" }, length { "" }, clock { "" }, restart { "" }, onceB { "Once" }, link { "", col::rec };
    Knob open, fall, swing, smooth, phase, speed; Canvas canvas { *this }; juce::Viewport port; juce::Component list; juce::OwnedArray<Row> rows;
};

void controllersMenu (Processor&, juce::Component& at);
class RecorderView : public juce::Component
{
public:
    RecorderView (Processor&, PadsView&); void paint (juce::Graphics&) override; void resized() override; void refresh(); void tick(); void opened(); void toggle(); std::function<void()> onClose;
private:
    enum Target { thisPad, thisSlot, newSlot, lane, padLayer }; bool isRack() const; juce::String where() const; void keep(); void placeStart (tl::Instrument*, int slot, int pad); void sources(), phoneMenu(), usePhone (const PhoneMic::Phone&), leavePhone(); bool ofPhone() const { return p.phone.chosen() && target != lane; } juce::uint32 looking = 0;
    Processor& p; PadsView& pads; int target = newSlot, how = Processor::startNow, bars = 0; bool nextPad = true, trim = true; int seen = -1; float meter = 0; juce::Rectangle<int> title, wave, bar;
    Btn to { "" }, from { "" }, start { "" }, length { "" }, rec { "Record", col::rec }, play { "Play" }, keepB { "Keep", col::play }, again { "Try again" }, nextB { "Next pad after Keep" }, trimB { "Trim silence at the start" }, done { "Done" };
};

class PadsView : public juce::Component, public juce::FileDragAndDropTarget, public juce::DragAndDropTarget
{
    friend struct AppTest;
public:
    explicit PadsView (Processor&); void paint (juce::Graphics&) override; void resized() override; void refresh(); void tick(); void mouseDown (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; } void filesDropped (const juce::StringArray&, int, int) override; bool isInterestedInDragSource (const SourceDetails&) override { return true; }
    void itemDropped (const SourceDetails&) override; void mouseDrag (const juce::MouseEvent&) override;
    void put (int pad, tl::SamplePtr); int sel = 0; void showSelected() { bank = sel / 16; resized(); refresh(); } std::function<void()> onFiles; bool filesOpen = false; bool isMatching() const { return matching >= 0; } void play (int pad, int vel);
private:
    const tl::Rack* rack() const; void changeRack (const std::function<void (tl::Rack&)>&, bool undoable = true); void change (const std::function<void (tl::Pad&)>&, bool undoable = true); void fill (int from, const juce::StringArray&);
    juce::Rectangle<int> cell (int k) const; int padAt (juce::Point<int>) const; void synthMenu(); juce::String viaName (const tl::Pad&) const; void editSynth(); void playKeys (bool quiet = false); bool keysOn() const;
public: void switchKeys();
private: void padMenu(); void kitMenu(); void loadPad(); void trackMenu (Btn&, bool forPad);
    Processor& p; void beginMatch (int pad); void endMatch(); void matchTo (int pad); void layerMenu(); void addLayer (tl::SamplePtr); juce::String codeText (int code) const; int bank = 0, matching = -1, rawSeen = 0, heard = 0, playing = -1; juce::uint32 lastRaw = 0; std::set<int> matched; juce::String said; bool saidBad = false; juce::Rectangle<int> guide; juce::Rectangle<int> grid, title; juce::OwnedArray<Btn> banks; std::array<Knob, 7> knobs; std::unique_ptr<juce::FileChooser> chooser;
    public: std::function<void (int chain)> onFx; private: Btn fxB { "fx", col::fx }; Btn learn { "Match pads" }, backM { "Back" }, skipM { "Skip this pad" }, fillM { "Fill the rest in order" }, wipeM { "Start over" }, doneM { "Done", col::play }, layersB { "" }, kit { "Kit" }, home { "" }, out { "", col::audio }, mode { "" }, choke { "" }, loop { "Loop" }, rev { "Reverse" }, load { "Load" }, waveB { "Edit" }, files { "Files" }, asSample { "Sample" }, asSynth { "Synth", col::code }, asBoth { "Both", col::code }, synthB { "" }, editB { "Edit" }, keysB { "Keys" };
};
// A pad's own SuperCollider code, in a small terminal.
struct PadCode : juce::Component, juce::Timer
{
    PadCode (Processor&, int slot, int pad, std::function<void()> hit); ~PadCode() override; void resized() override; void paint (juce::Graphics&) override; void timerCallback() override; void run(); void store();
    Processor& p; const int slot, pad; std::function<void()> hit; CodeBox box; Btn go { "Run  (Ctrl+Enter)", col::code }, play { "Play" }, ideas { "Examples" }; bool waiting = false; int count = 0; juce::String said;
};

class BrowserView : public juce::Component
{
public:
    BrowserView (Processor&, std::function<void (tl::SamplePtr)> load, bool forPads = false); static bool replaces() { return settings().getBoolValue ("browserReplaces", false); } void refresh(); // whether Load puts the file in the selected slot, in place of what is there
    ~BrowserView() override;
    void paint (juce::Graphics&) override; void resized() override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress&) override;
private:
    struct Row { juce::File file; bool folder; };
    void open (const juce::File&); void filter(); void select (int row, bool play); void hear (const juce::File&); void load(); void places(); void toggleBookmark(); juce::StringArray bookmarks() const;
    Processor& p; std::function<void (tl::SamplePtr)> loadTo; const bool forPads; juce::File folder; std::vector<Row> all, rows; int top = 0, sel = -1; juce::String info; juce::Rectangle<int> list;
    Btn up { "Up" }, place { "Places" }, star { "Bookmark" }, autoB { "Auto-play" }, loadB { "Load", col::inst }, stopB { "Stop" }, swapB { "Replace", col::inst }; NumberBox vol { "Vol", 0, 100, 5, 0 }; juce::TextEditor find;
    std::atomic<int> job { 0 }; juce::ThreadPool pool { 1 };
};

// What an instrument's held keys do: play once, repeat, or run an arp.
class KeysView : public juce::Component
{
public:
    explicit KeysView (Processor&); void resized() override; void refresh(); int wants() const; std::function<void()> onSize, onTonal; bool hidden = false; // onTonal: switches Keys on a drum rack. wants: the height it needs now
private:
    Btn tonal { "Keys" }; bool tonalOn() const; int which() const; const tl::KeyPlay* keys() const; void change (const std::function<void (tl::KeyPlay&)>&, bool undoable = true); void menu (Btn&, const juce::StringArray&, int now, std::function<void (tl::KeyPlay&, int)>); static float hzOf (float v) { return std::pow (20.0f, v) * 1.0f; }
    Processor& p; std::array<Btn, 3> modes { Btn { "" }, Btn { "" }, Btn { "" } }; Btn rate { "" }, latch { "Latch" }, order { "" }, chord { "" }, octaves { "" }, grid { "Grid notes too" }; Knob speed, length;
};
void lfoPointsMenu (Processor&, int inst, int pad, juce::Component* at); // which LFO moves the start, the end and the loop of a sample. pad: -1 for an instrument of its own
class SamplerView : public juce::Component, private juce::ScrollBar::Listener, public juce::FileDragAndDropTarget, public juce::DragAndDropTarget
{
public: std::function<void (int)>& onPadFx() { return pads.onFx; }
    SamplerView (Processor&, std::function<void (int key)> automate);
    void paint (juce::Graphics&) override; void resized() override; void refresh();
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray&, int, int) override;
    bool isInterestedInDragSource (const SourceDetails&) override { return true; }
    void itemDropped (const SourceDetails&) override; void itemDragMove (const SourceDetails&) override;
    void loadInto (int slot, tl::SamplePtr);
    void openFont (const juce::File&, int slot); /* -1: the first empty one */ void loadBeside (tl::SamplePtr, bool replace = false);  // replace: the selected slot or pad, whatever is there; else a free one
    void tick();
private:
    static constexpr int kChanW = 46; juce::Rectangle<int> chanBox (int slot) const; void editChannel (int slot); void channelMenu (int slot); // the box beside a name: the channel it plays on
    int dropAt = -1, carried = -1; bool dropOnto = false; juce::uint32 scrolled = 0; std::unique_ptr<juce::TextEditor> typing; void itemDragExit (const SourceDetails&) override { dropAt = -1; repaint(); } int rowAt (int y) const { return juce::jlimit (0, tl::kMaxInst - 1, top + (y - list.getY()) / 20); } bool ontoRack (const SourceDetails&) const;
    const tl::Instrument* inst() const; void load(); void sliceMenu(); void waveMenu (double at); void audition (int note);
    Processor& p; juce::Rectangle<int> list, wave; int top = 0, drag = -1, sounding = -1, held = -1, before = -1; /* held: the instrument the mouse has by its name; before: the one that was open */ Knob sense; Btn toGridB { "Into the grid", col::play }; void slicesMenu(); void setSense (float); const std::vector<tl::Hit>& hitsOf (const tl::SamplePtr&); std::vector<tl::Hit> hits; tl::SamplePtr hitsFor; std::array<float, 128> glow {}; std::array<juce::uint8, 128> litWas {}; int litFor = -1;
    void newMenu (bool replace = false); juce::PopupMenu everyInstrument (int slot, bool replace); std::unique_ptr<juce::Component> finder; void showFinder (std::unique_ptr<InstFinder>), placeFont (const juce::File&, int bank, int program, int slot, bool now = false, juce::String called = {}), fontFile (int slot), findFont(), switchDisk(); Btn fontB { "" }, diskB { "From disk" }; void replaceFile(); Btn swapB { "Replace" }, hearB { "Hear" }; static bool hears() { return settings().getBoolValue ("hearClick", true); } SynthView synth; LibraryView library; PluginView plugin; PadsView pads; KeysView keys; bool sizing = false; RecorderView recorder; bool recOpen = false; juce::ScrollBar slotBar { true }; int shownSlot = -1; void showSlots (int from); void scrollBarMoved (juce::ScrollBar*, double at) override { showSlots (juce::roundToInt (at)); } BrowserView files; Btn boardsB { "Controllers" }, backB { "< Drum rack" }, recB { "Record", col::rec }, newB { "New" }, fromB { "" }, toB { "" }, waitB { "Wait for sound" }, inB { "" }; juce::Rectangle<int> area;
    std::array<double, 4> at4 { -1, -1, -1, -1 }; std::function<void (int)> onAutomate; Btn lfoB { "LFO: start, end, loop", col::fx }; Btn waveB { "Edit" }, loadB { "Load" }, sliceB { "Slice" }, loopB { "Loop off" }, revB { "Reverse" }, oneB { "One-shot" };
    NumberBox root { "Root", 0, 127, 1, 0 };
    std::array<Knob, 6> knobs; std::unique_ptr<juce::FileChooser> chooser;
};

// The effects rack: one chain at a time, effects left to right in the order the sound runs.
class RackView : public juce::Component
{
public:
    RackView (Processor&, std::function<void (int key)> automate);
    void showGroup() { sel = tl::kGroupChain; } void showTrack() { if (sel >= tl::kGroupChain || isNotes()) sel = 0; } bool isNotes() const { return sel == tl::kNoteChain; } void showChain (int c) { sel = c; } bool isPad() const { return sel >= tl::kPadChain; } bool hasLevel() const { return sel >= tl::kPaths && ! isPad(); } void addMenu();
    void paint (juce::Graphics&) override; void resized() override; void refresh(); void mouseDown (const juce::MouseEvent&) override;
private:
    juce::Rectangle<int> who;
    struct Card : juce::Component
    {
        float shown = 1; Card (RackView&, int id); void paint (juce::Graphics&) override; void resized() override; void update(); void menu(); int height() const;
        void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
        juce::Rectangle<int> switchBox() const { return { getWidth() - 160, 5, 72, 18 }; } void mouseMove (const juce::MouseEvent& e) override { setMouseCursor (e.y < 28 && e.x < switchBox().getX() ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor); }
        RackView& rack; int id; std::vector<std::unique_ptr<Knob>> knobs; Btn target { "" }, shape { "" }; bool dragging = false, pressed = false; int band = 4; void pickBand (int);
        struct Graph : juce::Component
        {
            explicit Graph (Card& c) : card (c) {} Card& card; std::array<float, tl::kFxKnobs> v {}; int hold = 0; juce::Point<float> from; // hold: 1 a handle, 2 a fader
            juce::Rectangle<int> plot() const, fader (int band) const; juce::Point<float> handle (int band) const; void put (int knob, float); void bandMenu (bool all);
            void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
        }; std::unique_ptr<Graph> graph;
        struct Steps : juce::Component, juce::SettableTooltipClient // the arp's rhythm: a bar for every step, how loud it is
        {
            explicit Steps (Card& c) : card (c) {} Card& card; std::array<float, 16> v {}; int count = 16, hold = -1; float want = 0; void paint (juce::Graphics&) override; void set (const juce::MouseEvent&, bool first); int at (int x) const { return juce::jlimit (0, count - 1, x * count / std::max (1, getWidth())); }
            void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent& e) override { if (hold >= 0) set (e, false); } void mouseUp (const juce::MouseEvent&) override;
        }; std::unique_ptr<Steps> steps;
    };
    tl::FxChain chain() const { return p.song().chain (p.ui.track, sel); }
    void targetMenu (int id); void earMenu (int id); void loadCab (int id); void stack (int which); int slotAt (int y) const; void nudge (int slot, int by);
    Processor& p; std::function<void (int)> automate; int sel = 0, dropAt = -1; Btn notesTab { "Notes", col::play }, write { "Write into the grid", col::play }; void writeNotes(); juce::String built, laid;
    std::map<int, std::set<int>> resting; Btn bypass { "Bypass all", col::rec }; juce::OwnedArray<Btn> tabs; Btn add { "+ Add effect" }, mute { "Mute", col::rec }; Knob level; int busKey() const { return sel == tl::kMasterChain ? (int) tl::kMasterVolKey : sel >= tl::kGroupChain ? tl::kGroupVolKey + sel - tl::kGroupChain : tl::kReturnVolKey + sel - tl::kPaths; } bool isBus() const { return sel >= tl::kPaths; } float& busLevel (tl::Song&) const; bool& busMute (tl::Song&) const; juce::Viewport port; juce::Component strip; std::vector<std::unique_ptr<Card>> cards;
    std::unique_ptr<juce::FileChooser> chooser; std::unique_ptr<juce::Component> finder; int findFor = 0; struct Finder; // the search over everything that can be added
};



// Everything about the selected channel except its sound, effects and code.
class ChannelView : public juce::Component
{
public:
    ChannelView (Processor&, PatternView&); void paint (juce::Graphics&) override; void resized() override; void refresh(); void tick();
private:
    void keyboardMenu();
    Processor& p; PatternView& view; std::array<Knob, tl::kParams> knobs; Knob level, codeLevel; juce::TextEditor name;
    Btn twinTime { "" }, twinShift { "Shifts with track", col::audio }; Btn clock { "" }, sync { "Restart with master" }, mute { "Mute", col::rec }, solo { "Solo" }, arm { "Rec: twinlane", col::rec }, src { "Rec: input", col::rec }, both { "Rec: in+notes", col::rec }, mon { "Hear input" }, toNotes { "Rec: notes", col::rec }, keyb { "" }, trig { "Play: notes", col::inst }, twin { "Play: twinlane", col::audio }, stay { "Stay", col::audio }, wrap { "Wrap", col::audio }, send { "Send", col::audio }, to { "" };
    Btn gs { "Guitar synth", col::inst }, gsBypass { "Bypass", col::rec }, gsNotes { "" }, gsLive { "Guitar plays notes", col::inst }, gsPlays { "" }, gsPatch { "" }, gsOpen { "Open guitar synth", col::inst }; Knob sense; void playsMenu(), synthMenu(), synthOn (bool);
    std::vector<std::pair<juce::String, int>> labels; juce::Component inner; juce::Viewport port;
};

// The settings of the step under the cursor, along the bottom.
class StepView : public juce::Component
{
public:
    explicit StepView (Processor&); void paint (juce::Graphics&) override; void resized() override; void refresh();
private:
    std::array<juce::int64, 7> seen {}; tl::Cell* cell (tl::PatternTrack&) const; const tl::Cell& now() const; void apply (int which, float v);
    Processor& p; std::array<Knob, 9> knobs;
};

// The same place, when clips on a twinlane are chosen: what they are like.
// Below the grid: sends all the notes, or all the audio, of the track you are on to another track, and clears them.
class LaneBar : public juce::Component
{
public:
    LaneBar (Processor&, PatternView&); void paint (juce::Graphics&) override; void resized() override; void refresh();
private:
    void sendMenu (bool audio), send (bool audio, int pattern, int track), clear (bool audio), say (const juce::String&);
    Processor& p; Btn genB { "Generate...", col::play }, rollB { "Piano roll" }, patB { "Patterns" }, renderB { "Render...", col::inst }, notes { "Send notes to..." }, noNotes { "Clear grid" }, gridEvery { "Clear grid in all" }, audio { "Send audio to..." }, noAudio { "Clear twinlane" }, textB { "Text" }, every { "Lock audio", col::audio }, noEvery { "Clear audio in all" }; PatternView& view; juce::Rectangle<int> name;
};
class ClipView : public juce::Component
{
public:
    ClipView (Processor&, PatternView&); void paint (juce::Graphics&) override; void resized() override; void refresh(); bool wanted() const { return ! view.chosenClips().empty(); }
private:
    Processor& p; PatternView& view; enum { cGain, cPitch, cSpeed, cIn, cOut, cStart }; std::array<Knob, 6> knobs; Btn split { "Split" }, turn { "Reverse" }, loud { "Normalise" }, quiet { "Mute" }, twice { "Duplicate" }, more { "More..." };
};

struct LogBox : juce::TextEditor { LogBox(); void show (Processor&); int seen = -1; };

class MixerView : public juce::Component, public juce::TooltipClient, private juce::ScrollBar::Listener
{
public:
    explicit MixerView (Processor&); void paint (juce::Graphics&) override; void resized() override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; juce::String getTooltip() override;
    std::function<void (int chain)> onEffects; std::function<void()> onClose; std::function<void (int key)> onAutomate;
private:
    enum { track, group, back, main }; enum { muted, soloed, effects, pan, level, number, peak, name, closeIt, addBack }; struct Strip { int kind = track, n = 0; }; struct Hit { juce::Rectangle<int> r; Strip s; int action = -1; };
    int right() const; std::vector<Strip> strips() const; int keyOf (Strip) const; float setting (Strip) const, now (Strip) const, yOf (float) const; void draw (juce::Graphics&, Strip, int x); void scrollBarMoved (juce::ScrollBar*, double v) override { from = juce::roundToInt (v); repaint(); }
    Processor& p; juce::ScrollBar bar { false }; juce::Rectangle<int> area, fader; std::vector<Hit> hits; Hit held; int from = 0, key = 0, owner = 0; float start = 0; std::map<std::pair<int, int>, float> peaks;
};

// The clip launcher: every channel is a column of code clips with an FX cell, and the master has one too.
struct PdPane; struct StackPane; juce::Component* makeClipRoll (Processor&, std::function<std::pair<int, int>()> which);
class CodeView : public juce::Component, public juce::FileDragAndDropTarget, private juce::ScrollBar::Listener
{
public:
    explicit CodeView (Processor&); ~CodeView() override; void paint (juce::Graphics&) override; void resized() override; void refresh(); void open (int channel, int row = -1); void store(); void tick();
    void mouseDown (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    std::function<void()> onClose; bool isInterestedInFileDrag (const juce::StringArray&) override { return true; } void filesDropped (const juce::StringArray&, int, int) override; void addSound (int channel, int row, int at, const juce::File&), chooseSound (int channel, int row, int at);
private:
    std::unique_ptr<StackPane> stack;
    struct Hit { juce::Rectangle<int> r; int channel, row, action, at = -1; }; enum { pick, launch, halt, scene, muted, soloed, stopAll, tape, tapeAll, outTo, addTo, remove, addChannel, lessChannel, more }; void deleteChannel (int channel, bool ask); // at: its place in the stack
    void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; int dragCh = -1, dragRow = -1, overCh = -1, overAt = -1, scrollY = 0, rowsShown = 5; float wheel = 0; int tallest() const, rowsWanted() const; void addMenu (int channel, int at), blockMenu (int channel, int row, int at), learnItems (juce::PopupMenu&, int does, int channel, int row), launchMenu (int does, int channel, int row), channelMenu (int channel), soloChannel (int channel, bool alone); bool dragging = false; juce::Point<int> dragAt; void outMenu (int channel);
    int channelAt (int i) const; void help(); void samples();
    CodeBox scBox, csBox { CodeBox::cs }, ckBox { CodeBox::ck }; CodeBox* box = &scBox; std::unique_ptr<tl::PatchPlug> pd; std::unique_ptr<PdPane> pane; juce::String patchText; int shown = 0; /* the language: SuperCollider, Csound, ChucK, Pure Data; 4: a clip of notes or of sound */ bool native() const; void showBlock(), focus();
    Processor& p; LogBox log; std::vector<Hit> hits; int ch = 0, row = 0, scrollX = 0, songWas = 0; juce::Rectangle<int> grid; bool loaded = false; juce::ScrollBar bar { false }; int widest() const; void scrollBarMoved (juce::ScrollBar*, double v) override { scrollX = juce::roundToInt (v); repaint(); }
    Btn run { "Run  (Ctrl+Enter)", col::code }, stop { "Stop" }, when { "" }, after { "" }, power { "" }, examples { "Examples" }, insts { "Guide" }, loadB { "Load" }, saveB { "Save" }, sampleB { "Record", col::rec }, sampleHow { "" }, close { "Back to the grid" }; std::unique_ptr<juce::FileChooser> chooser; void trackerMenu (juce::PopupMenu&); void loadMenu(), saveBlock(), loadFile (const juce::File&);
};

constexpr int helpWindow = 5, scoreWindow = 6, sampleWindow = 7, keysWindow = 8, commandWindow = 9, guitarWindow = 10, textWindow = 11, generateWindow = 12, inputWindow = 13, updateWindow = 14, patternWindow = 15, looperWindow = 16, rollWindow = 17, addOnWindow = 18, mappingWindow = 19; juce::Component* makeMappingView (Processor&); void mappingMenu (Processor&, const tl::CcMap&, juce::PopupMenu&); juce::Component* makeAddOnView(); juce::Component* makeRollView (Processor&); juce::Component* makeLoopView (Processor&); juce::Colour loopColour (int state); void sampleButtons (Processor&, juce::TextButton& rec, juce::TextButton& how, std::function<int()> channel, std::function<juce::String()> name, std::function<void()> run); void showSampling (Processor&, juce::TextButton& rec, juce::TextButton& how); juce::Component* makePatterns (Processor&); juce::Component* makeUpdateView(); juce::Component* makeInputView (Processor&); int loudestInput (const std::vector<float>& levels); juce::PopupMenu guitarRulesMenu (Processor&); juce::Component* makeGeneratorView (Processor&); int voiceFor (tl::Song&, const tl::MidiPart&, int track, int selected, bool own); /* what plays a part: what is there, or something new */ juce::Component* makePatternTextView (Processor&); juce::Component* makeGuitarView (Processor&); void switchGuitar (Processor&, int track, bool on); bool isMidiFile (const juce::String& path); juce::String midiSays (const juce::File&); void dropMidi (Processor&, const juce::StringArray& files, int track); juce::Component* makeCommandsView (Processor&); juce::Component* makeKeysView(); juce::Component* makeSampleView (Processor&); juce::Component* makeTerminal (Processor&); void editSample (Processor&, int layer = 0); juce::Component* makeScoreView (Processor&); juce::Component* makeHelpView (Processor&); void showHelp (Processor&, const juce::String& word, int language = 0); std::function<void (const juce::String& word, int language)>& helpFromPatch(); /* the windows of patches do not know the program they are in */ juce::StringArray codeNames (Processor&);
void showExport (Processor&); std::unique_ptr<juce::DocumentWindow>& exportWindow(); // which tracks and patterns to write as files
std::unique_ptr<juce::Component> makeLogoScope (Processor&); juce::DocumentWindow* openWindow (Processor&, int which); // see windowNames()
const juce::StringArray& windowNames(); void closeWindows (Processor&); bool windowIsOpen (Processor&, int which);

// The song as blocks: pick one or many, then duplicate, delete or move them.
class SongBar : public juce::Component, public juce::TooltipClient
{
public:
    SongBar (Processor&, bool wrap); void paint (juce::Graphics&) override; void resized() override; void refresh(); int height() const;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    static std::vector<int> targets (Processor&); static void go (Processor&, int block); static void step (Processor&, int by, bool extend); static void duplicate (Processor&, bool fresh); static void erase (Processor&); static void move (Processor&, int by); static void repeat (Processor&, int times, bool undoable = true); static int blocks (Processor&);
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { over = overLoop = -1; repaint(); } void mouseUp (const juce::MouseEvent&) override; juce::String getTooltip() override;
    static constexpr int loopH = 18, timesH = 22, topH = loopH + timesH; // the row of loop switches, and the row of numbers under it
    static void loop (Processor&, int block, bool on);
private:
    bool onTimes (int block, juce::Point<int> q) const { return cell (block).withTrimmedTop (loopH).removeFromTop (timesH).contains (q); } bool onLoop (int block, juce::Point<int> q) const { return cell (block).removeFromTop (loopH).contains (q); } int overLoop = -1, looping = -1; bool loopTo = false; void timesMenu (int block), pickForTimes (int block); int over = -1, timing = -1, timesFrom = 1; bool timesMoved = false;
    static constexpr int rowH = 70; int cellW() const { return wrap ? 40 : 34; } int perRow() const, room() const; void scroll (int by); juce::Rectangle<int> cell (int i) const; int blockAt (juce::Point<int>) const; void range (int to); void menu();
    Processor& p; bool wrap, looked = false; int left = 0, drag = -1, seen = -1; Btn less { "<" }, more { ">" };
};
struct SongPanel : juce::Component, juce::ChangeListener
{
    explicit SongPanel (Processor&); ~SongPanel() override; void refresh(); void resized() override; void paint (juce::Graphics&) override; void changeListenerCallback (juce::ChangeBroadcaster*) override { refresh(); }
    Processor& p; SongBar bar; juce::Viewport port; Btn dup { "Duplicate" }, rep { "Repeat" }, early { "Earlier" }, late { "Later" }, del { "Delete" }, all { "Select all" };
};

class Editor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer, private juce::ChangeListener
{
public:
    friend struct AppTest; explicit Editor (Processor&); ~Editor() override; void setAudioOnly (bool), showVideo (bool);
    void paint (juce::Graphics&) override; void resized() override;
    bool keyPressed (const juce::KeyPress&) override; bool keyStateChanged (bool) override;
    void mouseDown (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
private:
    void timerCallback() override; void changeListenerCallback (juce::ChangeBroadcaster*) override { refresh(); }
    void refresh(); void releaseKeys (bool all); void fileMenu(); void windowMenu(); int noteForKey (int code) const; void showTab (int); void showCode (bool);
    void openFile(); void saveFile (bool as = false); enum Shows { showName, showScope, showBoth, showLogo }; static int shows(); /* the song's name in the title bar, a scope where the logo is, both, or neither */ void setShows (int); static bool showsName() { return shows() == showName || shows() == showBoth; } std::unique_ptr<juce::Component> logoScope; void nameWindow(); void placeScope() { if (logoScope) { auto r = logo.reduced (8, 0); r = r.withSizeKeepingCentre (std::min (r.getWidth(), 420), r.getHeight()); logoScope->setBounds (r); logoScope->setVisible (r.getWidth() > 40); } } Btn nameB { "Name", col::play }; std::unique_ptr<juce::Component> eyesB; void titleButtons(); void setCurrent (const juce::File&); void exportTo (bool midi, int how = 0, bool picked = false); juce::String chainText() const; bool setChain (const juce::String&);
    Processor& p; Look look; juce::TooltipWindow tips { this, 600 };
    Btn file { "File" }, windows { "Windows" }, playB { "Play", col::audio }, allOff { "Stop all", col::rec }, startB { "To start" }, recB { "Rec / edit", col::rec }, mode { "Pattern" }, follow { "Follow" }, quant { "Quantise" }, chordB { "Chord" }, click { "Click" }, undoB { "Undo" }, commandsB { "Commands" }, addPat { "+ Pattern" }, dupPat { "Duplicate" }, delPat { "Delete" }, allPat { "All" }, offB { "Note off (A)" }, codeB { "Clips", col::code }, videoB { "Video", col::code };
    NumberBox bpm { "BPM", 20, 999, 1, 1 }, lpb { "Steps/beat", 1, 32, 1, 0 }, pat { "Pattern", 1, 999, 1, 0 }, lines { "Steps", 1, 512, 1, 0 }, oct { "Octave", 0, 8, 1, 0 }, step { "Advance", 0, 16, 1, 0 };
    void videoPressed(); juce::TextEditor chain; enum Tab { tChannel, tSound, tEffects, tFiles, tLfo }; std::array<Btn, 5> tabs { Btn { "Channel" }, Btn { "Sound" }, Btn { "Effects" }, Btn { "Files" }, Btn { "LFO" } }; int tab = tSound; bool coding = false, mixing = false; void showMixer (bool); std::unique_ptr<juce::Component> film; int drawnBy = -1; void playPause (bool fromCursor); bool away() const { return coding || film != nullptr; } /* film: the video editor, in place of everything below the two rows of buttons. away: the pattern is not in view */ bool onStage() const { return film != nullptr && p.song().stage; } /* the keys play notes while the pictures are in view */ void opened (const juce::File&); void askForCode(); bool noteKey (int code); bool tabDown = false, tabUsed = false, tabBack = false; void goTo (int digit); void nameTabs();
    int tickCount = 0; std::array<juce::int64, 5> songSeen {}; juce::String saidLast;
    PatternView view; SamplerView sampler; RackView rack; BrowserView browser; LfoView lfo; ChannelView channel; StepView steps; LaneBar lanes; ClipView clips; MixerView mixer; CodeView code; SongBar song; SongClock songClock { p };
    juce::Rectangle<int> meter, panel, logo, status; size_t shownTracks = 0; int panelW = 420; bool sizing = false; std::map<int, int> held; std::unique_ptr<juce::FileChooser> chooser; juce::File current; float cpuShown = 0; int dropsSeen = 0; juce::uint32 dropsAt = 0;
};
