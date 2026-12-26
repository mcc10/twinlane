#include "Synth.h"

namespace tl
{
using juce::String;
constexpr double pi = juce::MathConstants<double>::pi;
static String pct (float v) { return String (juce::roundToInt (v * 100)) + "%"; }
static String secs (double s) { return s < 0.01 ? String (s * 1000, 1) + " ms" : s < 1 ? String (juce::roundToInt (s * 1000)) + " ms" : String (s, 1) + " s"; }
static double envTime (float v) { return 0.0005 + 10.0 * v * v * v; }
static double lfoHz (float v) { return 0.03 * std::pow (1000.0, (double) v); }
static double lfoLines (float v) { static const double s[] = { 0.25, 0.5, 1, 2, 3, 4, 6, 8, 16, 32, 64 }; return s[stepOf (v, 11)]; }
static double cutHz (float v) { return 20.0 * std::pow (1000.0, (double) v); }
static double stringTime (float v) { return 0.1 * std::pow (120.0, (double) v); }
static double followTime (float v) { return 0.01 * std::pow (100.0, (double) v); }
static String signedInt (int v) { return (v > 0 ? "+" : "") + String (v); }
static String octText (float v) { return signedInt (stepOf (v, 7) - 3); }
static String semiText (float v) { return signedInt (stepOf (v, 25) - 12); }
static String onOff (float v) { return v >= 0.5f ? "On" : "Off"; }

const ModSpec& modSpec (int type)
{
    static const std::array<ModSpec, kModTypes> specs {{
        { "Keys", "the note being played", { { "Glide", 0, [] (float v) { return v <= 0 ? String ("Off") : secs (0.6 * v * v); } }, { "Voices", 0, [] (float v) { return String (v < 0.5f ? "Poly" : "Mono"); }, 2 } }, {}, { "Pitch", "Gate", "Vel", "Rand" } },
        { "Out", "to the track", { { "Level", 0.6f, pct }, { "Pan", 0.5f, [] (float v) { const int x = juce::roundToInt ((v - 0.5f) * 200); return x == 0 ? String ("C") : (x < 0 ? "L" : "R") + String (std::abs (x)); } }, { "Velocity", 0.8f, pct } }, { "In", "Left", "Right" }, {} },
        { "Osc", "oscillator", { { "Shape", 0.5f, [] (float v) { return String (std::array { "Sine", "Triangle", "Saw", "Square", "Super" }[(size_t) stepOf (v, 5)]); }, 5 }, { "Octave", 0.5f, octText, 7 }, { "Semi", 0.5f, semiText, 25 },
                                 { "Fine", 0.5f, [] (float v) { return String (juce::roundToInt ((v - 0.5f) * 100)) + " ct"; } }, { "Width", 0.5f, pct }, { "Keys", 1, onOff, 2 } }, { "Pitch", "FM", "Width" }, { "Out" } },
        { "Noise", "white to dark", { { "Colour", 0, pct } }, {}, { "Out" } },
        { "Audio in", "guitar, mic or line", { { "Gain", 0.5f, [] (float v) { return v <= 0 ? String ("-inf") : String (40 * std::log10 (v * 2), 1) + " dB"; } }, { "Follow", 0.4f, [] (float v) { return secs (followTime (v)); } } }, {}, { "Audio", "Level" } },
        { "String", "plucked string", { { "Octave", 0.5f, octText, 7 }, { "Semi", 0.5f, semiText, 25 }, { "Decay", 0.6f, [] (float v) { return secs (stringTime (v)); } }, { "Bright", 0.7f, pct }, { "Pluck", 0.8f, pct }, { "Keys", 1, onOff, 2 } }, { "In", "Pitch", "Bright" }, { "Out" } },
        { "Mixer", "four in, one out", { { "1", 0.6f, pct }, { "2", 0.6f, pct }, { "3", 0.6f, pct }, { "4", 0.6f, pct } }, { "1", "2", "3", "4" }, { "Out" } },
        { "Filter", "low, band, high, notch", { { "Mode", 0, [] (float v) { return String (std::array { "Low", "Band", "High", "Notch" }[(size_t) stepOf (v, 4)]); }, 4 }, { "Cutoff", 0.6f, [] (float v) { const double f = cutHz (v); return f >= 1000 ? String (f / 1000, 1) + " k" : String ((int) f) + " Hz"; } }, { "Reso", 0.2f, pct }, { "Drive", 0, pct }, { "Keys", 0.3f, pct } }, { "In", "Cut 1", "Cut 2", "Reso" }, { "Out" } },
        { "Shaper", "tube, hard, fold", { { "Amount", 0.3f, pct }, { "Type", 0, [] (float v) { return String (std::array { "Tube", "Hard", "Fold" }[(size_t) stepOf (v, 3)]); }, 3 } }, { "In", "Amount" }, { "Out" } },
        { "Ring", "multiplies two sounds", { { "Mix", 1, pct } }, { "A", "B" }, { "Out" } },
        { "Env", "attack, decay, sustain, release", { { "Attack", 0.05f, [] (float v) { return secs (envTime (v)); } }, { "Decay", 0.35f, [] (float v) { return secs (envTime (v)); } }, { "Sustain", 0.7f, pct }, { "Release", 0.3f, [] (float v) { return secs (envTime (v)); } }, { "Velocity", 0, pct } }, { "Gate" }, { "Out" } },
        { "LFO", "slow movement", { { "Rate", 0.5f, [] (float v) { const double f = lfoHz (v); return String (f, f < 1 ? 2 : 1) + " Hz"; } }, { "Shape", 0, [] (float v) { return String (std::array { "Sine", "Triangle", "Ramp", "Square", "Random" }[(size_t) stepOf (v, 5)]); }, 5 }, { "Clock", 0, [] (float v) { return String (v < 0.5f ? "Free" : "Lane"); }, 2 }, { "Retrig", 0, onOff, 2 } }, { "Rate" }, { "Out", "0 to 1" } },
        { "VCA", "volume, opened by a signal", { { "Level", 0, pct } }, { "In", "CV" }, { "Out" } },
    }};
    return specs[(size_t) juce::jlimit (0, kModTypes - 1, type)];
}

SynthModule makeModule (int type, int id)
{
    SynthModule m; m.type = type; m.id = id; const auto& sp = modSpec (type);
    for (size_t k = 0; k < sp.knobs.size(); ++k) m.v[k] = sp.knobs[k].def;
    return m;
}

std::shared_ptr<const SynthPlan> makePlan (InstPtr inst)
{
    auto p = std::make_shared<SynthPlan>(); p->inst = inst; const auto& patch = *inst->synth;
    std::array<int, kMaxModules> at; at.fill (-1); int strings = 0; p->stringSlot.fill (-1);
    for (size_t i = 0; i < patch.modules.size(); ++i)
    {
        const auto& m = patch.modules[i]; at[(size_t) m.id] = (int) i;
        if (m.type == mString && strings < 2) p->stringSlot[(size_t) m.id] = strings++;
        if (m.type == mString) p->maxRelease = std::max (p->maxRelease, (float) stringTime (m.v[2]));
        if (m.type == mEnv) p->maxRelease = std::max (p->maxRelease, (float) envTime (m.v[3]));
    }
    for (auto& c : patch.cables)
        if (at[(size_t) c.from] >= 0 && at[(size_t) c.to] >= 0 && c.in < 4)
            for (auto& w : p->in[(size_t) c.to][(size_t) c.in]) if (w.mod < 0) { w = { c.from, c.out, c.amount }; break; }

    // Only what reaches Out needs to run.
    std::array<bool, kMaxModules> wanted {}; std::vector<int> open;
    for (auto& m : patch.modules) if (m.type == mOut) { wanted[(size_t) m.id] = true; open.push_back (m.id); }
    while (! open.empty()) { const int id = open.back(); open.pop_back(); for (auto& input : p->in[(size_t) id]) for (auto& w : input) if (w.mod >= 0 && ! wanted[(size_t) w.mod]) { wanted[(size_t) w.mod] = true; open.push_back (w.mod); } }
    std::array<bool, kMaxModules> done {}; size_t left = 0; for (auto& m : patch.modules) left += wanted[(size_t) m.id];
    while (left > 0)
    {
        int pick = -1, loop = -1;
        for (size_t i = 0; i < patch.modules.size() && pick < 0; ++i)
        {
            const int id = patch.modules[i].id; if (! wanted[(size_t) id] || done[(size_t) id]) continue;
            if (loop < 0 || patch.modules[(size_t) loop].type == mOut) loop = (int) i;
            bool ready = true; for (auto& input : p->in[(size_t) id]) for (auto& w : input) if (w.mod >= 0 && ! done[(size_t) w.mod]) ready = false;
            if (ready) pick = (int) i;
        }
        if (pick < 0) pick = loop; // a feedback loop: start it somewhere
        done[(size_t) patch.modules[(size_t) pick].id] = true; p->order.push_back (pick); --left;
    }
    return p;
}

// ---------------------------------------------------------------- one note
void SynthVoice::prepare (double r)
{
    rate = r; active = false; outs.assign ((size_t) (kMaxModules * 4 * kChunk), 0.0f);
    for (auto& s : strings) s.assign ((size_t) (r / 24) + 8, 0.0f);
}
void SynthVoice::start (int i, int c, int n, float vel, float glideFrom, juce::int64 when, juce::uint32 seed)
{
    active = gate = true; dying = false; inst = i; col = c; note = n; velocity = vel; age = when; octave = glideFrom; fade = 1; held = released = 0; quiet = 0; fresh = true;
    for (auto& s : st) s = {};
    std::fill (outs.begin(), outs.end(), 0.0f);
    rng = seed * 2654435761u | 1u; noise(); noise(); dice = noise();
}

static float blep (double t, double dt) { if (t < dt) { const double x = t / dt; return (float) (x + x - x * x - 1); } if (t > 1 - dt) { const double x = (t - 1) / dt; return (float) (x * x + x + x + 1); } return 0; }
static double logCosh (double x) { const double a = std::abs (x); return a + std::log1p (std::exp (-2 * a)) - 0.6931471805599453; }

void SynthVoice::render (const SynthPlan& plan, const SynthKnobs& target, const In& ext, float* l, float* r, int n)
{
    const auto& mods = plan.inst->synth->modules;
    if (fresh) { smooth = target; fresh = false; }
    const float ease = 1 - std::exp ((float) (-n / (0.004 * rate)));
    const float fr = (float) rate; float peak = 0;
    auto buf = [&] (int id, int port) { return outs.data() + (id * 4 + port) * kChunk; };

    for (const int index : plan.order)
    {
        const auto& m = mods[(size_t) index]; const auto id = (size_t) m.id; auto& s = st[id]; const auto& sp = modSpec (m.type);
        const bool begin = s.type != m.type; if (begin) { s = {}; s.type = m.type; smooth[id] = target[id]; }
        for (size_t k = 0; k < sp.knobs.size(); ++k) smooth[id][k] = sp.knobs[k].steps > 0 ? target[id][k] : smooth[id][k] + ease * (target[id][k] - smooth[id][k]);
        const auto& v = smooth[id];

        float in[4][kChunk]; bool on[4] {};
        for (size_t k = 0; k < sp.ins.size(); ++k)
        {
            std::fill (in[k], in[k] + n, 0.0f);
            for (auto& w : plan.in[id][k]) if (w.mod >= 0) { on[k] = true; const float* x = buf (w.mod, w.port); for (int i = 0; i < n; ++i) in[k][i] += x[i] * w.amount; }
        }
        float* o = buf ((int) id, 0);
        // Frequency of a pitched module at each sample.
        auto pitched = [&] (int octKnob, int semiKnob, double fine, bool keys, int pitchIn, float* hz)
        {
            const double base = (keys ? octave : 0.0) + ext.bend + stepOf (v[(size_t) octKnob], 7) - 3 + (stepOf (v[(size_t) semiKnob], 25) - 12 + fine) / 12.0;
            const float flat = (float) (261.6255653 * std::exp2 (base));
            for (int i = 0; i < n; ++i) hz[i] = std::min (fr * 0.45f, on[pitchIn] ? flat * std::exp2 (juce::jlimit (-10.0f, 10.0f, 4 * in[pitchIn][i])) : flat);
        };

        switch (m.type)
        {
            case mKeys:
            {
                const float to = (float) (note - 60) / 12, t = 0.6f * v[0] * v[0], from = octave;
                octave = t <= 0 ? to : to + (octave - to) * std::exp ((float) -n / (t * 0.35f * fr));
                float *g = buf ((int) id, 1), *ve = buf ((int) id, 2), *ra = buf ((int) id, 3);
                for (int i = 0; i < n; ++i) { o[i] = (from + (octave - from) * (float) (i + 1) / (float) n) / 4; g[i] = gate ? 1.0f : 0.0f; ve[i] = velocity; ra[i] = dice; }
                break;
            }
            case mOsc:
            {
                float hz[kChunk]; pitched (1, 2, (v[3] - 0.5) * 1.0, v[5] >= 0.5f, 0, hz); const int shape = stepOf (v[0], 5);
                if (begin && shape == 4) for (auto& p : s.p) p = 0.5 + 0.5 * noise();
                static const double spread[] = { 0, -0.11, 0.107, -0.053, 0.061 };
                for (int i = 0; i < n; ++i)
                {
                    const double dt = hz[i] / rate; double ph = s.p[0] + (on[1] ? 2.0 * in[1][i] : 0.0); ph -= std::floor (ph); float y = 0;
                    if (shape == 0) y = (float) std::sin (2 * pi * ph);
                    else if (shape == 1) y = (float) (4 * std::abs (ph - 0.5) - 1);
                    else if (shape == 2) y = (float) (2 * ph - 1) - blep (ph, dt);
                    else if (shape == 3)
                    {
                        const double w = juce::jlimit (0.03, 0.97, 0.5 + 0.94 * ((double) v[4] - 0.5) + 0.5 * in[2][i]); double q = ph - w; if (q < 0) q += 1;
                        y = (ph < w ? 1.0f : -1.0f) + blep (ph, dt) - blep (q, dt) - (float) (2 * w - 1);
                    }
                    else
                    {
                        const double wide = 0.12 * std::max (0.0, (double) v[4] + in[2][i]);
                        for (int k = 0; k < 5; ++k) { const double d = dt * (1 + wide * spread[k]); auto& p = s.p[k]; double q = p + (on[1] ? 2.0 * in[1][i] : 0.0); q -= std::floor (q); y += (float) (2 * q - 1) - blep (q, d); p += d; p -= std::floor (p); }
                        y *= 0.42f; o[i] = y; continue;
                    }
                    o[i] = y; s.p[0] += dt; s.p[0] -= std::floor (s.p[0]);
                }
                break;
            }
            case mNoise: { const float a = std::pow (0.02f, v[0]), g = std::pow (a, -0.38f); for (int i = 0; i < n; ++i) { s.f[0] += a * (noise() - s.f[0]); o[i] = s.f[0] * g; } break; }
            case mAudioIn:
            {
                const float g = 4 * v[0] * v[0], up = 1 - std::exp (-1 / (0.002f * fr)), dn = 1 - std::exp ((float) (-1 / (followTime (v[1]) * rate))); float* e = buf ((int) id, 1);
                for (int i = 0; i < n; ++i) { const float x = ext.l == nullptr ? 0.0f : g * 0.5f * (ext.l[i] + ext.r[i]), a = std::abs (x); s.f[0] += (a > s.f[0] ? up : dn) * (a - s.f[0]); o[i] = x; e[i] = std::min (1.0f, s.f[0] * 2); }
                break;
            }
            case mString:
            {
                const int slot = plan.stringSlot[id]; if (slot < 0) { std::fill (o, o + n, 0.0f); break; }
                auto& line = strings[(size_t) slot]; const int size = (int) line.size(); if (begin) std::fill (line.begin(), line.end(), 0.0f);
                float hz[kChunk]; pitched (0, 1, 0, v[5] >= 0.5f, 1, hz);
                for (int i = 0; i < n; ++i)
                {
                    const float a = juce::jlimit (0.02f, 1.0f, 0.06f + 0.94f * (v[3] + in[2][i]) * (v[3] + in[2][i])), f = std::max (26.0f, hz[i]);
                    const double period = rate / f, d = juce::jlimit (2.0, size - 4.0, period - (1 - a) / a); // the damping filter is part of the string's length
                    if (begin && i == 0) s.f[2] = (float) period;                                             // length of the pluck
                    double at = s.i[0] - d; if (at < 0) at += size; const int p0 = (int) at, p1 = p0 + 1 < size ? p0 + 1 : 0; const float w = (float) (at - p0), y = line[(size_t) p0] + w * (line[(size_t) p1] - line[(size_t) p0]);
                    s.f[0] += a * (y - s.f[0]);
                    float x = in[0][i]; if (s.f[2] > 0) { s.f[2] -= 1; s.f[3] += (0.25f + 0.75f * v[3]) * (noise() - s.f[3]); x += 1.4f * v[4] * s.f[3]; }
                    const float back = (gate ? 1.0f : 0.998f) * (float) std::pow (0.001, period / (rate * stringTime (v[2])));
                    float q = x + back * s.f[0]; if (std::abs (q) > 2) q = q > 0 ? 2.0f : -2.0f;
                    line[(size_t) s.i[0]] = q; if (++s.i[0] >= size) s.i[0] = 0;
                    s.f[4] += 0.0008f * (y - s.f[4]); o[i] = y - s.f[4];
                }
                break;
            }
            case mMixer: for (int i = 0; i < n; ++i) o[i] = v[0] * in[0][i] + v[1] * in[1][i] + v[2] * in[2][i] + v[3] * in[3][i]; break;
            case mFilter:
            {
                const int mode = stepOf (v[0], 4); const float drive = 1 + 9 * v[3] * v[3], keys = v[4] * octave / 9.97f; float g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0;
                for (int i = 0; i < n; ++i)
                {
                    if ((i & 3) == 0)
                    {
                        const float cut = juce::jlimit (0.0f, 1.05f, v[1] + keys + in[1][i] + in[2][i]), q = juce::jlimit (0.0f, 1.0f, v[2] + in[3][i]);
                        g = (float) std::tan (pi * std::min (cutHz (cut), rate * 0.45) / rate); k = 1 / (0.6f + q * q * q * 24); a1 = 1 / (1 + g * (g + k)); a2 = g * a1; a3 = g * a2;
                    }
                    const float x = v[3] > 0.001f ? std::tanh (in[0][i] * drive) / std::sqrt (drive) : in[0][i], v3 = x - s.f[1], v1 = a1 * s.f[0] + a2 * v3, v2 = s.f[1] + a2 * s.f[0] + a3 * v3;
                    s.f[0] = juce::jlimit (-8.0f, 8.0f, 2 * v1 - s.f[0]); s.f[1] = juce::jlimit (-8.0f, 8.0f, 2 * v2 - s.f[1]);
                    o[i] = mode == 0 ? v2 : mode == 1 ? k * v1 : mode == 2 ? x - k * v1 - v2 : x - k * v1;
                }
                break;
            }
            case mShaper:
            {
                const int type = stepOf (v[1], 3);
                auto F = [type] (double x) { if (type == 0) return logCosh (x); if (type == 1) { const double a = std::abs (x); return a <= 1 ? 0.5 * x * x : a - 0.5; } return -std::cos (1.5 * x) / 1.5; };
                auto f = [type] (double x) { return type == 0 ? std::tanh (x) : type == 1 ? juce::jlimit (-1.0, 1.0, x) : std::sin (1.5 * x); };
                for (int i = 0; i < n; ++i)
                {
                    const double a = juce::jlimit (0.0f, 1.0f, v[0] + in[1][i]), g = 1 + (type == 2 ? 9 : 30) * a * a, x = in[0][i] * g, d = x - s.p[0];
                    o[i] = (float) ((std::abs (d) > 1.0e-4 ? (F (x) - F (s.p[0])) / d : f (0.5 * (x + s.p[0]))) / (type == 2 ? 1.0 : std::pow (g, 0.35))); s.p[0] = x;
                }
                break;
            }
            case mRing: for (int i = 0; i < n; ++i) o[i] = in[0][i] * (on[1] ? 1 - v[0] + v[0] * in[1][i] : 1.0f); break;
            case mEnv:
            {
                const float at = 1 - std::exp ((float) (-1.5 / (envTime (v[0]) * rate))), de = 1 - std::exp ((float) (-6.9 / (envTime (v[1]) * rate))), re = 1 - std::exp ((float) (-6.9 / (envTime (v[3]) * rate))), g = 1 - v[4] * (1 - velocity);
                for (int i = 0; i < n; ++i)
                {
                    const bool open = on[0] ? in[0][i] > 0.3f : gate; if (open && s.i[1] == 0) s.i[0] = 1; s.i[1] = open; auto& e = s.f[0];
                    if (! open) e -= re * e; else if (s.i[0] == 1) { e += at * (1.2873f - e); if (e >= 1) { e = 1; s.i[0] = 2; } } else e += de * (v[2] - e);
                    o[i] = e * g;
                }
                break;
            }
            case mLfo:
            {
                const int shape = stepOf (v[1], 5); const bool lane = v[2] >= 0.5f, re = v[3] >= 0.5f; const double cycle = lfoLines (v[0]); float* u = buf ((int) id, 1);
                if (begin && ! lane && ! re) s.p[0] = 0.5 + 0.5 * noise(); if (begin) { s.f[0] = noise(); s.f[1] = 0; }
                if (lane && ! re && ext.line >= 0) { const double p = std::fmod (ext.line / cycle, 1.0); if (p < s.p[0] - 0.5) s.f[0] = noise(); s.p[0] = p; }
                for (int i = 0; i < n; ++i)
                {
                    const double p = s.p[0]; float y = shape == 0 ? (float) std::sin (2 * pi * p) : shape == 1 ? (float) (1 - 4 * std::abs (std::fmod (p + 0.25, 1.0) - 0.5)) : shape == 2 ? (float) (1 - 2 * p) : shape == 3 ? (p < 0.5 ? 1.0f : -1.0f) : s.f[0];
                    if (begin && i == 0) s.f[1] = y; s.f[1] += 0.02f * (y - s.f[1]); y = shape == 0 ? y : s.f[1]; // corners eased, so squares do not click
                    o[i] = y; u[i] = 0.5f + 0.5f * y;
                    s.p[0] += (lane ? ext.linesPerSample / cycle : lfoHz (v[0]) / rate) * (on[0] ? std::exp2 (juce::jlimit (-6.0f, 6.0f, 4 * in[0][i])) : 1.0f); if (s.p[0] >= 1) { s.p[0] -= std::floor (s.p[0]); s.f[0] = noise(); }
                }
                break;
            }
            case mVca: for (int i = 0; i < n; ++i) o[i] = in[0][i] * juce::jlimit (0.0f, 4.0f, v[0] + in[1][i]); break;
            case mOut:
            {
                const float g = 1.4f * v[0] * v[0] * (1 - v[2] * (1 - velocity)), gl = g * std::min (1.0f, 2 - 2 * v[1]), gr = g * std::min (1.0f, 2 * v[1]);
                const float cut = (dying ? 1 / 0.003f : 1 / 0.02f) / fr; const bool ending = dying || (! gate && released > plan.maxRelease);
                auto tame = [] (float x) { const float a = std::abs (x); return a <= 1.5f ? x : (x > 0 ? 1.0f : -1.0f) * (1.5f + std::tanh (a - 1.5f)); };
                for (int i = 0; i < n; ++i)
                {
                    if (ending) fade = std::max (0.0f, fade - cut);
                    const float a = tame (in[0][i] + in[1][i]) * gl * fade, b = tame (in[0][i] + in[2][i]) * gr * fade; peak = std::max ({ peak, std::abs (a), std::abs (b) }); l[i] += a; r[i] += b;
                }
                break;
            }
            default: break;
        }
        for (size_t p = 0; p < sp.outs.size(); ++p) { float* x = buf ((int) id, (int) p); if (! std::isfinite (x[n - 1])) { std::fill (x, x + kChunk, 0.0f); s = {}; s.type = m.type; } else std::fill (x + n, x + kChunk, x[n - 1]); }
    }
    if (! gate) released += n / rate; else held += n / rate;
    quiet = peak < 3.0e-5f ? quiet + n : 0;
    // A note ends when it has faded, when the patch's longest release is over, or when nothing is patched to Out.
    if (fade <= 0 || (! gate && quiet > 0.05 * rate)) active = false;
}

// ---------------------------------------------------------------- presets
namespace
{
struct Build
{
    SynthPatch p; int next = 0;
    int add (int type, std::initializer_list<std::pair<int, float>> v = {}) { auto m = makeModule (type, next++); for (auto [k, x] : v) m.v[(size_t) k] = x; p.modules.push_back (m); return m.id; }
    void wire (int from, int to, int in, float amount = 1, int out = 0) { p.cables.push_back ({ from, out, to, in, amount }); }
};
float step (int i, int n) { return ((float) i + 0.5f) / (float) n; }
float oct (int o) { return step (o + 3, 7); }
float semi (int s) { return step (s + 12, 25); }
enum { sine, tri, saw, square, super };
float shp (int s) { return step (s, 5); }
}

const juce::StringArray& synthPresetNames()
{
    static const juce::StringArray n { "All-purpose", "Bass", "Reese", "Pad", "Pluck", "Lead", "FM bell", "Plucked string", "Kick", "Snare", "Hat", "Guitar filter", "Guitar ring", "Empty" };
    return n;
}

InstPtr makeSynth (int preset)
{
    Build b; auto& B = b;
    // The usual path: oscillators, mixer, filter, VCA, with an envelope each for tone and volume.
    auto classic = [&] (std::initializer_list<std::pair<int, float>> o1, std::initializer_list<std::pair<int, float>> o2, std::initializer_list<std::pair<int, float>> mix, std::initializer_list<std::pair<int, float>> filter, std::initializer_list<std::pair<int, float>> tone, float toneAmt, std::initializer_list<std::pair<int, float>> amp, std::initializer_list<std::pair<int, float>> lfo, float toCut, float toPitch, std::initializer_list<std::pair<int, float>> keys, float level)
    {
        const int k = B.add (mKeys, keys), a = B.add (mOsc, o1), c = B.add (mOsc, o2), nz = B.add (mNoise), mx = B.add (mMixer, mix), f = B.add (mFilter, filter), v = B.add (mVca), o = B.add (mOut, { { 0, level } }), e1 = B.add (mEnv, amp), e2 = B.add (mEnv, tone), lf = B.add (mLfo, lfo);
        juce::ignoreUnused (k); B.wire (a, mx, 0); B.wire (c, mx, 1); B.wire (nz, mx, 2); B.wire (mx, f, 0); B.wire (f, v, 0); B.wire (v, o, 0); B.wire (e1, v, 1); B.wire (e2, f, 1, toneAmt); B.wire (lf, f, 2, toCut);
        if (toPitch != 0) { B.wire (lf, a, 0, toPitch); B.wire (lf, c, 0, toPitch); }
    };
    switch (preset)
    {
        case 1: classic ({ { 0, shp (saw) }, { 1, oct (0) } }, { { 0, shp (square) }, { 1, oct (-1) } }, { { 0, 0.6f }, { 1, 0.6f }, { 2, 0 }, { 3, 0 } }, { { 1, 0.36f }, { 2, 0.35f }, { 3, 0.35f }, { 4, 0.3f } }, { { 0, 0 }, { 1, 0.3f }, { 2, 0.1f }, { 3, 0.2f } }, 0.28f, { { 0, 0 }, { 1, 0.45f }, { 2, 0.7f }, { 3, 0.17f } }, { { 0, 0.5f } }, 0, 0, { { 1, 1 } }, 0.62f); break;
        case 2: classic ({ { 0, shp (saw) }, { 1, oct (0) }, { 3, 0.34f } }, { { 0, shp (saw) }, { 1, oct (0) }, { 3, 0.66f } }, { { 0, 0.65f }, { 1, 0.65f }, { 2, 0 }, { 3, 0 } }, { { 1, 0.45f }, { 2, 0.25f }, { 3, 0.5f }, { 4, 0.2f } }, { { 0, 0 }, { 2, 0 } }, 0, { { 0, 0.05f }, { 2, 1 }, { 3, 0.2f } }, { { 0, step (7, 11) }, { 2, 1 } }, 0.12f, 0, { { 0, 0.35f }, { 1, 1 } }, 0.6f); break;
        case 3: classic ({ { 0, shp (super) }, { 4, 0.5f } }, { { 0, shp (super) }, { 1, oct (-1) }, { 4, 0.4f } }, { { 0, 0.5f }, { 1, 0.4f }, { 2, 0.03f }, { 3, 0 } }, { { 1, 0.5f }, { 2, 0.15f } }, { { 0, 0.5f }, { 1, 0.6f }, { 2, 0.5f }, { 3, 0.5f } }, 0.15f, { { 0, 0.42f }, { 1, 0.5f }, { 2, 0.85f }, { 3, 0.55f } }, { { 0, 0.28f } }, 0.06f, 0.0012f, {}, 0.5f); break;
        case 4: classic ({ { 0, shp (saw) } }, { { 0, shp (square) }, { 1, oct (1) }, { 4, 0.3f } }, { { 0, 0.6f }, { 1, 0.35f }, { 2, 0 }, { 3, 0 } }, { { 1, 0.35f }, { 2, 0.4f }, { 4, 0.5f } }, { { 0, 0 }, { 1, 0.27f }, { 2, 0 }, { 3, 0.25f } }, 0.42f, { { 0, 0 }, { 1, 0.42f }, { 2, 0 }, { 3, 0.35f } }, {}, 0, 0, {}, 0.65f); break;
        case 5: classic ({ { 0, shp (square) }, { 4, 0.4f } }, { { 0, shp (saw) }, { 3, 0.58f } }, { { 0, 0.5f }, { 1, 0.5f }, { 2, 0 }, { 3, 0 } }, { { 1, 0.62f }, { 2, 0.3f }, { 3, 0.4f }, { 4, 0.4f } }, { { 1, 0.35f }, { 2, 0.4f } }, 0.12f, { { 0, 0.06f }, { 2, 0.85f }, { 3, 0.25f } }, { { 0, 0.75f } }, 0, 0.004f, { { 0, 0.3f }, { 1, 1 } }, 0.55f); break;
        case 6:
        {
            const int m = b.add (mOsc, { { 0, shp (sine) }, { 1, oct (2) }, { 2, semi (-5) } }), c = b.add (mOsc, { { 0, shp (sine) } }), e1 = b.add (mEnv, { { 0, 0 }, { 1, 0.65f }, { 2, 0 }, { 3, 0.55f } }), e2 = b.add (mEnv, { { 0, 0 }, { 1, 0.45f }, { 2, 0 }, { 3, 0.45f }, { 4, 0.6f } }), v1 = b.add (mVca), v2 = b.add (mVca), o = b.add (mOut);
            b.add (mKeys); b.wire (m, v1, 0); b.wire (e2, v1, 1); b.wire (v1, c, 1, 0.35f); b.wire (c, v2, 0); b.wire (e1, v2, 1); b.wire (v2, o, 0); break;
        }
        case 7: { b.add (mKeys); const int s = b.add (mString), f = b.add (mFilter, { { 1, 0.85f }, { 2, 0 } }), o = b.add (mOut, { { 0, 0.75f } }); b.wire (s, f, 0); b.wire (f, o, 0); break; }
        case 8:
        {
            b.add (mKeys); const int o1 = b.add (mOsc, { { 0, shp (sine) }, { 1, oct (-2) }, { 2, semi (-4) }, { 5, 0 } }), nz = b.add (mNoise, { { 0, 0.2f } }), drop = b.add (mEnv, { { 0, 0 }, { 1, 0.27f }, { 2, 0 }, { 3, 0.27f } }), amp = b.add (mEnv, { { 0, 0 }, { 1, 0.36f }, { 2, 0 }, { 3, 0.36f } }), tick = b.add (mEnv, { { 0, 0 }, { 1, 0.12f }, { 2, 0 }, { 3, 0.12f } }), v1 = b.add (mVca), v2 = b.add (mVca), mx = b.add (mMixer, { { 0, 1 }, { 1, 0.25f } }), sh = b.add (mShaper, { { 0, 0.22f } }), o = b.add (mOut, { { 0, 0.85f } });
            b.wire (drop, o1, 0, 0.8f); b.wire (o1, v1, 0); b.wire (amp, v1, 1); b.wire (nz, v2, 0); b.wire (tick, v2, 1); b.wire (v1, mx, 0); b.wire (v2, mx, 1); b.wire (mx, sh, 0); b.wire (sh, o, 0); break;
        }
        case 9:
        {
            b.add (mKeys); const int o1 = b.add (mOsc, { { 0, shp (tri) }, { 1, oct (0) }, { 2, semi (-6) }, { 5, 0 } }), nz = b.add (mNoise), f = b.add (mFilter, { { 0, step (2, 4) }, { 1, 0.6f }, { 2, 0.2f }, { 4, 0 } }), drop = b.add (mEnv, { { 0, 0 }, { 1, 0.2f }, { 2, 0 }, { 3, 0.2f } }), e1 = b.add (mEnv, { { 0, 0 }, { 1, 0.27f }, { 2, 0 }, { 3, 0.27f } }), e2 = b.add (mEnv, { { 0, 0 }, { 1, 0.3f }, { 2, 0 }, { 3, 0.3f } }), v1 = b.add (mVca), v2 = b.add (mVca), mx = b.add (mMixer, { { 0, 0.7f }, { 1, 0.7f } }), o = b.add (mOut, { { 0, 0.7f } });
            b.wire (drop, o1, 0, 0.25f); b.wire (o1, v1, 0); b.wire (e1, v1, 1); b.wire (nz, f, 0); b.wire (f, v2, 0); b.wire (e2, v2, 1); b.wire (v1, mx, 0); b.wire (v2, mx, 1); b.wire (mx, o, 0); break;
        }
        case 10:
        {
            b.add (mKeys); const int nz = b.add (mNoise), o1 = b.add (mOsc, { { 0, shp (square) }, { 1, oct (3) }, { 2, semi (5) }, { 5, 0 } }), o2 = b.add (mOsc, { { 0, shp (square) }, { 1, oct (2) }, { 2, semi (11) }, { 5, 0 } }), rg = b.add (mRing), mx = b.add (mMixer, { { 0, 0.6f }, { 1, 0.35f } }), f = b.add (mFilter, { { 0, step (2, 4) }, { 1, 0.86f }, { 2, 0.2f }, { 4, 0 } }), e = b.add (mEnv, { { 0, 0 }, { 1, 0.2f }, { 2, 0 }, { 3, 0.2f } }), v = b.add (mVca), o = b.add (mOut, { { 0, 0.75f } });
            b.wire (o1, rg, 0); b.wire (o2, rg, 1); b.wire (nz, mx, 0); b.wire (rg, mx, 1); b.wire (mx, f, 0); b.wire (f, v, 0); b.wire (e, v, 1); b.wire (v, o, 0); break;
        }
        case 11:
        {
            b.add (mKeys, { { 1, 1 } }); const int in = b.add (mAudioIn, { { 0, 0.7f }, { 1, 0.45f } }), sh = b.add (mShaper, { { 0, 0.4f } }), f = b.add (mFilter, { { 1, 0.3f }, { 2, 0.55f }, { 3, 0.2f }, { 4, 0 } }), e = b.add (mEnv, { { 0, 0.05f }, { 2, 1 }, { 3, 0.2f } }), v = b.add (mVca), o = b.add (mOut, { { 2, 0 } });
            b.wire (in, sh, 0); b.wire (sh, f, 0); b.wire (in, f, 1, 0.5f, 1); b.wire (f, v, 0); b.wire (e, v, 1); b.wire (v, o, 0); break;
        }
        case 12:
        {
            b.add (mKeys, { { 0, 0.3f }, { 1, 1 } }); const int in = b.add (mAudioIn, { { 0, 0.7f } }), os = b.add (mOsc, { { 0, shp (sine) } }), rg = b.add (mRing), mx = b.add (mMixer, { { 0, 0.4f }, { 1, 0.8f } }), e = b.add (mEnv, { { 0, 0.05f }, { 2, 1 }, { 3, 0.2f } }), v = b.add (mVca), o = b.add (mOut, { { 2, 0 } });
            b.wire (in, rg, 0); b.wire (os, rg, 1); b.wire (in, mx, 0); b.wire (rg, mx, 1); b.wire (mx, v, 0); b.wire (e, v, 1); b.wire (v, o, 0); break;
        }
        case 13: b.add (mKeys); b.add (mOut); break;
        default: preset = 0; classic ({ { 0, shp (saw) } }, { { 0, shp (square) }, { 1, oct (-1) }, { 3, 0.56f } }, { { 0, 0.55f }, { 1, 0.4f }, { 2, 0 }, { 3, 0 } }, { { 1, 0.5f }, { 2, 0.25f }, { 4, 0.4f } }, { { 0, 0 }, { 1, 0.42f }, { 2, 0.2f }, { 3, 0.35f } }, 0.25f, { { 0, 0.05f }, { 1, 0.4f }, { 2, 0.75f }, { 3, 0.3f } }, { { 0, 0.68f } }, 0, 0, {}, 0.6f); break;
    }
    // Keys first and Out last, whatever order the patch was built in.
    std::stable_sort (b.p.modules.begin(), b.p.modules.end(), [] (auto& x, auto& y) { auto rank = [] (int t) { return t == mKeys ? 0 : t == mOut ? 2 : 1; }; return rank (x.type) < rank (y.type); });
    b.p.number(); auto i = std::make_shared<Instrument>(); i->name = preset == 0 ? "Synth" : preset == 13 ? "Patch" : synthPresetNames()[preset]; i->synth = std::make_shared<SynthPatch> (b.p); i->oneShot = false;
    return i;
}
} // namespace tl
