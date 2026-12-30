#pragma once
#include "ProjectIO.h"

// Sheet music: turns what the song plays into measures, voices and note values that a person can read,
// then writes it as MusicXML (MuseScore, Guitar Pro, Sibelius, Finale, Dorico) or LilyPond.
namespace tl
{
enum PartKind { partAuto, partTreble, partBass, partPiano, partGuitar, partGuitarNotes, partGuitarTab, partBassGuitar, partDrums, partViola, partBb, partTenor, partAlto, partHorn, partOut, kPartKinds }; // saved by number
const juce::StringArray& partNames();
struct Tuning { juce::String name; std::vector<int> notes; };                     // lowest string first
const std::vector<Tuning>& tunings (bool bass); std::vector<int> readTuning (const juce::String&); // "D2 A2 D3 G3 B3 E4"; empty if it makes no sense
inline bool hasStrings (int kind) { return kind == partGuitar || kind == partGuitarTab || kind == partGuitarNotes || kind == partBassGuitar; }
struct DrumKind { const char* name; const char* lily; char step; int octave; const char* head; bool foot; int gm; };
const std::vector<DrumKind>& drumKinds(); int drumNamed (const juce::String&), drumOfNote (int generalMidi); /* places in drumKinds(), or -1 */ int drumFor (const Song&, const Played&, const juce::String& trackName);
int partFor (const Song&, int track);                                              // what partAuto comes to

// Which note of the grid a note on the page is: its channel, its pitch there, and where in the song it starts, in 1920ths of a quarter
struct NoteRef { int track = -1, pitch = 60; int tick = 0; bool operator== (const NoteRef&) const = default; static constexpr int kTicks = 1920; double at() const { return tick / (double) kTicks; } juce::String id() const { return "tw" + juce::String (track) + "_" + juce::String (pitch) + "_" + juce::String (tick); } static NoteRef read (const juce::String& id); };
struct Score
{
    static constexpr int kQ = 1680;                                                // ticks in a quarter: divides by 32, 3, 5 and 7
    struct Note { int midi = 60; char step = 'C'; int alter = 0, octave = 4; int string = -1, fret = 0, drum = -1; NoteRef from; bool tieIn = false, tieOut = false; }; // string 1 is the highest
    struct Event { int at = 0, len = 0; std::vector<Note> notes; int type = 2, dots = 0, tupN = 1, tupM = 1; bool tupStart = false, tupEnd = false, whole = false, accent = false, hidden = false; }; // type 0 whole, 2 quarter, 5 thirty-second; whole: a measure's rest
    struct Bar { int at = 0, len = 0, num = 4, den = 4; juce::String mark; struct Cell { int at, len, sub; }; };
    using Voice = std::vector<Event>;
    struct Staff { std::vector<std::array<Voice, 2>> bars; };                      // the second voice may be empty
    struct Part { juce::String name, brief; int kind = partTreble; bool low = false; std::vector<int> strings; std::vector<Staff> staves; int up = 0, track = -1; };
    juce::String title, composer; double bpm = 120; int key = 0; bool minor = false, swing = false; std::vector<Bar> bars; std::vector<Part> parts; juce::StringArray notes; // notes: things to tell the user
};
Score makeScore (const Song&);
// ---- writing on the page. All of them change the grid, so a pattern that is played more than once changes everywhere. What they give back says why it could not be done, or nothing
int staffPlace (int sounding, const Score&, const Score::Part&); // lines and spaces above C0, as it is written
int pitchAtPlace (int place, const Score&, const Score::Part&);                    // the sounding note there, with the accidentals of the key
int topPlace (const Score::Part&, int staff);                                      // of the uppermost line. -1: that staff takes no notes, as a tab
juce::String moveNote (Song&, NoteRef& which, int pitch, double at, double length = -1); // at and length in quarters; a length below 0 stays as it is. which: the note after that
juce::String removeNote (Song&, const NoteRef&); juce::String addNote (Song&, NoteRef&, double length, int selectedInst); double noteLength (const Song&, const NoteRef&);
juce::String toMusicXml (const Score&, int part = -1); juce::String toLilyPond (const Score&, int part = -1); // one part, or all
int exportScore (const Song&, const juce::File& folder, bool xml, bool lily, bool parts, juce::StringArray& notes); // returns files written
} // namespace tl
