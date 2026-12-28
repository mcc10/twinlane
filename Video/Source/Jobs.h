#pragma once
#include "Render.h"
#include <juce_audio_devices/juce_audio_devices.h>
namespace tv
{
struct Mix // the sound of the clips, ready to be played by any thread
{
    struct Item { SoundPtr s; Clip c; float gain; }; ProjectPtr p; std::vector<Item> items; void add (double b0, double b1, float* l, float* r, int n, double rate, bool guides) const; // from beat b0 to b1
    static std::shared_ptr<const Mix> make (ProjectPtr, const std::map<String, SoundPtr>&); bool silent() const { for (auto& i : items) if (i.gain > 0 && (i.c.v[pSound] > 0 || i.c.curves.count (pSound) || i.c.moved (pSound)) && ! i.c.guide) return false; return true; }
};
struct ExportSettings { File file; double from = 0, to = 0; int w = 1920, h = 1080, fps = 30; double quality = 1; bool sound = true; File matte; std::shared_ptr<const Mix> only; /* for a bounce: the file for what is see-through, and the sound of its layers alone */ };
void recall (const Project&, double beat, Live&); // the host's knobs as they were when the song was captured
class Exporter : public juce::Thread
{
public:
    Exporter (ProjectPtr, std::shared_ptr<const Mix>, ExportSettings); ~Exporter() override { stopThread (20000); } void run() override; std::atomic<float> progress { 0 }; std::atomic<bool> done { false }; String error; const ExportSettings set; // error may be read once done
private:
    void make(); ProjectPtr p; std::shared_ptr<const Mix> mix;
};
struct Together { std::atomic<int> waiting { 0 }; std::function<double()> beat; std::atomic<double> from { -1 }, t0 { 0 }; }; // t0: when, in milliseconds // several recorders that begin at the same moment, and at which beat that was
class ScreenRecorder : private juce::Thread
{
public:
    using Source = std::function<std::unique_ptr<ScreenGrabber> (String& error)>; ScreenRecorder (Source, int fps, File, std::vector<std::shared_ptr<SoundTap>>, std::shared_ptr<Together> = {}); ~ScreenRecorder() override { stopThread (20000); } void stop() { signalThreadShouldExit(); } bool running() const { return isThreadRunning(); } std::atomic<double> seconds { 0 }; std::atomic<int> late { 0 }; /* pictures that had to be filled in */ std::atomic<bool> done { false }, begun { false }; String error; const File file; String layer { "Screen" };
private:
    void run() override; void record(); Source source; int fps; std::vector<std::shared_ptr<SoundTap>> taps; std::shared_ptr<Together> with;
};
struct Microphone : SoundTap, juce::AudioIODeviceCallback // make and delete it on the message thread
{
    Microphone(); ~Microphone() override; void audioDeviceIOCallbackWithContext (const float* const* in, int ins, float* const* out, int outs, int n, const juce::AudioIODeviceCallbackContext&) override; void audioDeviceAboutToStart (juce::AudioIODevice* d) override { rate = d->getCurrentSampleRate(); } void audioDeviceStopped() override {} double rate = 48000; juce::AudioDeviceManager m;
};
} // namespace tv
