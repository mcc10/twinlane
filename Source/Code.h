#pragma once
#include "Engine.h"
#include <mutex>
#include <thread>
class ScServer;

namespace tl
{
// The ( block ) that a line is in: a bracket that starts a line, up to the one that closes it. Empty if there is none.
juce::String codeBlockAt (const juce::String& code, int line);
juce::String codeToRun (const juce::String& code, int line, int& fromLine, int& toLine); // what Run runs there

// A drum pad played by a message. pad and track count from 0 here; time is OSC time, 0 for at once.
struct PadCall { juce::int64 time = 0; int pad = 0, velocity = 100, track = -1; bool on = true; int pattern = -1, note = 0, inst = -1; float seconds = -1; int signal = -1; /* fires that one, with seconds as its value */ }; // pattern: a note of that one of the Patterns window, and not a pad
// Takes those messages out of an OSC packet into `found` and returns the rest of it.
juce::MemoryBlock takePads (const char* data, int size, juce::int64 time, std::vector<PadCall>& found, int depth = 0);

// SuperCollider beside the song. The sound server is built in and runs on Twinlane's audio
// thread; the language (sclang) comes from the user's own SuperCollider and runs as a helper program.
class CodeBridge
{
public:
    enum State { off, starting, ready, missing, failed };
    enum Cell { stopped, queued, playing, armed, broken, waiting }; // waiting: code from a file that nobody has allowed yet

    explicit CodeBridge (Engine& e) : engine (e) {}
    ~CodeBridge() { shutdown(); }

    void start (double sampleRate);     // message thread, like everything here
    void shutdown();
    static juce::Array<juce::File> helpFolders(); juce::StringArray sampleNames() const { juce::StringArray n; for (auto& x : sent) n.add (x.first); return n; }
    bool triedPlain = false; bool withPlugins = true; // sc3-plugins' classes beside the user's own
    juce::File config; juce::Time configTime; int polls = 0; void keepConfig();
    void run (int channel, int row, const juce::String& code, bool armOnly = false);
    void hush (bool clips, bool terminal); int hushSent = 0; juce::uint32 hushAfter = 0; std::atomic<bool> patterns { false }; // hush: silent, but running on. Call it as often as you like. patterns: a terminal has some going while the song is stopped
    std::array<bool, kCodeChannels> loose {}; // this strip ran code that plays by itself: only stopping everything reaches it
    void route (int channel, int to); void setOrder (int channel, const std::vector<int>& blocks); std::array<std::vector<int>, kCodeChannels> ordered; /* which effect works on the sound first */ std::array<int, kCodeChannels> routed {}; // where each strip's clips play; sent only when it changes
    void makeReady (int c, int row, const juce::String& code), cue (juce::uint32 epoch, int c, int row, double beat); // for clips that steps start: read ahead, then started on a beat; row -1 stops
    std::map<std::pair<int, int>, juce::String> readied;
    void stop (int channel, int row);
    // Patterns: a Pbind and its kind, playing the song's instruments (see Patterns.h). setPattern says where, and in which time; it is sent only when it changes.
    void setPattern (int id, int channel, int clock, double ratio, float bangEvery), runPattern (int id, const juce::String& code, int how, bool bangToo) /* how: 0 at the next bar, 1 at once, 2 when the song starts */, stopPattern (int id), bangPattern (int id, float beats); std::array<int, 12> patternIs {}; std::array<juce::String, 12> patternSet, patternError; std::function<void (int id)> onPatternBang; // patternIs: as PatternRack::State
    void eval (const juce::String& code, int channel = kCodeChannels - 1); // channel: where its sound goes; the last one is the master
    void compileDef (int id, const juce::String& code, const juce::File& out), compilePatch (int id, const juce::String& code, const juce::File& out); juce::String place; /* of the last mistake in the grammar */ std::function<void (int id, bool ok, juce::String text)> onDef;
    void sendPad (int slot, int pad, const juce::String& code); // makes a pad's code ready to be hit
    std::map<std::pair<int, int>, juce::String> padCode, padErrors; // what each pad was last given; and what was wrong with it
    void sendSamples (const Song&);     // each sample instrument, by name, for \type, \sample
    void note (const juce::String& s) { line (s); } // puts it in the log
    void poll();                        // call often: collects what the language said

    State state = off; juce::String version, problem;
    std::array<std::array<int, kCodeRows>, kCodeChannels> cells {}; std::array<std::array<juce::String, kCodeRows>, kCodeChannels> errors;
    juce::String log; int logCount = 0; // logCount goes up whenever the log changes
    int quantBars = 1;
    std::function<void()> onReady, onChange; struct GridNote { double note, vel, at, len; }; std::function<void (const juce::String& channel, const std::vector<GridNote>&)> onGrid; std::vector<GridNote> gridNotes; // what code writes with ~toGrid
    double rate = 0;

    static juce::File findLanguage();   // sclang, or a file that does not exist
    bool toldWindows = false; static juce::File builtInLanguage(); static bool isBuiltIn (const juce::File& exe); inline static bool onlyBuiltIn = false; // the one inside Twinlane, for when SuperCollider is not installed; it has no windows. onlyBuiltIn: the user prefers it, or a test
    static juce::File& chosenLanguage(); // set by the user; wins over the search

private:
    struct Session; std::shared_ptr<Session> session; Engine& engine;
    std::map<juce::String, std::pair<const void*, juce::File>> sent; juce::File folder; int fileCount = 0; juce::uint32 startedAt = 0;
    void line (const juce::String&); juce::File write (const juce::String&);
};
} // namespace tl
