#pragma once
#include "Core.h"
namespace tv
{
class PitchFinder // one note at a time, from about 40 to 1500 Hz
{
public:
    void prepare (double rate); void put (const float* l, const float* r, int n); float find (float& sure); // the note as a MIDI number, or -1. put: the audio thread. find: another
private:
    static constexpr int kRing = 4096, kLag = 330, kWindow = 640; std::array<std::atomic<float>, kRing> ring {}; std::atomic<int> at { 0 }; int down = 4, step = 0; float a = 0, b = 0, sum = 0, k = 0.2f; std::atomic<double> rate { 12000 };
};
// How loud every channel is and which note it plays, when the editor is a part of Twinlane: what Twinlane Video Follow does for one track, on all of them at once.
class TrackEars
{
public:
    void prepare (double rate); void put (int track, const float* l, const float* r, int n); void settle (int n); // the audio thread: its sound, then once for every block
    void listen (double seconds); // another thread, about 50 times a second: which notes they are
    void read (Follow&) const; std::atomic<unsigned> used { 0 }; // used: the channels there are
private:
    struct Ear { PitchFinder finder; std::atomic<float> loud { 0 }, pitch { 0 }; float env = 0; bool put = false; }; std::array<Ear, (size_t) kTracks> ears; double rate = 48000; float up = 0.01f, down = 0.0001f;
};
} // namespace tv
