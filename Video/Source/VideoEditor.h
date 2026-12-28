#pragma once
#include "VideoProcessor.h"
#include "Ui.h"
#include "Help.h"
#include "MixerView.h"
#include "CodeWindow.h"
namespace tv
{
struct Painter : juce::Thread // draws the picture while the window is open
{
    Painter (VideoProcessor&); ~Painter() override { stopThread (10000); } void run() override; VideoProcessor& p; Renderer r; std::atomic<int> w { 640 }, h { 360 }, version { -1 }; juce::Image picture; juce::CriticalSection lock; juce::Image get() { const juce::ScopedLock l (lock); return picture; } std::atomic<float> took { 0 }; std::atomic<int> shown { 0 };
};
struct Stage : juce::Component // the picture. Every clip in it is a window: a click chooses it, a drag moves it, its corners size it
{
    Stage (VideoProcessor& q, Painter& a) : p (q), paintr (a) { setOpaque (true); } void paint (juce::Graphics&) override; juce::Rectangle<float> area() const; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void clipMenu(); std::function<void()> onDouble;
    using Point = juce::Point<float>; std::array<Point, 4> corners (const Renderer::Box&) const; int cornerAt (Point) const; int clipAt (Point) const; bool boxOf (int id, Renderer::Box&) const; int corner = -1; float size0 = 1, long0 = 1; Point still, along, from0; Renderer::Box box0; VideoProcessor& p; Painter& paintr; bool bare = false, first = false, moving = false; float x0 = 0, y0 = 0; juce::uint32 lastWheel = 0;
};
void setValue (VideoProcessor&, int clip, int param, float v, bool step); // on the curve when it is automated
enum Spot { spotTopLeft, spotTopRight, spotBottomLeft, spotBottomRight, spotCentre, spotFull, spotLeft, spotRight }; void placeClip (Clip&, Spot, float size, float shape, float screen); // a window in a corner. shape: width by height of its picture; screen: of the video
void toggleCurve (VideoProcessor&, int clip, int param);
struct Timeline : juce::Component
{
    Timeline (VideoProcessor&); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void mouseMagnify (const juce::MouseEvent&, float) override; void addMenu (juce::PopupMenu&, double beat, int track); void clipMenu (int id, double beat); void trackMenu (int t), inputMenu (int t); void follow(); double snapped (double b, bool free = false) const; double beatAt (int x) const { return p.ui.from + (x - kHead) / p.ui.zoom; } int trackAt (int y, bool more = false) const;
    static constexpr int kHead = 216, kRuler = 24; std::function<void (double, int)> onImport; std::function<void (int)> onBounce; std::function<void()> onLookForCameras;
private:
    enum What { nothing, ruler, moveClip, left, right, fadeL, fadeR, point, trackOpacity }; float xOf (double b) const { return (float) (kHead + (b - p.ui.from) * p.ui.zoom); } int high (int t) const, topOf (int t) const; juce::Rectangle<float> boxOf (const Project&, const Clip&, int t) const; What hit (juce::Point<int>, int& id, int& key) const; bool curveShown (const Clip&) const; float yOf (const Clip&, juce::Rectangle<float>, float v) const; void paintClip (juce::Graphics&, const Project&, const Clip&, int t); void zoomAt (int x, double by);
    VideoProcessor& p; What what = nothing; int id = 0, key = 0, track = 0; bool first = true; Clip was; double grab = 0; std::array<juce::Rectangle<int>, 5> headBoxes (int t) const; // name, mute, solo, opacity, blend; the swatch is in blend
    juce::Rectangle<int> armBox (int t) const; juce::Rectangle<int> swatch (int t) const;
};
struct CameraPanel : juce::Component, juce::Timer // the phones on this network
{
    CameraPanel (std::function<void (String)> done, String only = {}); void paint (juce::Graphics&) override; void resized() override; void timerCallback() override; void join();
    juce::SharedResourcePointer<Phones> phones; juce::StringArray webcams; std::vector<std::unique_ptr<Btn>> webcamList; std::function<void (String)> ready; Phones::Known chosen; std::vector<Phones::Known> shown; std::vector<std::unique_ptr<Btn>> list; juce::TextEditor code, address; Btn go { "Connect" }, other { "Use its address" }; bool trying = false; String text, wrong;
};
struct BouncePanel : juce::Component { BouncePanel (VideoProcessor&, int track); void paint (juce::Graphics&) override; void resized() override; VideoProcessor& p; std::vector<std::unique_ptr<juce::ToggleButton>> ticks; Btn go { "Bounce" }; void look(); String warn; int wide() const { return 340; } };
struct Inspector : juce::Component
{
    Inspector (VideoProcessor&, Painter&); void refresh(); void resized() override; void paint (juce::Graphics& g) override { g.fillAll (col::panel); }
private:
    void build(); template <typename T> T* add (int h); void row (int param); void choice (const String& name, std::function<String (const Clip&)> value, std::function<void (juce::PopupMenu&, const Clip&)> fill); void colour (const String& name, juce::uint32 Clip::* which); void head (const String&); void note (const String&, bool wrong = false); void number (const String& name, float lo, float hi, float def, std::function<double (const Clip&)>, std::function<void (Project&, Clip&, float)>, std::function<String (float)>); void toggle (juce::PopupMenu&, const String& name, bool Clip::* which, const Clip&); void lfos (const Clip&);
    VideoProcessor& p; Painter& paintr; juce::Viewport port; juce::Component inner; std::vector<std::pair<std::unique_ptr<juce::Component>, int>> rows; std::vector<std::function<void (const Project&, const Clip*)>> updates; juce::SharedResourcePointer<Phones> phones; String built; juce::TextEditor* words = nullptr;
public:
    std::function<void (String id)> onRecordCamera, onPair; std::function<void (int clip)> onCode;
};
struct Output : juce::Component // the picture over a whole screen
{
    Output (VideoProcessor& p, Painter& a) : stage (p, a) { addAndMakeVisible (stage); stage.bare = true; setOpaque (true); setWantsKeyboardFocus (true); } void resized() override { stage.setBounds (getLocalBounds()); } bool keyPressed (const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey) { if (onClose) onClose(); return true; } return false; } std::function<void()> onClose; Stage stage;
};
struct Floating : juce::DocumentWindow // the picture in a window of its own, to move and size as you like
{
    Floating (VideoProcessor&, Painter&, std::function<void()> closed); void closeButtonPressed() override { if (onClose) onClose(); } void resized() override; std::function<void()> onClose; Stage* stage = nullptr;
};
class VideoEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    VideoEditor (VideoProcessor&); ~VideoEditor() override; void resized() override; void paint (juce::Graphics&) override; bool keyPressed (const juce::KeyPress&) override; bool isInterestedInFileDrag (const juce::StringArray&) override { return true; } void filesDropped (const juce::StringArray&, int, int) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; Painter painter; void showHelp (const String& page) { openHelp (help, page); } HelpWindow* helpWindow() { return help.get(); } CodeWindow* codeWindow() { return code.get(); } void openCode (int clip); void addClip (Kind, double beat, int track); void floatIt(); Floating* floatingWindow() { return floating.get(); } void testAdd (const String& camera) { addCamera (camera); } std::function<void()> testCamera() { return [this] { cameraPanel(); }; }
private:
    void timerCallback() override; void fileMenu(); void chooseFiles (double beat, int track, bool sound); void recordMenu(); void record (ScreenRecorder::Source, const String& layer, int like = 0); void cameraPanel(); void programMenu(); void addCamera (const String& id); void obsMenu(); void bouncePanel (int track); void exportMenu(); void exportTo (double quality, bool whole = false); void openFile(); void open (const File&); void save (bool as); void fullScreen (int display); void screenMenu(); void sure (std::function<void()>);
    struct RightClick : juce::MouseListener { std::function<void()> f; bool right = false; void mouseDown (const juce::MouseEvent& e) override { right = e.mods.isPopupMenu(); if (right && f) f(); } } syncMenu; void syncChoices(); VideoProcessor& p; Look look; Btn helpB { "Help" }, mixB { "Mixer" }, bounceB { "Bounce" }, fileB { "File" }, undoB { "Undo" }, redoB { "Redo" }, startB { "|<" }, playB { "Play", col::play }, loopB { "Loop" }, videoB { "+ Video" }, textB { "+ Text" }, synthB { "+ Synth" }, colourB { "+ Colour" }, soundB { "+ Sound" }, cameraB { "+ Camera" }, programB { "+ Program" }, hydraB { "+ Hydra" }, obsB { "OBS", col::play }, recB { "Record screen", col::rec }, syncB { "Sync", col::play }, capB { "Capture song", col::rec }, exportB { "Export" }, fullB { "Full screen" }, snapB { "Snap" }; Stage stage; Timeline line; Inspector inspector; MixerView mixer; std::unique_ptr<HelpWindow> help; std::unique_ptr<CodeWindow> code; std::unique_ptr<Output> output; std::unique_ptr<Floating> floating; juce::SharedResourcePointer<Phones> phones; std::unique_ptr<juce::FileChooser> chooser; int seen = -1, last = 0; String status, shownStatus; bool bad = false; bool sizing = false; juce::Rectangle<int> statusBox, timeBox; File exported; std::unique_ptr<juce::TooltipWindow> tips = std::make_unique<juce::TooltipWindow> (this, 600);
};
} // namespace tv
