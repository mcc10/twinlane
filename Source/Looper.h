#pragma once
#include "Effects.h"
#include <mutex>

// The looper pedal: one loop, as an effect that can stand anywhere in a chain. Everything is recorded in pieces of memory that the
// message thread keeps in stock (tend), because the audio thread may not ask for any. A layer of overdubs keeps the pieces it
// changed as they were, so that undo and redo only swap pointers, however long the loop is.
namespace tl
{
struct LoopSync { juce::int64 start = 0; int len = 0; }; // the first looper of the song, for those that follow it. Audio thread only

namespace loop
{
enum Act { play, playUp, stop, undo, redo, clear, reverse, half, twice, once, kActs }; // play: the big button, record / play / overdub. playUp: it is let go
enum State { empty, waiting, recording, ending, playing, over, stopped, starting }; // waiting, starting: for the next bar. ending: recording until the bar is full
enum Knob { kTiming, kBars, kThen, kKeep, kFade, kDry, kKnobs };  // before the loop's level, which is the Mix knob
enum Timing { byBars, byFirst, isFree };
const char* actName (int); const char* actAbout (int); const char* stateName (int); const char* pressName (int); // pressName: what the big button does now
}

class Looper : public Device
{
public:
    static constexpr int kPiece = 16384, kPieces = 1024, kLayers = 8, kBack = 1 << 15; // 5 minutes and 49 seconds at 48000 Hz
    Looper(); ~Looper() override;
    void prepare (double rate) override; void reset() override; void process (float*, float*, int, const float*, const Context&) override;

    // Message thread
    void tend();                                        // tops up the stock of memory; call it often
    void tell (int act) { const int w = toldAt.load (std::memory_order_relaxed); told[(size_t) (w & 31)] = act; toldAt.store (w + 1, std::memory_order_release); }
    SamplePtr copy (const juce::String& name) const;    // what is in the loop now, without its undo
    void load (const SampleData&);                      // only before the audio thread has it
    std::vector<float> outline (int columns) const;     // how loud it is along its length
    std::atomic<int> state { loop::empty }, length { 0 }, head { 0 }, undos { 0 }, redos { 0 }, changes { 0 }, speedNow { 2 }; std::atomic<bool> backwards { false }, oneShot { false }, full { false }; std::atomic<float> loud { 0 }; double rateNow() const { return rate; }
    bool holds() const { return length.load() > 0; }

    // Audio thread, or before it starts
    void press (int act, juce::int64 at); bool leader = false;

private:
    struct Layer { std::array<float*, kPieces> was {}; int used = 0; };
    struct Due { juce::int64 at; int act; };
    double rate = 48000; std::array<std::atomic<float*>, kPieces> now {}; std::array<std::unique_ptr<Layer>, kLayers> layers; std::array<int, kLayers> order {}; int depth = 0, redoable = 0;
    // stock: made here, taken there. back: the other way
    std::vector<std::atomic<float*>> stock, returned; std::atomic<int> stockIn { 0 }, stockOut { 0 }, backIn { 0 }, backOut { 0 };
    std::array<std::atomic<int>, 32> told {}; std::atomic<int> toldAt { 0 }; int heardAt = 0; std::array<Due, 32> due {}; int dues = 0;
    std::vector<float> ring; // what came in just before, for a button pressed a little late
    int st = loop::empty, len = 0, target = 0, count = 0, tail = 0, speed = 2; double pos = 0; bool back = false, single = false, holding = false, dropRedo = false, overWhenDone = false; float gain = 0, dub = 0, jump[2] {}, last[2] {}; bool jumped = false;
    juce::int64 from = 0, lastTap = -1000000000, holdAt = 0, waitFor = 0; int before = 0, tapped = 0; const float* knobs = nullptr; const Context* cx = nullptr; int atSample = 0;
    mutable std::mutex hands; /* never on the audio thread: tend may throw memory away while a song is saved */ bool stopAfter = false, ran = false;
    float* take(); void give (float*); float read (double p, int c) const; void put (int i, float l, float r, float keep); bool own (int piece); float* slot (int piece);
    void act (int, juce::int64 t); void tap (juce::int64 t); void held(); void record (juce::int64 t); void begin (juce::int64 start, juce::int64 t); void finish (juce::int64 t); void done (int over, juce::int64 t); void startOver(); void endOver(); void takeBack(); void bringBack(); void forgetRedo(); void wipe(); void cut (juce::int64 t); void startPlay (juce::int64 t); void swap (int layer); bool grid (juce::int64 t, juce::int64& last, double& size) const; void click() { jumped = true; }
    int timing() const { return stepOf (knobs[loop::kTiming], 3); }
};
}
