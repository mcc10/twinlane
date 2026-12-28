#pragma once
#include "Jobs.h"
#include "Link.h"
#include "Obs.h"
#include "Desk.h"
#include "Pitch.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <set>
namespace tv
{
enum HostKnob { kFade, kLayer1, kLayer2, kLayer3, kLayer4, kHostHue, kWarp, kSynthColour, kLayer5, kLayer6, kLayer7, kLayer8, kSaturation, kHostKnobs };
struct SongSound { juce::AudioBuffer<float> audio; double rate = 48000, bpm = 120, beats = 0; std::vector<SynthTake::Heard> heard; String note; }; // a whole song: its sound, and what its channels did. note: what is not in it
struct Host // Twinlane, when the editor is a part of it. All of it on the message thread
{
    virtual ~Host() = default; virtual void play (bool) = 0; virtual bool wholeSong() { return false; } /* gets ready to play all of it. False: there is only a pattern, going round */ virtual void seek (double beat) = 0; virtual String channel (int) const = 0; /* its name, or nothing when there is none */ virtual bool whileMuted (int) const = 0; virtual void setWhileMuted (int, bool) = 0; /* whether it moves the picture also when it is muted */ virtual std::vector<int> channels() const = 0; // in the order they are shown
    virtual void song (std::function<void (std::shared_ptr<SongSound>)> done) = 0; virtual double songBeats() const = 0; // song: plays all of it, faster than it is heard, and calls back
    TrackEars ears;
};
class VideoProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    explicit VideoProcessor (Host* = nullptr); ~VideoProcessor() override; Host* const host; // host: the editor is a part of Twinlane
    const bool alone; // the standalone program has its own clock; the plug-in follows its host
    // ---- the project. The message thread changes it, any thread may read it
    ProjectPtr project() const { const juce::SpinLock::ScopedLockType l (lock); return now; }
    void edit (const std::function<void (Project&)>&, bool step = true); // step false: part of the change before, for a drag
    void set (Project, bool keepUndo = false); void undo(); void redo(); bool canUndo() const { return ! past.empty(); } bool canRedo() const { return ! future.empty(); } int version = 0;
    void import (const juce::StringArray& files, double beat, int track, std::function<void (int clip)> added = {}); void addRecording (const File&, double beat, const String& layer, bool quiet, int onto = 0, int like = 0, double skip = 0); /* onto: a layer's id, if there is room on it */ // reads them in the background
    SoundPtr sound (const String& file) const; juce::Image thumb (const String& file) const; bool busy() const { return waiting > 0; } String message; juce::uint32 messageAt = 0; void say (const String& s) { message = s; messageAt = juce::Time::getMillisecondCounter(); }
    std::shared_ptr<const Mix> mixNow() const { const juce::SpinLock::ScopedLockType l (lock); return mix; }
    // ---- time
    double beat() const; bool playing() const { return isPlaying; } String sourceText (int wave) const; void followed (Follow&) const; bool withSong (std::function<void (ProjectPtr, std::shared_ptr<const Mix>)>); bool preparing = false; /* gives the project with the song's sound in it, once that is made */ bool captured (const Project&) const; void play (bool); void seek (double beat); std::atomic<bool> loop { false }; double tempo() const { return bpmNow; }
    Live live() const; Ears ears;
    // ---- keeping the host's song
    enum Capture { off, armed, running, ended }; std::atomic<int> capture { off }; bool startCapture(); void stopCapture(); double captured() const { return capSamples / std::max (1.0, rate); }
    bool bounce (const std::vector<int>& layers); bool bouncing() const { return exporter && ! bounced.empty(); } std::vector<int> bounced; /* the ids of the layers that are on their way down */ std::unique_ptr<Exporter> exporter; std::unique_ptr<ScreenRecorder> recorder; std::shared_ptr<SoundTap> hostTap; Desk desk; static bool canTapComputer(); double recordFrom = 0; bool recordCamera = false; int recordLike = 0; /* the live camera it records: the take goes where that is */ bool startRecording (ScreenRecorder::Source, const String& layer, int like = 0); // Layers that record: see Takes.cpp
    struct Take { std::unique_ptr<ScreenRecorder> rec; int track = 0, like = 0; bool camera = false; }; std::vector<Take> takes; std::shared_ptr<Together> together; bool startArmed(); void stopRecording(); bool recording() const { return recorder != nullptr || ! takes.empty(); } int armedLayers() const; String sourceOf (const Track&) const, liveName (const String& id) const; std::vector<std::pair<String, String>> cameras() const; ScreenRecorder::Source grabber (const String& id); void* ownWindow = nullptr; void tendTakes(), beginSync(), tendSync(); enum SyncStep { noSync, rolling, counting, starting, running2, ending }; int syncStep = noSync; bool whole = false; double syncAt = 0, songZero = 0, countdown = 0; // songZero: when beat 0 of the song was, on the clock of Together::t0
    std::unique_ptr<ObsFeed> obs; void setObs (bool); std::atomic<bool> obsSound { true }, idleOn { true }; /* idleOn: code goes on moving while the song is stopped */ std::atomic<double> stopped { 0 }; // since when it is, in milliseconds
    File file; bool dirty = false; static File folder (const char* sub);
    struct Ui { int clip = 0, param = pOpacity; double zoom = 14, from = 0; int top = 0, w = 1180, h = 760, tools = 280; bool snap = true, mixer = true, sync = false; /* a recording begins with the song */ double wait = 3; int cameraLate = 0; /* milliseconds */ String window; /* where the floating window was */ } ui;

    void prepareToPlay (double, int) override; void releaseResources() override {} void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override; bool isBusesLayoutSupported (const BusesLayout&) const override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const String getName() const override { return "Twinlane Video"; } bool acceptsMidi() const override { return false; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const String getProgramName (int) override { return {}; } void changeProgramName (int, const String&) override {} void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;
private:
    static BusesProperties busesFor (bool alone); void timerCallback() override; void changed(); void need(); void finishCapture(); void swapMix(); void work (std::function<void()>);
    mutable juce::SpinLock lock; ProjectPtr now; std::shared_ptr<const Mix> mix; std::vector<ProjectPtr> past, future; std::map<String, SoundPtr> sounds; std::map<String, juce::Image> thumbs; std::set<String> asked; int waiting = 0;
    std::array<juce::AudioParameterFloat*, kHostKnobs> knobs {}; std::atomic<bool> isPlaying { false }, wantPlay { false }; std::atomic<double> at { 0 }, seekTo { -1 }, stamp { 0 }, bpmNow { 120 }; double lastHost = -1, rate = 48000; std::vector<float> tmp[2];
    struct Loader; std::unique_ptr<Loader> loader; SynthLink link; FollowLink followLink; std::shared_ptr<Microphone> mic; juce::SharedResourcePointer<Phones> phones; void tendDesk();
    std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> capOut; juce::TimeSliceThread capThread { "capture" }; File capFile; std::vector<std::pair<double, double>> capPoints; std::atomic<int> capCount { 0 }; std::atomic<double> capSamples { 0 }; double capBeat = 0, capEnd = 0; std::shared_ptr<SynthTake> capTake; double capSeen = -1;
    JUCE_DECLARE_WEAK_REFERENCEABLE (VideoProcessor)
};
} // namespace tv
