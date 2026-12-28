#include "Patch.h"
#include "ScPatch.h"
#include "Shared.h"
#include <regex>
#include "BinaryData.h"
#include <mutex>
#include "chuck.h"
#include "chuck_globals.h"
#undef min // from Windows' own headers
#undef max

// ChucK inside Twinlane. An effect takes the sound from adc and gives it to dac. An instrument has a function that plays one note:
//     fun void note (int key, float velocity, Event off) { ... off => now; ... }
// A pattern plays the song's instruments: see kPattern below.
// It is started for every note, and off comes when the key is let go. Knobs: every global float or int,  800 => global float cutoff;
// with the range in a comment, as in SuperCollider's patches:  // cutoff 50 12000 exp Hz
// The song: TL.beat() and TL.bar() are durations that follow its speed, TL.bpm() its speed, TL.at() where it is in beats, TL.on() whether it plays.
namespace tl
{
using juce::String; using juce::File; using juce::StringArray;
static const char* const kBefore = R"(global float tl_bpm; global float tl_beat; global float tl_frame; global int tl_on; global int tl_q[512]; global int tl_w; global Event tl_ev; global Event tl_bang;
public class TL { fun static dur beat() { return (tl_bpm > 1 ? 60.0 / tl_bpm : 0.5)::second; } fun static dur bar() { return 4 * beat(); } fun static float bpm() { return tl_bpm; } fun static int on() { return tl_on; }
fun static void send(string name, float value) { TLNet.send(name, value); } fun static float get(string name) { return TLNet.get(name, 0); } fun static float get(string name, float otherwise) { return TLNet.get(name, otherwise); }
fun static void fire(string name) { TLNet.fire(name, 1); } fun static void fire(string name, float value) { TLNet.fire(name, value); }
fun static float at() { return tl_beat + ((now / samp) - tl_frame) * (samp / beat()); }
fun static void sync(float every) { if (every <= 0) 1 => every; at() => float here; (Math.floor(here / every + 1.01) * every - here) * beat() => dur wait; if (wait < 1::samp) 1::samp => wait; wait => now; }
fun static Event bang() { return tl_bang; }
fun static void goTo(float place) { while (true) { (place - at()) * beat() => dur left; if (left < 0.5::samp) return; if (left > 12::ms) 6::ms => left; if (left < 1::samp) 1::samp => left; left => now; } }
fun static void note(int key) { TLNet.note(key, 0.8, (beat() / 4) / second, 0, -1); } fun static void note(int key, float vel) { TLNet.note(key, vel, (beat() / 4) / second, 0, -1); }
fun static void note(int key, float vel, dur len) { TLNet.note(key, vel, len / second, 0, -1); } fun static void note(int key, float vel, dur len, int channel) { TLNet.note(key, vel, len / second, channel, -1); } })";
// For patterns. A Part is a line of music with a place in time of its own: it adds up where the next note belongs, in beats, and goes to exactly there, so it
// never drifts, follows a tempo that moves, and any number of them can run side by side, each at a speed of its own. A bang wakes whoever waits for it.
static const char* const kPattern = R"(public class Part
{
    -1 => float at;  1 => float speed;  0.9 => float gate;  0 => float swing;  0 => int channel;  -1 => int inst;
    fun void place() { if (at < 0) TL.at() => at; if (TL.at() - at > 1) Math.ceil(TL.at()) => at; }
    fun void play(int key, float vel, float beats) { place(); if (key >= 0) TLNet.note(key, vel, beats / speed * gate * TL.beat() / second, channel, inst); }
    fun void wait(float beats) { place(); beats / speed +=> at; at => float to; if (swing > 0) { at * speed * 4 => float s; if (Std.fabs(s - Math.round(s)) < 0.001 && (Math.round(s) $ int) % 2 == 1) swing * 0.25 / speed +=> to; } TL.goTo(to); }
    fun void step(int key, float vel, float beats) { play(key, vel, beats); wait(beats); }
    fun void rest(float beats) { wait(beats); }
    fun void chord(int keys[], float vel, float beats) { for (0 => int i; i < keys.size(); i++) play(keys[i], vel, beats); }
    fun void ratchet(int key, float vel, float beats, int hits) { for (0 => int i; i < hits; i++) step(key, vel * (1 - 0.5 * i / hits), beats / hits); }
    fun void join(float every) { place(); Math.ceil(TL.at() / every - 0.000001) * every => at; TL.goTo(at); }
    fun void bang() { TL.bang() => now; TL.at() => at; }
})";
static const char* const kStrike = "global int tl_bo; global Event tl_b; global Event tl_bang; while (true) { tl_b => now; if (tl_bo > 0) tl_bo::samp => now; tl_bang.broadcast(); }"; // tl_frame: when tl_beat was true
static const char* const kNames = "global int tl_q[512]; global int tl_w; global Event tl_ev; "; // in front of the first line, so that the lines keep their numbers
static const char* const kAfter = R"(
Event @ tl_offs[128]; int tl_r; 1 => int tl_go; while (tl_go) { while (tl_r != tl_w) { tl_q[tl_r % 512] => int m; tl_r + 1 => tl_r; m / 256 => int k; m % 256 => int v; if (tl_offs[k] != null) { tl_offs[k].broadcast(); null @=> tl_offs[k]; } if (v > 0) { new Event @=> tl_offs[k]; spork ~ note(k, v / 127.0, tl_offs[k]); } } tl_ev => now; })";
static bool plays (const String& t) { int i = 0; while ((i = t.indexOf (i, "note")) >= 0) { const auto before = t.substring (0, i).trimEnd(), after = t.substring (i + 4).trimStart(); if (after.startsWithChar ('(') && before.endsWith ("void") && before.dropLastCharacters (4).trimEnd().endsWithIgnoreCase ("fun")) return true; if (after.startsWithChar ('(') && before.endsWith ("void") && before.dropLastCharacters (4).trimEnd().endsWithIgnoreCase ("function")) return true; i += 4; } return false; }
static String noComments (const String& t) { String o; auto p = t.getCharPointer(); while (! p.isEmpty()) { if (*p == '/' && p[1] == '/') { while (! p.isEmpty() && *p != '\n') ++p; continue; } if (*p == '/' && p[1] == '*') { p += 2; while (! p.isEmpty() && ! (*p == '*' && p[1] == '/')) { if (*p == '\n') o << '\n'; ++p; } if (! p.isEmpty()) p += 2; continue; } if (*p == '"') { ++p; while (! p.isEmpty() && *p != '"') { if (*p == '\\' && p[1] != 0) ++p; ++p; } if (! p.isEmpty()) ++p; o << "\"\""; continue; } o += String::charToString (*p); ++p; } return o; }

CK_DLL_SFUN (net_send) { const std::string n = GET_NEXT_STRING_SAFE (ARGS); const auto v = (float) GET_NEXT_FLOAT (ARGS); auto& s = Shared::all(); s.set (s.find (n.c_str()), v); juce::ignoreUnused (TYPE, RETURN, VM, SHRED, API); }
CK_DLL_SFUN (net_get) { const std::string n = GET_NEXT_STRING_SAFE (ARGS); const auto v = (float) GET_NEXT_FLOAT (ARGS); auto& s = Shared::all(); RETURN->v_float = s.get (s.find (n.c_str()), v); juce::ignoreUnused (TYPE, VM, SHRED, API); }
CK_DLL_SFUN (net_note); CK_DLL_SFUN (net_fire);
// TL.on ("hit") is an event of its own for every name, and TL.value ("hit") what came with it. This is what stands behind one: it wakes them on the right sample.
static String signalGlobals (const String& n) { return "global Event tl_s_" + n + "; global float tl_v_" + n + "; "; }
static String signalShred (const String& n) { return signalGlobals (n) + String ("global Event tl_b_@; global int tl_o_@[64]; global float tl_f_@[64]; global int tl_w_@; int r; while (true) { tl_b_@ => now; now => time base; while (r != tl_w_@) { base + tl_o_@[r % 64]::samp => time t; if (t > now) t => now; tl_f_@[r % 64] => tl_v_@; tl_s_@.broadcast(); r + 1 => r; me.yield(); } }").replace ("@", n); }
static t_CKBOOL CK_DLL_CALL net_query (Chuck_DL_Query* QUERY)
{
    QUERY->setname (QUERY, "TLNet"); QUERY->begin_class (QUERY, "TLNet", "Object"); QUERY->add_sfun (QUERY, net_send, "void", "send"); QUERY->add_arg (QUERY, "string", "name"); QUERY->add_arg (QUERY, "float", "value"); QUERY->add_sfun (QUERY, net_get, "float", "get"); QUERY->add_arg (QUERY, "string", "name"); QUERY->add_arg (QUERY, "float", "otherwise"); QUERY->add_sfun (QUERY, net_note, "void", "note"); QUERY->add_arg (QUERY, "int", "key"); QUERY->add_arg (QUERY, "float", "vel"); QUERY->add_arg (QUERY, "float", "seconds"); QUERY->add_arg (QUERY, "int", "channel"); QUERY->add_arg (QUERY, "int", "inst"); QUERY->add_sfun (QUERY, net_fire, "void", "fire"); QUERY->add_arg (QUERY, "string", "name"); QUERY->add_arg (QUERY, "float", "value"); QUERY->end_class (QUERY); return TRUE;
}
struct CkCore : PatchCore
{
    static CkCore*& speaking() { thread_local CkCore* c = nullptr; return c; } // who runs on this thread, because ChucK's own callbacks do not say
    struct Turn { CkCore* was; explicit Turn (CkCore* c) : was (std::exchange (speaking(), c)) {} ~Turn() { speaking() = was; } };
    static void said (const char* t) { if (auto* c = speaking()) { const juce::SpinLock::ScopedTryLockType l (c->words); if (l.isLocked()) c->print (String::fromUTF8 (t)); } }
    static void complained (const char* t) // <<< this >>> comes the same way as mistakes do. Once the code has been read, only what ChucK itself has to say is one
    {
        auto* c = speaking(); if (c == nullptr) return; if (! c->read) { if (c->err.length() < 20000) c->err << String::fromUTF8 (t); return; }
        c->line << String::fromUTF8 (t); while (c->line.containsChar ('\n')) { const auto l = c->line.upToFirstOccurrenceOf ("\n", true, false); c->line = c->line.substring (l.length()); if (l.contains ("[chuck]") || l.contains ("EXCEPTION") || l.contains ("error:")) { if (c->err.length() < 20000) c->err << l; } else { const juce::SpinLock::ScopedTryLockType k (c->words); if (k.isLocked()) c->print (l); } }
    }
    void print (const String& t) { if (out.length() > 20000) out = out.substring (10000).fromFirstOccurrenceOf ("\n", false, false); out << t; } String line; bool read = false;
    std::unique_ptr<ChucK> ck; String out, err; mutable juce::SpinLock words; bool ins, ok = false; struct Name { std::string id; bool whole; }; std::vector<Name> names; int wrote = 0; bool pedal = false; std::array<bool, 128> down {}, held {}; std::vector<SAMPLE> in, o; double lastBpm = -1; int lastOn = -1; float bend = 0; long blocks = 0;
    const bool pattern; CkCore (const String& given, const File& home, double rate, bool block = false, bool asPattern = false) : ins (! asPattern && plays (noComments (given))), pattern (asPattern)
    {
        static std::mutex one; std::lock_guard<std::mutex> l (one); Turn turn (this); auto text = given.replace ("\r", ""); { const std::regex on ("TL\\s*\\.\\s*(on|value)\\s*\\(\\s*\"([A-Za-z0-9_]{1,31})\"\\s*\\)"); const auto t = text.toStdString(); for (std::sregex_iterator i (t.begin(), t.end(), on), e; i != e; ++i) { const auto n = (*i)[2].str(); if (std::find (signals.begin(), signals.end(), n) == signals.end()) { signals.push_back (n); ear.names.push_back (Signals::all().find (n.c_str())); } } if (! signals.empty()) { text = String::fromUTF8 (std::regex_replace (std::regex_replace (t, std::regex ("TL\\s*\\.\\s*on\\s*\\(\\s*\"([A-Za-z0-9_]{1,31})\"\\s*\\)"), "tl_s_$1"), std::regex ("TL\\s*\\.\\s*value\\s*\\(\\s*\"([A-Za-z0-9_]{1,31})\"\\s*\\)"), "tl_v_$1").c_str()); String g; for (auto& n : signals) g << signalGlobals (n); text = g + text; } } counts.resize (signals.size()); ChucK::enableSystemCall = FALSE; ck = std::make_unique<ChucK>(); ck->setChoutCallback (said); ck->setCherrCallback (complained); ck->setStdoutCallback (said); ck->setStderrCallback (complained);
        ck->setParam (CHUCK_PARAM_SAMPLE_RATE, (t_CKINT) std::lround (rate)); ck->setParam (CHUCK_PARAM_INPUT_CHANNELS, (t_CKINT) 2); ck->setParam (CHUCK_PARAM_OUTPUT_CHANNELS, (t_CKINT) 2); ck->setParam (CHUCK_PARAM_VM_HALT, (t_CKINT) 0); ck->setParam (CHUCK_PARAM_TTY_COLOR, (t_CKINT) 0); ck->setParam (CHUCK_PARAM_CHUGIN_ENABLE, (t_CKINT) 0); if (home.isDirectory()) ck->setParam (CHUCK_PARAM_WORKING_DIRECTORY, (home.getFullPathName().replaceCharacter ('\\', '/') + "/").toStdString());
        if (! ck->init() || ! ck->bind (net_query, "TLNet") || ! ck->start() || ! ck->compileCode (kBefore, "", 1, TRUE)) { broken = true; problem = "ChucK could not be started  " + err.trim(); return; } step (64); err = {}; out = {};
        globals()->setGlobalFloat ("tl_bpm", 120); if (pattern && (! ck->compileCode (kPattern, "", 1, TRUE) || ! ck->compileCode (kStrike, "", 1, TRUE))) { broken = true; problem = "ChucK could not be started  " + err.trim(); return; } for (auto& n : signals) if (! ck->compileCode (signalShred (n).toStdString(), "", 1, TRUE)) { broken = true; problem = "ChucK could not listen to " + String (n) + "  " + err.trim(); return; } if (pattern || ! signals.empty()) { step (64); err = {}; } if (! ck->compileCode ((ins ? kNames + text + kAfter : text).toStdString(), "", 1, TRUE)) { broken = true; problem = tidy(); return; } read = true;
        if (block) { ok = true; return; } // its first moment is the one it is started for
        findKnobs (text); step (64); step (64); begun = true; if (! ins && [&] { std::vector<t_CKUINT> ids; ck->vm()->shreduler()->get_all_shred_ids (ids); return ids.empty(); }()) problem = err.isNotEmpty() ? tidy() : String ("This ended at once, so it has no sound. End an effect with:  while (true) 1::second => now;"); else if (err.isNotEmpty()) problem = tidy(); ok = true;
    }
    std::vector<std::string> signals; std::vector<int> counts;
    void hearSignals (int n) { ear.hear (this, ahead, n, [&] (int k, int at, float v) { auto* g = globals(); const auto& s = signals[(size_t) k]; auto& w = counts[(size_t) k]; g->setGlobalIntArrayValue (("tl_o_" + s).c_str(), (t_CKUINT) (w % 64), at); g->setGlobalFloatArrayValue (("tl_f_" + s).c_str(), (t_CKUINT) (w % 64), v); ++w; g->setGlobalInt (("tl_w_" + s).c_str(), w); told[(size_t) k] = true; }); for (size_t k = 0; k < signals.size(); ++k) if (std::exchange (told[k], false)) globals()->broadcastGlobalEvent (("tl_b_" + signals[k]).c_str()); } std::array<bool, 64> told {};
    ~CkCore() override { static std::mutex one; std::lock_guard<std::mutex> l (one); Turn turn (this); ck.reset(); }
    Chuck_Globals_Manager* globals() { return ck->globals(); }
    String tidy() const // <compiled.code>:3:12: error: ...
    {
        String e; for (auto l : StringArray::fromLines (err)) { l = l.trim(); if (l.startsWith ("<compiled.code>:") && l.contains ("syntax error")) { e = "Syntax error, line " + String (l.fromFirstOccurrenceOf (">:", false, false).getIntValue()); break; } if (! l.contains ("error") && ! l.containsIgnoreCase ("exception") && ! l.contains ("loop")) continue; const auto m = l.fromFirstOccurrenceOf ("error:", false, true).trim(); e = m.isNotEmpty() ? m : l; const auto r = l.fromFirstOccurrenceOf (">:", false, false); if (l.contains ("<compiled.code>:") && r.getIntValue() > 0) e << ", line " << r.getIntValue(); else if (l.contains ("on line[")) e << ", line " << l.fromFirstOccurrenceOf ("on line[", false, false).getIntValue(); break; } return e.isNotEmpty() ? e : err.trim().isNotEmpty() ? StringArray::fromLines (err.trim())[0] : String ("ChucK could not read this");
    }
    void findKnobs (const String& text)
    {
        const auto t = noComments (text); int at = 0; while ((at = t.indexOf (at, "global ")) >= 0)
        {
            const auto rest = t.substring (at + 7).trimStart(); const bool f = rest.startsWith ("float "), n = rest.startsWith ("int "); const auto id = rest.fromFirstOccurrenceOf (" ", false, false).trimStart().initialSectionContainingOnly ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_"); const auto next = rest.fromFirstOccurrenceOf (id, false, false).trimStart(); const auto before = t.substring (0, at).trimEnd(); at += 7;
            if ((! f && ! n) || id.isEmpty() || id.startsWith ("tl_") || next.startsWithChar ('[') || std::any_of (knobs.begin(), knobs.end(), [&] (auto& k) { return k.id == id; })) continue; float start = 0; if (before.endsWith ("=>")) { auto v = before.dropLastCharacters (2).trimEnd(); int a = v.length(); while (a > 0 && String ("0123456789.-").containsChar (v[a - 1])) --a; start = v.substring (a).getFloatValue(); } else if (next.startsWithChar ('=')) start = next.substring (1).trimStart().getFloatValue();
            auto k = guessKnob (id, start); if (n) { k.lo = std::floor (k.lo); k.hi = std::max (k.lo + 1, std::ceil (k.hi)); k.steps = juce::roundToInt (k.hi - k.lo) + 1; if (k.steps > 200) k.steps = 0; k.log = false; k.start = start; } knobs.push_back (k); names.push_back ({ id.toStdString(), n });
        }
        std::map<String, bool> whole; for (auto& n : names) whole[String (n.id)] = n.whole; knobRanges (text, knobs); names.clear(); for (auto& k : knobs) names.push_back ({ k.id.toStdString(), whole[k.id] });
    }
    double frames = 0; void step (int n) { frames += n; in.assign ((size_t) n * 2, 0); o.assign ((size_t) n * 2, 0); ck->run (in.data(), o.data(), n); }
    void run (float* l, float* r, int n) override
    {
        if (! ok) { if (ins) { std::fill_n (l, n, 0.0f); std::fill_n (r, n, 0.0f); } return; } Turn turn (this); if ((int) in.size() < n * 2) { in.resize ((size_t) n * 2); o.resize ((size_t) n * 2); } for (int i = 0; i < n; ++i) { in[(size_t) i * 2] = l[i]; in[(size_t) i * 2 + 1] = r[i]; } if (! signals.empty()) hearSignals (n); ck->run (in.data(), o.data(), n); frames += n; if (! begun) { begun = true; for (auto& e : early) put (e.first, e.second); early.clear(); } for (int i = 0; i < n; ++i) { l[i] = (float) o[(size_t) i * 2]; r[i] = (float) o[(size_t) i * 2 + 1]; }
        if (err.isNotEmpty() && problem.isEmpty() && ++blocks % 64 == 0) problem = tidy();
    }
    String printed() const override { const juce::SpinLock::ScopedLockType l (words); return out.trimEnd(); }
    bool begun = false; std::vector<std::pair<int, int>> early; // notes from before the first moment, when there is nothing yet to hear them
    void put (int key, int vel) { if (! begun) { early.push_back ({ key, vel }); return; } auto* g = globals(); g->setGlobalIntArrayValue ("tl_q", (t_CKUINT) (wrote % 512), key * 256 + vel); g->setGlobalInt ("tl_w", ++wrote); g->broadcastGlobalEvent ("tl_ev"); }
    void midi (int s, int a, int b) override
    {
        if (! ok || ! ins || a < 0 || a > 127) return; const int k = s & 0xf0; if (k == 0x90 && b > 0) { down[(size_t) a] = true; held[(size_t) a] = false; put (a, b); } else if (k == 0x80 || k == 0x90) { if (! down[(size_t) a]) return; down[(size_t) a] = false; if (pedal) held[(size_t) a] = true; else put (a, 0); }
        else if (k == 0xb0 && a == 64) { pedal = b >= 64; if (! pedal) for (int i = 0; i < 128; ++i) if (held[(size_t) i]) { held[(size_t) i] = false; put (i, 0); } } else if (k == 0xb0 && (a == 120 || a == 123)) for (int i = 0; i < 128; ++i) if (down[(size_t) i] || held[(size_t) i]) { down[(size_t) i] = held[(size_t) i] = false; put (i, 0); }
    }
    void bang (int at) override { if (! ok || ! pattern) return; globals()->setGlobalInt ("tl_bo", at); globals()->broadcastGlobalEvent ("tl_b"); }
    void played (double now, int key, float vel, float seconds, int lane, int inst) { give ({ (int) (now - frames), key, vel <= 0 ? 0 : std::max (1, juce::roundToInt (std::min (1.0f, vel) * 127)), lane, inst, vel <= 0 ? -1.0 : (double) std::max (0.001f, seconds) }); }
    void set (int i, float v) override { if (! ok || i >= (int) names.size()) return; if (names[(size_t) i].whole) globals()->setGlobalInt (names[(size_t) i].id.c_str(), std::lround (v)); else globals()->setGlobalFloat (names[(size_t) i].id.c_str(), v); }
    void time (double bpm, double beat, bool on) override { if (! ok) return; if (bpm != lastBpm) globals()->setGlobalFloat ("tl_bpm", lastBpm = bpm); { globals()->setGlobalFloat ("tl_beat", beat); globals()->setGlobalFloat ("tl_frame", frames); } if ((int) on != lastOn) globals()->setGlobalInt ("tl_on", lastOn = on); }
};
CK_DLL_SFUN (net_fire) { const std::string n = GET_NEXT_STRING_SAFE (ARGS); const auto v = (float) GET_NEXT_FLOAT (ARGS); if (auto* c = CkCore::speaking()) if (c->ok) Signals::all().fire (Signals::all().find (n.c_str()), c->ahead, std::max (0, (int) (API->vm->now (VM) - c->frames)), v, c); juce::ignoreUnused (TYPE, RETURN, SHRED); }
CK_DLL_SFUN (net_note) { const auto key = (int) GET_NEXT_INT (ARGS); const auto vel = (float) GET_NEXT_FLOAT (ARGS), secs = (float) GET_NEXT_FLOAT (ARGS); const auto lane = (int) GET_NEXT_INT (ARGS), inst = (int) GET_NEXT_INT (ARGS); if (auto* c = CkCore::speaking()) c->played (API->vm->now (VM), key, vel, secs, lane, inst); juce::ignoreUnused (TYPE, RETURN, SHRED); }
static std::vector<PatchExample> ckExamples()
{
    static const std::vector<PatchExample> all = []
    {
        std::vector<PatchExample> v; for (int i = 0; i < BinaryData::namedResourceListSize; ++i) { const String n (BinaryData::originalFilenames[i]); if (! n.endsWith (".ck")) continue; int size = 0; const char* d = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size); PatchExample e; e.text = String::fromUTF8 (d, size).replace ("\r", ""); e.name = n.dropLastCharacters (3);
            const auto t = e.text.fromFirstOccurrenceOf ("// tl-info ", false, false).upToFirstOccurrenceOf ("\n", false, false).trim(); e.instrument = t.startsWith ("instrument"); e.group = t.fromFirstOccurrenceOf (" ", false, false).upToFirstOccurrenceOf (" - ", false, false).trim(); e.about = t.fromFirstOccurrenceOf (" - ", false, false).trim(); if (e.group.isNotEmpty()) v.push_back (std::move (e)); }
        std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.group == b.group ? a.name < b.name : a.group < b.group; }); return v;
    }(); return all;
}
PatchLanguage ckLanguage()
{
    PatchLanguage l; l.key = "ck"; l.name = "ChucK"; l.extension = "ck"; l.program = ""; l.site = "chuck.stanford.edu"; l.make = [] (const String& t, const File& h, double r) { return std::make_shared<CkCore> (t, h, r); }; l.examples = ckExamples; l.gather = [] (const String& t, const File&) { return t; }; l.isInstrument = [] (const String& t) { return plays (noComments (t)); };
    l.makeBlock = [] (const String& t, double r) { return std::make_shared<CkCore> (t, File(), r, true); }; l.makePattern = [] (const String& t, double r) { return std::make_shared<CkCore> (t, File(), r, true, true); }; l.blocks = [] { return blockFiles (".ck", ckExamples(), "//"); }; l.blankBlock = "// my instrument\nSinOsc s => ADSR e => dac;\n0.3 => s.gain;  e.set(5::ms, 100::ms, 0.3, 50::ms);\n\nwhile (true)\n{\n    Std.mtof(48 + Math.random2(0, 2) * 7) => s.freq;\n    e.keyOn();\n    TL.beat() / 4 => now;\n    e.keyOff();\n    TL.sync(0.5);          // wait for the next half beat of the song\n}\n"; l.holds = [] (const String& t) { return plays (noComments (t)); };
    l.empty = "// note() is started for every note you play. off comes when you let go of the key.\n// Every global is a slider. A line like the next one sets its range: name, lowest, highest, exp or lin, unit\n// cutoff 100 12000 exp Hz\n// release 0.01 6 exp s\n\n2500 => global float cutoff;\n0.3 => global float release;\n\nfun void note (int key, float velocity, Event off)\n{\n    SawOsc a => LPF f => ADSR env => dac;\n    SawOsc b => f;\n    Std.mtof(key) => a.freq;\n    Std.mtof(key + 0.08) => b.freq;\n    velocity * 0.25 => a.gain => b.gain;\n    cutoff => f.freq;  2 => f.Q;\n    env.set(10::ms, 200::ms, 0.7, release::second);\n    env.keyOn();\n    off => now;                 // held until here\n    env.keyOff();\n    release::second => now;     // let it die away\n}\n";
    l.blankEffect = "// adc is the sound of the track, dac is where it goes on to.\n// Every global is a slider. A line like the next one sets its range: name, lowest, highest, exp or lin, unit\n// cutoff 100 12000 exp Hz\n// res 0.5 12 exp\n\n1500 => global float cutoff;\n2 => global float res;\n\nadc.left => LPF l => dac.left;\nadc.right => LPF r => dac.right;\n\nwhile (true)                    // look at the sliders a thousand times a second\n{\n    cutoff => l.freq => r.freq;\n    res => l.Q => r.Q;\n    1::ms => now;\n}\n"; return l;
}
} // namespace tl
