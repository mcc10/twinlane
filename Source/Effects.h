#pragma once
#include "Model.h"

// ---- Effects ---------------------------------------------------------------
// A chain is a list of FxSlots (song data). For each slot the engine keeps one
// Device (sound memory), which survives edits because it is matched by slot id.
//
// To add an effect: add a type to FxType in Model.h (at the end), describe its knobs
// in fxSpec(), write a Device, and create it in makeDevice(). The rack, automation,
// saving and MIDI learn pick it up from there.
//
// process() runs on the audio thread in pieces of at most 32 samples and must not
// claim memory; do that in prepare().
namespace tl
{
constexpr int kChunk = 32;

struct KnobSpec { const char* name; float def; juce::String (*text) (float); int steps = 0; }; // steps > 0: a switch
struct FxSpec
{
    const char* name; std::vector<KnobSpec> knobs; const char* mixName; float mixDef;
    bool send = false;   // Mix feeds the effect, and turning it down lets the tail ring
};
const FxSpec& fxSpec (int type); juce::String earLowText (float), earHighText (float);
FxSpec faustSpec (int type); const char* faustGroup (int type); const char* faustAbout (int type); int faustDry (int type); // the ones from fxAmp on, in FaustFx.cpp. faustDry: which knob is Dry, or -1
double eqBandQ (float width);                               // what a band's width is as Q
double eq10Db (const float* v, double hz, double rate);   // the 10-band EQ's curve, for drawing
inline double eqHz (float v) { return 20.0 * std::pow (1000.0, (double) v); }
inline int stepOf (float v, int steps) { return juce::jlimit (0, steps - 1, (int) (v * (float) steps)); }
void readyStack (Song&, int track, int which); // whole chains: guitar rigs and the like
FxSlot makeFx (int type, int id, bool wetOnly = false); // wetOnly: no dry signal, for returns and parallel paths

// A speaker impulse response, prepared for one sample rate. Built on the message thread.
struct CabIR
{
    static constexpr int B = 64, N = 128;
    using Spectrum = std::array<std::complex<float>, N>;
    std::array<std::array<float, B>, 2> head {};   // first 64 taps, run directly so there is no latency
    std::array<std::vector<Spectrum>, 2> parts;    // the rest, 64 taps each, run by FFT
    static std::shared_ptr<const CabIR> make (const SampleData&, double rate);
};

struct Context
{
    double linesPerSample;      // speed of the clock this chain follows
    double line;                // position on it, or -1 when stopped
    float sendFrom, sendTo;     // the Mix knob at both ends of this piece (send effects only)
    const CabIR* ir;
    double bpm = 120, beat = 0; bool playing = false; float* rear[2] {}; bool* rearUsed = nullptr; const float* ear[2] {}; bool listen = false; double bar = 4; juce::int64 now = 0; struct LoopSync* sync = nullptr; /* bar: in beats; now: samples since the engine began; sync: the first looper */ /* ear: the side-chain, if it listens to something else; listen: let that be heard instead */ // rear: where sound for the back speakers is added, if there are any // the song's own clock, for plug-ins
};

// What a compressor or gate hears: the side-chain or its own sound, without the lows and highs it should not mind.
struct Ear
{
    double rate = 44100; float s[2][2][2] {}; void reset() { for (auto& a : s) for (auto& b : a) b[0] = b[1] = 0; } static float lowHz (float v) { return v <= 0.001f ? 0.0f : 20 * std::pow (100.0f, v); } static float highHz (float v) { return v <= 0.001f ? 0.0f : 20000 * std::pow (200.0f, -v); }
    void hear (const float* l, const float* r, int n, const float* v, const Context&, float* a, float* b);
};
struct Device
{
    virtual ~Device() = default;
    virtual void prepare (double rate) = 0;
    virtual void process (float* l, float* r, int n, const float* v, const Context&) = 0;
    virtual void reset() = 0;
    virtual int late() const { return 0; } // samples between a sound going in and coming out. Such an effect mixes for itself, because its dry sound has to wait too

    std::atomic<float> cut { 1 }; // how far it is turning down right now, for the meter
    int type = 0;
    float smooth[kFxKnobs] {}, mix = 0, on = 0; bool fresh = true, asleep = false; double still = 0; // used by runDevice. still: for how many seconds nothing went in and nothing came out
};
// Notes an autotuned voice may sing. shape: which of the twelve, from the key up.
struct TuneScale { const char* name; int shape; }; constexpr int kTuneScales = 10; const TuneScale& tuneScale (int);
std::shared_ptr<Device> makeFaust (int type); std::shared_ptr<Device> makeTune(); std::shared_ptr<Device> makeLimiter(); std::shared_ptr<Device> makeMaximizer();
std::shared_ptr<Device> makeDevice (int type, double rate);

// Handles on/off, mix and knob smoothing the same way for every effect.
void runDevice (Device&, bool on, const float* values, float* l, float* r, int n, double rate, Context);

// Stereo width and front-to-back placement, in every lane's own strip.
struct Space
{
    double rate = 44100; std::array<std::vector<float>, 2> diffuse; std::vector<float> rear[2]; int at[2] {}, back = 0;
    float low = 0, shelf[2] {}, width = -1, front = 1, behind = 0; double z[2][4][4] {}; bool awake = false;
    void prepare (double); void reset();
    // Leaves the front pair in l, r. The rear pair goes to rl, rr, or is folded into l, r when they are null.
    void process (float* l, float* r, float* rl, float* rr, int n, float widthKnob, float surroundKnob);
};

// The filter in every lane's own strip.
struct StripFilter
{
    double rate = 44100; float s1[2] {}, s2[2] {};
    void reset() { s1[0] = s1[1] = s2[0] = s2[1] = 0; }
    void process (float* l, float* r, int n, float cutoff, float reso);
};
} // namespace tl
