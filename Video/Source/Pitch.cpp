#include "Pitch.h"
namespace tv
{
void PitchFinder::prepare (double r) { down = std::max (1, juce::roundToInt (r / 12000)); rate = r / down; k = 1 - std::exp (-6.2832f * 1800 / (float) r); a = b = sum = 0; step = 0; }
void PitchFinder::put (const float* l, const float* r, int n)
{
    int p = at.load (std::memory_order_relaxed); for (int i = 0; i < n; ++i) { float x = (l[i] + r[i]) * 0.5f; if (! std::isfinite (x)) x = 0; a += k * (x - a); b += k * (a - b); sum += b; if (++step >= down) { ring[(size_t) p].store (sum / (float) down, std::memory_order_relaxed); p = (p + 1) & (kRing - 1); sum = 0; step = 0; } } at.store (p, std::memory_order_release);
}
float PitchFinder::find (float& sure) // how little the sound differs from itself a moment earlier: least after one full wave (the YIN way)
{
    float x[kWindow + kLag], d[kLag + 1]; const int end = at.load (std::memory_order_acquire); float power = 0; for (int i = 0; i < kWindow + kLag; ++i) { x[i] = ring[(size_t) ((end - kWindow - kLag + i) & (kRing - 1))].load (std::memory_order_relaxed); power += x[i] * x[i]; } sure = 0; if (power < 1.0e-4f) return -1;
    float total = 0; d[0] = 1; for (int g = 1; g <= kLag; ++g) { float s = 0; const float *u = x + kLag, *v = x + kLag - g; for (int i = 0; i < kWindow; ++i) { const float e = u[i] - v[i]; s += e * e; } total += s; d[g] = total > 0 ? s * (float) g / total : 1; }
    int best = -1; for (int g = 7; g < kLag; ++g) if (d[g] < 0.15f) { while (g + 1 < kLag && d[g + 1] < d[g]) ++g; best = g; break; } if (best < 0) return -1; const float l = d[best - 1], m = d[best], h = d[best + 1], q = l - 2 * m + h, lag = (float) best + (std::abs (q) > 1.0e-9f ? juce::jlimit (-0.5f, 0.5f, 0.5f * (l - h) / q) : 0); sure = 1 - m; return 69 + 12 * std::log2 ((float) rate.load() / lag / 440);
}
void TrackEars::prepare (double r) { rate = r; up = 1 - std::exp (-1 / (float) (r * 0.005)); down = 1 - std::exp (-1 / (float) (r * 0.2)); for (auto& e : ears) { e.finder.prepare (r); e.env = 0; e.loud = e.pitch = 0; e.put = false; } }
void TrackEars::put (int t, const float* l, const float* r, int n)
{
    if (t < 0 || t >= kTracks) return; auto& e = ears[(size_t) t]; e.finder.put (l, r, n); e.put = true; for (int i = 0; i < n; ++i) { const float x = std::max (std::abs (l[i]), std::abs (r[i])) * 2; e.env += (x > e.env ? up : down) * ((std::isfinite (x) ? x : 0) - e.env); } if (e.env < 1.0e-6f) e.env = 0; e.loud = std::min (1.0f, e.env);
}
void TrackEars::settle (int n) { for (auto& e : ears) if (! std::exchange (e.put, false) && e.env > 0) { e.env *= std::pow (1 - down, (float) n); if (e.env < 1.0e-6f) e.env = 0; e.loud = std::min (1.0f, e.env); } } // one that makes no sound at all
void TrackEars::listen (double secs) // from the lowest E of a bass to a high E on a guitar. Between notes the pitch stays where it was
{
    for (auto& e : ears) if (e.loud > 0.01f) { float sure = 0; const float n = e.finder.find (sure); if (n >= 0) e.pitch = e.pitch + (juce::jlimit (0.0f, 1.0f, (n - 28) / 60) - e.pitch) * (float) (1 - std::exp (-secs / 0.03)); }
}
void TrackEars::read (Follow& f) const { f.here = used; for (size_t t = 0; t < ears.size(); ++t) { f.v[t * 2] = ears[t].loud; f.v[t * 2 + 1] = ears[t].pitch; } }
} // namespace tv
