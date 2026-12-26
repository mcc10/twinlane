#pragma once
#include "Synth.h"

// The synth patch as text, for the input boxes and the Text view.
//
//   osc1: shape saw, octave 0, width 50%      a module and its knobs
//   osc1.pitch = lfo 2% + env2 10%            what feeds one of its inputs
//
// Anything after # is ignored. A module that is not mentioned is removed; a new name makes one.
namespace tl
{
juce::String moduleName (const SynthPatch&, int id);                     // osc1, or just filter when there is one
juce::String portSlug (const juce::String& name);
juce::String sourcesText (const SynthPatch&, int to, int in);            // "env2 28% + lfo"
bool setSources (SynthPatch&, int to, int in, const juce::String&, juce::String& error);
juce::String patchText (const SynthPatch&);
bool patchFromText (const SynthPatch& before, const juce::String&, SynthPatch& result, juce::String& error, juce::String* beyond = nullptr); // error names the line; beyond: a value past the end of its range, which plays at the end
juce::String rangeText (const KnobSpec&);                                 // "0% to 100%", or "sine, triangle, saw"
juce::String settingInfo (const juce::String& text, int caret);           // what the setting at the caret can be; empty between lines
bool knobFromText (const KnobSpec&, const juce::String&, float now, float& value);
} // namespace tl
