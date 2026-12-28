#pragma once
#include <juce_core/juce_core.h>

// A text tracker for SuperCollider blocks and terminals. A block whose first word is "tracks" is not SuperCollider: every line in it is a lane that plays a
// synth, all of them together, each with a length and a speed of its own. It is turned into patterns here, just before it is sent.
//
//   tracks
//   kick   x...x...x..x....
//   hat    x.x.xx.            x3/2  chance 80
//   acid   C2 . Eb2 - | G2 .  cutoff 300-2000
//   zap    every 3
//   ---
//   SynthDef(\zap, { |out, freq = 300, amp = 0.3| ... })
namespace tl
{
bool isTracks (const juce::String& code);
juce::String tracksToCode (const juce::String& code);       // SuperCollider; code with a mistake becomes an error that says which line
struct TrackSound { juce::String name, synth, code; double freq = 60, level = 0.5; }; // freq: what it plays when no note is written
juce::StringArray trackSounds();                            // the short names of the synths that come with Twinlane
struct TracksExample { const char *name, *text; }; const std::vector<TracksExample>& tracksExamples();
}
