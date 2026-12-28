#pragma once
#include "Patch.h"

// The Patchbay: Matt's SuperCollider guitar synth as an instrument and an effect. Its modules are SynthDefs (SuperCollider/patchbay), compiled
// when Twinlane is made; this patches them together on a small SuperCollider server of its own, so SuperCollider itself is not needed.
// A patch is his text:   vco1.saw > mix.in1 0.7   for a cable, and   vcf1.cutoff = 900   for a knob.
namespace tl
{
struct BayKnob { juce::String name; float lo = 0, hi = 1, start = 0, step = 0, curve = 0; enum Warp { lin, exp, amp, bent } warp = lin; float value (float knob) const, knob (float value) const; };
struct BayModule { juce::String name, title; float hue = 0; juce::StringArray ins, outs; std::vector<BayKnob> knobs; };
const std::vector<BayModule>& bayModules(); int bayModule (const juce::String& name);
struct BayCable { int from = 0, out = 0, to = 0, in = 0; float amount = 1; bool same (const BayCable& o) const { return from == o.from && out == o.out && to == o.to && in == o.in; } };
struct BayPatch
{
    std::vector<BayCable> cables; std::vector<std::vector<float>> knobs; juce::String head; juce::StringArray wrong; // knobs: by module. head: the comments at the top. wrong: lines that say nothing it knows
    static BayPatch read (const juce::String& text); juce::String write() const;
};
juce::String bayText (int module, int knob, float value); // as the synth shows it
struct BayHeard { std::atomic<float> note { 0 }, gate { 0 }, sure { 0 }, level { 0 }, keys { 0 }, out { 0 }, in { 0 }; }; // what the tracker makes of the guitar, and how loud it is
struct BayCore : PatchCore { virtual bool take (const juce::String& text) = 0; /* another patch, without stopping. Message thread */ BayHeard heard; virtual int knobOf (int module, int knob) const = 0; /* among the knobs that can be automated, or -1 */ };
PatchLanguage bayLanguage();
} // namespace tl
