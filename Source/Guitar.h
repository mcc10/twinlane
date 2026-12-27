#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Model.h"

// Notes out of a recorded guitar. The listening is done by Mercy Suite (github.com/LuckyCanary/mercy-suite), whose plug-in file also
// answers "make_tab" from outside: a text file says which sound, and the notes come back in another. On Windows that runs in a process
// of its own, so whatever happens there, Twinlane plays on.
namespace tl
{
struct HeardNote { double from = 0, to = 0; int pitch = 0, vel = 100; }; // seconds from the start of the sound
struct HeardTake
{
    SamplePtr sound; int inst = -1; bool asked = false; // inst: what plays the notes. asked: by hand, so say so when it finds nothing
    std::vector<HeardNote> notes; juce::String problem;
};

class GuitarEar : juce::Thread
{
public:
    GuitarEar() : juce::Thread ("guitar notes") {}
    ~GuitarEar() override { stopThread (8000); }
    void listen (HeardTake, const juce::File& mercy);
    bool collect (HeardTake&);                    // one that is done, if there is one
    int waiting() const { return left; }
    static juce::File findMercy (const juce::Array<juce::PluginDescription>&); // its plug-in file, or none
    static std::vector<HeardNote> read (const juce::String& reply, juce::String& problem);
    static void loudness (std::vector<HeardNote>&, const juce::AudioBuffer<float>&, double rate); // how hard each was picked
private:
    void run() override; void hear (HeardTake&, const juce::File& mercy);
    struct Job { HeardTake take; juce::File mercy; }; juce::CriticalSection lock; std::vector<Job> jobs; std::vector<HeardTake> done; std::atomic<int> left { 0 };
};

// Writes the notes under every piece of that recording that is still in the pattern, in place of the notes there. Returns how many, and the
// note columns they need.
struct Written { int notes = 0, cols = 1; };
Written writeHeard (PatternTrack&, int lines, const HeardTake&);
} // namespace tl
