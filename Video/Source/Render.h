#pragma once
#include "Core.h"
#include "Media.h"
#include "Phones.h"
#include "Hydra.h"

namespace tv
{
struct Hearing { std::array<float, 4> band {}; std::array<float, 512> wave {}; }; // how loud everything, the bass, the middle and the treble are, 0 to 1, and the last bit of the sound itself
class Ears // follows the loudness of the sound. One thread feeds it
{
public:
    void prepare (double rate); void feed (const float* l, const float* r, int n); Hearing hear() const;
private:
    double sr = 48000; float lo = 0, lo2 = 0, hi = 0; std::array<float, 4> env {}; float up = 0.01f, down = 0.0005f; std::array<std::atomic<float>, 4> out {}; std::array<std::atomic<float>, 1024> ring {}; std::atomic<int> at { 0 }; int skip = 0;
};

struct Live // what comes from outside the project: the host's knobs and the video synth plug-ins
{
    std::array<float, 8> layer { 1, 1, 1, 1, 1, 1, 1, 1 }; float fade = 0, hue = 0, synthWarp = 0, synthHue = 0, sat = 1; std::array<bool, 8> has {}; bool cameras = true; bool exact = false; double idle = 0; /* exact: for a file. idle: seconds that code goes on while the song stands still */ juce::uint8 ground = 0; /* what is behind everything: 0 black, 255 white */ Follow follow; std::array<SynthState, 8> synth;
};

void drawSynth (Frame&, const SynthState&, const Hearing&, Pool&);
SynthState synthOf (const Clip&, double beat, const Follow* = nullptr);

struct Paint { float cx = 0, cy = 0, scale = 1, turn = 0, opacity = 1; int blend = bNormal; std::array<float, 12> m { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0 }; float key = 0; juce::uint32 keyColour = 0; bool plain = true; const Frame* matte = nullptr; /* as big as the picture: how much of each colour is NOT see-through */ };
void colourMatrix (Paint&, float hue, float sat, float light, float contrast, float tint, juce::uint32 tintColour); // added to what is there
void draw (Frame& to, const Frame& from, const Paint&, Pool&);

class Renderer // one per place that needs pictures: it keeps the files open
{
public:
    FramePtr render (const Project&, double beat, int w, int h, const Hearing&, const Live&);
    void prepare (const Project&, double beat, int h); // opens the files of clips that come up soon
    struct Box { int id = 0; float cx = 0, cy = 0, hw = 0, hh = 0, turn = 0; bool whole = false; }; std::vector<Box> boxes() const { const std::lock_guard<std::mutex> l (lock); return shown; } // where each clip was in the last picture, in its heights; the one in front comes last. whole: text and the like, as big as the picture itself
    juce::String problem (int clip) const; int problemLine (int clip) const { return hydra.problemLine (clip); } // why its file does not show, or what is wrong with its code
private:
    struct Source { std::unique_ptr<VideoReader> matte; String path, error; std::unique_ptr<VideoReader> reader; int used = 0; }; std::map<int, std::shared_ptr<Source>> sources; std::map<String, FramePtr> pictures; struct Words { String key; FramePtr f; }; std::map<int, Words> words; mutable std::mutex lock; std::vector<Box> shown; int count = 0;
    struct Pair { FramePtr picture, matte; }; FramePtr source (const Project&, const Clip&, FramePtr& matte, double beat, int w, int h, const Hearing&, const Live&); FramePtr code (const Project&, const Clip&, double beat, int w, int h, const Hearing&, const Live&, const Frame* below); FramePtr text (const Clip&, double beat, int w, int h, const Follow*); std::shared_ptr<Source> open (const Clip&); juce::SharedResourcePointer<Pool> pool; juce::SharedResourcePointer<Phones> phones; Hydra hydra;
};
} // namespace tv
