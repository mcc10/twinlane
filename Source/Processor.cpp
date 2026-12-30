void writeCrashesTo (const wchar_t* file, const char* version); // see Crash.cpp
#include "Font.h"
#include "Processor.h"
#include "Stack.h"
#include "Resample.h"
#include "Patterns.h"
#include "Blocks.h"
#include "ClipEdit.h"
#include "Shared.h"
#include "Patch.h"
#include "ScPatch.h"
#include "SynthLibrary.h"
#include "Editor.h"
#include "Updates.h"
#include <juce_cryptography/juce_cryptography.h>
#if JucePlugin_Build_Standalone
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#endif
using namespace tl;

juce::AudioProcessor::BusesProperties Processor::allBuses() // a DAW also gets each track by itself
{
    auto b = juce::AudioProcessor::BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Mix", juce::AudioChannelSet::stereo(), true); if (juce::PluginHostType::getPluginLoadedAs() != juce::AudioProcessor::wrapperType_Standalone) for (int k = 0; k < Engine::kDirect; ++k) b = b.withOutput ("Track " + juce::String (k + 1), juce::AudioChannelSet::stereo(), true); return b;
}
Processor::Processor()
    : AudioProcessor (allBuses())
{
    code.onGrid = [this] (const juce::String& to, const std::vector<CodeBridge::GridNote>& n) { notesFromCode (to, n); };
    ui.curve.fill (-1); ui.groupCurve.fill (-1); { const auto r = guitarRules(); engine.pickKeys = (int) keyMask (r.key, r.scale); engine.pickMove = r.move; } tl::Updates::tidy(); CodeBridge::onlyBuiltIn = settings().getBoolValue ("ownSclang", false); if (const auto f = settings().getValue ("sclang"); f.isNotEmpty()) CodeBridge::chosenLanguage() = juce::File (f);
    keys.reset (44100);
    userSynthFolder() = settings().getValue ("synthFolder"); code.onDef = [this] (int id, bool ok, juce::String t) { if (! ScForge::get().heard (id, ok, t)) mySynths.heard (id, ok, t); }; loadPadMap(); readLoopKeys(); model = *starterSong (false);
    plugins.enabled = true; engine.setShelf (&plugins); offlineShelf() = [this] (const Song& s, double r) { return plugins.copies (s, r); };
    engine.loopBlocks = true; if (wrapperType == wrapperType_Standalone) { writeCrashesTo (settings().getFile().getSiblingFile ("crash.txt").getFullPathName().toWideCharPointer(), JucePlugin_VersionString); plugins.vst = true; plugins.scan (false); crashed = runningMark().existsAsFile() && recoveryFile().existsAsFile(); if (crashed) recoveryFile().moveFileTo (recoveryFile().getSiblingFile ("recovered.twinlane")); runningMark().replaceWithText ("1"); }
    publish();
    engine.silenceKey = settings().getIntValue ("silenceKey", -1); startTimerHz (60); if (inHost() && settings().getBoolValue ("directMidi")) juce::MessageManager::callAsync ([this, ok = std::weak_ptr<int> (living)] { if (! ok.expired()) useControllers (true); });
}

void Processor::loadPadMap()
{
    padCodes.fill (-1); auto kept = juce::StringArray::fromTokens (settings().getValue ("padMap"), ",", ""); padsFrom = deviceName (settings().getValue ("padMapFrom")); if (kept.size() == kPads) for (int i = 0; i < kPads; ++i) padCodes[(size_t) i] = juce::jlimit (-1, 4095, kept[i].getIntValue());
    else if (kept = juce::StringArray::fromTokens (settings().getValue ("padNotes"), ",", ""); kept.size() == kPads) for (int i = 0; i < kPads; ++i) if (const int n = kept[i].getIntValue(); n >= 0 && n < 128) padCodes[(size_t) i] = 2048 + n; // learned with 0.9
    sharePadMap();
}
void Processor::sharePadMap() { for (auto& b : boards) b.mapped = padsFrom.isEmpty() || b.name == padsFrom; for (auto& x : engine.padMap) x = -1; engine.unmatched = std::all_of (padCodes.begin(), padCodes.end(), [] (int c) { return c < 0; }); for (int i = 0; i < kPads; ++i) if (const int c = padCodes[(size_t) i]; c >= 2048) { for (int ch = 0; ch < 16; ++ch) engine.padMap[(size_t) (ch * 128 + c % 128)] = i; } for (int i = 0; i < kPads; ++i) if (const int c = padCodes[(size_t) i]; c >= 0 && c < 2048) engine.padMap[(size_t) c] = i; }
static void keepPadMap (const std::array<int, kPads>& c, const juce::String& from) { juce::StringArray a; for (int x : c) a.add (juce::String (x)); settings().setValue ("padMap", a.joinIntoString (",")); settings().setValue ("padMapFrom", from); }
void Processor::setPadCode (int pad, int code) { for (auto& x : padCodes) if (x == code || (x >= 2048 && x % 128 == code % 128)) x = -1; padCodes[(size_t) pad] = code; sharePadMap(); keepPadMap (padCodes, padsFrom); }
void Processor::clearPadMap() { padCodes.fill (-1); padsFrom = {}; sharePadMap(); keepPadMap (padCodes, padsFrom); }
juce::File Processor::recoveryFile() { return settings().getFile().getSiblingFile ("recovery.twinlane"); }
juce::File Processor::runningMark() { return settings().getFile().getSiblingFile ("running"); }
// A plug-in can take the whole program down, so the song is kept on disk every minute that it changed. Quitting normally removes it.
void Processor::keepRecovery()
{
    const auto now = juce::Time::getMillisecondCounter(); if (! plugins.vst || now < nextKeep || (published == recovered && ! videoNew)) return; videoNew = false; nextKeep = now + 60000; if (recovered == nullptr) { recovered = published; return; } recovered = published;
    auto s = std::make_shared<Song> (songToSave()); juce::Thread::launch ([s, f = recoveryFile()] { juce::TemporaryFile t (f); bool ok = false; if (auto o = t.getFile().createOutputStream()) { saveSong (*s, *o); o->flush(); ok = o->getStatus().wasOk(); } if (ok) t.overwriteTargetFileWithTemporary(); });
}
void Processor::addPlugin (const juce::PluginDescription& d, int slot)
{
    if (slot < 0) return; nextKeep = 0; keepRecovery(); const int id = model.nextFx; std::array<float, kPlugKnobs> v {}; juce::String e; const auto r = plugins.make (d, id, v, e); if (! r) { juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, d.name + " could not be opened", e); return; }
    auto i = std::make_shared<Instrument>(); i->name = d.name; i->plugin = r; i->plugId = id; i->plugV = v; i->oneShot = false; edit ([&] (Song& s) { s.newFx (fxPlugin); if (slot >= (int) s.instruments.size()) s.instruments.resize ((size_t) slot + 1); s.instruments[(size_t) slot] = i; }); selectInstrument (slot); plugins.open (id, d.name);
}
// A synth of the library, opened as the code it is made of. Its settings, its name and what the lanes do to it come along.
bool Processor::libraryToCode (int slot)
{
    if (slot < 0 || slot >= (int) model.instruments.size() || ! model.instruments[(size_t) slot] || ! model.instruments[(size_t) slot]->lib) return false; const auto was = model.instruments[(size_t) slot]; const auto& s = synthLibrary()[(size_t) was->lib->index]; const auto& sc = *patchLanguage ("sc"); juce::PluginDescription d; juce::String text;
    if (s.user) { const auto f = UserSynths::folder().getChildFile (s.source); for (auto& x : findDefs (f.loadFileAsString())) if (x.name == s.name) text = x.code; if (text.isEmpty()) return false; ScForge::get().learn (text + "\n", s.original); d = PatchPlug::describe (sc, s.label, {}, true); }
    else { for (auto& e : sc.examples()) if (e.instrument && (e.name == s.label || e.name.upToLastOccurrenceOf (" ", false, false) == s.label) && e.about.contains ("from " + s.source)) d = PatchPlug::describe (sc, e.name, e.name, true); if (d.name.isEmpty()) return false; }
    nextKeep = 0; keepRecovery(); const int id = model.nextFx; std::array<float, kPlugKnobs> v {}; juce::String e; auto r = plugins.make (d, id, v, e); if (! r) return false; auto* plug = plugins.patch (id); if (plug == nullptr) return false; if (s.user) { plug->load (text + "\n", s.label, {}, false); if (auto again = plugins.relist (id, *r, v)) r = again; }
    for (size_t i = 0; i < s.params.size() && i < was->lib->v.size(); ++i) for (int k = 0; k < plug->knobCount(); ++k) if (plug->knob (k).id == s.params[i].name.replaceCharacter ('-', '_')) { const float x = plug->knob (k).knob (s.params[i].value (was->lib->v[i])); plug->setKnob (k, x); for (size_t n = 0; n < r->knobs.size(); ++n) if (r->knobs[n].id == plug->knob (k).id) v[n] = x; }
    auto i = std::make_shared<Instrument> (*was); i->lib = nullptr; i->plugin = r; i->plugId = id; i->plugV = v; i->oneShot = false;
    edit ([&] (Song& x) { x.newFx (fxPlugin); x.instruments[(size_t) slot] = i; }); selectInstrument (slot); plugins.open (id, i->name); return true;
}
void Processor::addPluginEffect (const juce::PluginDescription& d, int t, int c)
{
    nextKeep = 0; keepRecovery(); const int id = model.nextFx; std::array<float, kPlugKnobs> v {}; juce::String e; const auto r = plugins.make (d, id, v, e); if (! r) { juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, d.name + " could not be opened", e); return; }
    edit ([&] (Song& s) { s.newFx (fxPlugin); auto x = makeFx (fxPlugin, id); x.plugin = r; for (int k = 0; k < kPlugKnobs; ++k) x.v[(size_t) plugSlot (k)] = v[(size_t) k]; s.chain (t, c).push_back (x); }); plugins.open (id, d.name);
}
// Which plug-in, and which of its knobs, an automation number belongs to.
const PluginRef* Processor::pluginOf (int key, int& id, int& knob) const
{
    if (isSynKey (key)) { const auto i = (size_t) synInst (key); if (i >= model.instruments.size() || ! model.instruments[i] || ! model.instruments[i]->plugin) return nullptr; id = model.instruments[i]->plugId; knob = synMod (key) * 6 + synKnob (key); return model.instruments[i]->plugin.get(); }
    if (isFxKey (key)) if (const auto* s = model.slot (fxIdOf (key)); s && s->plugin) { const int k = s->knobOf (key); if (k == kMix) return nullptr; id = s->id; knob = k < kMix ? k : k - 1; return s->plugin.get(); } return nullptr;
}
void Processor::changePlugin (int id, const std::function<void (PluginRef&, std::array<float, kPlugKnobs>&)>& f)
{
    edit ([&] (Song& s)
    {
        std::array<float, kPlugKnobs> v {}; if (auto* x = s.slot (id); x && x->plugin) { for (int k = 0; k < kPlugKnobs; ++k) v[(size_t) k] = x->v[(size_t) plugSlot (k)]; auto r = std::make_shared<PluginRef> (*x->plugin); f (*r, v); x->plugin = r; for (int k = 0; k < kPlugKnobs; ++k) x->v[(size_t) plugSlot (k)] = v[(size_t) k]; return; }
        for (auto& i : s.instruments) if (i && i->plugin && i->plugId == id) { auto n = std::make_shared<Instrument> (*i); auto r = std::make_shared<PluginRef> (*i->plugin); f (*r, n->plugV); n->plugin = r; i = n; }
    });
}

void Processor::publish()
{
    if (! model.has (ui.track)) { ui.track = model.layout.front(); engine.midiTrack = ui.track; ui.sub = 0; } // it was deleted, or undo took it away
    if (! plugins.vst) offlineShelf() = [this] (const Song& s, double r) { return plugins.copies (s, r); }; /* in a DAW there can be several of us: the one in use exports */
    settleTwins (model); plugins.sync (model); auto s = std::make_shared<const Song> (model);
    padsDirty = true; feedLibrary(); engine.setSong (s); routeKeyboards();
    { const juce::ScopedLock sl (stateLock); published = s; }
    if (room) room->songChanged(); else if (bool any = false; ! audioOnly() && [&] { const juce::ScopedLock l (model.video->lock); any = ! model.video->data.isEmpty(); return any; }()) { room = std::make_unique<VideoRoom> (*this); roomNow = room.get(); } // a song that has a video is heard and saved with it, also when nobody looks
    sendChangeMessage();
}

void Processor::pushUndo()
{
    undos.push_back (model);
    if (undos.size() > 100) undos.erase (undos.begin());
    redos.clear();
}
void Processor::undo() { if (undos.empty()) return; redos.push_back (model); model = undos.back(); undos.pop_back(); publish(); }
void Processor::redo() { if (redos.empty()) return; undos.push_back (model); model = redos.back(); redos.pop_back(); publish(); }

void Processor::edit (const std::function<void (Song&)>& f, bool undoable) { if (undoable) pushUndo(); if (model.anyLoop()) { const auto order = model.order; const auto was = model.places(); const auto loops = model.loops; f (model); if (model.order != order && model.loops == loops) model.keepLoops (was, loops); } else f (model); publish(); }
void Processor::editPattern (const std::function<void (Pattern&)>& f, bool undoable)
{
    const auto i = (size_t) patternIndex();
    edit ([&] (Song& s) { auto p = std::make_shared<Pattern> (*s.patterns[i]); f (*p); s.patterns[i] = p; }, undoable);
}
void Processor::editTrack (int t, const std::function<void (PatternTrack&, int)>& f, bool undoable)
{
    editPattern ([&] (Pattern& p) { f (p.tracks[(size_t) t], p.lines); }, undoable);
}
void Processor::editInstrument (int i, const std::function<void (Instrument&)>& f, bool undoable)
{
    if (i < 0 || i >= (int) model.instruments.size() || ! model.instruments[(size_t) i]) return;
    edit ([&] (Song& s) { auto n = std::make_shared<Instrument> (*s.instruments[(size_t) i]); f (*n); s.instruments[(size_t) i] = n; }, undoable);
}
void Processor::replaceSong (std::shared_ptr<Song> s)
{ ++songsOpened; if (room) room->keep (true); if (plugins.enabled) { model = plugins.withStates (model); plugins.forget(); }
    engine.stop(); setHushed (false); codeTried = false; wanted.clear(); for (int c = 0; c < kCodeChannels; ++c) for (int r = 0; r < kCodeRows; ++r) if (code.cells[(size_t) c][(size_t) r] != CodeBridge::stopped) code.stop (c, r); if (std::find (code.loose.begin(), code.loose.end(), true) != code.loose.end() && code.state == CodeBridge::ready) { code.loose.fill (false); code.eval ("CmdPeriod.run"); } // also what a clip started by itself
    for (auto& x : engine.listenOn) x = -1; engine.seqPos = 0; engine.editPattern = 0; ui.line = 0; openKeys (-1, -1); engine.blocks->clear(); for (auto& m : made) m = {}; Shared::all().forget(); for (auto& t : termCores) t = nullptr;
    engine.forgetLoops(); edit ([&] (Song& m) { m = *s; });
}

void Processor::selectTrack (int t) { if (! model.has (t)) return; ui.master = false; ui.groupOpen = false; ui.track = t; engine.midiTrack = ui.track; sendChangeMessage(); }
void Processor::selectInstrument (int i)
{
    ui.inst = juce::jlimit (0, kMaxInst - 1, i); const auto* x = ui.inst < (int) model.instruments.size() ? model.instruments[(size_t) ui.inst].get() : nullptr; const int on = engine.keysInst;
    if (x && x->fromRack >= 0) openKeys (x->fromRack, ui.inst); else if (on >= 0 && ui.inst != on && ui.inst != engine.keysRack) openKeys (-1, -1); else openKeys (engine.keysRack, on); sendChangeMessage();
}
// Keys: one pad's sound, played as notes by every controller, while its rack stays in view. On until it is switched off or something else is chosen.
void Processor::openKeys (int rack, int inst) { engine.keysRack = inst >= 0 ? rack : -1; engine.keysInst = inst; engine.currentInst = inst >= 0 && ui.inst == rack ? inst : ui.inst; routeKeyboards(); }

int Processor::addInstrument (InstPtr p)
{
    int slot = 0;
    while (slot < (int) model.instruments.size() && model.instruments[(size_t) slot]) ++slot;
    if (slot >= kMaxInst) return -1;
    edit ([&] (Song& s) { if (slot >= (int) s.instruments.size()) s.instruments.resize ((size_t) slot + 1); s.instruments[(size_t) slot] = p; });
    selectInstrument (slot);
    return slot;
}

int Processor::stopMode() { return juce::jlimit (0, 2, settings().getIntValue ("stopMode", settings().getBoolValue ("stopLinked", false) ? stopBoth : stopGrid)); }
void Processor::setHushed (bool on) { if (on == hushed) return; hushed = on; applyHush(); sendChangeMessage(); }
void Processor::setTerminalOff (bool on) { terminalOff = on; applyHush(); sendChangeMessage(); }
bool Processor::clipsReset() { return settings().getBoolValue ("clipsReset", false); }
void Processor::setClipsReset (bool on) { settings().setValue ("clipsReset", on); }
void Processor::setStopMode (int m) { settings().setValue ("stopMode", m); }
// Space and the Play button stop what the Master strip says. With code alone the grid plays on, and the next press brings the code back.
void Processor::spaceBar (double from)
{
    if (! engine.playing || stopMode() != stopCodeOnly) return togglePlay (from); setHushed (! hushed); // it runs on unheard, so it comes back in its place
}
void Processor::stopSong()
{
    if (! engine.playing) return; engine.stop();
    if (clipsReset()) for (int c = 0; c < kCodeChannels; ++c) if (c == kMaster || model.has (c)) for (int r = 0; r < kClips; ++r) if (model.codeOf (c).playing == r) stopCode (c, r);
}
void Processor::togglePlay (double from)
{
    if (engine.playing) { stopSong(); setHushed (stopMode() == stopBoth); return; } // a terminal's code stays in its place and comes back with the song
    if (engine.waiting) { engine.stop(); return; } setHushed (false);
    prepareTakes();
    configureStandalone();
    engine.play (from);
}
// The first step: of the song with Song on, otherwise of this pattern. What plays goes on from there.
void Processor::toStart()
{
    if (engine.songMode && ! model.order.empty()) { engine.seqPos = 0; engine.editPattern = model.order.front(); } ui.line = 0; if (engine.playing) { prepareTakes(); engine.play (0); } sendChangeMessage();
}
void Processor::goTo (int k, double line)
{
    if (model.order.empty()) return; k = juce::jlimit (0, (int) model.order.size() - 1, k); engine.seqPos = k; engine.editPattern = model.order[(size_t) k]; ui.line = (int) line; if (engine.playing) { prepareTakes(); engine.play (line); } sendChangeMessage();
}
bool Processor::audioOnly() { return settings().getBoolValue ("audioOnly", false); }
void Processor::setAudioOnly (bool b)
{
    if (b == audioOnly()) return; settings().setValue ("audioOnly", b); if (! b) { publish(); return; }
    if (room) { room->keep (true); roomNow = nullptr; { const juce::ScopedLock sl (getCallbackLock()); } room.reset(); } sendChangeMessage();
}
VideoRoom& Processor::video()
{
    if (! room) { nextKeep = 0; keepRecovery(); /* a video driver that crashes should not take the song along */ room = std::make_unique<VideoRoom> (*this); roomNow = room.get(); } return *room;
}
void Processor::setRecording (bool r) { if (r) prepareTakes(); engine.recording = r; sendChangeMessage(); }
void Processor::setArmed (int t, bool a) { engine.armed[(size_t) t] = a; if (a) prepareTakes(); sendChangeMessage(); }

void Processor::prepareTakes()
{
    int armed = 0; double frames = 0, longest = 1;
    for (auto& p : model.patterns) longest = std::max (longest, (double) p->lines);
    for (int t : model.layout)
        if (engine.armed[(size_t) t] || engine.tapesPattern (t))
        {
            ++armed;
            const auto& tr = model.tracks[(size_t) t];
            const double lane = longest / std::min (1.0, tr.twinOwn ? tr.twinPart() : tr.ratio (model.bpm) * tempoScale (std::min (0.5f, tr.params[pTempo])));
            frames = std::max (frames, tr.sync ? longest : lane);
        }
    if (armed == 0) return;
    frames = frames * samplesPerLine (model, rate()) * 1.1 + rate();
    engine.ensureTakes (armed * 3, (int) std::min (frames, rate() * 300));
}

void Processor::letBlender (bool b) { settings().setValue ("blender", b); bridge.reset(); if (b) bridge = std::make_unique<Bridge> (*this); }
juce::String Processor::oscTo() { return settings().getValue ("oscTo", "127.0.0.1:" + juce::String (OscBridge::kSend)); }
void Processor::letOsc (bool b) { settings().setValue ("osc", b); osc.reset(); if (b) osc = std::make_unique<OscBridge> (*this, oscTo()); }
Processor::~Processor()
{
    bridge.reset(); osc.reset(); stopTimer(); roomNow = nullptr; { const juce::ScopedLock sl (getCallbackLock()); } room.reset(); offlineShelf() = nullptr; plugins.closeAll(); if (plugins.vst) { runningMark().deleteFile(); recoveryFile().deleteFile(); } plugged.reset(); if (auto* d = boardsOn ? devices() : nullptr) for (auto& b : boards) if (b.id.isNotEmpty()) d->removeMidiInputDeviceCallback (b.id, &b);
    code.shutdown();
}
// Each keyboard is heard on its own, so that two of them can play different tracks at once.
juce::AudioDeviceManager* Processor::devices() const
{
   #if JucePlugin_Build_Standalone
    if (wrapperType == wrapperType_Standalone) if (auto* h = juce::StandalonePluginHolder::getInstance()) return &h->deviceManager;
   #endif
    return ownMidi.get();
}
juce::String Processor::hostName() { const juce::String n (juce::PluginHostType().getHostDescription()); return n.isEmpty() || n == "Unknown" ? juce::String ("your DAW") : n; }
void Processor::useControllers (bool on)
{
    if (! inHost() || on == controllersDirect()) return; settings().setValue ("directMidi", on);
    if (on) { for (auto& b : boards) b.collector.reset (rate()); ownMidi = std::make_unique<juce::AudioDeviceManager>(); findKeyboards(); boardsOn = true; plugged = juce::MidiDeviceListConnection::make ([this] { findKeyboards(); sendChangeMessage(); }); }
    else { boardsOn = false; plugged.reset(); for (auto& b : boards) if (b.id.isNotEmpty()) { ownMidi->removeMidiInputDeviceCallback (b.id, &b); b.id.clear(); b.name.clear(); } ownMidi.reset(); busyMidi.clear(); } sendChangeMessage();
}
void Processor::findKeyboards()
{
    auto* d = devices(); if (d == nullptr) return; busyMidi.clear(); const auto now = juce::MidiInput::getAvailableDevices(); auto seen = juce::StringArray::fromLines (settings().getValue ("midiSeen"));
    for (auto& b : boards) if (b.id.isNotEmpty() && ! std::any_of (now.begin(), now.end(), [&] (auto& x) { return x.identifier == b.id; }))
    {
        d->removeMidiInputDeviceCallback (b.id, &b); b.id.clear(); b.name.clear(); const double t = juce::Time::getMillisecondCounterHiRes() * 0.001; b.collector.addMessageToQueue (juce::MidiMessage::controllerEvent (1, 64, 0).withTimeStamp (t)); for (int k = 0; k < 128; ++k) b.collector.addMessageToQueue (juce::MidiMessage::noteOff (1, k).withTimeStamp (t)); // unplugged: let go of everything
    }
    for (auto& x : now)
    {
        if (inHost()) { d->setMidiInputDeviceEnabled (x.identifier, true); if (! d->isMidiInputDeviceEnabled (x.identifier)) { busyMidi.addIfNotAlreadyThere (deviceName (x.name)); continue; } }
        else if (! seen.contains (x.identifier)) { d->setMidiInputDeviceEnabled (x.identifier, true); if (d->isMidiInputDeviceEnabled (x.identifier)) seen.add (x.identifier); else busyMidi.addIfNotAlreadyThere (deviceName (x.name)); } // new ones are switched on; Options > Audio/MIDI Settings turns them off for good
        if (std::any_of (boards.begin(), boards.end(), [&] (auto& b) { return b.id == x.identifier; })) continue;
        for (auto& b : boards) if (b.id.isEmpty()) { b.id = x.identifier; b.name = deviceName (x.name); d->addMidiInputDeviceCallback (b.id, &b); break; }
    }
    seen.removeEmptyStrings(); if (! inHost()) settings().setValue ("midiSeen", seen.joinIntoString ("\n")); routeKeyboards();
}
void Processor::routeKeyboards()
{
    for (auto& b : boards) { int t = -1, k = -1; if (const auto* x = b.name.isNotEmpty() ? model.boardOf (b.name) : nullptr; x && model.has (x->track) && (x->inst < 0 || (x->inst < (int) model.instruments.size() && model.instruments[(size_t) x->inst]))) { t = x->track; k = x->inst; } const bool isMpd = b.name.containsIgnoreCase ("MPD") || b.name.containsIgnoreCase ("LPD8"); b.pads = isMpd || (t >= 0 && k >= 0 && k == engine.keysRack);
        if (engine.keysInst >= 0 && t >= 0 && k >= 0 && (k == engine.keysRack || isMpd)) k = engine.keysInst; /* Keys is on: it plays that, whatever it is kept on */ else if (t >= 0 && k >= 0 && k != ui.inst && ! byHand (b.name)) if (const auto& v = model.instruments; isMpd && ui.inst < (int) v.size() && v[(size_t) ui.inst] && v[(size_t) ui.inst]->rack) k = ui.inst; /* a rack took it by itself: so another one in view does too */ b.inst = k; b.track = t; }
}
// What the last note from outside was, and where it went.
juce::String Processor::midiText()
{
    if (inHost() && ! controllersDirect())
    {
        if (hostNote < 0) return "nothing from " + hostName() + " yet. Arm this track, pick your controller as its MIDI input, and turn on monitoring"; midiLit = juce::Time::getMillisecondCounter() - hostMidiAt < 200; const int i = ui.inst; const bool have = i < (int) model.instruments.size() && model.instruments[(size_t) i];
        return "from " + hostName() + "  " + juce::MidiMessage::getMidiNoteName (hostNote, true, true, 4) + " > " + (have ? model.instruments[(size_t) i]->name : juce::String ("empty slot")) + " on " + juce::String (model.posOf (ui.track) + 1);
    }
    if (! busyMidi.isEmpty()) return busyMidi.joinIntoString (", ") + " is in use by another program"; juce::uint32 last = 0; const Keyboard* b = nullptr; for (auto& x : boards) if (x.name.isNotEmpty() && x.at > last) { last = x.at; b = &x; } if (b == nullptr) return {};
    const int t = b->track >= 0 ? b->track.load() : ui.track, i = b->track >= 0 && b->inst >= 0 ? b->inst.load() : engine.currentInst.load(); const bool have = i < (int) model.instruments.size() && model.instruments[(size_t) i]; midiLit = juce::Time::getMillisecondCounter() - last < 200;
    return b->name + " " + juce::MidiMessage::getMidiNoteName (b->note, true, true, 4) + " > " + (have ? model.instruments[(size_t) i]->name : juce::String ("empty slot")) + " on " + juce::String (model.posOf (t) + 1) + (b->track >= 0 ? "  (kept there: Sound > Controllers)" : "");
}
juce::StringArray Processor::keyboards() const { juce::StringArray n; for (auto& b : boards) if (b.name.isNotEmpty()) n.addIfNotAlreadyThere (b.name); return n; }
bool Processor::byHand (const juce::String& name) const { const auto* b = model.boardOf (name); return b != nullptr && b->byHand; }
void Processor::claimKeyboard (const juce::String& name, int t, int inst, bool hand) { edit ([&] (Song& s) { std::erase_if (s.boards, [&] (auto& b) { return b.name == name; }); if (t >= 0) s.boards.push_back ({ name, t, inst, hand }); }); }

void Processor::configureStandalone()
{
   #if JucePlugin_Build_Standalone
    if (wrapperType != wrapperType_Standalone) return; if (! bridge && settings().getBoolValue ("blender", false)) letBlender (true); if (! osc && settings().getBoolValue ("osc", false)) letOsc (true);
    if (auto* h = juce::StandalonePluginHolder::getInstance())
    {
        // JUCE mutes the input of standalone apps by default, which would record silence.
        // Monitoring is off unless asked for, so there is no feedback path.
        h->getMuteInputValue().setValue (false);
        if (! boardsOn) { h->deviceManager.removeMidiInputDeviceCallback ({}, &h->player); boardsOn = true; findKeyboards(); plugged = juce::MidiDeviceListConnection::make ([this] { findKeyboards(); sendChangeMessage(); }); }
        if (auto* d = h->deviceManager.getCurrentAudioDevice())
            engine.recordLatency = d->getInputLatencyInSamples() + d->getOutputLatencyInSamples();
    }
   #endif
}

int Processor::newLfo (const juce::String& shape)
{
    if (model.lfos.size() >= (size_t) kLfos) return -1; Lfo l; l.name = "LFO " + juce::String (model.lfos.size() + 1); l.shape = lfoPresets()[0].second[3]; for (auto& g : lfoPresets()) for (auto& x : g.second) if (shape.isNotEmpty() && x.name == shape) l.shape = x; edit ([&] (Song& s) { s.lfos.push_back (l); }); return lfoSel = (int) model.lfos.size() - 1;
}
double Processor::pointNow (int key) const
{
    float v = getParam (ui.track, key); bool any = false; if (engine.playing) for (int t : model.layout) if (const auto& c = pattern().tracks[(size_t) t].curves[key]; ! c.empty()) { v = evalCurve (c, engine.trackLine[(size_t) t]); any = true; break; } if (lfoAt (-1, key, v)) any = true; return any ? (double) juce::jlimit (0.0f, 1.0f, v) : -1.0;
}
// Start and end together keep their distance, so the LFO moves a window along the sample. A window over most of it could not go anywhere, so it becomes a quarter.
static std::pair<double, double> placesOf (const Instrument& x, int pad, bool loop) { if (pad >= 0) return { x.rack->pads[(size_t) pad].start, x.rack->pads[(size_t) pad].end }; return loop ? std::pair { x.loopStart, x.loopEnd } : std::pair { x.start, x.end }; }
static std::vector<int> pointKeys (int inst, int pad, int what) { auto key = [&] (int which) { return pad >= 0 ? padPointKey (inst, pad, which) : pointKey (inst, which); }; switch (what) { case Processor::pntStart: return { key (0) }; case Processor::pntEnd: return { key (1) }; case Processor::pntBoth: return { key (0), key (1) }; case Processor::pntLoopStart: return { key (2) }; case Processor::pntLoopEnd: return { key (3) }; default: return { key (2), key (3) }; } }
bool Processor::pointsMoved (int lfo, int inst, int pad, int what) const
{
    if (lfo < 0 || lfo >= (int) model.lfos.size()) return false; for (int k : pointKeys (inst, pad, what)) { bool has = false; for (auto& x : model.lfos[(size_t) lfo].to) has |= x.key == k; if (! has) return false; } return true;
}
void Processor::movePoints (int lfo, int inst, int pad, int what) // on, or off again
{
    const auto keys2 = pointKeys (inst, pad, what); if (lfo < 0 || lfo >= (int) model.lfos.size() || ! pointsOf (model.instruments, keys2[0])) return; const bool off = pointsMoved (lfo, inst, pad, what), loops = what >= pntLoopStart; const auto& in = *model.instruments[(size_t) inst]; const auto [lo, hi] = placesOf (in, pad, loops); std::vector<LfoTarget> made;
    if (keys2.size() == 2) { double w = hi - lo, a = 0, b = 0; if (w > 0.5) { w *= 0.25; a = lo; b = hi - w; } else { const double first = loops ? in.start : 0, last = loops ? in.end : 1; a = std::max (first, lo - 2 * w); b = std::max (a, std::min (last - w, lo + 2 * w)); } made = { { ui.track, keys2[0], (float) a, (float) b }, { ui.track, keys2[1], (float) (a + w), (float) (b + w) } }; }
    else if (what == pntStart || what == pntLoopStart) made = { { ui.track, keys2[0], (float) lo, (float) (lo + (hi - lo) * 0.6) } }; else made = { { ui.track, keys2[0], (float) (lo + (hi - lo) * 0.4), (float) hi } };
    edit ([&] (Song& s)
    {
        auto& l = s.lfos[(size_t) lfo]; std::erase_if (l.to, [&] (auto& o) { return std::find (keys2.begin(), keys2.end(), o.key) != keys2.end(); }); if (off) return; for (auto& x : made) l.to.push_back (x);
        if (loops && pad < 0 && in.loop == loopOff) { auto n = std::make_shared<Instrument> (*s.instruments[(size_t) inst]); n->loop = loopForward; s.instruments[(size_t) inst] = n; }
    });
}
// The range starts out sensible: a fader goes between shut and where it is now, anything else moves around its setting.
void Processor::addLfoTarget (int k, int t, int key)
{
    if (k < 0 || k >= (int) model.lfos.size() || key == pTempo || ! keyInfo (t, key).exists) return; const float v = getParam (t, key); LfoTarget x { t, key, 0, 1 };
    if (isLfoKey (key)) { const int part = (key - kLfoKey) % kLfoParts; x.from = part == lfoSpeed ? 1 / 3.0f : 0.0f; x.to = part == lfoSpeed ? 2 / 3.0f : 1.0f; }
    else if (isRouteKey (key)) { x.from = routeValue (0); x.to = routeValue ((int) model.layout.size() - 1); } // over all the channels
    else if (const auto q = pointsOf (model.instruments, key)) { const auto [lo, hi] = placesOf (*model.instruments[(size_t) q.inst], q.pad, q.which >= 2); x.from = (float) (q.which % 2 ? lo + (hi - lo) * 0.4 : lo); x.to = (float) (q.which % 2 ? hi : lo + (hi - lo) * 0.6); }
    else if (key == pVolume || key == pCode || isBusKey (key)) x.to = v > 0.01f ? v : 0.8f; else if (key == pPitch) { x.from = 0.5f - 1.0f / 48; x.to = 0.5f + 1.0f / 48; } else if (key == pPan) { x.from = 0.2f; x.to = 0.8f; } else if (v > 0.35f) { x.from = v * 0.4f; x.to = v; } else x.from = v;
    edit ([&] (Song& s) { auto& l = s.lfos[(size_t) k]; std::erase_if (l.to, [&] (auto& o) { return o.key == key && (key >= kParams || o.track == t); }); l.to.push_back (x); });
}
juce::String Processor::whereIs (int t, int key) const
{
    juce::String r; if (key < kParams) return t >= 0 && t < kTracks ? model.tracks[(size_t) t].name : r; const int id = isFxKey (key) ? fxIdOf (key) : -1; auto has = [&] (const FxChain& c) { for (auto& s : c) if (s.owns (key)) return true; return false; };
    for (int k : model.layout) for (auto& c : model.tracks[(size_t) k].fx) if (id >= 0 && has (c)) return model.tracks[(size_t) k].name; for (auto& g : model.groups) if (has (g.fx)) return g.name; for (int i = 0; i < kReturns; ++i) if (has (model.returns[(size_t) i].fx)) return model.backName (i); return has (model.master.fx) ? juce::String ("Master") : r;
}
void Processor::touch (int t, int key, bool down)
{
    if (down && linkLfo >= 0) { const int k = linkLfo; linkLfo = -1; addLfoTarget (k, t, key); }
    auto& h = touches[{ t, key }];
    auto mark = [&] (bool on)
    {
        if (key < kParams) { if (on) engine.touched[(size_t) t] |= 1 << key; else engine.touched[(size_t) t] &= ~(1 << key); return; }
        for (auto& k : engine.heldKeys) if (on ? k == 0 : k == key) { k = on ? key : 0; if (on) break; }
    };
    if (down && ! h.down) { pushUndo(); h.line = -1; mark (true); }
    if (! down && h.down) { writeAutomation(); mark (false); }
    h.down = down;
}
static int libIndex (int key) { return synMod (key) * 6 + synKnob (key); }
static const LibParam* libParam (const Song& s, int key)
{
    const auto i = (size_t) synInst (key); if (i >= s.instruments.size() || ! s.instruments[i] || ! s.instruments[i]->lib) return nullptr; const auto& l = *s.instruments[i]->lib; const auto k = (size_t) libIndex (key);
    const auto& ps = synthLibrary()[(size_t) l.index].params; return k < ps.size() && k < l.v.size() ? &ps[k] : nullptr;
}
static float* busParam (Song& s, int key)
{
    if (isLfoKey (key)) { const int k = (key - kLfoKey) / kLfoParts, part = (key - kLfoKey) % kLfoParts; return k < (int) s.lfos.size() && part != lfoOn ? (part == lfoSpeed ? &s.lfos[(size_t) k].speed : &s.lfos[(size_t) k].amount) : nullptr; }
    if (key == kMasterVolKey) return &s.master.level; if (key == kMasterCodeKey) return &s.master.codeLevel;
    if (key >= kGroupVolKey && key < kGroupVolKey + kGroups) return &s.groups[(size_t) (key - kGroupVolKey)].level; if (key >= kReturnVolKey && key < kReturnVolKey + kReturns) return &s.returns[(size_t) (key - kReturnVolKey)].level; return nullptr;
}
void Processor::setParam (int t, int key, float v)
{
    v = juce::jlimit (0.0f, 1.0f, v);
    if (isLfoKey (key) && (key - kLfoKey) % kLfoParts == lfoOn) { if (const auto k = (size_t) ((key - kLfoKey) / kLfoParts); k < model.lfos.size()) model.lfos[k].on = v >= 0.5f; }
    else if (isBusKey (key)) { if (auto* x = busParam (model, key)) *x = v; }
    else if (int id, k; isSynKey (key) && pluginOf (key, id, k) != nullptr) { const auto i = (size_t) synInst (key); if (k < kPlugKnobs) { auto n = std::make_shared<Instrument> (*model.instruments[i]); n->plugV[(size_t) k] = v; model.instruments[i] = n; } }
    else if (isRouteKey (key)) { const auto i = (size_t) synInst (key); if (i < model.instruments.size() && model.instruments[i]) { const int pos = routePos (v), n = (int) model.layout.size(); auto x = std::make_shared<Instrument> (*model.instruments[i]); x->out = pos < 0 ? -1 : model.layout[(size_t) std::min (pos, n - 1)]; model.instruments[i] = x; } }
    else if (const auto q = pointsOf (model.instruments, key))
    {
        auto n = std::make_shared<Instrument> (*model.instruments[(size_t) q.inst]); const double gap = 64.0 / std::max (128, (q.pad >= 0 ? n->rack->pads[(size_t) q.pad].sample : n->sample)->length()), x = v; auto set = [&] (double& lo, double& hi, bool first) { if (first) lo = juce::jlimit (0.0, std::max (0.0, hi - gap), x); else hi = juce::jlimit (std::min (1.0, lo + gap), 1.0, x); };
        if (q.pad >= 0) { auto r = std::make_shared<Rack> (*n->rack); auto& y = r->pads[(size_t) q.pad]; set (y.start, y.end, q.which == 0); n->rack = r; } else if (q.which < 2) set (n->start, n->end, q.which == 0); else set (n->loopStart, n->loopEnd, q.which == 2); model.instruments[(size_t) q.inst] = n;
    }
    else if (isSynKey (key) && libParam (model, key) != nullptr) { const auto i = (size_t) synInst (key); auto n = std::make_shared<Instrument> (*model.instruments[i]); auto q = std::make_shared<LibPatch> (*n->lib); q->v[(size_t) libIndex (key)] = v; n->lib = q; model.instruments[i] = n; }
    else if (isSynKey (key)) { const auto i = (size_t) synInst (key); if (i < model.instruments.size() && model.instruments[i] && model.instruments[i]->synth) { auto n = std::make_shared<Instrument> (*model.instruments[i]); auto q = std::make_shared<SynthPatch> (*n->synth); if (auto* m = q->find (synMod (key))) m->v[(size_t) synKnob (key)] = v; n->synth = q; model.instruments[i] = n; } }
    else if (isFxKey (key)) { if (auto* s = model.slot (fxIdOf (key))) s->v[(size_t) s->knobOf (key)] = v; }
    else model.tracks[(size_t) t].params[(size_t) key] = v;
    writeAutomation();
    publish();
}
static const SynthModule* moduleOf (const Song& s, int key)
{
    const auto i = (size_t) synInst (key); return i < s.instruments.size() && s.instruments[i] && s.instruments[i]->synth ? s.instruments[i]->synth->find (synMod (key)) : nullptr;
}
float Processor::getParam (int t, int key) const
{
    if (isRouteKey (key)) { const auto i = (size_t) synInst (key); return i < model.instruments.size() && model.instruments[i] && model.has (model.instruments[i]->out) ? routeValue (model.posOf (model.instruments[i]->out)) : 0.0f; }
    if (isLfoKey (key) && (key - kLfoKey) % kLfoParts == lfoOn) { const auto k = (size_t) ((key - kLfoKey) / kLfoParts); return k < model.lfos.size() && model.lfos[k].on ? 1.0f : 0.0f; }
    if (isBusKey (key)) { auto* x = busParam (const_cast<Song&> (model), key); return x != nullptr ? *x : 0.0f; }
    if (int id, k; isSynKey (key) && pluginOf (key, id, k) != nullptr) return k < kPlugKnobs ? model.instruments[(size_t) synInst (key)]->plugV[(size_t) k] : 0.0f;
    if (const auto q = pointsOf (model.instruments, key)) return (float) pointAt (*model.instruments[(size_t) q.inst], q);
    if (isSynKey (key) && libParam (model, key) != nullptr) return model.instruments[(size_t) synInst (key)]->lib->v[(size_t) libIndex (key)];
    if (isSynKey (key)) { const auto* m = moduleOf (model, key); return m != nullptr ? m->v[(size_t) synKnob (key)] : 0.0f; }
    if (! isFxKey (key)) return model.tracks[(size_t) t].params[(size_t) key];
    const auto* s = model.slot (fxIdOf (key)); return s != nullptr ? s->v[(size_t) s->knobOf (key)] : 0.0f;
}
Processor::KeyInfo Processor::keyInfo (int, int key) const
{
    if (key < 0) return { false, {}, 0 };
    if (isRouteKey (key)) { const auto i = (size_t) synInst (key); const bool there = i < model.instruments.size() && model.instruments[i]; return { there, there ? model.instruments[i]->name + " channel" : juce::String(), 0.0f }; }
    if (isLfoKey (key)) { const int k = (key - kLfoKey) / kLfoParts, part = (key - kLfoKey) % kLfoParts; return { k < (int) model.lfos.size(), "LFO " + juce::String (k + 1) + (part == lfoOn ? " on or off" : part == lfoSpeed ? " speed" : " amount"), part == lfoSpeed ? 0.5f : 1.0f }; }
    if (isBusKey (key)) { if (key == kMasterVolKey) return { true, "Master volume", 0.8f }; if (key == kMasterCodeKey) return { true, "Master code level", 0.8f }; if (const int g = key - kGroupVolKey; g >= 0 && g < kGroups) return { model.groups[(size_t) g].used, model.groups[(size_t) g].name + " volume", 0.8f }; const int r = key - kReturnVolKey; return { r >= 0 && r < kReturns, (r >= 0 && r < kReturns ? model.backName (r) : juce::String()) + " volume", 0.8f }; }
    if (int id, k; const auto* r = pluginOf (key, id, k)) { if (k >= (int) r->knobs.size()) return { false, {}, 0 }; return { true, r->name + " " + r->knobs[(size_t) k].name, 0.5f }; }
    if (const auto q = pointsOf (model.instruments, key)) { static const char* const n[] = { " start", " end", " loop start", " loop end" }; const auto& x = *model.instruments[(size_t) q.inst]; return { true, x.name + (q.pad >= 0 ? " pad " + juce::String (q.pad + 1) + (x.rack->pads[(size_t) q.pad].name.isNotEmpty() ? " " + x.rack->pads[(size_t) q.pad].name : juce::String()) : juce::String()) + n[q.which], q.which % 2 ? 1.0f : 0.0f }; }
    if (isSynKey (key)) if (const auto* q = libParam (model, key)) return { true, model.instruments[(size_t) synInst (key)]->name + " " + q->label, q->knob (q->reset) };
    if (isSynKey (key))
    {
        const auto* m = moduleOf (model, key); const auto k = (size_t) synKnob (key); if (m == nullptr || k >= modSpec (m->type).knobs.size()) return { false, {}, 0 };
        return { true, juce::String (modSpec (m->type).name) + " " + modSpec (m->type).knobs[k].name, modSpec (m->type).knobs[k].def };
    }
    if (! isFxKey (key)) return { true, paramName (key), paramDefault (key) };
    const auto* s = model.slot (fxIdOf (key)); if (s == nullptr) return { false, {}, 0 };
    const auto& sp = fxSpec (s->type); const int k = s->knobOf (key); const auto knob = k == kMix ? juce::String (sp.mixName) : k < (int) sp.knobs.size() ? juce::String (sp.knobs[(size_t) k].name) : juce::String();
    return { true, juce::String (sp.name) + " " + knob, makeFx (s->type, 0).v[(size_t) k] };
}
juce::String Processor::keyText (int key, float v) const
{
    if (isRouteKey (key)) { const int pos = routePos (v), n = (int) model.layout.size(); return pos < 0 ? juce::String ("its own") : juce::String (std::min (pos, n - 1) + 1) + "  " + model.tracks[(size_t) model.layout[(size_t) std::min (pos, n - 1)]].name; }
    if (int id, k; pluginOf (key, id, k) != nullptr) return plugins.text (id, k, v);
    if (const auto q = pointsOf (model.instruments, key)) { const auto& x = *model.instruments[(size_t) q.inst]; const auto& s = q.pad >= 0 ? *x.rack->pads[(size_t) q.pad].sample : *x.sample; const double sec = v * s.length() / s.rate; return sec < 1 ? juce::String (juce::roundToInt (sec * 1000)) + " ms" : juce::String (sec, 2) + " s"; }
    if (isSynKey (key)) if (const auto* q = libParam (model, key)) return q->text (v);
    if (isSynKey (key)) { const auto* m = moduleOf (model, key); const auto k = (size_t) synKnob (key); return m != nullptr && k < modSpec (m->type).knobs.size() ? modSpec (m->type).knobs[k].text (v) : juce::String(); }
    if (isLfoKey (key)) { const int part = (key - kLfoKey) % kLfoParts; return part == lfoOn ? juce::String (v >= 0.5f ? "On" : "Off") : part == lfoSpeed ? "x" + juce::String (lfoTimes (v), 2) : juce::String (juce::roundToInt (v * 100)) + "%"; }
    if (! isFxKey (key)) return paramText (isBusKey (key) ? (int) pVolume : key, v);
    if (const auto* s = model.slot (fxIdOf (key))) { const auto& sp = fxSpec (s->type); const int k = s->knobOf (key); if (k < (int) sp.knobs.size()) return sp.knobs[(size_t) k].text (v); }
    return juce::String (juce::roundToInt (v * 100)) + "%";
}

int Processor::addEffect (int t, int c, int type, int at, bool undoable)
{
    int id = 0;
    edit ([&] (Song& s)
    {
        id = s.newFx (type); auto x = makeFx (type, id, c > 0 && c < kGroupChain); auto& ch = s.chain (t, c);
        int first = -1; for (int r = kReturns; --r >= 0;) if (s.hasBack (r)) first = kPaths + r; x.target = type == fxSend ? (first >= 0 && (c < kPaths || c >= kGroupChain) ? first : c >= kGroupChain ? kPaths : c < 2 ? c + 1 : std::min (kPaths + kReturns - 1, c + 1)) : 1;
        ch.insert (at < 0 || at > (int) ch.size() ? ch.end() : ch.begin() + at, x);
    }, undoable);
    return id;
}
void Processor::removeEffect (int id)
{
    edit ([&] (Song& s)
    {
        const auto* it = s.slot (id); if (it == nullptr) return; const FxSlot gone = *it;
        s.eachChain ([&] (int, int, FxChain& c) { std::erase_if (c, [&] (auto& x) { return x.id == id; }); });
        eraseCurves (s, [&] (int key) { return gone.owns (key); });
    });
}
void Processor::eraseCurves (Song& s, const std::function<bool (int)>& mine)
{
    for (auto& p : s.patterns)
        for (size_t t = 0; t < kTracks; ++t)
            if (std::any_of (p->tracks[t].curves.begin(), p->tracks[t].curves.end(), [&] (auto& c) { return mine (c.first); }))
            { auto n = std::make_shared<Pattern> (*p); std::erase_if (n->tracks[t].curves, [&] (auto& c) { return mine (c.first); }); p = n; }
    std::erase_if (s.ccMap, [&] (auto& m) { return mine (m.param); }); for (auto& l : s.lfos) std::erase_if (l.to, [&] (auto& x) { return mine (x.key); });
}
bool Processor::shown (int key, float& v) const // where a shared fader really is now, and whether something other than its setting put it there
{
    bool any = false; for (int t : model.layout) if (const auto& c = pattern().tracks[(size_t) t].curves[key]; ! c.empty()) { any = true; if (engine.playing) v = evalCurve (c, engine.trackLine[(size_t) t]); } return lfoAt (-1, key, v) || any;
}
bool Processor::lfoAt (int t, int key, float& v) const
{
    bool any = false; for (size_t k = 0; k < model.lfos.size() && k < (size_t) kLfos; ++k) if (engine.lfoDepth[k] > 0) for (auto& x : model.lfos[k].to) if (x.on && x.key == key && (key >= kParams || x.track == t)) { v += (x.from + (x.to - x.from) * engine.lfoValue[k] - v) * engine.lfoDepth[k]; any = true; } return any;
}

void Processor::editSynth (int i, const std::function<void (SynthPatch&)>& f, bool undoable)
{
    if (i < 0 || i >= (int) model.instruments.size() || ! model.instruments[(size_t) i] || ! model.instruments[(size_t) i]->synth) return;
    editInstrument (i, [&] (Instrument& n) { auto q = std::make_shared<SynthPatch> (*n.synth); f (*q); q->number(); n.synth = q; }, undoable);
}
void Processor::removeModule (int i, int id)
{
    editSynth (i, [id] (SynthPatch& q) { std::erase_if (q.modules, [id] (auto& m) { return m.id == id; }); std::erase_if (q.cables, [id] (auto& c) { return c.from == id || c.to == id; }); });
    edit ([&] (Song& s) { eraseCurves (s, [&] (int key) { return isSynKey (key) && synInst (key) == i && synMod (key) == id; }); }, false);
}
void Processor::replaceInstrument (int i, InstPtr with)
{
    if (i < 0 || i >= kMaxInst || with == nullptr) return; const bool had = i < (int) model.instruments.size() && model.instruments[(size_t) i];
    edit ([&] (Song& s) { if (i >= (int) s.instruments.size()) s.instruments.resize ((size_t) i + 1); if (had) eraseCurves (s, [&] (int key) { return isSynKey (key) && synInst (key) == i; }); s.instruments[(size_t) i] = with; }); selectInstrument (i); // the automation of the old one's knobs means nothing to the new one
    int notes = 0, heard = 0; if (with->rack) for (auto& q : model.patterns) for (auto& t : q->tracks) for (auto& c : t.cells) if (c.note >= 0 && c.inst == i) { ++notes; if (const int k = with->rack->padFor (c.note); k >= 0) { const auto& p = with->rack->pads[(size_t) k]; heard += p.sample != nullptr || p.synthOn(); } }
    earSays = notes > 0 && heard == 0 ? juce::String ("Your notes are not on pads of this rack that have a sound, so it is silent. Its first pads are C-2, C#2, D-2 and up") : had ? "Slot " + juce::String (i).paddedLeft ('0', 2) + " is now " + with->name + ". Its notes stay, and Undo brings the old one back" : juce::String(); earSaid = juce::Time::getMillisecondCounter();
}
void Processor::audioSettings()
{
   #if JucePlugin_Build_Standalone
    if (wrapperType == wrapperType_Standalone) if (auto* h = juce::StandalonePluginHolder::getInstance()) h->showAudioSettingsDialog();
   #endif
}
bool Processor::noAudio() const { const auto now = juce::Time::getMillisecondCounter(); return wrapperType == wrapperType_Standalone && now - born > 5000 && now - lastBlock > 2000; }
juce::String Processor::whySilent (int note) const
{
    if (noAudio()) return "No sound: no audio device is running. Click the red box at the top right, or Options > Audio/MIDI Settings, and choose where the sound goes";
    const int k = engine.currentInst; const auto* in = k >= 0 && k < (int) model.instruments.size() ? model.instruments[(size_t) k].get() : nullptr; const auto two = juce::String (k).paddedLeft ('0', 2);
    if (in == nullptr) return "Slot " + two + " is empty, so the keys are silent. Choose an instrument on the Sound tab, or load a sound into this slot from Files";
    const int t = model.has (in->out) ? in->out : ui.track; if (! model.has (t)) return {}; const auto& tr = model.tracks[(size_t) t]; bool solo = false; for (int q : model.layout) solo |= model.tracks[(size_t) q].solo;
    if (tr.mute) return tr.name + " is muted, so " + in->name + " is silent there"; if (solo && ! tr.solo) return "Another track is on solo, so " + in->name + " is silent on " + tr.name; if (tr.params[pVolume] <= 0) return "The volume of " + tr.name + " is all the way down";
    if (in->font && in->font->missing) return tl::fileNameOf (in->font->file) + " could not be loaded, so " + in->name + " is silent. Click Find the file on the Sound tab"; if (in->font && in->zones) { bool any = false; for (auto& z : *in->zones) any |= note >= z.lo && note <= z.hi; if (! any) return in->name + " has no sound on this key. Try another octave with [ and ]"; }
    if (in->rack) { const int pad = in->rack->padFor (note); if (pad < 0 || ! in->rack->pads[(size_t) pad].sounds()) return "This key has no sound in " + in->name + ". Other keys, or another octave with [ and ], may reach its pads"; }
    if (in->synth && ! engine.monitor[(size_t) t]) { bool guitar = false, own = false; for (auto& m : in->synth->modules) { guitar |= m.type == mAudioIn; own |= m.type == mOsc || m.type == mNoise; } if (guitar && ! own) return in->name + " is played by your guitar. Turn on hear in for " + tr.name + ", or choose another instrument for the keys"; }
    return {};
}
void Processor::setInstrumentChannel (int i, int pos) { if (pos >= (int) model.layout.size()) return; editInstrument (i, [&] (Instrument& x) { x.out = pos < 0 ? -1 : model.layout[(size_t) pos]; }); }
void Processor::moveInstrument (int from, int to)
{
    if (from == to || from < 0 || to < 0 || from >= kMaxInst || to >= kMaxInst) return; openKeys (-1, -1); edit ([&] (Song& s) { tl::moveInstrument (s, from, to); }); selectInstrument (to);
}
void Processor::removeInstrument (int i)
{
    if (i >= (int) model.instruments.size()) return;
    edit ([&] (Song& s) { s.instruments[(size_t) i] = nullptr; eraseCurves (s, [&] (int key) { return isSynKey (key) && synInst (key) == i; }); });
}
// ---------------------------------------------------------------- tracks and groups
int Processor::addTrack (int position)
{
    int t = -1; edit ([&] (Song& s) { t = s.addTrack (position); s.tidyGroups(); }); if (t >= 0) { engine.armed[(size_t) t] = false; engine.monitor[(size_t) t] = false; ui.curve[(size_t) t] = -1; ui.sub = 0; selectTrack (t); }
    return t;
}
void Processor::duplicateTrack (int from)
{
    int t = -1;
    edit ([&] (Song& s)
    {
        t = s.addTrack (s.posOf (from) + 1); if (t < 0) return;
        auto& tr = s.tracks[(size_t) t]; tr = s.tracks[(size_t) from]; tr.name << " copy"; tr.solo = false; tr.code.playing = -1; tr.code.fx.fill (false); std::map<int, int> ids; for (auto& c : tr.fx) for (auto& x : c) { const int fresh = s.newFx (x.type); for (int k = 0; k < fxIds (x.type); ++k) ids[x.id + k] = fresh + k; x.id = fresh; }
        for (auto& p : s.patterns)
        {
            auto n = std::make_shared<Pattern> (*p); auto& q = n->tracks[(size_t) t]; q = n->tracks[(size_t) from]; CurveSet c; for (auto& [key, curve] : q.curves) { if (isFxKey (key) && ids.count (fxIdOf (key))) c[fxKey (ids[fxIdOf (key)], fxKnobOf (key))] = curve; else c[key] = curve; } q.curves = c; p = n; // the copy's automation moves the copy's own effects
        }
        s.tidyGroups();
    });
    if (t >= 0) { ui.curve[(size_t) t] = -1; selectTrack (t); }
}
void Processor::removeTrack (int t)
{
    if (model.layout.size() < 2) return;
    for (int r = 0; r < kCodeRows; ++r) if (model.tracks[(size_t) t].code.runs (r)) stopCode (t, r);
    const int at = model.posOf (t); engine.armed[(size_t) t] = false; engine.monitor[(size_t) t] = false; ui.curve[(size_t) t] = -1;
    if (ui.track == t) { ui.track = model.layout[(size_t) (at + 1 < (int) model.layout.size() ? at + 1 : at - 1)]; engine.midiTrack = ui.track; ui.sub = 0; }
    edit ([&] (Song& s) { std::vector<int> ids; for (auto& c : s.tracks[(size_t) t].fx) for (auto& x : c) for (int k = 0; k < fxIds (x.type); ++k) ids.push_back (x.id + k); s.removeTrack (t); eraseCurves (s, [&] (int key) { return isFxKey (key) && std::find (ids.begin(), ids.end(), fxIdOf (key)) != ids.end(); }); });
}
void Processor::moveTrack (int t, int by)
{
    edit ([&] (Song& s)
    {
        // Step over a whole group at a time, unless moving inside it.
        const int at = s.posOf (t), to = at + by; if (to < 0 || to >= (int) s.layout.size()) return; const int mine = s.tracks[(size_t) t].group, theirs = s.tracks[(size_t) s.layout[(size_t) to]].group;
        int first = at, last = at; if (mine >= 0 && theirs != mine) { while (first > 0 && s.tracks[(size_t) s.layout[(size_t) first - 1]].group == mine) --first; while (last + 1 < (int) s.layout.size() && s.tracks[(size_t) s.layout[(size_t) last + 1]].group == mine) ++last; }
        int dest = to; if (theirs >= 0 && theirs != mine) while (dest + by >= 0 && dest + by < (int) s.layout.size() && s.tracks[(size_t) s.layout[(size_t) (dest + by)]].group == theirs) dest += by;
        std::vector<int> block (s.layout.begin() + first, s.layout.begin() + last + 1); const int beside = s.layout[(size_t) dest]; s.layout.erase (s.layout.begin() + first, s.layout.begin() + last + 1); s.layout.insert (s.layout.begin() + s.posOf (beside) + (by > 0 ? 1 : 0), block.begin(), block.end());
    });
}
// The library's server starts with the first song that needs it, and again if the sample rate changes.
void Processor::feedLibrary()
{
    if (! usesLibrary (model)) return; if (library == nullptr || std::abs (library->rate - rate()) > 0.5) { library = LibraryHost::create (rate()); engine.setHost (library); } if (library) library->ensure (model);
}
// Several at once is one step to undo.
void Processor::setGroups (std::vector<int> ts, int g)
{
    if (g == -2) for (int k = kGroups; --k >= 0;) if (! model.groups[(size_t) k].used) g = k; if (g == -2) return; std::sort (ts.begin(), ts.end(), [this] (int a, int b) { return model.posOf (a) < model.posOf (b); });
    bool first = true; for (int t : ts) if (model.has (t) && model.tracks[(size_t) t].group != g) setGroup (t, g, std::exchange (first, false));
}
void Processor::setGroup (int t, int g, bool undoable)
{
    edit ([&] (Song& s)
    {
        if (g >= 0 && ! s.groups[(size_t) g].used) { s.groups[(size_t) g] = {}; s.groups[(size_t) g].used = true; s.groups[(size_t) g].name = "Group " + juce::String (g + 1); s.groups[(size_t) g].colour = g; }
        const int was = s.tracks[(size_t) t].group; std::vector<int> ids; if (was >= 0) for (auto& x : s.groups[(size_t) was].fx) for (int k = 0; k < fxIds (x.type); ++k) ids.push_back (x.id + k);
        s.tracks[(size_t) t].group = g;
        if (was >= 0 && g < 0) { int last = -1; for (int k : s.layout) if (s.tracks[(size_t) k].group == was) last = k; if (last >= 0) { s.layout.erase (s.layout.begin() + s.posOf (t)); s.layout.insert (s.layout.begin() + s.posOf (last) + 1, t); } } // step out to the right of it
        s.tidyGroups();
        if (was >= 0 && ! s.groups[(size_t) was].used) eraseCurves (s, [&] (int key) { return isFxKey (key) && std::find (ids.begin(), ids.end(), fxIdOf (key)) != ids.end(); });
    }, undoable);
}

int Processor::emptySlot (int want) const
{
    auto free = [&] (int i) { return i >= (int) model.instruments.size() || ! model.instruments[(size_t) i]; };
    if (want >= 0 && want < kMaxInst && free (want)) return want;
    for (int i = 0; i < kMaxInst; ++i) if (free (i)) return i;
    return -1;
}

void Processor::noteOff()
{
    if (engine.playing && engine.recording) ui.line = std::min ((int) engine.trackLine[(size_t) ui.track].load(), pattern().lines - 1);
    insertAtCursor (kOff, 0);
}

// ---------------------------------------------------------------- sample recorder
juce::String Processor::inputProblem() const
{
   #if JucePlugin_Build_Standalone
    if (wrapperType == wrapperType_Standalone)
        if (auto* h = juce::StandalonePluginHolder::getInstance())
        {
            auto* d = h->deviceManager.getCurrentAudioDevice();
            if (d == nullptr) return "No audio device is running. Choose one under Options > Audio/MIDI Settings.";
            if (d->getActiveInputChannels().isZero()) return "No audio input is switched on. Under Options > Audio/MIDI Settings, choose an input device and tick its channels.";
        }
   #endif
    return getMainBusNumInputChannels() == 0 ? "This host is not sending any audio input to Twinlane." : juce::String();
}

void Processor::toggleSampleRecord (int slot)
{
    if (rec.state != recIdle) { finishRecording(); return; }
    configureStandalone();
    engine.readCapture (rec.l, rec.r); rec.l.clear(); rec.r.clear(); rec.from = 0; // drop anything stale
    rec.track = ui.track; rec.line = ui.line; rec.pattern = patternIndex();
    rec.mix = rec.code = false; rec.slot = slot; rec.goTo = slot >= 0 ? (int) toInstrument : rec.to; engine.captureActive = slot >= 0 ? (int) Engine::fromInput : engine.captureSource.load();
    rec.state = rec.wait ? recWaiting : recRunning;
    engine.capturing = true;
    sendChangeMessage();
}

void Processor::recordToClip (int c, int r)
{
    if (rec.state != recIdle) { finishRecording(); return; } if (c == kMaster || model.codeOf (c).part (r) == nullptr) return; selectTrack (c); toggleSampleRecord (0); if (rec.state == recIdle) return; engine.captureActive = engine.captureSource.load(); rec.goTo = toClip; rec.track = c; rec.slot = r; rec.state = recRunning; sendChangeMessage();
}
// The recorder panel's way in: the take waits in rec.take until it is kept, except on the twinlane, where it goes straight to where you played it.
void Processor::readTake() { if (engine.captureActive == Engine::fromPhone) phone.read (rec.l, rec.r); else engine.readCapture (rec.l, rec.r); }
void Processor::recordTake (bool lane, int how, int bars, bool ofPhone)
{
    if (rec.state != recIdle) return; configureStandalone(); engine.audition (nullptr); engine.readCapture (rec.l, rec.r); rec.l.clear(); rec.r.clear(); rec.take = nullptr; rec.track = ui.track; rec.line = ui.line; rec.pattern = patternIndex(); rec.mix = rec.code = false; rec.slot = -1; rec.goTo = lane ? toLane : toPanel; engine.captureActive = ofPhone ? (int) Engine::fromPhone : engine.captureSource.load(); if (ofPhone) phone.clear(); const double hz = ofPhone ? PhoneMic::rate : rate();
    const double beat = hz * 60 / model.bpm; rec.limit = (size_t) (beat * 4 * bars); rec.from = 0; rec.skip = 0; rec.state = how == startHeard ? recWaiting : recRunning;
    if (how == startCounted)
    {
        auto c = std::make_shared<SampleData>(); c->rate = hz; c->name = "Count-in"; const int n = (int) (beat * 4); c->audio.setSize (1, n); c->audio.clear(); for (int b = 0; b < 4; ++b) for (int i = 0; i < (int) (hz * 0.04) && (int) (b * beat) + i < n; ++i) c->audio.setSample (0, (int) (b * beat) + i, 0.6f * (float) (std::sin (i * 2 * juce::MathConstants<double>::pi * (b == 0 ? 1500 : 1000) / hz) * std::exp (-i / (hz * 0.008)))); c->buildPeaks();
        rec.skip = rec.from = (size_t) n + (size_t) (engine.captureActive == Engine::fromInput ? std::max (0, engine.recordLatency.load()) : 0); engine.capturing = true; engine.audition (c);
    }
    engine.capturing = true; sendChangeMessage();
}

void Processor::pollRecorder()
{
    if (rec.state == recIdle) return;
    const size_t seen = rec.l.size(); const double hz = takeRate();
    readTake();
    if (rec.state == recWaiting)
    {
        for (size_t i = seen; i < rec.l.size(); ++i)
            if (std::max (std::abs (rec.l[i]), std::abs (rec.r[i])) > (rec.code ? 0.002f : 0.012f)) // about -38 dB
            {
                const auto lead = (size_t) (hz * 0.008); rec.from = i > lead ? i - lead : 0; // keep the very start of the attack
                rec.state = recRunning; sendChangeMessage(); return;
            }
        if (rec.l.size() > (size_t) (hz * 60)) { finishRecording(); } // a minute of silence: give up
    }
    else if (rec.limit > 0 && rec.l.size() >= rec.from + rec.limit) finishRecording();
    else if (rec.l.size() > rec.from + (size_t) (hz * 600)) finishRecording();
}

void Processor::finishRecording()
{
    const bool heard = rec.state == recRunning;
    const double hz = takeRate(); engine.capturing = false; readTake(); rec.state = recIdle;
    const double lineAtStart = engine.captureLine, linc = engine.captureLinc;
    size_t from = rec.from; double line = rec.line, spl = linc > 0 ? 1.0 / linc : samplesPerLine (model, rate());
    int pat = rec.pattern;
    if (rec.goTo == toLane && lineAtStart >= 0)
    {
        // Put it where you heard yourself play, allowing for the interface's delay.
        const int lat = engine.captureActive == Engine::fromInput ? engine.recordLatency.load() : 0;
        pat = engine.capturePattern; const int len = pat < (int) model.patterns.size() ? model.patterns[(size_t) pat]->lines : 64;
        line = lineAtStart + ((double) from - lat) / spl;
        if (line < 0) { from += (size_t) std::ceil (-line * spl); line = 0; }
        line = std::fmod (line, (double) len);
    }
    double clipLines = 0; if (rec.goTo == toClip) // from the beat after it began, and as many whole beats as come nearest
    {
        const auto& tr = model.tracks[(size_t) rec.track]; if (tr.twinOwn || linc <= 0) spl = rate() / stack::linesPerSecond (model, rec.track); const int lat = engine.captureActive == Engine::fromInput ? engine.recordLatency.load() : 0, beat = std::max (1, model.lpb);
        if (lineAtStart >= 0) { const double at = lineAtStart + ((double) from - lat) / spl; from += (size_t) std::max (0.0, std::round ((std::ceil (at / beat - 0.02) * beat - at) * spl)); } else from += (size_t) lat;
        if (rec.l.size() > from) clipLines = juce::jlimit (1, std::max (1, 512 / beat), (int) std::lround ((double) (rec.l.size() - from) / spl / beat)) * beat; if (clipLines > 0) rec.limit = (size_t) std::ceil (clipLines * spl);
    }
    if (heard && rec.l.size() > from + 64)
    {
        const int n = (int) (rec.limit > 0 ? std::min (rec.limit, rec.l.size() - from) : rec.l.size() - from);
        auto d = std::make_shared<SampleData>(); d->rate = hz; d->name = (engine.captureActive == Engine::fromPhone ? "Phone " : "Recording ") + juce::Time::getCurrentTime().formatted ("%H.%M.%S");
        const bool mono = std::equal (rec.l.begin() + (long) from, rec.l.begin() + (long) from + n, rec.r.begin() + (long) from);
        d->audio.setSize (mono ? 1 : 2, n); d->audio.copyFrom (0, 0, rec.l.data() + from, n); if (! mono) d->audio.copyFrom (1, 0, rec.r.data() + from, n);
        const int fade = std::min (n / 4, 96); d->audio.applyGainRamp (n - fade, fade, 1, 0); d->buildPeaks();
        rec.silent = engine.captureActive == Engine::fromInput && d->audio.getMagnitude (0, n) < 0.0005f;
        if (rec.code) { auto taken = [&] (const juce::String& n) { for (auto& i : model.instruments) if (i && i->name == n) return true; return false; }; d->name = rec.name; for (int k = 2; taken (d->name); ++k) d->name = rec.name + " " + juce::String (k); }
        if (rec.goTo == toPad && padChosen()) { edit ([&] (Song& s) { auto& in = s.instruments[(size_t) ui.inst]; auto i = std::make_shared<Instrument> (*in); auto r = std::make_shared<Rack> (*i->rack); auto& x = r->pads[(size_t) rec.pad]; x.sample = d; x.name = d->name; x.start = 0; x.end = 1; if (x.plays == padSynth) x.plays = padBoth; i->rack = r; in = i; }); code.note ("Recorded \"" + d->name + "\" onto the drum pad, " + juce::String (n / rate(), 2) + " s"); }
        else if (rec.goTo == toPanel) rec.take = d;
        else if (rec.goTo == toClip) { if (model.has (rec.track)) editPart (rec.track, rec.slot, [&] (const StackClip& was) -> StackClipPtr { auto c = std::make_shared<StackClip> (was); c->resize ((int) clipLines); Clip x; x.sample = d; x.length = n; x.samplesPerLine = spl; c->body.clips = { x }; return c; }); }
        else if (rec.goTo == toInstrument || rec.goTo == toPad)
        {
            if (const int k = emptySlot (rec.slot); k >= 0) { edit ([&] (Song& s) { if (k >= (int) s.instruments.size()) s.instruments.resize ((size_t) k + 1); s.instruments[(size_t) k] = makeInstrument (d); }); selectInstrument (k); if (rec.code) code.note ("Recorded \"" + d->name + "\" as instrument " + juce::String (k).paddedLeft ('0', 2) + ", " + juce::String (n / rate(), 2) + " s. C-4 plays it as it was"); }
        }
        else if (pat < (int) model.patterns.size())
        {
            Clip c; c.sample = d; c.length = n; c.startLine = c.origin = line; c.samplesPerLine = spl;
            edit ([&] (Song& s) { auto p = std::make_shared<Pattern> (*s.patterns[(size_t) pat]); p->tracks[(size_t) rec.track].overlay (c); s.patterns[(size_t) pat] = p; s.tracks[(size_t) rec.track].audio = true; });
        }
    }
    else if (rec.code) code.note ("Nothing was recorded: no sound came from the code"); engine.captureBeats = 0; rec.l = {}; rec.r = {}; rec.limit = rec.skip = 0;
    sendChangeMessage();
}

// While a control is held during recording, its value is written along the lane's own clock.
void Processor::writeAutomation()
{
    if (! engine.playing || ! engine.recording) return;
    bool any = false;
    const auto pi = (size_t) patternIndex();
    std::shared_ptr<Pattern> pat;
    for (auto& [who, h] : touches)
        {
            if (! h.down) continue;
            const auto [t, p] = who;
            if (! pat) pat = std::make_shared<Pattern> (*model.patterns[pi]);
            auto& c = pat->tracks[(size_t) t].curves[p];
            const double now = engine.trackLine[(size_t) t];
            const float v = getParam (t, p);
            if (h.line < 0) { writeCurve (c, now, now, v); ui.curve[(size_t) t] = p; }
            else if (now < h.line) { writeCurve (c, h.line, pat->lines, v); writeCurve (c, 0, now, v); }
            else
            {
                // Holding still only needs the two ends of the flat part.
                const auto it = std::find_if (c.begin(), c.end(), [&] (const Point& q) { return q.line == h.line; });
                const bool flat = it != c.end() && it != c.begin() && it->v == v && (it - 1)->v == v && h.line - (it - 1)->line < 4;
                writeCurve (c, flat ? h.line : h.line + 1.0e-6, now, v);
            }
            h.line = now; any = true;
        }
    if (any) { model.patterns[pi] = pat; publish(); }
}

// ---- loopers: which pedals and keys work them (kept for every song), and what is in them as audio
void Processor::readLoopKeys() { std::vector<LoopKey> v; for (auto& w : juce::StringArray::fromTokens (settings().getValue ("loopKeys"), ";", "")) { const auto n = juce::StringArray::fromTokens (w, ",", ""); if (n.size() == 5) v.push_back ({ juce::jlimit (0, 1, n[0].getIntValue()), juce::jlimit (0, 127, n[1].getIntValue()), juce::jlimit (-1, 15, n[2].getIntValue()), juce::jlimit (0, loop::kActs - 1, n[3].getIntValue()), n[4] == "1" }); } engine.loopKeys = v; }
void Processor::setLoopKeys (std::vector<LoopKey> v) { juce::String s; for (auto& k : v) s << k.kind << "," << k.number << "," << k.which << "," << k.act << "," << (k.every ? 1 : 0) << ";"; settings().setValue ("loopKeys", s); engine.loopKeys = std::move (v); edit ([] (Song&) {}, false); }
static SamplePtr loopOf (Engine& e, int slot, int& number) { number = 0; for (auto& l : e.loopers()) { ++number; if (l.slot == slot) return l.dev->copy ("Loop " + juce::String (number)); } return nullptr; }
bool Processor::loopToTwinlane (int slot) // on a new channel, in the pattern in view, again and again to its end
{
    int number; const auto d = loopOf (engine, slot, number); if (! d || (int) model.layout.size() >= kTracks) return false; const int pi = patternIndex(); int t = -1;
    edit ([&] (Song& w) { t = w.addTrack ((int) w.layout.size()); if (t < 0) return; auto& tr = w.tracks[(size_t) t]; tr.name = d->name; tr.triggers = false; tr.audio = true; w.tidyGroups(); auto x = std::make_shared<Pattern> (*w.patterns[(size_t) pi]); auto c = patternClip (w, d, t, 1); const double lines = d->length() / std::max (1.0e-9, c.samplesPerLine); for (double at = 0; at < x->lines - 0.01 && lines > 0.01; at += lines) { c.startLine = at; c.id = newClipId(); x->tracks[(size_t) t].overlay (c); } w.patterns[(size_t) pi] = x; });
    if (t >= 0) selectTrack (t); return t >= 0;
}
int Processor::loopToInstrument (int slot) { int number; const auto d = loopOf (engine, slot, number); if (! d) return -1; auto i = std::make_shared<Instrument> (*makeInstrument (d)); i->name = d->name; i->loop = true; return addInstrument (i); }

void Processor::timerCallback()
{
    silenceTick(); launchTick(); tidyColumns(); engine.keysBase = 12 * ui.octave; for (auto& l : engine.loopers()) l.dev->tend();
    NoteEvent n;
    while (engine.popNote (n)) if (n.kind == NoteEvent::byHand) recordNote (n); else if (n.kind == NoteEvent::intoClip) recordPartNote (n); else recordMade (n);
    if (! engine.recording) chordKeys.clear();
    CcEvent c;
    const auto ms = juce::Time::getMillisecondCounter();
    while (engine.popCc (c))
    {
        if (learnTrack != -2)
        {
            const CcMap m { c.cc, learnTrack, learnParam }; learnTrack = -2;
            edit ([&] (Song& s) { std::erase_if (s.ccMap, [&] (auto& x) { return x.cc == m.cc || (x.track == m.track && x.param == m.param); }); s.ccMap.push_back (m); });
        }
        for (auto& m : model.ccMap)
            if (m.cc == c.cc)
            {
                const int t = m.track < 0 ? ui.track : m.track;
                if (! keyInfo (t, m.param).exists) continue;
                touch (t, m.param, true);
                touches[{ t, m.param }].ccUntil = ms + 400; // a controller has no "let go", so time out
                setParam (t, m.param, (float) c.value / 127.0f);
            }
    }
    for (auto& [who, h] : touches)
            if (const auto [t, p] = who; h.down && h.ccUntil != 0 && ms > h.ccUntil) { h.ccUntil = 0; touch (t, p, false); }
    writeAutomation();
    commitTakes(); writeNotes();
    pollRecorder();
    codeTick();
}

void Processor::commitTakes()
{
    for (auto& slot : engine.takes)
    {
        auto* k = slot.load();
        if (k == nullptr || k->state != Take::done) continue;
        const int n = k->count;
        if (n > k->rate * 0.05 && k->pattern < (int) model.patterns.size())
        {
            auto d = std::make_shared<SampleData>();
            d->rate = k->rate; d->name = model.tracks[(size_t) k->track].name + " take";
            d->audio.setSize (2, n);
            for (int c = 0; c < 2; ++c) d->audio.copyFrom (c, 0, k->audio, c, 0, n);
            d->buildPeaks();
            Clip c;
            c.sample = d; c.startLine = c.origin = k->startLine; c.length = n; c.samplesPerLine = k->samplesPerLine;
            if (k->moved && k->numWarp > 1) c.warp = std::make_shared<std::vector<Clip::Warp>> (k->warp.begin(), k->warp.begin() + k->numWarp);
            edit ([&] (Song& s)
            {
                auto p = std::make_shared<Pattern> (*s.patterns[(size_t) k->pattern]);
                p->tracks[(size_t) k->track].overlay (c);
                s.patterns[(size_t) k->pattern] = p;
            });
            if (engine.tapesPattern (k->track)) patternRecord.taped.insert ({ k->pattern, k->track }); else if (const auto& tr = model.tracks[(size_t) k->track]; tr.recordsNotes()) findNotes ({ d }, -1, tr.synth.on ? tr.synth.inst : -1); // the guitar synth's notes are for its own patch
        }
        k->state = Take::idle;
    }
}

tl::GuitarRules Processor::guitarRules() const { GuitarRules r; r.hand = settings().getBoolValue ("guitarHand", true); r.key = juce::jlimit (-1, 11, settings().getIntValue ("guitarKey", -1)); r.scale = settings().getIntValue ("guitarScale", 0); r.move = settings().getBoolValue ("guitarMove", false); return r; }
void Processor::notesFromCode (const juce::String& to, const std::vector<tl::CodeBridge::GridNote>& in) // ~toGrid
{
    MidiPart part; part.name = to; const auto low = to.toLowerCase(); for (auto* w : { "drum", "kit", "perc", "beat", "break" }) part.drums |= low.contains (w); for (auto& n : in) if (n.at >= 0 && n.at < 4096 && n.note >= 0 && n.note < 128) part.notes.push_back ({ n.at, juce::jlimit (0.02, 64.0, n.len), juce::roundToInt (n.note), juce::jlimit (1, 127, juce::roundToInt (n.vel)) }); if (part.notes.empty()) return; int t = -1; bool fresh = false; MidiPlaced r; const int pattern = patternIndex();
    edit ([&] (Song& s)
    {
        if (to.containsOnly ("0123456789") && to.getIntValue() >= 1 && to.getIntValue() <= (int) s.layout.size()) t = s.layout[(size_t) to.getIntValue() - 1]; for (int k : s.layout) if (t < 0 && s.tracks[(size_t) k].name.equalsIgnoreCase (to)) t = k; if (t < 0) { t = s.addTrack ((int) s.layout.size()); if (t < 0) return; s.tracks[(size_t) t].name = to.substring (0, 24); fresh = true; }
        const int inst = voiceFor (s, part, t, engine.currentInst, fresh); if (inst >= 0) r = placeMidi (s, part, t, pattern, inst); s.tidyGroups();
    });
    if (fresh && t >= 0) { engine.armed[(size_t) t] = false; engine.monitor[(size_t) t] = false; ui.curve[(size_t) t] = -1; } earSays = t < 0 ? juce::String ("There is no room for another channel") : juce::String (r.notes) + " notes written on " + model.tracks[(size_t) t].name + " by the code" + (r.lost > 0 ? ". " + juce::String (r.lost) + " did not fit" : juce::String()); earSaid = juce::Time::getMillisecondCounter(); sendChangeMessage();
}
void Processor::setGuitarRules (const GuitarRules& r) { settings().setValue ("guitarHand", r.hand); settings().setValue ("guitarKey", r.key); settings().setValue ("guitarScale", r.scale); settings().setValue ("guitarMove", r.move); engine.pickKeys = (int) keyMask (r.key, r.scale); engine.pickMove = r.move; sendChangeMessage(); }
void Processor::recordGuitar (int t, bool on) { edit ([=] (Song& s) { auto& x = s.tracks[(size_t) t]; x.recordNotes = on; if (on) { x.recordOwnOutput = x.recordCode = false; x.audio = true; } }); setArmed (t, on); }
// The audio goes in at once, and its notes follow as soon as they have been found.
bool Processor::findNotes (std::vector<SamplePtr> sounds, int inst, int patch)
{
    const auto mercy = GuitarEar::findMercy (plugins.known()); auto say = [this] (const juce::String& s) { earSays = s; earSaid = juce::Time::getMillisecondCounter(); sendChangeMessage(); };
    if (mercy == juce::File()) { say ("To find the notes of a guitar, Twinlane needs the plug-in Mercy Suite"); return false; }
    for (auto& s : sounds) { HeardTake t; t.sound = s; t.inst = inst >= 0 ? inst : patch >= 0 ? patch : engine.currentInst.load(); t.asked = inst >= 0; ear.listen (std::move (t), mercy); }
    sendChangeMessage(); return true;
}
void Processor::writeNotes()
{
    HeardTake t; if (! ear.collect (t)) return; auto say = [this] (const juce::String& s) { earSays = s; earSaid = juce::Time::getMillisecondCounter(); sendChangeMessage(); };
    if (t.problem.isNotEmpty()) return say ("Finding notes: " + t.problem); if (t.notes.empty()) { if (t.asked || earSays.isEmpty() || juce::Time::getMillisecondCounter() - earSaid > 8000) say ("No notes were heard in that recording"); return; } // a silent end of a take says nothing over the notes before it
    const int out = tidyGuitar (t.notes, guitarRules());
    // Wherever the recording is by now. If it was recorded over or deleted, its notes are not wanted either.
    auto s = model; int total = 0;
    for (auto& p : s.patterns) for (int k : s.layout)
    {
        auto& clips = p->tracks[(size_t) k].clips; if (std::none_of (clips.begin(), clips.end(), [&] (auto& c) { return c.sample == t.sound; })) continue;
        auto n = std::make_shared<Pattern> (*p); const auto w = writeHeard (n->tracks[(size_t) k], n->lines, t); if (w.notes == 0) continue;
        p = n; total += w.notes; auto& cols = s.tracks[(size_t) k].cols; cols = std::max (cols, w.cols);
    }
    if (total == 0) return; edit ([&] (Song& x) { x.patterns = s.patterns; x.tracks = s.tracks; }); say (juce::String (total) + (total == 1 ? " note" : " notes") + " written from the guitar" + (out > 0 ? ". " + juce::String (out) + " left out" + (guitarRules().key >= 0 ? " by the hand and the key" : ": no hand could have played them") : juce::String()));
}

void Processor::recordNote (const NoteEvent& n)
{
    if (n.stepInput) return stepNote (n); chordKeys.clear();
    if (n.pattern >= (int) model.patterns.size()) return;
    const int inst = n.inst >= 0 ? n.inst : engine.currentInst.load();
    const auto ip = inst < (int) model.instruments.size() ? model.instruments[(size_t) inst] : nullptr;
    if (! n.on && (! ui.recordOffs || ! ip || ! ip->stopsOnRelease())) return; // one-shots need no note-offs
    if (! n.on && ip->rack) if (const int k = ip->rack->padFor (n.note); k < 0 || ip->rack->pads[(size_t) k].mode != padGate) return;
    if (n.on) pushUndo();
    auto p = std::make_shared<Pattern> (*model.patterns[(size_t) n.pattern]);
    auto& pt = p->tracks[(size_t) n.track];
    if (n.line >= p->lines) return;
    const int cols = model.tracks[(size_t) n.track].cols;
    int c = 0;
    if (n.on) { c = pt.columnFor (n.line, n.note, n.delay, cols); if (c == cols) addColumn (n.track); }
    else
    {
        // Put the OFF in the column where this note last started.
        bool found = false;
        for (int back = 0; back < p->lines && ! found; ++back)
            for (int i = 0; i < cols && ! found; ++i)
                if (pt.cell ((n.line - back + p->lines) % p->lines, i).note == n.note) { c = i; found = true; }
        if (! found || pt.cell (n.line, c).note != kEmpty) return;
    }
    pt.cell (n.line, c) = n.on ? Cell { n.note, inst, n.vel, n.delay } : Cell { kOff, -1, -1, n.delay };
    model.patterns[(size_t) n.pattern] = p;
    publish();
}

void Processor::removeColumn (int t, int c, bool undoable)
{
    if (model.tracks[(size_t) t].cols < 2) return; edit ([&] (Song& s) { dropColumn (s.patterns, t, c); --s.tracks[(size_t) t].cols; }, undoable); const int cols = model.tracks[(size_t) t].cols;
    if (t == ui.track && (ui.sub / 7 > c || ui.sub / 7 >= cols)) ui.sub = std::max (0, ui.sub - 7); hadNotes[(size_t) t] = notesIn (model.patterns, t); for (int k = c; k < kCols; ++k) emptied[(size_t) t][(size_t) k] = k + 1 < kCols && emptied[(size_t) t][(size_t) k + 1]; sendChangeMessage();
}
// A column that held notes and no longer does closes. One that was just added stays, for it is there to be written in. So does the one the cursor
// is in after a single note was deleted, until the cursor leaves, because another note may be on its way.
void Processor::tidyColumns()
{
    const bool fresh = tidiedSong != songsOpened; if (tidied != published.get() || fresh)
    {
        tidied = published.get(); tidiedSong = songsOpened; for (int t : model.layout) { const auto k = (size_t) t; if (model.tracks[k].cols < 2) { hadNotes[k] = {}; emptied[k] = {}; if (! fresh) { hadNotes[k] = notesIn (model.patterns, t); } continue; } const auto now = notesIn (model.patterns, t); for (size_t c = 0; c < (size_t) kCols; ++c) { if (now[c] > 0 || fresh) emptied[k][c] = false; else if (hadNotes[k][c] > 0) { emptied[k][c] = true; if (hadNotes[k][c] > 1 && t == ui.track && (int) c == ui.sub / 7) wiped = { t, (int) c }; } } hadNotes[k] = now; }
    }
    for (int t : model.layout) for (int c = model.tracks[(size_t) t].cols; --c >= 0;) if (emptied[(size_t) t][(size_t) c] && model.tracks[(size_t) t].cols > 1 && (t != ui.track || ui.sub / 7 != c || (wiped.first == t && wiped.second == c))) removeColumn (t, c, false);
    wiped = { -1, -1 }; tidied = published.get();
}

// Notes at the same moment each need a column, so a track gets another when it runs out.
void Processor::addColumn (int t)
{
    auto& c = model.tracks[(size_t) t].cols; if (c >= kCols) return; if (t == ui.track && ui.sub >= c * 7) ui.sub += 7; ++c; if (t == ui.track && ui.sub < c * 7 && model.tracks[(size_t) t].compact()) ui.sub = ui.sub / 7 * 7 + Track::settle (ui.sub % 7); // the cursor stays on the same setting
}

// A note put in while the song is stopped. With Chord on, everything held down together goes on one line, and the cursor moves on when it is let go.
void Processor::stepNote (const NoteEvent& n)
{
    if (! n.on) { if (chordKeys.erase (n.note) > 0 && chordKeys.empty()) { ui.line = (ui.line + ui.step) % pattern().lines; sendChangeMessage(); } return; }
    const bool first = chordKeys.empty(); if (! ui.chord && n.track == ui.track) { chordKeys.clear(); return insertAtCursor (n.note, n.vel); }
    if (n.pattern >= (int) model.patterns.size()) return; if (first || ! ui.chord) pushUndo(); auto p = std::make_shared<Pattern> (*model.patterns[(size_t) n.pattern]); auto& pt = p->tracks[(size_t) n.track]; const int line = juce::jlimit (0, p->lines - 1, ui.line), cols = model.tracks[(size_t) n.track].cols;
    int c = first && n.track == ui.track ? std::min (ui.sub / 7, cols - 1) : pt.columnFor (line, n.note, 0, cols); if (c == cols) addColumn (n.track);
    pt.cell (line, c) = { n.note, n.inst >= 0 ? n.inst : engine.currentInst.load(), n.vel, 0 }; model.patterns[(size_t) n.pattern] = p; if (ui.chord) chordKeys.insert (n.note); else ui.line = (line + ui.step) % p->lines; publish();
}

void Processor::insertAtCursor (int note, int vel)
{
    const int col = std::min (ui.sub / 7, model.tracks[(size_t) ui.track].cols - 1), line = juce::jlimit (0, pattern().lines - 1, ui.line);
    editTrack (ui.track, [&] (PatternTrack& t, int) { t.cell (line, col) = note == kOff ? Cell { kOff, -1, -1, 0 } : Cell { note, engine.currentInst.load(), vel, 0 }; });
    ui.line = (line + ui.step) % pattern().lines;
}

void Processor::bounce (int t)
{
    const int pi = patternIndex();
    auto b = bounceTriggers (model, pi, t, rate());
    auto d = std::make_shared<SampleData>();
    d->rate = rate(); d->name = model.tracks[(size_t) t].name + " bounce"; d->audio = std::move (b.audio); d->buildPeaks();
    Clip c; c.sample = d; c.length = d->length(); c.warp = b.warp;
    c.samplesPerLine = (double) d->length() / pattern().lines;
    if (const auto& tr = model.tracks[(size_t) t]; tr.twinOwn) { c.warp = nullptr; c.samplesPerLine = samplesPerLine (model, rate()) / tr.twinPart(); } // on a clock of its own it plays at the speed it was made
    edit ([&] (Song& s)
    {
        auto p = std::make_shared<Pattern> (*s.patterns[(size_t) pi]);
        p->tracks[(size_t) t].overlay (c); s.patterns[(size_t) pi] = p;
        s.tracks[(size_t) t].triggers = false; s.tracks[(size_t) t].audio = true;
    });
}

void Processor::prepareToPlay (double r, int block)
{
    keys.reset (r); for (auto& b : boards) { b.collector.reset (r); b.buffer.ensureSize (4096); }
    inputCopy.setSize (2, std::max (block, 16));
    plugins.prepare (r); engine.prepare (r, block); if (room) room->prepare (r, block); load.reset (r, block); if (library && std::abs (library->rate - r) > 0.5) feedLibrary();
}

bool Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(); for (int k = 1; k < l.outputBuses.size(); ++k) if (! l.outputBuses[k].isDisabled() && l.outputBuses[k] != juce::AudioChannelSet::stereo()) return false;
    return (l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() || l.getMainOutputChannelSet() == juce::AudioChannelSet::create5point1())
        && (in.isDisabled() || in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    lastBlock = juce::Time::getMillisecondCounter(); const int n = buffer.getNumSamples();
    if (n == 0) return;
    const juce::AudioProcessLoadMeasurer::ScopedTimer timing (load, n);
    if (inHost()) for (const auto m : midi) if (m.numBytes == 3 && (m.data[0] & 0xf0) == 0x90 && m.data[2] > 0) { hostNote = m.data[1]; hostMidiAt = juce::Time::getMillisecondCounter(); }
    engine.pedals (midi); if (inHost() || ! boardsOn) engine.mapPads (midi, -1, -1, true); keys.removeNextBlockOfMessages (midi, n);
    const int ins = std::min (2, getMainBusNumInputChannels());
    if (inputCopy.getNumSamples() < n) inputCopy.setSize (2, n);
    for (int c = 0; c < ins; ++c) inputCopy.copyFrom (c, 0, buffer, c, 0, n);
    if (const int mode = inputMode; ins == 2 && mode > 0) inputCopy.copyFrom (mode == 1 ? 1 : 0, 0, inputCopy, mode == 1 ? 0 : 1, 0, n); // a guitar in one socket, on both sides
    juce::AudioBuffer<float> in (inputCopy.getArrayOfWritePointers(), ins, n), out (buffer.getArrayOfWritePointers(), getMainBusNumOutputChannels() >= 6 ? 6 : 2, n);

    engine.direct = {}; for (int k = 1; k < getBusCount (false) && k <= Engine::kDirect; ++k) if (getChannelCountOfBus (false, k) == 2) { const int at = getChannelIndexInProcessBlockBuffer (false, k, 0); if (at + 1 < buffer.getNumChannels()) { buffer.clear (at, 0, n); buffer.clear (at + 1, 0, n); engine.direct[(size_t) k - 1] = { buffer.getWritePointer (at), buffer.getWritePointer (at + 1) }; } }
    HostInfo h;
    if (wrapperType != wrapperType_Standalone)
        if (auto* ph = getPlayHead())
            if (auto p = ph->getPosition(); p && p->getBpm() && p->getPpqPosition())
                h = { *p->getBpm() > 1, p->getIsPlaying(), *p->getBpm(), *p->getPpqPosition() };
    engine.numPlayers = boardsOn ? (int) boards.size() : 0; for (int i = 0; i < engine.numPlayers; ++i) { auto& b = boards[(size_t) i]; b.buffer.clear(); b.collector.removeNextBlockOfMessages (b.buffer, n); engine.pedals (b.buffer); engine.mapPads (b.buffer, b.inst, i, b.mapped, b.pads); engine.players[(size_t) i] = { &b.buffer, b.track, b.inst }; }
    engine.process (out, in, midi, h); if (auto* v = roomNow.load()) v->process (out);
    midi.clear();
}

void Processor::getStateInformation (juce::MemoryBlock& mb)
{
    SongPtr s;
    { const juce::ScopedLock sl (stateLock); s = published; }
    { juce::MemoryOutputStream out (mb, false); if (plugins.enabled && juce::MessageManager::existsAndIsCurrentThread()) { if (room) room->keep (true); auto w = plugins.withStates (*s); engine.keepLoops (w); saveSong (w, out); } else { auto w = *s; engine.keepLoops (w); saveSong (w, out); } }
    if (wrapperType == wrapperType_Standalone && songFile.isNotEmpty()) { const auto n = (int) songFile.getNumBytesAsUTF8(); juce::MemoryOutputStream end (mb, true); end.write (songFile.toRawUTF8(), (size_t) n); end.writeInt (n); end.writeInt (kFileMark); } // the session that comes back knows its file. Behind the song, so that a path never gets into a file that is shared
}
void Processor::setStateInformation (const void* d, int n)
{
    juce::String from; if (n > 8 && (int) juce::ByteOrder::littleEndianInt ((const char*) d + n - 4) == kFileMark) if (const int k = (int) juce::ByteOrder::littleEndianInt ((const char*) d + n - 8); k > 0 && k < n - 8) { from = juce::String::fromUTF8 ((const char*) d + n - 8 - k, k); n -= k + 8; }
    juce::MemoryInputStream in (d, (size_t) n, false);
    auto s = loadSong (in);
    if (! s) return; songFile = from;
    if (juce::MessageManager::existsAndIsCurrentThread()) { plugins.forget(); model = *s; undos.clear(); redos.clear(); codeTried = false; publish(); return; }
    { const juce::ScopedLock sl (stateLock); published = s; }
    juce::MessageManager::callAsync ([w = juce::WeakReference<Processor> (this), s] { if (w) { w->plugins.forget(); w->model = *s; w->undos.clear(); w->redos.clear(); w->codeTried = false; w->publish(); } });
}

// ---------------------------------------------------------------- SuperCollider
// Code in a project can do anything a program can, so a file's code only starts by itself if it
// has been run on this computer before.
static juce::String fingerprint (const juce::String& s) { const auto t = s.trim().replace ("\r", ""); return juce::SHA256 (t.toRawUTF8(), t.getNumBytesAsUTF8()).toHexString().substring (0, 32); }
bool Processor::allowed (const juce::String& s) const { return s == kPartText || settings().getValue ("allowedCode").contains (fingerprint (s)); }
// Pads with code: those with permission are kept ready; a file's own wait, like its clips.
static void eachPadCode (const Song& s, const std::function<void (int, int, const Pad&)>& f) { for (size_t i = 0; i < s.instruments.size(); ++i) if (const auto& x = s.instruments[i]; x && x->rack) for (int k = 0; k < kPads; ++k) if (const auto& p = x->rack->pads[(size_t) k]; p.useCode && p.plays != padSample && p.code.containsNonWhitespaceChars()) f ((int) i, k, p); }
void Processor::allow (const juce::String& text) { if (allowed (text)) return; auto k = juce::StringArray::fromTokens (settings().getValue ("allowedCode"), " ", ""); k.add (fingerprint (text)); if (k.size() > 3000) k.removeRange (0, 500); settings().setValue ("allowedCode", k.joinIntoString (" ")); padsDirty = true; }
void Processor::feedSynths()
{
    if (auto& f = ScForge::get(); f.wants()) { if (code.state == CodeBridge::off) startCode(); f.poll (code, juce::Time::getMillisecondCounter()); }
    const bool ready = code.state == CodeBridge::ready, start = ready && ! synthsStarted; synthsStarted = ready; if (mySynths.poll (code, start)) { takeSynths (std::exchange (mySynths.fresh, {})); padState = -1; sendChangeMessage(); } // pads may have been waiting for one of them
    if (mySynths.pending() && ! codeTried && code.state == CodeBridge::off) startCode(); // only SuperCollider can read them
}
// A synth you changed: everything in the song that plays it moves over, and keeps its settings by name.
void Processor::takeSynths (const juce::StringArray& names)
{
    bool any = false; auto take = [&] (const std::shared_ptr<const LibPatch>& l) -> std::shared_ptr<const LibPatch> { if (! l || ! names.contains (l->name) || ! synthLibrary()[(size_t) l->index].user) return l; const int k = librarySynth (l->name); if (k < 0 || k == l->index) return l; auto n = std::make_shared<LibPatch> (*makeLibrary (k)->lib); const auto &a = synthLibrary()[(size_t) l->index].params, &b = synthLibrary()[(size_t) k].params; for (size_t i = 0; i < b.size(); ++i) for (size_t j = 0; j < a.size() && j < l->v.size(); ++j) if (a[j].name == b[i].name && std::abs (a[j].value (l->v[j]) - a[j].reset) > 1.0e-4f) n->v[i] = b[i].knob (a[j].value (l->v[j])); any = true; return n; };
    auto s = model; for (auto& i : s.instruments) { if (! i) continue; if (i->lib) if (auto n = take (i->lib); n != i->lib) { auto q = std::make_shared<Instrument> (*i); q->lib = n; i = q; } if (i->rack) { auto r = std::make_shared<Rack> (*i->rack); bool here = false; for (auto& x : r->pads) if (auto n = take (x.lib); n != x.lib) { x.lib = n; here = true; } if (here) { auto q = std::make_shared<Instrument> (*i); q->rack = r; i = q; } } } if (any) { model = s; publish(); }
}
void Processor::feedPads()
{
    if (! padsDirty && code.state == padState) return; if (code.state != CodeBridge::ready) { bool any = false; eachPadCode (model, [&] (int, int, const Pad& p) { any |= allowed (p.code); }); padState = code.state; padsDirty = false; if (any && code.state == CodeBridge::off && ! codeTried) startCode(); return; }
    padsDirty = false; padState = code.state; eachPadCode (model, [this] (int i, int k, const Pad& p) { const auto it = code.padCode.find ({ i, k }); if (allowed (p.code) && (it == code.padCode.end() || it->second != p.code)) code.sendPad (i, k, p.code); });
}
void Processor::allowAll() { eachPadCode (model, [&] (int, int, const Pad& x) { allow (x.code); }); for (int c = 0; c < kCodeChannels; ++c) if (c == kMaster || model.has (c)) for (auto& x : model.codeOf (c).text) if (x.isNotEmpty()) allow (x); }
int Processor::unallowed() const { int n = 0; eachPadCode (model, [&] (int, int, const Pad& p) { n += ! allowed (p.code); }); for (int c = 0; c < kCodeChannels; ++c) if (c == kMaster || model.has (c)) for (int r = 0; r < kCodeRows; ++r) n += (model.codeOf (c).runs (r) || (c != kMaster && r < kClips && model.codeOf (c).text[(size_t) r].isNotEmpty() && stepped (c, r))) && ! allowed (model.codeOf (c).text[(size_t) r]); return n; }
void Processor::startCode() { codeTried = true; code.start (rate()); }
void Processor::setCodeText (int c, int r, const juce::String& t) { if (model.codeOf (c).text[(size_t) r] != t) edit ([&] (Song& s) { s.codeOf (c).text[(size_t) r] = t; }); }
void Processor::setBlockLanguage (int c, int r, const juce::String& k) { edit ([&] (Song& s) { s.codeOf (c).lang[(size_t) r] = k; }); }
void Processor::fillBlock (int c, int r, const juce::String& t, const juce::String& k, const juce::String& n) { edit ([&] (Song& s) { auto& x = s.codeOf (c); x.text[(size_t) r] = t; x.lang[(size_t) r] = k; x.names[(size_t) r] = n; }); }
void Processor::nameBlock (int c, int r, const juce::String& n) { edit ([&] (Song& s) { s.codeOf (c).names[(size_t) r] = n; }); }
// Blocks of code: added to a channel's stack, taken out, and put elsewhere in it or in another channel's. Steps in the code lane that start one go along.
int Processor::addBlock (int c, bool effect, int at, const juce::String& text, const juce::String& lang, const juce::String& name)
{
    const int r = model.codeOf (c).freeRow (effect); if (r < 0) return -1; edit ([&] (Song& s) { auto& x = s.codeOf (c); x.order = x.blocks(); x.order.insert (x.order.begin() + juce::jlimit (0, (int) x.order.size(), at < 0 ? (int) x.order.size() : at), r); x.text[(size_t) r] = text; x.lang[(size_t) r] = lang; x.names[(size_t) r] = name; }); return r;
}
void Processor::removeBlock (int c, int r)
{
    if (model.codeOf (c).runs (r)) stopCode (c, r); edit ([&] (Song& s)
    {
        auto& x = s.codeOf (c); x.order = x.blocks(); std::erase (x.order, r); x.text[(size_t) r] = {}; x.lang[(size_t) r] = {}; x.names[(size_t) r] = {}; std::erase_if (s.launches, [=] (auto& k) { return k.does == LaunchKey::clip && k.channel == c && k.row == r; }); if (! isFxRow (r)) x.parts[(size_t) r] = nullptr; if (x.order.empty()) x.order.push_back (0); if (isFxRow (r) || c == kMaster) return;
        for (auto& ref : s.patterns) { bool used = false; for (auto& q : ref->tracks[(size_t) c].code) used |= q.clip == r; if (! used) continue; auto p = std::make_shared<Pattern> (*ref); std::erase_if (p->tracks[(size_t) c].code, [r] (auto& q) { return q.clip == r; }); ref = p; }
    });
}
int Processor::moveBlock (int c, int r, int c2, int at, bool copy) // at: before which block of the new stack. Returns its number there, or -1 when that stack is full
{
    const auto part = isFxRow (r) ? StackClipPtr() : model.codeOf (c).parts[(size_t) r]; if (part && c2 == kMaster) return -1;
    if (copy && part) return addPart (c2, at, part, juce::String (model.codeOf (c).names[(size_t) r]));
    if (copy) { const auto& x = model.codeOf (c); return addBlock (c2, isFxRow (r), at, juce::String (x.text[(size_t) r]), juce::String (x.lang[(size_t) r]), juce::String (x.names[(size_t) r])); }
    if (c == c2) { edit ([&] (Song& s) { auto& x = s.codeOf (c); auto v = x.blocks(); const auto i = std::find (v.begin(), v.end(), r); if (i == v.end()) return; const int was = (int) (i - v.begin()); v.erase (i); v.insert (v.begin() + juce::jlimit (0, (int) v.size(), at > was ? at - 1 : at), r); x.order = v; }); return r; }
    const int to = model.codeOf (c2).freeRow (isFxRow (r)); if (to < 0) return -1; const bool on = model.codeOf (c).runs (r); if (on) stopCode (c, r);
    edit ([&] (Song& s) { auto& a = s.codeOf (c); auto& b = s.codeOf (c2); a.order = a.blocks(); b.order = b.blocks(); std::erase (a.order, r); if (a.order.empty()) a.order.push_back (0); b.order.insert (b.order.begin() + juce::jlimit (0, (int) b.order.size(), at), to); a.take (r, b, to); for (auto& k : s.launches) if (k.does == LaunchKey::clip && k.channel == c && k.row == r) { k.channel = c2; k.row = to; } if (! isFxRow (r)) moveClipSteps (s.patterns, c, r, c2, to); });
    if (on) launchCode (c2, to); return to;
}
int Processor::addSendTrack() { for (int c = 0; c < kReturns; ++c) if (! model.hasBack (c)) { edit ([c] (Song& s) { s.returns[(size_t) c].shown = true; }); return c; } return -1; }
void Processor::removeSendTrack (int c) { edit ([this, c] (Song& s) { for (auto& x : s.returns[(size_t) c].fx) eraseCurves (s, [&] (int key) { return x.owns (key); }); eraseCurves (s, [&] (int key) { return key == kReturnVolKey + c; }); s.returns[(size_t) c] = {}; }); } // what was sent there goes nowhere until there is one again
// Everything that sounds, whatever makes it. What was on in the song comes back with Play, and a looper keeps what it holds.
void Processor::silence()
{
    engine.panic(); engine.stop(); wanted.clear(); engine.audition (nullptr); for (int ch = 1; ch <= 16; ++ch) keys.addMessageToQueue (juce::MidiMessage::allNotesOff (ch).withTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001)); stopPattern(); stopTerm();
    for (int c = 0; c < kCodeChannels; ++c) { if (c < kTracks) engine.askPart (c, -1, -1); for (int r = 0; r < kClips; ++r) if (c == kMaster || model.has (c)) { const auto& x = model.codeOf (c); if (x.native (r)) engine.blocks->stop (c, r); else if (x.part (r) == nullptr && code.cells[(size_t) c][(size_t) r] != CodeBridge::stopped) code.stop (c, r); } }
    if (code.state == CodeBridge::ready) code.eval ("CmdPeriod.run"); engine.panic(); earSays = "All sound is stopped. Play starts the song again"; earSaid = juce::Time::getMillisecondCounter(); sendChangeMessage();
}
void Processor::silenceTick() // 60 times a second, whatever the window is doing
{
    if (silenceLearn) { if (const int h = engine.pedalHeard.exchange (-1); h >= 0) { silenceLearn = false; engine.silenceKey = h; settings().setValue ("silenceKey", h); earSays = "That now stops all sound"; earSaid = juce::Time::getMillisecondCounter(); } }
    if (engine.silenceAsked.exchange (false)) silence();
    const bool down = ! inHost() && juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::F12Key) && juce::Process::isForegroundProcess(); if (down && ! silenceDown) silence(); silenceDown = down; // in every window of the program
}
// ---- pads that start clips, and notes that go into one
void Processor::learnLaunch (int does, int c, int r) { launchLearn = LaunchKey { 0, does, c, r }; silenceLearn = false; engine.pedalHeard = -1; engine.pedalLearn = true; earSays = "Now hit a pad, key or button. Esc leaves it as it was"; earSaid = juce::Time::getMillisecondCounter(); sendChangeMessage(); }
void Processor::forgetLaunch (int does, int c, int r) { edit ([=] (Song& s) { std::erase_if (s.launches, [=] (auto& k) { return k.same ({ 0, does, c, r }); }); }); }
void Processor::launchTick()
{
    if (launchLearn) if (const int h = engine.pedalHeard.exchange (-1); h >= 0)
    {
        auto k = *launchLearn; launchLearn.reset(); k.key = engine.pedalChannel * 256 + h; if (h == engine.silenceKey) earSays = "That one stops all sound. Choose another"; else { edit ([&] (Song& s) { std::erase_if (s.launches, [&] (auto& x) { return x.key == k.key || x.same (k); }); s.launches.push_back (k); }); earSays = k.name() + " now " + (k.does == LaunchKey::clip ? "starts this clip" : k.does == LaunchKey::stop ? "stops this channel's clips" : "starts scene " + juce::String (k.row + 1)); } earSaid = juce::Time::getMillisecondCounter(); sendChangeMessage();
    }
    for (int key; engine.popLaunch (key);) for (const auto& k : std::vector<LaunchKey> (model.launches)) if (k.key == key) { if (k.does == LaunchKey::scene) launchScene (k.row); else if (k.channel == kMaster || model.has (k.channel)) { if (k.does == LaunchKey::stop) stopChannel (k.channel); else if (model.codeOf (k.channel).text[(size_t) k.row].containsNonWhitespaceChars()) launchCode (k.channel, k.row); } break; }
    if (const int into = engine.partRec; into >= 0) { const int c = into / kClips; if (engine.playing) partRan = true; const auto* x = model.has (c) ? model.codeOf (c).part (into % kClips) : nullptr; if (x == nullptr || x->sound || (partRan && ! engine.playing)) { engine.partRec = -1; sendChangeMessage(); } }
}
void Processor::launchScene (int n) // the same place in every channel's clips. A channel that has nothing there stops
{
    std::vector<int> all (model.layout.begin(), model.layout.end()); all.push_back (kMaster); for (int c : all) { int r = -1, k = 0; for (int q : model.codeOf (c).blocks()) if (! isFxRow (q) && k++ == n) r = q; if (r >= 0 && model.codeOf (c).text[(size_t) r].containsNonWhitespaceChars()) launchCode (c, r); else if (c != kMaster && model.codeOf (c).playing >= 0) stopCode (c, model.codeOf (c).playing); }
}
void Processor::stopChannel (int c) { for (int r = 0; r < kClips; ++r) if (model.codeOf (c).runs (r) || code.cells[(size_t) c][(size_t) r] == CodeBridge::playing) stopCode (c, r); }
void Processor::recordNotesTo (int c, int r)
{
    if (notesGoTo (c, r)) { engine.partRec = -1; sendChangeMessage(); return; } const auto* x = c == kMaster ? nullptr : model.codeOf (c).part (r); if (x == nullptr || x->sound) return; selectTrack (c); partRan = partMarked = false; engine.partRec = c * kClips + r; if (engine.partRow[(size_t) c] != r) launchCode (c, r); if (! engine.playing) togglePlay(); sendChangeMessage();
}
void Processor::recordPartNote (const NoteEvent& n)
{
    if (! model.has (n.track)) return; const auto* was = model.codeOf (n.track).part (n.pattern); if (was == nullptr || was->sound || n.line >= was->lines) return; const int inst = n.inst >= 0 ? n.inst : engine.currentInst.load(); const auto ip = inst < (int) model.instruments.size() ? model.instruments[(size_t) inst] : nullptr;
    if (! n.on && (! ui.recordOffs || ! ip || ! ip->stopsOnRelease())) return; if (! n.on && ip->rack) if (const int k = ip->rack->padFor (n.note); k < 0 || ip->rack->pads[(size_t) k].mode != padGate) return;
    auto p = std::make_shared<StackClip> (*was); auto& pt = p->body; int c = 0;
    if (n.on) { c = pt.columnFor (n.line, n.note, n.delay, kCols); if (c >= kCols) return; }
    else { bool found = false; for (int back = 0; back < p->lines && ! found; ++back) for (int i = 0; i < kCols && ! found; ++i) if (pt.cell ((n.line - back + p->lines) % p->lines, i).note == n.note) { c = i; found = true; } if (! found || pt.cell (n.line, c).note != kEmpty) return; }
    if (! std::exchange (partMarked, true)) pushUndo(); // one undo takes back the whole take
    pt.cell (n.line, c) = n.on ? Cell { n.note, inst, n.vel, n.delay } : Cell { kOff, -1, -1, n.delay }; model.codeOf (n.track).parts[(size_t) n.pattern] = p; publish();
}
// ---- clips of notes and of sound, in the same stacks
int Processor::addPart (int c, int at, StackClipPtr p, const juce::String& name, int into) // into: an empty block that takes it
{
    if (c == kMaster || p == nullptr) return -1; int r = into; if (r < 0 || model.codeOf (c).text[(size_t) r].containsNonWhitespaceChars()) r = addBlock (c, false, at, kPartText, p->sound ? kPartSound : kPartNotes, name); if (r < 0) return -1; edit ([&] (Song& s) { s.codeOf (c).setPart (r, p, name); }, into >= 0 && r == into); return r;
}
void Processor::editPart (int c, int r, const std::function<StackClipPtr (const StackClip&)>& f, bool undoable) { const auto* p = c == kMaster ? nullptr : model.codeOf (c).part (r); if (p == nullptr) return; const auto n = f (*p); if (n == nullptr) return; edit ([&] (Song& s) { s.codeOf (c).parts[(size_t) r] = n; }, undoable); }
void Processor::partTick()
{
    engine.partsHushed = hushed; bool changed = false; for (int t = 0; t < kTracks; ++t) for (int r = 0; r < kClips; ++r)
    {
        auto& cell = code.cells[(size_t) t][(size_t) r]; const bool mine = model.has (t) && model.codeOf (t).part (r) != nullptr; auto& was = wasPart[(size_t) (t * kClips + r)]; if (! mine) { if (was) { was = false; cell = CodeBridge::stopped; changed = true; } continue; } was = true;
        const bool plays = engine.partRow[(size_t) t] == r; const int now = plays ? CodeBridge::playing : engine.partNext[(size_t) t] == r ? CodeBridge::queued : model.codeOf (t).playing == r && ! engine.playing ? CodeBridge::armed : CodeBridge::stopped; if (now == cell) continue;
        if (now == CodeBridge::playing) for (int k = 0; k < kClips; ++k) if (model.codeOf (t).part (k) == nullptr && code.cells[(size_t) t][(size_t) k] == CodeBridge::playing) { if (model.codeOf (t).native (k)) engine.blocks->stop (t, k); else if (code.state == CodeBridge::ready) code.stop (t, k); } // one instrument at a time
        cell = now; changed = true;
    }
    if (changed) sendChangeMessage();
}
void Processor::launchCode (int c, int r)
{
    if (model.codeOf (c).part (r) != nullptr) { for (int k = 0; k < kClips; ++k) wanted.erase ({ c, k }); setHushed (false); edit ([&] (Song& s) { s.codeOf (c).playing = r; }, false); engine.askPart (c, r, code.quantBars); engine.blocks->stopClips (c, code.quantBars); sendChangeMessage(); return; } if (! isFxRow (r) && c != kMaster) engine.askPart (c, -1, code.quantBars);
    const auto text = model.codeOf (c).text[(size_t) r]; if (! text.containsNonWhitespaceChars()) return stopCode (c, r);
    allow (text); setHushed (false);
    edit ([&] (Song& s) { auto& x = s.codeOf (c); if (isFxRow (r)) x.setFx (r, true); else x.playing = r; }, false);
    if (const auto& x = model.codeOf (c); x.native (r)) { playBlock (c, r); return; } if (! isFxRow (r)) engine.blocks->stopClips (c, code.quantBars);
    if (code.state == CodeBridge::ready) { code.run (c, r, text); return; }
    if (r < kClips) for (int k = 0; k < kClips; ++k) wanted.erase ({ c, k });
    wanted.insert ({ c, r }); startCode();
}
void Processor::stopCode (int c, int r)
{
    wanted.erase ({ c, r }); if (isFxRow (r) || model.codeOf (c).playing == r) edit ([&] (Song& s) { auto& x = s.codeOf (c); if (isFxRow (r)) x.setFx (r, false); else x.playing = -1; }, false);
    if (model.codeOf (c).native (r) || made[(size_t) BlockRack::at (c, r)].on) { engine.blocks->stop (c, r); made[(size_t) BlockRack::at (c, r)] = {}; code.cells[(size_t) c][(size_t) r] = CodeBridge::stopped; sendChangeMessage(); if (model.codeOf (c).native (r)) return; }
    if (! isFxRow (r) && code.loose[(size_t) c] && code.state == CodeBridge::ready) // sounds it started itself: stop everything, then bring back what should go on
    {
        code.loose.fill (false); code.eval ("CmdPeriod.run"); std::vector<std::pair<int, int>> others; for (int k = 0; k < kCodeChannels; ++k) for (int q = 0; q < kCodeRows; ++q) if ((k != c || isFxRow (q)) && code.cells[(size_t) k][(size_t) q] == CodeBridge::playing) others.push_back ({ k, q });
        juce::Timer::callAfterDelay (350, [this, others, ok = std::weak_ptr<int> (living)] { if (ok.expired() || code.state != CodeBridge::ready) return; for (auto [k, q] : others) if ((k == kMaster || model.has (k)) && model.codeOf (k).runs (q)) code.run (k, q, model.codeOf (k).text[(size_t) q]); });
    }
    if (model.codeOf (c).part (r) != nullptr) { if (engine.partRow[(size_t) c] == r || engine.partNext[(size_t) c] == r) engine.askPart (c, -1, -1); sendChangeMessage(); return; }
    code.stop (c, r); sendChangeMessage();
}
// Code goes into the twinlane as it is made, before any effect, so the effects stay free to change afterwards.
juce::String Processor::recordCode (int c, int row)
{
    if (const int to = codeGoesTo (c); to != c && ! codeRecording (c)) return "These clips play through " + (to == kMaster ? juce::String ("the master") : model.tracks[(size_t) to].name) + ", so record them there.";
    if (c == kMaster)
    {
        if (rec.state != recIdle) { finishRecording(); return {}; }
        const int was = ui.track; const bool master = ui.master; const int t = addTrack ((int) model.layout.size()); if (t < 0) return "There is no room for another track.";
        edit ([t] (Song& s) { auto& x = s.tracks[(size_t) t]; x.name = "Master take"; x.mute = true; x.audio = true; }, false); if (model.has (was)) selectTrack (was); if (master) selectMaster();
        engine.readCapture (rec.l, rec.r); rec.l.clear(); rec.r.clear(); rec.from = 0; rec.track = t; rec.line = 0; rec.pattern = patternIndex(); rec.slot = -1; rec.goTo = toLane; rec.mix = true; rec.code = false; engine.captureActive = Engine::fromOutput; rec.state = recRunning;
        if (! engine.playing) togglePlay(); engine.capturing = true; sendChangeMessage(); return {};
    }
    if (codeRecording (c)) { endCodeRecord (c); return {}; } if (const auto& x = model.codeOf (c); x.part (x.playing) != nullptr || (x.playing < 0 && x.part (row) != nullptr)) return "This is a clip of " + juce::String (x.part (x.playing >= 0 ? x.playing : row)->sound ? "sound. To have it in the twinlane, select it and press To the twinlane." : "notes. To have them in the grid, select it and press To the grid.");
    const auto& x = model.codeOf (c); if (x.playing < 0) { if (row < 0 || row >= kClips || ! x.text[(size_t) row].containsNonWhitespaceChars()) { row = -1; for (int k = kClips; --k >= 0;) if (x.text[(size_t) k].containsNonWhitespaceChars() && x.part (k) == nullptr) row = k; } if (row < 0) return "This channel has no clip to record. Write one, or pick one from Examples."; launchCode (c, row); }
    edit ([c] (Song& s) { s.tracks[(size_t) c].recordCode = true; s.tracks[(size_t) c].audio = true; }, false); setArmed (c, true);
    if (! engine.recording) { recForCode = true; setRecording (true); } if (! engine.playing) togglePlay(); sendChangeMessage(); return {};
}
// The clip stops as its recording ends, so that the twinlane takes over instead of doubling it.
void Processor::endCodeRecord (int c)
{
    setArmed (c, false); edit ([c] (Song& s) { s.tracks[(size_t) c].recordCode = false; }, false); for (int r = 0; r < kClips; ++r) if (model.codeOf (c).playing == r) stopCode (c, r);
    if (recForCode && ! anyCodeRecording()) { recForCode = false; setRecording (false); }
}
juce::String Processor::sampleCode (int c, int bars, bool onPad, const juce::String& name, const std::function<void()>& run)
{
    if (rec.state != recIdle) { if (rec.code) { finishRecording(); return {}; } return "Something else is being recorded. Stop that first."; }
    if (! (onPad && padChosen()) && emptySlot (-1) < 0) return "Every instrument slot is full.";
    engine.audition (nullptr); engine.readCapture (rec.l, rec.r); rec.l.clear(); rec.r.clear(); rec.take = nullptr; rec.track = ui.track; rec.line = ui.line; rec.pattern = patternIndex(); rec.slot = -1; rec.mix = false; rec.code = true; rec.name = name.trim().isEmpty() ? juce::String ("Code") : name.trim(); rec.pad = ui.pad; rec.goTo = onPad && padChosen() ? toPad : toInstrument; rec.from = rec.skip = 0;
    const double bar = std::max (0.25, model.sheet.beats * 4.0 / std::max (1, model.sheet.unit)); rec.limit = bars > 0 ? (size_t) std::llround (rate() * 60 / std::max (1.0, clockBpm (c)) * bar * bars) : 0;
    const bool sounds = engine.codeHeard[(size_t) c] > 0; engine.captureActive = Engine::fromCode; engine.captureChannel = c; engine.captureBeats = sounds && bars > 0 ? bar : 0.0; rec.state = sounds ? recRunning : recWaiting; engine.capturing = true;
    if (! sounds && run) run(); sendChangeMessage(); return {};
}
void Processor::recordAllCode()
{
    if (anyCodeRecording()) { for (int t : std::vector<int> (model.layout)) if (codeRecording (t)) endCodeRecord (t); return; }
    for (int t : std::vector<int> (model.layout)) if (model.codeOf (t).playing >= 0) recordCode (t, -1);
}
void Processor::codeReady()
{
    codeInsts = model.instruments; code.sendSamples (model); const bool now = engine.playing;
    for (int c = 0; c < kCodeChannels; ++c) if (c == kMaster || model.has (c)) for (int r = 0; r < kCodeRows; ++r)
        if (const auto& x = model.codeOf (c); x.runs (r) && ! x.native (r) && x.part (r) == nullptr) { if (allowed (x.text[(size_t) r])) code.run (c, r, x.text[(size_t) r], ! isFxRow (r) && ! now && wanted.count ({ c, r }) == 0); else code.cells[(size_t) c][(size_t) r] = CodeBridge::waiting; }
    wanted.clear(); sendChangeMessage();
}
bool Processor::stepped (int t, int clip) const { for (auto& p : model.patterns) for (auto& c : p->tracks[(size_t) t].code) if (c.clip == clip) return true; return false; }
// The code lane. Clips it uses are read as soon as they are written, and started a little ahead of their step so that they land on it.
void Processor::cueCode()
{
    engine.codeBusy = code.state == CodeBridge::ready && code.patterns; applyHush();
    const bool sc = code.state == CodeBridge::ready; if (! sc) { code.readied.clear(); if (! anyNative()) return; }
    if (sc) for (int t : model.layout) for (int r = 0; r < kClips; ++r) if (const auto& text = model.codeOf (t).text[(size_t) r]; text.containsNonWhitespaceChars() && ! model.codeOf (t).native (r) && model.codeOf (t).part (r) == nullptr && allowed (text) && stepped (t, r)) code.makeReady (t, r, text);
    const auto at = engine.whereNow();
    if (at.epoch != cuedEpoch) { cuedEpoch = at.epoch; if (! at.running) { for (int t = 0; t < kCodeChannels; ++t) for (int r = 0; r < kClips; ++r) if (auto& c = code.cells[(size_t) t][(size_t) r]; c == CodeBridge::playing && ! model.codeOf (t).native (r) && model.codeOf (t).part (r) == nullptr) c = model.codeOf (t).runs (r) ? CodeBridge::armed : CodeBridge::stopped; sendChangeMessage(); } std::fill (std::begin (cued), std::end (cued), -1.0e9); }
    for (auto& c : cuesAhead (model, at, 0.45)) if (c.line > cued[c.track] + 0.3) { cued[c.track] = c.line; if (c.clip >= 0 && ! allowed (model.codeOf (c.track).text[(size_t) c.clip])) continue; const double beat = c.line / model.lpb; const auto& cells = model.codeOf (c.track); const bool own = c.clip >= 0 && cells.native (c.clip), part = cells.part (c.clip) != nullptr; if (own) engine.blocks->launchAt (c.track, c.clip, beat); else for (int r = 0; r < kClips; ++r) if (engine.blocks->state (c.track, r) == BlockRack::playing) engine.blocks->stop (c.track, r, beat); if (sc) code.cue (at.epoch, c.track, own || part ? -1 : c.clip, beat); }
}
// ---- blocks in Pure Data, Csound and ChucK. Their engines are built in, so they need no other program and are ready at once.
bool Processor::anyNative() const { auto has = [] (const CodeCells& x) { for (int r = 0; r < kCodeRows; ++r) if (x.native (r) && x.text[(size_t) r].containsNonWhitespaceChars()) return true; return false; }; if (has (model.codeOf (kMaster))) return true; for (int t : model.layout) if (has (model.codeOf (t))) return true; return false; }
std::shared_ptr<PatchCore> Processor::buildBlock (int c, int r, juce::String& error)
{
    const auto& x = model.codeOf (c); const auto* l = patchLanguage (x.lang[(size_t) r]); if (l == nullptr) { error = "This version of Twinlane does not have that language"; return nullptr; } auto p = l->makeBlock ? l->makeBlock (x.text[(size_t) r], rate()) : l->make (l->block ? l->block (x.text[(size_t) r]) : x.text[(size_t) r], juce::File(), rate()); if (p->broken) { error = p->problem; return nullptr; }
    if (! l->makeBlock) for (size_t i = 0; i < p->knobs.size(); ++i) p->set ((int) i, p->knobs[i].start); if (l->holds && ! isFxRow (r) && l->holds (x.text[(size_t) r])) p->midi (0x90, 48, 100); if (const auto said = p->printed(); said.isNotEmpty()) code.note (said); if (p->problem.isNotEmpty()) code.note (x.name (r) + ": " + p->problem); return p;
}
void Processor::playBlock (int c, int r)
{
    if (blockRate <= 0) blockRate = rate(); auto& m = made[(size_t) BlockRack::at (c, r)]; const auto& x = model.codeOf (c); engine.useBlocks (true); orderBlocks (c); juce::String e; auto p = buildBlock (c, r, e); m.text = x.text[(size_t) r]; m.lang = x.lang[(size_t) r]; m.error = e; m.tried = false; if (p == nullptr) { code.note ("ERROR in " + x.name (r) + ": " + e); sendChangeMessage(); return; }
    m.on = true; m.told = false; m.heard = 0; m.core = p; engine.blocks->wanted (c, r, x.runs (r)); engine.blocks->launch (c, r, p, code.quantBars); sendChangeMessage();
}
void Processor::orderBlocks (int c) // the native effects that stand above SuperCollider's come before them, unless a SuperCollider instrument is there for them to change
{
    const auto& x = model.codeOf (c); std::vector<int> fx; int before = 0; bool sc = false; for (int r = 0; r < kClips; ++r) sc |= ! x.native (r) && x.part (r) == nullptr && x.text[(size_t) r].isNotEmpty(); for (int r : x.blocks()) if (isFxRow (r)) { if (x.native (r)) { fx.push_back (r); if (! sc) before = (int) fx.size(); } else if (x.text[(size_t) r].isNotEmpty()) sc = true; } engine.blocks->order (c, fx, before); engine.blocks->route (c, codePlaysInto (c));
}
// ---- the main terminal's documents in those languages
juce::String Processor::playTerm (const juce::String& doc, const juce::String& lang, const juce::String& text, int channel)
{
    if (blockRate <= 0) blockRate = rate(); const auto* l = patchLanguage (lang); if (l == nullptr) return "This version of Twinlane does not have that language"; int i = termOf (doc); if (i < 0) for (int k = 0; k < BlockRack::kTerms && i < 0; ++k) if (! engine.blocks->termOn (k)) i = k; if (i < 0) return "Twelve documents play already. Stop one first";
    auto p = l->makeBlock ? l->makeBlock (text, rate()) : l->make (text, juce::File(), rate()); if (p->broken) { code.note ("ERROR in " + doc + ": " + p->problem); return p->problem; } if (! l->makeBlock) for (size_t k = 0; k < p->knobs.size(); ++k) p->set ((int) k, p->knobs[k].start); if (l->holds && l->holds (text)) p->midi (0x90, 48, 100);
    if (const auto said = p->printed(); said.isNotEmpty()) code.note (said); if (p->problem.isNotEmpty()) code.note (doc + ": " + p->problem); engine.useBlocks (true); termDocs[(size_t) i] = doc; termCores[(size_t) i] = p; termHeard[(size_t) i] = 0; engine.blocks->launchTerm (i, channel < 0 ? kMaster : channel, p); code.note (doc + " plays"); return {};
}
int Processor::termOf (const juce::String& doc) const { for (int k = 0; k < BlockRack::kTerms; ++k) if (termDocs[(size_t) k] == doc && engine.blocks->termOn (k)) return k; return -1; }
void Processor::stopTerm (const juce::String& doc) { for (int k = 0; k < BlockRack::kTerms; ++k) if (engine.blocks->termOn (k) && (doc.isEmpty() || termDocs[(size_t) k] == doc)) { engine.blocks->stopTerm (k); termCores[(size_t) k] = nullptr; } }
void Processor::blockTick()
{
    engine.blocks->tidy(); const bool any = anyNative(); bool used = false; for (auto& m : made) used |= m.on; for (auto& x : playing) used |= x.on && x.doc.lang.isNotEmpty(); for (int k = 0; k < BlockRack::kTerms; ++k) { used |= engine.blocks->termOn (k) || termCores[(size_t) k] != nullptr; if (auto& c = termCores[(size_t) k]) if (const auto t = c->printed(); t.length() > termHeard[(size_t) k]) { code.note (t.substring (termHeard[(size_t) k])); termHeard[(size_t) k] = t.length(); } } engine.blocks->termsHushed = terminalOff; if (! any && ! used) { engine.useBlocks (false); return; } engine.useBlocks (true); engine.blocks->hushed = hushed || rate() != blockRate;
    if (blockRate <= 0) blockRate = rate(); if (blockRate != rate()) { engine.blocks->clear(); for (auto& t : termCores) t = nullptr; for (auto& m : made) { const bool was = m.on; m = {}; m.again = was; } blockRate = rate(); }
    bool changed = false, notice = false; for (int c = 0; c < kCodeChannels; ++c)
    {
        const bool here = c == kMaster || model.has (c); if (here) orderBlocks (c); const auto& x = model.codeOf (here ? c : kMaster); for (int r = 0; r < kCodeRows; ++r)
        {
            auto& m = made[(size_t) BlockRack::at (c, r)]; auto& cell = code.cells[(size_t) c][(size_t) r]; const bool mine = here && x.native (r) && x.text[(size_t) r].containsNonWhitespaceChars(); if (! mine) { if (m.on || m.error.isNotEmpty()) { engine.blocks->stop (c, r); m = {}; cell = CodeBridge::stopped; changed = true; } continue; }
            const bool runs = x.runs (r), ok = allowed (x.text[(size_t) r]); engine.blocks->wanted (c, r, runs); const auto& text = x.text[(size_t) r]; int now = engine.blocks->state (c, r);
            if (runs && ! ok) now = CodeBridge::waiting;
            else if (ok)
            {
                if (runs && ! m.on && m.error.isEmpty()) { if (isFxRow (r) || engine.playing || std::exchange (m.again, false)) { playBlock (c, r); continue; } m.on = true; m.text = text; } // a song that was just opened, or undo
                if (! runs && m.on && ! (r < kClips && c != kMaster && stepped (c, r))) { engine.blocks->stop (c, r); m = {}; }
                if (const bool steps = r < kClips && c != kMaster && stepped (c, r); notice |= steps, r < kClips && (runs || steps) && (! engine.blocks->hasSpare (c, r) || m.spareOf != text) && ! (m.tried && m.spareOf == text)) { juce::String e; m.spareOf = text; m.tried = true; if (auto p = buildBlock (c, r, e)) { m.tried = false; m.on = true; m.error = {}; engine.blocks->keepSpare (c, r, p); } else { m.error = e; code.note ("ERROR in " + x.name (r) + ": " + e); } } // ready for Play, or for its step
                if (m.error.isNotEmpty()) now = CodeBridge::broken; else if (runs && now == BlockRack::stopped && ! engine.playing) now = CodeBridge::armed;
            }
            if (now == BlockRack::playing && cell != CodeBridge::playing && r < kClips && code.state == CodeBridge::ready) for (int k = 0; k < kClips; ++k) if (! x.native (k) && code.cells[(size_t) c][(size_t) k] == CodeBridge::playing) code.stop (c, k); // one instrument at a time
            if (m.core) { if (const auto t = m.core->printed(); t.length() < m.heard) m.heard = t.length(); /* it threw the oldest away */ else if (t.length() > m.heard) { code.note (t.substring (m.heard)); m.heard = t.length(); } if (m.core->problem.isNotEmpty() && ! m.told) { m.told = true; code.note (x.name (r) + ": " + m.core->problem); } } if (cell != now) { cell = now; changed = true; }
        }
    }
    engine.blockLead = notice; if (changed) sendChangeMessage();
}
void Processor::codeTick()
{
    if (! code.onReady) { code.onReady = [this] { codeReady(); }; code.onChange = [this] { sendChangeMessage(); }; }
    code.poll(); engine.dropCode(); feedSynths(); feedPads(); if (plugins.poll (model)) publish(); if (! ui.master && model.has (ui.track) && ui.inst >= 0 && ui.inst < kMaxInst && engine.monitor[(size_t) ui.track]) engine.listenOn[(size_t) ui.inst] = ui.track; if (const auto t = juce::Time::getMillisecondCounter(); room && t > nextVideo) { nextVideo = t + 1000; videoNew |= room->keep (false); } keepRecovery();
    if (code.state == CodeBridge::ready || code.state == CodeBridge::starting) { if (code.rate != rate()) { code.shutdown(); startCode(); } } // the server is built for one sample rate
    else if (! codeTried && code.state == CodeBridge::off) { bool any = false; for (int c = 0; c < kCodeChannels; ++c) if (c == kMaster || model.has (c)) for (int r = 0; r < kCodeRows; ++r) any |= ! model.codeOf (c).native (r) && model.codeOf (c).part (r) == nullptr && (model.codeOf (c).runs (r) || (c != kMaster && r < kClips && stepped (c, r))) && allowed (model.codeOf (c).text[(size_t) r]); if (any) startCode(); }
    if (code.state == CodeBridge::ready && codeInsts != model.instruments) { codeInsts = model.instruments; code.sendSamples (model); }
    if (code.state == CodeBridge::ready) { for (int c = 0; c < kCodeChannels; ++c) if (c == kMaster || model.has (c)) { code.route (c, codePlaysInto (c)); code.setOrder (c, model.codeOf (c).blocks()); } } else for (int c = 0; c < kCodeChannels; ++c) code.routed[(size_t) c] = c;
    patternTick(); blockTick(); cueCode(); partTick();
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
   #if JucePlugin_Build_Standalone
    if (juce::JUCEApplicationBase::isStandaloneApp()) PluginHost::scanInThisProcess (juce::JUCEApplicationBase::getCommandLineParameterArray()); // the helper that looks at one plug-in; it ends here
   #endif
    return new Processor();
}
