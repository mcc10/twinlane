#pragma once
#include "Engine.h"
class ScServer;

namespace tl
{
// The SuperCollider synths that come with Twinlane (see SuperCollider/library). They are compiled
// SynthDefs played by the built-in server, so they need no SuperCollider installed.
struct LibParam { juce::String name, label, unit; float lo = 0, hi = 1, reset = 0; int index = 0; enum Curve { lin, exp, steps } curve = lin; float value (float knob) const; float knob (float value) const; juce::String text (float knob) const; };
struct LibSynth
{
    juce::String name, label, bank, credit, source; float gain = 1; int freq = -1, note = -1, amp = -1, pan = -1, out = -1, gate = -1; // which control does what; -1: it has none
    std::vector<LibParam> params; juce::MemoryBlock def; juce::String server; // server: its name inside the engine
    bool user = false, hidden = false; juce::MemoryBlock original;               // your own; hidden: an older version of it, still used somewhere
};
const std::vector<LibSynth>& synthLibrary();          // in the order to list them
std::vector<LibSynth>& synthStore();                  // the same list, to add your own at its end. It never moves, because the audio reads it
juce::String& userSynthFolder();
int librarySynth (const juce::String& name);          // -1 if there is none
InstPtr makeLibrary (int index);
juce::String libraryCode (const juce::String& name);  // its SynthDef as written, or nothing
juce::String libraryBlock (int index);                // a block of code that defines it and plays a phrase on it
struct ScEffect { juce::String name, group, about, code; }; const std::vector<ScEffect>& scEffects(); extern const char* const kOwnEffect; juce::String tryEffect (const juce::String& code), tryInstrument (const juce::String& code); /* the same as a line for a terminal, for the Run button of the guide */ // blocks that are effects
extern const char* const kOwnInstrument;              // the same with a small one, to start from

class LibraryHost : public SynthHost
{
public:
    static std::shared_ptr<LibraryHost> create (double rate); ~LibraryHost() override;
    void ensure (const Song&, bool wait = false);     // message thread: loads what the song uses
    void ensure (int index); bool waitUntilReady (int ms);
    void on (int offset, int track, int id, int synth, float note, float level, float pan, const float* values, int n) override;
    void off (int offset, int id) override; void kill (int offset, int id) override; void set (int id, int synth, int param, float value) override;
    void run (float* const* out) override; const double rate;
private:
    explicit LibraryHost (double r); std::unique_ptr<ScServer> server; std::vector<char> loaded; std::atomic<int> synced { 0 }; int asked = 0; juce::int64 time = 1;
};
bool usesLibrary (const Song&);
} // namespace tl
