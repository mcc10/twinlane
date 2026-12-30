#pragma once
#include "ClipEdit.h"
// Clips of notes and of sound, in the stacks of the Code page: to and from the grid and the twinlane. How they play is in Stack.cpp.
namespace tl::stack
{
StackClipPtr emptyNotes (int lines), emptySound (int lines);
StackClipPtr notesFrom (const Song&, Place, int from, int to);     // steps from..to of a pattern, those in columns that go round by themselves as they are heard. Null: no notes there
StackClipPtr soundFrom (const Song&, int track, const Clip&);      // a clip of that track's twinlane
StackClipPtr soundFrom (const Song&, int track, SamplePtr);        // a whole sample at its own speed, as many beats long as comes nearest
int toGrid (Song&, Place, int line, const StackClip&, bool repeat);      // over what is there. How many notes
int toTwinlane (Song&, Place, double line, const StackClip&, bool repeat); // how many clips
std::shared_ptr<StackClip> resized (const StackClip&, int lines);  // notes past the end are lost; longer: empty steps
std::shared_ptr<StackClip> doubled (const StackClip&);             // twice as long, with everything in it twice
void fitSound (StackClip&);                                        // stretched so that it fills the clip
double linesPerSecond (const Song&, int track);                    // of the clock these clips go by: the lane's
void settle (Song&);                                               // for tracks whose audio keeps its own speed (see settleTwins)
}
