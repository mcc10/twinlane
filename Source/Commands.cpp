#include "Model.h"
using juce::String;

// The commands of the last columns of a track, for the guide. The engine carries them out in collect() and moveMods().
namespace tl
{
const std::vector<FxInfo>& fxInfos()
{
    static const std::vector<FxInfo> v {
        { 'R', "Retrigger", "Plays the note again and again inside its step. On an empty step it repeats the last note. First digit: 1 to 7 fade the hits out, 9 to F fade them in.", { 0x02, 0x03, 0x04, 0x06, 0x08, 0x80, 0x38, 0xb8 }, "Fade", "Hits" },
        { 'S', "Start from", "Starts the sample part of the way in. 00 is its beginning, 80 its middle.", { 0x20, 0x40, 0x60, 0x80, 0xa0, 0xc0 } },
        { 'B', "Backwards", "Plays the sample from its end to its beginning.", { 1 } },
        { 'C', "Cut", "Stops the sound part of the way through the step.", { 0x20, 0x40, 0x80, 0xc0 } },
        { 'Y', "Maybe", "Plays the step only some of the time. It is decided anew on every round.", { 0x20, 0x40, 0x80, 0xc0 } },
        { 'A', "Arp", "Jumps between the note and two others above it, without striking again. The two digits are how many semitones up they are.", { 0x37, 0x47, 0x57, 0x5c, 0x7c, 0x0c }, "Second", "Third" },
        { 'U', "Slide up", "Bends the pitch up during the step, and it stays there until the next note. 10 is a semitone a step.", { 0x04, 0x10, 0x20, 0x40, 0xc0 } },
        { 'D', "Slide down", "Bends the pitch down during the step, and it stays there until the next note. 10 is a semitone a step.", { 0x04, 0x10, 0x20, 0x40, 0xc0 } },
        { 'G', "Glide", "On a step with a note: the sound that is playing slides to that note instead of starting again. The number is how fast.", { 0x10, 0x20, 0x40, 0x80, 0xff } },
        { 'V', "Vibrato", "Wobbles the pitch. First digit: how fast. Second: how far.", { 0x44, 0x64, 0x84, 0x88, 0xc6 }, "Speed", "Depth" },
        { 'T', "Tremolo", "Wobbles the loudness. First digit: how fast. Second: how far.", { 0x48, 0x88, 0x8f, 0xcf, 0xff }, "Speed", "Depth" },
        { 'I', "Fade in", "Gets louder during the step. A note on the step comes in from silence. FF is all the way in one step.", { 0x20, 0x40, 0x80, 0xff } },
        { 'O', "Fade out", "Gets quieter during the step, and stays there until the next note. FF is all the way in one step.", { 0x20, 0x40, 0x80, 0xff } } };
    return v;
}
static String part (int v, const char* of) { const int pc = juce::roundToInt (v / 2.56); return v == 0x80 ? "halfway through " + String (of) : v == 0x40 ? "a quarter of the way through " + String (of) : v == 0xc0 ? "three quarters of the way through " + String (of) : String (pc) + "% of the way through " + String (of); }
String fxSays (char cmd, int v)
{
    const int x = (v >> 4) & 15, y = v & 15; auto semis = [&] { const double s = v / 16.0; return (s == std::floor (s) ? String ((int) s) : String (s, 2)) + (s == 1 ? " semitone" : " semitones"); }; auto steps = [&] { return v < 1 ? String ("nothing yet: give it a number") : v == 255 ? String ("all the way in one step") : "all the way in " + String (255.0 / v, 1) + " steps"; };
    switch (cmd)
    {
        case 'R': { Fx f; f.cmd = 'R'; f.val = v; const Retrig r (f); return ! r.on ? String ("nothing yet: give it a number of hits") : String (r.hits) + (r.hits == 1 ? " hit" : " hits") + " in the step" + (r.step == 1 ? "" : r.rising ? ", fading in" : ", fading out"); }
        case 'S': return "the sample starts " + part (v, "it"); case 'B': return "the sample plays backwards"; case 'C': return "the sound stops " + part (v, "the step"); case 'Y': return "it plays about " + String (juce::roundToInt (v / 2.56)) + "% of the time";
        case 'A': return "arp: the note, +" + String (x) + " and +" + String (y) + " semitones"; case 'U': return "the pitch rises " + semis() + " during the step"; case 'D': return "the pitch falls " + semis() + " during the step"; case 'G': return "slides to this note at " + semis() + " a step";
        case 'V': return "the pitch wobbles " + String (x / 8.0, 2) + " times a step, up to " + String (y / 8.0, 2) + " semitones"; case 'T': return "the loudness wobbles " + String (x / 8.0, 2) + " times a step, by " + String (juce::roundToInt (y / 0.15)) + "%"; case 'I': return "fades in, " + steps(); case 'O': return "fades out, " + steps(); default: return {};
    }
}
}
