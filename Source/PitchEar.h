#pragma once
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>

// Follows a guitar as it is played, one note at a time: which note, when it is picked and how hard. It drives the guitar synth of a
// track. Claims its memory in prepare() and nothing after that. The notes that go into the grid come from Mercy Suite (Guitar.h),
// which has the whole take to listen to and hears chords as well.
//
// The pitch is the distance at which the sound repeats itself: looked for at about 12 kHz, then measured at the full rate.
namespace tl
{
struct PitchEar
{
    float octave = 0, velocity = 0.8f, level = 0; bool gate = false, picked = false, sure = false; // octave: from middle C. picked: a note began in this piece
    float sense = 0.5f;                                                                            // 0 to 1: how quiet a note may be

    void prepare (double r)
    {
        rate = r; dec = std::max (1, (int) std::lround (r / 12000)); low = r / dec; longest = (int) (low / 70) + 2; shortest = std::max (4, (int) (low / 1450));
        need = (longest + std::max (kLeast, longest)) * dec + 4 * dec + 8; full.assign ((size_t) need * 4, 0.0f); down.assign ((size_t) (need / dec + 4) * 4, 0.0f); diff.assign ((size_t) longest + 4, 1.0f); reset();
    }
    void reset() { std::fill (full.begin(), full.end(), 0.0f); std::fill (down.begin(), down.end(), 0.0f); at = need; downAt = need / dec + 4; sum = 0; count = hop = 0; dc = lp = fast = slow = level = bright = calm = edge = 0; gate = picked = sure = waiting = leapt = false; since = spark = 1 << 30; jumps = 0; peak = 0; }

    void process (const float* l, const float* r, int n)
    {
        picked = false; if (full.empty()) return;
        const float thr = std::pow (10.0f, (-62 + 40 * (1 - sense)) / 20), kDc = (float) (1 - std::exp (-2 * 3.14159 * 25 / rate)), kLp = (float) (1 - std::exp (-2 * 3.14159 * 2200 / rate)), fall = (float) std::exp (-1 / (0.018 * rate)), rise = (float) (1 - std::exp (-1 / (0.030 * rate))), sink = (float) (1 - std::exp (-1 / (0.110 * rate)));
        for (int i = 0; i < n; ++i)
        {
            const float in = 0.5f * (l[i] + r[i]); dc += kDc * (in - dc); const float x = in - dc; lp += kLp * (x - lp);
            if (at >= (int) full.size()) { std::copy (full.end() - need, full.end(), full.begin()); at = need; } full[(size_t) at++] = lp;
            sum += lp; if (++count >= dec) { const int keep = need / dec + 4; if (downAt >= (int) down.size()) { std::copy (down.end() - keep, down.end(), down.begin()); downAt = keep; } down[(size_t) downAt++] = sum / (float) dec; sum = 0; count = 0; if (++hop >= 24) { hop = 0; look(); } }
            const float a = std::abs (x); { edge += kLp * (x - lp - edge); const float h = std::abs (x - lp - edge); bright = std::max (h, bright * fall); calm += (bright > calm ? rise : sink) * (bright - calm); } fast = std::max (a, fast * fall); slow += (fast > slow ? rise : sink) * (fast - slow); ++since; if (since < 0) since = 1 << 30; ++spark; if (spark < 0) spark = 1 << 30; if (bright > 1.5f * calm + 0.05f * thr) spark = 0;
            if (leapt) { leapt = false; if (! waiting && since > (int) (0.07 * rate)) { waiting = true; gate = false; since = (int) (0.007 * rate); peak = fast; } } // another note, and the pick was heard just before: a soft one after a loud one
            if (fast > thr && (fast > 1.7f * slow + 0.3f * thr || (bright > 2.6f * calm + 0.05f * thr && bright > 0.04f * fast)) && since > (int) (0.07 * rate)) { waiting = true; since = 0; peak = 0; gate = false; sure = false; }
            if (waiting) { peak = std::max (peak, a); if ((sure && since > (int) (0.008 * rate)) || since > (int) (0.045 * rate)) { waiting = false; gate = picked = true; velocity = std::clamp (0.2f + 0.8f * std::sqrt (peak / 0.6f), 0.1f, 1.0f); } }
            if (fast < thr * 0.5f) { gate = false; waiting = false; }
        }
        level = std::min (1.0f, fast * 2);
    }

private:
    static constexpr int kLeast = 110; // values compared at the least, 9 ms
    // How unlike itself the sound is at distance 'lag', 0 to 1 and more, over the newest 'size' values.
    static float unlike (const float* end, int lag, int size) { float d = 0, e = 1.0e-9f; for (int i = 1; i <= size; ++i) { const float a = end[-i], b = end[-i - lag]; d += (a - b) * (a - b); e += a * a + b * b; } return d / e; }
    void look()
    {
        const float* end = down.data() + downAt; int best = -1; float least = 1;
        for (int lag = shortest; lag <= longest; ++lag) diff[(size_t) lag] = unlike (end, lag, std::max (kLeast, lag));
        for (int lag = shortest + 1; lag < longest; ++lag) { const float v = diff[(size_t) lag]; if (v < diff[(size_t) lag - 1] && v <= diff[(size_t) lag + 1] && v < least) least = v; }
        if (least > 0.25f) { sure = false; return; }
        for (int lag = shortest + 1; lag < longest && best < 0; ++lag) { const float v = diff[(size_t) lag]; if (v < diff[(size_t) lag - 1] && v <= diff[(size_t) lag + 1] && v < least + 0.06f) best = lag; } // the first that is nearly as good: the others are octaves below
        if (best < 0) { sure = false; return; }
        const float* e2 = full.data() + at; const int size = std::max (kLeast, best) * dec, mid = best * dec; float v[3] { 9, 9, 9 }; int k = mid; float w = 9;
        for (int lag = std::max (2, mid - dec - 1); lag <= mid + dec + 1; ++lag) { const float x = unlike (e2, lag, size); if (x < w) { w = x; k = lag; } }
        for (int part = 3; part >= 2; --part) { int q = 0; float u = 9; for (int lag = std::max (shortest * dec / 2, k / part - 2); lag <= k / part + 2; ++lag) if (const float x = unlike (e2, lag, size); x < u) { u = x; q = lag; } if (q > 0 && u < w + 0.04f) { k = q; break; } } // high notes fall between the values of the lower rate, so an octave above is tried here
        for (int j = 0; j < 3; ++j) v[j] = unlike (e2, k - 1 + j, size); const float c = v[0] - 2 * v[1] + v[2]; const double lag = k + (c > 1.0e-9f ? std::clamp (0.5f * (v[0] - v[2]) / c, -0.5f, 0.5f) : 0.0f);
        const float to = (float) std::log2 (rate / lag / 261.6255653);
        if (gate && std::abs (to - octave) > 0.055f && ++jumps < 3) return; // a leap in the middle of a note has to be heard three times
        leapt = gate && ((std::abs (to - octave) > 0.055f && spark < (int) (0.07 * rate)) || std::abs (to - octave) > 0.22f); /* further than a finger hammers on */ jumps = 0; octave = to; sure = true;
    }
    double rate = 48000, low = 12000; int dec = 4, longest = 0, shortest = 0, need = 0, at = 0, downAt = 0, count = 0, hop = 0, since = 0, jumps = 0, spark = 0; bool waiting = false, leapt = false;
    std::vector<float> full, down, diff; float sum = 0, dc = 0, lp = 0, fast = 0, slow = 0, peak = 0, bright = 0, calm = 0, edge = 0; // bright: the pick on the string, which a soft note after a loud one has too
};
}
