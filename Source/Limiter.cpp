#include "Effects.h"
#include <juce_dsp/juce_dsp.h>

// The limiter and the maximizer. Both look 1.5 ms ahead, so the level is already down when a peak arrives and nothing gets past the ceiling.
namespace tl
{
namespace
{
// Finds how far to turn down. The answer for a sample comes 'late' samples after it went in.
struct Brake
{
    int look = 72, late = 78, at = 0; double sum = 0; float held = 1, slow = 1, dig = 0.0002f; std::vector<float> want, line, x[2]; std::array<std::array<float, 12>, 3> tap {};
    void prepare (double rate)
    {
        look = std::max (16, (int) (rate * 0.0015)); late = look + 6; dig = (float) (1 - std::exp (-1 / (0.15 * rate)));
        for (int f = 0; f < 3; ++f) { float s = 0; for (int k = 0; k < 12; ++k) { const double t = k - 5 - (f + 1) * 0.25, w = 0.5 + 0.5 * std::cos (juce::MathConstants<double>::pi * t / 6.5); const double q = juce::MathConstants<double>::pi * t; tap[(size_t) f][(size_t) k] = (float) ((std::abs (q) < 1e-9 ? 1 : std::sin (q) / q) * w); s += tap[(size_t) f][(size_t) k]; } for (auto& v : tap[(size_t) f]) v /= s; } // the sound between the samples
        want.assign ((size_t) look + 2, 1.0f); line.assign ((size_t) look, 1.0f); for (auto& v : x) v.assign (12, 0.0f); reset();
    }
    void reset() { std::fill (want.begin(), want.end(), 1.0f); std::fill (line.begin(), line.end(), 1.0f); for (auto& v : x) std::fill (v.begin(), v.end(), 0.0f); sum = look; held = slow = 1; at = 0; }
    // One sample of each side, already at the level it will be limited from. fast, creep: how quickly it lets go.
    float next (float l, float r, float ceiling, float fast, float creep)
    {
        std::move (x[0].begin() + 1, x[0].end(), x[0].begin()); std::move (x[1].begin() + 1, x[1].end(), x[1].begin()); x[0][11] = l; x[1][11] = r;
        float top = std::max (std::abs (x[0][5]), std::abs (x[1][5])); // six samples back, and the three points between it and the next
        if (std::max (top, std::max (std::abs (x[0][6]), std::abs (x[1][6]))) > ceiling * 0.5f) for (auto& t : tap) { float a = 0, b = 0; for (size_t k = 0; k < 12; ++k) { a += t[k] * x[0][k]; b += t[k] * x[1][k]; } top = std::max ({ top, std::abs (a), std::abs (b) }); }
        const auto W = (int) want.size(); want[(size_t) (at % W)] = top > ceiling ? ceiling / top : 1.0f; float low = 1; for (float w : want) low = std::min (low, w);
        slow = low < slow ? slow + (low - slow) * dig : slow + (low - slow) * creep; // a long squeeze is let go slowly, a single peak at once
        held = low < held ? low : held + (std::min (low, std::max (slow, held)) - held) * fast + (low - held) * creep; held = std::min (held, low);
        const auto k = (size_t) (at % look); sum += held - line[k]; line[k] = held; if (++at >= look * W * 64) { at = 0; } if (k == 0) { sum = 0; for (float v : line) sum += v; }
        return (float) (sum / look);
    }
};
inline float db (float v) { return std::pow (10.0f, v / 20); }
struct Wait // sound held back until the brake has decided
{
    std::vector<float> b[2]; int at = 0; void prepare (int n) { for (auto& v : b) v.assign ((size_t) n, 0.0f); at = 0; } void reset() { for (auto& v : b) std::fill (v.begin(), v.end(), 0.0f); }
    void pass (float& l, float& r) { std::swap (l, b[0][(size_t) at]); std::swap (r, b[1][(size_t) at]); if (++at >= (int) b[0].size()) at = 0; }
};
inline float sane (float x) { return std::abs (x) < 256 ? x : 0; }

struct Limiter : Device
{
    double rate = 44100; Brake brake; Wait wet, dry;
    void prepare (double r) override { rate = r; brake.prepare (r); wet.prepare (brake.late); dry.prepare (brake.late); }
    void reset() override { brake.reset(); wet.reset(); dry.reset(); cut = 1; } int late() const override { return brake.late; }
    void process (float* l, float* r, int n, const float* v, const Context& cx) override
    {
        const float in = db (24 * v[0]), top = db (-12 + 12 * v[1]), fast = 1 - std::exp ((float) (-1 / (0.005 * std::pow (200.0, (double) v[2]) * rate))); float most = 1;
        for (int i = 0; i < n; ++i)
        {
            float a = sane (l[i]), b = sane (r[i]), da = a, d2 = b; dry.pass (da, d2); a *= in; b *= in; const float g = brake.next (a, b, top, fast, fast); wet.pass (a, b); most = std::min (most, g);
            a = juce::jlimit (-top, top, a * g); b = juce::jlimit (-top, top, b * g); const float m = cx.sendFrom + (cx.sendTo - cx.sendFrom) * (float) (i + 1) / (float) n; l[i] = da + m * (a - da); r[i] = d2 + m * (b - d2);
        }
        cut = std::min (most, cut.load() + (1 - cut.load()) * (float) (n / (0.2 * rate)));
    }
};

// Loudness: lows and the rest are held separately so a kick does not duck everything, peaks are rounded off, and a limiter keeps the ceiling.
struct Maximizer : Device
{
    double rate = 44100; Brake lows, brake; Wait lowWait, highWait, wet, dry; float s1[2] {}, s2[2] {};
    void prepare (double r) override { rate = r; lows.prepare (r); brake.prepare (r); lowWait.prepare (lows.late); highWait.prepare (lows.late); wet.prepare (brake.late); dry.prepare (late()); }
    void reset() override { lows.reset(); brake.reset(); lowWait.reset(); highWait.reset(); wet.reset(); dry.reset(); s1[0] = s1[1] = s2[0] = s2[1] = 0; cut = 1; } int late() const override { return lows.late + brake.late; }
    static float round (float x, float knee) { const float a = std::abs (x); if (a <= knee) return x; const float room = 1.25f - knee; return std::copysign (knee + room * std::tanh ((a - knee) / room), x); }
    void process (float* l, float* r, int n, const float* v, const Context& cx) override
    {
        const float push = db (24 * v[0]), top = db (-12 + 12 * v[1]), punch = v[2], fast = 1 - std::exp ((float) (-1 / (0.01 * std::pow (60.0, (double) v[3]) * rate))), creep = fast * 0.12f, knee = 1.0f - 0.55f * punch, back = v[4] >= 0.5f ? 1 / push : 1.0f, k = 1 - std::exp ((float) (-2 * juce::MathConstants<double>::pi * 140 / rate)); float most = 1;
        for (int i = 0; i < n; ++i)
        {
            float x[2] = { sane (l[i]), sane (r[i]) }, d[2] = { x[0], x[1] }, lo[2]; dry.pass (d[0], d[1]);
            for (int c = 0; c < 2; ++c) { x[c] *= push; s1[c] += k * (x[c] - s1[c]); s2[c] += k * (s1[c] - s2[c]); lo[c] = s2[c]; x[c] -= lo[c]; } // the two add up to exactly what came in
            const float gl = lows.next (lo[0], lo[1], 0.8f, fast * 0.5f, creep); lowWait.pass (lo[0], lo[1]); highWait.pass (x[0], x[1]);
            for (int c = 0; c < 2; ++c) x[c] = round (x[c] + lo[c] * gl, knee) * top;
            const float g = brake.next (x[0], x[1], top, fast, creep); wet.pass (x[0], x[1]); most = std::min (most, g * std::min (1.0f, 0.5f + 0.5f * gl)); const float m = cx.sendFrom + (cx.sendTo - cx.sendFrom) * (float) (i + 1) / (float) n;
            l[i] = d[0] + m * (juce::jlimit (-top, top, x[0] * g) * back - d[0]); r[i] = d[1] + m * (juce::jlimit (-top, top, x[1] * g) * back - d[1]);
        }
        cut = std::min (most, cut.load() + (1 - cut.load()) * (float) (n / (0.2 * rate)));
    }
};
}
std::shared_ptr<Device> makeLimiter() { return std::make_shared<Limiter>(); }
std::shared_ptr<Device> makeMaximizer() { return std::make_shared<Maximizer>(); }
} // namespace tl
