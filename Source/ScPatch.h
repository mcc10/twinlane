#pragma once
#include "Patch.h"
#include <map>

// SuperCollider in the patch layer: a function or a SynthDef, as an effect or an instrument, with every argument a knob.
// Only SuperCollider's own language can compile it, so that happens in the helper program (Code.h). What comes out is kept with the
// text, on disk and in songs, and plays with SuperCollider off or not even installed.
namespace tl
{
class CodeBridge;
class ScForge
{
public:
    static ScForge& get();
    struct Made { juce::MemoryBlock def; juce::String error; bool ok() const { return def.getSize() > 0; } };
    const Made* find (const juce::String& text) const;                              // what is known about it, if anything
    void learn (const juce::String& text, const juce::MemoryBlock& def);            // from a song, or built in
    void ask (const juce::String& text);                                            // compile it, as soon as SuperCollider is there
    bool wants() const { return ! jobs.empty(); } bool poll (CodeBridge&, juce::uint32 now); void giveUp (const juce::String& why); // wants: SuperCollider should be started
    bool heard (int id, bool ok, const juce::String& text);                         // its answer; false if the number is not one of ours
    static constexpr int kFirst = 1000000;
private:
    struct Job { int id; juce::String text; juce::File out; juce::uint32 sent = 0; bool part = false; }; std::vector<Job> jobs; mutable std::map<juce::String, Made> made; int next = kFirst; static juce::String key (const juce::String&); static juce::File cache (const juce::String&);
};
PatchLanguage scLanguage(); bool scIsInstrument (const juce::String& text);
std::vector<PatchKnob> scKnobs (const juce::String& text, const juce::MemoryBlock& def); // the arguments, with the ranges the comments give: // cutoff 50 12000 exp Hz
void knobRanges (const juce::String& text, std::vector<PatchKnob>&); PatchKnob guessKnob (const juce::String& name, float start); // those comments alone; and what a name and a start suggest, when there is none
} // namespace tl
