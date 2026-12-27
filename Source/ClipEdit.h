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
void takeClips (Pattern&, const std::set<int>& ids);
}
