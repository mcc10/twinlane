#include "DrumGizmo.h"
#include <set>
namespace tl
{
using juce::String; using juce::File;
static File beside (const File& f, String path) { return f.getParentDirectory().getChildFile (path.replaceCharacter ('\\', '/')); }

bool readDrumGizmo (const File& f, DrumGizmoKit& k, String& problem)
{
    const auto x = juce::parseXML (f); if (! x || ! x->hasTagName ("drumkit")) { problem = f.getFileName() + " is not a DrumGizmo kit"; return false; }
    k = {}; k.file = f; k.rate = x->getDoubleAttribute ("samplerate", 44100); k.name = x->getStringAttribute ("name"); if (auto* m = x->getChildByName ("metadata")) k.name = m->getChildElementAllSubText ("title", k.name).trim(); if (k.name.isEmpty()) k.name = f.getFileNameWithoutExtension();
    auto* list = x->getChildByName ("instruments"); int missing = 0;
    if (list != nullptr) for (auto* i : list->getChildWithTagNameIterator ("instrument"))
    {
        DrumGizmoKit::Drum d; d.name = i->getStringAttribute ("name"); d.group = i->getStringAttribute ("group");
        for (auto* c : i->getChildWithTagNameIterator ("channelmap")) if (c->getStringAttribute ("main") == "true") d.mains.add (c->getStringAttribute ("in"));
        if (auto* c = i->getChildByName ("chokes")) for (auto* q : c->getChildWithTagNameIterator ("choke")) d.chokes.add (q->getStringAttribute ("instrument"));
        const auto file = beside (f, i->getStringAttribute ("file")); const auto y = juce::parseXML (file); auto* s = y ? y->getChildByName ("samples") : nullptr; if (s == nullptr) { ++missing; continue; }
        for (auto* h : s->getChildWithTagNameIterator ("sample"))
        {
            DrumGizmoKit::Hit hit; hit.power = h->getDoubleAttribute ("power", 0);
            for (auto* a : h->getChildWithTagNameIterator ("audiofile")) hit.mics.push_back ({ a->getStringAttribute ("channel"), beside (file, a->getStringAttribute ("file")).getFullPathName(), std::max (1, a->getIntAttribute ("filechannel", 1)) - 1 }); if (! hit.mics.empty()) d.hits.push_back (std::move (hit));
        }
        std::stable_sort (d.hits.begin(), d.hits.end(), [] (auto& a, auto& b) { return a.power < b.power; }); if (! d.hits.empty()) k.drums.push_back (std::move (d));
    }
    if (k.drums.empty()) { problem = missing > 0 ? "The kit file is there, but none of its " + String (missing) + " drum files are. Was the kit unpacked completely?" : String ("That kit has no drums in it"); return false; }
    // The map that comes with it says which MIDI note is which drum. A kit may have several; one whose name goes with the kit's file is best.
    auto files = f.getParentDirectory().findChildFiles (File::findFiles, false, "*.xml"); int best = -1; const auto tail = f.getFileNameWithoutExtension().fromLastOccurrenceOf ("_", false, false).toLowerCase();
    for (auto& m : files)
    {
        const auto y = m == f || m.getSize() > 1 << 20 ? nullptr : juce::parseXML (m); if (! y || ! y->hasTagName ("midimap")) continue; int score = 0; std::map<String, int> notes;
        for (auto* q : y->getChildWithTagNameIterator ("map")) { const int n = q->getIntAttribute ("note", -1); const auto who = q->getStringAttribute ("instr"); if (n >= 0 && n < 128 && ! notes.count (who)) notes[who] = n; }
        for (auto& d : k.drums) score += notes.count (d.name) ? 2 : 0; if (m.getFileNameWithoutExtension().toLowerCase().contains (tail)) ++score; if (score <= best) continue;
        best = score; k.midimap = m; for (auto& d : k.drums) d.note = notes.count (d.name) ? notes[d.name] : -1;
    }
    return true;
}

// ---- which microphones make the sound of a drum
static bool isRoom (const String& c) { const auto s = c.toLowerCase(); return s.contains ("amb") || s.contains ("room") || s.contains ("over") || s.startsWith ("oh") || s.contains ("_oh") || s.contains (" oh"); }
static int sideOf (const String& c) // -1 left, 1 right
{
    const auto s = c.toLowerCase().trim(); if (s.contains ("left")) return -1; if (s.contains ("right")) return 1; if (s.length() < 3) return 0; const auto last = s.getLastCharacter(), before = c.trim()[s.length() - 2]; const bool apart = before == '_' || before == ' ' || before == '-' || (juce::CharacterFunctions::isLowerCase (before) && juce::CharacterFunctions::isUpperCase (c.trim().getLastCharacter())) || isRoom (c);
    return ! apart ? 0 : last == 'l' ? -1 : last == 'r' ? 1 : 0;
}
static String withoutSide (const String& c) { auto s = c.toLowerCase().trim(); for (auto* w : { "left", "right" }) if (s.contains (w)) return s.replace (w, "").trim(); return sideOf (c) != 0 ? s.dropLastCharacters (1) : s; }
static int orderOf (const String& name) // where a drum goes among the pads
{
    const auto s = name.toLowerCase(); auto has = [&] (std::initializer_list<const char*> l) { for (auto* x : l) if (s.contains (x)) return true; return false; };
    return has ({ "kick", "kdrum", "bassdrum", "bass drum", "bass_drum" }) || s.startsWith ("bd") ? 0 : has ({ "snare" }) || s.startsWith ("sd") ? 1 : has ({ "hihat", "hi-hat", "hi_hat", "hat" }) || s.startsWith ("hh") ? 2 : has ({ "tom", "floor" }) ? 3 : has ({ "ride" }) ? 4 : has ({ "crash" }) ? 5 : has ({ "china", "splash", "cymbal", "stack" }) ? 6 : 7;
}

DrumGizmoLoad loadDrumGizmo (const DrumGizmoKit& k, int layers, const std::function<bool (float)>& progress)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats(); layers = juce::jlimit (1, 16, layers);
    struct Made { const DrumGizmoKit::Drum* drum; std::vector<std::shared_ptr<SampleData>> hits; std::vector<float> peaks; }; std::vector<Made> made; std::vector<const DrumGizmoKit::Drum*> order; for (auto& d : k.drums) order.push_back (&d);
    std::stable_sort (order.begin(), order.end(), [] (auto* a, auto* b) { const int x = orderOf (a->name), y = orderOf (b->name); return x != y ? x < y : (unsigned) a->note < (unsigned) b->note; }); const int left = std::max (0, (int) order.size() - kPads); if (left > 0) order.resize ((size_t) kPads);
    std::set<String> lost; int done = 0; float loudest = 0; const int total = (int) order.size() * layers;
    for (auto* d : order)
    {
        Made m { d, {}, {} }; const int n = (int) d->hits.size(), use = std::min (n, layers);
        for (int j = 0; j < use; ++j)
        {
            if (! progress ((float) done / (float) std::max (1, total))) return {}; done += j + 1 == use ? layers - j : 1;
            const auto& h = d->hits[(size_t) (use == 1 ? n - 1 : (int) std::lround ((double) j * (n - 1) / (use - 1)))]; std::map<String, std::vector<const DrumGizmoKit::Sound*>> byFile; for (auto& s : h.mics) byFile[s.file].push_back (&s);
            struct Mic { String name; juce::AudioBuffer<float> audio; float peak; }; std::vector<Mic> mics; double rate = k.rate; int len = 0;
            for (auto& [file, ss] : byFile)
            {
                std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (File (file))); if (! r || r->lengthInSamples < 2 || r->numChannels > 64) { lost.insert (File (file).getFileName()); continue; } rate = r->sampleRate; const int frames = (int) std::min<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 10));
                juce::AudioBuffer<float> all ((int) r->numChannels, frames); if (! r->read (all.getArrayOfWritePointers(), all.getNumChannels(), 0, frames)) { lost.insert (File (file).getFileName()); continue; } len = std::max (len, frames);
                for (auto* s : ss) if (s->index < all.getNumChannels()) { Mic q; q.name = s->channel; q.audio.setSize (1, frames); q.audio.copyFrom (0, 0, all, s->index, 0, frames); q.peak = q.audio.getMagnitude (0, frames); mics.push_back (std::move (q)); }
            }
            if (mics.empty() || len < 2) continue; const bool named = std::any_of (mics.begin(), mics.end(), [&] (auto& q) { return d->mains.contains (q.name); }), rooms = std::any_of (mics.begin(), mics.end(), [] (auto& q) { return isRoom (q.name); });
            float close = 0; for (auto& q : mics) if (! isRoom (q.name)) close = std::max (close, q.peak);
            auto twin = [&] (const Mic& q) { for (auto& o : mics) if (sideOf (q.name) != 0 && sideOf (o.name) == -sideOf (q.name) && ! isRoom (o.name) && withoutSide (o.name) == withoutSide (q.name) && o.peak >= close * 0.999f) return true; return false; }; // the other half of the loudest: a kit mixed to stereo has just a left and a right
            auto out = std::make_shared<SampleData>(); out->rate = rate; out->name = d->name; juce::AudioBuffer<float> mix (2, len); mix.clear();
            for (auto& q : mics)
            {
                // The drum's own microphones in full and the overheads and room behind them. What leaks into the other drums' microphones stays out.
                const bool room = isRoom (q.name), main = named ? d->mains.contains (q.name) : room || q.peak >= close * 0.999f || twin (q); const float g = main ? 1.0f : room ? 0.5f : 0.0f; if (g <= 0) continue; const int side = sideOf (q.name), m2 = q.audio.getNumSamples();
                mix.addFrom (0, 0, q.audio, 0, 0, m2, g * (side > 0 ? 0.0f : side < 0 ? 1.0f : 0.7071f)); mix.addFrom (1, 0, q.audio, 0, 0, m2, g * (side < 0 ? 0.0f : side > 0 ? 1.0f : 0.7071f));
            }
            juce::ignoreUnused (rooms); const float peak = mix.getMagnitude (0, len); if (! (peak > 1.0e-6f) || ! std::isfinite (peak)) continue;
            auto loud = [&] (int i, float over) { return std::abs (mix.getSample (0, i)) > over || std::abs (mix.getSample (1, i)) > over; }; int a = 0, b = len; while (a < len - 2 && ! loud (a, peak * 0.01f)) ++a; a = std::max (0, a - (int) (rate * 0.001)); while (b > a + 64 && ! loud (b - 1, peak * 0.0007f)) --b; b = std::min (len, b + (int) (rate * 0.01));
            out->audio.setSize (2, b - a); for (int c = 0; c < 2; ++c) out->audio.copyFrom (c, 0, mix, c, a, b - a); const int in = std::min (b - a, a > 0 ? (int) (rate * 0.0005) : 0), fade = std::min (b - a, b == len ? (int) (rate * 0.4) : (int) (rate * 0.01)); if (in > 0) out->audio.applyGainRamp (0, in, 0, 1); out->audio.applyGainRamp (b - a - fade, fade, 1, 0);
            m.hits.push_back (out); m.peaks.push_back (peak); loudest = std::max (loudest, peak);
        }
        if (! m.hits.empty()) made.push_back (std::move (m));
    }
    DrumGizmoLoad r; if (made.empty()) { r.report = "None of the kit's sound files could be read. The kit may not be unpacked completely."; return r; }
    // Every layer is brought up to its drum's hardest hit, because a pad already plays softer when it is hit softer; the drums keep their balance.
    auto inst = std::make_shared<Instrument>(); inst->name = k.name; auto rack = std::make_shared<Rack>(); rack->notes.fill (-1); std::map<String, int> choke; std::map<String, int> at; int chokes = 0; size_t bytes = 0; size_t most = 0;
    for (size_t i = 0; i < made.size(); ++i)
    {
        auto& m = made[i]; auto& pad = rack->pads[i]; pad.name = m.drum->name; pad.release = 0.05f; const float top = m.peaks.back() > 0 ? *std::max_element (m.peaks.begin(), m.peaks.end()) : 1; at[m.drum->name] = (int) i; most = std::max (most, m.hits.size());
        for (size_t j = 0; j < m.hits.size(); ++j) { m.hits[j]->audio.applyGain (0.95f / loudest * std::min (16.0f, top / m.peaks[j])); m.hits[j]->buildPeaks(); bytes += (size_t) m.hits[j]->length() * 2; const auto label = m.drum->name + (m.hits.size() > 1 ? " " + String (j + 1) : String()); m.hits[j]->name = label; if (j == 0) pad.sample = m.hits[j]; else pad.more.push_back ({ m.hits[j], label }); }
        pad.layering = pad.more.empty() ? 0 : 4; if (const int n = m.drum->note; n >= 0 && rack->padFor (n) < 0) rack->notes[i] = n;
        if (m.drum->group.isNotEmpty()) { auto& c = choke[m.drum->group]; if (c == 0 && chokes < 8) c = ++chokes; pad.choke = c; }
    }
    for (auto& m : made) for (auto& other : m.drum->chokes) if (at.count (other)) { auto& a = rack->pads[(size_t) at[m.drum->name]]; auto& b = rack->pads[(size_t) at[other]]; if (a.choke == 0 && b.choke == 0 && chokes < 8) a.choke = b.choke = ++chokes; else if (a.choke == 0) a.choke = b.choke; else if (b.choke == 0) b.choke = a.choke; }
    rack->fillNotes(); inst->rack = rack; r.inst = inst; r.report = String (made.size()) + " drums, up to " + String (most) + " layers each, " + juce::File::descriptionOfSizeInBytes ((juce::int64) (bytes * 4)) + " in memory";
    if (k.midimap == File()) r.report << ". The kit has no MIDI map, so the pads have numbers of their own"; if (left > 0) r.report << ". " << left << " more drums did not fit on the 64 pads"; if (! lost.empty()) r.report << ". " << (int) lost.size() << " sound files could not be read, such as " << *lost.begin();
    return r;
}

std::vector<FoundKit> findDrumGizmo (const std::vector<File>& folders, const std::function<bool()>& stop, const std::function<void (const FoundKit&)>& each)
{
    std::vector<FoundKit> r; std::set<String> seen; int looked = 0;
    std::function<void (const File&, int)> walk = [&] (const File& d, int depth)
    {
        if (stop() || depth > 6 || looked > 60000 || ! seen.insert (d.getFullPathName()).second) return; ++looked; const auto before = r.size();
        for (const auto& e : juce::RangedDirectoryIterator (d, false, "*.xml", File::findFiles))
        {
            const auto f = e.getFile(); if (stop() || r.size() >= 200) return; juce::FileInputStream in (f); if (! in.openedOk()) continue; char head[1500] {}; const int n = in.read (head, sizeof (head) - 1); const String s = String::fromUTF8 (head, std::max (0, n)); if (! s.contains ("<drumkit")) continue;
            String name = s.fromFirstOccurrenceOf ("<title>", false, false).upToFirstOccurrenceOf ("</title>", false, false).trim(); if (name.isEmpty()) name = s.fromFirstOccurrenceOf ("<drumkit", false, false).upToFirstOccurrenceOf (">", false, false).fromFirstOccurrenceOf (" name=\"", false, false).upToFirstOccurrenceOf ("\"", false, false).trim(); const auto file = f.getFileNameWithoutExtension(); r.push_back ({ name.isEmpty() || name == file ? file : name + "  (" + file + ")", f }); if (each) each (r.back());
        }
        for (const auto& e : juce::RangedDirectoryIterator (d, false, "*", File::findDirectories)) { const auto f = e.getFile(); const auto n = f.getFileName().toLowerCase(); if (f.isSymbolicLink() || e.isHidden() || n.startsWith (".") || n.startsWith ("$") || n == "appdata" || n == "node_modules" || (n == "samples" && r.size() > before) /* a kit's own sounds */ || n == "windows") continue; walk (f, depth + 1); }
    };
    for (auto& f : folders) if (f.isDirectory()) walk (f, 0); std::sort (r.begin(), r.end(), [] (auto& a, auto& b) { return a.name.compareNatural (b.name) < 0; }); return r;
}
} // namespace tl
