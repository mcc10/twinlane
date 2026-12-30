#include "Stream.h"
#include <mutex>

namespace tl
{
namespace
{
struct FileReader : Stream::Reader
{
    std::unique_ptr<juce::AudioFormatReader> r; explicit FileReader (std::unique_ptr<juce::AudioFormatReader> x) : r (std::move (x)) {}
    bool read (juce::int64 from, int n, float* a, float* b) override { float* to[] = { a, b }; juce::AudioBuffer<float> out (to, 2, n); return r->read (&out, 0, n, from, true, true); }
};
struct RawReader : Stream::Reader
{
    juce::FileInputStream in; const Stream& s; juce::HeapBlock<char> raw, low; int room = 0; explicit RawReader (const Stream& x) : in (x.file), s (x) {}
    bool read (juce::int64 from, int n, float* a, float* b) override
    {
        if (! in.openedOk()) return false; if (n > room) { room = n; raw.malloc (n * 2); low.malloc (n); } in.setPosition (s.at + from * 2); if (in.read (raw, n * 2) != n * 2) return false; if (s.low >= 0) { in.setPosition (s.low + from); if (in.read (low, n) != n) return false; }
        for (int i = 0; i < n; ++i) { const int x = (juce::int16) juce::ByteOrder::littleEndianShort (raw + i * 2); a[i] = b[i] = s.low >= 0 ? (float) (x * 256 + (int) (juce::uint8) low[i]) / 8388608.0f : (float) x / 32768.0f; } return true;
    }
};
std::unique_ptr<juce::AudioFormatReader> readerOf (const juce::File& f)
{
    std::unique_ptr<juce::AudioFormat> kind; const auto e = f.getFileExtension().toLowerCase(); if (e == ".wav" || e == ".bwf") kind = std::make_unique<juce::WavAudioFormat>(); else if (e == ".aif" || e == ".aiff") kind = std::make_unique<juce::AiffAudioFormat>(); else if (e == ".flac") kind = std::make_unique<juce::FlacAudioFormat>(); else if (e == ".ogg") kind = std::make_unique<juce::OggVorbisAudioFormat>(); else return nullptr;
    auto in = f.createInputStream(); if (! in) return nullptr; return std::unique_ptr<juce::AudioFormatReader> (kind->createReaderFor (in.release(), true));
}
}

std::unique_ptr<Stream::Reader> Stream::open() const { if (at >= 0) return std::make_unique<RawReader> (*this); auto r = readerOf (file); if (! r) return nullptr; return std::make_unique<FileReader> (std::move (r)); }
std::shared_ptr<const Stream> Stream::of (const juce::File& f)
{
    const auto r = readerOf (f); if (! r || r->lengthInSamples < 2 || r->lengthInSamples > 0x7ffffff0 || r->sampleRate <= 0) return nullptr; auto s = std::make_shared<Stream>(); s->file = f; s->frames = (int) r->lengthInSamples; s->channels = juce::jlimit (1, 2, (int) r->numChannels); s->rate = r->sampleRate; return s;
}
SamplePtr Stream::head (int n) const
{
    auto r = open(); if (! r) return nullptr; auto d = std::make_shared<SampleData>(); n = std::min (n, frames); juce::AudioBuffer<float> b (2, n); if (! r->read (0, n, b.getWritePointer (0), b.getWritePointer (1))) return nullptr;
    d->audio.setSize (channels, n); for (int c = 0; c < channels; ++c) d->audio.copyFrom (c, 0, b, c, 0, n); d->rate = rate; d->name = file.getFileNameWithoutExtension(); if (n < frames) { d->whole = frames; d->stream = std::make_shared<const Stream> (*this); } return d;
}

Feeder::Feeder() : juce::Thread ("Twinlane disk"), l (8192), r (8192) { startThread (juce::Thread::Priority::high); }
Feeder::~Feeder() { stopThread (10000); }
std::shared_ptr<Feeder> Feeder::get() { static std::mutex lock; static std::weak_ptr<Feeder> all; const std::lock_guard g (lock); auto f = all.lock(); if (! f) { f = std::shared_ptr<Feeder> (new Feeder()); all = f; } return f; }
Feeder::Slot* Feeder::claim (const std::shared_ptr<const Stream>& s, const StreamWay& w, juce::int64 first)
{
    for (auto& x : slots)
    {
        int was = idle; if (! x.state.compare_exchange_strong (was, claimed, std::memory_order_acquire)) continue;
        x.source = s; x.way = w; x.failed = false; x.base = first; x.filled = first; x.need = 0; x.state.store (wanted, std::memory_order_release); return &x;
    }
    return nullptr;
}
void Feeder::run()
{
    while (! threadShouldExit())
    {
        for (auto& x : slots) if (x.state.load (std::memory_order_acquire) == closing) { x.reader.reset(); x.source.reset(); x.opened = false; x.state.store (idle, std::memory_order_release); }
        Slot* next = nullptr; juce::int64 least = 0; for (auto& x : slots) if (x.state.load (std::memory_order_acquire) == wanted && ! x.failed) { const auto ahead = x.filled.load() - x.need.load(); if (ahead > kRing - 4096 - 64) continue; if (next == nullptr || ahead < least) { next = &x; least = ahead; } } // the one that will run dry first
        if (next == nullptr) { wait (4); continue; } if (! feed (*next)) next->failed = true;
    }
}
bool Feeder::feed (Slot& s)
{
    if (! s.opened) { s.opened = true; if (s.ring.get() == nullptr) s.ring.calloc (2 * kRing); s.reader = s.source->open(); } if (! s.reader) return false;
    const auto need = s.need.load(); auto k = s.filled.load(); if (need > k) { k = need; s.base.store (k); s.filled.store (k); } // it was too late: on from where the voice is
    int n = (int) std::min<juce::int64> (8192, need + kRing - 64 - k); if (k + n - s.base.load() > kRing - 32) s.base.store (k + n - (kRing - 32), std::memory_order_release); // what is written over is gone first
    for (int done = 0; done < n;)
    {
        int step = 1; juce::int64 run = 0; const auto p = s.way.at (k + done, &step, &run); int m = (int) std::min<juce::int64> (n - done, run); const auto lo = step > 0 ? p : p - m + 1, hi = lo + m, a = juce::jlimit<juce::int64> (0, s.source->frames, lo), b = juce::jlimit<juce::int64> (0, s.source->frames, hi);
        std::fill_n (l.begin(), m, 0.0f); std::fill_n (r.begin(), m, 0.0f); if (b > a && ! s.reader->read (a, (int) (b - a), l.data() + (a - lo), r.data() + (a - lo))) return false;
        for (int i = 0; i < m; ++i) { const auto at = (size_t) ((k + done + i) & (kRing - 1)); const auto from = (size_t) (step > 0 ? i : m - 1 - i); s.ring[at] = l[from]; s.ring[kRing + at] = r[from]; } done += m;
    }
    s.filled.store (k + n, std::memory_order_release); return true;
}
} // namespace tl
