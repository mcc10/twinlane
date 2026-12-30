#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include <complex>
#include <map>
#include <memory>
#include <vector>

// The song model. The message thread edits it; the audio thread only ever sees
// immutable snapshots (shared_ptr<const Song>), so nothing here needs a lock.
#include "Lfo.h"
namespace tl
{
constexpr int kTracks = 32, kMaster = kTracks, kCodeChannels = kTracks + 1, kCols = 16, kMaxInst = 64, kSliceBase = 36;
constexpr int kEmpty = -1, kOff = -2;

enum Param { pVolume, pPan, pCutoff, pReso, pPitch, pStart, pTempo, pWidth, pSurround, pCode, pGuitar, kParams }; // the lane strip; saved by number
// Everything that can be automated has one number: a strip knob is its Param, and
// knob k of effect slot id is 1000 + id * 8 + k.
constexpr int kMix = 7;
inline int fxKey (int id, int knob) { return 1000 + id * 8 + knob; }
// Knob k of module m in instrument i is kSynBase + i * 256 + m * 8 + k.
constexpr int kSynBase = 1000000;
inline int synKey (int inst, int mod, int knob) { return kSynBase + inst * 256 + mod * 8 + knob; }
inline bool isSynKey (int key) { return key >= kSynBase; }
inline int synInst (int key) { return (key - kSynBase) / 256; }
inline int synMod (int key) { return (key - kSynBase) % 256 / 8; }
inline int synKnob (int key) { return (key - kSynBase) % 8; }
inline bool isFxKey (int key) { return key >= 1000 && key < kSynBase; }
inline int fxIdOf (int key) { return (key - 1000) / 8; }
inline int fxKnobOf (int key) { return (key - 1000) % 8; }

inline const char* paramName (int p)
{
    static const char* n[] = { "Volume", "Pan", "Cutoff", "Reso", "Pitch", "Start", "Tempo", "Width", "Surround", "Code", "Guitar synth" };
    return n[p];
}
inline float paramDefault (int p)
{
    static const float d[] = { 0.8f, 0.5f, 1.0f, 0.0f, 0.5f, 0.0f, 0.5f, 0.5f, 0.0f, 0.8f, 0.5f };
    return d[p];
}

// The Tempo control bends a lane's own clock from a quarter speed to four times speed.
inline double tempoScale (float v) { return std::pow (2.0, (v - 0.5) * 4.0); }
// Delay times are lengths on the lane, so echoes stay in time with the lane's own clock.
inline double delayLines (float v)
{
    static const double steps[] = { 0.25, 0.5, 1, 1.5, 2, 3, 4, 6, 8, 12, 16 };
    return steps[juce::jlimit (0, 10, (int) (v * 11.0f))];
}
inline juce::String paramText (int p, float v)
{
    switch (p)
    {
        case pVolume: case pCode: return v < 0.001f ? "-inf" : juce::String (40.0f * std::log10 (v / 0.8f), 1) + " dB";
        case pPan:    { int x = juce::roundToInt ((v - 0.5f) * 200); return x == 0 ? "C" : (x < 0 ? "L" : "R") + juce::String (std::abs (x)); }
        case pCutoff: { float f = 20.0f * std::pow (1000.0f, v); return f >= 1000 ? juce::String (f / 1000, 1) + " k" : juce::String ((int) f) + " Hz"; }
        case pReso:   return juce::String (juce::roundToInt (v * 100)) + "%";
        case pPitch:  return juce::String ((v - 0.5f) * 48.0f, 1) + " st";
        case pWidth: return v < 0.005f ? juce::String ("Mono") : juce::String (juce::roundToInt (v * 200)) + "%";
        case pSurround: return v < 0.005f ? juce::String ("Front") : v > 0.995f ? juce::String ("Behind") : juce::String (juce::roundToInt (v * 100)) + "%";
        case pGuitar: return v < 0.005f ? juce::String ("clean") : v > 0.995f ? juce::String ("synth") : juce::String (juce::roundToInt (v * 100)) + "% synth";
        case pTempo:  return "x" + juce::String (tempoScale (v), 2);
        default:      return juce::String (juce::roundToInt (v * 100)) + "%";
    }
}

struct Stream; // see Stream.h
struct SampleData
{
    juce::AudioBuffer<float> audio;
    double rate = 44100;
    juce::String name;
    std::vector<std::pair<float, float>> peaks; // min/max per 64 frames, for drawing

    std::shared_ptr<const Stream> stream; int whole = 0; juce::String file; // stream: only the beginning is in memory, of `whole` frames. file: where it was loaded from, if it is unchanged

    int length() const { return audio.getNumSamples(); } int frames() const { return whole > 0 ? whole : length(); }
    void buildPeaks()
    {
        const int n = length(), ch = audio.getNumChannels();
        peaks.assign ((size_t) (n / 64 + 1), { 0.0f, 0.0f });
        for (int c = 0; c < ch; ++c)
        {
            auto* d = audio.getReadPointer (c);
            for (int i = 0; i < n; ++i)
            {
                auto& p = peaks[(size_t) (i >> 6)];
                p.first = std::min (p.first, d[i]);
                p.second = std::max (p.second, d[i]);
            }
        }
    }
    std::pair<float, float> range (double from, double to) const
    {
        std::pair<float, float> r { 0.0f, 0.0f };
        const int a = juce::jlimit (0, (int) peaks.size(), (int) from >> 6);
        const int b = juce::jlimit (a, (int) peaks.size(), std::max (((int) to >> 6), a + 1));
        for (int i = a; i < b; ++i) { r.first = std::min (r.first, peaks[(size_t) i].first); r.second = std::max (r.second, peaks[(size_t) i].second); }
        return r;
    }
};
using SamplePtr = std::shared_ptr<const SampleData>;

// What one step can do to its own note, and to the lane.
struct Step
{
    float prob = 1;              // chance that it plays
    float len = 0;               // lines until it is let go; 0 = until the next note or OFF
    float cut = 1, dec = 1;      // its own low-pass, and how fast it dies away; 1 leaves both alone
    float pan = 0, bend = 0;     // -1..1, and semitones
    float speed = 0;             // from here on the lane runs at this times its tempo, until its pattern restarts; 0 = no change
    bool shaped() const { return len > 0 || cut < 1 || dec < 1 || pan != 0 || bend != 0; }
    bool plain() const { return ! shaped() && prob >= 1 && speed <= 0; }
};
struct Cell
{
    int note = kEmpty, inst = -1, vol = -1, delay = 0; // vol 0..127, delay in 256ths of a line
    Step step {};
    bool empty() const { return note == kEmpty && inst < 0 && vol < 0 && delay == 0 && step.plain(); }
};
inline double decaySeconds (float d) { return 0.02 * std::pow (200.0, d); }

// S offset | R hits per line | Y probability | C cut at xx/256 | B backwards
// A step has room for two commands. The letters are Renoise's where it has the same one.
struct Fx
{
    char cmd = 0; int val = 0; char cmd2 = 0; int val2 = 0;
    int get (char c) const { return cmd == c ? val : cmd2 == c ? val2 : -1; } // its number, or -1 when it is not here
    bool any() const { return cmd != 0 || cmd2 != 0; }
};
constexpr const char* kFxLetters = "RSBCYAUDGVTIO";
// Rxy: y hits in the step (0 stands for 16), and x how their loudness goes: 1 to 7 fade out, 9 to F fade in, 0 and 8 leave it.
struct Retrig
{
    int hits = 1; float step = 1; bool rising = false, on = false;
    explicit Retrig (const Fx& f) { const int v = f.get ('R'); if (v <= 0) return; static const float by[] = { 1, 0.94f, 0.88f, 0.8f, 0.71f, 0.62f, 0.5f, 0.35f }; on = true; hits = (v & 15) == 0 ? 16 : v & 15; const int x = (v >> 4) & 15; rising = x > 8; step = by[x & 7]; }
    int volume (int vol, int hit, bool goesOn) const { if (step == 1) return vol; return juce::jlimit (1, 127, juce::roundToInt ((float) (vol < 0 ? 127 : vol) * std::pow (step, (float) (rising ? hits - 1 - hit : hit + (goesOn ? 1 : 0))))); } // goesOn: it repeats the note of an earlier step, and fades on from there
};
struct FxInfo { char cmd; const char* name; const char* about; std::vector<int> tries; const char* first = nullptr; const char* second = nullptr; }; // first, second: what its two digits are, when they are two settings // for the guide; see CommandsView.cpp
const std::vector<FxInfo>& fxInfos(); juce::String fxSays (char cmd, int val); // what one does, in words

// A piece of audio on an audio lane. It is anchored to lines and remembers how many
// samples it had per line, so it stays on the grid (tape style) if the tempo moves.
struct Clip
{
    double startLine = 0, samplesPerLine = 1;
    SamplePtr sample;
    int offset = 0, length = 0;
    float gain = 1;

    // Only for audio recorded while the lane's tempo was moving: line -> frame, both
    // counted from the start of the original take, which began at `origin`.
    struct Warp { double line, frame; };
    std::shared_ptr<const std::vector<Warp>> warp;
    double origin = 0;

    double frameAt (double line) const // frame inside the sample
    {
        if (! warp) return offset + (line - startLine) * samplesPerLine;
        const double x = line - origin;
        if (x < 0) return -1;
        auto hi = std::upper_bound (warp->begin() + 1, warp->end() - 1, x, [] (double l, const Warp& w) { return l < w.line; });
        auto lo = hi - 1;
        return lo->frame + (x - lo->line) * (hi->frame - lo->frame) / std::max (1.0e-9, hi->line - lo->line);
    }
    double lineAt (double frame) const
    {
        if (! warp) return startLine + (frame - offset) / samplesPerLine;
        auto hi = std::upper_bound (warp->begin() + 1, warp->end() - 1, frame, [] (double f, const Warp& w) { return f < w.frame; });
        auto lo = hi - 1;
        return origin + lo->line + (frame - lo->frame) * (hi->line - lo->line) / std::max (1.0e-9, hi->frame - lo->frame);
    }
    double endLine() const { return lineAt (offset + length); }

    // How it is edited. The fades are in frames of the file.
    int fadeIn = 0, fadeOut = 0;
    float pitch = 0;        // semitones; the length stays as it is
    bool mute = false;
    int id = 0;             // for the selection on the screen; every clip gets its own (see settleTwins)
    double speed = 0;       // on a twinlane that stays the same whatever the tempo: how fast it plays, 1 = as recorded. 0 = not on such a lane
};

// What happens to audio when it has to play faster or slower than it was recorded.
enum { stTape, stSmooth, stDrums, kStretches };

struct Point { double line = 0; float v = 0; };
using Curve = std::vector<Point>;

inline float evalCurve (const Curve& c, double line)
{
    if (line <= c.front().line) return c.front().v;
    if (line >= c.back().line) return c.back().v;
    auto hi = std::upper_bound (c.begin(), c.end(), line, [] (double l, const Point& p) { return l < p.line; });
    auto lo = hi - 1;
    const double w = hi->line - lo->line;
    return w <= 0 ? hi->v : (float) (lo->v + (hi->v - lo->v) * (line - lo->line) / w);
}
// Replace everything in [from, to] with one point at `to`.
inline void writeCurve (Curve& c, double from, double to, float v)
{
    c.erase (std::remove_if (c.begin(), c.end(), [&] (const Point& p) { return p.line >= from && p.line <= to; }), c.end());
    auto at = std::upper_bound (c.begin(), c.end(), to, [] (double l, const Point& p) { return l < p.line; });
    c.insert (at, { to, v });
}

struct CurveSet : std::map<int, Curve>
{
    using std::map<int, Curve>::operator[];
    const Curve& operator[] (int key) const { static const Curve none; const auto it = find (key); return it == end() ? none : it->second; }
    bool hasFx() const { const auto it = lower_bound (1000); return it != end() && isFxKey (it->first); }
    bool hasSynth() const { return ! empty() && isSynKey (rbegin()->first); }
};

struct CodeStep { int line = 0, clip = 0; }; // the code lane: starts a clip, or with -1 stops the one that runs
struct PatternTrack
{
    std::vector<Cell> cells; // lines * kCols
    std::vector<Fx> fx;      // one per line
    std::vector<Clip> clips;
    CurveSet curves;         // by automation number
    bool noNotes = false, noTwin = false, noCode = false; // muted in this pattern only
    std::vector<CodeStep> code; // in no order, one per line at most
    const CodeStep* codeAt (int line) const { for (auto& c : code) if (c.line == line) return &c; return nullptr; }
    void setCode (int line, int clip) { clearCode (line); code.push_back ({ line, clip }); }
    void clearCode (int line) { std::erase_if (code, [line] (auto& c) { return c.line == line; }); }

    Cell& cell (int line, int col) { return cells[(size_t) (line * kCols + col)]; }
    const Cell& cell (int line, int col) const { return cells[(size_t) (line * kCols + col)]; }
    std::array<int, kCols> loop {}; // a note column may go round by itself after so many steps; 0: with the pattern
    int source (int line, int col) const { const int n = loop[(size_t) col]; return n > 0 ? line % n : line; } const Cell& played (int line, int col) const { return cell (source (line, col), col); } bool loops() const { for (int n : loop) if (n > 0) return true; return false; }

    // Where a played note goes on a line: a free column, or over the same note at the same moment. 'cols' itself means the track needs one more.
    int columnFor (int line, int note, int delay, int cols) const
    {
        for (int c = 0; c < cols; ++c) if (cell (line, c).note == note && std::abs (cell (line, c).delay - delay) < 48) return c;
        for (int c = 0; c < cols; ++c) if (cell (line, c).note == kEmpty) return c;
        return std::min (cols, kCols - 1);
    }

    // A speed set on a step: the first column that has one.
    float speedOn (int line) const { for (int c = 0; c < kCols; ++c) if (const float v = cell (line, c).step.speed; v > 0) return v; return 0; }
    bool hasSpeed() const { for (auto& c : cells) if (c.step.speed > 0) return true; return false; }
    double speedAt (int line) const { for (int l = std::min (line, (int) fx.size() - 1); l >= 0; --l) if (const float v = speedOn (l); v > 0) return v; return 1; }

    // Lay a clip over whatever is there, keeping the parts it does not cover.
    void overlay (const Clip& n)
    {
        std::vector<Clip> out;
        for (auto& o : clips)
        {
            if (o.endLine() <= n.startLine || o.startLine >= n.endLine()) { out.push_back (o); continue; }
            if (o.startLine < n.startLine)
            {
                auto l = o; l.length = (int) (o.frameAt (n.startLine) - o.offset + 1.0e-6);
                if (l.length > 256) out.push_back (l);
            }
            if (o.endLine() > n.endLine())
            {
                auto r = o; const int cut = (int) std::ceil (o.frameAt (n.endLine()) - o.offset - 1.0e-6);
                r.offset += cut; r.length -= cut; r.startLine = o.lineAt (r.offset);
                if (r.length > 256) out.push_back (r);
            }
        }
        out.push_back (n);
        clips = std::move (out);
    }
};

struct Pattern
{
    int lines = 64, bar = 0; // bar: steps in a bar on paper, 0 as the whole song
    std::array<PatternTrack, kTracks> tracks;
    explicit Pattern (int n = 64) { resize (n); }
    void resize (int n)
    {
        lines = juce::jlimit (1, 512, n);
        for (auto& t : tracks) { t.cells.resize ((size_t) (lines * kCols)); t.fx.resize ((size_t) lines); }
    }
};
using PatternPtr = std::shared_ptr<const Pattern>;

// ---- Modular synth patch (see Synth.h) ----
enum ModType { mKeys, mOut, mOsc, mNoise, mAudioIn, mString, mMixer, mFilter, mShaper, mRing, mEnv, mLfo, mVca, mPll, kModTypes }; // saved by number
constexpr int kMaxModules = 24;
struct SynthModule { int type = 0, id = 0; std::array<float, 6> v {}; int num = 0; };   // id 0..23, fixed for the module's life
struct SynthCable { int from = 0, out = 0, to = 0, in = 0; float amount = 1; }; // up to 4 cables add up at an input
struct SynthPatch
{
    std::vector<SynthModule> modules; std::vector<SynthCable> cables;
    SynthModule* find (int id) { for (auto& m : modules) if (m.id == id) return &m; return nullptr; }
    const SynthModule* find (int id) const { return const_cast<SynthPatch*> (this)->find (id); }
    void number() // gives new modules the lowest free number of their kind: osc1, osc2...
    {
        for (auto& m : modules) if (m.num <= 0) { int n = 1; while (std::any_of (modules.begin(), modules.end(), [&] (auto& x) { return x.type == m.type && x.num == n; })) ++n; m.num = n; }
    }
    int freeId() const { for (int i = 0; i < kMaxModules; ++i) if (find (i) == nullptr) return i; return -1; }
};

// A library synth and where its settings are, 0 to 1 each (see SynthLibrary.h).
struct LibPatch { juce::String name; int index = 0; std::vector<float> v; };

// A VST3 plug-in from elsewhere. The song keeps what it is, its saved state, and which of its many
// parameters sit on knobs, where they can be automated. The running copy is made by Plugins.cpp.
constexpr int kPlugKnobs = 15; inline int plugSlot (int knob) { return knob < 7 ? knob : knob + 1; } // knob 7 of an effect is its Mix
struct PluginRef { juce::String name, maker, xml, state; struct Knob { juce::String id, name; }; std::vector<Knob> knobs; };

// A key zone of a multisample: notes lo..hi play this sample, tuned from root. The rest is for SoundFonts and SFZ (see Font.h), where one
// note may start several zones at once: the two sides of a stereo sound, or layers. Times are in seconds, places in frames of the sample.
// What a SoundFont lets the strength of a note, or its key, do to a zone. from, scale: sources as the file numbers them.
struct ZoneMod
{
    enum To { loudness, brightness, attack, decay, release }; int to = loudness, from = 2, scale = 0; float amount = 0; // loudness: tenths of a dB quieter. brightness: cents. The rest: 1200ths of a doubling
    static bool known (int s) { return (s & 0x80) == 0 && ((s & 0x7f) == 2 || (s & 0x7f) == 3) && (s >> 10) < 4; } // the others are wheels and pedals
    static float value (int s, int note, int vel)
    {
        float x = (float) ((s & 0x7f) == 2 ? vel : note) / 127.0f; if (s & 0x100) x = 1 - x; const int kind = s >> 10; auto concave = [] (float y) { return y >= 1 ? 1.0f : std::min (1.0f, -0.41667f * std::log10 (1 - y)); };
        auto curve = [&] (float y) { return kind == 1 ? concave (y) : kind == 2 ? 1 - concave (1 - y) : kind == 3 ? (y >= 0.5f ? 1.0f : 0.0f) : y; }; if ((s & 0x200) == 0) return curve (x); if (kind == 0 || kind == 3) return 2 * curve (x) - 1; return x >= 0.5f ? curve (2 * x - 1) : -curve (1 - 2 * x);
    }
    float at (int note, int vel) const { return amount * value (from, note, vel) * (scale != 0 ? value (scale, note, vel) : 1.0f); }
};
struct Zone
{
    int lo = 0, hi = 127, root = 60; SamplePtr sample;
    int loVel = 0, hiVel = 127; float loRand = 0, hiRand = 1; int turns = 1, turn = 0; // turns: how many take turns on a key, and which of them this is
    float cents = 0, perKey = 100, velocity = 1, left = 1, right = 1, cut = 1; // perKey: cents from one key to the next. velocity: how much it acts on the level. cut: a low-pass, 1 = none
    int start = 0, end = 0, loop = 0, loopStart = 0, loopEnd = 0; bool untilRelease = false, oneShot = false; // untilRelease: letting go of the key ends the loop
    float delay = 0, attack = 0, hold = 0, decay = 0, sustain = 1, release = 0, holdPerKey = 0, decayPerKey = 0; // decay and release: how long it takes to fall by 100 dB. perKey: in octaves of time, from key 60
    int group = 0, offBy = 0; bool offSlowly = false; std::vector<ZoneMod> mods; // a note of a group cuts what sounds and has that number as offBy
};
// Where the zones of a SoundFont or SFZ instrument come from. A song keeps this, never the samples.
struct FontRef { juce::String file, preset; int bank = -1, program = -1; juce::String says; bool missing = false; bool onDisk() const { return bank == kOnDisk; } static constexpr int kOnDisk = -2; }; // on disk: a sampler instrument whose sound file is read while it plays // says: what was loaded, or what is wrong. missing: it could not be loaded

// The drum rack: 64 pads in four banks, laid out for an MPD226.
constexpr int kPads = 64;
enum PadMode { padOneShot, padGate, padToggle };
enum PadPlays { padSample, padSynth, padBoth };
constexpr size_t kPadLayers = 16; // a pad you fill yourself takes four; a loaded kit may bring more
struct Pad
{
    juce::String name; SamplePtr sample;
    int mode = padOneShot, choke = 0;     // pads with the same choke number (1-8) cut each other off
    int out = -1;                         // the track it plays on, by place; -1 = the rack's own
    bool loop = false, reverse = false;
    float level = 0.8f, pitch = 0, pan = 0, attack = 0, release = 0.02f; // pitch in semitones, pan -1..1
    double start = 0, end = 1;
    struct Layer { SamplePtr sample; juce::String name; float level = 0.8f, pitch = 0; }; std::vector<Layer> more; int layering = 0; // more samples: 0 all together, 1 by how hard it is hit, 2 taking turns, 3 at random, 4 by how hard, now and then the one beside it
    // Besides its sample a pad can play a synth: one from the library, or SuperCollider code of its own.
    int plays = padSample; std::shared_ptr<const LibPatch> lib; bool useCode = false; juce::String code; int via = -1; /* the instrument of the song that this pad plays: Csound, Pd or a plug-in */ int keys = -1; // keys: the instrument that plays this pad across the keyboard
    bool synthOn() const { return plays != padSample && (via >= 0 || (useCode ? code.isNotEmpty() : lib != nullptr)); } bool sampleOn() const { return plays != padSynth && sample != nullptr; } bool sounds() const { return synthOn() || sampleOn(); }
};
struct Rack
{
    std::array<Pad, kPads> pads; std::array<int, kPads> notes; int home = 0; // home: the track that code plays it on
    Rack() { for (int i = 0; i < kPads; ++i) notes[(size_t) i] = 36 + i; }   // four banks of sixteen, upwards from C2; "Learn pads" sets anything else
    void fillNotes() { for (int i = 0; i < kPads; ++i) if (notes[(size_t) i] < 0) for (int n = 36; n < 128; ++n) if (padFor (n) < 0) { notes[(size_t) i] = n; break; } } // every pad has a number of its own in the patterns
    int padFor (int note) const { for (int i = 0; i < kPads; ++i) if (notes[(size_t) i] == note) return i; return -1; }
};

enum LoopMode { loopOff, loopForward, loopPingPong };
// What an instrument does with keys that are held down. Repeat is for keys only; an arp can take the grid's notes as well.
enum KeyMode { keysNormal, keysRepeat, keysArp };
enum ArpOrder { arpUp, arpDown, arpUpDown, arpPlayed, arpRandom, arpTogether, kArpOrders };
struct KeyPlay
{
    int mode = keysNormal, order = arpUp, octaves = 1, chord = 0; bool grid = false, latch = false, free = false; // free: a speed in notes a second, not in time
    double steps = 1; float hz = 8, gate = 0.6f; // steps: from one note to the next, on the track's own clock. gate: how much of that it sounds
    bool operator== (const KeyPlay&) const = default;
};
struct ArpChord { const char* name; std::array<int, 5> up; int count; }; // semitones added above every key
inline const std::array<ArpChord, 14>& arpChords()
{
    static const std::array<ArpChord, 14> c { { { "Only the keys I hold", { 0 }, 1 }, { "Fifth", { 0, 7 }, 2 }, { "Major", { 0, 4, 7 }, 3 }, { "Minor", { 0, 3, 7 }, 3 }, { "Sus 2", { 0, 2, 7 }, 3 }, { "Sus 4", { 0, 5, 7 }, 3 }, { "Diminished", { 0, 3, 6 }, 3 },
        { "Major 7", { 0, 4, 7, 11 }, 4 }, { "Minor 7", { 0, 3, 7, 10 }, 4 }, { "Dominant 7", { 0, 4, 7, 10 }, 4 }, { "Half diminished", { 0, 3, 6, 10 }, 4 }, { "Minor major 7", { 0, 3, 7, 11 }, 4 }, { "Major 9", { 0, 4, 7, 11, 14 }, 5 }, { "Minor 9", { 0, 3, 7, 10, 14 }, 5 } } };
    return c;
}
struct Instrument
{
    juce::String name;
    SamplePtr sample;
    std::shared_ptr<const SynthPatch> synth;   // set: this is a synth, and the sample settings are unused
    std::shared_ptr<const LibPatch> lib;       // set: a synth from the SuperCollider library
    std::shared_ptr<const PluginRef> plugin;   // set: a plug-in instrument; plugId names its running copy, plugV holds its knobs
    int plugId = 0; std::array<float, kPlugKnobs> plugV {};
    std::shared_ptr<const Rack> rack;          // set: a drum rack
    std::shared_ptr<const std::vector<Zone>> zones; // set: a multisample
    std::shared_ptr<const FontRef> font;       // set: its zones are a preset of a SoundFont, or an SFZ file
    int fromRack = -1;                         // made with a pad's Keys button: the rack to go back to
    KeyPlay keys;
    int out = -1;                              // the track it plays on, by place, wherever its notes stand; -1: their own, and for keys the selected one
    bool piano = false;                        // the built-in piano: saved by name, not by its samples
    int root = 60, loop = loopOff;
    double start = 0, end = 1, loopStart = 0, loopEnd = 1; // fractions of the sample
    float gain = 0.8f, fine = 0, attack = 0, decay = 0.2f, sustain = 1, release = 0.05f;
    bool reverse = false, oneShot = true;
    // A loop never ends by itself, so letting go of the key must stop it even with One-shot on.
    bool stopsOnRelease() const { return synth || zones || rack || lib || ! oneShot || (loop != loopOff && slices.empty() && ! reverse); }
    std::vector<int> slices; // start frames; slice n plays from MIDI note 36 + n
};
using InstPtr = std::shared_ptr<const Instrument>;

// The places in a sample, as controls like any other: where it starts and ends and where its loop does, for a sample instrument (which: 0 start, 1 end,
// 2 loop start, 3 loop end) and for the pads of a rack (0 and 1). Numbered among the instrument's settings.
constexpr int kPointMod = 31;
inline int pointKey (int inst, int which) { return synKey (inst, kPointMod, which); }
inline int routeKey (int inst) { return synKey (inst, kPointMod, 5); } inline bool isRouteKey (int key) { return isSynKey (key) && synMod (key) == kPointMod && synKnob (key) == 5; } // the track it plays on as a control: 0 none, then the first channel, the second...
inline float routeValue (int pos) { return (float) (pos + 1) / (float) kTracks; } inline int routePos (float v) { return juce::roundToInt (v * (float) kTracks) - 1; }
inline int padPointKey (int inst, int pad, int which) { return synKey (inst, pad / 4, pad % 4 * 2 + which); }
// Where a slot is once the instrument in `from` went to `to`; those between make room.
inline int movedSlot (int i, int from, int to) { return i < 0 || i >= kMaxInst ? i : i == from ? to : from < to && i > from && i <= to ? i - 1 : from > to && i >= to && i < from ? i + 1 : i; }
struct Points { int inst = -1, pad = -1, which = 0; explicit operator bool() const { return inst >= 0; } };
inline Points pointsOf (const std::vector<InstPtr>& all, int key)
{
    if (! isSynKey (key)) return {}; const int i = synInst (key), m = synMod (key), k = synKnob (key); if (i >= (int) all.size() || ! all[(size_t) i]) return {}; const auto& x = *all[(size_t) i];
    if (x.rack) { const int pad = m * 4 + k / 2; return m < kPads / 4 && x.rack->pads[(size_t) pad].sample ? Points { i, pad, k % 2 } : Points(); }
    return m == kPointMod && k < 4 && x.sample && ! x.synth && ! x.lib && ! x.plugin && ! x.zones ? Points { i, -1, k } : Points();
}
inline double pointAt (const Instrument& x, const Points& q) { if (q.pad >= 0) { const auto& p = x.rack->pads[(size_t) q.pad]; return q.which ? p.end : p.start; } return q.which == 0 ? x.start : q.which == 1 ? x.end : q.which == 2 ? x.loopStart : x.loopEnd; }

// ---- Effect chains: a lane has a main chain and two parallel paths; four returns are shared by all lanes.
enum FxType { fxDrive, fxCrush, fxFilter, fxEq, fxComp, fxChop, fxChorus, fxPhaser, fxDelay, fxReverb, fxCab, fxSend, fxReturn, fxEq10, fxPlugin, fxStereo, fxTune, fxLimit, fxMax,
              fxAmp, fxFuzz, fxWah, fxOctaver, fxRotary, fxVibe, fxSpring, fxPlate, fxHall, fxShimmer, fxTape, fxGate, fxPunch, fxBands, fxFlanger, fxHarmony, fxAnalog, fxShift, /* from Faust/make.py, in its order */ fxLooper, kFxTypes }; // saved by number, so add new ones at the end
// Effects on notes, in a chain of their own before the instrument (see NoteFx.h). Also saved by number.
enum NoteFxType { kNoteFx = 200, nfTranspose = kNoteFx, nfScale, nfChord, nfOwnChord, nfArp, nfEcho, nfHuman, nfVelocity, nfLength, nfRange, nfLatch, nfEnd }; constexpr int kNoteFxTypes = nfEnd - kNoteFx, kNoteChain = -1; inline bool isNoteFx (int type) { return type >= kNoteFx && type < nfEnd; }
// An effect has 8 settings, or up to 40; a big one takes several ids in a row so each setting keeps its own automation number.
constexpr int kFxKnobs = 40, kEqBands = 10; inline int fxIds (int type) { return type == fxEq10 ? 5 : type == fxPlugin ? 2 : type == nfArp ? 3 : 1; }
enum { eqOut = 0, eqLowType = 1, eqHighType = 2, eqGain = 8, eqFreq = 18, eqWidth = 28 }; // the 10-band EQ: each of the last three plus the band
// The kind of filter on each band. The two end bands began with settings of their own (1 and 2), which still count until a kind is chosen;
// two of the middle bands share a number.
enum EqKind { eqBell, eqLowShelf, eqHighShelf, eqLowCut, eqHighCut, eqNotch, kEqKinds };
inline int eqKind (const float* v, int b)
{
    if (b == 0 || b == kEqBands - 1) { const float x = v[b == 0 ? 38 : 39]; if (x > 0) return juce::jlimit (0, kEqKinds - 1, (int) (x * 7) - 1); const int old = juce::jlimit (0, 2, (int) (v[b == 0 ? eqLowType : eqHighType] * 3)); return old == 1 ? eqBell : old == 0 ? (b == 0 ? eqLowShelf : eqHighShelf) : (b == 0 ? eqLowCut : eqHighCut); }
    const int code = juce::jlimit (0, 35, (int) (v[3 + (b - 1) / 2] * 36)); return (b - 1) % 2 ? code / 6 : code % 6;
}
inline void setEqKind (float* v, int b, int kind)
{
    if (b == 0 || b == kEqBands - 1) { v[b == 0 ? 38 : 39] = ((float) kind + 1.5f) / 7; return; } const int other = eqKind (v, (b - 1) % 2 ? b - 1 : b + 1), code = (b - 1) % 2 ? kind * 6 + other : other * 6 + kind; v[3 + (b - 1) / 2] = ((float) code + 0.5f) / 36;
}
inline const char* eqKindName (int k) { static const char* const n[] = { "Bell", "Low shelf", "High shelf", "Low cut", "High cut", "Notch" }; return n[juce::jlimit (0, kEqKinds - 1, k)]; }
constexpr int kGroups = 8;
constexpr int kPaths = 3, kReturns = 4;   // chain numbers: 0 main, 1 path B, 2 path C, 3..6 returns 1-4, 7.. groups
constexpr int kGroupChain = kPaths + kReturns, kMasterChain = kGroupChain + kGroups;
constexpr int kPadChain = 1000, kPadBuses = 24; inline int padChain (int slot, int pad) { return kPadChain + slot * 64 + pad; } // a drum pad's own effects; so many pads at once may have some
// Side-chain: what a compressor or gate listens to instead of its own sound. -1 = itself, a channel, a group, or one drum pad.
constexpr int kEarGroup = 1000, kEarPad = 2000; inline int earPad (int slot, int pad) { return kEarPad + slot * 64 + pad; } inline bool hasEar (int type) { return type == fxComp || type == fxGate; } constexpr int kEarLow = 5, kEarHigh = 6; // its two settings: how much of the lows and highs it does not hear
struct FxSlot
{
    int ear = -1;
    int type = 0, id = 0; bool on = true;
    std::array<float, kFxKnobs> v {};     // knobs, with kMix among them
    bool owns (int key) const { return isFxKey (key) && key >= fxKey (id, 0) && key < fxKey (id + fxIds (type), 0); }
    int knobOf (int key) const { return key - fxKey (id, 0); }
    int target = 1;                       // Send, Return: the chain number it feeds or collects
    SamplePtr ir;                         // Cab: your own impulse response
    std::shared_ptr<const PluginRef> plugin; // Plug-in effect
};
using FxChain = std::vector<FxSlot>;
struct ReturnBus { FxChain fx; float level = 0.8f; bool mute = false, shown = false; juce::String name; }; // a send track. shown: also while it has no effects
// Tracks in a group are mixed together, run through the group's own effects, then its fader.
struct Group { bool used = false, mute = false, solo = false, folded = false; juce::String name; int colour = 0; float level = 0.8f; FxChain fx; };
inline juce::String chainName (int c) { return c == kNoteChain ? juce::String ("Notes") : c >= kPadChain ? "Pad " + juce::String::charToString ((juce::juce_wchar) ('A' + (c - kPadChain) % 64 / 16)) + juce::String ((c - kPadChain) % 16 + 1) : c == kMasterChain ? juce::String ("Master") : c >= kGroupChain ? juce::String ("Group") : c == 0 ? "Main" : c == 1 ? "Path B" : c == 2 ? "Path C" : "Send " + juce::String (c - 2); }

// What an audio lane does with a clip that runs past the end of its pattern.
enum Overflow { ovStay, ovWrap, ovSend }; // cut it off; bring it round to the start; send it on

// Code on a channel: a stack of blocks. Instrument blocks make sound, one of them at a time. Effect blocks change the channel's sound, any number
// of them, from the top down. A block keeps its number wherever it stands; steps in the code lane start instruments by theirs.
// The first line, if it is a // comment, is the block's name.
constexpr int kClips = 12, kFxBlocks = 8, kFxRow = kClips, kCodeRows = kClips + kFxBlocks; inline bool isFxRow (int r) { return r >= kFxRow; }
// A clip of notes or of sound that stands in the stack beside the code: so many steps long, round and round or once. It is a small lane of its own:
// notes keep the commands and settings they have in the grid, and a sound is one clip as on a twinlane, from its first step.
struct StackClip
{
    int lines = 16; bool once = false, sound = false; PatternTrack body; explicit StackClip (int n = 16, bool s = false) : sound (s) { resize (n); }
    void resize (int n) { lines = juce::jlimit (1, 512, n); body.cells.resize ((size_t) (lines * kCols)); body.fx.resize ((size_t) lines); } const Clip* audio() const { return sound && ! body.clips.empty() && body.clips[0].sample ? &body.clips[0] : nullptr; }
};
using StackClipPtr = std::shared_ptr<const StackClip>;
constexpr const char *kPartText = "clip", *kPartNotes = "midi", *kPartSound = "audio"; // what such a block has for its text and its language
struct CodeCells
{
    std::array<juce::String, kCodeRows> text; int playing = -1; std::array<bool, kFxBlocks> fx {}; int to = -1; /* the channel its instruments play through; -1 = its own */ // playing, fx: what runs whenever the song plays
    std::array<juce::String, kCodeRows> lang, names; std::array<StackClipPtr, kClips> parts; const StackClip* part (int row) const { return row >= 0 && row < kClips ? parts[(size_t) row].get() : nullptr; } void setPart (int row, StackClipPtr p, const juce::String& name) { text[(size_t) row] = kPartText; lang[(size_t) row] = p->sound ? kPartSound : kPartNotes; names[(size_t) row] = name; parts[(size_t) row] = std::move (p); } bool native (int row) const { return lang[(size_t) row].isNotEmpty() && part (row) == nullptr; } // lang: empty for SuperCollider, else a PatchLanguage's key. names: for those whose text has no place for one
    void take (int row, CodeCells& from, int its) { std::swap (text[(size_t) row], from.text[(size_t) its]); std::swap (lang[(size_t) row], from.lang[(size_t) its]); std::swap (names[(size_t) row], from.names[(size_t) its]); if (! isFxRow (row) && ! isFxRow (its)) std::swap (parts[(size_t) row], from.parts[(size_t) its]); }
    std::vector<int> order { 0, kFxRow };         // the blocks from top to bottom. Use blocks() to read it: that also has any that were only given text
    bool any() const { for (auto& t : text) if (t.containsNonWhitespaceChars()) return true; return false; }
    bool runs (int row) const { return isFxRow (row) ? fx[(size_t) (row - kFxRow)] : row == playing; } void setFx (int row, bool on) { fx[(size_t) (row - kFxRow)] = on; }
    bool running() const { if (playing >= 0 && part (playing) == nullptr) return true; for (bool f : fx) if (f) return true; return false; }
    bool steps (const PatternTrack& t) const { for (auto& c : t.code) if (c.clip >= 0 && part (c.clip) == nullptr) return true; return false; } // whether steps start code, and not only notes and sounds
    std::vector<int> blocks() const { auto v = order; size_t at = 0; while (at < v.size() && ! isFxRow (v[at])) ++at; for (int r = 0; r < kCodeRows; ++r) if (text[(size_t) r].isNotEmpty() && std::find (v.begin(), v.end(), r) == v.end()) { if (isFxRow (r)) v.push_back (r); else v.insert (v.begin() + (long) at++, r); } return v; }
    int freeRow (bool effect) const { const auto v = blocks(); for (int r = effect ? kFxRow : 0; r < (effect ? kCodeRows : kClips); ++r) if (std::find (v.begin(), v.end(), r) == v.end()) return r; return -1; }
    juce::String name (int row) const { if (names[(size_t) row].isNotEmpty()) return names[(size_t) row]; const auto l = text[(size_t) row].trimStart().upToFirstOccurrenceOf ("\n", false, false).trim(); return l.startsWith ("//") ? l.substring (2).trim() : l.startsWithChar (';') ? l.substring (1).trim() : l.isEmpty() ? juce::String ("-") : l.substring (0, 18); }
};

struct Track
{
    juce::String name;
    CodeCells code;
    // The lane's clock. Ratio mode follows the master BPM; otherwise it runs at its own BPM.
    // `sync` restarts the lane with the master pattern; without it the lane drifts freely.
    int num = 1, den = 1, cols = 1; bool wide = false, codeColumn = false; /* show the code column even without clips */ // wide: show every setting even with several note columns
    bool compact() const { return cols > 1 && ! wide; } int stride() const { return compact() ? 8 : 18; } // characters across a note column: note and velocity, or everything
    static int settle (int s) { return s < 3 ? 0 : s < 5 ? s : 4; } // the nearest setting that a compact column shows
    bool twoFx = false; int fxSubs() const { return twoFx ? 6 : 3; } int fxWide() const { return twoFx ? 7 : 3; } // a second command column
    bool ownBpm = false, sync = true;
    double bpm = 120;
    std::array<float, kParams> params;
    bool mute = false, solo = false, triggers = true, audio = true, codeOn = true, videoMuted = false /* it moves the picture also while it is muted */, direct = false; // direct: inside a DAW it is only on its own output, not in the mix
    int overflow = ovStay, sendTo = 0;  // sendTo: 0 = whatever plays next in the song, n = pattern n
    bool sendToEnd = false;             // pattern n: line up with its start, or finish at its end
    int group = -1;
    bool recordOwnOutput = false;   // audio lane records: false = input, true = this track's triggers
    bool recordCode = false;        // or only its SuperCollider code
    bool recordNotes = false;       // with the input: also write down the notes of the guitar in it (see Guitar.h)
    bool recordsNotes() const { return recordNotes && ! recordOwnOutput && ! recordCode; }
    // The guitar synth: the input that is heard here, and the guitar in the twinlane, play an instrument (a patch of modules). How much of it: pGuitar.
    // bypass: only the clean guitar. byNotes: the recording is left clean, and the notes in the grid play the patch.
    struct GuitarSynth { bool on = false, bypass = false, byNotes = false; int inst = -1; float sense = 0.5f;
        bool live = false; int plays = -1; /* the notes that are picked play an instrument as from a keyboard: this one, or the selected one. Off, nothing listens */ } synth;
    struct Part { int as = 0, tuning = 0; juce::String strings; } part; // how it is written in sheet music (see Score.h); strings: a tuning of your own
    std::array<FxChain, kPaths + 1> fx; // the last one is for its notes (kNoteChain)
    double ratio (double masterBpm) const { return ownBpm ? bpm / masterBpm : (double) num / den; }

    // The twinlane's own clock. It goes along with the notes, or at its own fraction of the song's tempo.
    bool twinOwn = false; int twinNum = 1, twinDen = 1;
    bool twinStay = false;  // clips begin on their lines, and play at their own speed whatever the tempo does
    int stretch = stTape;
    bool twinShifts() const { return ! twinOwn && ! twinStay; } // the switch on the track: its audio goes along with every change of the track's tempo
    void shiftTwin (bool on) { twinOwn = twinStay = ! on; if (! on) twinNum = twinDen = 1; } // off: as it was recorded, whatever the track or the song does
    double twinPart() const { return twinOwn ? (double) twinNum / twinDen : 1.0; }
    double twinRatio (double masterBpm) const; // lines of the twinlane for each line of the song
};

// How many note columns a track needs for what is written in it: up to the last one that holds anything, in any pattern.
inline int columnsUsed (const std::vector<PatternPtr>& patterns, int track)
{
    int n = 1; for (auto& q : patterns) for (int l = 0; l < q->lines; ++l) for (int c = n; c < kCols; ++c) if (! q->tracks[(size_t) track].cell (l, c).empty()) n = c + 1; return n;
}

inline double Track::twinRatio (double masterBpm) const { return twinOwn ? twinPart() : ratio (masterBpm) * tempoScale (params[pTempo]); }

// Which slice a key plays. The first is on the lowest pad (note 36) and again on every C that has room for all of them after it, so that they are
// under your hands in any octave; past the last one they start over.
inline int sliceOf (int note, int count) { if (count < 1) return -1; const int turn = (count + 11) / 12 * 12, k = ((note - kSliceBase) % turn + turn) % turn; return k % count; }

// How many notes each column of a track holds, in one pattern or in all. An OFF, a volume or a delay left behind is not a note.
using ColumnCount = std::array<int, kCols>;
inline void countNotes (const Pattern& p, int track, ColumnCount& n) { const auto& t = p.tracks[(size_t) track]; for (int l = 0; l < p.lines; ++l) for (int c = 0; c < kCols; ++c) n[(size_t) c] += t.cell (l, c).note >= 0; }
inline ColumnCount notesIn (const std::vector<PatternPtr>& patterns, int track) { ColumnCount n {}; for (auto& q : patterns) countNotes (*q, track, n); return n; }
// Takes a column out of every pattern; those behind it move up.
inline void dropColumn (std::vector<PatternPtr>& patterns, int track, int column)
{
    for (auto& ref : patterns) { bool any = false; for (int l = 0; l < ref->lines && ! any; ++l) for (int c = column; c < kCols; ++c) any |= ! ref->tracks[(size_t) track].cell (l, c).empty(); if (! any) continue; auto q = std::make_shared<Pattern> (*ref); auto& t = q->tracks[(size_t) track]; for (int l = 0; l < q->lines; ++l) { for (int c = column; c + 1 < kCols; ++c) t.cell (l, c) = t.cell (l, c + 1); t.cell (l, kCols - 1) = {}; } ref = q; }
}

// Two clips changed places: the steps in the code lanes that play them follow. The master has no code lane, so its steps stay where they are.
inline void moveClipSteps (std::vector<PatternPtr>& patterns, int c, int r, int c2, int r2)
{
    for (auto& ref : patterns)
    {
        auto p = std::make_shared<Pattern> (*ref); std::vector<CodeStep> there, back;
        auto take = [&p] (int t, int clip, std::vector<CodeStep>& out) { auto& v = p->tracks[(size_t) t].code; for (auto& x : v) if (x.clip == clip) out.push_back (x); std::erase_if (v, [clip] (auto& x) { return x.clip == clip; }); };
        if (c != kMaster && c2 != kMaster) { take (c, r, there); take (c2, r2, back); } if (there.empty() && back.empty()) continue;
        for (auto& x : there) if (p->tracks[(size_t) c2].codeAt (x.line) == nullptr) p->tracks[(size_t) c2].setCode (x.line, r2); for (auto& x : back) if (p->tracks[(size_t) c].codeAt (x.line) == nullptr) p->tracks[(size_t) c].setCode (x.line, r); ref = p;
    }
}

// Moves the notes that play one pad of a rack from wherever they are to another track, in every pattern. Returns how many.
inline int movePadNotes (std::vector<PatternPtr>& patterns, std::array<Track, kTracks>& tracks, const std::vector<int>& layout, int slot, int note, int to)
{
    int moved = 0;
    for (auto& ref : patterns)
    {
        auto p = std::make_shared<Pattern> (*ref); const int before = moved; auto& home = p->tracks[(size_t) to];
        for (int t : layout) if (t != to) for (int c = 0; c < kCols; ++c)
        {
            auto& from = p->tracks[(size_t) t]; int inst = -1;
            for (int l = 0; l < p->lines; ++l)
            {
                auto& x = from.cell (l, c); if (x.inst >= 0) inst = x.inst; if (x.note != note || inst != slot) continue;
                auto& cols = tracks[(size_t) to].cols; const int k = home.columnFor (l, note, x.delay, cols); cols = std::max (cols, k + 1); home.cell (l, k) = x; home.cell (l, k).inst = slot; x = {}; ++moved;
            }
        }
        if (moved > before) ref = p;
    }
    return moved;
}

// A pad, key or button of a controller that starts a clip, stops a channel or starts a scene. key: MIDI channel * 256 + 128 for a note + its number. channel, row: of the clip; for a scene, row alone
struct LaunchKey { enum { clip, stop, scene, kDoes }; int key = 0, does = clip, channel = 0, row = 0; bool same (const LaunchKey& o) const { return does == o.does && row == o.row && channel == o.channel; } juce::String name() const { return key & 128 ? juce::MidiMessage::getMidiNoteName (key & 127, true, true, 4) : "CC " + juce::String (key & 127); } };
struct CcMap
{
    enum { absolute, around64, twos, sign, fine, bend, kCcKinds }; int cc, track, param, kind = absolute, channel = 0; /* 0: any */ bool turned = false, pickup = false; float speed = 1; bool hears (const CcMap& o) const { return cc == o.cc && (channel == 0 || o.channel == 0 || channel == o.channel); } // see Controllers.h
    juce::String name() const { return (cc == 128 ? juce::String ("Pitch wheel") : "CC " + juce::String (cc)) + (channel > 0 ? ", channel " + juce::String (channel) : juce::String()); }
}; // track -1 = whichever track is selected

// One controller may show up as several MIDI ports: an MPD226 is "MPD226", "MIDIIN2 (MPD226)" and so on, or "MPD226 Port A". This is the box itself.
inline juce::String deviceName (const juce::String& port)
{
    auto n = port.trim(); if (n.startsWithIgnoreCase ("MIDIIN") && n.endsWithChar (')')) if (const auto in = n.fromFirstOccurrenceOf ("(", false, false).dropLastCharacters (1).trim(); in.isNotEmpty()) n = in;
    if (const int k = n.lastIndexOfIgnoreCase (" Port "); k > 0 && n.length() - k <= 8) n = n.substring (0, k); return n.trim();
}
struct Board { juce::String name; int track = 0, inst = -1; bool byHand = false; /* you chose it. Otherwise a new rack took it by itself */ }; // inst -1: whichever is chosen
// The video that goes with a song, as the video editor keeps it (VideoRoom.h). Every version of one song shares it, so undoing notes leaves the video alone.
struct VideoKeep { juce::CriticalSection lock; juce::MemoryBlock data; };
struct Song
{
    std::shared_ptr<VideoKeep> video = std::make_shared<VideoKeep>();
    double bpm = 120;
    int lpb = 4;
    std::vector<PatternPtr> patterns;
    std::vector<int> order;
    std::array<Track, kTracks> tracks;
    std::vector<InstPtr> instruments;
    struct Move { int id = 0, was = 0, from = 0, to = 0; } moved; // the last time an instrument changed places, so that what sounds goes along
    std::vector<CcMap> ccMap; std::vector<LaunchKey> launches; juce::String launchName (int does, int channel, int row) const { for (auto& k : launches) if (k.same ({ 0, does, channel, row })) return k.name(); return {}; }
    std::vector<Board> boards;    // MIDI controllers that stay on one instrument. One that is not here follows what is chosen
    const Board* boardOf (const juce::String& name) const { for (auto& b : boards) if (b.name == name) return &b; return nullptr; }
    std::vector<Lfo> lfos;        // up to kLfos
    std::array<ReturnBus, kReturns> returns; bool hasBack (int c) const { const auto& r = returns[(size_t) c]; return r.shown || ! r.fx.empty(); } juce::String backName (int c) const { const auto& n = returns[(size_t) c].name; return n.isNotEmpty() ? n : chainName (kPaths + c); } int backs() const { int n = 0; for (int c = 0; c < kReturns; ++c) n += hasBack (c); return n; }
    std::array<Group, kGroups> groups;
    struct Sheet { juce::String title, composer; int beats = 4, unit = 4, key = 99; bool minor = false, swing = false; } sheet; bool stage = false; /* opens with the picture in view, and there the computer keys play notes */ // key: sharps, minus flats, 99 = work it out
    int nextFx = 1; int newFx (int type) { const int id = nextFx; nextFx += fxIds (type); return id; }
    // Everything goes through the master channel last.
    // How a document of the Patterns window plays. clock: the channel whose tempo it follows, or the master; with `vary` it runs at `ratio` times that. bang: more than 0, every so many beats
    // by itself; less, the button waits for the next so many; 0, at once. bangFrom: a channel whose notes are bangs too.
    struct PatternSetup { int inst = -1, clock = kMaster; bool vary = false; float ratio = 1, bang = 0; int bangFrom = -1, record = 1, rounds = 1; bool keep = false; bool operator== (const PatternSetup&) const = default; double speed() const { return vary ? (double) ratio : 1.0; } }; // record: 1 notes, 2 sound, 3 both. rounds: how many of the song's patterns, 0 for the whole song, -1 until it is stopped
    struct CodeText { PatternSetup setup; juce::String name, text, file; juce::int64 saved = 0; int channel = -1; /* the track it plays into; -1 the master */ juce::String lang; /* empty: SuperCollider */ CodeText() = default; CodeText (juce::String n, juce::String t, juce::String f = {}, juce::int64 s = 0, int c = -1, juce::String l = {}) : name (std::move (n)), text (std::move (t)), file (std::move (f)), saved (s), channel (c), lang (std::move (l)) {}
        bool operator== (const CodeText& o) const { return setup == o.setup && name == o.name && text == o.text && file == o.file && lang == o.lang && saved == o.saved && channel == o.channel; } bool operator!= (const CodeText& o) const { return ! (*this == o); } }; // a document in the main terminal; saved: what its file held when it was last saved
    struct Master { std::vector<CodeText> docs, patterns; int doc = 0, patternDoc = 0; /* patterns: the documents of the Patterns window */ FxChain fx; float level = 0.8f, codeLevel = 0.8f; bool mute = false; CodeCells code; juce::String notebook; } master; // notebook: the terminal's text in songs from before it had several documents
    CodeCells& codeOf (int t) { return t == kMaster ? master.code : tracks[(size_t) t].code; }
    const CodeCells& codeOf (int t) const { return t == kMaster ? master.code : tracks[(size_t) t].code; }

    // `tracks` are fixed places; `layout` lists the ones in use, in the order they are shown.
    // A track keeps its place for life, so adding, moving or deleting others never disturbs it.
    std::vector<int> layout;
    int posOf (int t) const { for (size_t i = 0; i < layout.size(); ++i) if (layout[i] == t) return (int) i; return -1; }
    bool has (int t) const { return posOf (t) >= 0; }
    // The three lanes of a track, each with a switch for the whole song and one in every pattern.
    enum Lane { notes, twin, code }; static bool Track::* laneSwitch (int k) { return k == notes ? &Track::triggers : k == twin ? &Track::audio : &Track::codeOn; } static bool PatternTrack::* laneMute (int k) { return k == notes ? &PatternTrack::noNotes : k == twin ? &PatternTrack::noTwin : &PatternTrack::noCode; }
    bool plays (int t, int lane, int pattern) const { return tracks[(size_t) t].*laneSwitch (lane) && ! (pattern >= 0 && pattern < (int) patterns.size() && patterns[(size_t) pattern]->tracks[(size_t) t].*laneMute (lane)); }
    int addTrack (int position)     // returns its place, or -1 when all are taken
    {
        for (int t = 0; t < kTracks; ++t)
            if (! has (t))
            {
                resetTrack (t); int n = (int) layout.size() + 1; auto taken = [&] (const juce::String& s) { for (int k : layout) if (tracks[(size_t) k].name == s) return true; return false; };
                while (taken ("Track " + juce::String (n))) ++n;
                tracks[(size_t) t].name = "Track " + juce::String (n); layout.insert (layout.begin() + juce::jlimit (0, (int) layout.size(), position), t); return t;
            }
        return -1;
    }
    void removeTrack (int t)
    {
        if (layout.size() < 2 || ! has (t)) return;
        layout.erase (layout.begin() + posOf (t)); resetTrack (t);
        for (auto& i : instruments) if (i && i->rack) { bool used = false; for (auto& p : i->rack->pads) used |= p.out == t; if (used) { auto n = std::make_shared<Instrument> (*i); auto k = std::make_shared<Rack> (*i->rack); for (auto& p : k->pads) if (p.out == t) p.out = -1; n->rack = k; i = n; } }
        for (auto& i : instruments) if (i && i->out == t) { auto n = std::make_shared<Instrument> (*i); n->out = -1; i = n; }
        std::erase_if (ccMap, [t] (auto& m) { return m.track == t; }); std::erase_if (launches, [t] (auto& k) { return k.does != LaunchKey::scene && k.channel == t; }); std::erase_if (boards, [t] (auto& b) { return b.track == t; }); for (auto& l : lfos) { std::erase_if (l.to, [t] (auto& x) { return x.track == t && x.key < kParams; }); if (l.clock == t) l.clock = -1; } tidyGroups();
    }
    // Blocks are places in the song, sorted. The copies go in after the last of them; returns where, or -1 if the song is full.
    // With `fresh` each pattern is copied once, so 1 1 2 becomes 3 3 4.
    // The song is a list of patterns. The same one several times in a row is one block that repeats.
    struct Run { int at = 0, times = 1; int end() const { return at + times; } };
    std::vector<Run> runs() const { std::vector<Run> v; for (int i = 0; i < (int) order.size(); ++i) { if (! v.empty() && order[(size_t) v.back().at] == order[(size_t) i]) ++v.back().times; else v.push_back ({ i, 1 }); } return v; }
    // Places that are looped. Those that touch go round together, until the switch is turned off. Always whole blocks.
    std::vector<char> loops; bool looped (int place) const { return place >= 0 && place < (int) loops.size() && place < (int) order.size() && loops[(size_t) place] != 0; } bool anyLoop() const { for (int i = 0; i < (int) order.size(); ++i) if (looped (i)) return true; return false; }
    int after (int place) const { const int n = (int) order.size(); if (! looped (place)) return n > 0 ? (place + 1) % n : 0; if (looped (place + 1)) return place + 1; while (looped (place - 1)) --place; return place; } // what plays next
    void loop (const Run& r, bool on) { loops.resize (order.size(), 0); for (int i = r.at; i < r.end(); ++i) loops[(size_t) i] = on; }
    std::vector<const Pattern*> places() const { std::vector<const Pattern*> v; for (int k : order) v.push_back (k >= 0 && k < (int) patterns.size() ? patterns[(size_t) k].get() : nullptr); return v; } // deleting a pattern gives the others new numbers
    void keepLoops (const std::vector<const Pattern*>& was, const std::vector<char>& on) // the order has changed: what was looped still is, wherever it went
    {
        const auto is = places(); const int a = (int) was.size(), b = (int) is.size(); int head = 0, tail = 0; while (head < a && head < b && was[(size_t) head] == is[(size_t) head]) ++head; while (tail < a - head && tail < b - head && was[(size_t) (a - 1 - tail)] == is[(size_t) (b - 1 - tail)]) ++tail; auto lit = [&] (int i) { return i < (int) on.size() && on[(size_t) i] != 0; }; loops.assign ((size_t) b, 0);
        for (int i = 0; i < head; ++i) loops[(size_t) i] = lit (i); for (int i = 0; i < tail; ++i) loops[(size_t) (b - 1 - i)] = lit (a - 1 - i); std::vector<const Pattern*> seen; for (int i = head; i < a - tail; ++i) { const auto* k = was[(size_t) i]; const auto nth = std::count (seen.begin(), seen.end(), k); seen.push_back (k); if (! lit (i)) continue; auto at = nth; for (int j = head; j < b - tail; ++j) if (is[(size_t) j] == k && at-- == 0) { loops[(size_t) j] = 1; break; } }
        for (auto& r : runs()) { bool any = false; for (int i = r.at; i < r.end(); ++i) any |= loops[(size_t) i] != 0; if (any) loop (r, true); }
    }
    // Has the chosen blocks (numbers in runs()) play so many times each. Returns where in the song a place is afterwards.
    int repeatBlocks (const std::vector<int>& which, int times, int place = 0)
    {
        times = juce::jlimit (1, 99, times); const auto v = runs(); std::vector<int> to; int now = 0;
        for (int k = 0; k < (int) v.size(); ++k) { const auto& r = v[(size_t) k]; const int n = std::find (which.begin(), which.end(), k) != which.end() ? times : r.times; if (place >= r.at && place < r.end()) now = (int) to.size() + std::min (n - 1, place - r.at); to.insert (to.end(), (size_t) n, order[(size_t) r.at]); }
        if (to.empty() || to.size() > 999) return place; order = std::move (to); return now;
    }
    // Moves the chosen blocks one block earlier or later, repeats and all. 'place' as above; which: where they are now.
    int moveBlocks (std::vector<int>& which, int by, int place = 0)
    {
        auto v = runs(); if (which.empty() || which.front() + by < 0 || which.back() + by >= (int) v.size()) return place;
        auto one = [&] (int& k) { std::swap (v[(size_t) k], v[(size_t) (k + by)]); k += by; }; if (by < 0) for (auto& k : which) one (k); else for (auto k = which.rbegin(); k != which.rend(); ++k) one (*k);
        std::vector<int> to, at; int now = place; for (auto& r : v) { at.push_back ((int) to.size()); if (place >= r.at && place < r.end()) now = (int) to.size() + place - r.at; to.insert (to.end(), (size_t) r.times, order[(size_t) r.at]); }
        order = std::move (to); for (auto& k : which) k = at[(size_t) k]; return now; // two of the same that meet become one block
    }
    int duplicateBlocks (const std::vector<int>& at, bool fresh)
    {
        if (at.empty() || order.size() + at.size() > 999) return -1;
        std::vector<int> add; std::map<int, int> made;
        for (int i : at) { const int k = order[(size_t) i]; if (! fresh) { add.push_back (k); continue; } if (! made.count (k)) { made[k] = (int) patterns.size(); patterns.push_back (std::make_shared<Pattern> (*patterns[(size_t) k])); } add.push_back (made[k]); }
        order.insert (order.begin() + at.back() + 1, add.begin(), add.end()); return at.back() + 1;
    }
    // Takes blocks out, and their patterns too once nothing else in the song plays them. Returns every pattern's new number, -1 for gone.
    std::vector<int> removeBlocks (const std::vector<int>& at, bool keepPatterns)
    {
        std::vector<int> gone, map (patterns.size()); for (size_t i = 0; i < map.size(); ++i) map[i] = (int) i;
        for (auto i = at.rbegin(); i != at.rend(); ++i) { gone.push_back (order[(size_t) *i]); order.erase (order.begin() + *i); }
        std::sort (gone.begin(), gone.end()); gone.erase (std::unique (gone.begin(), gone.end()), gone.end());
        const int lines = patterns[(size_t) gone.front()]->lines; bool fresh = false; if (order.empty()) { fresh = true; patterns.push_back (std::make_shared<Pattern> (lines)); order.push_back ((int) patterns.size() - 1); }
        juce::ignoreUnused (fresh);
        if (! keepPatterns) for (auto g = gone.rbegin(); g != gone.rend(); ++g) if (std::find (order.begin(), order.end(), *g) == order.end()) { removePattern (*g); for (auto& m : map) m = m == *g ? -1 : m > *g ? m - 1 : m; }
        return map;
    }
    void removePattern (int k)
    {
        if (patterns.size() < 2) return; patterns.erase (patterns.begin() + k); std::erase (order, k); for (auto& o : order) if (o > k) --o; if (order.empty()) order.push_back (0);
        for (auto& t : tracks) if (t.sendTo == k + 1) t.sendTo = 0; else if (t.sendTo > k + 1) --t.sendTo;
    }
    void resetTrack (int t)
    {
        tracks[(size_t) t] = {}; tracks[(size_t) t].name = "Track " + juce::String (t + 1); tracks[(size_t) t].overflow = ovSend; tracks[(size_t) t].stretch = stSmooth;
        for (int p = 0; p < kParams; ++p) tracks[(size_t) t].params[(size_t) p] = paramDefault (p);
        for (auto& p : patterns) { auto n = std::make_shared<Pattern> (*p); n->tracks[(size_t) t] = PatternTrack(); n->resize (n->lines); p = n; }
    }
    // Keeps each group's tracks side by side, and frees groups nobody is in.
    void tidyGroups()
    {
        std::vector<int> out; for (int t : layout) { if (std::find (out.begin(), out.end(), t) != out.end()) continue; const int g = tracks[(size_t) t].group; if (g < 0) { out.push_back (t); continue; } for (int k : layout) if (tracks[(size_t) k].group == g) out.push_back (k); }
        layout = out;
        for (int g = 0; g < kGroups; ++g) { bool any = false; for (int t : layout) any |= tracks[(size_t) t].group == g; if (! any) groups[(size_t) g] = {}; }
    }
    const Group* groupOf (int t) const { const int g = tracks[(size_t) t].group; return g >= 0 ? &groups[(size_t) g] : nullptr; }
    bool soloed() const { bool any = false; for (int k : layout) any |= tracks[(size_t) k].solo; for (auto& x : groups) any |= x.used && x.solo; return any; }
    juce::uint32 ghosts = 0; // channels that are muted only while something is exported: side-chains still hear them
    bool silent (int t) const
    {
        const auto& tr = tracks[(size_t) t]; const auto* g = groupOf (t); if (tr.mute || (g && g->mute)) return true;
        bool any = false; for (int k : layout) any |= tracks[(size_t) k].solo; for (auto& x : groups) any |= x.used && x.solo;
        if (any && ! tr.solo && ! (g && g->solo)) { for (int k : layout) if (const auto& x = tracks[(size_t) k]; k != t && x.solo && ! x.mute && x.code.to == t && x.code.any()) return false; return true; } // a channel on solo is heard through this one
        return false;
    }

    std::map<int, FxChain> padFx; // by padChain, for the pads that have effects
    FxChain& chain (int track, int c) { return c >= kPadChain ? padFx[c] : c < 0 ? tracks[(size_t) track].fx[(size_t) kPaths] : c < kPaths ? tracks[(size_t) track].fx[(size_t) c] : c == kMasterChain ? master.fx : c >= kGroupChain ? groups[(size_t) (c - kGroupChain)].fx : returns[(size_t) (c - kPaths)].fx; }
    const FxChain& chain (int track, int c) const { if (c >= kPadChain) { static const FxChain none; const auto i = padFx.find (c); return i == padFx.end() ? none : i->second; } return const_cast<Song*> (this)->chain (track, c); }
    template <typename F> void eachChain (F&& f) { for (int t = 0; t < kTracks; ++t) for (int c = kNoteChain; c < kPaths; ++c) f (t, c, chain (t, c)); for (int c = 0; c < kReturns; ++c) f (-1, c + kPaths, returns[(size_t) c].fx); for (int c = 0; c < kGroups; ++c) f (-1, c + kGroupChain, groups[(size_t) c].fx); f (-1, kMasterChain, master.fx);  for (auto& [c, x] : padFx) f (-1, c, x); }
    template <typename F> void eachChain (F&& f) const { const_cast<Song*> (this)->eachChain ([&] (int t, int c, FxChain& x) { f (t, c, std::as_const (x)); }); }
    FxSlot* slot (int id) { FxSlot* r = nullptr; eachChain ([&] (int, int, FxChain& x) { for (auto& s : x) if (id >= s.id && id < s.id + fxIds (s.type)) r = &s; }); return r; }
    const FxSlot* slot (int id) const { return const_cast<Song*> (this)->slot (id); }

    Song()
    {
        patterns.push_back (std::make_shared<Pattern>());
        order.push_back (0);
        for (int i = 0; i < 8; ++i) layout.push_back (i);
        for (int i = 0; i < kTracks; ++i)
        {
            tracks[(size_t) i].name = "Track " + juce::String (i + 1);
            for (int p = 0; p < kParams; ++p) tracks[(size_t) i].params[(size_t) p] = paramDefault (p);
        }
    }
};
using SongPtr = std::shared_ptr<const Song>;

// Overflow that a pattern receives on one lane by layout alone (wrapped, or sent to a numbered
// pattern). In the pattern, lines from..to play line + shift of the clip.
// "Next in the song" depends on what played before, so the engine follows that one live.
struct Arrival { const Clip* clip; double shift, from, to; };
inline std::vector<Arrival> arrivals (const Song& s, int track, int pattern)
{
    std::vector<Arrival> out; const auto& tr = s.tracks[(size_t) track]; const double len = s.patterns[(size_t) pattern]->lines;
    if (tr.overflow == ovWrap)
    {
        for (auto& c : s.patterns[(size_t) pattern]->tracks[(size_t) track].clips)
            for (double lap = len; lap < c.endLine() - 1.0e-6; lap += len) out.push_back ({ &c, lap, 0, std::min (len, c.endLine() - lap) });
    }
    else if (tr.overflow == ovSend && tr.sendTo == pattern + 1)
        for (auto& p : s.patterns)
            if (! p->tracks[(size_t) track].noTwin) for (auto& c : p->tracks[(size_t) track].clips)
            {
                const double end = c.endLine(), over = end - p->lines; if (over <= 1.0e-6) continue;
                if (tr.sendToEnd) out.push_back ({ &c, end - len, std::max (0.0, len - over), len });
                else              out.push_back ({ &c, (double) p->lines, 0, std::min (len, over) });
            }
    return out;
}

inline juce::String noteName (int n)
{
    if (n == kEmpty) return "---";
    if (n == kOff) return "OFF";
    static const char* s[] = { "C-", "C#", "D-", "D#", "E-", "F-", "F#", "G-", "G#", "A-", "A#", "B-" };
    return juce::String (s[n % 12]) + juce::String (juce::jmax (0, n / 12 - 1));
}
inline juce::String hex2 (int v) { return juce::String::toHexString (v & 255).paddedLeft ('0', 2).toUpperCase(); }
} // namespace tl
