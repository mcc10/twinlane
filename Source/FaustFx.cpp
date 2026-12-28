// The effects written in Faust and turned into C++ (see Faust/make.py), dressed as ordinary built-in effects.
#include "Effects.h"
#include <juce_dsp/juce_dsp.h>
#if defined(__GNUC__)
 #pragma GCC diagnostic ignored "-Wall"
 #pragma GCC diagnostic ignored "-Wextra"
 #pragma GCC diagnostic ignored "-Wconversion"
 #pragma GCC diagnostic ignored "-Wsign-conversion"
 #pragma GCC diagnostic ignored "-Wunused-parameter"
#endif
#ifdef _MSC_VER
 #pragma warning (disable: 4244 4305 4100 4458 4456 4457 4267 4189 4101)
#endif
#include "../Faust/generated.h"

namespace tl
{
using juce::String;
constexpr int kCount = (int) std::size (faust::effects), kMost = 7; // the eighth place is Mix's
static_assert (kFxTypes - fxAmp == kCount, "the list in Model.h and the effects in Faust/make.py must match");

static float valueOf (const faust::Knob& k, float v)
{
    v = juce::jlimit (0.0f, 1.0f, v);
    if (k.kind == 2) return k.lo + (float) stepOf (v, k.steps);
    return k.kind == 1 ? k.lo * std::pow (k.hi / k.lo, v) : k.lo + (k.hi - k.lo) * v;
}
static float placeOf (const faust::Knob& k) // where the slider stands for the start value
{
    if (k.kind == 2) return ((k.start - k.lo) + 0.5f) / (float) k.steps;
    return k.kind == 1 ? std::log (k.start / k.lo) / std::log (k.hi / k.lo) : (k.start - k.lo) / (k.hi - k.lo);
}
static String digits (float x, int n) { return n > 0 ? String (x, n) : String (juce::roundToInt (x)); } // JUCE writes them all when asked for none
static String say (const faust::Knob& k, float v)
{
    const float x = valueOf (k, v); const String u (k.unit);
    if (k.names != nullptr) return k.names[stepOf (v, k.steps)];
    if (u == "%") return String (juce::roundToInt (x * 100)) + "%";
    if (u == "st") { const int n = juce::roundToInt (x); return (n > 0 ? "+" : "") + String (n) + (std::abs (n) == 1 ? " semitone" : " semitones"); }
    if (u == "Hz3") { const float h = x * x * x * 1000; return digits (h, std::abs (h) < 10 ? 2 : std::abs (h) < 100 ? 1 : 0) + " Hz"; } // fine near the middle
    if (u == "Hz") return x >= 1000 ? String (x / 1000, 1) + " k" : digits (x, x < 10 ? 2 : 0) + " Hz";
    if (u == "dB" && std::string (k.id) == "shut" && x <= -79) return "Silent";
    if (u.isEmpty()) return "x" + String (x, 2);
    return digits (x, u == "dB" || x < 10 ? 1 : 0) + " " + u;
}
template <int E, int K> static String sayAs (float v) { if constexpr (E < kCount) if (K < faust::effects[E].knobs) return say (faust::effects[E].knob[K], v); return {}; }
using Say = String (*) (float);
template <int... I> static std::array<Say, sizeof...(I)> says (std::integer_sequence<int, I...>) { return { &sayAs<I / kMost, I % kMost>... }; }

FxSpec faustSpec (int type)
{
    static const auto texts = says (std::make_integer_sequence<int, kCount * kMost>()); const int e = type - fxAmp; const auto& f = faust::effects[e];
    FxSpec s { f.title, {}, f.send ? "Send" : "Mix", f.send ? 0.3f : 1.0f, f.send };
    for (int k = 0; k < f.knobs; ++k) s.knobs.push_back ({ f.knob[k].label, placeOf (f.knob[k]), texts[(size_t) (e * kMost + k)], f.knob[k].steps }); if (type == fxGate) { s.knobs.push_back ({ "Hears no lows", 0, earLowText }); s.knobs.push_back ({ "Hears no highs", 0, earHighText }); }
    return s;
}
const char* faustGroup (int type) { return faust::effects[type - fxAmp].group; }
const char* faustAbout (int type) { return faust::effects[type - fxAmp].about; }
int faustDry (int type) { if (type >= fxAmp && type < kFxTypes) { const auto& f = faust::effects[type - fxAmp]; for (int k = 0; k < f.knobs; ++k) if (std::strcmp (f.knob[k].id, "dry") == 0) return k; } return -1; }

// The noise gate with a side-chain: the same settings, opened by another sound.
struct EarGate
{
    Ear ear; double rate = 44100; float size = 0, gain = 0; int left = 0; void prepare (double r) { rate = ear.rate = r; reset(); } void reset() { ear.reset(); size = gain = 0; left = 0; }
    float process (const faust::Effect& f, float* l, float* r, int n, const float* v, const Context& cx)
    {
        float a[kChunk], b[kChunk]; ear.hear (l, r, n, v, cx, a, b); const float open = juce::Decibels::decibelsToGain (valueOf (f.knob[0], v[0])), shutDb = valueOf (f.knob[4], v[4]), shut = shutDb <= -79 ? 0.0f : juce::Decibels::decibelsToGain (shutDb);
        auto speed = [&] (float ms) { return 1 - (float) std::exp (-1 / (0.0003 * ms * rate)); }; const float up = speed (valueOf (f.knob[1], v[1])), down = speed (valueOf (f.knob[3], v[3])), fall = (float) std::exp (-1 / (0.012 * rate)); const int hold = (int) (0.001 * valueOf (f.knob[2], v[2]) * rate);
        for (int i = 0; i < n; ++i) { const float x = std::max (std::abs (a[i]), std::abs (b[i])); size = std::max (x, size * fall); if (size > open) left = hold + 1; else if (left > 0) --left; const float to = left > 0 ? 1.0f : 0.0f; gain += (to > gain ? up : down) * (to - gain); const float g = std::max (gain, shut); l[i] *= g; r[i] *= g; }
        if (cx.listen) { std::copy (a, a + n, l); std::copy (b, b + n, r); } return std::max (gain, shut);
    }
};
struct FaustDevice : Device
{
    explicit FaustDevice (int e) : f (faust::effects[e]) {} EarGate gate; bool byEar = false;
    const faust::Effect& f; std::unique_ptr<faust::dsp> code; float* zone[kMost] {}; float nothing = 0, last[kMost] {}; int quiet = 0, enough = 44100;
    std::unique_ptr<juce::dsp::Oversampling<float>> over; // for those that distort: run at 4 times the rate, so that what they add above hearing doesn't fold back down
    void prepare (double rate) override
    {
        const int type = fxAmp + (int) (&f - faust::effects), times = type != fxAmp && type != fxFuzz && type != fxTape ? 0 : rate > 100000 ? 0 : rate > 50000 ? 1 : 2;
        over.reset(); if (times > 0) { over = std::make_unique<juce::dsp::Oversampling<float>> (2, times, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true); over->initProcessing (kChunk); }
        gate.prepare (rate); code.reset (f.make ((int) rate << times)); enough = (int) rate * 2; quiet = enough; const char* ids[kMost] {}; for (int k = 0; k < f.knobs; ++k) { ids[k] = f.knob[k].id; zone[k] = &nothing; last[k] = -1; }
        faust::UI ui; ui.names = ids; ui.zones = zone; ui.n = f.knobs; code->buildUserInterface (&ui);
    }
    void reset() override { code->instanceClear(); if (over) over->reset(); quiet = enough; gate.reset(); }
    void process (float* l, float* r, int n, const float* v, const Context& cx) override
    {
        if (type == fxGate) { const bool now = cx.ear[0] != nullptr || cx.listen || v[kEarLow] > 0.001f || v[kEarHigh] > 0.001f; if (now) { byEar = true; cut = gate.process (f, l, r, n, v, cx); return; } if (std::exchange (byEar, false)) gate.reset(); cut = 1; }
        float il[kChunk], ir[kChunk], ol[kChunk], orr[kChunk], in = 0, peak = 0; const float dry = f.send ? v[f.knobs - 1] : 0;
        for (int i = 0; i < n; ++i) { const float s = f.send ? cx.sendFrom + (cx.sendTo - cx.sendFrom) * (float) (i + 1) / (float) n : 1.0f; il[i] = l[i] * s; ir[i] = r[i] * s; in = std::max ({ in, std::abs (il[i]), std::abs (ir[i]) }); }
        if (in > 1.0e-6f) quiet = 0;
        for (int k = 0; k < f.knobs; ++k) if (v[k] != last[k]) { last[k] = v[k]; *zone[k] = valueOf (f.knob[k], v[k]); }
        if (quiet >= enough) { for (int i = 0; i < n; ++i) { l[i] *= dry; r[i] *= dry; } return; } // nothing going in, and it has rung out
        float *a[] { il, ir }, *b[] { ol, orr };
        if (over) { juce::dsp::AudioBlock<float> ins (a, 2, (size_t) n), outs (b, 2, (size_t) n); auto up = over->processSamplesUp (ins); float *q[] { up.getChannelPointer (0), up.getChannelPointer (1) }; const int m = (int) up.getNumSamples(); float ul[kChunk * 4], ur[kChunk * 4], *u[] { ul, ur }; std::copy (q[0], q[0] + m, ul); std::copy (q[1], q[1] + m, ur); code->compute (m, u, q); over->processSamplesDown (outs); }
        else code->compute (n, a, b);
        for (int i = 0; i < n; ++i) { const float p = std::max (std::abs (ol[i]), std::abs (orr[i])); peak = p < 1.0e6f ? std::max (peak, p) : 1.0e9f; if (! (p < 1.0e6f)) break; } // written so that "not a number" counts too
        if (peak > 1.0e6f) { code->instanceClear(); if (over) over->reset(); for (int i = 0; i < n; ++i) ol[i] = orr[i] = 0; }
        for (int i = 0; i < n; ++i) { l[i] = l[i] * dry + ol[i]; r[i] = r[i] * dry + orr[i]; }
        if (peak > 1.0e-5f) quiet = 0; else if ((quiet += n) >= enough) reset();
    }
};
std::shared_ptr<Device> makeFaust (int type) { return std::make_shared<FaustDevice> (type - fxAmp); }
} // namespace tl
