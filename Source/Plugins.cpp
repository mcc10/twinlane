#include "Plugins.h"
#include "Processor.h"
#include "Patch.h"
namespace tl
{
using juce::String; using juce::File;

struct PluginHost::Live : PluginBox, juce::AudioProcessorListener, juce::AudioPlayHead
{
    std::unique_ptr<juce::AudioPluginInstance> plug; std::shared_ptr<const PluginRef> ref; juce::MidiBuffer queue; juce::AudioBuffer<float> buf; std::array<std::atomic<juce::AudioProcessorParameter*>, kPlugKnobs> on {}; double bpm = 120, beat = 0; bool playing = false; juce::int64 clock = 0; double rate = 44100;
    std::atomic<int> touched { -1 }; std::atomic<unsigned> moved { 0 }; std::atomic<bool> changed { false }; std::array<std::atomic<float>, kPlugKnobs> own {}; int ins = 0, outs = 0; std::atomic<int> late { 0 };
    ~Live() override { if (plug) { plug->removeListener (this); plug->setPlayHead (nullptr); plug->releaseResources(); } }
    void start (double r)
    {
        if (auto* q = dynamic_cast<PatchPlug*> (plug.get())) ear = q->language().listens && q->getPluginDescription().isInstrument; rate = r; plug->releaseResources(); auto l = plug->getBusesLayout(); const auto st = juce::AudioChannelSet::stereo(), mono = juce::AudioChannelSet::mono(); for (int i = 1; i < l.inputBuses.size(); ++i) l.inputBuses.getReference (i) = juce::AudioChannelSet::disabled(); for (int i = 1; i < l.outputBuses.size(); ++i) l.outputBuses.getReference (i) = juce::AudioChannelSet::disabled();
        auto with = [&] (const juce::AudioChannelSet& a, const juce::AudioChannelSet& b) { auto x = l; if (! x.inputBuses.isEmpty()) x.inputBuses.getReference (0) = a; if (! x.outputBuses.isEmpty()) x.outputBuses.getReference (0) = b; return plug->setBusesLayout (x); };
        if (plug->getPluginDescription().pluginFormatName == "VST") {} /* the older kind has the channels it has */ else if (! with (st, st) && ! with (juce::AudioChannelSet::disabled(), st) && ! with (mono, st)) with (mono, mono);
        plug->setPlayHead (this); plug->setRateAndBufferSizeDetails (r, kBlock); plug->prepareToPlay (r, kBlock); ins = plug->getTotalNumInputChannels(); outs = plug->getTotalNumOutputChannels(); buf.setSize (std::max ({ 2, ins, outs }), kBlock); queue.ensureSize (8192); late = std::max (0, plug->getLatencySamples());
    }
    void map (std::shared_ptr<const PluginRef> r)
    {
        ref = std::move (r); const auto& ps = plug->getParameters(); for (int k = 0; k < kPlugKnobs; ++k)
        {
            juce::AudioProcessorParameter* q = nullptr; if (k < (int) ref->knobs.size()) for (auto* x : ps) if (idOf (x) == ref->knobs[(size_t) k].id) { q = x; break; }
            if (q != nullptr && on[(size_t) k].load() != q) sent[(size_t) k] = q->getValue(); on[(size_t) k] = q;
        }
    }
    static String idOf (juce::AudioProcessorParameter* p) { if (auto* h = dynamic_cast<juce::HostedAudioProcessorParameter*> (p)) return h->getParameterID(); return String (p->getParameterIndex()); }
    String state() const { juce::MemoryBlock m; plug->getStateInformation (m); return m.toBase64Encoding(); }
    void midi (int o, int s, int a, int b) override { const juce::uint8 d[] = { (juce::uint8) s, (juce::uint8) a, (juce::uint8) b }; queue.addEvent (d, (s & 0xf0) == 0xd0 || (s & 0xf0) == 0xc0 ? 2 : 3, juce::jlimit (0, kBlock - 1, o)); }
    void run (float* l, float* r, double t, double at, bool p) override
    {
        bpm = t; beat = at; playing = p; buf.clear(); const juce::ScopedLock sl (plug->getCallbackLock());
        if (ins == 1) { buf.copyFrom (0, 0, l, kBlock, 0.5f); buf.addFrom (0, 0, r, kBlock, 0.5f); } else if (ins >= 2) { buf.copyFrom (0, 0, l, kBlock); buf.copyFrom (1, 0, r, kBlock); }
        plug->processBlock (buf, queue); queue.clear(); clock += kBlock; if (outs < 1) return; std::copy_n (buf.getReadPointer (0), kBlock, l); std::copy_n (buf.getReadPointer (outs > 1 ? 1 : 0), kBlock, r); for (int c = 2; c < outs; ++c) juce::FloatVectorOperations::add (c % 2 ? r : l, buf.getReadPointer (c), kBlock); // the older kind can't switch its extra outputs off, and a drum kit uses them
    }
    void set (int k, float v) override { if (auto* p = on[(size_t) k].load()) p->setValue (v); }
    int latency() const override { return late; } bool ear = false; bool listens() const override { return ear; }
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (bpm); i.setTimeSignature (TimeSignature { 4, 4 }); i.setIsPlaying (playing); i.setPpqPosition (beat); i.setPpqPositionOfLastBarStart (std::floor (beat / 4) * 4); i.setTimeInSeconds (beat * 60 / std::max (1.0, bpm)); i.setTimeInSamples ((juce::int64) (beat * 60 / std::max (1.0, bpm) * rate)); return i; }
    void audioProcessorParameterChanged (juce::AudioProcessor*, int i, float v) override
    {
        bool mine = false; for (int k = 0; k < kPlugKnobs; ++k) if (auto* p = on[(size_t) k].load(); p != nullptr && p->getParameterIndex() == i) { if (std::abs (v - sent[(size_t) k].load()) < 1.0e-4f) { mine = true; continue; } own[(size_t) k] = v; sent[(size_t) k] = v; moved |= 1u << k; } if (! mine) touched = i;
    }
    void audioProcessorChanged (juce::AudioProcessor*, const ChangeDetails& d) override { if (d.latencyChanged) { late = std::max (0, plug->getLatencySamples()); changed = true; } }
};

struct PluginHost::Window : juce::DocumentWindow
{
    Window (PluginHost& h, int i, const String& title, std::shared_ptr<Live> l) : juce::DocumentWindow (title, juce::Colour (0xff202020), closeButton | minimiseButton), host (h), id (i), box (std::move (l))
    {
        setUsingNativeTitleBar (true); auto* e = box->plug->createEditorIfNeeded(); if (e == nullptr) e = new juce::GenericAudioProcessorEditor (*box->plug); setContentOwned (e, true); setResizable (e->isResizable(), false); const auto key = "plugWindow" + String (id % 12); centreWithSize (getWidth(), getHeight()); juce::ignoreUnused (key); setVisible (true); toFront (true);
    }
    ~Window() override { clearContentComponent(); } // the editor goes before the plug-in does
    void closeButtonPressed() override { juce::WeakReference<PluginHost> h (&host); juce::MessageManager::callAsync ([h, i = id] { if (h) h->windows.erase (i); }); }
    PluginHost& host; int id; std::shared_ptr<Live> box;
};

// ---------------------------------------------------------------- finding them
struct PluginHost::Scanner : juce::Thread
{
    Scanner (PluginHost& h, bool all) : juce::Thread ("plug-in scan"), host (h), everything (all) {}
    ~Scanner() override { stopThread (45000); }
    void run() override
    {
        juce::StringArray files; { juce::VST3PluginFormat f; auto paths = f.getDefaultLocationsToSearch(); for (auto& d : folders) paths.addIfNotAlreadyThere (File (d)); files = f.searchPathsForPlugins (paths, true, false); }
        { juce::VSTPluginFormat f; auto paths = f.getDefaultLocationsToSearch(); for (auto& d : folders) paths.addIfNotAlreadyThere (File (d)); for (auto* d : { "C:\\VSTs", "C:\\VST", "C:\\VstPlugins", "C:\\Program Files\\VSTPlugins", "C:\\Program Files\\Common Files\\VST2" }) if (File::isAbsolutePath (d) && File (d).isDirectory()) paths.addIfNotAlreadyThere (File (d)); for (auto& x : f.searchPathsForPlugins (paths, true, false)) if (! x.containsIgnoreCase (".vst3")) files.addIfNotAlreadyThere (x); } // the older kind: any .dll might be one
        count = files.size(); const auto exe = File::getSpecialLocation (File::currentExecutableFile);
        for (auto& p : files)
        {
            if (threadShouldExit()) return; ++at; { const juce::ScopedLock l (lock); name = File (p).getFileNameWithoutExtension(); } const bool bad = ! everything && failed.count (p) > 0; if (bad || (! everything && known (p))) continue;
            juce::TemporaryFile t (".xml"); juce::ChildProcess c; bool ok = false; // a plug-in that crashes takes only the helper with it
            if (c.start (juce::StringArray { exe.getFullPathName(), "--scan-plugin", p, t.getFile().getFullPathName() }, 0)) { for (int k = 0; k < 400 && c.isRunning() && ! threadShouldExit(); ++k) wait (100); if (c.isRunning()) c.kill(); else ok = true; }
            const auto x = ok ? juce::parseXML (t.getFile()) : nullptr; const juce::ScopedLock l (lock); if (x == nullptr || x->getNumChildElements() == 0) { nowFailed.insert (p); continue; } nowFailed.erase (p);
            for (auto* e : x->getChildIterator()) { juce::PluginDescription d; if (d.loadFromXml (*e)) found.add (d); }
        }
        done = true;
    }
    bool known (const String& p) const { const auto i = times.find (p); return i != times.end() && i->second == File (p).getLastModificationTime().toMilliseconds(); }
    PluginHost& host; bool everything; juce::StringArray folders; std::set<String> failed, nowFailed; std::map<String, juce::int64> times; juce::CriticalSection lock; String name; std::atomic<int> at { 0 }, count { 0 }; std::atomic<bool> done { false }; juce::Array<juce::PluginDescription> found;
};
bool PluginHost::scanInThisProcess (const juce::StringArray& a)
{
    const int i = a.indexOf ("--scan-plugin"); if (i < 0 || i + 2 >= a.size()) return false; const auto what = a[i + 1].unquoted(); juce::OwnedArray<juce::PluginDescription> ds; if (what.containsIgnoreCase (".vst3")) { juce::VST3PluginFormat f; f.findAllTypesForFile (ds, what); } else { juce::VSTPluginFormat f; f.findAllTypesForFile (ds, what); } juce::XmlElement x ("PLUGINS"); for (auto* d : ds) x.addChildElement (d->createXml().release()); x.writeTo (File (a[i + 2].unquoted())); std::_Exit (0);
}
void PluginHost::scan (bool all)
{
    if (! enabled || (scanner && ! scanner->done)) return; scanner = std::make_unique<Scanner> (*this, all); scanner->folders = folders; scanner->failed = scanner->nowFailed = all ? std::set<String>() : failed; for (auto& d : list.getTypes()) scanner->times[d.fileOrIdentifier] = d.lastFileModTime.toMilliseconds(); scanner->startThread();
}
String PluginHost::scanning() const { if (! scanner || scanner->done) return {}; const juce::ScopedLock l (scanner->lock); return scanner->name + "  (" + String (scanner->at.load()) + " of " + String (scanner->count.load()) + ")"; }
std::vector<juce::PluginDescription> PluginHost::found (bool instruments) const { std::vector<juce::PluginDescription> v; for (auto& d : list.getTypes()) if (d.isInstrument == instruments && File (d.fileOrIdentifier).exists()) v.push_back (d); std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.name.compareIgnoreCase (b.name) < 0; }); return v; }
juce::PopupMenu PluginHost::menu (bool instruments, std::function<void (juce::PluginDescription)> chosen)
{
    juce::PopupMenu m; std::map<String, std::vector<juce::PluginDescription>> by; int n = 0; for (auto& d : list.getTypes()) if (d.isInstrument == instruments && File (d.fileOrIdentifier).exists()) { by[d.manufacturerName.isEmpty() ? String ("Other") : d.manufacturerName].push_back (d); ++n; }
    for (auto& [maker, ds] : by) { std::sort (ds.begin(), ds.end(), [] (auto& a, auto& b) { return a.name.compareIgnoreCase (b.name) < 0; }); juce::PopupMenu sub; for (auto& d : ds) (n > 14 ? sub : m).addItem ((n > 14 ? d.name : d.name + "   " + maker) + (d.pluginFormatName == "VST" ? "   (VST2)" : ""), [chosen, d] { chosen (d); }); if (n > 14) m.addSubMenu (maker, sub); }
    if (n == 0) m.addItem (scanning().isNotEmpty() ? "Still looking..." : list.getNumTypes() == 0 ? "No VST plug-ins found yet" : instruments ? "No VST instruments found" : "No VST effects found", false, false, nullptr);
    m.addSeparator(); juce::WeakReference<PluginHost> me (this);
    if (const auto s = scanning(); s.isNotEmpty()) m.addItem ("Looking: " + s, false, false, nullptr); else m.addItem ("Look for new plug-ins", [me] { if (me) me->scan (false); });
    m.addItem ("Look in another folder...", [me] { if (! me) return; me->chooser = std::make_unique<juce::FileChooser> ("A folder with VST plug-ins"); me->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [me] (const juce::FileChooser& c) { if (me && c.getResult().isDirectory()) { me->folders.addIfNotAlreadyThere (c.getResult().getFullPathName()); me->saveList(); me->scan (false); } }); });
    if (! failed.empty()) { juce::PopupMenu f; for (auto& x : failed) f.addItem (File (x).getFileNameWithoutExtension(), false, false, nullptr); f.addSeparator(); f.addItem ("Try these again", [me] { if (me) { me->failed.clear(); me->scan (false); } }); m.addSubMenu ("Could not be opened (" + String (failed.size()) + ")", f); }
    return m;
}

// ---------------------------------------------------------------- the shelf
File PluginHost::file (const char* n) const { return settings().getFile().getSiblingFile (n); }
void PluginHost::saveList() { if (auto x = list.createXml()) { x->setAttribute ("folders", folders.joinIntoString ("|")); juce::StringArray f; for (auto& q : failed) f.add (q); x->setAttribute ("failed", f.joinIntoString ("|")); x->writeTo (file ("plugins.xml")); } }
PluginHost::PluginHost()
{
    formats.addFormat (new juce::VST3PluginFormat()); formats.addFormat (new juce::VSTPluginFormat()); if (auto x = juce::parseXML (file ("plugins.xml"))) { list.recreateFromXml (*x); folders.addTokens (x->getStringAttribute ("folders"), "|", ""); folders.removeEmptyStrings(); juce::StringArray f; f.addTokens (x->getStringAttribute ("failed"), "|", ""); for (auto& q : f) if (q.isNotEmpty()) failed.insert (q); }
}
static bool leaving = false; // the program is closing
PluginHost::~PluginHost() { leaving = true; scanner.reset(); windows.clear(); live.clear(); masterReference.clear(); }
std::shared_ptr<PluginBox> PluginHost::box (int id) { const auto i = live.find (id); return i == live.end() ? nullptr : i->second; }
std::shared_ptr<PluginHost::Live> PluginHost::create (const PluginRef& ref, const String& state, double r, bool isLive, String& error)
{
    juce::PluginDescription d; const auto x = juce::parseXML (ref.xml); if (x == nullptr || ! d.loadFromXml (*x)) { error = "Its description is damaged"; return nullptr; }
    if (d.pluginFormatName == PatchPlug::kFormat)
    {
        auto p = PatchPlug::create (d, r, error); if (p == nullptr) return nullptr; if (state.isNotEmpty()) { juce::MemoryBlock m; if (m.fromBase64Encoding (state)) p->setStateInformation (m.getData(), (int) m.getSize()); } auto l = std::make_shared<Live>(); p->knobsChanged = p->another = false; l->plug = std::move (p); l->plug->setNonRealtime (! isLive); l->start (r); l->plug->addListener (l.get()); return l;
    }
    if (! vst) { error = "Plays in the Twinlane program only"; return nullptr; }
    if (! File (d.fileOrIdentifier).exists()) { bool moved = false; for (auto& k : list.getTypes()) if (k.uniqueId == d.uniqueId && k.name == d.name && File (k.fileOrIdentifier).exists()) { d = k; moved = true; break; } if (! moved) { error = "Not installed on this computer"; return nullptr; } } // the same plug-in, somewhere else
    const auto mark = file ("opening.txt"); static bool looked = false; if (! looked) { looked = true; if (mark.existsAsFile()) { blocked.insert (mark.loadFileAsString().trim()); mark.deleteFile(); } } if (blocked.count (d.fileOrIdentifier)) { error = "It closed Twinlane last time, so it was not opened"; return nullptr; }
    mark.replaceWithText (d.fileOrIdentifier); auto p = formats.createPluginInstance (d, r, PluginBox::kBlock, error); if (p == nullptr) { mark.deleteFile(); if (error.isEmpty()) error = "It could not be opened"; return nullptr; }
    // JUCE does not call off a message that a plug-in has sent about itself when the plug-in goes. So it stays a moment longer, until such messages have been read.
    std::shared_ptr<Live> l (new Live(), [] (Live* x) { if (! leaving && juce::MessageManager::existsAndIsCurrentThread() && x->plug) { x->plug->removeListener (x); juce::Timer::callAfterDelay (600, [x] { delete x; }); } else delete x; });
    l->plug = std::move (p); l->plug->setNonRealtime (! isLive); if (state.isNotEmpty()) { juce::MemoryBlock m; if (m.fromBase64Encoding (state)) l->plug->setStateInformation (m.getData(), (int) m.getSize()); } l->start (r); l->plug->addListener (l.get()); mark.deleteFile(); return l;
}
void PluginHost::sync (Song& s)
{
    if (! enabled) return; std::map<int, std::shared_ptr<const PluginRef>> need;
    for (auto& i : s.instruments) if (i && i->plugin) { if (need.count (i->plugId) || i->plugId <= 0) { auto n = std::make_shared<Instrument> (*i); n->plugId = s.newFx (fxPlugin); i = n; } need[i->plugId] = i->plugin; } // a copied instrument gets a copy of the plug-in
    s.eachChain ([&] (int, int, const FxChain& c) { for (auto& x : c) if (x.plugin) need[x.id] = x.plugin; });
    for (auto& [id, ref] : need)
    {
        if (auto i = live.find (id); i != live.end() && i->second->ref->xml != ref->xml) { windows.erase (id); live.erase (i); }
        if (auto i = live.find (id); i != live.end()) { if (i->second->ref != ref) { i->second->map (ref); if (dynamic_cast<PatchPlug*> (i->second->plug.get())) relearn.insert (id); } continue; } if (problems.count (id)) continue;
        String state = ref->state; if (const auto q = parked.find (id); q != parked.end()) state = q->second; else for (auto& [k, l] : live) if (l->ref == ref) { state = l->state(); break; }
        String error; if (auto l = create (*ref, state, rate, true, error)) { l->map (ref); live[id] = l; } else problems[id] = error;
    }
    for (auto i = live.begin(); i != live.end();) if (! need.count (i->first)) { parked[i->first] = i->second->state(); windows.erase (i->first); i = live.erase (i); } else ++i; // Undo can bring it back as it was
}
void PluginHost::forget() { windows.clear(); live.clear(); parked.clear(); problems.clear(); }
void PluginHost::prepare (double r) { if (std::abs (r - rate) < 0.5) return; rate = r; for (auto& [id, l] : live) l->start (r); }
Song PluginHost::withStates (const Song& s) const
{
    Song o (s); auto fresh = [this] (int id, const std::shared_ptr<const PluginRef>& r) -> std::shared_ptr<const PluginRef> { auto n = std::make_shared<PluginRef> (*r); if (const auto i = live.find (id); i != live.end()) n->state = i->second->state(); return n; };
    for (auto& i : o.instruments) if (i && i->plugin) { auto n = std::make_shared<Instrument> (*i); n->plugin = fresh (i->plugId, i->plugin); i = n; } std::vector<std::pair<int, std::shared_ptr<const PluginRef>>> fx; o.eachChain ([&] (int, int, const FxChain& c) { for (auto& x : c) if (x.plugin) fx.push_back ({ x.id, fresh (x.id, x.plugin) }); }); for (auto& [id, r] : fx) if (auto* x = o.slot (id)) x->plugin = r; return o;
}
std::shared_ptr<PluginShelf> PluginHost::copies (const Song& s, double r)
{
    struct Copies : PluginShelf { std::map<int, std::shared_ptr<Live>> all; std::shared_ptr<PluginBox> box (int id) override { const auto i = all.find (id); return i == all.end() ? nullptr : i->second; } }; auto* c = new Copies(); if (! enabled) return std::shared_ptr<PluginShelf> (c);
    auto fill = [&] { const auto o = withStates (s); auto one = [&] (int id, const std::shared_ptr<const PluginRef>& ref) { String e; if (auto l = create (*ref, ref->state, r, false, e)) { l->map (ref); c->all[id] = l; } }; for (auto& i : o.instruments) if (i && i->plugin) one (i->plugId, i->plugin); o.eachChain ([&] (int, int, const FxChain& f) { for (auto& x : f) if (x.plugin) one (x.id, x.plugin); }); };
    if (juce::MessageManager::existsAndIsCurrentThread()) fill(); else { std::function<void()> f = fill; juce::MessageManager::getInstance()->callFunctionOnMessageThread ([] (void* p) -> void* { (*static_cast<std::function<void()>*> (p))(); return nullptr; }, &f); }
    return std::shared_ptr<PluginShelf> (c, [] (PluginShelf* p) { if (juce::MessageManager::existsAndIsCurrentThread()) delete p; else juce::MessageManager::callAsync ([p] { delete p; }); }); // plug-ins are taken down where they were made
}
// A patch was changed, so its knobs may be others. Those it still has keep their place, and with it their automation.
void PluginHost::learn (Song& s, int id, bool& any)
{
    const auto i = live.find (id); if (i == live.end()) return; auto* p = dynamic_cast<PatchPlug*> (i->second->plug.get()); if (p == nullptr) return; const auto was = i->second->ref; auto n = std::make_shared<PluginRef> (*was); n->name = p->title; if (p->another.exchange (false)) n->knobs.clear(); std::vector<int> fresh; const int have = p->knobCount();
    auto find = [&] (const String& k) { for (int q = 0; q < have; ++q) if (p->knob (q).id == k) return q; return -1; }; for (int q = 0; q < have; ++q) { bool on = false; for (auto& k : n->knobs) on |= k.id == p->knob (q).id; if (! on) fresh.push_back (q); }
    size_t at = 0; for (auto& k : n->knobs) if (find (k.id) < 0 && at < fresh.size()) { const auto& q = p->knob (fresh[at++]); k = { q.id, q.name }; }
    while (at < fresh.size() && (int) n->knobs.size() < kPlugKnobs) { const auto& q = p->knob (fresh[at++]); n->knobs.push_back ({ q.id, q.name }); } while (! n->knobs.empty() && find (n->knobs.back().id) < 0) n->knobs.pop_back();
    bool same = n->name == was->name && n->knobs.size() == was->knobs.size(); for (size_t k = 0; same && k < n->knobs.size(); ++k) same = n->knobs[k].id == was->knobs[k].id;
    auto put = [&] (auto&& set) { for (size_t k = 0; k < n->knobs.size(); ++k) if (const int q = find (n->knobs[k].id); q >= 0) set ((int) k, p->knobValue (q)); }; any = true;
    if (auto* x = s.slot (id); x && x->plugin) { if (! same) x->plugin = n; put ([&] (int k, float v) { x->v[(size_t) plugSlot (k)] = v; }); }
    else for (auto& y : s.instruments) if (y && y->plugin && y->plugId == id) { auto m = std::make_shared<Instrument> (*y); if (! same) { if (m->name == was->name) m->name = n->name; m->plugin = n; } put ([&] (int k, float v) { m->plugV[(size_t) k] = v; }); y = m; }
    if (! same) i->second->map (n);
}
bool PluginHost::poll (Song& s)
{
    if (scanner && scanner->done) { for (auto& d : scanner->found) { for (auto& k : list.getTypes()) if (k.isDuplicateOf (d)) list.removeType (k); list.addType (d); } failed = scanner->nowFailed; scanner.reset(); saveList(); if (onScanned) onScanned(); }
    bool any = false; for (auto& [id, l] : live)
    {
        any |= l->changed.exchange (false); const unsigned m = l->moved.exchange (0); if (m == 0) continue; any = true;
        for (int k = 0; k < kPlugKnobs; ++k) if (m & (1u << k)) { const float v = l->own[(size_t) k]; if (auto* x = s.slot (id); x && x->plugin) x->v[(size_t) plugSlot (k)] = v; else for (auto& i : s.instruments) if (i && i->plugin && i->plugId == id) { auto n = std::make_shared<Instrument> (*i); n->plugV[(size_t) k] = v; i = n; } }
    }
    if (const auto now = juce::Time::getMillisecondCounter(); now >= nextLook) { nextLook = now + 400; for (auto& [id, l] : live) if (auto* p = dynamic_cast<PatchPlug*> (l->plug.get())) p->checkFile(); } // saved in its own editor
    std::vector<int> again; for (auto& [id, l] : live) if (auto* p = dynamic_cast<PatchPlug*> (l->plug.get()); p != nullptr && p->knobsChanged.exchange (false)) again.push_back (id);
    for (int id : relearn) if (const auto i = live.find (id); i != live.end()) { auto* p = static_cast<PatchPlug*> (i->second->plug.get()); bool gone = false; for (auto& k : i->second->ref->knobs) { bool on = false; for (int q = 0; q < p->knobCount(); ++q) on |= p->knob (q).id == k.id; gone |= ! on; } if (gone) again.push_back (id); }
    relearn.clear(); for (int id : again) learn (s, id, any); // undo can bring back knobs of the patch before
    return any;
}
std::shared_ptr<const PluginRef> PluginHost::make (const juce::PluginDescription& d, int id, std::array<float, kPlugKnobs>& v, String& error)
{
    auto r = std::make_shared<PluginRef>(); r->name = d.name; r->maker = d.manufacturerName; r->xml = d.createXml()->toString (juce::XmlElement::TextFormat().singleLine().withoutHeader()); blocked.erase (d.fileOrIdentifier); auto l = create (*r, {}, rate, true, error); if (! l) return nullptr;
    for (auto* p : l->plug->getParameters()) { const auto n = p->getName (40); if (r->knobs.size() >= (d.pluginFormatName == PatchPlug::kFormat ? (size_t) kPlugKnobs : 8)) break; if (! p->isAutomatable() || n.isEmpty() || n.containsIgnoreCase ("MIDI CC") || n.containsIgnoreCase ("bypass")) continue; v[r->knobs.size()] = p->getValue(); r->knobs.push_back ({ Live::idOf (p), n }); }
    l->map (r); live[id] = l; problems.erase (id); return r;
}
PatchPlug* PluginHost::patch (int id) const { const auto i = live.find (id); return i == live.end() ? nullptr : dynamic_cast<PatchPlug*> (i->second->plug.get()); }
std::shared_ptr<const PluginRef> PluginHost::relist (int id, const PluginRef& was, std::array<float, kPlugKnobs>& v)
{
    auto* p = patch (id); if (p == nullptr) return nullptr; auto r = std::make_shared<PluginRef> (was); r->knobs.clear(); for (int k = 0; k < p->knobCount() && r->knobs.size() < (size_t) kPlugKnobs; ++k) { v[r->knobs.size()] = p->knobValue (k); r->knobs.push_back ({ p->knob (k).id, p->knob (k).name }); } p->knobsChanged = p->another = false; live[id]->map (r); return r;
}
juce::StringArray PluginHost::params (int id) const { juce::StringArray o; if (const auto i = live.find (id); i != live.end()) for (auto* p : i->second->plug->getParameters()) o.add (p->isAutomatable() ? p->getName (60) : String()); return o; }
int PluginHost::lastTouched (int id) const { const auto i = live.find (id); return i == live.end() ? -1 : i->second->touched.load(); }
std::shared_ptr<const PluginRef> PluginHost::assign (int id, const PluginRef& was, int param, float& v) const
{
    const auto i = live.find (id); if (i == live.end()) return nullptr; const auto& ps = i->second->plug->getParameters(); if (! juce::isPositiveAndBelow (param, ps.size()) || (int) was.knobs.size() >= kPlugKnobs) return nullptr; auto n = std::make_shared<PluginRef> (was); const auto key = Live::idOf (ps[param]); for (auto& k : n->knobs) if (k.id == key) return nullptr; v = ps[param]->getValue(); n->knobs.push_back ({ key, ps[param]->getName (40) }); return n;
}
String PluginHost::text (int id, int knob, float v) const
{
    if (const auto i = live.find (id); i != live.end() && knob < kPlugKnobs) if (auto* p = i->second->on[(size_t) knob].load()) { auto t = p->getText (v, 24).trim(); if (t.containsOnly ("-0123456789.") && t.fromFirstOccurrenceOf (".", false, false).length() > 2) t = String (t.getDoubleValue(), 2); const auto u = p->getLabel().trim(); if (t.isNotEmpty()) return u.isNotEmpty() && ! t.endsWithIgnoreCase (u) && t.length() < 10 ? t + " " + u : t; } return String (juce::roundToInt (v * 100)) + "%";
}
void PluginHost::open (int id, const String& title) { if (windowless) return; if (auto w = windows.find (id); w != windows.end()) { w->second->toFront (true); return; } if (const auto i = live.find (id); i != live.end()) windows[id] = std::make_unique<Window> (*this, id, title, i->second); }
void PluginHost::closeAll() { windows.clear(); }
} // namespace tl
