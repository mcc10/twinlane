#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <cmath>
#include <vector>

// A moving shape that turns controls. The shape is one cycle, drawn either as a row of steps (a trance gate)
// or as a line through points, and always runs from 0 to 1. Each control it drives says what 0 and 1 mean for it.
namespace tl
{
constexpr int kLfos = 16;
constexpr int kLfoKey = 940; enum { lfoOn, lfoSpeed, lfoAmount, kLfoParts }; inline int lfoKey (int lfo, int part) { return kLfoKey + lfo * kLfoParts + part; } inline bool isLfoKey (int key) { return key >= kLfoKey && key < kLfoKey + kLfos * kLfoParts; } // an LFO's own controls, for lanes and for other LFOs
inline float lfoTimes (float v) { return std::pow (2.0f, (v - 0.5f) * 6); } // speed: from an eighth to eight times as fast, 0.5 is as set
constexpr int kMasterVolKey = 900, kMasterCodeKey = 901, kGroupVolKey = 910, kReturnVolKey = 920; // faders that belong to no lane, as control numbers
inline bool isBusKey (int key) { return key >= 900 && key < 1000; }

struct LfoPoint { float x = 0, y = 0, bend = 0; bool operator== (const LfoPoint&) const = default; }; // bend: how the line to the next point curves, -1 to 1
struct LfoTarget { int track = 0, key = 0; float from = 0, to = 1; bool on = true; };                 // from, to: the control's value when the shape is at 0 and at 1

struct LfoShape
{
    bool steps = true; juce::String name;
    std::vector<float> step { 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0 };
    float gate = 1, fall = 0, swing = 0;      // steps: how much of each is open, how far it dies away meanwhile, how late every second one is
    std::vector<LfoPoint> point { { 0, 0 }, { 0.5f, 1 }, { 1, 0 } };

    float at (double phase) const             // phase from 0 to 1
    {
        const double x = juce::jlimit (0.0, 1.0, phase);
        if (steps)
        {
            const int n = (int) step.size(); if (n == 0) return 0; const double s = std::min (x * n, n - 1.0e-9); int i = (int) s; double f = s - i;
            if (swing > 0 && (i | 1) < n) // each pair shares its time unevenly
            {
                const double pair = (i & 1) + f, first = 1 + swing * 0.66; i &= ~1;
                if (pair < first) f = pair / first; else { ++i; f = (pair - first) / (2 - first); }
            }
            return f < gate || gate >= 0.999f ? step[(size_t) i] * (float) (1 - fall * std::min (1.0, f / std::max (0.01f, gate))) : 0.0f;
        }
        if (point.empty()) return 0; if (x <= point.front().x) return point.front().y;
        for (size_t i = 1; i < point.size(); ++i)
            if (x < point[i].x)
            {
                const auto& a = point[i - 1]; const auto& b = point[i]; const float w = b.x - a.x; if (w <= 0) continue; const float f = ((float) x - a.x) / w;
                return a.y + (b.y - a.y) * bent (f, a.bend);
            }
        return point.back().y;
    }
    static float bent (float f, float bend) { return std::abs (bend) < 0.01f ? f : (std::exp (bend * 6 * f) - 1) / (std::exp (bend * 6) - 1); }
};

enum LfoRestart { lfoRunsOn, lfoPattern, lfoNote };
struct Lfo
{
    juce::String name; bool on = true; LfoShape shape;
    double length = 16; float hz = 1; bool free = false;      // one cycle: in steps of its clock, or a speed of its own
    int clock = -1, restart = lfoPattern; bool once = false;  // clock: a track, or -1 for the master
    float smooth = 0.1f, phase = 0;                           // smooth: 0 to 1, see smoothMs
    float speed = 0.5f, amount = 1;                           // see lfoTimes; amount: how far it takes its controls from where they are set
    std::vector<LfoTarget> to;
    float smoothMs() const { return smooth < 0.005f ? 0.0f : 0.5f * std::pow (400.0f, smooth); }  // half a millisecond to a fifth of a second
};
const std::vector<std::pair<juce::String, std::vector<LfoShape>>>& lfoPresets();
juce::String lfoShapeText (const LfoShape&); bool readLfoShape (const juce::String&, LfoShape&); // how a shape is saved
} // namespace tl
