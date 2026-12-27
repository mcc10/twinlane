#pragma once
#include "Engine.h"
#include "Patch.h"

namespace tl
{
// Blocks of code in Pure Data, Csound and ChucK, beside those in SuperCollider. Each one that plays has an engine to itself.
// They work in the channel's code place: instruments add to the channel, effects change it. SuperCollider's blocks sit between the
// native effects that come before them in the stack and those that come after.
class BlockRack
{
public:
    static constexpr int kBlock = CodeSource::kBlock, kSlots = kCodeChannels * kCodeRows; enum State { stopped, queued, playing, armed }; // as CodeBridge::Cell
    BlockRack(); static int at (int c, int r) { return c * kCodeRows + r; }
    // ---- message thread
    void launch (int c, int r, std::shared_ptr<PatchCore>, int bars); // in place of what is there. bars: on the next so many bars of its channel, 0 for at once
    void launchAt (int c, int r, double beat);                       // the spare one, on that beat of its channel's clock
    void keepSpare (int c, int r, std::shared_ptr<PatchCore>); bool hasSpare (int c, int r) const { return slots[(size_t) at (c, r)].spared; } // ready for when the song starts, or its step comes
    void stop (int c, int r, double beat = -1.0e18), stopClips (int c, int bars), clear(); void wanted (int c, int r, bool on) { slots[(size_t) at (c, r)].wanted = on; }
    void order (int c, const std::vector<int>& effects, int before); void route (int c, int to) { routes[(size_t) c] = to; } // before: how many of those come before SuperCollider's
    // What the main terminal plays: beside the blocks, at once, and whether or not the song plays.
    static constexpr int kTerms = 12; void launchTerm (int i, int channel, std::shared_ptr<PatchCore>); void stopTerm (int i); bool termOn (int i) const { return terms[(size_t) i].state == playing; } std::atomic<bool> termsHushed { false };
    int state (int c, int r) const { return slots[(size_t) at (c, r)].state; } void tidy(); std::atomic<bool> hushed { false };
    // ---- audio thread, around the CodeSource
    void begin (const CodeClock&, const float** in, const float* const* live, double rate); void finish (const float* const* dry, float* const* out);
private:
    struct Unit { std::shared_ptr<PatchCore> core; double beat = -1.0e18; float gain = 1, to = 1, by = 0; int late = 0; float stash[2][kBlock] {}; };
    struct Slot { std::shared_ptr<Unit> live, next, old, spare; double off = 1.0e18; std::atomic<int> state { 0 }; std::atomic<bool> spared { false }, wanted { false }; };
    struct Command { enum Kind { put, cue, spare, halt, haltClips, wipe, term, termHalt } kind = put; int c = 0, r = 0, bars = 0; double beat = 0; std::shared_ptr<Unit> unit; };
    void send (Command); void drop (std::shared_ptr<Unit>&); void fade (std::shared_ptr<Unit>&, float secs); void obey (const Command&, const CodeClock&); void play (Unit&, const float* l, const float* r, float* a, float* b, const CodeClock&, int c); void effects (int c, bool before, float* l, float* r);
    std::array<Slot, (size_t) kSlots> slots; std::array<Slot, (size_t) kTerms> terms; std::array<int, (size_t) kTerms> termTo {}; float termHush = 1; juce::SpinLock lock; std::vector<Command> asked, doing; std::vector<std::shared_ptr<Unit>> bin, gone; double rate = 48000, nextBar (const CodeClock&, int c, int bars) const; juce::uint32 epoch = 0; const CodeClock* now = nullptr; float hush = 1;
    std::array<std::atomic<int>, kCodeChannels> routes; std::array<std::atomic<juce::uint32>, kCodeChannels> orders; std::array<std::atomic<int>, kCodeChannels> befores; std::array<bool, kCodeChannels> busy {}, sounds {}; std::array<std::array<std::array<float, kBlock>, 2>, kCodeChannels> sum {}, wet {};
};
struct QuietCode : CodeSource { int run (const float* const*, float* const* out, const float* const*, const CodeClock&, PadHit*) override { for (int c = 0; c < kCodeChannels * 2; ++c) if (out[c] != nullptr) std::fill_n (out[c], kBlock, 0.0f); return 0; } }; // stands in for SuperCollider while only the others play
} // namespace tl
