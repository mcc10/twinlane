#include "ScPatch.h"
#include "UserSynths.h"
#include "Code.h"
#include "Packet.h"
#include "ScServer.h"
#include "BinaryData.h"
namespace tl
{
using juce::String; using juce::File; using juce::StringArray;

// ---------------------------------------------------------------- the compiled ones
ScForge& ScForge::get() { static ScForge f; return f; }
String ScForge::key (const String& t) { const auto s = t.replace ("\r", "").trim(); juce::uint64 a = 1469598103934665603ull, b = 88172645463325252ull; const auto* p = (const juce::uint8*) s.toRawUTF8(); for (size_t i = 0, n = s.getNumBytesAsUTF8(); i < n; ++i) { a = (a ^ p[i]) * 1099511628211ull; b = (b + p[i]) * 6364136223846793005ull + 1442695040888963407ull; b ^= b >> 29; } return String::toHexString ((juce::int64) a) + String::toHexString ((juce::int64) b); }
File ScForge::cache (const String& k) { return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Twinlane").getChildFile ("sc-patches").getChildFile (k + ".scsyndef"); }
const ScForge::Made* ScForge::find (const String& t) const
{
    const auto k = key (t); if (const auto i = made.find (k); i != made.end()) return &i->second; const auto f = cache (k); juce::MemoryBlock m; if (f.existsAsFile() && f.loadFileAsData (m) && m.getSize() > 12) return &(made[k] = { m, {} }); return nullptr;
}
void ScForge::learn (const String& t, const juce::MemoryBlock& d) { if (d.getSize() > 12) made[key (t)] = { d, {} }; }
void ScForge::ask (const String& t)
{
    for (auto& j : jobs) if (j.text == t) return; const auto k = key (t); if (const auto i = made.find (k); i != made.end() && ! i->second.ok()) made.erase (i); jobs.push_back ({ next++, t, cache (k) });
}
bool ScForge::poll (CodeBridge& code, juce::uint32 now)
{
    if (jobs.empty()) return false; if (code.state == CodeBridge::missing) { giveUp ("Changing this needs SuperCollider on this computer. It is free, from supercollider.github.io. The ones that come with Twinlane play without it"); return true; } if (code.state == CodeBridge::failed) { giveUp ("SuperCollider could not be started, so this could not be compiled. The log in the main terminal says more"); return true; }
    if (code.state != CodeBridge::ready) return false; bool lost = false; for (auto& j : jobs) if (j.sent == 0) { j.sent = std::max (1u, now); j.out.getParentDirectory().createDirectory(); j.out.deleteFile(); String t = j.text; if (j.part) if (const auto d = findDefs (t); ! d.empty()) t = d[0].code; code.compilePatch (j.id, t, j.out); } else if (now - j.sent > 20000) { made[key (j.text)] = { {}, "SuperCollider did not answer. Does this code run forever?" }; j.id = -1; lost = true; }
    std::erase_if (jobs, [] (auto& j) { return j.id < 0; }); return lost;
}
void ScForge::giveUp (const String& why) { for (auto& j : jobs) made[key (j.text)] = { {}, why }; jobs.clear(); }
bool ScForge::heard (int id, bool ok, const String& text)
{
    if (id < kFirst) return false; const auto j = std::find_if (jobs.begin(), jobs.end(), [id] (auto& x) { return x.id == id; }); if (j == jobs.end()) return true;
    if (! ok && ! j->part && text.startsWith ("Syntax") && findDefs (j->text).size() > 1) { j->part = true; j->sent = 0; j->id = next++; return true; } // a file of several blocks is not one piece of code. Its first SynthDef is
    juce::MemoryBlock m; if (ok) j->out.loadFileAsData (m); made[key (j->text)] = m.getSize() > 12 ? Made { m, {} } : Made { {}, ok ? String ("It could not be read") : text }; jobs.erase (j); return true;
}

// ---------------------------------------------------------------- what the text says
static String plain (const String& t) // without comments, strings and symbols
{
    String o; auto p = t.getCharPointer(); int deep = 0; while (! p.isEmpty()) { const auto c = *p, d = p[1]; if (c == '/' && d == '/') { while (! p.isEmpty() && *p != '\n') ++p; continue; } if (c == '/' && d == '*') { p += 2; deep = 1; while (! p.isEmpty() && deep > 0) { if (*p == '*' && p[1] == '/') { --deep; p += 2; } else if (*p == '/' && p[1] == '*') { ++deep; p += 2; } else ++p; } continue; }
        if (c == '"' || c == '\'') { ++p; while (! p.isEmpty() && *p != c) { if (*p == '\\' && p[1] != 0) ++p; ++p; } if (! p.isEmpty()) ++p; o << ' '; continue; } if (c == '$') { ++p; if (! p.isEmpty() && *p == '\\') ++p; if (! p.isEmpty()) ++p; continue; } o += String::charToString (c); ++p; } return o;
}
static StringArray firstArgs (const String& code) // of the first function
{
    const auto t = code.fromFirstOccurrenceOf ("{", false, false).trimStart(); String a; if (t.startsWithChar ('|')) a = t.substring (1).upToFirstOccurrenceOf ("|", false, false); else if (t.startsWith ("arg ") || t.startsWith ("arg\n") || t.startsWith ("arg\t")) a = t.substring (4).upToFirstOccurrenceOf (";", false, false); StringArray r; for (auto& x : StringArray::fromTokens (a, ",", "")) r.add (x.trim().upToFirstOccurrenceOf ("=", false, false).upToFirstOccurrenceOf (" ", false, false).trim()); return r;
}
bool scIsInstrument (const String& text)
{
    const auto t = plain (text); for (auto* w : { "In.ar", "SoundIn.ar", "InFeedback.ar" }) for (int i = t.indexOf (w); i >= 0; i = t.indexOf (i + 1, w)) if (i == 0 || ! juce::CharacterFunctions::isLetterOrDigit (t[i - 1])) return false; if (t.contains ("SynthDef")) return true; const auto a = firstArgs (t); return ! (a.size() > 0 && (a[0] == "in" || a[0] == "input"));
}
std::vector<PatchKnob> scKnobs (const String& text, const juce::MemoryBlock& def)
{
    std::vector<PatchKnob> v; LibSynth s; if (! describeDef (def, s)) return v; for (auto& p : s.params) { if (p.name.startsWith ("t_") || StringArray { "in", "inbus", "inBus", "bpm", "beat", "playing", "velocity", "vel", "tl_vel" }.contains (p.name) || p.name.contains ("_slide")) continue; PatchKnob k; k.id = p.name; k.name = p.label; k.unit = p.unit; k.lo = p.lo; k.hi = p.hi; k.start = p.reset; k.log = p.curve == LibParam::exp; if (p.curve == LibParam::steps) k.steps = juce::roundToInt (p.hi - p.lo) + 1; v.push_back (k); }
    knobRanges (text, v); return v;
}
PatchKnob guessKnob (const String& name, float start) { const auto p = guessParam (name, start); PatchKnob k; k.id = p.name; k.name = p.label; k.unit = p.unit; k.lo = p.lo; k.hi = p.hi; k.start = p.reset; k.log = p.curve == LibParam::exp; if (p.curve == LibParam::steps) k.steps = juce::roundToInt (p.hi - p.lo) + 1; return k; }
void knobRanges (const String& text, std::vector<PatchKnob>& v)
{
    std::vector<String> told;
    for (auto line : StringArray::fromLines (text)) // cutoff 50 12000 exp Hz     or     shape: sine, saw, square
    {
        line = line.trim(); if (! line.startsWith ("//")) continue; line = line.trimCharactersAtStart ("/ \t"); const auto name = line.initialSectionNotContaining (" :\t"); const auto k = std::find_if (v.begin(), v.end(), [&] (auto& q) { return q.id == name; }); if (k == v.end()) continue; const auto was = *k; const auto rest = line.substring (name.length()).trimCharactersAtStart (": \t");
        const auto w = StringArray::fromTokens (rest, " \t", ""); auto number = [] (const String& x) { return x.isNotEmpty() && x.containsOnly ("-+.0123456789e") && x.containsAnyOf ("0123456789"); };
        if (w.size() >= 2 && number (w[0]) && number (w[1])) { const float a = w[0].getFloatValue(), b = w[1].getFloatValue(); if (a == b) continue; k->lo = a; k->hi = b; k->log = false; k->steps = 0; k->unit = {}; for (int i = 2; i < w.size(); ++i) if (w[i] == "exp") k->log = a > 0 && b > 0; else if (w[i] == "steps") k->steps = juce::roundToInt (std::abs (b - a)) + 1; else if (w[i] != "lin" && k->unit.isEmpty() && w[i].length() < 9) k->unit = w[i]; }
        else if (rest.containsChar (',') && line.substring (name.length()).trimStart().startsWithChar (':')) { auto c = StringArray::fromTokens (rest, ",", ""); c.trim(); c.removeEmptyStrings(); if (c.size() < 2 || c.size() > 24) continue; k->lo = 0; k->hi = (float) (c.size() - 1); k->steps = c.size(); k->log = false; k->unit = {}; k->choices = c; } if (k->lo != was.lo || k->hi != was.hi || k->log != was.log || k->steps != was.steps || k->unit != was.unit || k->choices != was.choices || rest.isNotEmpty()) told.push_back (name);
    }
    std::stable_sort (v.begin(), v.end(), [&] (auto& a, auto& b) { const auto at = [&] (const PatchKnob& q) { return std::find (told.begin(), told.end(), q.id) - told.begin(); }; return at (a) < at (b); }); // those with a line of their own come first, in that order
}

// ---------------------------------------------------------------- playing it
struct ScCore : PatchCore
{
    std::unique_ptr<ScServer> server; LibSynth def; std::vector<int> at; bool ins, ok = false, failed = false, bend = false; int synced = 0, id = 1000, bpmAt = -1, beatAt = -1, onAt = -1, velAt = -1; double lastBpm = -1, lastBeat = -1; int lastOn = -1; const double rate; juce::int64 clock = 1; float wheel = 0; bool pedal = false;
    struct Voice { int id = 0, key = -1; bool down = false, held = false; }; std::array<Voice, 48> voices; size_t turn = 0; juce::String said;
    static void add (juce::MemoryOutputStream& m, const char* s) { const int n = (int) std::strlen (s); m.write (s, (size_t) n); for (int i = 0; i < 4 - n % 4; ++i) m.writeByte (0); }
    ScCore (const String& text, const juce::MemoryBlock& d, double r) : ins (scIsInstrument (text)), rate (r)
    {
        knobs = scKnobs (text, d); if (! describeDef (d, def)) { broken = true; problem = "This could not be read"; return; } for (auto& k : knobs) for (auto& p : def.params) if (p.name == k.id) at.push_back (p.index); for (auto& p : def.params) { if (p.name == "bpm") bpmAt = p.index; if (p.name == "beat") beatAt = p.index; if (p.name == "playing") onAt = p.index; if (p.name == "tl_vel" || p.name == "velocity" || p.name == "vel") velAt = p.index; if (p.name == "in" || p.name.equalsIgnoreCase ("inbus")) inAt = p.index; }
        server = ScServer::create (r, 2, 2, [this] (const char* p, int n) { if (n >= 16 && std::memcmp (p, "/synced", 8) == 0) synced = 1; else if (n >= 8 && std::memcmp (p, "/fail", 6) == 0) failed = true; }, {}, true); if (! server) { broken = true; problem = "The sound server could not be started"; return; }
        juce::MemoryOutputStream m; add (m, "/d_recv"); add (m, ",b"); m.writeIntBigEndian ((int) d.getSize()); m.write (d.getData(), d.getSize()); while (m.getDataSize() % 4) m.writeByte (0); send (m); if (const auto& c = copier(); needsCopy (text) && c.getSize() > 0) { add (m, "/d_recv"); add (m, ",b"); m.writeIntBigEndian ((int) c.getSize()); m.write (c.getData(), c.getSize()); while (m.getDataSize() % 4) m.writeByte (0); send (m); } add (m, "/sync"); add (m, ",i"); m.writeIntBigEndian (1); send (m); for (int t = 0; t < 4000 && synced == 0; ++t) { step (nullptr, nullptr); if (synced == 0) juce::Thread::sleep (1); }
        name = nameOf (d); add (m, "/g_new"); add (m, ",iii"); for (int x : { 500, 1, 0 }) m.writeIntBigEndian (x); send (m); if (needsCopy (text)) { add (m, "/s_new"); add (m, ",siii"); add (m, "tl_copy"); for (int x : { 501, 0, 0 }) m.writeIntBigEndian (x); send (m); }
        if (! ins) { add (m, "/s_new"); add (m, inAt >= 0 ? ",siiiii" : ",siii"); add (m, name.toRawUTF8()); for (int x : { 502, 1, 500 }) m.writeIntBigEndian (x); if (inAt >= 0) { m.writeIntBigEndian (inAt); m.writeIntBigEndian (2); } send (m); add (m, "/sync"); add (m, ",i"); m.writeIntBigEndian (2); synced = 0; send (m); for (int t = 0; t < 2000 && synced == 0; ++t) { step (nullptr, nullptr); if (synced == 0) juce::Thread::sleep (1); } }
        else { add (m, "/s_new"); add (m, ",siii"); add (m, name.toRawUTF8()); for (int x : { 503, 1, 500 }) m.writeIntBigEndian (x); send (m); add (m, "/n_free"); add (m, ",i"); m.writeIntBigEndian (503); send (m); add (m, "/sync"); add (m, ",i"); m.writeIntBigEndian (2); synced = 0; send (m); for (int t = 0; t < 2000 && synced == 0; ++t) { step (nullptr, nullptr); if (synced == 0) juce::Thread::sleep (1); } } // tried once, so that a mistake shows here and not at the first note
        if (failed) { broken = true; problem = "This uses a sound generator that Twinlane does not have"; return; } ok = true;
    }
    int inAt = -1; String name; void send (juce::MemoryOutputStream& m) { server->send ((const char*) m.getData(), (int) m.getDataSize()); m.reset(); }
    static String nameOf (const juce::MemoryBlock& d) { const auto* p = (const char*) d.getData(); return String::fromUTF8 (p + 11, (int) (juce::uint8) p[10]); }
    bool needsCopy (const String& t) const { return ! ins && inAt < 0 && t.contains ("SynthDef") && ! t.contains ("SoundIn"); } // it changes what is on its out: so put the sound there first
    static const juce::MemoryBlock& copier() { static const juce::MemoryBlock m = [] { int n = 0; const char* p = BinaryData::getNamedResource ("tl_copy_scsyndef", n); return p != nullptr ? juce::MemoryBlock (p, (size_t) n) : juce::MemoryBlock(); }(); return m; }
    void step (const float* const* in, float* const* out) { server->run (in, out, clock, rate); clock += (juce::int64) (ScServer::kBlock / rate * 4294967296.0); }
    void now (Packet& p) { p.done(); server->perform (0, p.d, p.n); } void group (int idx, float v) { Packet p ("/n_set"); p.i (500).i (idx).f (v); now (p); }
    void run (float* l, float* r, int n) override
    {
        if (! ok) { if (ins) { std::fill_n (l, n, 0.0f); std::fill_n (r, n, 0.0f); } return; } constexpr int b = ScServer::kBlock; for (int i = 0; i + b <= n; i += b) { float a[2][b], o[2][b]; std::copy_n (l + i, b, a[0]); std::copy_n (r + i, b, a[1]); const float* in[2] = { a[0], a[1] }; float* out[2] = { o[0], o[1] }; step (in, out); std::copy_n (o[0], b, l + i); std::copy_n (o[1], b, r + i); }
    }
    float hz (int key) const { return 440 * std::pow (2.0f, ((float) key + wheel - 69) / 12); }
    void let (Voice& v) { v.down = v.held = false; if (def.gate >= 0) { Packet p ("/n_set"); p.i (v.id).i (def.gate).f (0); now (p); } }
    void midi (int s, int a, int b) override
    {
        if (! ok || ! ins) return; const int k = s & 0xf0; if (k == 0x90 && b > 0)
        {
            for (auto& v : voices) if (v.key == a && (v.down || v.held)) let (v); auto& v = voices[turn]; turn = (turn + 1) % voices.size(); if (v.id > 0) { Packet p ("/n_free"); p.i (v.id); now (p); } if (++id > 2000000) id = 1000; v = { id, a, true, false }; const float level = (float) b / 127.0f; Packet p ("/s_new"); p.s (name.toRawUTF8()).i (id).i (0).i (500);
            if (def.out >= 0) p.i (def.out).f (0); if (def.freq >= 0) p.i (def.freq).f (hz (a)); if (def.note >= 0) p.i (def.note).f ((float) a + wheel); if (def.gate >= 0) p.i (def.gate).f (1); if (def.amp >= 0) p.i (def.amp).f (level * level * def.gain); if (velAt >= 0) p.i (velAt).f (level * level); if (bpmAt >= 0) p.i (bpmAt).f ((float) lastBpm); if (beatAt >= 0) p.i (beatAt).f ((float) lastBeat); for (size_t i = 0; i < at.size() && i < now_.size() && i < 48; ++i) p.i (at[i]).f (now_[i]); now (p);
        }
        else if (k == 0x80 || k == 0x90) { for (auto& v : voices) if (v.key == a && v.down) { if (pedal) { v.down = false; v.held = true; } else let (v); } }
        else if (k == 0xe0) { wheel = (float) (a + b * 128 - 8192) / 8192.0f * 2; for (auto& v : voices) if (v.id > 0 && (v.down || v.held)) { if (def.freq >= 0) { Packet p ("/n_set"); p.i (v.id).i (def.freq).f (hz (v.key)); now (p); } else if (def.note >= 0) { Packet p ("/n_set"); p.i (v.id).i (def.note).f ((float) v.key + wheel); now (p); } } }
        else if (k == 0xb0 && a == 64) { pedal = b >= 64; if (! pedal) for (auto& v : voices) if (v.held) let (v); } else if (k == 0xb0 && (a == 123 || a == 120)) { for (auto& v : voices) if (v.id > 0) { if (a == 120) { Packet p ("/n_free"); p.i (v.id); now (p); v = {}; } else if (v.down || v.held) let (v); } }
    }
    std::vector<float> now_ = std::vector<float> (64, 0.0f); void set (int i, float v) override { if (! ok || i >= (int) at.size()) return; now_[(size_t) i] = v; group (at[(size_t) i], v); }
    void time (double bpm, double beat, bool on) override { if (! ok) return; if (bpmAt >= 0 && bpm != lastBpm) group (bpmAt, (float) bpm); if (beatAt >= 0 && beat != lastBeat) group (beatAt, (float) beat); if (onAt >= 0 && (int) on != lastOn) group (onAt, on ? 1.0f : 0.0f); lastBpm = bpm; lastBeat = beat; lastOn = on; }
};
struct ScWaiting : PatchCore { void run (float* l, float* r, int n) override { if (ins) { std::fill_n (l, n, 0.0f); std::fill_n (r, n, 0.0f); } } void midi (int, int, int) override {} void set (int, float) override {} void time (double, double, bool) override {} bool ins = false; };

// ---------------------------------------------------------------- the ones built in: each a text, and what it compiles to
static std::map<String, String> blanks;
static const std::vector<PatchExample>& scExamples()
{
    static const std::vector<PatchExample> all = []
    {
        std::vector<PatchExample> v; int n = 0; const char* d = BinaryData::getNamedResource ("scpatches_zip", n); if (d == nullptr) return v; juce::MemoryInputStream in (d, (size_t) n, false); juce::ZipFile z (in);
        for (int i = 0; i < z.getNumEntries(); ++i)
        {
            const auto file = z.getEntry (i)->filename; if (! file.endsWith (".scd")) continue; auto read = [&] (int k) { juce::MemoryBlock m; if (k >= 0) { std::unique_ptr<juce::InputStream> s (z.createStreamForEntry (k)); s->readIntoMemoryBlock (m); } return m; }; PatchExample e; e.text = read (i).toString().replace ("\r", ""); const auto t = e.text.fromFirstOccurrenceOf ("// tl-info ", false, false).upToFirstOccurrenceOf ("\n", false, false); e.instrument = t.startsWith ("instrument"); e.group = t.fromFirstOccurrenceOf (" ", false, false).upToFirstOccurrenceOf (" - ", false, false).trim(); e.about = t.fromFirstOccurrenceOf (" - ", false, false).trim(); if (file.startsWith ("blank ")) { blanks[file] = e.text; ScForge::get().learn (e.text, read (z.getIndexOfFileName (file.dropLastCharacters (4) + ".scsyndef"))); continue; } e.name = file.fromLastOccurrenceOf ("/", false, false).dropLastCharacters (4); ScForge::get().learn (e.text, read (z.getIndexOfFileName (file.dropLastCharacters (4) + ".scsyndef"))); v.push_back (std::move (e));
        }
        return v;
    }(); return all;
}
static String builtIn (const char* n) { scExamples(); return blanks[n]; }
PatchLanguage scLanguage()
{
    PatchLanguage l; l.key = "sc"; l.name = "SuperCollider"; l.extension = "scd"; l.program = ""; l.site = "supercollider.github.io"; l.examples = [] { return scExamples(); }; l.gather = [] (const String& t, const File&) { return t; }; l.isInstrument = scIsInstrument;
    l.make = [] (const String& t, const File&, double r) -> std::shared_ptr<PatchCore>
    {
        scExamples(); auto& f = ScForge::get(); if (const auto* m = f.find (t); m != nullptr && m->ok()) return std::make_shared<ScCore> (t, m->def, r); else { auto w = std::make_shared<ScWaiting>(); w->ins = scIsInstrument (t); w->broken = true; if (m != nullptr) w->problem = m->error; else { w->waiting = true; w->problem = "Compiling..."; } return w; }
    };
    l.compile = [] (const String& t, bool again) { auto& f = ScForge::get(); if (const auto* m = f.find (t); m == nullptr || (again && ! m->ok())) f.ask (t); }; l.known = [] (const String& t) { return ScForge::get().find (t) != nullptr; };
    l.compiled = [] (const String& t) { const auto* m = ScForge::get().find (t); return m != nullptr ? m->def : juce::MemoryBlock(); }; l.learn = [] (const String& t, const juce::MemoryBlock& m) { if (const auto* k = ScForge::get().find (t); k == nullptr || ! k->ok()) ScForge::get().learn (t, m); };
    l.empty = builtIn ("blank instrument.scd");
    l.blankEffect = builtIn ("blank effect.scd"); return l;
}
} // namespace tl
