#pragma once
#include "Model.h"
#include <functional>

// ---- Effects on notes -------------------------------------------------------
// A track's note chain sits between what plays it (the grid, the keys) and its instrument. The same code runs in the
// engine and for everything that is written down: MIDI files, sheet music, and "Write into the grid".
//
// To add one: a type in NoteFxType (at the end), its knobs in noteSpec(), and what it does in NoteStage::run().
// run() is called on the audio thread and must not claim memory.
namespace tl
{
// What happens to a note at some moment. type 0 on, 1 off, 2 cut, 3 pad on, 4 pad let go, 5 pads cut (vol: choke number, note: pad), 6 glide to
// note (vol: how fast). slice: on a note see ColMod::begin, on a pad which column it came from
struct NoteMsg { int offset, type, col, note, inst, vol, slice; float startOfs; bool reverse; Step step {}; };

struct FxSpec; const FxSpec& noteSpec (int type); const char* noteAbout (int type);
constexpr int kArpSteps = 16, kArpStep0 = 8; // where the arp's own rhythm is among its settings
constexpr int kNoteCol = 200, kNoteLive = kNoteCol + 32 * kCols; // columns for the notes that effects make: 32 behind each one of the grid's, then those of the keys
inline int modCol (int col) { return col >= 0 && col < kCols ? col : col >= kNoteCol && col < kNoteLive ? (col - kNoteCol) % kCols : -1; } // whose sample commands it follows
bool makesNotes (int type);                // gives more notes than it gets, or at other times

struct NoteWhen { double linc = 0, line = 0; bool playing = false; juce::uint32 seed = 0; }; // the lane's lines per sample, and where it is
struct NoteEv { int at = 0, type = 0, id = 0, col = -1, note = 0, inst = -1, vol = -1, slice = 0; float startOfs = 0; bool reverse = false, soft = false, own = false, first = false; Step step {}; };
// id: the same from a note's start to its end; 0 passes everything untouched. soft: it ended because the next one in its column began.
// own: made by an arp or an echo. first: it may sound in the grid's own column
struct NoteList { std::array<NoteEv, 512> e; int n = 0; void add (const NoteEv&); void clear() { n = 0; } };

struct NoteStage
{
    explicit NoteStage (int t) : type (t) {}
    void run (const NoteList& in, NoteList& out, int n, const float* v, bool on, const NoteWhen&, int& nextId);
    void reset (bool alsoLive);
    const int type;
private:
    struct Later { double left = 0; NoteEv e; }; std::array<Later, 512> later; int numLater = 0;
    struct Kid { int in = 0, out = 0, note = 0, col = -1; double wait = 0; }; std::array<Kid, 384> kids; int numKids = 0; // notes it made of others
    struct Held { NoteEv e; double end = 1.0e18; }; std::array<Held, 24> held; int numHeld = 0;
    double pos = 0, start = 0; long tick = 0, count = 0; int played = 0, walk = 0, turn = 0, down = 0; bool was = true, fresh = false; double lastLen = 0, when2 = 0;
    void put (NoteList&, NoteEv, double wait, int n, double linc); void kid (int in, const NoteEv& out, double wait); void end (NoteList&, const NoteEv& off, int n, double linc); void hush (NoteList&, int at, bool gridOnly);
    void arp (const NoteList& in, NoteList& out, int n, const float* v, const NoteWhen&, int& nextId);
    void latch (const NoteList& in, NoteList& out);
};
struct NoteNode { const FxSlot* slot; std::shared_ptr<NoteStage> stage; };

// The whole chain on one track, from the grid's columns and the keys to columns again.
struct NoteChain
{
    void run (const std::vector<NoteNode>&, const std::function<void (const FxSlot&, float*)>& values, const NoteMsg* in, int numIn, int n, const NoteWhen&);
    static std::vector<NoteNode> nodes (const Track&);
    bool active() const { return numOuts > 0 || sig != 0; }
    void reset (bool alsoLive);
    std::array<NoteMsg, 512> out; int numOut = 0;
    std::array<Cell, kCols> wrote; // the last note in each column as it is in the grid, for its retriggers
private:
    struct Out { int id = 0, col = -1, note = 0, inst = -1; bool soft = false; }; std::array<Out, 384> outs; int numOuts = 0; NoteList a, b;
    struct Key { int note = -1, id = 0; }; std::array<Key, 32> keys; int numKeys = 0; std::array<int, kCols> now {}, turns {}; int turnLive = 0, nextId = 1; juce::uint64 sig = 0;
    void send (const NoteEv&); void drop (int k, int at);
};
void noteValues (const FxSlot&, const PatternTrack&, double line, float* v); // an effect's settings on a line of the lane
struct NoteStack { const char* name; const char* about; void (*make) (Song&, int track); }; const std::vector<NoteStack>& noteStacks(); // ready-made ones
bool notesChanged (const Track&);     // it has a note effect that is on
Pattern writeNotes (const Song&, int track, int pattern, int& lost); // what its note effects make of a pattern, as plain notes. lost: how many found no column
}
