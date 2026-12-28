#pragma once
#include "Engine.h"
#include <set>

// What can be done to a clip on a twinlane. None of it touches the recording itself.
namespace tl
{
constexpr int kLeastClip = 256; // frames
void cutStart (Clip&, double line), cutEnd (Clip&, double line);     // also outwards, as far as the recording goes
bool splitClip (const Clip&, double line, Clip& before, Clip& after);
bool joinClips (Clip& first, const Clip& second);                    // two pieces that follow each other in the recording and on the lane
void moveClip (Clip&, double line);
void stretchClip (Clip&, double endLine);                            // the same audio over another length
void turnClip (Clip&);                                               // backwards
void levelClip (Clip&, float peak);
double clipSpeed (const Clip&, const Song&, int track); void setClipSpeed (Clip&, const Song&, int track, double speed); // 1: as fast as it was recorded
void clipToTrack (Clip&, const Song&, int from, int to);             // keeps its speed between tracks with different clocks
SamplePtr clipSample (const Clip&);                                  // what it holds, with its gain and fades, as a sample of its own
void changeClips (Pattern&, const std::set<int>& ids, const std::function<void (Clip&, int track)>&);
int newClipId();
void moveInstrument (Song&, int from, int to); // to another slot, those between move up; notes, automation, LFOs and everything else that names a slot goes along
void takeClips (Pattern&, const std::set<int>& ids);

// A whole track of a pattern sent to another track, or to a track of another pattern (see LaneBar.cpp). Both give how many arrived.
struct Place { int pattern = 0, track = 0; bool operator== (const Place&) const = default; };
int notesOn (const Song&, Place), clipsOn (const Song&, Place);
int sendNotes (Song&, Place from, Place to, bool add, bool keep);    // with their settings and the step commands. add: beside what is there, not in its place. keep: they stay where they were too
int sendClips (Song&, Place from, Place to, bool add, bool keep);
void clearNotes (Song&, Place), clearClips (Song&, Place);
int clearNotesEverywhere (Song&, int track); bool gridAnywhere (const Song&, int track); // in every pattern; how many had any

// The same for a track's audio in every pattern at once. Only the clips in 'ids' on that track are touched.
std::set<int> clipsEverywhere (const Song&, int track, int* patterns = nullptr, const std::set<int>& in = {}); // in: only these patterns; none given: all of them
void moveEverywhere (Song&, std::set<int>& ids, int track, int to, double lines, bool copy, const std::set<int>& in = {}); // as far as each pattern has room; ids: what they are called afterwards
void changeEverywhere (Song&, const std::set<int>& ids, int track, const std::function<void (Clip&, int track)>&, const std::set<int>& in = {});
void takeEverywhere (Song&, const std::set<int>& ids, int track, const std::set<int>& in = {});
}
