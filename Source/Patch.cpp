#include "Patch.h"
#include "BinaryData.h"
namespace tl
{
using juce::String; using juce::File;
float PatchKnob::value (float k) const
{
    k = juce::jlimit (0.0f, 1.0f, k); if (steps > 1) k = std::round (k * (float) (steps - 1)) / (float) (steps - 1); return log && lo > 0 && hi > 0 ? lo * std::pow (hi / lo, k) : lo + (hi - lo) * k;
}
float PatchKnob::knob (float v) const { if (hi == lo) return 0; return juce::jlimit (0.0f, 1.0f, log && lo > 0 && hi > 0 && v > 0 ? std::log (v / lo) / std::log (hi / lo) : (v - lo) / (hi - lo)); }

const std::vector<PatchLanguage>& patchLanguages() { static const std::vector<PatchLanguage> all { scLanguage(), pdLanguage(), csLanguage(), ckLanguage(), bayLanguage() }; return all; }
const PatchLanguage* patchLanguage (const String& key) { for (auto& l : patchLanguages()) if (l.key == key) return &l; return nullptr; }
static const char* const kMark = "\n#--- another file: ";
std::vector<PatchFile> patchFiles (const String& b)
{
    std::vector<PatchFile> v; auto rest = b; String name; for (;;) { const int at = rest.indexOf (kMark); v.push_back ({ name, at < 0 ? rest : rest.substring (0, at + 1) }); if (at < 0) return v; rest = rest.substring (at + (int) std::strlen (kMark)); name = File::createLegalFileName (rest.upToFirstOccurrenceOf ("\n", false, false).trim()); rest = rest.fromFirstOccurrenceOf ("\n", false, false); }
}
String bundle (const std::vector<PatchFile>& v) { String s; for (auto& f : v) { if (s.isNotEmpty()) s << (s.endsWithChar ('\n') ? kMark + 1 : kMark) << f.name << "\n"; s << f.text; } return s; }
std::vector<File> ownPatches (const PatchLanguage& l) { std::vector<File> v; for (auto& f : patchFolder (l).findChildFiles (File::findFiles, true, "*." + l.extension.replace (";", ";*."))) if (! f.getFileName().startsWith ("voice-") && ! f.getFileName().startsWith ("tl-")) v.push_back (f); std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.getFullPathName().compareNatural (b.getFullPathName()) < 0; }); return v; }
static std::unique_ptr<juce::FileChooser>& chooser() { static std::unique_ptr<juce::FileChooser> c; return c; }
juce::PopupMenu patchMenu (const PatchLanguage& l, bool ins, std::function<void (juce::PluginDescription)> chosen)
{
    juce::PopupMenu m, group; String now; const auto* q = patchLanguage (l.key); auto flush = [&] { if (now.isNotEmpty()) m.addSubMenu (now, group); group = {}; };
    m.addItem (l.program.isEmpty() ? "Blank: write your own code" : "Blank patch", [q, chosen, ins] { chosen (PatchPlug::describe (*q, "New patch", {}, ins)); }); m.addSeparator();
    for (auto& e : l.examples()) if (e.instrument == ins) { if (e.group != now) { flush(); now = e.group; } group.addItem (e.name, [q, chosen, n = e.name, ins] { chosen (PatchPlug::describe (*q, n, n, ins)); }); } flush(); m.addSeparator();
    juce::PopupMenu mine; const auto root = patchFolder (l); std::map<String, juce::PopupMenu> folders; for (auto& f : ownPatches (l)) { const bool i = l.isInstrument (f.loadFileAsString()); if (i != ins && ! l.either) continue; const auto dir = f.getParentDirectory(); auto go = [q, chosen, f, ins] { chosen (PatchPlug::describe (*q, f.getFileNameWithoutExtension(), f.getFullPathName(), ins)); }; if (dir == root || dir.getFileName() == f.getFileNameWithoutExtension()) mine.addItem (f.getFileNameWithoutExtension(), go); else folders[dir.getRelativePathFrom (root)].addItem (f.getFileNameWithoutExtension(), go); }
    for (auto& [n, sub] : folders) mine.addSubMenu (n, sub); m.addSubMenu ("My patches", mine, mine.getNumItems() > 0);
    m.addItem ("Open a file...", [q, chosen, ins] { chooser() = std::make_unique<juce::FileChooser> ("A " + q->name + " patch", patchFolder (*q), "*." + q->extension.replace (";", ";*.")); chooser()->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [q, chosen, ins] (const juce::FileChooser& c) { if (const auto f = c.getResult(); f.existsAsFile()) chosen (PatchPlug::describe (*q, f.getFileNameWithoutExtension(), f.getFullPathName(), ins)); }); }); return m;
}
std::vector<BlockExample> blockFiles (const char* end, const std::vector<PatchExample>& patches, const String& comment)
{
    std::vector<BlockExample> v; for (int i = 0; i < BinaryData::namedResourceListSize; ++i) { const String n (BinaryData::originalFilenames[i]); if (! n.startsWith ("block ") || ! n.endsWith (end)) continue; int size = 0; const char* d = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size); v.push_back ({ n.substring (6).upToLastOccurrenceOf (".", false, false), String::fromUTF8 (d, size).replace ("\r", ""), false }); }
    for (auto& e : patches) if (! e.instrument || e.group == "Generative" || e.group == "Machines" || e.group == "Pads") v.push_back ({ e.name, comment.isNotEmpty() ? comment + " " + e.name.toLowerCase() + "\n" + e.text : e.text, ! e.instrument }); return v;
}
File patchFolder (const PatchLanguage& l) { return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Twinlane").getChildFile (l.name + " patches"); }

struct PatchPlug::Param : juce::AudioPluginInstance::HostedParameter
{
    explicit Param (int i) : spare ("-" + String (i)) {} PatchKnob k; std::atomic<float> v { 0 }; std::atomic<bool> fresh { false }; const String spare;
    String getParameterID() const override { return k.id.isEmpty() ? spare : k.id; } String getName (int n) const override { return k.name.substring (0, n); } String getLabel() const override { return k.unit; } bool isAutomatable() const override { return k.id.isNotEmpty(); }
    float getValue() const override { return v; } void setValue (float x) override { v = juce::jlimit (0.0f, 1.0f, x); fresh = true; } float getDefaultValue() const override { return k.knob (k.start); } int getNumSteps() const override { return k.steps > 1 ? k.steps : juce::AudioProcessor::getDefaultNumParameterSteps(); }
    float getValueForText (const String& t) const override { return k.knob (t.getFloatValue()); }
    String getText (float x, int) const override { const float y = k.value (x), a = std::abs (y); if (k.choices.size() > 1) return k.choices[juce::jlimit (0, k.choices.size() - 1, juce::roundToInt (y - k.lo))]; return k.steps > 1 && k.hi - k.lo == (float) (k.steps - 1) ? String (juce::roundToInt (y)) : String (y, a >= 100 ? 0 : a >= 10 ? 1 : 2); }
};

juce::PluginDescription PatchPlug::describe (const PatchLanguage& l, const String& name, const String& from, bool instrument)
{
    juce::PluginDescription d; d.name = d.descriptiveName = name; d.pluginFormatName = kFormat; d.manufacturerName = l.name; d.category = l.key; d.fileOrIdentifier = from; d.isInstrument = instrument; d.numInputChannels = instrument ? 0 : 2; d.numOutputChannels = 2; d.uniqueId = d.deprecatedUid = (l.key + from).hashCode(); return d;
}
std::unique_ptr<PatchPlug> PatchPlug::create (const juce::PluginDescription& d, double r, String& error)
{
    const auto* l = patchLanguage (d.category); if (l == nullptr) { error = "This version of Twinlane has no " + d.manufacturerName; return nullptr; } auto p = std::unique_ptr<PatchPlug> (new PatchPlug (d, *l, r));
    if (File::isAbsolutePath (d.fileOrIdentifier)) { const File f (d.fileOrIdentifier); if (f.existsAsFile()) p->load (l->gather (f.loadFileAsString(), f.getParentDirectory()), d.name, f, false); else p->load (l->blank (d.isInstrument), d.name, {}, false); return p; } // a missing file: what the song kept is put in next
    for (auto& e : l->examples()) if (e.name == d.fileOrIdentifier) { p->load (e.text, e.name, {}, false); return p; } p->load (l->blank (d.isInstrument), d.name, {}, false); return p;
}
PatchPlug::PatchPlug (const juce::PluginDescription& d, const PatchLanguage& l, double r)
    : juce::AudioPluginInstance (BusesProperties().withInput ("In", juce::AudioChannelSet::stereo()).withOutput ("Out", juce::AudioChannelSet::stereo())), title (d.name), desc (d), lang (&l), rate (r)
{
    for (int i = 0; i < kKnobs; ++i) { auto q = std::make_unique<Param> (i); knobs.push_back (q.get()); addHostedParameter (std::move (q)); }
}
PatchPlug::~PatchPlug() = default;
const PatchKnob& PatchPlug::knob (int i) const { return knobs[(size_t) i]->k; } float PatchPlug::knobValue (int i) const { return knobs[(size_t) i]->v; } void PatchPlug::setKnob (int i, float v) { knobs[(size_t) i]->setValueNotifyingHost (v); }

void PatchPlug::load (const String& t, const String& name, const File& from, bool keep, bool mayAsk)
{
    if (lang->change && core && ! core->broken && madeAt == rate && lang->change (*core, t))
    {
        source = t; home = from; title = name; stamp = newest(); trouble = {}; { const juce::ScopedLock sl (getCallbackLock()); for (int i = 0; i < used; ++i) { auto& q = *knobs[(size_t) i]; q.k = core->knobs[(size_t) i]; if (! keep) { q.v = q.k.knob (q.k.start); q.fresh = true; } } } if (! keep) knobsChanged = true; ++version; return;
    }
    if (lang->compile && mayAsk) lang->compile (t, false); // the answer comes later, and checkFile looks for it
    auto made = lang->make (t, from.getParentDirectory(), rate); source = t; home = from; title = name; stamp = newest(); if (made->waiting) { keepLater = waiting ? keepLater : keep; waiting = mayAsk; if (! mayAsk) made->problem = "This was saved without its sound. Press Run to compile it"; } else waiting = false; if (made->broken && (keep || made->waiting) && core && ! core->broken && madeAt == rate) { trouble = made->problem; ++version; return; } trouble = {}; madeAt = rate; std::map<String, float> was; if (keep) for (int i = 0; i < used; ++i) was[knobs[(size_t) i]->k.id] = knobs[(size_t) i]->v;
    juce::StringArray before, after; for (int i = 0; i < used; ++i) before.add (knobs[(size_t) i]->k.id); std::shared_ptr<PatchCore> old;
    {
        const juce::ScopedLock sl (getCallbackLock()); old = std::move (core); core = made; used = std::min (kKnobs, (int) made->knobs.size());
        for (int i = 0; i < kKnobs; ++i) { auto& q = *knobs[(size_t) i]; q.k = i < used ? made->knobs[(size_t) i] : PatchKnob(); const auto k = was.find (q.k.id); q.v = k != was.end() ? k->second : q.k.knob (q.k.start); q.fresh = i < used; }
    }
    for (int i = 0; i < used; ++i) after.add (knobs[(size_t) i]->k.id); if (version > 0 && before != after) { if (! keep) another = true; knobsChanged = true; } ++version;
}
juce::Time PatchPlug::newest() const { juce::Time t; if (home.existsAsFile()) for (auto& f : patchFiles (source)) t = std::max (t, (f.name.isEmpty() ? home : home.getSiblingFile (f.name)).getLastModificationTime()); return t; }
bool PatchPlug::saveAs (const File& where)
{
    const auto all = patchFiles (source); auto f = where; for (size_t i = 1; i < all.size(); ++i) if (const auto o = where.getSiblingFile (all[i].name); o.existsAsFile() && o.loadFileAsString() != all[i].text && where != home) { f = where.getSiblingFile (where.getFileNameWithoutExtension()).getChildFile (where.getFileName()); break; } // another patch there has a file of that name
    if (! f.getParentDirectory().createDirectory()) return false; for (auto& x : all) if (! (x.name.isEmpty() ? f : f.getSiblingFile (x.name)).replaceWithText (x.text, false, false, "\n")) return false; home = f; title = f.getFileNameWithoutExtension(); stamp = newest(); ++version; return true;
}
File PatchPlug::workingCopy()
{
    if (home.existsAsFile() && lang->gather (home.loadFileAsString(), home.getParentDirectory()) == source) return home; const auto dir = patchFolder (*lang), sub = dir.getChildFile (title); const auto end = "." + lang->extension.upToFirstOccurrenceOf (";", false, false); auto f = (patchFiles (source).size() > 1 ? sub : dir).getChildFile (title + end);
    if (f.existsAsFile() && lang->gather (f.loadFileAsString(), f.getParentDirectory()) == source) { home = f; stamp = newest(); return f; } for (int n = 2; f.existsAsFile(); ++n) { const auto t = title + " " + String (n); f = (patchFiles (source).size() > 1 ? dir.getChildFile (t) : dir).getChildFile (t + end); } return saveAs (f) ? home : File();
}
bool PatchPlug::reload() { if (! home.existsAsFile()) return false; load (lang->gather (home.loadFileAsString(), home.getParentDirectory()), home.getFileNameWithoutExtension(), home, true); return true; }
bool PatchPlug::checkFile() { if (waiting && lang->known && lang->known (source)) { waiting = false; load (source, title, home, keepLater); return true; } if (home == File() || ! home.existsAsFile() || newest() == stamp || home.getSize() < 3) return false; return reload(); }

void PatchPlug::prepareToPlay (double r, int) { if (std::abs (r - rate) > 0.5) { rate = r; load (source, title, home, true); } }
void PatchPlug::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    if (! core) { b.clear(); return; } double bpm = 120, beat = 0; bool on = false; if (auto* h = getPlayHead()) if (const auto q = h->getPosition()) { bpm = q->getBpm().orFallback (120); beat = q->getPpqPosition().orFallback (0); on = q->getIsPlaying(); }
    core->time (bpm, beat, on); for (int i = 0; i < used; ++i) if (knobs[(size_t) i]->fresh.exchange (false)) core->set (i, knobs[(size_t) i]->k.value (knobs[(size_t) i]->v));
    for (const auto m : midi) if (m.numBytes >= 2) core->midi (m.data[0], m.data[1], m.numBytes > 2 ? m.data[2] : 0); midi.clear();
    float* l = b.getWritePointer (0); float* r = b.getWritePointer (b.getNumChannels() > 1 ? 1 : 0); core->run (l, r, b.getNumSamples());
    for (int i = 0; i < b.getNumSamples(); ++i) for (float* c : { l, r }) if (const float a = std::abs (c[i]); ! (a <= 2)) c[i] = ! (a < 1000) ? 0.0f : std::copysign (2 + 2 * std::tanh ((a - 2) / 2), c[i]); // a patch can blow up: 12 dB over full at most, whatever it does
}
void PatchPlug::getStateInformation (juce::MemoryBlock& m)
{
    juce::ValueTree t ("PATCH"); t.setProperty ("text", source, nullptr).setProperty ("name", title, nullptr).setProperty ("file", home.getFullPathName(), nullptr); if (lang->compiled) if (const auto b = lang->compiled (source); b.getSize() > 0) t.setProperty ("compiled", b, nullptr); for (int i = 0; i < used; ++i) { juce::ValueTree k ("K"); k.setProperty ("id", knobs[(size_t) i]->k.id, nullptr).setProperty ("v", knobs[(size_t) i]->v.load(), nullptr); t.appendChild (k, nullptr); }
    juce::MemoryOutputStream o (m, false); t.writeToStream (o);
}
void PatchPlug::setStateInformation (const void* d, int n)
{
    const auto t = juce::ValueTree::readFromData (d, (size_t) n); if (! t.hasType ("PATCH")) return; const auto f = t["file"].toString(); if (lang->learn) if (const auto* b = t["compiled"].getBinaryData()) lang->learn (t["text"].toString(), *b); load (t["text"].toString(), t["name"].toString(), File::isAbsolutePath (f) ? File (f) : File(), false, false);
    for (const auto k : t) for (int i = 0; i < used; ++i) if (knobs[(size_t) i]->k.id == k["id"].toString()) knobs[(size_t) i]->setValue (k["v"]);
}
} // namespace tl
