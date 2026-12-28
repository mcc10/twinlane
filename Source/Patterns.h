#pragma once
#include "Engine.h"
#include "Patch.h"

namespace tl
{
// The patterns of the Patterns window: code that plays the song's instruments. Each one has a clock of its own that follows the master's tempo or
// a channel's, at any speed. Those in Pure Data, Csound and ChucK run here, on the audio thread; SuperCollider runs its own (SuperCollider/twinlane.scd)
// and only its notes come by. What any of them plays leaves as notes, which the engine gives to an instrument on a channel, and writes down.
struct PatNote { int offset = 0, id = 0, note = 0, vel = 0, lane = 0, inst = -1; double len = -1; }; // lane: 0 for the pattern's own channel, else a channel by place, from 1. len: in samples, or less than 0 until a note with no velocity ends it
class PatternRack
{
public:
    static constexpr int kPats = 12, kBlock = CodeSource::kBlock; enum State { stopped, queued, playing, armed, broken };
    PatternRack(); ~PatternRack();
    // ---- message thread
    void launch (int id, std::shared_ptr<PatchCore>, double bars, bool bangToo); // in place of what plays. bars: on the next so many bars of its clock while the song plays, 0 for at once
    void keepSpare (int id, std::shared_ptr<PatchCore>); bool hasSpare (int id) const { return pats[(size_t) id].spared; } // ready for when the song starts
    void stop (int id), tidy(); void bang (int id, float beats); // beats: on the next so many beats of its own clock, 0 for at once
    void poke (int id, std::vector<int> path, int box, bool bang, float v);
    struct Setup { std::atomic<int> to { 0 }, inst { -1 }, clock { kMaster }, bangFrom { -1 }; std::atomic<float> ratio { 1 }, bangEvery { 0 }; std::atomic<bool> wanted { false }, muted { false }; }; std::array<Setup, (size_t) kPats> set; // muted: nothing of it is heard until it is launched again
    std::array<std::atomic<int>, (size_t) kPats> state {}; std::array<std::atomic<juce::uint32>, (size_t) kPats> bangs {}; // bangs: counts them, for the light
    std::array<std::atomic<juce::uint32>, (size_t) kPats> noteBangs {}; // those that a channel's notes ask of a pattern in SuperCollider
    // ---- audio thread
    void begin (const CodeClock&, const float* const* live, double rate, float* const* out); // out: two channels for each track and the master, to add its sound to
    void noteBang (int id, int offset); // the notes of another channel
    std::array<PatNote, 1024> notes; int numNotes = 0; void add (const PatNote& n) { if (numNotes < (int) notes.size() && ! set[(size_t) n.id].muted) notes[(size_t) numNotes++] = n; }
    std::atomic<juce::uint32> letGo { 0 };  // by id: everything it holds ends now
private:
    struct Unit { std::shared_ptr<PatchCore> core; double beat = -1.0e18, a = 0, b = 0, ratio = 1; int src = kMaster, late = 0; long last = -1; float gain = 1, to = 1, by = 0; bool bangToo = false; float line[2][kBlock * 2] {}; };
    struct Slot { std::shared_ptr<Unit> live, next, old, spare; std::atomic<bool> spared { false }; float wait = 0; bool waiting = false; int soon = -1; };
    struct Poke { std::vector<int> path; int box = 0; bool bang = false; float v = 0; };
    struct Command { enum Kind { put, spare, halt, strike, touch } kind = put; int id = 0; double bars = 0; std::shared_ptr<Unit> unit; std::shared_ptr<Poke> poke; };
    void send (Command), drop (std::shared_ptr<Unit>&), fade (std::shared_ptr<Unit>&); void play (int id, Unit&, bool speaks, const CodeClock&, const float* const* live, float* const* out);
    std::array<Slot, (size_t) kPats> pats; juce::SpinLock lock; std::vector<Command> asked, doing; std::vector<std::shared_ptr<const void>> bin, gone; double rate = 48000; juce::uint32 epoch = 0; bool ran = false;
};
struct PatternExample { juce::String lang, name, text; }; const std::vector<PatternExample>& patternExamples(); // the first of each language is what a new one begins with
} // namespace tl
