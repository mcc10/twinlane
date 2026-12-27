#include "Media.h"
namespace tv
{
String pictureFiles() { return "*.png;*.jpg;*.jpeg;*.gif"; }
void Sound::measure()
{
    peaks.assign (size() / kPeak + 1, 0); for (auto& c : x) for (size_t i = 0; i < c.size(); ++i) { auto& p = peaks[i / kPeak]; p = std::max (p, std::abs ((float) c[i]) / 32768); }
}
SoundPtr loadSound (const File& f)
{
    juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (f.hasFileExtension ("mp4;mov;m4v;mkv;avi;wmv;webm") ? nullptr : m.createReaderFor (f)); if (r == nullptr) return soundOfVideo (f); if (r->sampleRate < 1000 || r->lengthInSamples < 2) return nullptr;
    auto s = std::make_shared<Sound>(); s->rate = r->sampleRate; const auto n = std::min (r->lengthInSamples, (juce::int64) (r->sampleRate * 3600 * 2)); for (auto& c : s->x) c.reserve ((size_t) n); juce::AudioBuffer<float> b (2, 65536);
    for (juce::int64 at = 0; at < n;) { const int k = (int) std::min<juce::int64> (65536, n - at); if (! r->read (&b, 0, k, at, true, true)) break; for (int c = 0; c < 2; ++c) { const auto* p = b.getReadPointer (c); for (int i = 0; i < k; ++i) s->x[c].push_back ((juce::int16) juce::roundToInt (juce::jlimit (-1.0f, 1.0f, p[i]) * 32767)); } at += k; }
    s->measure(); return s;
}
void SoundTap::put (const float* l, const float* r, int n, double rate)
{
    const double step = rate / 48000; auto w = in.load (std::memory_order_relaxed); const auto got = out.load (std::memory_order_acquire); for (int i = 0; i < n; ++i) { while (pos < 1) { const float t = (float) pos; if (w - got < kSize) { const auto k = (size_t) (w++ & (kSize - 1)) * 2; ring[k] = last[0] + (l[i] - last[0]) * t; ring[k + 1] = last[1] + (r[i] - last[1]) * t; } pos += step; } pos -= 1; last[0] = l[i]; last[1] = r[i]; } in.store (w, std::memory_order_release);
}
int SoundTap::take (float* l, float* r, int n)
{
    auto o = out.load (std::memory_order_relaxed); const auto w = in.load (std::memory_order_acquire); if (w - o > 24000 + (juce::uint32) n) o = w - 4800; // it fell behind
    int i = 0; for (; i < n && o != w; ++i, ++o) { const auto k = (size_t) (o & (kSize - 1)) * 2; l[i] += ring[k]; r[i] += ring[k + 1]; } out.store (o, std::memory_order_release); return i;
}
} // namespace tv
