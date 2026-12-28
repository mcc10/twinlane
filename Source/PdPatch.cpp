#include "Patch.h"
#include "Shared.h"
#include "BinaryData.h"
#include <mutex>
#include <shared_mutex>
#define PD_INTERNAL 1 // it is part of this program, not a DLL beside it
extern "C" {
#include "z_libpd.h"
#include "g_canvas.h"
extern t_class* text_class; int obj_ninlets (const t_object*); int obj_noutlets (const t_object*); int obj_issignalinlet (const t_object*, int); int obj_issignaloutlet (const t_object*, int);
}

// Pure Data inside Twinlane. Every patch has a copy of Pd to itself, so names in one never reach another.
//
// Knobs: [tl-knob cutoff 50 8000 800 log] in a patch makes a knob called cutoff, from 50 to 8000, starting at 800. [tl-knob~] is the same as a
// signal, smoothed. A slider, number box, toggle or radio with a receive name becomes a knob too. MIDI comes from [notein], [ctlin], [bendin].
// The song's clock: [r tl-bpm], [r tl-beat] (the number of each beat as it starts), [r tl-playing].
// As a pattern: [noteout] and [makenote] play the song's instruments, [r tl-bang] is the Bang button, and [r tl-step] counts sixteenths. All to the sample.
namespace tl
{
using juce::String; using juce::File;
juce::File pdLibrary() // the building blocks Twinlane adds, and the ones that come with Pd
{
    static const File dir = [] { const auto d = File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Twinlane").getChildFile ("pd-library"); d.createDirectory(); for (int i = 0; i < BinaryData::namedResourceListSize; ++i) { const String n (BinaryData::originalFilenames[i]); if (! n.startsWith ("lib-") || ! n.endsWith (".pd")) continue; int size = 0; if (const char* data = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size)) { const auto f = d.getChildFile (n.substring (4)); if (f.getSize() != size) f.replaceWithData (data, (size_t) size); } } return d; }(); return dir;
}
static std::vector<juce::StringArray> statements (const String& text) // Pd's file format: words, ended by an unescaped ;
{
    std::vector<juce::StringArray> all; juce::StringArray now; String word; bool esc = false; auto push = [&] { if (word.isNotEmpty()) now.add (word); word = {}; };
    for (auto p = text.getCharPointer(); ! p.isEmpty(); ++p) { const auto c = *p; if (esc) { word += c; esc = false; continue; } if (c == '\\') { word += c; esc = true; continue; } if (c == ';') { push(); all.push_back (now); now.clear(); } else if (c == ' ' || c == '\n' || c == '\r' || c == '\t') push(); else word += c; } return all;
}
static std::vector<PatchKnob> knobsIn (const String& everything)
{
    std::vector<PatchKnob> all; auto add = [&] (PatchKnob k) { if (k.id.isEmpty() || k.id.contains ("$")) return; for (auto& x : all) if (x.id == k.id) return; all.push_back (std::move (k)); };
    for (auto& file : patchFiles (everything)) { int depth = 0; for (auto& s : statements (file.text))
    {
        if (s[0] == "#N" && s[1] == "canvas") { ++depth; continue; } if (s[0] == "#X" && s[1] == "restore") { --depth; continue; } if (s[0] != "#X") continue; auto num = [&] (int i) { return s[i].getFloatValue(); };
        const auto what = s[4]; PatchKnob k; if (s[1] == "obj" && (what == "tl-knob" || what == "tl-knob~"))
        {
            k.id = s[5]; k.name = k.id.replaceCharacter ('_', ' '); k.lo = num (6); k.hi = s.size() > 7 ? num (7) : 1; k.start = s.size() > 8 ? num (8) : k.lo; for (int i = 9; i < s.size(); ++i) { if (s[i] == "log") k.log = true; else if (s[i] == "int") k.steps = juce::roundToInt (std::abs (k.hi - k.lo)) + 1; else if (! s[i].endsWithChar (',')) k.unit = s[i]; } k.id = "tl-" + k.id; add (k); continue;
        }
        if (s[1] != "obj" || depth > 1) continue; const bool slider = what == "hsl" || what == "vsl", box = what == "nbx", toggle = what == "tgl", radio = what == "hradio" || what == "vradio"; if (! slider && ! box && ! toggle && ! radio) continue;
        const auto r = s[toggle ? 8 : radio ? 10 : 12]; if (r.isEmpty() || r == "empty") continue; const auto label = s[toggle ? 9 : radio ? 11 : 13]; k.id = r; k.name = (label == "empty" ? r : label).replaceCharacter ('_', ' ');
        if (toggle) { k.steps = 2; k.start = num (s.size() - 2) != 0 ? 1.0f : 0.0f; } else if (radio) { k.hi = std::max (1.0f, num (8) - 1); k.steps = (int) k.hi + 1; k.start = num (s.size() - 1); }
        else { k.lo = num (7); k.hi = num (8); k.log = num (9) > 0; const float v = num (s.size() - (2)); k.start = box ? num (s.size() - 2) : k.lo; if (slider) { const float len = (what == "hsl" ? num (5) : num (6)) - 1; const float at = len > 0 ? v / 100 / len : 0; k.start = k.value (at); } if (k.hi < -1.0e30f || k.hi > 1.0e30f || k.hi == k.lo) { k.lo = 0; k.hi = 127; } }
        add (k);
    } }
    return all;
}

static juce::String gather (const String& text, const File& folder, const std::function<String (const String&)>& other = {}) // the abstractions beside a patch, and the ones those use
{
    auto files = patchFiles (text); files.resize (1); auto has = [&] (const String& n) { for (auto& f : files) if (f.name == n) return true; return false; };
    for (size_t i = 0; i < files.size() && files.size() < 64; ++i) for (auto& s : statements (files[i].text)) if (s[0] == "#X" && s[1] == "obj") for (int k = 4; k < (s[4] == "clone" ? s.size() : 5); ++k) { const auto n = s[k] + ".pd"; if (s[k].isEmpty() || s[k].containsAnyOf ("\\/:*?\"<>|$,") || s[k].startsWith ("tl-") || has (n)) continue; String t; if (other) t = other (n); else if (folder.isDirectory()) if (const auto f = folder.getChildFile (n); f.existsAsFile()) t = f.loadFileAsString(); if (t.isNotEmpty()) files.push_back ({ n, t }); }
    return bundle (files);
}

static std::shared_mutex& instances() { static std::shared_mutex m; return m; } // Pd keeps one list of all its copies. Adding one takes a fifth of a millisecond, and the others wait for it
struct PdCore : PatchCore
{
    t_pdinstance* pd = nullptr; void* patch = nullptr; File temp; juce::StringArray log; std::vector<std::string> names; double lastBpm = -1; long lastBeat = -1; int lastOn = -1; float in[128] {}, out[128] {}; int have = 0;
    std::vector<std::pair<std::string, SharedLink>> net; std::vector<void*> bound; std::vector<std::string> signals; bool feeding = false; t_clock* signalClock = nullptr; struct Due { int which, at; float v; }; std::vector<Due> due; size_t dueAt = 0;
    static void banged (const char* who) { if (who[0] == '!') heard (who, 1); }
    static void fed (PdCore* c) { const double now = clock_gettimesince (c->tickAt) * c->sr / 1000; c->feeding = true; while (c->dueAt < c->due.size() && c->due[c->dueAt].at <= now + 0.01) { const auto d = c->due[c->dueAt++]; tellPd (c->signals[(size_t) d.which].c_str(), d.v); } c->feeding = false; if (c->dueAt < c->due.size()) clock_delay (c->signalClock, (c->due[c->dueAt].at - now) * 1000 / c->sr); }
    static void heard (const char* who, float v) { if (auto* c = static_cast<PdCore*> (libpd_get_instancedata())) if (who[0] == '!') { if (! c->feeding) Signals::all().fire (Signals::all().find (who + 1), c->ahead, juce::jlimit (0, 63, (int) std::lround (clock_gettimesince (c->tickAt) * c->sr / 1000)), v, c); } else for (auto& x : c->net) if (x.first == who) x.second.tell (v); }
    static void print (const char* s) { if (auto* c = static_cast<PdCore*> (libpd_get_instancedata())) { c->line += String::fromUTF8 (s); while (c->line.containsChar ('\n')) { const auto one = c->line.upToFirstOccurrenceOf ("\n", false, false).trim(); if (one.isNotEmpty() && c->log.size() < 40) c->log.add (one); c->line = c->line.fromFirstOccurrenceOf ("\n", false, false); } } } String line;
    const bool pattern; const double sr; double beatAt = 0, perSample = 0, tickAt = 0; t_clock *stepClock = nullptr, *bangClock = nullptr; long lastStep = -1, stepNow = 0; bool struck = false; int strikeAt = 0;
    static void played (int channel, int note, int vel) { if (auto* c = static_cast<PdCore*> (libpd_get_instancedata())) if (c->pattern) c->give ({ (int) std::lround (clock_gettimesince (c->tickAt) * c->sr / 1000), note, vel, channel % 16 == 0 ? 0 : channel % 16 + 1, -1, -1.0 }); }
    static void tellPd (const char* who, float v) { if (auto* t = gensym (who)->s_thing) pd_float (t, v); } /* from inside Pd, which is locked then */ static void stepped (PdCore* c) { if (c->stepNow % 4 == 0) tellPd ("tl-beat", (float) (c->stepNow / 4)); tellPd ("tl-step", (float) c->stepNow); } static void hit (PdCore*) { if (auto* t = gensym ("tl-bang")->s_thing) pd_bang (t); }
    PdCore (const String& text, const File& home, double rate, bool asPattern = false) : pattern (asPattern), sr (rate)
    {
        static std::once_flag once; std::call_once (once, [] { libpd_init(); }); { const std::unique_lock l (instances()); pd = libpd_new_instance(); } if (pd == nullptr) { problem = "Pd could not be started"; return; } libpd_set_instance (pd); libpd_set_instancedata (this, nullptr); libpd_set_printhook (print); libpd_set_floathook (heard); libpd_set_noteonhook (played); libpd_set_banghook (banged); tickAt = clock_getlogicaltime(); if (pattern) { stepClock = clock_new (this, (t_method) stepped); bangClock = clock_new (this, (t_method) hit); }
        libpd_init_audio (2, 2, (int) std::lround (rate)); libpd_add_to_search_path (pdLibrary().getFullPathName().toRawUTF8()); if (home.isDirectory()) libpd_add_to_search_path (home.getFullPathName().toRawUTF8());
        knobs = knobsIn (text); for (auto& k : knobs) names.push_back (k.id.toStdString()); temp = File::getSpecialLocation (File::tempDirectory).getChildFile ("twinlane-pd-" + String::toHexString (juce::Random::getSystemRandom().nextInt64())); temp.createDirectory(); for (auto& f : patchFiles (text)) temp.getChildFile (f.name.isEmpty() ? String ("patch.pd") : f.name).replaceWithText (f.text, false, false, "\n");
        patch = libpd_openfile ("patch.pd", temp.getFullPathName().replaceCharacter ('\\', '/').toRawUTF8()); if (patch == nullptr) problem = "Pd could not read this patch";
        for (int i = 0; i < log.size(); ++i) if (log[i].contains ("couldn't create") || log[i].startsWith ("error")) { problem = log[i].contains ("couldn't create") ? "Pd has no object called " + (i > 0 ? log[i - 1].fromLastOccurrenceOf ("error: ", false, true) : log[i]).quoted() : log[i]; break; }
        for (auto& n : sharedNames (text)) { SharedLink l; l.slot = Shared::all().find (n.c_str() + 1); net.push_back ({ n, l }); if (auto* b = libpd_bind (n.c_str())) bound.push_back (b); }
        for (auto& n : signalNames (text.toStdString(), "!")) if (text.contains ("s !" + String (n)) || text.contains ("r !" + String (n)) || text.contains ("send !" + String (n)) || text.contains ("receive !" + String (n))) { signals.push_back ("!" + n); ear.names.push_back (Signals::all().find (n.c_str())); if (auto* b = libpd_bind (signals.back().c_str())) bound.push_back (b); } if (! signals.empty()) signalClock = clock_new (this, (t_method) fed); due.reserve (128);
        libpd_start_message (1); libpd_add_float (1); libpd_finish_message ("pd", "dsp");
    }
    ~PdCore() override { if (pd != nullptr) { libpd_set_instance (pd); if (stepClock != nullptr) clock_free (stepClock); if (signalClock != nullptr) clock_free (signalClock); if (bangClock != nullptr) clock_free (bangClock); for (auto* b : bound) libpd_unbind (b); if (patch != nullptr) libpd_closefile (patch); libpd_set_instancedata (nullptr, nullptr); const std::unique_lock l (instances()); libpd_free_instance (pd); } if (temp != File()) temp.deleteRecursively(); }
    void run (float* l, float* r, int n) override // Pd works 64 samples at a time, and so does Twinlane
    {
        if (pd == nullptr || patch == nullptr) return; const std::shared_lock lock (instances()); libpd_set_instance (pd);
        { float v; for (auto& x : net) if (x.second.news (v)) libpd_float (x.first.c_str(), v); }
        tickAt = clock_getlogicaltime(); if (signalClock != nullptr) { due.clear(); dueAt = 0; ear.hear (this, ahead, n, [this] (int k, int at, float v) { if (due.size() < due.capacity()) due.push_back ({ k, at, v }); }); if (! due.empty()) clock_delay (signalClock, due[0].at * 1000 / sr); }
        if (pattern)
        {
 const double next = std::ceil (beatAt * 4 - 1.0e-6); if (perSample > 0 && (long) next != lastStep) if (const double at = std::max (0.0, (next / 4 - beatAt) / perSample); at < 63.5) { stepNow = lastStep = (long) next; clock_delay (stepClock, std::round (at) * 1000 / sr); }
            if (std::exchange (struck, false)) clock_delay (bangClock, strikeAt * 1000 / sr);
        }
        for (int at = 0; at + 64 <= n; at += 64) { for (int i = 0; i < 64; ++i) { in[i * 2] = l[at + i]; in[i * 2 + 1] = r[at + i]; } libpd_process_float (1, in, out); for (int i = 0; i < 64; ++i) { l[at + i] = out[i * 2]; r[at + i] = out[i * 2 + 1]; } }
    }
    void midi (int status, int a, int b) override
    {
        if (pd == nullptr) return; const std::shared_lock lock (instances()); libpd_set_instance (pd); const int c = status & 15; switch (status & 0xf0) { case 0x90: libpd_noteon (c, a, b); break; case 0x80: libpd_noteon (c, a, 0); break; case 0xa0: libpd_polyaftertouch (c, a, b); break; case 0xb0: libpd_controlchange (c, a, b); break; case 0xc0: libpd_programchange (c, a); break; case 0xd0: libpd_aftertouch (c, a); break; case 0xe0: libpd_pitchbend (c, a + b * 128 - 8192); break; default: break; }
    }
    t_glist* canvasAt (const std::vector<int>& path) const { auto* c = static_cast<t_glist*> (patch); for (int k : path) { auto* g = c != nullptr ? c->gl_list : nullptr; while (g != nullptr && k-- > 0) g = g->g_next; c = g != nullptr && pd_class (&g->g_pd) == canvas_class ? reinterpret_cast<t_glist*> (g) : nullptr; } return c; }
    std::vector<Ports> ports (const std::vector<int>& path) const override
    {
        std::vector<Ports> v; if (pd == nullptr || patch == nullptr) return v; const std::shared_lock lock (instances()); libpd_set_instance (pd); auto* c = canvasAt (path); if (c == nullptr) return v;
        for (auto* g = c->gl_list; g != nullptr; g = g->g_next) { Ports q; if (auto* o = pd_checkobject (&g->g_pd)) { const bool plain = pd_class (&g->g_pd) == text_class; q.ok = ! (plain && o->te_type == T_OBJECT); if (! plain) { q.in = obj_ninlets (o); q.out = obj_noutlets (o); for (int i = 0; i < std::min (q.in, 32); ++i) if (obj_issignalinlet (o, i)) q.sigIn |= 1u << i; for (int i = 0; i < std::min (q.out, 32); ++i) if (obj_issignaloutlet (o, i)) q.sigOut |= 1u << i; } } v.push_back (q); } return v;
    }
    void poke (const std::vector<int>& path, int box, bool bang, float v) override { if (pd == nullptr || patch == nullptr) return; const std::shared_lock lock (instances()); libpd_set_instance (pd); auto* c = canvasAt (path); auto* g = c != nullptr ? c->gl_list : nullptr; while (g != nullptr && box-- > 0) g = g->g_next; if (g != nullptr && pd_checkobject (&g->g_pd) != nullptr) { if (bang) pd_bang (&g->g_pd); else pd_float (&g->g_pd, v); } }
    void set (int k, float v) override { if (pd == nullptr || k >= (int) names.size()) return; const std::shared_lock lock (instances()); libpd_set_instance (pd); libpd_float (names[(size_t) k].c_str(), v); }
    void bang (int at) override { struck = true; strikeAt = at; }
    void time (double bpm, double beat, bool playing) override
    {
        if (pattern) { beatAt = beat; perSample = bpm / 60 / sr; if (pd != nullptr && (bpm != lastBpm || lastOn != 1)) { const std::shared_lock lock (instances()); libpd_set_instance (pd); if (bpm != lastBpm) libpd_float ("tl-bpm", (float) bpm); if (lastOn != 1) libpd_float ("tl-playing", 1); lastBpm = bpm; lastOn = 1; } return; }
        if (pd == nullptr) return; if (bpm == lastBpm && (int) playing == lastOn && (! playing || (long) std::floor (beat) == lastBeat)) return; const std::shared_lock lock (instances()); libpd_set_instance (pd);
        if (bpm != lastBpm) { lastBpm = bpm; libpd_float ("tl-bpm", (float) bpm); } if ((int) playing != lastOn) { lastOn = playing; libpd_float ("tl-playing", playing ? 1.0f : 0.0f); lastBeat = -1; } if (playing && (long) std::floor (beat) != lastBeat) { lastBeat = (long) std::floor (beat); libpd_float ("tl-beat", (float) lastBeat); }
    }
};

static std::vector<PatchExample> pdExamples() // the first comment of each says: tl-info, group, what it does
{
    static const std::vector<PatchExample> all = []
    {
        std::vector<PatchExample> v; for (int i = 0; i < BinaryData::namedResourceListSize; ++i) { const String n (BinaryData::originalFilenames[i]); if (! n.endsWith (".pd") || n.startsWith ("lib-") || n.startsWith ("voice-")) continue; int size = 0; const char* d = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size); PatchExample e; e.text = String::fromUTF8 (d, size); e.name = n.dropLastCharacters (3); e.text = gather (e.text, {}, [] (const String& want) { for (int k = 0; k < BinaryData::namedResourceListSize; ++k) if (want == BinaryData::originalFilenames[k]) { int z = 0; const char* t = BinaryData::getNamedResource (BinaryData::namedResourceList[k], z); return String::fromUTF8 (t, z); } return String(); });
            for (auto& s : statements (patchFiles (e.text)[0].text)) if (s[1] == "text" && s[4] == "tl-info") { auto rest = s; rest.removeRange (0, 5); const auto t = rest.joinIntoString (" ").replace (" \\,", ",").replace ("\\,", ","); e.instrument = t.startsWith ("instrument"); e.group = t.fromFirstOccurrenceOf (" ", false, false).upToFirstOccurrenceOf (" - ", false, false).trim(); e.about = t.fromFirstOccurrenceOf (" - ", false, false).trim(); break; } if (e.group.isNotEmpty()) v.push_back (std::move (e)); }
        std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.group == b.group ? a.name < b.name : a.group < b.group; }); return v;
    }(); return all;
}
PatchLanguage pdLanguage()
{
    PatchLanguage l; l.key = "pd"; l.name = "Pure Data"; l.extension = "pd"; l.program = "Pd"; l.site = "puredata.info"; l.make = [] (const String& t, const File& h, double r) { return std::make_shared<PdCore> (t, h, r); }; l.makePattern = [] (const String& t, double r) { return std::make_shared<PdCore> (t, File(), r, true); }; l.examples = pdExamples; l.gather = [] (const String& t, const File& f) { return gather (t, f); }; l.blocks = [] { return blockFiles (".pd-block", pdExamples(), {}); }; l.holds = [] (const String& t) { return t.contains ("notein"); }; l.isInstrument = [] (const String& t) { for (auto& s : statements (patchFiles (t)[0].text)) if (s[1] == "obj" && s[4] == "adc~") return false; return true; };
    l.empty = "#N canvas 200 200 560 360 12;\n#X text 20 16 A note comes in at the top. Its pitch plays the oscillator and its loudness opens the envelope.;\n#X obj 20 60 notein;\n#X obj 20 100 mtof;\n#X obj 20 140 osc~;\n#X obj 140 140 tl-env~ 5 200 0.7 300;\n#X obj 20 190 *~;\n#X obj 20 230 *~ 0.4;\n#X obj 20 270 dac~;\n#X connect 1 0 2 0;\n#X connect 1 1 4 0;\n#X connect 2 0 3 0;\n#X connect 3 0 5 0;\n#X connect 4 0 5 1;\n#X connect 5 0 6 0;\n#X connect 6 0 7 0;\n#X connect 6 0 7 1;\n"; l.blankBlock = l.empty; l.blankEffect = "#N canvas 200 200 560 320 12;\n#X text 20 16 Sound comes in at the top and leaves at the bottom. Put something between.;\n#X obj 20 60 adc~;\n#X obj 20 180 dac~;\n#X connect 1 0 2 0;\n#X connect 1 1 2 1;\n"; return l;
}
} // namespace tl
