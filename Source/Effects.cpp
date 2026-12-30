#include "Effects.h"
#include "Looper.h"
#include "NoteFx.h"

namespace tl
{
using juce::String;
constexpr double pi = juce::MathConstants<double>::pi;

// ---------------------------------------------------------------- knob descriptions
static String pct (float v) { return String (juce::roundToInt (v * 100)) + "%"; }
static String hzText (double f) { return f >= 1000 ? String (f / 1000, 1) + " k" : String ((int) f) + " Hz"; }
static double cutoffHz (float v) { return 20.0 * std::pow (1000.0, (double) v); }
static double midHz (float v) { return 150.0 * std::pow (50.0, (double) v); }
static double lowCutHz (float v) { return 20.0 * std::pow (30.0, (double) v); }
static double highCutHz (float v) { return 1500.0 * std::pow (13.4, (double) v); }
static double rateHz (float v) { return 0.05 * std::pow (200.0, (double) v); }
static double lineRate (float v) { static const double s[] = { 0.25, 0.5, 1, 2, 3, 4, 6, 8, 16, 32, 64 }; return s[stepOf (v, 11)]; }
static String linesText (double d) { return String (d, d == std::floor (d) ? 0 : d < 0.5 ? 2 : 1) + (d == 1 ? " step" : " steps"); }
static String db18 (float v) { return String ((v - 0.5f) * 36, 1) + " dB"; }

static double octaves (float v) { return 0.1 * std::pow (40.0, (double) v); } // a tenth of an octave to four
double eqBandQ (float v) { const double n = std::pow (2.0, octaves (v)); return std::sqrt (n) / (n - 1); }
static std::vector<KnobSpec> eq10Knobs()
{
    static std::array<std::string, kEqBands * 3> names; std::vector<KnobSpec> k (kFxKnobs, { "", 0, pct, 1 });
    auto kind = [] (float v) { return String (std::array { "Shelf", "Bell", "Cut" }[(size_t) stepOf (v, 3)]); };
    k[eqOut] = { "Output", 0.5f, db18 }; k[eqLowType] = { "Band 1 shape", 0, kind, 3 }; k[eqHighType] = { "Band 10 shape", 0, kind, 3 };
    for (int b = 0; b < kEqBands; ++b)
    {
        const auto n = "Band " + std::to_string (b + 1); names[(size_t) b] = n + " gain"; names[(size_t) (b + 10)] = n + " frequency"; names[(size_t) (b + 20)] = n + " width";
        k[(size_t) (eqGain + b)] = { names[(size_t) b].c_str(), 0.5f, db18 };
        k[(size_t) (eqFreq + b)] = { names[(size_t) (b + 10)].c_str(), (float) (std::log10 (31.25 * std::pow (2.0, b) / 20) / 3), [] (float v) { return hzText (eqHz (v)); } }; // an octave apart, as on a graphic EQ
        k[(size_t) (eqWidth + b)] = { names[(size_t) (b + 20)].c_str(), (float) (std::log (10.0) / std::log (40.0)), [] (float v) { return "Q " + String (eqBandQ (v), 2) + "   " + String (octaves (v), 2) + " oct"; } };
    }
    return k;
}

String earLowText (float v) { const float hz = Ear::lowHz (v); return hz <= 0 ? String ("Off") : "below " + hzText (hz); }
String earHighText (float v) { const float hz = Ear::highHz (v); return hz <= 0 ? String ("Off") : "above " + hzText (hz); }
static FxSpec looperSpec()
{
    return { "Looper", { { "Timing", 0, [] (float v) { return String (std::array { "Bars of the song", "The first looper", "Free time" }[(size_t) stepOf (v, 3)]); }, 3 }, { "Length", 0, [] (float v) { return String (std::array { "As played", "1 bar", "2 bars", "4 bars", "8 bars", "16 bars", "32 bars" }[(size_t) stepOf (v, 7)]); }, 7 },
                       { "After recording", 0, [] (float v) { return String (std::array { "Play", "Overdub" }[(size_t) stepOf (v, 2)]); }, 2 }, { "Older layers", 1, pct }, { "Stop fades", 0, [] (float v) { return v < 0.02f ? String ("At once") : String (10 * v * v, 1) + " s"; } }, { "Live sound", 1, pct } }, "Loop level", 1, true };
}
const FxSpec& fxSpec (int type)
{
    if (type >= kNoteFx) return noteSpec (type);
    static const std::array<FxSpec, fxAmp> specs {{
        { "Drive", { { "Amount", 0.35f, pct }, { "Type", 0, [] (float v) { return String (std::array { "Tube", "Hard", "Fuzz", "Fold" }[(size_t) stepOf (v, 4)]); }, 4 }, { "Tone", 1, pct }, { "Output", 0.5f, db18 } }, "Mix", 1 },
        { "Crush", { { "Bits", 0.5f, [] (float v) { return String (16 - 12.5f * v, 1) + " bits"; } }, { "Rate", 0.3f, [] (float v) { return String (juce::roundToInt (48000 / (1 + 39 * v * v))) + " Hz"; } } }, "Mix", 1 },
        { "Filter", { { "Cutoff", 0.6f, [] (float v) { return hzText (cutoffHz (v)); } }, { "Reso", 0.3f, pct }, { "Mode", 0, [] (float v) { return String (std::array { "Low", "Band", "High", "Notch" }[(size_t) stepOf (v, 4)]); }, 4 },
                      { "LFO", 0, pct }, { "LFO rate", 0.75f, [] (float v) { return linesText (lineRate (v)); }, 11 } }, "Mix", 1 },
        { "EQ", { { "Low cut", 0, [] (float v) { return v <= 0 ? String ("Off") : hzText (lowCutHz (v)); } }, { "Low", 0.5f, db18 }, { "Mid", 0.5f, db18 }, { "Mid freq", 0.5f, [] (float v) { return hzText (midHz (v)); } }, { "High", 0.5f, db18 } }, "Mix", 1 },
        { "Compressor", { { "Thresh", 0.6f, [] (float v) { return String (-50 + 50 * v, 1) + " dB"; } }, { "Ratio", 0.4f, [] (float v) { return String (1 + 19 * v * v, 1) + ":1"; } },
                          { "Attack", 0.4f, [] (float v) { return String (0.1 * std::pow (1000.0, (double) v), 1) + " ms"; } }, { "Release", 0.5f, [] (float v) { return String ((int) (10 * std::pow (100.0, (double) v))) + " ms"; } },
                          { "Makeup", 0, [] (float v) { return String (24 * v, 1) + " dB"; } }, { "Hears no lows", 0, earLowText }, { "Hears no highs", 0, earHighText } }, "Mix", 1 },
        { "Chop", { { "Length", 0.2f, [] (float v) { return linesText (lineRate (v)); }, 11 }, { "Depth", 1, pct }, { "Shape", 1, [] (float v) { return v < 0.1f ? String ("Sine") : v > 0.9f ? String ("Square") : pct (v); } }, { "Open", 0.5f, pct } }, "Mix", 1 },
        { "Chorus", { { "Rate", 0.4f, [] (float v) { return String (rateHz (v), 2) + " Hz"; } }, { "Depth", 0.4f, pct }, { "Delay", 0.5f, [] (float v) { return String (0.5 + 19.5 * v, 1) + " ms"; } }, { "Feedback", 0, pct } }, "Mix", 0.5f },
        { "Phaser", { { "Rate", 0.35f, [] (float v) { return String (rateHz (v), 2) + " Hz"; } }, { "Depth", 0.7f, pct }, { "Feedback", 0.4f, pct } }, "Mix", 0.5f },
        { "Delay", { { "Time", 0.45f, [] (float v) { return linesText (delayLines (v)); }, 11 }, { "Feedback", 0.4f, pct }, { "Tone", 0.6f, pct }, { "Ping-pong", 0, pct }, { "Dry", 1, pct } }, "Send", 0.4f, true },
        { "Reverb", { { "Size", 0.5f, pct }, { "Damp", 0.45f, pct }, { "Pre-delay", 0, [] (float v) { return String ((int) (150 * v)) + " ms"; } }, { "Dry", 1, pct } }, "Send", 0.3f, true },
        { "Cab", { { "Cabinet", 0.45f, [] (float v) { return String (std::array { "1x12", "2x12", "4x12", "Bass 8x10", "Radio", "My file" }[(size_t) stepOf (v, 6)]); }, 6 }, { "Mic", 0.3f, [] (float v) { return v < 0.03f ? String ("Centre") : v > 0.97f ? String ("Edge") : pct (v); } },
                   { "Distance", 0.1f, [] (float v) { return String ((int) (2 + 98 * v)) + " cm"; } }, { "Low cut", 0.3f, [] (float v) { return v <= 0 ? String ("Off") : hzText (lowCutHz (v)); } }, { "High cut", 0.75f, [] (float v) { return v >= 1 ? String ("Off") : hzText (highCutHz (v)); } }, { "Level", 0.5f, db18 } }, "Mix", 1 },
        { "Send", { { "Dry", 1, pct } }, "Amount", 1 },
        { "Return", {}, "Level", 1 },
        { "EQ 10", eq10Knobs(), "Mix", 1 },
        { "Plug-in", std::vector<KnobSpec> (kPlugKnobs + 1, { "Knob", 0, pct, 1 }), "Mix", 1 }, // named by the plug-in; never smoothed here
        { "Stereo", { { "Pan", 0.5f, [] (float v) { return paramText (pPan, v); } }, { "Width", 0.5f, [] (float v) { return paramText (pWidth, v); } }, { "Surround", 0, [] (float v) { return paramText (pSurround, v); } } }, "Mix", 1 },
        { "Tune", { { "Key", 0, [] (float v) { return String (std::array { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }[(size_t) stepOf (v, 12)]); }, 12 }, { "Scale", 0, [] (float v) { return String (tuneScale (stepOf (v, kTuneScales)).name); }, kTuneScales },
                    { "Retune", 0.3f, [] (float v) { return v < 0.01f ? String ("Hard") : String (juce::roundToInt (5 * std::pow (100.0, (double) v))) + " ms"; } }, { "Amount", 1, pct }, { "Transpose", 0.5f, [] (float v) { const int k = stepOf (v, 25) - 12; return (k > 0 ? "+" : "") + String (k) + (std::abs (k) == 1 ? " semitone" : " semitones"); }, 25 },
                    { "Throat", 0.5f, [] (float v) { const int k = juce::roundToInt ((v - 0.5f) * 200); return k == 0 ? String ("Natural") : k > 0 ? "Smaller " + String (k) + "%" : "Bigger " + String (-k) + "%"; } }, { "Tuning", 0.5f, [] (float v) { return "A = " + String (440 * std::pow (2.0, (v - 0.5) / 12), 1); } } }, "Mix", 1 },
        { "Limiter", { { "Input", 0, [] (float v) { return "+" + String (24 * v, 1) + " dB"; } }, { "Ceiling", 0.975f, [] (float v) { return String (-12 + 12 * v, 1) + " dB"; } }, { "Release", 0.5f, [] (float v) { return String (juce::roundToInt (5 * std::pow (200.0, (double) v))) + " ms"; } } }, "Mix", 1 },
        { "Maximizer", { { "Loudness", 0.25f, [] (float v) { return "+" + String (24 * v, 1) + " dB"; } }, { "Ceiling", 0.975f, [] (float v) { return String (-12 + 12 * v, 1) + " dB"; } }, { "Rounding", 0.35f, pct }, { "Release", 0.45f, [] (float v) { return String (juce::roundToInt (10 * std::pow (60.0, (double) v))) + " ms"; } },
                         { "Same level", 0, [] (float v) { return String (v >= 0.5f ? "On, to compare" : "Off"); }, 2 } }, "Mix", 1 },
    }};
    static const auto more = [] { std::vector<FxSpec> v; for (int t = fxAmp; t < fxLooper; ++t) v.push_back (faustSpec (t)); v.push_back (looperSpec()); return v; }();
    return type >= fxAmp ? more[(size_t) (juce::jmin (type, kFxTypes - 1) - fxAmp)] : specs[(size_t) juce::jmax (0, type)];
}

FxSlot makeFx (int type, int id, bool wetOnly)
{
    FxSlot s; s.type = type; s.id = id;
    const auto& sp = fxSpec (type);
    for (size_t k = 0; k < sp.knobs.size(); ++k) s.v[k] = sp.knobs[k].def;
    if (type == nfArp) for (int k = 0; k < kArpSteps; ++k) s.v[(size_t) (kArpStep0 + k)] = 1;
    s.v[kMix] = wetOnly && type != fxCab ? 1.0f : sp.mixDef;
    if (wetOnly && type == fxDelay) s.v[4] = 0;
    if (wetOnly && type == fxReverb) s.v[3] = 0;
    if (const int k = faustDry (type); wetOnly && k >= 0) s.v[(size_t) k] = 0;
    return s;
}

void readyStack (Song& s, int t, int which) // in the order of the list in Rack.cpp
{
    auto put = [&] (int c, int type, std::initializer_list<std::pair<int, float>> v, int target = 1) { auto x = makeFx (type, s.newFx (type), c != 0); for (auto [k, y] : v) x.v[(size_t) k] = y; x.target = target; s.chain (t, c).push_back (x); };
    if (which == 0) { put (0, fxDrive, { { 0, 0.55f }, { 3, 0.42f } }); put (0, fxCab, { { 0, 0.42f } }); put (0, fxDelay, { { kMix, 0.2f } }); put (0, fxReverb, { { kMix, 0.18f } }); }
    const auto voice = [] (int v) { return ((float) v + 0.5f) / 7; }; // of the Guitar amp: drive, voice, bass, mid, treble, presence, level
    if (which == 3) { put (0, fxComp, { { 0, 0.55f }, { 1, 0.35f }, { 4, 0.15f } }); put (0, fxAmp, { { 0, 0.12f }, { 1, voice (1) }, { 6, 0.75f } }); put (0, fxCab, { { 0, 0.08f } }); put (0, fxSpring, { { kMix, 0.25f } }); }
    if (which == 4) { put (0, fxGate, { { 0, 0.3f } }); put (0, fxAmp, { { 0, 0.42f }, { 1, voice (2) }, { 2, 0.4f }, { 3, 0.6f } }); put (0, fxCab, { { 0, 0.42f } }); put (0, fxPlate, { { kMix, 0.15f } }); }
    if (which == 5) { put (0, fxGate, { { 0, 0.35f } }); put (0, fxAmp, { { 0, 0.75f }, { 1, voice (3) }, { 3, 0.7f } }); put (0, fxCab, { { 0, 0.42f } }); put (0, fxDelay, { { kMix, 0.25f } }); put (0, fxPlate, { { kMix, 0.2f } }); }
    if (which == 6) { put (0, fxGate, { { 0, 0.45f }, { 3, 0.4f } }); put (0, fxEq, { { 0, 0.55f }, { 2, 0.65f }, { 3, 0.45f } }); put (0, fxDrive, { { 0, 0.2f }, { 3, 0.6f } }); put (0, fxAmp, { { 0, 0.85f }, { 1, voice (3) }, { 2, 0.55f }, { 3, 0.4f }, { 4, 0.6f }, { 5, 0.6f } }); put (0, fxCab, { { 0, 0.42f } }); }
    if (which == 7) { put (0, fxVibe, { { 0, 0.4f }, { 1, 0.5f } }); put (0, fxAmp, { { 0, 0.2f }, { 1, voice (4) }, { 6, 0.65f } }); put (0, fxCab, { { 0, 0.25f } }); put (0, fxDelay, { { kMix, 0.35f }, { 1, 0.5f } }); put (0, fxShimmer, { { kMix, 0.4f } }); }
    if (which == 8) { put (0, fxComp, { { 0, 0.5f }, { 1, 0.45f }, { 4, 0.2f } }); put (0, fxAmp, { { 0, 0.2f }, { 1, voice (5) }, { 2, 0.65f }, { 4, 0.45f }, { 6, 0.65f } }); put (0, fxCab, { { 0, 0.58f }, { 3, 0 } }); }
    if (which == 1) { put (0, fxSend, { { kMix, 0.6f } }); put (1, fxCrush, { { 0, 0.75f }, { 1, 0.4f } }); put (1, fxComp, { { 0, 0.4f }, { 1, 0.7f }, { 4, 0.3f } }); }
    if (which == 2) { put (0, fxSend, {}); put (0, fxFilter, { { 0, 0.42f }, { 1, 0 } }); put (1, fxFilter, { { 0, 0.42f }, { 1, 0 }, { 2, 0.6f } }); put (1, fxDrive, { { 0, 0.5f } }); }
}

// ---------------------------------------------------------------- building blocks
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1[2] {}, z2[2] {};
    void clear() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }
    float run (int c, float x) { const float y = b0 * x + z1[c]; z1[c] = b1 * x - a1 * y + z2[c]; z2[c] = b2 * x - a2 * y; return y; }
    void set (double B0, double B1, double B2, double A0, double A1, double A2) { b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0); a1 = (float) (A1 / A0); a2 = (float) (A2 / A0); }
    static double w (double f, double rate) { return 2 * pi * juce::jlimit (5.0, rate * 0.47, f) / rate; }
    void lowpass (double f, double q, double rate) { const double x = w (f, rate), c = std::cos (x), a = std::sin (x) / (2 * q); set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + a, -2 * c, 1 - a); }
    void highpass (double f, double q, double rate) { const double x = w (f, rate), c = std::cos (x), a = std::sin (x) / (2 * q); set ((1 + c) / 2, -1 - c, (1 + c) / 2, 1 + a, -2 * c, 1 - a); }
    void peak (double f, double db, double q, double rate) { const double A = std::pow (10.0, db / 40), x = w (f, rate), c = std::cos (x), a = std::sin (x) / (2 * q); set (1 + a * A, -2 * c, 1 - a * A, 1 + a / A, -2 * c, 1 - a / A); }
    void notch (double f, double q, double rate) { const double x = w (f, rate), c = std::cos (x), a = std::sin (x) / (2 * q); set (1, -2 * c, 1, 1 + a, -2 * c, 1 - a); }
    void shelf (bool high, double f, double db, double rate)
    {
        const double A = std::pow (10.0, db / 40), x = w (f, rate), s = high ? -1 : 1, c = std::cos (x), b = std::sin (x) * std::sqrt (2 * A); // slope 1
        set (A * ((A + 1) - s * (A - 1) * c + b), s * 2 * A * ((A - 1) - s * (A + 1) * c), A * ((A + 1) - s * (A - 1) * c - b),
             (A + 1) + s * (A - 1) * c + b, -s * 2 * ((A - 1) + s * (A + 1) * c), (A + 1) + s * (A - 1) * c - b);
    }
};
static float gainOf (float v) { return std::pow (10.0f, (v - 0.5f) * 1.8f); } // +-18 dB
static float soft (float x) { return x > 1.0f || x < -1.0f ? std::tanh (x * 0.7615942f) / 0.9f : x; } // only touches overloads

// ---------------------------------------------------------------- effects
void StripFilter::process (float* l, float* r, int n, float cutoff, float reso)
{
    if (cutoff >= 0.999f && reso < 0.001f) { reset(); return; }
    const float g = (float) std::tan (pi * std::min (cutoffHz (cutoff), rate * 0.45) / rate), k = 1.0f / (0.707f + reso * reso * 11.0f);
    const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
    float* ch[2] = { l, r };
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < n; ++i)
        {
            const float v3 = ch[c][i] - s2[c], v1 = a1 * s1[c] + a2 * v3, v2 = s2[c] + a2 * s1[c] + a3 * v3;
            s1[c] = 2 * v1 - s1[c]; s2[c] = 2 * v2 - s2[c]; ch[c][i] = v2;
        }
}

// Ten bands: bells an octave apart to begin with, and a choice of shape at both ends.
struct Eq10 : Device
{
    double rate = 44100; std::array<Biquad, kEqBands> q; std::array<bool, kEqBands> live {}; std::array<float, kFxKnobs> seen { -1 }; float out = -1;
    static bool design (Biquad& b, const float* v, int i, double rate) // false: this band does nothing
    {
        const double hz = eqHz (v[eqFreq + i]), db = (v[eqGain + i] - 0.5) * 36; const int kind = eqKind (v, i); const double Q = eqBandQ (v[eqWidth + i]); const bool plain = (i == 0 && v[38] <= 0) || (i == kEqBands - 1 && v[39] <= 0); // cuts from before the width counted
        if (kind == eqLowCut) { b.highpass (hz, plain ? 0.707 : Q / 2, rate); return true; } if (kind == eqHighCut) { b.lowpass (hz, plain ? 0.707 : Q / 2, rate); return true; } if (kind == eqNotch) { b.notch (hz, Q, rate); return true; }
        if (std::abs (db) < 0.02) return false; if (kind == eqBell) b.peak (hz, db, Q, rate); else b.shelf (kind == eqHighShelf, hz, db, rate); return true;
    }
    void prepare (double r) override { rate = r; seen[0] = -1; reset(); }
    void reset() override { for (auto& b : q) b.clear(); out = -1; }
    void process (float* l, float* r, int n, const float* v, const Context&) override
    {
        if (! std::equal (seen.begin(), seen.end(), v)) { std::copy (v, v + kFxKnobs, seen.begin()); for (int i = 0; i < kEqBands; ++i) { const bool on = design (q[(size_t) i], v, i, rate); if (! on && live[(size_t) i]) q[(size_t) i].clear(); live[(size_t) i] = on; } }
        float* ch[2] = { l, r }; for (size_t i = 0; i < kEqBands; ++i) if (live[i]) for (int c = 0; c < 2; ++c) for (int k = 0; k < n; ++k) ch[c][k] = q[i].run (c, ch[c][k]);
        const float to = gainOf (v[eqOut]); if (out < 0) out = to; for (int k = 0; k < n; ++k) { const float g = out + (to - out) * (float) (k + 1) / (float) n; l[k] *= g; r[k] *= g; } out = to;
    }
};
double eq10Db (const float* v, double hz, double rate)
{
    const std::complex<double> z = std::polar (1.0, -2 * juce::MathConstants<double>::pi * std::min (hz, rate * 0.49) / rate); double sum = (v[eqOut] - 0.5) * 36;
    for (int i = 0; i < kEqBands; ++i) { Biquad b; if (Eq10::design (b, v, i, rate)) sum += 20 * std::log10 (std::max (1.0e-6, std::abs (((double) b.b0 + (double) b.b1 * z + (double) b.b2 * z * z) / (1.0 + (double) b.a1 * z + (double) b.a2 * z * z)))); }
    return sum;
}

// Waveshapers averaged between samples (antiderivative method), which keeps aliasing down.
struct Drive : Device
{
    double rate = 44100, last[2] {}, gain = 1; float lp[2] {}, dcX[2] {}, dcY[2] {}; int shape = -1;
    void prepare (double r) override { rate = r; reset(); }
    void reset() override { last[0] = last[1] = 0; lp[0] = lp[1] = dcX[0] = dcX[1] = dcY[0] = dcY[1] = 0; gain = -1; }
    static double tanhInt (double x) { const double a = std::abs (x); return a + std::log1p (std::exp (-2 * a)) - 0.6931471805599453; }
    static constexpr double bias = 0.7;
    static double f (int k, double x)
    {
        switch (k) { case 1: return juce::jlimit (-1.0, 1.0, x); case 2: return std::tanh (3 * x + bias) - std::tanh (bias); case 3: return std::sin (x * 1.5); default: return std::tanh (x); }
    }
    static double F (int k, double x)
    {
        switch (k)
        {
            case 1: { const double a = std::abs (x); return a <= 1 ? 0.5 * x * x : a - 0.5; }
            case 2: return tanhInt (3 * x + bias) / 3 - std::tanh (bias) * x;
            case 3: return -std::cos (x * 1.5) / 1.5;
            default: return tanhInt (x);
        }
    }
    void process (float* l, float* r, int n, const float* v, const Context&) override
    {
        const int k = stepOf (v[1], 4);
        const double to = 1.0 + 40.0 * v[0] * v[0] * (k == 2 ? 2 : k == 3 ? 0.3 : 1);
        if (gain < 0 || k != shape) { gain = to; shape = k; }
        const float out = gainOf (v[3]), tone = v[2] >= 0.995f ? 1.0f : 1.0f - std::exp ((float) (-2 * pi * 600.0 * std::pow (30.0, (double) v[2]) / rate));
        const float dc = 1.0f - (float) (2 * pi * 12 / rate);
        float* ch[2] = { l, r };
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
            {
                const double g = gain + (to - gain) * (i + 1) / n, x = ch[c][i] * g, d = x - last[c];
                float y = (float) ((std::abs (d) > 1.0e-4 ? (F (k, x) - F (k, last[c])) / d : f (k, 0.5 * (x + last[c]))) / (k == 3 ? 1.5 : std::sqrt (g)));
                last[c] = x;
                if (k == 2) { const float h = y - dcX[c] + dc * dcY[c]; dcX[c] = y; dcY[c] = h; y = h; }
                lp[c] += tone * (y - lp[c]);
                ch[c][i] = lp[c] * out;
            }
        gain = to;
    }
};

struct Crush : Device
{
    double rate = 44100, phase = 1; float held[2] {};
    void prepare (double r) override { rate = r; reset(); }
    void reset() override { phase = 1; held[0] = held[1] = 0; }
    void process (float* l, float* r, int n, const float* v, const Context&) override
    {
        const double step = 1.0 / std::max (1.0, (1.0 + 39.0 * v[1] * v[1]) * rate / 48000.0);
        const float levels = std::exp2 (15.0f - 12.5f * v[0]);
        for (int i = 0; i < n; ++i)
        {
            phase += step;
            if (phase >= 1.0) { phase -= std::floor (phase); held[0] = std::round (l[i] * levels) / levels; held[1] = std::round (r[i] * levels) / levels; }
            l[i] = held[0]; r[i] = held[1];
        }
    }
};

struct Filter : Device
{
    double rate = 44100, phase = 0; float s1[2] {}, s2[2] {};
    void prepare (double r) override { rate = r; reset(); }
    void reset() override { s1[0] = s1[1] = s2[0] = s2[1] = 0; phase = 0; }
    void process (float* l, float* r, int n, const float* v, const Context& cx) override
    {
        const double cycle = lineRate (v[4]);
        phase = cx.line >= 0 ? std::fmod (cx.line / cycle, 1.0) : std::fmod (phase + cx.linesPerSample * n / cycle, 1.0);
        const float cut = juce::jlimit (0.0f, 1.0f, v[0] + 0.4f * v[3] * (float) std::sin (2 * pi * phase));
        const float g = (float) std::tan (pi * std::min (cutoffHz (cut), rate * 0.45) / rate), k = 1.0f / (0.707f + v[1] * v[1] * 11.0f);
        const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2; const int mode = stepOf (v[2], 4);
        float* ch[2] = { l, r };
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
            {
                const float x = ch[c][i], v3 = x - s2[c], v1 = a1 * s1[c] + a2 * v3, v2 = s2[c] + a2 * s1[c] + a3 * v3;
                s1[c] = 2 * v1 - s1[c]; s2[c] = 2 * v2 - s2[c];
                ch[c][i] = mode == 0 ? v2 : mode == 1 ? k * v1 : mode == 2 ? x - k * v1 - v2 : x - k * v1;
            }
    }
};

struct Eq : Device
{
    double rate = 44100; Biquad cut, low, mid, high; float seen[5] { -1 };
    void prepare (double r) override { rate = r; seen[0] = -1; reset(); }
    void reset() override { for (auto* b : { &cut, &low, &mid, &high }) b->clear(); }
    void process (float* l, float* r, int n, const float* v, const Context&) override
    {
        if (! std::equal (v, v + 5, seen))
        {
            std::copy (v, v + 5, seen);
            cut.highpass (v[0] <= 0.001f ? 5.0 : lowCutHz (v[0]), 0.707, rate); low.shelf (false, 130, (v[1] - 0.5) * 36, rate);
            mid.peak (midHz (v[3]), (v[2] - 0.5) * 36, 0.9, rate); high.shelf (true, 5000, (v[4] - 0.5) * 36, rate);
        }
        float* ch[2] = { l, r };
        for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) ch[c][i] = high.run (c, mid.run (c, low.run (c, cut.run (c, ch[c][i]))));
    }
};

void Ear::hear (const float* l, const float* r, int n, const float* v, const Context& cx, float* a, float* b)
{
    const float* in[2] { cx.ear[0] ? cx.ear[0] : l, cx.ear[1] ? cx.ear[1] : r }; float* out[2] { a, b }; for (int c = 0; c < 2; ++c) std::copy (in[c], in[c] + n, out[c]);
    for (int f = 0; f < 2; ++f) // 12 dB for each octave
    {
        const float hz = f == 0 ? lowHz (v[kEarLow]) : highHz (v[kEarHigh]); if (hz <= 0) continue; const float g = std::tan (juce::MathConstants<float>::pi * std::min (0.45f, hz / (float) rate)), k = 1.4142f, d = 1 / (1 + g * (g + k));
        for (int c = 0; c < 2; ++c) { auto& z = s[f][c]; for (int i = 0; i < n; ++i) { const float x = out[c][i], hp = (x - z[0] * (g + k) - z[1]) * d, bp = g * hp + z[0], lp = g * bp + z[1]; z[0] = g * hp + bp; z[1] = g * bp + lp; out[c][i] = f == 0 ? hp : lp; } if (! std::isfinite (z[0] + z[1])) z[0] = z[1] = 0; }
    }
}
struct Compressor : Device
{
    double rate = 44100; float env = 0; Ear ear; // env: gain reduction in dB
    void prepare (double r) override { rate = ear.rate = r; reset(); }
    void reset() override { env = 0; ear.reset(); }
    void process (float* l, float* r, int n, const float* v, const Context& cx) override
    {
        float a[kChunk], b[kChunk]; ear.hear (l, r, n, v, cx, a, b);
        const float th = -50 + 50 * v[0], slope = 1 - 1 / (1 + 19 * v[1] * v[1]);
        const float at = 1 - std::exp ((float) (-1 / (0.0001 * std::pow (1000.0, (double) v[2]) * rate))), re = 1 - std::exp ((float) (-1 / (0.01 * std::pow (100.0, (double) v[3]) * rate)));
        const float knee = 6;
        for (int i = 0; i < n; ++i)
        {
            const float over = 20 * std::log10 (std::max ({ std::abs (a[i]), std::abs (b[i]), 1.0e-6f })) - th;
            const float want = over <= -knee / 2 ? 0 : over >= knee / 2 ? over * slope : slope * (over + knee / 2) * (over + knee / 2) / (2 * knee);
            env += (want > env ? at : re) * (want - env);
            const float g = std::pow (10.0f, (24 * v[4] - env) / 20);
            l[i] *= g; r[i] *= g;
        }
        cut = std::pow (10.0f, -env / 20); if (cx.listen) { std::copy (a, a + n, l); std::copy (b, b + n, r); }
    }
};

struct Chop : Device
{
    double rate = 44100, phase = 0; float gate = 1;
    void prepare (double r) override { rate = r; reset(); }
    void reset() override { phase = 0; gate = 1; }
    void process (float* l, float* r, int n, const float* v, const Context& cx) override
    {
        const double cycle = lineRate (v[0]); if (cx.line >= 0) phase = std::fmod (cx.line / cycle, 1.0); // locked to the lane
        const float slew = 1 - std::exp ((float) (-1 / (0.0008 * rate)));
        const double open = juce::jlimit (0.03, 0.97, (double) v[3]);
        for (int i = 0; i < n; ++i)
        {
            const double p = phase < open ? 0.5 * phase / open : 0.5 + 0.5 * (phase - open) / (1 - open);
            const float s = 0.5f + 0.5f * (float) std::sin (2 * pi * p), q = p < 0.5 ? 1.0f : 0.0f;
            gate += slew * (1 - v[1] * (1 - (s + v[2] * (q - s))) - gate);
            l[i] *= gate; r[i] *= gate;
            phase += cx.linesPerSample / cycle; phase -= std::floor (phase);
        }
    }
};

struct Chorus : Device
{
    double rate = 44100, phase = 0; juce::AudioBuffer<float> line; int write = 0;
    void prepare (double r) override { rate = r; line.setSize (2, (int) (r * 0.06) + 8); reset(); }
    void reset() override { line.clear(); write = 0; phase = 0; }
    void process (float* l, float* r, int n, const float* v, const Context&) override
    {
        const int size = line.getNumSamples(); const double base = (0.5 + 19.5 * v[2]) * 0.001 * rate, depth = v[1] * std::min (base * 0.9, 0.008 * rate), inc = rateHz (v[0]) / rate;
        float* ch[2] = { l, r };
        for (int i = 0; i < n; ++i)
        {
            for (int c = 0; c < 2; ++c)
            {
                double at = write - (base + depth * std::sin (2 * pi * (phase + 0.25 * c))); if (at < 0) at += size;
                float* d = line.getWritePointer (c); const int a = (int) at % size, b = (a + 1) % size; const float w = (float) (at - std::floor (at)), y = d[a] + w * (d[b] - d[a]);
                d[write] = soft (ch[c][i] + 0.93f * v[3] * y); ch[c][i] = y;
            }
            write = (write + 1) % size; phase += inc; if (phase >= 1) phase -= 1;
        }
    }
};

struct Phaser : Device
{
    double rate = 44100, phase = 0; float z[2][6] {}, fb[2] {};
    void prepare (double r) override { rate = r; reset(); }
    void reset() override { for (auto& c : z) for (auto& x : c) x = 0; fb[0] = fb[1] = 0; phase = 0; }
    void process (float* l, float* r, int n, const float* v, const Context&) override
    {
        phase = std::fmod (phase + rateHz (v[0]) * n / rate, 1.0);
        float* ch[2] = { l, r };
        for (int c = 0; c < 2; ++c)
        {
            const double f = 700 * std::pow (2.0, 2.2 * v[1] * std::sin (2 * pi * (phase + 0.2 * c))), t = std::tan (pi * std::min (f, rate * 0.4) / rate);
            const float a = (float) ((t - 1) / (t + 1));
            for (int i = 0; i < n; ++i)
            {
                float x = soft (ch[c][i] + 0.9f * v[2] * fb[c]);
                for (auto& s : z[c]) { const float y = a * x + s; s = x - a * y; x = y; }
                fb[c] = x; ch[c][i] = x;
            }
        }
    }
};

struct Delay : Device
{
    double rate = 44100, time = 0; int write = 0, quiet = 0; float damp[2] {}; juce::AudioBuffer<float> line;
    void prepare (double r) override { rate = r; line.setSize (2, (int) (r * 4) + 8); reset(); }
    void reset() override { line.clear(); time = 0; write = 0; quiet = line.getNumSamples(); damp[0] = damp[1] = 0; }
    void process (float* l, float* r, int n, const float* v, const Context& cx) override
    {
        const int size = line.getNumSamples();
        if (cx.sendTo <= 0 && cx.sendFrom <= 0 && quiet >= size) { time = 0; for (int i = 0; i < n; ++i) { l[i] *= v[4]; r[i] *= v[4]; } return; }
        double want = delayLines (v[0]) / std::max (1.0e-9, cx.linesPerSample);
        while (want > size - 4) want *= 0.5; // too long for the memory: drop to a division that fits
        want = std::max (want, 32.0); if (time <= 0) time = want;
        const double glide = 1.0 - std::exp (-1.0 / (0.05 * rate)); // tape-like slide between times
        const float fb = v[1] * 0.95f, lp = 0.1f + 0.9f * v[2], pp = v[3];
        float peak = 0;
        for (int i = 0; i < n; ++i)
        {
            const float send = cx.sendFrom + (cx.sendTo - cx.sendFrom) * (float) (i + 1) / (float) n;
            time += std::abs (want - time) < 0.01 ? want - time : (want - time) * glide;
            double at = write - time; if (at < 0) at += size;
            const int a = (int) at, b = a + 1 < size ? a + 1 : 0; const float f = (float) (at - a);
            float *dl = line.getWritePointer (0), *dr = line.getWritePointer (1);
            const float el = dl[a] + f * (dl[b] - dl[a]), er = dr[a] + f * (dr[b] - dr[a]);
            damp[0] += lp * (el - damp[0]); damp[1] += lp * (er - damp[1]);
            const float inL = l[i] * send, inR = r[i] * send, mono = 0.5f * (inL + inR);
            dl[write] = soft (inL + pp * (mono - inL) + fb * (damp[0] + pp * (damp[1] - damp[0]))); // ping-pong: in on the left, crossing over each time
            dr[write] = soft (inR * (1 - pp) + fb * (damp[1] + pp * (damp[0] - damp[1])));
            peak = std::max ({ peak, std::abs (dl[write]), std::abs (dr[write]) });
            l[i] = l[i] * v[4] + el; r[i] = r[i] * v[4] + er;
            if (++write >= size) write = 0;
        }
        if (peak > 1.0e-5f) quiet = 0;
        else if (quiet < size && (quiet += n) >= size) { line.clear(); damp[0] = damp[1] = 0; }
    }
};

struct Reverb : Device
{
    juce::Reverb verb; double rate = 44100; float size = -1, dmp = -1; int quiet = 0, write = 0; juce::AudioBuffer<float> pre;
    void set (float s, float d)
    {
        size = s; dmp = d; juce::Reverb::Parameters q; q.roomSize = 0.2f + 0.78f * s; q.damping = d; q.wetLevel = 0.45f; q.dryLevel = 0; q.width = 1; verb.setParameters (q);
    }
    void prepare (double r) override { rate = r; set (0.5f, 0.45f); verb.setSampleRate (r); pre.setSize (2, (int) (r * 0.16) + 8); reset(); } // set first: the rate call then skips the fade-in
    void reset() override { verb.reset(); pre.clear(); quiet = (int) rate; }
    void process (float* l, float* r, int n, const float* v, const Context& cx) override
    {
        const bool idle = cx.sendTo <= 0 && cx.sendFrom <= 0 && quiet >= (int) rate;
        if (! idle)
        {
            if (std::abs (v[0] - size) > 0.002f || std::abs (v[1] - dmp) > 0.002f) set (v[0], v[1]);
            float wl[kChunk], wr[kChunk], peak = 0; const int len = pre.getNumSamples(), back = (int) (v[2] * 0.15 * rate);
            for (int i = 0; i < n; ++i)
            {
                const float send = cx.sendFrom + (cx.sendTo - cx.sendFrom) * (float) (i + 1) / (float) n; const int a = (write - back + len) % len;
                pre.setSample (0, write, l[i] * send); pre.setSample (1, write, r[i] * send);
                wl[i] = pre.getSample (0, a); wr[i] = pre.getSample (1, a); write = (write + 1) % len;
            }
            verb.processStereo (wl, wr, n);
            for (int i = 0; i < n; ++i) { l[i] = l[i] * v[3] + wl[i]; r[i] = r[i] * v[3] + wr[i]; peak = std::max ({ peak, std::abs (wl[i]), std::abs (wr[i]) }); }
            if (peak > 1.0e-5f) quiet = 0;
            else if (quiet < (int) rate && (quiet += n) >= (int) rate) reset();
        }
        else for (int i = 0; i < n; ++i) { l[i] *= v[3]; r[i] *= v[3]; }
    }
};

// ---------------------------------------------------------------- cabinet
static void fft (CabIR::Spectrum& x, bool inverse)
{
    constexpr int N = CabIR::N;
    static const auto tw = [] { std::array<std::complex<float>, N / 2> t; for (int i = 0; i < N / 2; ++i) t[(size_t) i] = std::polar (1.0f, (float) (-2 * pi * i / N)); return t; }();
    for (int i = 1, j = 0; i < N; ++i) { int bit = N >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap (x[(size_t) i], x[(size_t) j]); }
    for (int len = 2; len <= N; len <<= 1)
        for (int i = 0; i < N; i += len)
            for (int k = 0; k < len / 2; ++k)
            {
                const auto t = tw[(size_t) (k * (N / len))], w = inverse ? std::conj (t) : t, b = x[(size_t) (i + k + len / 2)];
                const std::complex<float> u = x[(size_t) (i + k)], q { b.real() * w.real() - b.imag() * w.imag(), b.real() * w.imag() + b.imag() * w.real() };
                x[(size_t) (i + k)] = u + q; x[(size_t) (i + k + len / 2)] = u - q;
            }
    if (inverse) for (auto& v : x) v /= (float) N;
}

std::shared_ptr<const CabIR> CabIR::make (const SampleData& s, double rate)
{
    auto ir = std::make_shared<CabIR>();
    const double ratio = s.rate / rate; const int len = juce::jlimit (1, (int) (rate * 0.2), (int) (s.length() / ratio)); // 200 ms is plenty for a speaker
    std::array<std::vector<float>, 2> h; double energy = 0;
    for (int c = 0; c < 2; ++c)
    {
        h[(size_t) c].resize ((size_t) len);
        const float* d = s.audio.getReadPointer (std::min (c, s.audio.getNumChannels() - 1));
        for (int i = 0; i < len; ++i)
        {
            const double at = i * ratio; const int a = (int) at; const float f = (float) (at - a), y = d[a] + f * ((a + 1 < s.length() ? d[a + 1] : 0) - d[a]);
            const float fade = len > 256 && i > len * 9 / 10 ? (float) (len - i) / (float) (len - len * 9 / 10) : 1.0f;
            h[(size_t) c][(size_t) i] = y * fade; energy += 0.5 * y * y;
        }
    }
    const float norm = energy > 1.0e-12 ? (float) (1 / std::sqrt (energy)) : 0.0f; // files come at any level; bring them to the same one
    for (int c = 0; c < 2; ++c)
    {
        auto& x = h[(size_t) c]; for (auto& y : x) y *= norm;
        for (int i = 0; i < std::min (B, len); ++i) ir->head[(size_t) c][(size_t) i] = x[(size_t) i];
        for (int p = B; p < len; p += B)
        {
            Spectrum sp {}; for (int i = 0; i < B && p + i < len; ++i) sp[(size_t) i] = x[(size_t) (p + i)];
            fft (sp, false); ir->parts[(size_t) c].push_back (sp);
        }
    }
    return ir;
}

struct Cab : Device
{
    struct Model { double hp, hpQ, lowF, lowDb, dipF, dipDb, presF, presDb, lp; };
    static const Model& model (int i)
    {
        static const Model m[] = { { 90, 0.9, 135, 3, 450, -4, 2600, 6, 4900 }, { 80, 0.9, 110, 3, 520, -5, 2900, 5, 5300 }, { 72, 1.2, 115, 5, 400, -5, 3000, 7, 4700 }, { 45, 0.9, 80, 4, 600, -3, 1800, 3, 3800 }, { 380, 0.9, 900, 2, 300, -3, 1700, 8, 3200 } };
        return m[(size_t) juce::jlimit (0, 4, i)];
    }
    static constexpr int maxParts = 640; // 200 ms at 192 kHz
    double rate = 44100; std::array<Biquad, 7> q; Biquad lowCut, highCut; float seen[5] { -1 };
    juce::AudioBuffer<float> room, hist; int write = 0, at = 0, newest = 0; float reflect = 0, reflectTime = 0;
    std::array<std::vector<CabIR::Spectrum>, 2> spectra; std::array<std::array<float, CabIR::B>, 2> tail {}, prev {}; const CabIR* loaded = nullptr;

    void prepare (double r) override
    {
        rate = r; room.setSize (2, (int) (r * 0.02) + 8); hist.setSize (2, CabIR::B * 2); for (auto& s : spectra) s.resize (maxParts); seen[0] = -1; reset();
    }
    void reset() override
    {
        for (auto& b : q) b.clear(); lowCut.clear(); highCut.clear(); room.clear(); hist.clear(); write = at = newest = 0; loaded = nullptr;
        for (auto& s : spectra) for (auto& x : s) x.fill ({}); for (auto& t : tail) t.fill (0); for (auto& t : prev) t.fill (0);
    }
    void convolve (float* l, float* r, int n, const CabIR& ir)
    {
        constexpr int B = CabIR::B;
        if (loaded != &ir) { reset(); loaded = &ir; }
        float* ch[2] = { l, r }; int i = 0;
        while (i < n)
        {
            const int m = std::min (n - i, B - at);
            for (int c = 0; c < 2; ++c)
            {
                float* h = hist.getWritePointer (c); // [previous block | current block]
                const auto& taps = ir.head[(size_t) c];
                for (int j = 0; j < m; ++j)
                {
                    h[B + at + j] = ch[c][i + j]; float y = tail[(size_t) c][(size_t) (at + j)];
                    const float* x = h + B + at + j; for (int k = 0; k < B; ++k) y += taps[(size_t) k] * x[-k];
                    ch[c][i + j] = y;
                }
            }
            i += m; at += m;
            if (at == B)
            {
                at = 0; newest = (newest + 1) % maxParts;
                for (int c = 0; c < 2; ++c)
                {
                    float* h = hist.getWritePointer (c); auto& sp = spectra[(size_t) c][(size_t) newest];
                    for (int k = 0; k < CabIR::N; ++k) sp[(size_t) k] = h[k]; // overlap-save: the last two blocks
                    fft (sp, false);
                    CabIR::Spectrum sum {}; const auto& parts = ir.parts[(size_t) c];
                    for (size_t p = 0; p < parts.size() && p < (size_t) maxParts; ++p)
                    {
                        const auto& a = spectra[(size_t) c][(size_t) ((newest - (int) p + maxParts) % maxParts)]; const auto& b = parts[p];
                        for (size_t k = 0; k <= CabIR::N / 2; ++k) sum[k] += std::complex<float> (a[k].real() * b[k].real() - a[k].imag() * b[k].imag(), a[k].real() * b[k].imag() + a[k].imag() * b[k].real());
                    }
                    for (size_t k = 1; k < CabIR::N / 2; ++k) sum[CabIR::N - k] = std::conj (sum[k]);
                    fft (sum, true);
                    for (int k = 0; k < B; ++k) { tail[(size_t) c][(size_t) k] = sum[(size_t) (k + B)].real(); h[k] = h[B + k]; }
                }
            }
        }
    }
    void process (float* l, float* r, int n, const float* v, const Context& cx) override
    {
        const int k = stepOf (v[0], 6);
        if (! std::equal (v, v + 5, seen))
        {
            std::copy (v, v + 5, seen); const auto& m = model (k); const double edge = v[1], far = v[2];
            q[0].highpass (m.hp, m.hpQ, rate); q[1].peak (m.lowF, m.lowDb * (1.6 - 1.4 * far), 1.0, rate);     // close mics boom
            q[2].peak (m.dipF, m.dipDb, 0.8, rate); q[3].peak (m.presF, m.presDb * (1.1 - 1.3 * edge), 1.0, rate); // the edge loses bite
            q[4].peak (m.presF * 1.9, -5 - 3 * edge, 2.0, rate); q[5].lowpass (m.lp * (1.1 - 0.45 * edge), 0.8, rate); q[6].lowpass (m.lp * (1.15 - 0.45 * edge), 0.6, rate);
            lowCut.highpass (lowCutHz (v[3]), 0.707, rate); highCut.lowpass (highCutHz (v[4]), 0.707, rate);
        }
        const float out = gainOf (v[5]);
        if (k == 5) { if (cx.ir != nullptr) convolve (l, r, n, *cx.ir); }
        else
        {
            const int size = room.getNumSamples(); const float amt = 0.45f * v[2], t = (float) ((0.0007 + 0.0065 * v[2]) * rate);
            if (reflectTime <= 0) reflectTime = t;
            float* side[2] = { l, r };
            for (int i = 0; i < n; ++i)
            {
                reflectTime += 0.0005f * (t - reflectTime);
                for (int c = 0; c < 2; ++c)
                {
                    float y = side[c][i] * 0.7f; for (auto& b : q) y = b.run (c, y);
                    float* d = room.getWritePointer (c); d[write] = y;
                    double a = write - reflectTime * (1.0 + 0.13 * c); if (a < 0) a += size; const int p = (int) a; const float f = (float) (a - p); // floor reflection, a little different per side
                    side[c][i] = y + amt * (d[p % size] + f * (d[(p + 1) % size] - d[p % size]));
                }
                write = (write + 1) % size;
            }
        }
        float* ch[2] = { l, r };
        for (int c = 0; c < 2; ++c)
        {
            if (v[3] > 0) for (int i = 0; i < n; ++i) ch[c][i] = lowCut.run (c, ch[c][i]);
            if (v[4] < 1) for (int i = 0; i < n; ++i) ch[c][i] = highCut.run (c, ch[c][i]);
            for (int i = 0; i < n; ++i) ch[c][i] *= out;
        }
    }
};

// ---------------------------------------------------------------- space
void Space::prepare (double r)
{
    rate = r; diffuse[0].assign ((size_t) (r * 0.0051) + 1, 0.0f); diffuse[1].assign ((size_t) (r * 0.0127) + 1, 0.0f); for (auto& x : rear) x.assign ((size_t) (r * 0.013) + 1, 0.0f); reset();
}
void Space::reset() { for (auto& d : diffuse) std::fill (d.begin(), d.end(), 0.0f); for (auto& d : rear) std::fill (d.begin(), d.end(), 0.0f); at[0] = at[1] = back = 0; low = shelf[0] = shelf[1] = 0; for (auto& a : z) for (auto& b : a) for (auto& c : b) c = 0; awake = false; }
void Space::process (float* l, float* r, float* rl, float* rr, int n, float widthKnob, float surroundKnob)
{
    const float w1 = widthKnob * 2, f1 = std::cos (surroundKnob * (float) pi / 2), b1 = surroundKnob <= 0 ? 0.0f : std::sin (surroundKnob * (float) pi / 2);
    if (width < 0) { width = w1; front = f1; behind = b1; }
    const float w0 = width, f0 = front, b0 = behind; width = w1; front = f1; behind = b1;

    if (std::abs (w0 - 1) > 1.0e-4f || std::abs (w1 - 1) > 1.0e-4f)
        for (int i = 0; i < n; ++i)
        {
            // Past 100%, a mono sound has no width to stretch, so some is made from a smeared copy.
            // It goes in with opposite signs left and right, so it vanishes again in mono. Bass stays centred.
            const float w = w0 + (w1 - w0) * (float) (i + 1) / (float) n, m = 0.5f * (l[i] + r[i]); float s = 0.5f * (l[i] - r[i]) * w;
            low += (float) (2 * pi * 180 / rate) * (m - low); float x = m - low;
            for (int k = 0; k < 2; ++k) { auto& d = diffuse[(size_t) k]; auto& p = at[k]; const float y = d[(size_t) p] - 0.6f * x; d[(size_t) p] = x + 0.6f * y; x = y; if (++p >= (int) d.size()) p = 0; }
            if (w > 1) s += (w - 1) * 0.7f * x;
            l[i] = m + s; r[i] = m - s;
        }

    if (b0 <= 0 && b1 <= 0) { if (awake) { const auto keep = width; reset(); width = keep; } return; }
    awake = true;
    // On two speakers the rear pair is made to sit behind you: a little late, duller, and a
    // quarter turn out of phase left to right, which the ear cannot place in front.
    static const double turn[2][4] = { { 0.6923878, 0.9360654322959, 0.9882295226860, 0.9987488452737 }, { 0.4021921162426, 0.8561710882420, 0.9722909545651, 0.9952884791278 } };
    const float dull = 1 - std::exp ((float) (-2 * pi * 3500 / rate)); float* ch[2] = { l, r }; float* out[2] = { rl, rr };
    for (int i = 0; i < n; ++i)
    {
        const float u = (float) (i + 1) / (float) n, f = f0 + (f1 - f0) * u, b = b0 + (b1 - b0) * u;
        for (int c = 0; c < 2; ++c)
        {
            const float x = ch[c][i];
            if (out[0] != nullptr) { out[c][i] = x * b; ch[c][i] = x * f; continue; }
            auto& d = rear[c]; const float late = d[(size_t) back]; d[(size_t) back] = x * b;
            shelf[c] += dull * (late - shelf[c]); double y = shelf[c] + 0.4 * (late - shelf[c]);
            for (int k = 0; k < 4; ++k) { auto& s = z[c][k]; const double q = turn[c][k] * turn[c][k] * (y + s[3]) - s[1]; s[1] = s[0]; s[0] = y; s[3] = s[2]; s[2] = q; y = q; }
            ch[c][i] = x * f + (float) y;
        }
        if (++back >= (int) rear[0].size()) back = 0;
    }
}

// The same pan, width and surround as a lane's own strip, anywhere in a chain.
struct Stereo : Device
{
    Space space; float gl = -1, gr = 1; void prepare (double r) override { space.prepare (r); reset(); } void reset() override { space.reset(); space.width = -1; gl = -1; }
    void process (float* l, float* r, int n, const float* v, const Context& cx) override
    {
        float a[kChunk], b[kChunk]; const bool real = cx.rear[0] != nullptr; space.process (l, r, real ? a : nullptr, real ? b : nullptr, n, v[1], v[2]);
        const float tl = std::min (1.0f, 2.0f * (1.0f - v[0])), tr = std::min (1.0f, 2.0f * v[0]); if (gl < 0) { gl = tl; gr = tr; } const float dl = (tl - gl) / (float) n, dr = (tr - gr) / (float) n;
        for (int i = 0; i < n; ++i) { gl += dl; gr += dr; l[i] *= gl; r[i] *= gr; if (real && space.awake) { cx.rear[0][i] += a[i] * gl * cx.sendTo; cx.rear[1][i] += b[i] * gr * cx.sendTo; } }
        if (real && space.awake && cx.rearUsed != nullptr) *cx.rearUsed = true; gl = tl; gr = tr;
    }
};

// ---------------------------------------------------------------- shared handling
std::shared_ptr<Device> makeDevice (int type, double rate)
{
    std::shared_ptr<Device> d;
    switch (type)
    {
        case fxDrive: d = std::make_shared<Drive>(); break;       case fxCrush: d = std::make_shared<Crush>(); break;
        case fxFilter: d = std::make_shared<Filter>(); break;     case fxEq: d = std::make_shared<Eq>(); break;     case fxEq10: d = std::make_shared<Eq10>(); break;
        case fxComp: d = std::make_shared<Compressor>(); break;   case fxChop: d = std::make_shared<Chop>(); break;
        case fxChorus: d = std::make_shared<Chorus>(); break;     case fxPhaser: d = std::make_shared<Phaser>(); break;
        case fxDelay: d = std::make_shared<Delay>(); break;       case fxReverb: d = std::make_shared<Reverb>(); break;
        case fxCab: d = std::make_shared<Cab>(); break;           case fxStereo: d = std::make_shared<Stereo>(); break;     case fxTune: d = makeTune(); break;
        case fxLimit: d = makeLimiter(); break;                  case fxMax: d = makeMaximizer(); break;
        case fxLooper: d = std::make_shared<Looper>(); break;
        default: if (type >= fxAmp && type < fxLooper) { d = makeFaust (type); break; } return nullptr; // Send and Return are handled by the engine
    }
    d->type = type; d->prepare (rate);
    return d;
}

void runDevice (Device& d, bool on, const float* values, float* l, float* r, int n, double rate, Context cx)
{
    const auto& sp = fxSpec (d.type); const float mixTo = values[kMix], onTo = on ? 1.0f : 0.0f;
    if (d.fresh) { std::copy (values, values + kFxKnobs, d.smooth); d.mix = mixTo; d.on = onTo; d.fresh = false; } // no fade-in, so an opening hit is not missed
    if (onTo <= 0 && d.on <= 0) { if (! d.asleep) { d.reset(); d.asleep = true; } d.mix = mixTo; return; }
    d.asleep = false;
    // Silence costs nothing: once nothing goes in and the tail is over, the effect rests until something comes. Not those that can make sound by themselves.
    const bool rests = d.type != fxPlugin && d.type != fxLooper && ! hasEar (d.type); auto hush = [&] { const auto a = juce::FloatVectorOperations::findMinAndMax (l, n), b = juce::FloatVectorOperations::findMinAndMax (r, n); return std::max ({ -a.getStart(), a.getEnd(), -b.getStart(), b.getEnd() }) < 1.0e-6f; };
    const bool nothing = rests && hush(); if (! nothing) d.still = 0; else if (d.still > (d.type == fxDelay || d.type == fxReverb || d.type >= fxAmp ? 5.0 : 1.0)) { std::copy (values, values + kFxKnobs, d.smooth); d.mix = mixTo; d.on = onTo; return; }
    const float c = 1 - std::exp ((float) (-n / (0.006 * rate)));
    for (size_t k = 0; k < sp.knobs.size(); ++k)
        d.smooth[k] = sp.knobs[k].steps > 0 || std::abs (values[k] - d.smooth[k]) < 1.0e-4f ? values[k] : d.smooth[k] + c * (values[k] - d.smooth[k]);

    const float mixFrom = d.mix; d.mix = mixTo;
    float hl[kChunk], hr[kChunk]; float dl[kChunk], dr[kChunk]; std::copy (l, l + n, dl); std::copy (r, r + n, dr);
    cx.sendFrom = mixFrom; cx.sendTo = mixTo; if (! hasEar (d.type)) cx.listen = false;
    if (sp.send || d.type == fxPlugin || d.late() > 0) d.process (l, r, n, d.smooth, cx); // a plug-in mixes for itself, because its dry sound has to wait for it
    else
    {
        d.process (l, r, n, d.smooth, cx); if (cx.listen) { std::copy (l, l + n, hl); std::copy (r, r + n, hr); } // kept running at zero mix, so bringing it in never clicks
        if (mixFrom < 1 || mixTo < 1)
            for (int i = 0; i < n; ++i) { const float m = mixFrom + (mixTo - mixFrom) * (float) (i + 1) / (float) n; l[i] = dl[i] + m * (l[i] - dl[i]); r[i] = dr[i] + m * (r[i] - dr[i]); }
    }
    if (d.on < 1 || onTo < 1)
        for (int i = 0; i < n; ++i) { const float m = d.on + (onTo - d.on) * (float) (i + 1) / (float) n; l[i] = dl[i] + m * (l[i] - dl[i]); r[i] = dr[i] + m * (r[i] - dr[i]); }
    d.on = onTo; if (nothing) d.still = hush() ? d.still + n / rate : 0; if (cx.listen) { std::copy (hl, hl + n, l); std::copy (hr, hr + n, r); }
}
} // namespace tl
