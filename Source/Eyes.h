#pragma once
#include "Editor.h"

// The two eyes in the title bar. The closed one makes the screen black, the open one covers it with what the sound looks like. Each has an opacity, and a
// lock: locked it stays, and the mouse and keys go through it. Not locked, moving the mouse or a key ends it.
namespace eyes
{
enum Which { shut, open };
float opacity (int which); void setOpacity (int which, float); bool locked (int which); void setLocked (int which, bool); bool on (int which);
void toggle (int which, Processor&, juce::Component& back); void closeAll(); bool negative(); void setNegative (bool); float negativeOpacity(); void setNegativeOpacity (float); void negativeMenu (juce::PopupMenu&); juce::Colour tint(); void setTint (juce::Colour); juce::String tintName(); void tintMenu (juce::PopupMenu&); bool worksThrough (int which); void menu (int which, Processor&, juce::Component& back, juce::Component* at);
bool escape(); // Esc twice, quickly, closes both whatever their locks say. True: that was the second

// ---- what the open eye shows: layers, one over another, each with settings of its own. The idea of panes and layers, and which settings are worth having, is Sonic Visualiser's
enum Kind { wave, spectrogram, spectrum, stereo, kKinds }; extern const char* const kindNames[kKinds];
enum Scale { scaleDb, scaleDbSq, scaleMeter, scaleLinear, kScales }; enum Bins { allBins, peakBins, exactPeaks, kBins }; enum Norm { normNone, normColumn, normHybrid, kNorms }; enum Map { mapLog, mapMel, mapLinear, kMaps }; enum Source { srcBoth, srcLeft, srcRight, srcSide, kSources }; enum Plot { plotLines, plotSteps, plotBlocks, plotColours, kPlots }; enum Ruler { rulerNone, rulerHz, rulerPiano, kRulers }; enum Sides { sidesMixed, sidesApart, sidesButterfly, kSides };
struct Layer
{
    juce::String name; int kind = spectrogram, colour = 0, window = 12 /* a power of two */, scale = scaleDb, bins = allBins, norm = normNone, map = mapLog, source = srcBoth, plot = plotColours, ruler = rulerNone, sides = sidesMixed, pane = 0; // pane 0: the whole screen, else one of kPanes strips, from the top
    bool on = true, names = false, solid = false; float opacity = 1, turn = 0, seconds = 8, gain = 0, floor = -80, lo = 40, hi = 16000;
    bool operator== (const Layer&) const = default;
};
constexpr int kPanes = 4, kMostLayers = 8; int colourCount(); const char* colourName (int); juce::Colour colourAt (int map, float v, float turn);
Layer preset (int); const juce::StringArray& presetNames(); std::vector<Layer> layers(); void setLayers (std::vector<Layer>);
double placeOf (const Layer&, double hz); double hzAt (const Layer&, double place); // 0 at its lowest frequency, 1 at its highest
float strength (const Layer&, float magnitude);                                      // 0 to 1, by its scale, gain and floor
class Picture : juce::Thread // draws it away from the window's thread, for as long as anybody holds it
{
public:
    explicit Picture (Processor&); ~Picture() override; juce::Image get(); int shown() const { return count; } void size (int w, int h) { wantW = w; wantH = h; } static std::shared_ptr<Picture> shared (Processor&);
    static void column (const Layer&, const std::vector<float>& mags, double rate, int fft, std::vector<float>& out); // one column of a spectrogram: out has a value for every row, from the top
private:
    struct Run; void run() override; Processor& p; juce::CriticalSection lock; juce::Image image; std::atomic<int> count { 0 }, wantW { 1280 }, wantH { 720 }; std::vector<std::unique_ptr<Run>> runs;
};
void showSettings (Processor&); void closeSettings();
}
struct EyeButton : Btn // a click turns it on and off, the wheel sets its opacity, a right-click has the rest
{
    explicit EyeButton (int w) : Btn (""), which (w) {} int which; std::function<void()> onMenu; void paintButton (juce::Graphics&, bool, bool) override; void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onMenu) onMenu(); } else Btn::mouseDown (e); } void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) Btn::mouseUp (e); } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& d) override { eyes::setOpacity (which, eyes::opacity (which) + d.deltaY * 0.25f); repaint(); }
};
struct LockButton : Btn { LockButton() : Btn ("") {} void paintButton (juce::Graphics&, bool, bool) override; };
struct NegativeButton : Btn { NegativeButton() : Btn ("", col::play) {} void paintButton (juce::Graphics&, bool over, bool down) override; void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) { Btn::mouseDown (e); return; } if (! isEnabled()) return; juce::PopupMenu m; m.addSectionHeader ("Opacity of the negative"); eyes::negativeMenu (m); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this)); } void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) Btn::mouseUp (e); } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& d) override { if (isEnabled()) { eyes::setNegativeOpacity (eyes::negativeOpacity() + d.deltaY * 0.25f); repaint(); } } };
struct EyeBar : juce::Component, juce::Timer // both eyes with their locks
{
    EyeBar (Processor&, juce::Component& back); void resized() override; void timerCallback() override; static constexpr int kWide = 146; EyeButton shut { eyes::shut }, open { eyes::open }; LockButton lockShut, lockOpen; NegativeButton turn;
};
