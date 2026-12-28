#include "GuitarHand.h"
#include "Generators.h"
#include <array>
#include <algorithm>
#include <functional>

namespace tl
{
static const std::array<int, 6> kOpen { 40, 45, 50, 55, 59, 64 };
bool canFret (std::vector<int> n, int stretch)
{
    std::sort (n.begin(), n.end()); n.erase (std::unique (n.begin(), n.end()), n.end()); if (n.size() > 6) return false; std::array<bool, 6> used {};
    std::function<bool (size_t, int, int)> next = [&] (size_t i, int lo, int hi) // lo, hi: the frets that are held
    {
        if (i == n.size()) return true; for (int s = 5; s >= 0; --s) { if (used[(size_t) s]) continue; int f = n[i] - kOpen[(size_t) s]; if (s == 0 && f < 0 && f >= -5) f = 0; /* a low string tuned down */ if (f < 0 || f > 24) continue; const int a = f == 0 ? lo : std::min (lo, f), b = f == 0 ? hi : std::max (hi, f); if (f > 0 && b - a > stretch) continue; used[(size_t) s] = true; const bool ok = next (i + 1, a, b); used[(size_t) s] = false; if (ok) return true; } return false;
    };
    return next (0, 99, 0);
}
juce::uint32 keyMask (int key, int scale) { if (key < 0) return 0xfff; juce::uint32 m = 0; for (int x : genScale (scale)) m |= 1u << ((x + key) % 12); return m; }
int intoKey (int note, int key, int scale, bool move)
{
    const auto m = keyMask (key, scale); auto in = [&] (int n) { return (m >> (((n % 12) + 12) % 12) & 1) != 0; }; if (in (note)) return note; if (! move) return -1; for (int d = 1; d < 7; ++d) { if (in (note - d)) return note - d; if (in (note + d)) return note + d; } return note;
}
int tidyGuitar (std::vector<HeardNote>& v, const GuitarRules& r)
{
    const auto had = v.size(); std::stable_sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.from < b.from; }); std::vector<bool> out (v.size(), false); auto weight = [&] (size_t i) { return (double) v[i].vel * std::min (1.0, 0.1 + v[i].to - v[i].from); };
    if (r.hand)
    {
        for (size_t i = 0; i < v.size(); ++i) if (v[i].pitch < 35 || v[i].pitch > 88) out[i] = true;
        for (size_t i = 0; i < v.size();)
        {
            size_t e = i; while (e < v.size() && v[e].from - v[i].from < 0.035) ++e; std::vector<size_t> now; for (size_t k = i; k < e; ++k) if (! out[k]) now.push_back (k);
            for (size_t a : now) for (size_t b : now) if (! out[a] && ! out[b]) { const int up = v[b].pitch - v[a].pitch; if ((up == 12 || up == 19 || up == 24 || up == 28) && v[b].vel < v[a].vel * 0.6 && v[b].to - v[b].from < (v[a].to - v[a].from) * 0.7) out[b] = true; if (up == 0 && a < b) out[b] = true; } // overtones of a string that rings
            std::erase_if (now, [&] (size_t k) { return out[k]; }); auto pitches = [&] (size_t without) { std::vector<int> p; for (size_t k : now) if (k != without) p.push_back (v[k].pitch); return p; };
            while (now.size() > 1 && ! canFret (pitches ((size_t) -1))) { size_t worst = now[0]; double least = 1e9; for (size_t k : now) { const double w = weight (k) + (canFret (pitches (k)) ? 0 : 1000); if (w < least) { least = w; worst = k; } } out[worst] = true; std::erase (now, worst); } i = e;
        }
        std::vector<size_t> left; for (size_t i = 0; i < v.size(); ++i) if (! out[i]) left.push_back (i);
        for (size_t q = 1; q + 1 < left.size(); ++q) { const auto &a = v[left[q - 1]], &b = v[left[q]], &c = v[left[q + 1]]; if (b.to - b.from < 0.05 && b.vel < 0.7 * std::min (a.vel, c.vel) && std::abs (b.pitch - a.pitch) > 9 && std::abs (b.pitch - c.pitch) > 9) out[left[q]] = true; } // a blip far from everything around it
    }
    if (r.key >= 0) for (size_t i = 0; i < v.size(); ++i) if (! out[i]) { const int n = intoKey (v[i].pitch, r.key, r.scale, r.move); if (n < 0) out[i] = true; else v[i].pitch = n; }
    std::vector<HeardNote> keep; for (size_t i = 0; i < v.size(); ++i) if (! out[i]) keep.push_back (v[i]); v = keep; return (int) (had - v.size());
}
}
