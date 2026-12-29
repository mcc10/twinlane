#pragma once
#include "MidiIn.h"

// Algorithms that write notes: drums, and a bass, chords and a melody that go with them. They began as the SuperCollider generators progcore, drumgen,
// drumengine, nu_metal_drums, band, guitar gen and harsh_noise_album. The same dice give the same notes.
namespace tl
{
struct Groove { juce::String name; int energy = 0; std::vector<std::array<juce::String, 3>> bars; }; // hat, snare, kick, a letter for every sixteenth
enum GenDrums { genBreakcore, genLearned, genChopped, genNuMetal, genEuclid, genMachine, kGenDrums };
struct GenSettings
{
    int drums = genBreakcore, style = 0, hats = 0, feel = 0, fill = 0; // style: a break, a style of groove or a part of the song; hats 0: what suits it; feel 0 normal, 1 half, 2 double; fill 0 none, 1 any, 2 roll, 3 toms, 4 threes, 5 kicks, 6 gentle
    int bars = 4, key = 4, scale = 0, bass = 1, chords = 1, melody = 0; juce::uint32 dice = 1; bool crash = true;
    int moves = 0, colour = 0, meter = 0; juce::String typed; // moves: where the chords go; colour: how rich they are; meter: how long the bars are; typed: chords by name, one to a bar, or with | between bars
    float busy = 0.25f, chop = 0.1f, rolls = 0.1f, kicks = 0.1f, toms = 0.1f, cymbals = 0.1f, gaps = 0, change = 0.3f, squash = 0.5f, human = 0.3f, wild = 0.3f, loud = 0.9f; // all 0 to 1
    bool operator== (const GenSettings&) const = default;
};
struct GenResult { MidiPart drums, bass, chords, melody; juce::String about; };
GenResult generate (const GenSettings&, const std::vector<Groove>* learned = nullptr, const MidiPart* line = nullptr); // learned: grooves in place of the style's own; line: a melody to write more like
MidiPart lineIn (const Song&, int track, const std::vector<int>& patterns); // the top notes on the grid as a melody
juce::String chordsWrong (const juce::String& typed); // the first name in it that is not a chord, or nothing
const std::vector<int>& genScale (int k); juce::StringArray genDrumNames(), genStyles (int drums), genHats(), genFills(), genScales(), genBasses(), genChordParts(), genMelodies(), genMoves(), genColours(), genMeters();
bool genUses (int drums, const juce::String& knob);                                    // whether a control does anything there
std::vector<Groove> groovesIn (const Song&, int track, const std::vector<int>& patterns);   // reads what is on the grid as grooves, a bar each
struct GenTargets { int drums = -1, bass = -1, chords = -1, melody = -1; int voice[4] { -1, -1, -1, -1 }; int part (int k) const { return k == 0 ? drums : k == 1 ? bass : k == 2 ? chords : melody; } }; // a track for each, or -1; voice: the instruments
const MidiPart& genPart (const GenResult&, int k);
// A whole song in patterns of four bars: every letter-like part has its own dice, so a verse that comes back is the same pattern, and each part ends on a fill. Returns where in the song it starts.
struct GenSection { juce::String name; int bars; }; juce::StringArray genForms(); std::vector<GenSection> genForm (int k);
int writeSong (Song&, const GenSettings&, const GenTargets&, const std::vector<GenSection>&, const std::vector<Groove>* learned = nullptr, const MidiPart* line = nullptr);
int roleOfNote (int note);                                                                // of a General MIDI drum: 0 kick, 1 snare, 2 closed hat, 3 open hat, 4 ride, 5 ghost or rim ...; -1 another
}
