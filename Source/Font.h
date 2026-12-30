#pragma once
#include "Model.h"

// SoundFonts (SF2, and SF3 with Ogg Vorbis samples) and SFZ files as instruments. A song keeps the path and the preset, never the samples.
namespace tl
{
extern const char* const kFonts;                                    // the kinds of file, for a file chooser
bool isFont (const juce::String& path);
struct FontPreset { int bank = -1, program = -1; juce::String name; }; // an SFZ has one, or one for each way of playing that it switches with a key; bank is -1 then and program that key
std::vector<FontPreset> fontPresets (const juce::File&, juce::String& wrong);                       // reads no samples
InstPtr loadFont (const juce::File&, int bank, int program, juce::String& wrong);                   // null, and what is wrong. Any thread
void restoreFont (Instrument&, FontRef);                            // for a song that is opened: when the file is gone the instrument is silent, and says so
int mendFonts (Song&, const juce::File& folder, const juce::String& from = {}, const juce::File& to = {}); // files that are gone: takes `to` for `from`, and looks in a folder for the rest. Returns how many are still missing
bool toDisk (Instrument&, const juce::File&, juce::String& wrong);  // a sampler instrument whose sample stays on the disk. With a sample in it, the file is found or written. All its settings stay
bool toMemory (Instrument&, juce::String& wrong);                   // and back
juce::StringArray missingFonts (const Song&);                       // their paths, each once
juce::int64& fontsInMemory();                                       // how many frames an instrument may have before it is played from disk
juce::String fileNameOf (const juce::String& path);                 // also of a path from another computer
}
