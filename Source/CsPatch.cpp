#include "Patch.h"
#include "Shared.h"
#include "BinaryData.h"
#include <mutex>
#include <regex>
#include "csound.h"
#include "csound_misc.h"
#include "csound_rtmidi.h"
#include "csound_rtaudio.h"

// Csound inside Twinlane. A patch is a whole .csd file, or an orchestra alone (.orc).
//
// Knobs: chn_k "cutoff", 1, 3, 800, 50, 8000 ; Hz    in the orchestra: a channel to read with chnget:k. The numbers are 1 for input, the kind
// (1 whole numbers, 2 even, 3 by octaves), the start, the lowest and the highest. A comment behind it gives the unit. Sliders of a Cabbage
// instrument work too. Notes are MIDI, and start instr 1 unless massign says otherwise. Sound comes in with ins and leaves with outs.
// The song's clock: the channels bpm, beat and playing.
// As a pattern, its MIDI goes to the song's instruments: noteondur, noteondur2, moscil, midion, midiout and so on. The Bang button starts instr bang.
namespace tl
{
using juce::String; using juce::File;
static String section (const String& t, const char* tag) { const String a ("<" + String (tag)), b ("</" + String (tag)); const int i = t.indexOfIgnoreCase (a); if (i < 0) return {}; const int from = t.indexOf (i, ">") + 1, to = t.indexOfIgnoreCase (from, b); return to < 0 ? t.substring (from) : t.substring (from, to); }
static String orchestra (const String& t) { return t.containsIgnoreCase ("<CsInstruments") ? section (t, "CsInstruments") : t; }
static String bare (const String& t) // without comments and strings
{
    String o; bool text = false, line = false, block = false; for (auto p = t.getCharPointer(); ! p.isEmpty(); ++p) { const auto c = *p, d = p[1]; if (line) { if (c == '\n') { line = false; o += c; } continue; } if (block) { if (c == '*' && d == '/') { block = false; ++p; } else if (c == '\n') o += c; continue; } if (text) { if (c == '"' || c == '\n') text = false; continue; } if (c == ';' || (c == '/' && d == '/')) { line = true; continue; } if (c == '/' && d == '*') { block = true; ++p; continue; } if (c == '"') { text = true; continue; } o += c; } return o;
}
static bool uses (const String& code, std::initializer_list<const char*> words) { for (auto& l : juce::StringArray::fromTokens (code, " \t\r\n,()=:", {})) for (auto* w : words) if (l == w) return true; return false; }

// Cabbage: rslider bounds(10, 10, 60, 60), channel("cutoff"), range(50, 8000, 800, 0.5, 1), text("Cutoff")
static std::vector<PatchKnob> cabbageKnobs (const String& t)
{
    std::vector<PatchKnob> v; for (auto& l : juce::StringArray::fromLines (section (t, "Cabbage")))
    {
        const auto kind = l.trim().upToFirstOccurrenceOf (" ", false, false).toLowerCase(); auto arg = [&l] (const char* n) { const int i = l.indexOfIgnoreCase (String (n) + "("); return i < 0 ? String() : l.substring (i + (int) std::strlen (n) + 1).upToFirstOccurrenceOf (")", false, false); }; const bool slide = kind.endsWith ("slider") || kind == "nslider", tick = kind == "checkbox" || kind == "button"; if ((! slide && ! tick) || arg ("channel").isEmpty()) continue;
        PatchKnob k; k.id = arg ("channel").trim().unquoted(); k.name = arg ("text").trim().unquoted(); if (k.name.isEmpty()) k.name = k.id; if (tick) { k.steps = 2; k.start = arg ("value").getFloatValue(); } else { const auto r = juce::StringArray::fromTokens (arg ("range"), ",", {}); if (r.size() > 1) { k.lo = r[0].getFloatValue(); k.hi = r[1].getFloatValue(); } k.start = r.size() > 2 ? r[2].getFloatValue() : k.lo; k.log = r.size() > 3 && r[3].getFloatValue() < 0.8f && k.lo > 0; } if (k.hi != k.lo) v.push_back (k);
    } return v;
}

struct CsCore : PatchCore
{
    CSOUND* cs = nullptr; juce::StringArray log; String part; std::vector<std::string> names; bool ok = false, ended = false; int k = 32; std::vector<juce::uint8> midiIn; double lastBpm = -1, lastBeat = -1; int lastOn = -1; std::vector<float> wait[2];
    static void said (CSOUND* c, int32_t, const char* format, va_list args) { auto* me = static_cast<CsCore*> (csoundGetHostData (c)); if (me == nullptr) return; char b[2048]; vsnprintf (b, sizeof b, format, args); if (me->log.size() > 300) return; me->part += String::fromUTF8 (b); while (me->part.containsChar ('\n')) { const auto l = me->part.upToFirstOccurrenceOf ("\n", false, false).trimEnd(); if (l.isNotEmpty()) me->log.add (l); me->part = me->part.fromFirstOccurrenceOf ("\n", false, false); } }
    static int32_t opened (CSOUND*, void** d, const char*) { *d = nullptr; return 0; } static int32_t closed (CSOUND*, void*) { return 0; }
    static int32_t read (CSOUND* c, void*, unsigned char* b, int32_t n) { auto* me = static_cast<CsCore*> (csoundGetHostData (c)); if (me == nullptr) return 0; const int m = std::min (n, (int) me->midiIn.size()); std::copy_n (me->midiIn.begin(), m, b); me->midiIn.erase (me->midiIn.begin(), me->midiIn.begin() + m); return m; }
    std::vector<std::pair<std::string, SharedLink>> net; void hearNet() { float v; for (auto& x : net) if (x.second.news (v)) csoundSetControlChannel (cs, x.first.c_str(), v); } void tellNet() { for (auto& x : net) { int32_t e = 0; const auto v = (float) csoundGetControlChannel (cs, x.first.c_str(), &e); if (e == 0 && (x.second.any || v != 0)) x.second.tell (v); } }
    std::vector<std::pair<std::string, int>> fires; std::vector<std::string> listens; // the channels that begin with ! and the instruments called on_something
    void tellSignals() { for (auto& [n, id] : fires) { int32_t e = 0; if (const auto v = csoundGetControlChannel (cs, n.c_str(), &e); e == 0 && v != 0) { Signals::all().fire (id, ahead, at, (float) v, this); csoundSetControlChannel (cs, n.c_str(), 0); } } }
    const bool pattern; double sr = 48000; int at = 0; bool bangs = false; juce::uint8 last = 0; int have = 0, first = 0;
    static int32_t write (CSOUND* c, void*, const unsigned char* b, int32_t n) { auto* me = static_cast<CsCore*> (csoundGetHostData (c)); if (me != nullptr) for (int i = 0; i < n; ++i) me->sent (b[i]); return n; }
    void sent (juce::uint8 b) { if (b >= 0xf8) return; if (b & 0x80) { last = b; have = 0; return; } if (have == 0) { first = b; have = 1; if ((last & 0xe0) == 0xc0) have = 0; return; } have = 0; const int k2 = last & 0xf0; if (k2 == 0x90 || k2 == 0x80) give ({ at, first, k2 == 0x90 ? b : 0, (last & 15) == 0 ? 0 : (last & 15) + 1, -1, -1.0 }); }
    void bang (int when) override { if (ok && bangs) csoundEventString (cs, ("i \"bang\" " + String (when / sr, 6) + " 1").toRawUTF8(), 0); }
    CsCore (const String& given, const File& home, double rate, bool asPattern = false) : pattern (asPattern), sr (rate)
    {
        static std::once_flag once; std::call_once (once, [] { csoundInitialize (CSOUNDINIT_NO_SIGNAL_HANDLER | CSOUNDINIT_NO_ATEXIT); }); const auto text = patchFiles (given)[0].text; midiIn.reserve (4096); cs = csoundCreate (this, ""); if (cs == nullptr) { problem = "Csound could not be started"; return; } csoundSetMessageCallback (cs, said); csoundSetHostAudioIO (cs); csoundSetHostMIDIIO (cs); csoundSetExternalMidiInOpenCallback (cs, opened); csoundSetExternalMidiReadCallback (cs, read); csoundSetExternalMidiInCloseCallback (cs, closed); if (pattern) { k = 8; csoundSetExternalMidiOutOpenCallback (cs, opened); csoundSetExternalMidiWriteCallback (cs, write); csoundSetExternalMidiOutCloseCallback (cs, closed); }
        const bool csd = text.containsIgnoreCase ("<CsInstruments"); String code = text; if (csd) { const auto o = section (text, "CsOptions"); if (o.isNotEmpty()) code = code.replace (o, "\n"); } // its options are for a sound card, which is not ours to open
        auto option = [this] (const String& o) { csoundSetOption (cs, o.toRawUTF8()); }; option ("-n"); option ("-d"); option ("-m0"); option ("-M0"); if (pattern) option ("-Q0"); { const auto b = bare (orchestra (text)); for (auto& n : signalNames (code.toStdString(), "\"!")) fires.push_back ({ "!" + n, Signals::all().find (n.c_str()) }); for (auto& l : juce::StringArray::fromLines (b)) if (const auto w = juce::StringArray::fromTokens (l, " \t,", {}); w.size() > 1 && w[0] == "instr") for (int i = 1; i < w.size(); ++i) if (w[i].startsWith ("on_")) { listens.push_back (w[i].toStdString()); ear.names.push_back (Signals::all().find (w[i].substring (3).toRawUTF8())); } if (! listens.empty()) option ("--sample-accurate"); if (! fires.empty()) k = std::min (k, 8); /* so that what it fires is close to its moment */ } option ("--sample-rate=" + String ((int) std::lround (rate))); option ("--ksmps=" + String (k)); option ("--nchnls=2"); option ("--nchnls_i=2"); option ("--0dbfs=1"); if (home.isDirectory()) for (auto* v : { "SSDIR", "SFDIR", "INCDIR", "SADIR" }) option ("--env:" + String (v) + "=" + home.getFullPathName().replaceCharacter ('\\', '/'));
        const auto fail = [this] (const char* what) { broken = true; problem = what; for (int i = 0; i < log.size(); ++i) if (log[i].containsIgnoreCase ("error")) { problem = tidy (log[i]); for (int j = i + 1; j < std::min (log.size(), i + 4); ++j) if (log[j].containsIgnoreCase ("line")) { problem << "   " << log[j].trim(); break; } break; } };
        const int r = csd ? csoundCompileCSD (cs, code.toRawUTF8(), 1, 0) : csoundCompileOrc (cs, code.toRawUTF8(), 0); if (r != 0) { fail ("Csound could not read this"); knobs = cabbageKnobs (text); keep(); return; } if (csoundStart (cs) != 0) { fail ("Csound could not start this"); return; } csoundEventString (cs, "f 0 600000", 0); ok = true; if (pattern) for (auto& l : juce::StringArray::fromLines (bare (orchestra (text)))) if (const auto w = juce::StringArray::fromTokens (l, " \t,", {}); w.size() > 1 && w[0] == "instr" && w.contains ("bang")) bangs = true; for (auto& n : sharedNames (code)) { SharedLink l; l.slot = Shared::all().find (n.c_str() + 1); net.push_back ({ n, l }); } k = (int) csoundGetKsmps (cs);
        if (k < 1 || 64 % k != 0) { broken = true; problem = "ksmps has to be 1, 2, 4, 8, 16, 32 or 64"; ok = false; }
        knobs = cabbageKnobs (text); controlChannelInfo_t* list = nullptr; const int n = csoundListChannels (cs, &list); std::vector<PatchKnob> found; for (int i = 0; i < n; ++i)
        {
            const auto& c = list[i]; if ((c.type & CSOUND_CHANNEL_TYPE_MASK) != CSOUND_CONTROL_CHANNEL || ! (c.type & CSOUND_INPUT_CHANNEL) || c.hints.behav == CSOUND_CONTROL_CHANNEL_NO_HINTS || c.hints.max == c.hints.min) continue; PatchKnob q; q.id = c.name; q.name = q.id.replaceCharacter ('_', ' '); q.lo = (float) c.hints.min; q.hi = (float) c.hints.max; q.start = (float) c.hints.dflt; q.log = c.hints.behav == CSOUND_CONTROL_CHANNEL_EXP && q.lo > 0; if (c.hints.behav == CSOUND_CONTROL_CHANNEL_INT) q.steps = (int) std::lround (q.hi - q.lo) + 1; found.push_back (q);
        }
        if (list != nullptr) csoundDeleteChannelList (cs, list); auto where = [&code] (const PatchKnob& q) { const int i = code.indexOf ("\"" + q.id + "\""); return i < 0 ? 1 << 30 : i; }; std::stable_sort (found.begin(), found.end(), [&] (auto& a, auto& b) { return where (a) < where (b); }); // in the order they are written
        for (auto& q : found) { const auto line = code.substring (where (q)).upToFirstOccurrenceOf ("\n", false, false); if (const auto u = line.fromFirstOccurrenceOf (";", false, false).trim(); u.length() < 9) q.unit = u; if (std::none_of (knobs.begin(), knobs.end(), [&] (auto& z) { return z.id == q.id; })) knobs.push_back (q); } keep();
        for (auto& l : log) if (problem.isEmpty() && (l.containsIgnoreCase ("INIT ERROR") || l.containsIgnoreCase ("PERF ERROR"))) problem = tidy (l);
    }
    static String tidy (const String& s) { return s.trim().replace ("error:  ", "").replace ("error: ", ""); } void keep() { for (auto& q : knobs) names.push_back (q.id.toStdString()); }
    ~CsCore() override { if (cs != nullptr) { csoundSetHostData (cs, nullptr); csoundDestroy (cs); } }
    void run (float* l, float* r, int n) override
    {
        if (! ok) return; if (ended) { std::fill_n (l, n, 0.0f); std::fill_n (r, n, 0.0f); return; } auto* in = csoundGetSpin (cs); const auto* out = csoundGetSpout (cs);
        if (! net.empty()) hearNet(); struct Tell { CsCore& c; ~Tell() { if (! c.net.empty() && ! c.ended) c.tellNet(); } } tell { *this };
        if (! listens.empty()) ear.hear (this, ahead, n, [this] (int w, int when, float v) { csoundEventString (cs, ("i \"" + String (listens[(size_t) w]) + "\" " + String ((when + 0.25) / sr, 9) + " 1 " + String (v)).toRawUTF8(), 0); });
        for (at = 0; at + k <= n; at += k) { for (int i = 0; i < k; ++i) { in[i * 2] = l[at + i]; in[i * 2 + 1] = r[at + i]; } if (csoundPerformKsmps (cs) != 0) { ended = true; std::fill_n (l + at, n - at, 0.0f); std::fill_n (r + at, n - at, 0.0f); return; } for (int i = 0; i < k; ++i) { l[at + i] = (float) out[i * 2]; r[at + i] = (float) out[i * 2 + 1]; } if (! fires.empty()) tellSignals(); }
    }
    String printed() const override // without what Csound says about its own work
    {
        String t; for (auto l : log) { const auto x = l.trim(); bool own = false; for (auto* s : { "SC FFT", "SECTION", "Score finished", "end of score", "overall amps", "overall samples", "end of performance", "0 errors", "new alloc", "T  ", "T ", "B  ", "ftable", "orch now", "Elapsed", "inactive allocs", "WARNING", "graphics", "audio buffered", "sr = ", "kr = ", "0dBFS", "ksmps", "rtaudio", "rtmidi", "UnifiedCSD", "Loading", "Csound", "--Csound", "[commit", "libsndfile", "PMIX", "new ", "Removing", "SortFun", "midi channel", "Starting", "closing", "writing", "number of samples" }) own |= x.startsWith (s); if (! own && x.isNotEmpty()) t << l.trimEnd() << "\n"; } return (t + part).trimEnd();
    }
    void midi (int s, int a, int b) override { if (midiIn.size() > 4000) return; midiIn.push_back ((juce::uint8) s); midiIn.push_back ((juce::uint8) a); if ((s & 0xf0) != 0xc0 && (s & 0xf0) != 0xd0) midiIn.push_back ((juce::uint8) b); }
    void set (int i, float v) override { if (ok && i < (int) names.size()) csoundSetControlChannel (cs, names[(size_t) i].c_str(), v); }
    void time (double bpm, double beat, bool on) override { if (! ok) return; if (bpm != lastBpm) csoundSetControlChannel (cs, "bpm", lastBpm = bpm); if (beat != lastBeat) csoundSetControlChannel (cs, "beat", lastBeat = beat); if ((int) on != lastOn) csoundSetControlChannel (cs, "playing", lastOn = on); }
};

static std::vector<PatchExample> csExamples()
{
    static const std::vector<PatchExample> all = []
    {
        std::vector<PatchExample> v; for (int i = 0; i < BinaryData::namedResourceListSize; ++i) { const String n (BinaryData::originalFilenames[i]); if (! n.endsWith (".csd")) continue; int size = 0; const char* d = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size); PatchExample e; e.text = String::fromUTF8 (d, size); e.name = n.dropLastCharacters (4);
            const auto t = e.text.fromFirstOccurrenceOf ("; tl-info ", false, false).upToFirstOccurrenceOf ("\n", false, false).trim(); e.instrument = t.startsWith ("instrument"); e.group = t.fromFirstOccurrenceOf (" ", false, false).upToFirstOccurrenceOf (" - ", false, false).trim(); e.about = t.fromFirstOccurrenceOf (" - ", false, false).trim(); if (e.group.isNotEmpty()) v.push_back (std::move (e)); }
        std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.group == b.group ? a.name < b.name : a.group < b.group; }); return v;
    }(); return all;
}
PatchLanguage csLanguage()
{
    PatchLanguage l; l.key = "cs"; l.name = "Csound"; l.extension = "csd"; l.program = ""; l.site = "csound.com"; l.make = [] (const String& t, const File& h, double r) { return std::make_shared<CsCore> (t, h, r); }; l.makePattern = [] (const String& t, double r) { return std::make_shared<CsCore> (t, File(), r, true); }; l.examples = csExamples; l.gather = [] (const String& t, const File&) { return t; }; l.isInstrument = [] (const String& t) { return ! uses (bare (orchestra (t)), { "ins", "in", "inch", "inall", "in32" }); };
    l.blocks = [] { return blockFiles (".orc", csExamples(), ";"); }; l.blankBlock = "; my instrument\n; the channel \"beat\" says where the song is, in beats\ninstr clock\n  khalf = int(chnget:k(\"beat\") * 2 + 0.001)\n  if changed2(khalf) == 1 then\n    schedulek(\"pluck\", 0, 0.4, 48 + (khalf % 3) * 7)\n  endif\nendin\n\ninstr pluck\n  asig = pluck(expseg:k(0.4, p3, 0.001), cpsmidinn(p4), cpsmidinn(p4), 0, 1)\n  outs asig, asig\nendin\n\nschedule(\"clock\", 0, -1)\n"; l.holds = [] (const String& t) { return uses (bare (orchestra (t)), { "cpsmidi", "veloc", "ampmidi", "notnum", "midinoteoncps", "midinoteonkey", "cpsmidib" }); };
    l.empty = "<CsoundSynthesizer>\n<CsInstruments>\n\nchn_k \"cutoff\", 1, 3, 2000, 100, 12000 ; Hz\n\ninstr 1 ; a note starts this\n  iamp = veloc(0, 0.4)\n  aenv = linsegr:a(0, 0.01, 1, 0.2, 0.6, 0.2, 0)\n  asig = moogladder(vco2:a(iamp, cpsmidi()), chnget:k(\"cutoff\"), 0.3)\n  outs asig * aenv, asig * aenv\nendin\n\n</CsInstruments>\n</CsoundSynthesizer>\n";
    l.blankEffect = "<CsoundSynthesizer>\n<CsInstruments>\n\nchn_k \"drive\", 1, 2, 2, 1, 20\nchn_k \"cutoff\", 1, 3, 4000, 100, 12000 ; Hz\nchn_k \"mix\", 1, 2, 1, 0, 1\n\ninstr 1 ; always on\n  ainL, ainR ins\n  kdrive = chnget:k(\"drive\")\n  aL = moogladder(tanh(ainL * kdrive), chnget:k(\"cutoff\"), 0.2)\n  aR = moogladder(tanh(ainR * kdrive), chnget:k(\"cutoff\"), 0.2)\n  kmix = chnget:k(\"mix\")\n  outs ainL + (aL - ainL) * kmix, ainR + (aR - ainR) * kmix\nendin\nschedule(1, 0, -1)\n\n</CsInstruments>\n</CsoundSynthesizer>\n"; return l;
}
} // namespace tl
