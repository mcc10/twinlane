#pragma once
#include "Bridge.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include "Code.h"
#include "Patch.h"
#include "Engine.h"
#include "Guitar.h"
#include "GuitarHand.h"
#include "Plugins.h"
#include "ProjectIO.h"
#include "SynthLibrary.h"
#include "UserSynths.h"
#include "VideoRoom.h"
#include <optional>
#include "PhoneMic.h"
#include <set>

// Remembered between sessions, shared by the app and the plugin. It holds a timer, so it must close
// with the last Processor: closed any later, while Windows unloads the plugin, it would hang the host.
struct Settings { juce::PropertiesFile file { [] { juce::PropertiesFile::Options o; o.applicationName = "Twinlane browser"; o.folderName = "Twinlane"; o.filenameSuffix = "settings"; o.osxLibrarySubFolder = "Application Support"; o.millisecondsBeforeSaving = 0; return o; }() }; };
inline juce::PropertiesFile& settings() { return juce::SharedResourcePointer<Settings>()->file; } // only while a Processor exists

class Processor : public juce::AudioProcessor, public juce::ChangeBroadcaster, private juce::Timer
{
    juce::SharedResourcePointer<Settings> keepSettings; // first, so that it goes last
public:
    Processor();
    ~Processor() override;

    // ---- song editing (message thread) ----
    const tl::Song& song() const { return model; }
    void edit (const std::function<void (tl::Song&)>&, bool undoable = true); void removeColumn (int track, int column, bool undoable), tidyColumns(); std::array<tl::ColumnCount, tl::kTracks> hadNotes {}; std::array<std::array<bool, tl::kCols>, tl::kTracks> emptied {}; const void* tidied = nullptr; int tidiedSong = -1; std::pair<int, int> wiped { -1, -1 }; /* columns whose last note went close by themselves */
    juce::String songFile; /* the open file, for the standalone */ static constexpr int kFileMark = 0x7177464c; void notesFromCode (const juce::String& channel, const std::vector<tl::CodeBridge::GridNote>&); tl::GuitarRules guitarRules() const; void setGuitarRules (const tl::GuitarRules&); void recordGuitar (int track, bool on); bool findNotes (std::vector<tl::SamplePtr>, int inst, int patch = -1); int listening() const { return ear.waiting(); } juce::String earSays; juce::uint32 earSaid = 0; // the notes of a recorded guitar, into the grid beside it. False: it needs Mercy Suite
    void editPattern (const std::function<void (tl::Pattern&)>&, bool undoable = true);
    void editTrack (int track, const std::function<void (tl::PatternTrack&, int lines)>&, bool undoable = true);
    void editInstrument (int index, const std::function<void (tl::Instrument&)>&, bool undoable = true);
    void replaceSong (std::shared_ptr<tl::Song>);
    void undo(); void redo();
    void pushUndo();

    int patternIndex() const { return juce::jlimit (0, (int) model.patterns.size() - 1, engine.songMode ? model.order[(size_t) juce::jlimit (0, (int) model.order.size() - 1, engine.seqPos.load())] : engine.editPattern.load()); }
    const tl::Pattern& pattern() const { return *model.patterns[(size_t) patternIndex()]; }

    // ---- transport, controls ----
    std::unique_ptr<Bridge> bridge; void letBlender (bool); std::unique_ptr<OscBridge> osc; void letOsc (bool); static juce::String oscTo(); // the link to Blender, off unless switched on
    void togglePlay (double fromLine = 0); void toStart(); void goTo (int place, double line); /* a place in the song. What plays goes on from there */ static bool audioOnly(); void setAudioOnly (bool); /* no video at all, whatever the song has: that stays in the song */ VideoRoom& video(); VideoRoom* videoIfAny() const { return room.get(); } /* video: opens the video editor when it is not there yet */ void stopSong(); static bool clipsReset(); static void setClipsReset (bool); bool terminalOff = false; void setTerminalOff (bool); void cueCode(); bool stepped (int track, int clip) const; double cued[tl::kTracks] {}; juce::uint32 cuedEpoch = 0; enum StopMode { stopGrid, stopCodeOnly, stopBoth }; static int stopMode(); static void setStopMode (int); void spaceBar (double fromLine); void setHushed (bool); void applyHush() { code.hush (hushed, hushed || terminalOff); } bool hushed = false; // stopMode: what Space stops. hushed: Space silenced the code while the grid goes on
    void setRecording (bool);
    void setArmed (int track, bool);
    // `key` is an automation number: a strip knob or an effect knob (see fxKey in Model.h)
    void touch (int track, int key, bool down);
    void setParam (int track, int key, float value);
    float getParam (int track, int key) const;
    struct KeyInfo { bool exists; juce::String name; float reset; };
    KeyInfo keyInfo (int track, int key) const; double pointNow (int key) const; /* where automation and the LFOs have a sample's start, end or loop just now; less than 0: where it was put */ enum { pntStart, pntEnd, pntBoth, pntLoopStart, pntLoopEnd, pntLoop }; bool pointsMoved (int lfo, int inst, int pad, int what) const; void movePoints (int lfo, int inst, int pad, int what); std::function<void()> openLfo, openSound; std::function<void (juce::File, int slot)> openFont; /* a SoundFont or SFZ file: asks for its preset. slot: -1 for the first empty one */ bool shown (int busKey, float& now) const; bool lfoAt (int track, int key, float& now) const; // does an LFO drive it, and where has it put it
    juce::String keyText (int key, float value) const;
    int  addEffect (int track, int chain, int type, int at = -1, bool undoable = true); // returns the slot id
    void removeEffect (int id);
    void editSynth (int inst, const std::function<void (tl::SynthPatch&)>&, bool undoable = true);
    void removeModule (int inst, int module);
    juce::String whySilent (int note) const; /* why a typed note is not heard, or nothing */ void audioSettings(); bool noAudio() const; /* the standalone has no sound device that runs */ std::atomic<juce::uint32> lastBlock { 0 }; const juce::uint32 born = juce::Time::getMillisecondCounter(); void removeInstrument (int inst); void moveInstrument (int from, int to); void setInstrumentChannel (int inst, int pos); /* pos: the channel's place, or -1 for wherever its notes are */ void replaceInstrument (int slot, tl::InstPtr); // the notes stay, and play the new one
    int  addTrack (int position); void duplicateTrack (int track); void removeTrack (int track); void moveTrack (int track, int by);
    void setGroups (std::vector<int> tracks, int group); // -2: a new one
    void setGroup (int track, int group, bool undoable = true);        // -1 takes it out; a group that does not exist yet is made
    int  emptySlot (int preferred) const;        // the preferred slot if it is free, else the first free one, else -1
    void noteOff();                              // at the cursor, or at the playhead while recording live

    // ---- sample recorder ----
    enum RecordTo { toInstrument, toLane, toPanel, toPad, toClip };
    enum RecState { recIdle, recWaiting, recRunning };
    struct { int to = toInstrument, state = recIdle, track = 0, line = 0, pattern = 0, slot = -1, goTo = toInstrument; bool wait = false, silent = false, mix = false; std::vector<float> l, r; size_t from = 0; size_t skip = 0, limit = 0; tl::SamplePtr take; bool code = false; juce::String name; int pad = 0; } rec; // skip: the count-in; limit: stop by itself after so many samples; take: what the recorder panel caught
    enum StartHow { startNow, startHeard, startCounted }; void recordTake (bool lane, int how, int bars, bool ofPhone = false); /* for the recorder panel */ PhoneMic phone; void readTake(); double takeRate() const { return rec.state != recIdle && engine.captureActive == tl::Engine::fromPhone ? PhoneMic::rate : rate(); } // how many numbers a second what is being recorded has
    std::atomic<int> inputMode { 0 };            // 0 stereo, 1 left to both, 2 right to both
    void toggleSampleRecord (int slot = -1);     // with a slot: always your input, always into that slot
    juce::String inputProblem() const;           // empty if there is an input to record
    double recordedSeconds() const { return rec.state == recRunning ? (double) (rec.l.size() - std::min (rec.l.size(), rec.from)) / takeRate() : 0; }
    void selectTrack (int); void selectInstrument (int);
    int  addInstrument (tl::InstPtr);            // first free slot
    void insertAtCursor (int note, int vel);
    void bounce (int track);
    void configureStandalone();                  // unmute input, read device latency
    double rate() const { return engine.sampleRate(); }

    // ---- MIDI keyboards (standalone only: in a host they arrive together) ----
    juce::String midiText(); bool midiLit = false; juce::StringArray busyMidi; juce::StringArray keyboards() const; bool keyboardThere (const juce::String& name) const { return keyboards().contains (name); }
    void claimKeyboard (const juce::String& name, int track, int inst, bool byHand = true); // that device then always plays this track
    // The controller's pads: padCodes[pad] is channel * 128 + note, or -1. 2048 more means on any channel.
    std::array<int, tl::kPads> padCodes; juce::String padsFrom; void loadPadMap(); void setPadCode (int pad, int code); void clearPadMap(); void sharePadMap(); juce::String boardName (int i) const { return i >= 0 && i < (int) boards.size() ? boards[(size_t) i].name : juce::String(); }
    friend struct AppTest;
    void openKeys (int rack, int inst); // a pad's sound across all the pads, until another instrument is chosen
    bool byHand (const juce::String& board) const;

    // ---- SuperCollider ----
    void launchCode (int channel, int row);      // runs what is in the cell; also gives a file's code permission
    void stopCode (int channel, int row);
    // Blocks in other languages: what each was made from, and what became of it.
    struct MadeBlock { juce::String text, lang, error, spareOf; bool on = false, tried = false, again = false, told = false; int heard = 0; std::shared_ptr<tl::PatchCore> core; }; std::array<MadeBlock, (size_t) (tl::kCodeChannels * tl::kCodeRows)> made; double blockRate = 0; bool anyNative() const; juce::String playTerm (const juce::String& doc, const juce::String& lang, const juce::String& text, int channel); void stopTerm (const juce::String& doc = {}); int termOf (const juce::String& doc) const; std::array<juce::String, 12> termDocs; std::array<std::shared_ptr<tl::PatchCore>, 12> termCores; std::array<int, 12> termHeard {}; std::shared_ptr<tl::PatchCore> buildBlock (int channel, int row, juce::String& error); void playBlock (int channel, int row), orderBlocks (int channel), blockTick();
    // ---- patterns: code that plays the song's instruments (PatternPlay.cpp)
    enum PatternHow { patternNextBar, patternNow, patternWaits }; juce::String playPattern (const tl::Song::CodeText&, PatternHow = patternNextBar, bool bangToo = false); void stopPattern (const juce::String& doc = {}), bangPattern (const tl::Song::CodeText&), setPattern (const tl::Song::CodeText&), patternTick(); // playPattern: what is wrong, or nothing
    int patternOf (const juce::String& doc) const, patternState (const juce::String& doc) const, patternChannel (const tl::Song::CodeText&) const; juce::String patternError (const juce::String& doc) const; juce::uint32 patternBangs (const juce::String& doc) const; double clockBpm (int channel) const;
    juce::String recordPatterns (const std::vector<tl::Song::CodeText>&); void stopPatternRecord(); bool patternRecording() const { return patternRecord.stage != 0; } juce::String patternRecordText() const; // records from the start of a pattern of the song. Pressed again, it stops
    std::pair<juce::String, juce::String> patternTrouble; // the last one that could not start, and why
    void startCode();                            // starts SuperCollider if it is not running
    bool allowed (const juce::String& code) const; void allow (const juce::String& code); void feedPads(); bool padsDirty = true; int padState = -1;
    int codeGoesTo (int channel) const { const int t = model.codeOf (channel).to; return t == tl::kMaster || (t >= 0 && model.has (t)) ? t : channel; } // the channel this strip's clips play through
    // The same, but a channel that is muted, or not among those on solo, plays into its own silent strip, whatever its Out says. The master has
    // no strip that can be silent without the rest, so during a solo its clips go to a track that is.
    int codePlaysInto (int c) const { if (c != tl::kMaster) return model.silent (c) ? c : codeGoesTo (c); if (model.soloed()) for (int t : model.layout) if (model.silent (t)) return t; return c; }
    int addBlock (int channel, bool effect, int at = -1, const juce::String& text = {}, const juce::String& lang = {}, const juce::String& name = {}); void removeBlock (int channel, int row); int moveBlock (int channel, int row, int toChannel, int at, bool copy);
    void setBlockLanguage (int channel, int row, const juce::String& key), nameBlock (int channel, int row, const juce::String&), fillBlock (int channel, int row, const juce::String& text, const juce::String& key, const juce::String& name);
    void deleteAutomation (int track, int param, bool everyPattern); int addSendTrack(); void removeSendTrack (int), sendTrackMenu (int, std::function<void (int chain)> effects); void silence(), silenceTick(); bool silenceLearn = false, silenceDown = false;
    int addPart (int channel, int at, tl::StackClipPtr, const juce::String& name, int into = -1); void editPart (int channel, int row, const std::function<tl::StackClipPtr (const tl::StackClip&)>&, bool undoable = true), partTick(), recordToClip (int channel, int row), recordNotesTo (int channel, int row), recordPartNote (const tl::NoteEvent&), launchTick(), launchScene (int), stopChannel (int), learnLaunch (int does, int channel, int row), forgetLaunch (int does, int channel, int row); bool notesGoTo (int c, int r) const { return engine.partRec == c * tl::kClips + r; } std::optional<tl::LaunchKey> launchLearn; bool partRan = false, partMarked = false; std::array<bool, (size_t) (tl::kTracks * tl::kClips)> wasPart {}; // clips of notes and of sound (see Stack.h)
    void setCodeText (int channel, int row, const juce::String&);
    bool codeRecording (int channel) const { return channel == kMasterTake ? rec.state != recIdle && rec.mix : engine.armed[(size_t) channel] && model.tracks[(size_t) channel].recordCode; }
    static constexpr int kMasterTake = tl::kMaster;
    juce::String recordCode (int channel, int row); // starts or stops; the reason if it cannot. The master records the whole mix to a new track
    // A code terminal as a sample: what code plays into that channel. If it is silent, `run` starts it and the sample begins with the first sound. bars: 0 is until it is pressed again
    juce::String sampleCode (int channel, int bars, bool onPad, const juce::String& name, const std::function<void()>& run); bool samplingCode() const { return rec.state != recIdle && rec.code; } bool padChosen() const { const auto& v = model.instruments; return ui.inst < (int) v.size() && v[(size_t) ui.inst] && v[(size_t) ui.inst]->rack; }
    void recordAllCode(); bool anyCodeRecording() const { for (int t : model.layout) if (codeRecording (t)) return true; return false; }
    int unallowed() const; void allowAll();                       // cells that would run but came from a file and were never run here
    void selectMaster() { ui.master = true; sendChangeMessage(); }

    struct { bool master = false, groupOpen = false; int track = 0, line = 0, sub = 0, octave = 4, step = 1, inst = 0, pad = 0, layer = 0; bool keepLayer = false; /* pad and its layer: what the sample editor shows */ bool follow = true, recordOffs = true, chord = true; std::vector<int> picked, tracks; int pickFrom = 0; std::array<int, tl::kTracks> curve; std::array<int, tl::kGroups> groupCurve; } ui;
    int songsOpened = 0; // counts up with each song, so windows know to look again
    std::shared_ptr<int> living = std::make_shared<int> (0); // gone once the program closes, for calls that come later
    int lfoSel = 0, linkLfo = -1;                // the LFO shown, and the one waiting for a control to move
    int newLfo (const juce::String& shape = {}); void addLfoTarget (int lfo, int track, int key); juce::String whereIs (int track, int key) const; // whereIs: the name of the lane or chain a control is on
    void hearController (const tl::CcEvent&), learnTick(), clearMappings(); tl::CcEvent ccHeard { -1, 0 }; juce::uint32 ccHeardAt = 0, learnedAt = 0; std::vector<tl::CcEvent> learned; std::pair<int, int> learnTo; float learnWas = 0; struct CcState { float place = 0, set = -1, last = -1; int high = -1; bool caught = false; juce::uint32 at = 0; }; std::map<std::array<int, 4>, CcState> ccState;
    int learnTrack = -2, learnParam = 0;         // waiting for a MIDI controller

    tl::Engine engine;
    juce::AudioProcessLoadMeasurer load;          // how much of the time available the audio uses, SuperCollider included
    tl::CodeBridge code { engine };
    tl::UserSynths mySynths; bool synthsStarted = false; void feedSynths(); void takeSynths (const juce::StringArray& names);
    void useControllers (bool); bool controllersDirect() const { return ownMidi != nullptr; } bool inHost() const { return wrapperType != wrapperType_Standalone; } static juce::String hostName(); // in a DAW: opens the MIDI controllers itself, instead of waiting for the track to pass their notes on
    tl::PluginHost plugins; bool crashed = false;                 // crashed: the last session did not end properly, and its song was kept
    void addPlugin (const juce::PluginDescription&, int slot); bool libraryToCode (int slot); void addPluginEffect (const juce::PluginDescription&, int track, int chain); const tl::PluginRef* pluginOf (int key, int& id, int& knob) const; void changePlugin (int id, const std::function<void (tl::PluginRef&, std::array<float, tl::kPlugKnobs>&)>&); tl::Song songToSave() { if (room) room->keep (true); auto s = plugins.enabled ? plugins.withStates (model) : model; engine.keepLoops (s); return s; } void setLoopKeys (std::vector<tl::LoopKey>); void readLoopKeys(); bool loopToTwinlane (int slot); int loopToInstrument (int slot); juce::File recovery() const { return recoveryFile(); }
    juce::MidiMessageCollector keys;             // notes from the computer keyboard and pads

    // ---- AudioProcessor ----
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override; static BusesProperties allBuses();
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Twinlane"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 12; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

private:
    struct Keyboard : juce::MidiInputCallback { juce::String id, name; std::atomic<int> track { -1 }, inst { -1 }; std::atomic<bool> mapped { true }, pads { false }; std::atomic<int> note { -1 }; std::atomic<juce::uint32> at { 0 }; juce::MidiMessageCollector collector; juce::MidiBuffer buffer; void handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage& m) override { if (m.isNoteOn()) { note = m.getNoteNumber(); at = juce::Time::getMillisecondCounter(); } collector.addMessageToQueue (m); } };
    std::array<Keyboard, 8> boards; bool boardsOn = false; std::unique_ptr<juce::AudioDeviceManager> ownMidi; std::atomic<juce::uint32> hostMidiAt { 0 }; std::atomic<int> hostNote { -1 }; juce::MidiDeviceListConnection plugged; void findKeyboards(); void routeKeyboards(); juce::AudioDeviceManager* devices() const;
    void timerCallback() override;
    void publish();
    void commitTakes(); void writeNotes(); void pollRecorder(); void finishRecording(); void eraseCurves (tl::Song&, const std::function<bool (int)>&);
    struct PatternPlay { bool on = false, waits = false, bangToo = false; tl::Song::CodeText doc; juce::String error, spareOf; int how = 0, heard = 0; std::shared_ptr<tl::PatchCore> core; }; std::array<PatternPlay, 12> playing; int patternsOf = 0; double patternRate = 0; std::shared_ptr<tl::PatchCore> buildPattern (const tl::Song::CodeText&, juce::String& error); void recordMade (const tl::NoteEvent&);
    struct { int stage = 0, after = 0, count = 0; bool whole = false; std::vector<juce::String> docs; std::set<std::pair<int, int>> taped; juce::String says; } patternRecord; // stage: 1 getting ready, 2 it runs, 3 the end is still being written
    void recordNote (const tl::NoteEvent&); void stepNote (const tl::NoteEvent&); void addColumn (int track); std::set<int> chordKeys; // the notes of a chord still held
    void writeAutomation(); void codeReady(); void codeTick(); std::set<std::pair<int, int>> wanted; bool codeTried = false; std::vector<tl::InstPtr> codeInsts;
    void feedLibrary(); std::shared_ptr<tl::LibraryHost> library;
    void keepRecovery(); tl::SongPtr recovered; juce::uint32 nextKeep = 0; static juce::File recoveryFile(); static juce::File runningMark();
    void prepareTakes(); void endCodeRecord (int channel); bool recForCode = false;

    tl::Song model;
    std::vector<tl::Song> undos, redos;
    juce::CriticalSection stateLock; tl::SongPtr published;
    tl::GuitarEar ear;
    std::unique_ptr<VideoRoom> room; std::atomic<VideoRoom*> roomNow { nullptr }; juce::uint32 nextVideo = 0; bool videoNew = false; // roomNow: for the audio thread. videoNew: not in the recovery file yet
    struct Touch { bool down = false; double line = -1; juce::uint32 ccUntil = 0; };
    std::map<std::pair<int, int>, Touch> touches; // by track and automation number
    juce::AudioBuffer<float> inputCopy;
    JUCE_DECLARE_WEAK_REFERENCEABLE (Processor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
