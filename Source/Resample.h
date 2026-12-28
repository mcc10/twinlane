#pragma once
#include "Engine.h"

// A pattern made into a sample, and samples that go from an instrument to a drum pad and back.
namespace tl
{
// One channel (track) or everything (-1), with effects but without the master's, which it will go through anyway. It is played twice and the second time is
// kept, so echoes and notes that run past the end are at the start, and it repeats without a seam. Code in SuperCollider and the like is not in it.
SamplePtr renderPattern (const Song&, int pattern, int track, double rate, const juce::String& name, float* level = nullptr); // level: how much louder than the sample it was, when it would not have fitted
Clip patternClip (const Song&, SamplePtr, int track, float level = 1);              // that sample from the first step of the pattern on
InstPtr patternInstrument (SamplePtr, float level = 1);                             // C4 plays it as it was
bool padCanHold (const Instrument&);                               // a sample, a library synth or a plug-in
Pad padFrom (const Instrument&, int slot);                         // slot: where that instrument is; a plug-in is played from there
InstPtr instrumentFrom (const Pad&);                               // null for a pad with nothing that can stand alone
}
