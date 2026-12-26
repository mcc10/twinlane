#include "Effects.h"
#include <vector>

// Pitch correction for one voice. It finds the period of the voice, cuts it into pieces of two periods, each around one beat of the vocal
// cords, and lays them down again at the spacing of the wanted note. The pieces themselves are not stretched, so the vowels stay
// what they were; "Throat" plays them faster or slower to change exactly that.
namespace tl
{
const TuneScale& tuneScale (int k)
{
    static const TuneScale s[kTuneScales] = { { "Chromatic", 0xfff }, { "Major", 0xab5 }, { "Minor", 0x5ad }, { "Harmonic minor", 0x9ad }, { "Dorian", 0x6ad }, { "Phrygian", 0x5ab }, { "Mixolydian", 0x6b5 }, { "Major pentatonic", 0x295 }, { "Minor pentatonic", 0x4a9 }, { "Blues", 0x4e9 } };
    return s[(size_t) juce::jlimit (0, kTuneScales - 1, k)]; // bit n: n semitones above the key
}
struct Tune : Device
{
    static constexpr int kRing = 1 << 15, kDec = 1 << 11; static constexpr double kLow = 70, kHigh = 1100;
    struct Mark { double at = 0, period = 1, fix = 0; bool voiced = false; }; // fix: the correction worked out for this very period, in semitones
    struct Grain { double from = 0, to = 0, half = 1, speed = 1; float gain = 1; bool live = false; };
    double rate = 44100, nextOut = 0, pitch = 0, fix = 0, target = -1; juce::int64 w = 0; std::vector<float> in[2], mono; std::vector<float> dec; int D = 4, dn = 0, dcount = 0, hop = 60, sinceHop = 0, L = 1200; bool voiced = false;
    float hz1 = 0, hzOld = 0, lp[4] {}, lpk = 0.5f, hpk = 0; std::array<Mark, 64> marks; int lastMark = 0, numMarks = 0; std::array<Grain, 24> grains; double period = 240; int doubt = 0;

    int late() const override { return L; }
    void prepare (double r) override
    {
        rate = r; D = std::max (1, (int) std::lround (r / 12000)); hop = (int) (0.005 * r / D); L = (int) (0.025 * r); for (auto& x : in) x.assign (kRing, 0.0f); mono.assign (kRing, 0.0f); dec.assign (kDec, 0.0f);
        lpk = (float) (1 - std::exp (-juce::MathConstants<double>::twoPi * 1700 / r)); hpk = (float) (1 - std::exp (-juce::MathConstants<double>::twoPi * 50 / r)); reset();
    }
    void reset() override
    {
        for (auto& x : in) std::fill (x.begin(), x.end(), 0.0f); std::fill (mono.begin(), mono.end(), 0.0f); std::fill (dec.begin(), dec.end(), 0.0f); w = 0; dn = dcount = sinceHop = doubt = 0; voiced = false; pitch = fix = 0; target = -1; hzOld = 0; for (auto& x : lp) x = 0;
        for (auto& g : grains) g.live = false; period = 0.005 * rate; marks[0] = { 0, period, 0, false }; lastMark = 0; numMarks = 1; nextOut = 0;
    }
    float at (const std::vector<float>& b, double t) const // between samples, with a cubic
    {
        const double f = std::floor (t); const auto i = (juce::int64) f; const float u = (float) (t - f); auto q = [&] (juce::int64 k) { return b[(size_t) (k & (kRing - 1))]; }; const float a = q (i - 1), c = q (i), d = q (i + 1), e = q (i + 2);
        return c + 0.5f * u * (d - a + u * (2 * a - 5 * c + 4 * d - e + u * (3 * (c - d) + e - a)));
    }
    // The period in samples, or 0 when nothing is sung. McLeod's method on a slowed-down copy, then once more in full detail.
    double listen()
    {
        const int W = (int) (0.024 * rate / D), lo = std::max (4, (int) (rate / D / kHigh)), hi = std::min ((int) (rate / D / kLow) + 2, kDec - W - 4); auto x = [&] (int k) { return dec[(size_t) ((dn - 1 - k) & (kDec - 1))]; };
        float e0 = 0; for (int k = 0; k < W; ++k) e0 += x (k) * x (k); if (e0 / (float) W < 1.0e-6f) return 0; // about -60 dB
        float n[400]; const int top = std::min (hi, 398); float eb = 0; for (int k = lo; k < lo + W; ++k) eb += x (k) * x (k); float best = 0; float seg[kDec]; for (int k = 0; k < W + top + 2; ++k) seg[k] = x (k);
        for (int g = lo; g <= top; ++g) { float c = 0; for (int k = 0; k < W; ++k) c += seg[k] * seg[k + g]; n[g] = 2 * c / std::max (1.0e-9f, e0 + eb); eb += seg[g + W] * seg[g + W] - seg[g] * seg[g]; }
        int pick = 0; for (int g = lo + 1; g < top; ++g) if (n[g] > n[g - 1] && n[g] >= n[g + 1]) best = std::max (best, n[g]); if (best < (voiced ? 0.6f : 0.8f)) return 0;
        for (int g = lo + 1; g < top; ++g) if (n[g] > n[g - 1] && n[g] >= n[g + 1] && n[g] > best * 0.9f) { pick = g; break; } if (pick == 0) return 0;
        const int span = (int) (0.018 * rate), c0 = pick * D; double v[2 * 24 + 3]; const int wide = std::min (24, D + 1); int top2 = -wide; auto m = [&] (juce::int64 k) { return mono[(size_t) (k & (kRing - 1))]; };
        for (int d = -wide; d <= wide; ++d) { double c = 0, e = 0; for (int k = 0; k < span; k += 2) { const float a = m (w - 1 - k), b = m (w - 1 - k - c0 - d); c += a * b; e += a * a + b * b; } v[d + wide] = e > 0 ? 2 * c / e : 0; if (v[d + wide] > v[top2 + wide]) top2 = d; }
        double part = 0; if (top2 > -wide && top2 < wide) { const double a = v[top2 + wide - 1], b = v[top2 + wide], c = v[top2 + wide + 1], q = a - 2 * b + c; if (q < 0) part = 0.5 * (a - c) / q; } return c0 + top2 + part;
    }
    void aim (const float* v)
    {
        const double p = listen(); if (p <= 0) { if (++doubt > 3) { voiced = false; target = -1; period = 0.005 * rate; fix = 0; } return; } doubt = 0; const double tune = v[6] - 0.5; pitch = 69 + 12 * std::log2 (rate / p / 440) - tune; period = p; const bool begins = ! voiced; voiced = true;
        const int key = stepOf (v[0], 12), shape = tuneScale (stepOf (v[1], kTuneScales)).shape; auto may = [&] (int n) { return (shape >> (((n - key) % 12 + 12) % 12)) & 1; }; int near = 0; double far = 99; const int mid = (int) std::lround (pitch); for (int n = mid - 6; n <= mid + 6; ++n) if (may (n) && std::abs (n - pitch) < far) { far = std::abs (n - pitch); near = n; }
        if (begins || target < 0 || ! may ((int) target) || far + 0.2 < std::abs (target - pitch)) target = near; // it takes a little more than halfway to change notes, so a note on the edge does not flutter
        const double want = target - pitch, k = v[2] < 0.01f ? 1.0 : 1 - std::exp (-(hop * D / rate) / (0.005 * std::pow (100.0, (double) v[2]))); fix = k >= 1 ? want : fix + (want - fix) * k;
    }
    // The next beat of the vocal cords: one period on, moved to where the wave looks most like it did around the last one.
    bool findMark()
    {
        const auto& a = marks[(size_t) lastMark]; const double P = period; Mark n { a.at + P, P, fix, voiced }; if (n.at + P * 0.65 + 2 >= (double) w) return false; auto m = [&] (double t) { return mono[(size_t) ((juce::int64) std::lround (t) & (kRing - 1))]; };
        if (voiced && ! a.voiced) { float best = -1; double where = n.at; for (double t = a.at + P * 0.5; t < a.at + P * 1.5 && t + P * 0.65 + 2 < (double) w; t += 1) if (m (t) > best) { best = m (t); where = t; } n.at = where; }
        else if (voiced)
        {
            const int reach = std::max (2, (int) (P * 0.12)), half = (int) (P / 2), skip = std::max (1, half / 60); const double base = std::floor (n.at); double best = -9; int where = 0; std::array<double, 260> c; const int r = std::min (reach, 128); auto score = [&] (int d) { double x = 0, e = 1.0e-9, f = 1.0e-9; for (int k = -half; k <= half; k += skip) { const float p = m (a.at + k), q = m (base + d + k); x += p * q; e += p * p; f += q * q; } return x / std::sqrt (e * f); };
            for (int d = -r; d <= r; ++d) { const double off = (base + d - n.at) / r; c[(size_t) (d + r)] = score (d) - 0.02 * off * off; if (c[(size_t) (d + r)] > best) { best = c[(size_t) (d + r)]; where = d; } }
            double part = 0; if (where > -r && where < r) { const double x = c[(size_t) (where + r - 1)], y = c[(size_t) (where + r)], z = c[(size_t) (where + r + 1)], q = x - 2 * y + z; if (q < -1.0e-12) part = juce::jlimit (-0.5, 0.5, 0.5 * (x - z) / q); } n.at = base + where + part + (a.at - std::round (a.at));
        }
        lastMark = (lastMark + 1) % (int) marks.size(); marks[(size_t) lastMark] = n; numMarks = std::min (numMarks + 1, (int) marks.size()); return true;
    }
    void process (float* l, float* r, int n, const float* v, const Context& cx) override
    {
        for (int i = 0; i < n; ++i)
        {
            const float x = 0.5f * (l[i] + r[i]); const auto k = (size_t) (w & (kRing - 1)); in[0][k] = std::abs (l[i]) < 64 ? l[i] : 0; in[1][k] = std::abs (r[i]) < 64 ? r[i] : 0; const float ok = std::abs (x) < 64 ? x : 0; mono[k] = ok; ++w;
            hzOld += hpk * (ok - hzOld); float y = ok - hzOld; for (auto& s : lp) { s += lpk * (y - s); y = s; }
            if (++dcount >= D) { dcount = 0; dec[(size_t) (dn & (kDec - 1))] = y; dn = (dn + 1) & (kDec - 1); if (++sinceHop >= hop) { sinceHop = 0; aim (v); } }
            while (findMark()) {}
            const double now = (double) (w - 1); if (nextOut < now - rate) nextOut = now;
            for (int guard = 0; guard < 8; ++guard)
            {
                const Mark* use = &marks[(size_t) lastMark]; double miss = 1.0e18; const double want = nextOut - L; for (int q = 0; q < numMarks; ++q) { const auto& a = marks[(size_t) ((lastMark - q + (int) marks.size()) % (int) marks.size())]; if (const double d = std::abs (a.at - want); d < miss) { miss = d; use = &a; } else break; }
                const double g0 = nextOut, shift = use->voiced ? use->fix * v[3] + stepOf (v[4], 25) - 12 : 0, gap = juce::jlimit (16.0, rate * 0.03, use->period * std::pow (2.0, -shift / 12)), speed = std::pow (2.0, (v[5] - 0.5) * 1.2), half = std::max (use->period, gap) / std::max (1.0, speed);
                if (now < nextOut - half) break; for (auto& g : grains) if (! g.live) { g = { use->at, nextOut, half, speed, (float) std::min (1.0, gap / half), true }; break; }
                nextOut += gap; if (std::abs (shift) < 0.03) nextOut += juce::jlimit (-0.1 * gap, 0.1 * gap, (use->at + L - g0) * 0.3); // nothing to correct: settle back onto the voice itself
            }
            float a = 0, b = 0; for (auto& g : grains) if (g.live) { const double t = now - g.to; if (t >= g.half) { g.live = false; continue; } if (t <= -g.half) continue; const float c = g.gain * (float) (0.5 + 0.5 * std::cos (juce::MathConstants<double>::pi * t / g.half)); const double p = g.from + t * g.speed; if (p < now - kRing + 8 || p > now - 2) continue; a += c * at (in[0], p); b += c * at (in[1], p); }
            const float mix = cx.sendFrom + (cx.sendTo - cx.sendFrom) * (float) (i + 1) / (float) n; const auto old = (size_t) ((w - 1 - L) & (kRing - 1)); const float dl = w > L ? in[0][old] : 0, dr = w > L ? in[1][old] : 0; l[i] = dl + mix * (a - dl); r[i] = dr + mix * (b - dr);
        }
    }
};
std::shared_ptr<Device> makeTune() { return std::make_shared<Tune>(); }
} // namespace tl
