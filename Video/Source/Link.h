#pragma once
#include "Core.h"
namespace tv
{
// How the Video Synth plug-in shows its picture in the Video editor: it writes the numbers its picture is drawn from into a small piece of shared memory, one place per channel.
// This works inside one program, and also between two.
class SynthLink
{
public:
    SynthLink()
    {
        const auto f = File::getSpecialLocation (File::tempDirectory).getChildFile ("twinlane-video-synth-1.bin"); if (f.getSize() != (juce::int64) sizeof (Slot) * 8) { juce::MemoryBlock z (sizeof (Slot) * 8, true); f.replaceWithData (z.getData(), z.getSize()); }
        map = std::make_unique<juce::MemoryMappedFile> (f, juce::MemoryMappedFile::readWrite); if (map->getData() == nullptr || map->getSize() < sizeof (Slot) * 8) map.reset();
    }
    void write (int ch, const SynthState& s) { if (auto* p = slot (ch)) { const auto n = p->turn.load() | 1u; p->turn.store (n); std::atomic_thread_fence (std::memory_order_seq_cst); std::memcpy (p->data, &s, sizeof s); p->when.store (juce::Time::currentTimeMillis()); std::atomic_thread_fence (std::memory_order_seq_cst); p->turn.store (n + 1); } }
    bool read (int ch, SynthState& s) const
    {
        auto* p = slot (ch); if (! p || std::abs (juce::Time::currentTimeMillis() - p->when.load()) > 700) return false;
        for (int k = 0; k < 20; ++k) { const auto a = p->turn.load(); if (a & 1u) continue; SynthState t; std::atomic_thread_fence (std::memory_order_seq_cst); std::memcpy (&t, p->data, sizeof t); std::atomic_thread_fence (std::memory_order_seq_cst); if (p->turn.load() != a) continue; for (const float* f = &t.shape; f <= &t.light; ++f) if (! std::isfinite (*f)) return false; for (auto& v : t.voice) if (! std::isfinite (v.level + v.freq + v.hue)) return false; t.voices = juce::jlimit (0, 4, t.voices); s = t; return true; } return false;
    }
private:
    struct Slot { std::atomic<juce::uint32> turn; std::atomic<juce::int64> when; unsigned char data[sizeof (SynthState)]; };
    Slot* slot (int ch) const { return map && ch >= 0 && ch < 8 ? (Slot*) map->getData() + ch : nullptr; } std::unique_ptr<juce::MemoryMappedFile> map;
};
class FollowLink // the same for the tracks that Twinlane Video Follow is on
{
public:
    FollowLink() { const auto f = File::getSpecialLocation (File::tempDirectory).getChildFile ("twinlane-video-follow-1.bin"); if (f.getSize() != (juce::int64) sizeof (Slot) * kTracks) { juce::MemoryBlock z (sizeof (Slot) * kTracks, true); f.replaceWithData (z.getData(), z.getSize()); } map = std::make_unique<juce::MemoryMappedFile> (f, juce::MemoryMappedFile::readWrite); if (map->getData() == nullptr || map->getSize() < sizeof (Slot) * kTracks) map.reset(); }
    void write (int t, float loud, float pitch) { if (auto* p = slot (t)) { p->loud = loud; p->pitch = pitch; p->when = juce::Time::currentTimeMillis(); } }
    void read (Follow& f) const { f.here = 0; const auto now = juce::Time::currentTimeMillis(); for (int t = 0; t < kTracks; ++t) { auto* p = slot (t); const bool on = p && std::abs (now - p->when.load()) < 700; const float a = on ? p->loud.load() : 0, b = on ? p->pitch.load() : 0; f.v[(size_t) t * 2] = std::isfinite (a) ? juce::jlimit (0.0f, 1.0f, a) : 0; f.v[(size_t) t * 2 + 1] = std::isfinite (b) ? juce::jlimit (0.0f, 1.0f, b) : 0; if (on) f.here |= 1u << t; } }
private:
    struct Slot { std::atomic<juce::int64> when; std::atomic<float> loud, pitch; }; Slot* slot (int t) const { return map && t >= 0 && t < kTracks ? (Slot*) map->getData() + t : nullptr; } std::unique_ptr<juce::MemoryMappedFile> map;
};
} // namespace tv
