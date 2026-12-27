#pragma once
#include "Model.h"

// Reads DrumGizmo kits (drumgizmo.org): a kit file naming the drums, a file per drum listing its hits from soft to hard, and wave files
// with every microphone in them. Twinlane mixes the microphones down to stereo and puts each drum on a pad, with its hits as layers.
namespace tl
{
struct DrumGizmoKit
{
    struct Sound { juce::String channel, file; int index = 0; };
    struct Hit { double power = 0; std::vector<Sound> mics; };
    struct Drum { juce::String name, group; juce::StringArray mains, chokes; std::vector<Hit> hits; int note = -1; };
    juce::String name; juce::File file, midimap; double rate = 44100; std::vector<Drum> drums;
};
bool readDrumGizmo (const juce::File& kitXml, DrumGizmoKit&, juce::String& problem);      // the lists only, no sound; any thread
struct DrumGizmoLoad { InstPtr inst; juce::String report; };
DrumGizmoLoad loadDrumGizmo (const DrumGizmoKit&, int layers, const std::function<bool (float)>& progress); // the sound; any thread. progress returns false to stop
struct FoundKit { juce::String name; juce::File file; };
std::vector<FoundKit> findDrumGizmo (const std::vector<juce::File>& folders, const std::function<bool()>& stop, const std::function<void (const FoundKit&)>& each = {}); // any thread; each: told of every kit at once
} // namespace tl
