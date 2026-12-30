#pragma once
#include "Model.h"
#include <array>
#include <atomic>

// Samples that are played from the disk. Their beginning stays in memory, so a note starts at once; a thread reads the rest while it sounds.
namespace tl
{
struct Stream // where the frames are
{
    juce::File file; juce::int64 at = -1, low = -1; int frames = 0, channels = 1; double rate = 44100; // at, low: the 16 bits, and the 8 below them, inside a SoundFont; -1: the file is a sound file
    struct Reader { virtual ~Reader() = default; virtual bool read (juce::int64 from, int n, float* l, float* r) = 0; };
    std::unique_ptr<Reader> open() const;
    static std::shared_ptr<const Stream> of (const juce::File&); // null: not a kind of file that can be read from anywhere
    SamplePtr head (int frames) const;                           // the beginning, with all of it behind it
};
// Which frame of the sample the k-th one that is heard is.
struct StreamWay
{
    juce::int64 from = 0, ls = 0, le = 0; int dir = 1, loop = loopOff;
    juce::int64 at (juce::int64 k, int* step = nullptr, juce::int64* run = nullptr) const // run: how many follow in that direction
    {
        const auto p = from + dir * k; if (step) *step = dir; if (run) *run = 1 << 30; if (dir < 0 || loop == loopOff) return p; if (p < le) { if (run) *run = le - p; return p; }
        const auto size = le - ls; auto q = (p - ls) % (loop == loopPingPong ? 2 * size : size); if (q < size) { if (run) *run = size - q; return ls + q; }
        q -= size; if (step) *step = -1; if (run) *run = size - q; return le - q; // as a sample in memory turns round
    }
};
class Feeder : juce::Thread
{
public:
    static constexpr int kRing = 65536; enum State { idle, claimed, wanted, closing };
    struct Slot
    {
        std::atomic<int> state { idle }; std::shared_ptr<const Stream> source; StreamWay way; std::atomic<juce::int64> base { 0 }, filled { 0 }, need { 0 }; std::atomic<bool> failed { false }; // the ring holds base..filled, and the voice is at need
        juce::HeapBlock<float> ring; std::unique_ptr<Stream::Reader> reader; bool opened = false;
        bool has (juce::int64 k) const { return k >= base.load (std::memory_order_acquire) && k < filled.load (std::memory_order_acquire); }
        float left (juce::int64 k) const { return ring[(size_t) (k & (kRing - 1))]; } float right (juce::int64 k) const { return ring[(size_t) (kRing + (k & (kRing - 1)))]; }
    };
    static std::shared_ptr<Feeder> get(); // one for all engines, for as long as there is one
    ~Feeder() override;
    Slot* claim (const std::shared_ptr<const Stream>&, const StreamWay&, juce::int64 first); // on the audio thread; null when all are taken
    void hurry() { notify(); }
private:
    Feeder(); void run() override; bool feed (Slot&); std::array<Slot, 192> slots; std::vector<float> l, r;
};
// What a voice holds on to. Letting go of it frees the slot.
struct StreamHold
{
    Feeder::Slot* slot = nullptr; StreamHold() = default; StreamHold (StreamHold&& o) noexcept : slot (std::exchange (o.slot, nullptr)) {} StreamHold& operator= (StreamHold&& o) noexcept { if (this != &o) { drop(); slot = std::exchange (o.slot, nullptr); } return *this; } ~StreamHold() { drop(); }
    void drop() { if (slot) slot->state.store (Feeder::closing, std::memory_order_release); slot = nullptr; }
};
}
