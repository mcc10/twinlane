#pragma once
#include "Model.h"
#include <juce_graphics/juce_graphics.h>

namespace tl
{
void saveSong (const Song&, juce::OutputStream&);
std::shared_ptr<Song> loadSong (juce::InputStream&);              // null if it is not a Twinlane project
SamplePtr loadAudioFile (const juce::File&, double maxSeconds = 0);
juce::String audioWildcard();
extern const char* const kPictures; bool isPicture (const juce::File&); SamplePtr soundFromPicture (const juce::Image&, const juce::String& name); // a sound that shows the picture in a spectrogram (PictureSound.cpp)
bool writeWav (const juce::File&, const juce::AudioBuffer<float>&, double rate, int bits = 24);
struct Played { double at, end; int note, vel, inst; };             // in beats from the start of the song
std::vector<Played> playedNotes (const Song&, int track);          // what the song plays on a track, block after block
enum MidiFiles { midiPerTrack, midiTogether }; int exportMidi (const Song&, const juce::File& folder, int how = midiPerTrack, std::vector<int> only = {}); // returns files written
int exportStems (const Song&, const juce::File& folder, double rate); // mix + one .wav per track
struct ExportJob { std::vector<int> tracks, patterns; bool mix = true, stems = true, split = false, each = false, dry = false, midi = false; double to = 0; int bits = 24; }; // empty: all tracks, the whole song. split: grid and twinlane apart. each: every pattern by itself
int exportFiles (const Song&, const juce::File& folder, double rate, const ExportJob&, const std::function<void (juce::String)>& progress = {});
InstPtr makeInstrument (SamplePtr);
std::shared_ptr<Song> starterSong (bool withDemoPattern);
const juce::StringArray& demoNames(); std::shared_ptr<Song> demoSong (int); const juce::StringArray& gameNames(); std::shared_ptr<Song> gameSong (int); // see Demos.cpp
std::vector<int> findTransients (const SampleData&, size_t most = 64);
// Every place where a sound might begin, with how clearly it does (0 to 1): for slicing. pickHits takes the ones a sensitivity of 0 to 1 lets through.
struct Hit { int at = 0; float how = 0, loud = 1; }; constexpr int kMaxSlices = 128 - kSliceBase; // one for every key from the first pad up
std::vector<Hit> findHits (const SampleData&); std::vector<int> pickHits (const std::vector<Hit>&, float sensitivity);
int layHits (PatternTrack&, int lines, int col, int inst, const Instrument&, double steps); // the slices as notes, so that the sample lasts this many steps, again and again to the end of the pattern. Returns how many notes
} // namespace tl
