#pragma once
#include "Synth.h"
#include "Looper.h"
#include "NoteFx.h"
#include "PitchEar.h"
#include "Stream.h"
#include <atomic>
#include <bitset>

namespace tl
{
// One recording pass into an audio lane. Allocated on the message thread,
// filled on the audio thread, turned into a Clip on the message thread.
struct Take
{
    enum State { idle, writing, done };
    juce::AudioBuffer<float> audio;
    std::atomic<int> count { 0 }, state { idle };
    int track = 0, pattern = 0;
    double startLine = 0, samplesPerLine = 1, rate = 44100;
    // Where the lane's clock was as the audio came in, so moving tempos stay aligned.
    std::vector<Clip::Warp> warp; int numWarp = 0;
    double lines = 0; bool moved = false;
};

struct NoteEvent { int track, pattern, line, delay, note, vel; bool on, stepInput; int inst = -1; enum Kind { byHand, made, ends, wipe, intoClip /* pattern is then the clip's row */ } kind = byHand; float len = 0; }; // made: by a pattern, len lines long, or 0 until its `ends` says so. wipe: a recording goes over this lane from the top
struct CcEvent { int cc, value; };

struct HostInfo { bool valid = false, playing = false; double bpm = 120, ppq = 0; };

// What the audio thread plays: a song plus the sound memory of its effects.
struct Node { const FxSlot* slot; std::shared_ptr<Device> dev; std::shared_ptr<const CabIR> ir; };
struct PluginBox; struct PluginShelf;
struct TwinPool; std::shared_ptr<TwinPool> makeTwinPool (double rate);
void settleTwins (Song&); // brings clips that stay the same whatever the tempo up to date with it
float clipGain (const Clip&, double pos);
// A pedal, knob or key that works a looper. which: the first, second ... looper of the song, or -1 for all. kind: a control change or a note. every: each message is a press, for pedals that send on and off in turn
struct LoopKey { int kind = 0, number = 0, which = 0, act = 0; bool every = false; bool operator== (const LoopKey&) const = default; };
struct Graph
{
    std::array<std::vector<NoteNode>, kTracks> notes; // effects on the notes, before the instrument
    SongPtr song;
    std::array<std::array<std::vector<Node>, kPaths>, kTracks> lanes;
    std::vector<std::shared_ptr<PluginBox>> plugs; bool anyPlug = false;                    // by instrument
    struct Line { std::vector<float> l, r; int at = 0; }; std::array<std::shared_ptr<Line>, kTracks> lines; int latency = 0; // tracks without slow plug-ins wait for those with them
    struct PadBus { int slot = 0, pad = 0; std::vector<Node> nodes; }; std::vector<PadBus> pads; std::array<std::vector<Node>, kReturns> returns; std::array<std::vector<Node>, kGroups> groups; std::vector<Node> master;
    std::array<std::vector<std::vector<Arrival>>, kTracks> incoming; // by lane and pattern
    std::array<std::vector<char>, kTracks> speedy;                   // by lane and pattern: some step changes the speed
    std::shared_ptr<TwinPool> twins; std::map<const SampleData*, std::shared_ptr<const std::vector<int>>> hits; // for audio that plays at another speed (see Twin.cpp)
    std::vector<std::shared_ptr<const SynthPlan>> synths; // by instrument number; null for samples
    struct Loop { int slot; std::shared_ptr<Looper> dev; }; std::vector<Loop> loops; std::vector<LoopKey> loopKeys; // the loopers in the order of the channels, and the pedals and keys that work them
    std::vector<int> taps; std::array<std::vector<int>, kTracks> ears; std::array<std::vector<int>, kPadBuses> padEars; int tapOf (int ear) const { for (size_t i = 0; i < taps.size(); ++i) if (taps[i] == ear) return (int) i; return -1; } // side-chains: what is listened to, and who needs what
};
using GraphPtr = std::shared_ptr<const Graph>;

// Code running beside the song: SuperCollider's server, or a stand-in in the tests. It works in
// blocks of 64 samples, on the audio thread.
struct CodeClock
{
    juce::uint32 epoch = 0;                          // goes up at every start and stop
    bool running = false;                            // the song is playing, or about to
    std::array<double, kCodeChannels> beat {}, perSecond {}, start {}; // each lane's own clock; start = its position when the song began
    std::array<bool, kCodeChannels> used {};       // the last channel is the master
};
// Where the song is, for looking ahead from outside the audio thread.
struct SongPlace { bool running = false; juce::uint32 epoch = 0; int pattern = 0, pos = 0; bool songMode = false; double free = 0, perSecond = 0; std::array<double, kTracks> local {}, shift {}, speed {}; }; // shift: a lane's code clock minus its place in the pattern; speed: its lines for each of the master's
struct CodeCue { int track = 0, clip = 0; double line = 0; }; // line: on the lane's code clock, which never goes back while the song plays
std::vector<CodeCue> cuesAhead (const Song&, const SongPlace&, double seconds);
struct CodeSource
{
    static constexpr int kBlock = 64;
    virtual ~CodeSource() = default;
    // in and out: two channels per track, then two for the master. A channel nobody needs is null.
    // live: the audio input. Pads that code plays go into `hits`, up to maxHits; returns how many.
    struct PadHit { int offset = 0, pad = 0, velocity = 100, track = -1; bool on = true; int pattern = -1, note = 0, inst = -1; float seconds = -1; }; // pattern: not a pad but a note of that pattern, for the channel at place `track` + 1, or its own
    static constexpr int kMaxHits = 128;
    virtual int run (const float* const* in, float* const* out, const float* const* live, const CodeClock&, PadHit* hits) = 0;
    // A drum pad whose sound is code: offset is within the next block.
    virtual void padOn (int /*offset*/, int /*track*/, int /*slot*/, int /*pad*/, float /*level*/, float /*note*/, float /*pan*/) {} virtual void padOff (int /*offset*/, int /*slot*/, int /*pad*/, bool /*cut*/) {}
};

// Plays the library synths, a block of 64 at a time, on the audio thread.
struct SynthHost
{
    static constexpr int kBlock = 64; virtual ~SynthHost() = default;
    virtual void on (int offset, int track, int id, int synth, float note, float level, float pan, const float* values, int n) = 0; virtual void off (int offset, int id) = 0; virtual void kill (int offset, int id) = 0; virtual void set (int id, int synth, int param, float value) = 0;
    virtual void run (float* const* out) = 0;         // two channels per track; one nobody needs is null
};

// A running plug-in. It is always run in blocks of 64 samples, whatever the engine is doing.
struct PluginBox
{
    static constexpr int kBlock = 64; virtual ~PluginBox() = default;
    virtual void midi (int offset, int status, int a, int b) = 0;      // for the next block
    virtual void run (float* l, float* r, double bpm, double beat, bool playing) = 0; // an effect changes them, an instrument fills them
    virtual void set (int knob, float v) = 0; virtual int latency() const = 0; virtual bool listens() const { return false; } // listens: an instrument that wants the live input as well
    int track = -1; int bus = 0; /* not 0: the lane of a drum pad with effects of its own */ std::array<std::atomic<float>, kPlugKnobs> sent {}; // sent: what each knob was last set to, by us or by its own window
};
struct PluginShelf { virtual ~PluginShelf() = default; virtual std::shared_ptr<PluginBox> box (int id) = 0; }; // message thread

struct TrackTap { virtual ~TrackTap() = default; virtual void put (int track, const float* l, const float* r, int n) = 0; virtual void settle (int n, double line) = 0; }; // hears each track after its effects and fader. settle: once for every block, with where the song is by then
class BlockRack; class PatternRack; struct PatNote;
class Engine
{
    std::shared_ptr<Feeder> feeder = Feeder::get(); // first, so that it is there until the last voice has gone
public:
    int gapsFromDisk() const { return diskGaps.load(); } std::atomic<int> diskGaps { 0 }; // how often a sound was not there in time
    bool offline = false; // an export: it waits for the disk
    Engine(); ~Engine();
    void prepare (double rate, int block);
    void setShelf (PluginShelf* s) { shelf = s; }  // message thread; before setSong
    int latencyOf (const Song&) { const juce::ScopedLock bl (buildLock); return lastLatency; } // message thread: of the song last set
    void setSong (SongPtr);                       // message thread
    void process (juce::AudioBuffer<float>& out, const juce::AudioBuffer<float>& in,
                  const juce::MidiBuffer& midi, const HostInfo& host);
    static constexpr int kDirect = 16; std::array<std::array<float*, 2>, kDirect> direct {}; // in a DAW: an output for each of the first tracks, by place, after its fader and effects. Set before process()
    // More keyboards, each with its own place to play: set these before process().
    // Which pad of a rack each key of the controller plays: by channel * 128 + note, -1 for none. It belongs to the controller, not to a rack,
    // so a rack's patterns stay as they are when it changes.
    std::array<std::atomic<int>, 2048> padMap; std::atomic<int> rawHit { -1 }, rawCount { 0 }, rawFrom { -1 }; juce::MidiBuffer padScratch;
    std::atomic<bool> unmatched { true }; /* nobody has matched the pads of a controller yet: they count from 36 up, as pads do from the shop */ std::atomic<int> keysInst { -1 }, keysRack { -1 }, keysBase { 48 }; /* a pad's Keys: this instrument is played across the pads of that rack, a semitone each, from this note up */
    void mapPads (juce::MidiBuffer& hardware, int inst, int from, bool mapped, bool pads = false); // audio thread, before process. pads: it is a pad controller
    struct Player { const juce::MidiBuffer* midi = nullptr; int track = -1, inst = -1; }; std::array<Player, 8> players; int numPlayers = 0; // track -1: the selected one
    std::array<std::atomic<juce::uint32>, kPads> padLit {}; std::atomic<int> heardNote { -1 }, heardCount { 0 }, litSlot { -1 }; // for the rack's lights and for learning pads

    // Commands (any thread)
    std::array<std::atomic<juce::uint8>, kMaxInst * 128> sliceLit {}; // goes up each time a slice is played, by instrument and slice
    void play (double fromLine = 0) { startLine = fromLine; command = 1; }
    void stop() { command = 2; } void fireSignal (int id, float value); /* from another program: any thread but the audio one, one at a time */
    void panic() { panicFlag = true; } std::atomic<int> silenceKey { -1 }; std::atomic<bool> silenceAsked { false }; bool panicNow = false; // a pad, key or knob that stops all sound: kind * 128 + number

    std::atomic<bool> loopBlocks { false }; // the switches over the patterns count: not when a song is exported
    std::atomic<bool> playing { false }, recording { false }, songMode { false }, quantise { true }, metronome { false };
    std::atomic<bool> ringOut { false };              // on Stop, let sent audio finish (used by export)
    std::atomic<int> pickKeys { 0xfff }; std::atomic<bool> pickMove { false }; /* a key for the guitar as a keyboard; all twelve: none */ std::atomic<int> editPattern { 0 }, seqPos { 0 }, midiTrack { 0 }, currentInst { 0 }, recordLatency { 0 };
    std::array<std::atomic<bool>, kTracks> armed {}, monitor {}; // armed: recording goes to the twinlane, not the note lane
    std::array<std::atomic<int>, kTracks> touched {};  // bit per param: a hand is on the knob

    std::array<std::atomic<int>, kMaxInst> listenOn; juce::AudioBuffer<float> plugLive { 2, PluginBox::kBlock }, plugLiveWas { 2, PluginBox::kBlock }; std::array<bool, kTracks> taken {}; // listenOn: the track whose "hear in" feeds an instrument that listens. taken: that track passes its input on to one, and not to the speakers as well
    std::atomic<bool> codeBusy { false }, waiting { false }; // codeBusy: code is playing in time, so Play waits for its next bar
    SongPlace whereNow() { const juce::SpinLock::ScopedLockType l (placeLock); return place; }
    std::array<std::atomic<float>, kLfos> lfoDepth {}, lfoValue {}, lfoPlace {}; // each LFO now: its height, and how far through its cycle
    std::array<std::atomic<int>, 8> heldKeys {};       // effect knobs under a hand, by automation number

    // Sample recorder: raw audio out through a FIFO; the message thread trims and files it.
    enum CaptureSource { fromInput, fromOutput, fromCode, fromPhone }; /* fromPhone does not pass through the engine: see PhoneMic.h */ // fromCode: what code plays into one channel, before its effects and fader
    std::atomic<int> captureChannel { kMaster }; std::atomic<double> captureBeats { 0 }; /* beats: waits for the next multiple of so many on that channel's clock; 0 once it runs */ std::array<std::atomic<int>, kCodeChannels> codeHeard {}; /* samples left of the second after code was last heard there */ void captureCode();
    std::atomic<bool> capturing { false }; std::atomic<int> captureSource { fromInput }, captureActive { fromInput }; // the setting, and what this recording uses
    std::atomic<double> captureLine { -1 }, captureLinc { 0 }; std::atomic<int> capturePattern { 0 };
    int readCapture (std::vector<float>& l, std::vector<float>& r); // message thread; returns frames read

    void setHost (std::shared_ptr<SynthHost>);         // the same for the library synths
    std::unique_ptr<BlockRack> blocks; std::atomic<bool> blockLead { false }; /* steps start some of them, so they need notice */ void useBlocks (bool); /* blocks in other languages than SuperCollider */ void setCode (std::shared_ptr<CodeSource>);        // message thread; null turns it off
    std::unique_ptr<PatternRack> patterns; std::atomic<bool> patternLead { false }; /* some go with the song, so they need notice of its start */
    // Records what patterns play, from the start of a pattern of the song to the end of one. phase: 0 not, 1 from the next start on, 2 it runs.
    struct PatternRecord { std::atomic<int> phase { 0 }, left { 0 }; /* how many of the song's patterns are still to come; less than 0: until it is stopped */ std::atomic<juce::uint32> ids { 0 }, midi { 0 }, notes { 0 }, tape { 0 }; /* which patterns, those of them whose notes are written, and the channels whose notes and whose sound it keeps */ std::atomic<bool> keep { false }, done { false }; } patternRecord; bool tapesPattern (int t) const { return ((patternRecord.tape >> t) & 1) != 0; } // keep: add to the notes that are there
    static constexpr double kCodeLead = 0.2;           // seconds of notice that code gets before the song starts

    void audition (SamplePtr, bool again = false);                         // message thread; null stops it
    std::atomic<float> auditionGain { 0.7f }; std::atomic<bool> auditioning { false }, auditionLoop { false }; std::atomic<double> auditionAt { 0 };

    // Read-outs for the interface
    std::atomic<double> masterLine { 0 }, linesPerSample { 0 }, songLine { 0 }; std::atomic<TrackTap*> trackTap { nullptr }; // songLine: from the start of the song, also when a pattern goes round: then it is the first place of that pattern in the song
    std::array<std::atomic<double>, kTracks> trackLine {}, trackBpm {}, twinLine {};
    std::array<std::atomic<float>, kTracks> level {}; std::array<std::atomic<juce::uint32>, kTracks> strikes {}; /* how many notes and pads it has played (16 bits), the last one and how hard (8 each) */
    std::array<std::atomic<float>, kGroups> groupLevel {}; std::array<std::atomic<float>, kReturns> backLevel {};
    std::atomic<float> masterLevel { 0 }, inputLevel { 0 }; std::array<std::atomic<float>, kCodeChannels> gridLevel {}, codeLevel {}; /* of a channel's level, what comes from its notes and audio and what from its code */ std::array<std::atomic<float>, 2> masterPeak {};
    // The last second or so of the master channel, for the scopes. One writer, any number of readers.
    static constexpr int kTap = 1 << 16; std::array<std::array<std::atomic<float>, kTap>, 2> tap {}; std::atomic<juce::int64> tapped { 0 };
    void dropCode();                                   // message thread: frees a server the audio thread has let go
    std::array<std::array<std::atomic<float>, kParams>, kTracks> live {}; std::array<std::atomic<float>, kTracks> heard {}, guitarLevel {}, guitarLock {}, played {}; /* played: the note that the guitar plays as a keyboard */ // guitarLevel: the loudest since it was last read. guitarLock: how well its PLLs hold on, 0 to 1. heard: the note that the guitar synth hears, as a MIDI number, 0 for none

    bool popNote (NoteEvent&);
    bool popCc (CcEvent&);

    static constexpr int kTakes = kTracks * 3;
    std::array<std::atomic<Take*>, kTakes> takes {};
    void ensureTakes (int needed, int frames);    // message thread, before recording starts
    double sampleRate() const { return rate; }

private:
    struct Shape { bool on = false; float cut = 1, dec = 1, pan = 0, bend = 0, env = 1, z[4] {}; double life = 0; }; // a step's own sound
    // What the commands of the steps have done to the sound of a note column: slides stay until the next note, the rest lasts as long as its command.
    struct ColMod { double bend = 0, target = 0, rate = 0, turn = 0; float vol = 1, arp = 0, wave = 0, dip = 1; int base = 60; bool gliding = false; double semis() const { return bend + arp + wave; } float gain() const { return vol * dip; } void begin (int note, int how) { if (how == 2) { const double by = note - base; bend -= by; target -= by; base = note; return; } *this = {}; base = note; if (how == 1) vol = 0; } // how: 0 a new note, 1 one that comes in from silence, 2 another hit of the same note, which goes on where that was
        bool plain() const { return bend == 0 && arp == 0 && wave == 0 && vol == 1 && dip == 1 && ! gliding; } };
    struct Voice
    {
        bool active = false, looping = false, dying = false;
        int col = -1, note = 0, stage = 0, dir = 1;
        InstPtr inst; const SampleData* data = nullptr; int pad = -1, slot = -1; // data is owned by inst; pad, slot: which pad of which rack
        float attack = 0, decay = 0, sustain = 1, release = 0; int loop = loopOff; bool oneShot = true;
        double pos = 0, inc = 1, start = 0, end = 0, ls = 0, le = 0;
        float gain = 1, env = 0, fade = 1, left = 1, right = 1; const Zone* zone = nullptr; int wait = 0, hold = 0; bool plain = false, streamed = false; float have = 1; StreamWay way; StreamHold tap; /* plain: a sampler instrument from disk. streamed: pos counts what was heard, way says where that is in the sample, tap reads it */ /* zone: of a SoundFont, owned by inst, with its own envelope. wait, hold: samples before it begins, and at the top */ const ColMod* mod = nullptr; float was = 1; // was: the level its commands gave it a moment ago
        juce::int64 age = 0; Shape shape;
        int from = -1; bool points = false, moved = false, entered = false; double ghost = 0; int ghostLeft = 0, ghostLen = 1, ghostDir = 1; // from: its instrument. points: its start, end and loop can be moved while it sounds; moved: they have been. entered: it has reached its loop. ghost: what it leaves behind when it jumps, fading
    };
    const PatternTrack* firePt = nullptr; double fireLine = -1; /* where the track is while it starts notes */ void placePoints (int track, Voice&, const PatternTrack&, double line, bool first) const;
    using Event = NoteMsg; // see NoteFx.h
    struct Split { juce::int64 time; double line; int pattern; };
    struct Tail { bool on = false, dying = false; Clip clip; double line = 0; float fade = 1; }; // a clip still sounding after its pattern ended
    static constexpr int kLibParams = 48; struct LibVoice { int id = 0, inst = -1, col = -1, note = 0, synth = 0; bool active = false, held = false; juce::int64 age = 0; double life = 0; std::array<float, kLibParams> v {}; int pad = -1, plugNote = 0, rack = -1; }; /* rack: which one the pad is in, when the pad plays another instrument */ int viaRack = -1, viaPad = -1;
    // Notes held for an arp or a repeat. Its notes sound in columns of their own, from kArpCol up, so they never meet the grid's.
    struct Arp
    {
        struct Held { int note = 0, vol = 0, col = -1; double left = -1; Step step {}; }; // left: lines until its own length is over, or -1
        bool on = false, live = true, pressed = false; int inst = -1, num = 0, down = 0, pos = 0, turn = 0, made = 0; double next = 0; KeyPlay was; std::array<Held, 16> held; std::array<int, 16> notes {}; std::array<double, 16> off; // off: until each of its columns is let go, or -1
    };
    static constexpr int kArps = 4, kArpCol = 100, kSentCol = 10000; /* a column of another track: this, that track times 1024, and the column */
    Song::Move moveSeen; void followMove(); struct TrackState; void sendNotes (int t); ColMod* modAt (int t, int col); std::array<NoteMsg, 512> sendIn; int routeOf (int inst, int t) const; void moveMods (int t, const PatternTrack&, double line, double lines, int cols = 0); bool canGlide (int t, int c, const Cell&) const; void letGoOf (TrackState&, const ColMod*);
    struct TrackState
    {
        std::array<ColMod, kCols> mods; std::array<short, 760> sentTo = [] { std::array<short, 760> a; a.fill (-1); return a; }(); // sentTo: the track that the last note of a column went to, when its instrument plays elsewhere
        std::array<Arp, kArps> arps; NoteChain notes; bool noteFx = false, noGlide = false;
        double local = 0, scan = 0, linc = 0; // the lane's own clock, in lines
        double twin = 0, twinc = 0;           // the twinlane's, which is the same unless it has its own
        juce::uint32 pass = 0;
        std::array<Event, 512> events; int numEvents = 0;
        std::vector<Voice> voices { (size_t) 96 }; /* one note of a SoundFont may take several */ std::vector<SynthVoice> synths { (size_t) kCols }; SynthVoice guitar; PitchEar ear, keyEar; bool picking = false; int pickedNote = -1, pickedInst = -1, pickedFor = 0; /* keyEar: for the guitar that plays notes */ float wet = 0, dry = 1; /* the guitar synth, what plays it, and how loud it and the clean guitar are now */ std::array<Shape, (size_t) kCols + 1> shapes; std::array<LibVoice, 40> libs; bool libHere = false; float lastPitch = 0; bool everPlayed = false;
        std::array<Cell, kCols> last;
        StripFilter filter; Space space; bool used = false;
        double from = 0; float sendGain = 0; // position and fader at the start of this segment
        float gL = -1, gR = -1; // -1: jump straight to the first value, so an opening hit keeps its attack
        double speed = 1; long speedLine = -1; double codeLines = 0, codeShift = 0; float codeGain = -1, twinGain = 1; int twinAt = -1; bool gridOn = true;
        double run = 0, partScan = 0, partEnd = 1.0e18; /* run: the lane's lines on a clock that goes on where a pattern ends. partEnd: where on it the clip that plays gives way */ struct PartPlay { int row = -1; double start = 0, scan = 0; float gain = 1; } part, partOld; int partWant = kNoPart, partSoon = kNoPart; /* what comes at partEnd */ double partAt = 0; bool partTurn = false, partOn = true;
        long skipLine = -1, partSkip = -1; std::bitset<128> skipNotes, partSkips;
        Take* take = nullptr;
        bool recActive = false;
        std::array<Tail, 12> tails; long lap = 0; int laps = 0; // laps: ends of the lane passed since play
        std::array<Split, 8> splits; int numSplits = 0;
    };

    // ---- the clips of notes and sound in the stacks (see Stack.cpp)
public:
    static constexpr int kNoPart = -2; std::array<std::atomic<int>, kTracks> partAsk {}, partRow, partNext; std::array<std::atomic<double>, kTracks> partPos {}; std::atomic<bool> partsHushed { false }; // which one plays, which one waits, and where the one that plays is
    void askPart (int t, int row, int bars) { partAsk[(size_t) t] = (row + 2) | (bars + 1) << 8; } // message thread. row -1: none. bars: on the next so many bars of its channel, 0 for the next step, -1 at once
private:
    int cueParts (int t, bool turning); void changePart (int t, int row, double start), chasePart (int t, double lines), collectPart (int t, double linc, int n), renderPart (int t, double linc, float* l, float* r, int n), playPart (int t, const StackClip&, double at, double linc, float* l, float* r, int n, float& gain, float to);
    const StackClip* partOf (int t, int row) const { return song->tracks[(size_t) t].code.part (row); } bool notesFromPart (int t) const { const auto* p = partOf (t, tracks[(size_t) t].part.row); return p != nullptr && ! p->sound; }

    void locate (double absLines, int blockSize);
    double laneInc (int t) const;
    std::array<Event, 512> arpIn; void arpeggiate (int t, int n); void noteEffects (int t, int n); void clearArps (bool alsoLive); void stopNow(); void followSpeed (int t); void runCode(); void ownSignals(); struct Own { int taken = -1, beat = -1, bar = -1, play = -1, stop = -1, tempo = -1; std::array<int, kTracks> hit, note; std::array<int, 128> cc; bool on = false; juce::int64 last = -1; float bpm = 0; } own; void startCode (bool now); void applyShape (Shape&, const float* l, const float* r, float* toL, float* toR, int n) const; static void setShape (Shape&, const Step&);
    void segment (juce::AudioBuffer<float>& out, const juce::AudioBuffer<float>& in, const juce::MidiBuffer&, int pos, int n, double endsAt);
    void renderTrack (int t, juce::AudioBuffer<float>& out, const juce::AudioBuffer<float>& in, int pos, int n, double endsAt);
    void collect (int t, const PatternTrack&, int len, double scanEnd, double linc, int n, int cols = 0);
    struct HeldNote { int id = 0, note = 0, lane = 0, track = 0, inst = -1; double left = -1, lines = 0; int pattern = 0, line = -1, delay = 0; }; std::array<HeldNote, 256> heldNotes; int numHeld = 0; std::array<long, kTracks> wiped {}; long takeTurn = 0; void playPatterns (int n, double endsAt), beginPatternTake(), endPatternTake(); bool ownTape (int t) const { return tapesPattern (t) || song->tracks[(size_t) t].recordOwnOutput || song->tracks[(size_t) t].recordCode; }
    void addEvent (int t, Event); void begin (Voice&, const InstPtr&, const SampleData&, const Event&, double startParam);
    void fire (TrackState&, const Event&, float startParam); void attach (Voice&); int gather (Voice&, juce::int64 from, int n, float* l, float* r); void fireFont (TrackState&, const Event&, int inst, const InstPtr&, float startParam); std::array<std::array<juce::uint16, 128>, kMaxInst> fontTurns {}; /* by instrument and key: whose turn it is */
    void renderVoice (Voice&, float* l, float* r, int n, double pitch); void playVoice (Voice&, float* l, float* r, int n, double pitch); // the second one: with what the commands do
    void fireSynth (TrackState&, const Event&, int inst);
    void renderSynths (int t, const PatternTrack&, const juce::AudioBuffer<float>& in, int inPos, float* l, float* r, int n, double line, double linc, float bend);
    void renderClips (int t, int pattern, double local, double linc, float* l, float* r, int n);
    void renderTails (int t, double linc, float* l, float* r, int n);
    void readClip (int t, const Clip&, double line, double linc, float* l, float* r, double* pos, int n); // audio before its gain; pos: how far into the clip each sample is
    double twinInc (int t) const;
    void carry (int t, const Pattern&, double line); // hand clips that run past the end to the tails
    void chaseTails (int t);
    void record (int t, const float* l, const float* r, int n, int len, double linc);
    void beginTake (int t, const Split&, double linc);
    void endTake (int t);
    void buildGraph (Graph&);
    void values (const Node& x, const PatternTrack* pt, double line, float* v) const { values (*x.slot, pt, line, v); } void values (const FxSlot&, const PatternTrack*, double line, float* v) const;
    void returnValues (const Node&, int offset, float* v) const;
    void runLane (int t, const PatternTrack&, float* l, float* r, int offset, int n, double line, double linc, float gainFrom, float gainTo);
    void runBus (const std::vector<Node>&, int chain, float* l, float* r, int offset, int i, int n, float sendGain);
    void renderGroups (juce::AudioBuffer<float>& out, int pos, int n);
    void renderReturns (juce::AudioBuffer<float>& out, int pos, int n);
    bool held (int key) const { for (auto& h : heldKeys) if (h == key) return true; return false; }
    struct LfoState { double lines = 0; float value = 0; bool fresh = true, done = false; std::vector<float> now, depth; bool lit = true; }; std::array<LfoState, kLfos> lfoState; int tick = 0; // now: a value for every 32 samples of this segment
    void runLfos (int n, bool routes), placeLfos (bool started); void applyLfo (int track, int firstKey, int count, float* v) const; // turns v, whose controls are numbered from firstKey
    float busLevel (int key, float level, int offset) const; int lfoTicks = 1; float* fxRear[2] {}; bool fxRearUsed = false; // for the Stereo effect: where the back speakers' share goes
    SongPlace place; juce::SpinLock placeLock;
    int currentPattern() const;
    double master() const { return inc * rate * 60.0 / song->lpb; }

    double rate = 44100;
    SongPtr song, latest; GraphPtr graph, pending;
    juce::CriticalSection buildLock; std::map<int, std::shared_ptr<Device>> devices; std::map<int, std::shared_ptr<NoteStage>> noteStages;
public:
    std::atomic<int> listenTo { 0 }; // the effect whose side-chain is heard
    std::vector<LoopKey> loopKeys; /* message thread; an edit takes them over */ std::atomic<int> pedalHeard { -1 }; std::atomic<bool> pedalLearn { false }; std::atomic<int> pedalChannel { 1 }; juce::AbstractFifo launchFifo { 64 }; std::array<int, 64> launchBuf {}; std::bitset<256> launchDown; bool popLaunch (int& key) { const auto s = launchFifo.read (1); if (s.blockSize1 == 0) return false; key = launchBuf[(size_t) s.startIndex1]; return true; } /* a learned pad was hit: see LaunchKey */ std::atomic<int> partRec { -1 }; /* channel * kClips + row of the clip that what you play goes into */ // the last pedal or key while learning: kind * 128 + number
    void pedals (juce::MidiBuffer&); // audio thread, before process: takes out what belongs to a looper
    std::vector<Graph::Loop> loopers() { const juce::ScopedLock sl (buildLock); return loopList; } void forgetLoops(); void keepLoops (Song&); std::vector<Graph::Loop> loopList; struct Kept { int changes; SamplePtr sound; }; std::map<int, Kept> loopsKept;
    float turnedDown (int slot) { const juce::ScopedLock sl (buildLock); const auto it = devices.find (slot); return it != devices.end() && it->second ? it->second->cut.load() : 1.0f; } // 1 = not at all
private:
    std::vector<std::pair<SamplePtr, std::shared_ptr<const CabIR>>> irs; std::vector<std::shared_ptr<const SynthPlan>> plans;
    SamplePtr clip, nextClip; bool hasNextClip = false; double clipPos = 0;
    static constexpr int kTaps = 24; juce::AudioBuffer<float> tapWork, unheard; /* unheard: a muted channel that still moves the picture */ void earOf (const FxSlot&, int offset, Context&) const; int inOrder (std::array<int, kTracks>&) const; juce::AudioBuffer<float> post, sends[kReturns]; juce::AudioBuffer<float> groupBus[kGroups]; std::array<float, kGroups> groupGain { -1, -1, -1, -1, -1, -1, -1, -1 };
    std::array<float, kReturns> returnGain { -1, -1, -1, -1 };
    juce::AbstractFifo capFifo { 1 << 19 }; juce::AudioBuffer<float> capBuf { 2, 1 << 19 }; bool wasCapturing = false;
    bool hasPending = false;
    juce::SpinLock swapLock;
    std::shared_ptr<TwinPool> twins; std::map<SamplePtr, std::shared_ptr<const std::vector<int>>> hits;
    std::vector<std::shared_ptr<const void>> keep; // stops the audio thread ever freeing memory
    std::vector<std::unique_ptr<Take>> takeStore;

    std::array<TrackState, kTracks> tracks;
    struct Live { int offset, note, velocity, track, inst; bool on; bool made = false; }; std::array<Live, 256> live_; int numLive = 0; // notes played by hand in this segment
    std::array<std::bitset<128>, 9> pedalled; std::array<bool, 9> pedal {}; std::array<std::array<bool, kPads>, kMaxInst> padOn {}; std::array<CodeSource::PadHit, CodeSource::kMaxHits> codeHits; int numCodeHits = 0;
    void gather (int t, int n, double endsAt); void routePads (int t); int padTurn (int slot, int pad, int layers) { return (int) (turns[(size_t) slot][(size_t) pad]++ % (unsigned) layers); } std::array<std::array<unsigned, kPads>, kMaxInst> turns {}; void hitPad (int t, int offset, int slot, int pad, int vel, const Step&, float from = 0, bool backwards = false, int column = -1, int how = 0); void letGo (int offset, int slot, int pad); void readLive (const juce::MidiBuffer&, const juce::AudioBuffer<float>&, int pos, int n);
    double free = 0, absLines = 0, inc = 0; // free = lines since the pattern (or loop) began
    juce::int64 clock = 0; juce::uint32 seed = 1; int segAt = 0; mutable LoopSync loopSync; void timeOf (int offset, Context&) const; std::array<bool, 64> pedalDown {}; juce::MidiBuffer pedalScratch;
    std::atomic<int> command { 0 };
    std::atomic<double> startLine { 0 };
    std::atomic<bool> panicFlag { false };
    bool hostWasPlaying = false;
    double clickPhase = 0, clickEnv = 0, clickFreq = 1000;
    PluginShelf* shelf = nullptr; bool hosting = false; int lastLatency = 0; std::array<std::shared_ptr<Graph::Line>, kTracks> delayLines_; void libOff (int offset, LibVoice&); void libKill (int offset, LibVoice&); void runPlugins();
    std::shared_ptr<SynthHost> synthHost, nextHost; bool hasNextHost = false; unsigned hostBlock = 0; int hostPos = 0, libId = 1 << 24; std::array<int, kMaxInst * kPads> padOwner {}; juce::AudioBuffer<float> padWork { 2, 64 }; int padBusOf (int slot, int pad) const { for (size_t i = 0; i < graph->pads.size(); ++i) if (graph->pads[i].slot == slot && graph->pads[i].pad == pad) return (int) i; return -1; } /* padOwner: the track + 1 a pad was last played on */ juce::AudioBuffer<float> hostOut { (kTracks + kPadBuses) * 2, SynthHost::kBlock }; int hostAt (int offset) const { return std::min (SynthHost::kBlock - 1, hostPos + offset); }
    void fireLib (int t, const Event&, int inst, const LibPatch&, float note, float level, float pan, int pad = -1); void renderLibs (int t, const PatternTrack&, float* l, float* r, int n, double line, double linc); void letLibsGo (TrackState&, bool now); float libValue (const Instrument&, int inst, int param, const PatternTrack*, double line) const;
    std::shared_ptr<CodeSource> code, nextCode; bool hasNextCode = false, blocksOn = false; std::shared_ptr<CodeSource> codeSet; CodeClock codeClock; int codePos = 0, lead = 0; double masterLines = 0; float masterGain = -1, masterCode = -1;
    std::array<std::array<float, 2>, kCodeChannels> parts {}; void shareLevel (int channel, float total); void renderMaster (juce::AudioBuffer<float>& out, int pos, int n); void mixCode (int channel, float& gain, float to, float* l, float* r, int n, float* tapeL = nullptr, float* tapeR = nullptr);
    juce::AudioBuffer<float> codeIn { kCodeChannels * 2, CodeSource::kBlock }, codeWas { kCodeChannels * 2, CodeSource::kBlock }, codeOut { kCodeChannels * 2, CodeSource::kBlock }, codeLive { 2, CodeSource::kBlock }, codeLiveWas { 2, CodeSource::kBlock };
    juce::AudioBuffer<float> work, guitarIn, twinFade; bool guitarOn = false; int guitarInst = -1, guitarAt = 0; const float* guitarLive[2] {}; float mixTo[2] {}; // of the track that is being rendered: the clean guitar, and the instrument that listens to it
    void renderGuitar (int t, const PatternTrack&, float* l, float* r, int at, int n, double line, double linc, float lean); void synthKnobs (int t, const PatternTrack&, const SynthPlan&, int inst, double line, SynthKnobs&);
  

    juce::AbstractFifo noteFifo { 4096 }, ccFifo { 512 }, sigFifo { 256 }; std::array<std::pair<int, float>, 256> sigBuf;
    std::array<NoteEvent, 4096> noteBuf; void say (const NoteEvent&); std::array<CcEvent, 512> ccBuf;
};

// Offline rendering, used for bouncing and export.
std::function<std::shared_ptr<PluginShelf> (const Song&, double rate)>& offlineShelf(); // copies of the song's plug-ins for an export
juce::AudioBuffer<float> renderOffline (SongPtr, double rate, bool songMode, int pattern, juce::int64 frames, juce::int64 tail = 0, int channels = 2, TrackTap* = nullptr); // 6 channels: 5.1
bool usesPlugins (const Song&); bool usesTails (const Song&);
double songLines (const Song&);
double samplesPerLine (const Song&, double rate);
struct Bounce { juce::AudioBuffer<float> audio; std::shared_ptr<std::vector<Clip::Warp>> warp; };
void stayHome (Song&); // every instrument plays where its notes stand
Bounce bounceTriggers (const Song&, int pattern, int track, double rate); // dry, one pass of the lane
} // namespace tl
