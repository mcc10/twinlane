#pragma once
#include "Model.h"
#include <map>
#include <set>

// A pattern as text, both ways. A channel begins with its number in square brackets; every line under it is a drum or a pitch with its steps, or a line of
// notes. A line may also be a rule (every, euclid, random) that is worked out into steps.
//
//   [1 Drums]
//   kick   x... x..x x... ..x.
//   hat    every 2 vel 60-100
//   [2 Bass]
//   notes  C2 - . C2 | Eb2 - - .
//
// What is on the grid and cannot be said in text, such as a late note, a slide or a pan, stays as it is as long as its step is not changed here.
namespace tl
{
struct TextError { int line = 0; juce::String what; };                    // counted from 0
juce::String patternText (const Song&, int pattern, int onlyTrack = -1);
// Puts the channels whose text is not the same as in 'before' into the pattern. A channel with a mistake in it is left alone. True: something was changed.
bool writePatternText (Song&, int pattern, const juce::String& text, const juce::String& before, int selectedInst, juce::uint32 dice, std::vector<TextError>&);
juce::StringArray drumWords (const Song&, int track, int selectedInst);   // the names that a drum channel knows
// Moves every note of a channel in this pattern: by semitones, or by steps of a scale. What is not in the scale keeps its distance from the step below it. False: a note would leave the range, and nothing was moved
bool movePitches (Song&, int pattern, int track, int steps, int root = 0, int scale = -1); const juce::StringArray& textScales(); // scale -1: semitones
int noteNamed (const juce::String&);                                      // C4, F#2, Eb3; -1 when it is none
}
