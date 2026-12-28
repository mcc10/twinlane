#pragma once
#include "Effects.h"

// ---- Modular synth ----------------------------------------------------------
// A patch is a list of modules and cables (song data, in Model.h). makePlan() works
// out the order to run them in; a SynthVoice runs one note of it. Cables may form
// loops: the one that closes a loop hears the previous 32 samples.
//
// Signals: audio is about -1..1, modulation is in knob turns (1 = the knob's full
// range), except Pitch inputs, where 1 = four octaves.
//
// To add a module: add a type to ModType (at the end), describe it in modSpec(), and
// give it a case in SynthVoice::render().
namespace tl
{
struct ModSpec { const char* name; const char* hint; std::vector<KnobSpec> knobs; std::vector<const char*> ins, outs; };
const ModSpec& modSpec (int type);
SynthModule makeModule (int type, int id);

struct SynthPlan
{
    struct Wire { int mod = -1, port = 0; float amount = 0; };
    InstPtr inst;
    std::vector<int> order;                                  // indices into patch.modules
    std::array<std::array<std::array<Wire, 4>, 4>, kMaxModules> in; // by module id, input, and up to four cables
    std::array<int, kMaxModules> stringSlot {};
    float maxRelease = 0;                                    // seconds the patch may ring after the key is up
};
std::shared_ptr<const SynthPlan> makePlan (InstPtr);

using SynthKnobs = std::array<std::array<float, 6>, kMaxModules>; // by module id, automation already applied

struct SynthVoice
{
    bool active = false, gate = false, dying = false, standing = false; float played = 0; // standing: it is played by a guitar and stays until it is told to go; played: the pitch, in octaves from middle C
    int col = -1, note = 60, inst = -1; juce::int64 age = 0;
    float velocity = 1, heldBend = 1000, heldGain = 1, was = 1; // for the commands of the steps: see Engine::letGoOf. 1000: not let go

    void prepare (double rate);                              // claims memory
    void start (int inst, int col, int note, float velocity, float glideFrom, juce::int64 age, juce::uint32 seed);
    struct In { const float *l, *r; double linesPerSample, line; float bend; };
    void render (const SynthPlan&, const SynthKnobs&, const In&, float* l, float* r, int n);
    float pitchNow() const { return octave; } float locked (const SynthPlan& plan) const { float x = 0; int n = 0; for (auto& m : plan.inst->synth->modules) if (m.type == mPll) { x += st[(size_t) m.id].f[6]; ++n; } return n ? x / (float) n : 0; }

private:
    struct State { double p[5] {}; float f[10] {}; int i[2] {}; int type = -1; };
    std::array<State, kMaxModules> st;
    std::vector<float> outs;                                 // module, port, sample; kept between pieces for loops
    std::array<std::vector<float>, 2> strings;
    SynthKnobs smooth {};
    float octave = 0, fade = 1; double rate = 44100, held = 0, released = 0; int quiet = 0; bool fresh = true;
    juce::uint32 rng = 1; float dice = 0;
    float noise() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float) rng / 2147483648.0f - 1.0f; }
};

const juce::StringArray& synthPresetNames();
InstPtr makeSynth (int preset);
} // namespace tl
