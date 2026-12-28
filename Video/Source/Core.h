#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_graphics/juce_graphics.h>
#include <array>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

// Twinlane Video: what a project is made of. Everything on the timeline is measured in beats, so it lines up with Twinlane.
namespace tv
{
using juce::String; using juce::File;

// ---------------------------------------------------------------- pictures
struct Frame // blue, green, red, alpha; the colours are already multiplied by the alpha
{
    Frame (int width, int height) : w (width), h (height), px ((size_t) width * (size_t) height * 4) {}
    int w, h; std::vector<juce::uint8> px;
    juce::uint8* row (int y) { return px.data() + (size_t) y * (size_t) w * 4; }
    const juce::uint8* row (int y) const { return px.data() + (size_t) y * (size_t) w * 4; }
    std::shared_ptr<const Frame> half() const; // the same picture at half the size, kept once made
private:
    mutable std::mutex lock; mutable std::shared_ptr<const Frame> halved;
};
using FramePtr = std::shared_ptr<const Frame>;
juce::Image toImage (const Frame&);
FramePtr fromImage (const juce::Image&);

class Pool // shares work between the processor's cores. The caller works too, so a call from inside a call cannot get stuck
{
public:
    Pool(); ~Pool(); void each (int n, const std::function<void (int)>& f);
private:
    struct Job { const std::function<void (int)>* f; int n; std::atomic<int> next { 0 }, done { 0 }; };
    void help (Job&); std::vector<std::thread> threads; std::mutex lock; std::condition_variable wake, finished; std::deque<std::shared_ptr<Job>> jobs; bool quit = false;
};
struct ComThread { ComThread(); ~ComThread(); bool on = false; }; // every thread that touches Windows' media parts holds one

// ---------------------------------------------------------------- settings of a clip
enum P { pOpacity, pX, pY, pSize, pRotate, pHue, pSat, pLight, pContrast, pTint, pKey, pPulseSize, pPulseLight, pPulseWarp, pSound,
         pTextSize, pReveal, pOutline, pFreqX, pFreqY, pWarp, pRate, pSynHue, pSpread, pSynSat, pFold, pMirror, pPixel, pKnob1, pKnob2, pKnob3, pKnob4, kParams };
struct ParamInfo { const char* id; const char* name; float lo, hi, def; const char* unit; float skew; const char* help; };
const ParamInfo& info (int p);
String paramText (int p, float v);

enum Kind { kVideo, kPicture, kText, kSynth, kColour, kAudio, kCamera, kHydra };
enum Blend { bNormal, bAdd, bScreen, bMultiply, bDifference, bLighten, kBlends };
extern const char* const blendNames[kBlends];
enum Shape { sBars, sRings, sPlasma, sTunnel, sWeave, sMoire, sScope, sClouds, kShapes };
extern const char* const shapeNames[kShapes];
extern const char* const bandNames[4];

struct Key { double beat = 0; float v = 0; int kind = 0; }; // kind: how it goes on from here. 0 straight, 1 smooth, 2 stays
using Curve = std::vector<Key>;
float curveAt (const Curve&, double beat);

enum Wave { wSine, wTriangle, wRise, wFall, wSquare, wSteps, wDrift, kWaves };
extern const char* const waveNames[kWaves];
constexpr int kLfoTimes = 13; extern const float lfoTimes[kLfoTimes]; String beatsText (float beats); int nearestTime (float beats); // how long one turn takes, in beats
float waveAt (int wave, double turns, int seed); // -1 to 1
// Twinlane Video Follow, on up to eight tracks, or Twinlane itself when the editor is a part of it, says how loud a track is and which note it plays, both from 0 to 1. They stand among the waves: kWaves + 0 is track A's loudness, + 1 its pitch, + 2 track B's loudness ...
constexpr int kTracks = 32, kLetters = 8 /* the plug-in has only these; inside Twinlane every channel counts */, kSources = kWaves + kTracks * 2; struct Follow { std::array<float, (size_t) kTracks * 2> v {}; unsigned here = 0; }; String sourceName (int wave);
struct Lfo { static constexpr int amountOf (int n) { return kParams + n * 2; } static constexpr int speedOf (int n) { return kParams + n * 2 + 1; } /* targets beyond the settings: another LFO. -1: nothing */ int target = pWarp, wave = wSine; float amount = 0.5f, beats = 4, phase = 0; }; // amount: how much of half the setting's range

struct Clip
{
    int id = 0; Kind kind = kText; String name, file, text { "Text" }, font; double start = 0, len = 16, in = 0, speed = 1, spb = 0.5, media = 0; // in, media: seconds. spb: seconds in a beat when it was placed
    double fadeIn = 0, fadeOut = 0; String matte, origin; /* of a bounce: the file that says what is see-through, and the layers it was made from */ bool follow = false, loop = false, fill = false, bold = true, italic = false, guide = false; // follow: speed goes with the tempo. guide: the song itself, silent inside Twinlane
    int align = 1, shape = sPlasma, source = 0, band = 1; juce::uint32 colour = 0xffffffff, tint = 0xff4d8dff, key = 0xff00c040;
    std::array<float, kParams> v; std::map<int, Curve> curves; std::vector<Lfo> lfos; static constexpr size_t kMostLfos = 6; void dropLfo (size_t n); static String targetId (int target), targetName (int target); static int targetFrom (const String& id); static bool canFollow (int target) { return target != pRate && target != pSound && ! (target >= kParams && ((target - kParams) & 1)); } // these have to be the same every time, whatever was heard
    struct Bank; double lfoTurns (size_t n, double beat) const; float sway (int p, double beat, const Follow*) const; // sway: what its LFOs add, before any limit. // where LFO n is, in turns
   
    Clip();
    double end() const { return start + len; } bool covers (double b) const { return b >= start && b < end(); }
    float at (int p, double beat, const Follow* = nullptr) const; bool moved (int p) const { for (auto& l : lfos) if (l.target == p) return true; return false; } // with its LFOs
    float base (int p, double beat) const { const auto i = curves.find (p); return i == curves.end() || i->second.empty() ? v[(size_t) p] : curveAt (i->second, beat - start); }
    double turns (double beat) const; // how far the synth has moved since the clip began: the rate added up, so automating it never jumps
    float fade (double beat) const;
    bool picture() const { return kind != kAudio; } bool sounds() const { return kind == kAudio || kind == kVideo; }
    bool has (int p) const;
};
struct Track { int id = 0; String name, input; /* what it records when it is armed: nothing for what is live on it, or "screen|", "window|", "layer|" and which, or a camera's id */ bool arm = false, mute = false, solo = false; float opacity = 1, tintBy = 0; juce::uint32 tint = 0xff4d8dff; int blend = bNormal; std::vector<Clip> clips; Clip moves; /* only its LFOs are used: they move the layer's opacity and tint. Project::find gives it for the layer's id with a minus */
    float opacityAt (double beat, const Follow* f) const { return moves.lfos.empty() ? opacity : juce::jlimit (0.0f, 1.0f, opacity + moves.sway (pOpacity, beat, f)); } float tintAt (double beat, const Follow* f) const { return moves.lfos.empty() ? tintBy : juce::jlimit (0.0f, 1.0f, tintBy + moves.sway (pTint, beat, f)); } };

// ---------------------------------------------------------------- the video synth, as the numbers it is drawn from
struct SynthState
{
    float shape = sPlasma, fx = 2, fy = 2, warp = 0.3f, phase = 0, hue = 0, spread = 0.4f, sat = 0.9f, fold = 1, mirror = 1, pixel = 0, light = 1; int voices = 1;
    struct Voice { float level = 1, freq = 1, hue = 0; } voice[4];
};
struct SynthTake { struct At { double beat; int channel; SynthState s; }; std::vector<At> all; struct Knobs { double beat; std::array<float, 16> v; }; std::vector<Knobs> knobs; struct Heard { double beat; std::array<float, (size_t) kTracks * 2> v; }; std::vector<Heard> heard; const Heard* heardAt (double beat) const; const std::array<float, 16>* knobsAt (double beat) const; const SynthState* find (int channel, double beat) const; };

struct Project
{
    std::vector<Track> tracks; // the first is in front
    double bpm = 120; int w = 1920, h = 1080, fps = 30, nextId = 1; std::vector<std::pair<double, double>> timing; // beat, second: where the tempo changes, from a capture
    std::shared_ptr<const SynthTake> take;
    double secAt (double beat) const, beatAt (double sec) const, end() const;
    double source (const Clip&, double beat) const; // second in the clip's file, or -1 when it has run out
    Clip* find (int id); const Clip* find (int id) const { return const_cast<Project*> (this)->find (id); } int trackOf (int clip) const;
    bool shown (const Track&) const; int newId() { return nextId++; }
    Clip& add (int track, Clip); void unbounce (int clip); std::vector<int> visibleBetween (const std::vector<int>& layers) const;  int freeTrack (double from, double to, const String& nameForNew);
    String toXml() const; static bool fromXml (const String&, Project&);
};
using ProjectPtr = std::shared_ptr<const Project>;
Project starter(); Project demo();
Clip makeClip (Project&, Kind, double start, double len);
void splitClip (Project&, int id, double beat);
void trimLeft (const Project&, Clip&, double to); // moves its start and keeps everything in it where it was
} // namespace tv
