#pragma once
#include "Signals.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

// Patches written in another language, played as if they were plug-ins: so they work as instruments and as effects, their knobs can be
// automated, and they are saved with the song. PdPatch.cpp runs Pure Data. PatchView.cpp is their window.
namespace tl
{
struct PatchKnob { juce::String id, name, unit; float lo = 0, hi = 1, start = 0; int steps = 0; bool log = false; juce::StringArray choices; /* the names of the steps, if they have any */ float value (float knob) const, knob (float value) const; };
struct PatchExample { juce::String name, group, about, text; bool instrument = false; }; // built in
struct BlockExample { juce::String name, text; bool effect = false; };

// One running copy of a patch in its language's engine. Made on the message thread, run on the audio thread.
struct PatchCore
{
    virtual ~PatchCore() = default;
    virtual void run (float* l, float* r, int n) = 0; virtual void midi (int status, int a, int b) = 0; virtual void set (int knob, float value) = 0; virtual void time (double bpm, double beat, bool playing) = 0; virtual juce::String printed() const { return {}; } // what it wrote, when its language writes
    // What an editor of boxes asks: the ways in and out of every box of a canvas (path: which subpatch, from the top), and playing one by hand.
    struct Ports { int in = 0, out = 0; juce::uint32 sigIn = 0, sigOut = 0; bool ok = true; }; virtual std::vector<Ports> ports (const std::vector<int>&) const { return {}; } virtual void poke (const std::vector<int>&, int /*box*/, bool /*bang*/, float) {}
    // What a pattern plays: notes for the song's instruments. at: samples into this run. vel 0 ends a note. lane 0: the pattern's own channel, else one by place. seconds: how long, less than 0 for until it is ended.
    struct Made { int at, note, vel, lane, inst; double seconds; }; std::array<Made, 256> made {}; int numMade = 0; void give (Made m) { if (numMade < (int) made.size() && m.note >= 0 && m.note < 128) { m.at = std::max (0, m.at); m.vel = juce::jlimit (0, 127, m.vel); made[(size_t) numMade++] = m; } }
    SignalEar ear; int ahead = 0; // for signals: when its first sample of a run is heard, counted from the start of the block. Set before run
    virtual void bang (int /*at*/) {} // the Bang button, or its clock: for the run that comes next
    bool broken = false, /* it cannot run at all */ waiting = false; /* yet: another program is working on it */ juce::String problem; std::vector<PatchKnob> knobs; // problem: what is wrong with it; it may still run
};
struct PatchLanguage
{
    juce::String key, name, extension, program, site, empty; juce::String blankEffect; /* what a new effect begins with; empty is for an instrument */ juce::String blank (bool instrument) const { return instrument || blankEffect.isEmpty() ? empty : blankEffect; } // program: what edits it; site: where to get that
    std::function<std::shared_ptr<PatchCore> (const juce::String& text, const juce::File& home, double rate)> make; // home: the folder the patch came from, for what lies beside it
    std::function<std::vector<PatchExample>()> examples; std::function<juce::String (const juce::String& text, const juce::File& folder)> gather; // gather: adds the other files the patch is made of, so that a song holds all of it
    std::function<bool (const juce::String& text)> isInstrument; std::function<juce::String (const juce::String& text)> block; std::function<std::vector<BlockExample>()> blocks; std::function<std::shared_ptr<PatchCore> (const juce::String& text, double rate)> makeBlock; /* if it differs: not a sample of it may have run yet */ std::function<bool (const juce::String& text)> holds; /* it plays notes, so as a block it is given one to hold */ juce::String blankBlock; // as a block of code in a channel: what to add to it before it is read, and what to start from
    std::function<std::shared_ptr<PatchCore> (const juce::String& text, double rate)> makePattern; // for the Patterns window: not a sample of it has run yet, and its notes and bangs are to the sample
    bool either = false, listens = false; std::function<bool (PatchCore&, const juce::String& text)> change; // either: every patch can be an instrument or an effect. listens: as an instrument it wants the live input too. change: turns one that plays into another without a stop; false when it cannot
    // For a language that compiles elsewhere, and later: ask for it, is the answer there, and what was compiled, to keep in songs.
    std::function<void (const juce::String& text, bool again)> compile; std::function<bool (const juce::String& text)> known; std::function<juce::MemoryBlock (const juce::String& text)> compiled; std::function<void (const juce::String& text, const juce::MemoryBlock&)> learn;
};
const std::vector<PatchLanguage>& patchLanguages(); const PatchLanguage* patchLanguage (const juce::String& key);
juce::File patchFolder (const PatchLanguage&);              // the user's own
// A patch can need others beside it (Pd's abstractions). They travel as one text: the patch, then each other file after a line with its name.
struct PatchFile { juce::String name, text; }; std::vector<PatchFile> patchFiles (const juce::String& bundle); juce::String bundle (const std::vector<PatchFile>&); // the first has no name
std::vector<juce::File> ownPatches (const PatchLanguage&);
juce::PopupMenu patchMenu (const PatchLanguage&, bool instruments, std::function<void (juce::PluginDescription)> chosen);
std::vector<BlockExample> blockFiles (const char* end, const std::vector<PatchExample>&, const juce::String& comment); // those that come with the program, and the patches that suit: effects, and instruments that play by themselves
PatchLanguage pdLanguage(), csLanguage(), scLanguage(), ckLanguage(), bayLanguage(); juce::File pdLibrary(); // the folder with tl-knob, for Pd itself

class PatchPlug : public juce::AudioPluginInstance
{
public:
    static constexpr int kKnobs = 32; static constexpr const char* kFormat = "Twinlane patch";
    static juce::PluginDescription describe (const PatchLanguage&, const juce::String& name, const juce::String& source, bool instrument); // source: an example's name, or a file
    static std::unique_ptr<PatchPlug> create (const juce::PluginDescription&, double rate, juce::String& error);
    ~PatchPlug() override;

    const PatchLanguage& language() const { return *lang; } juce::String text() const { return source; } PatchCore* playing() const { return core.get(); } /* message thread */ juce::File file() const { return home; } bool older() const { return trouble.isNotEmpty(); } /* what is written has a mistake, and what worked before it still plays */ juce::String problem() const { return trouble.isNotEmpty() ? trouble : core ? core->problem : juce::String ("Nothing is loaded"); } int knobCount() const { return used; }
    void load (const juce::String& newText, const juce::String& newName, const juce::File& from, bool keepKnobs, bool mayAsk = true); /* mayAsk: another program may be given the text to compile. Not when it came out of a song */ bool isWaiting() const { return waiting; } bool saveAs (const juce::File&); bool reload(); // reload: from its file
    juce::File workingCopy();                                             // for its own editor: the file it has, or a new one among the user's
    std::vector<PatchCore::Ports> ports (const std::vector<int>& path) const { return core ? core->ports (path) : std::vector<PatchCore::Ports>(); } std::function<void (const std::vector<int>& path, int box, bool bang, float v)> onPoke; void poke (const std::vector<int>& path, int box, bool bang, float v) { if (onPoke) onPoke (path, box, bang, v); const juce::ScopedLock sl (getCallbackLock()); if (core) core->poke (path, box, bang, v); } void moved (const juce::String& t) { source = t; } // moved: the same patch, drawn differently
    bool waiting = false, keepLater = false; juce::String trouble; double madeAt = 0; bool checkFile();                                                     // true: the file was saved by its own editor and has been read again
    std::atomic<bool> knobsChanged { false }, another { false }; /* another: a different patch, so its knobs come in its own order */ int version = 0; juce::String title; // version counts loads, for the window

    void fillInPluginDescription (juce::PluginDescription& d) const override { d = desc; } const juce::String getName() const override { return title; }
    void prepareToPlay (double r, int) override; void releaseResources() override {} void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 8; } bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    bool hasEditor() const override { return true; } juce::AudioProcessorEditor* createEditor() override; int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;
    struct Param; const PatchKnob& knob (int i) const; float knobValue (int i) const; void setKnob (int i, float v);
private:
    PatchPlug (const juce::PluginDescription&, const PatchLanguage&, double);
    void useKnobs (bool keep); juce::PluginDescription desc; const PatchLanguage* lang; juce::String source; juce::File home; juce::Time stamp; juce::Time newest() const; std::shared_ptr<PatchCore> core; std::vector<Param*> knobs; int used = 0; double rate = 44100;
};
} // namespace tl
