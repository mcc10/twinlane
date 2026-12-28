#pragma once
#include "Model.h"

// A MIDI file read into parts, and a part written into the patterns of the song. Time is in beats, so the grid lines up whatever the tempo is.
namespace tl
{
struct MidiPart { juce::String name; bool drums = false; int program = -1; struct Note { double at, len; int note, vel; }; std::vector<Note> notes; }; // program: the General MIDI sound it asks for
struct MidiSong { double bpm = 0; /* 0: the file does not say */ bool changes = false; /* the tempo moves */ std::vector<MidiPart> parts; };
bool readMidi (juce::InputStream&, MidiSong&);
MidiPart together (const std::vector<MidiPart>&);

struct MidiPlaced { int notes = 0, lost = 0, added = 0; std::vector<int> patterns; int block = 0; }; // lost: no column left. added: new patterns. block: where it starts in the song
// Writes the part on this track from the first step of the pattern, in place of its notes there, and on through the blocks that follow. Where there are
// none, or they repeat, it makes new patterns.
MidiPlaced placeMidi (Song&, const MidiPart&, int track, int pattern, int inst);
int drumsIn (const Song&, int selected);                    // the instrument in this song that should play drums, or -1
juce::String drumShort (const Instrument&, int note);         // three letters for a drum of a rack or a drum plug-in, or nothing
int drumPad (const Rack&, int note);                        // the pad with the drum that a General MIDI note stands for, or -1
}
