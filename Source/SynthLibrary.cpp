#include "SynthLibrary.h"
#include "../SuperCollider/ScServer.h"
#include "Packet.h"
#include <BinaryData.h>

namespace tl
{
using juce::String;
float LibParam::value (float k) const { k = juce::jlimit (0.0f, 1.0f, k); return curve == exp ? lo * std::pow (hi / lo, k) : curve == steps ? std::round (lo + (hi - lo) * k) : lo + (hi - lo) * k; }
float LibParam::knob (float v) const { v = juce::jlimit (std::min (lo, hi), std::max (lo, hi), v); return curve == exp ? std::log (v / lo) / std::log (hi / lo) : (v - lo) / (hi - lo); }
String LibParam::text (float k) const
{
    float v = value (k); if (unit == "note") { v = 440 * std::pow (2.0f, (v - 69) / 12); return v >= 1000 ? String (v / 1000, 2) + " kHz" : String (juce::roundToInt (v)) + " Hz"; } // Sonic Pi gives cutoffs as notes
    if (unit == "Hz") return v >= 1000 ? String (v / 1000, 2) + " kHz" : String (v, v < 20 ? 2 : 0) + " Hz"; if (unit == "s") return v < 1 ? String (v * 1000, v < 0.01f ? 1 : 0) + " ms" : String (v, 2) + " s";
    if (curve == steps) return String (juce::roundToInt (v)); const float size = std::max (std::abs (lo), std::abs (hi)); return String (v, size >= 100 ? 0 : size >= 10 ? 1 : 2) + (unit.isNotEmpty() ? " " + unit : String());
}

juce::String& userSynthFolder() { static juce::String s; return s; }
const std::vector<LibSynth>& synthLibrary() { return synthStore(); }
std::vector<LibSynth>& synthStore()
{
    static auto all = []
    {
        std::vector<LibSynth> v; v.reserve (4096); juce::MemoryInputStream in (BinaryData::library_zip, (size_t) BinaryData::library_zipSize, false); juce::ZipFile zip (in); const int at = zip.getIndexOfFileName ("index.json"); if (at < 0) return v;
        std::unique_ptr<juce::InputStream> s (zip.createStreamForEntry (at)); const auto json = juce::JSON::parse (s->readEntireStreamAsString()); if (! json.isArray()) return v;
        for (auto& j : *json.getArray())
        {
            LibSynth x; x.name = j["name"].toString(); x.label = j["label"].toString(); x.bank = j["bank"].toString(); x.credit = j["credit"].toString(); x.source = j["source"].toString(); x.gain = (float) (double) j["gain"];
            auto role = [&] (const char* k) { return j.hasProperty (k) ? (int) j[k] : -1; }; x.freq = role ("freq"); x.note = role ("note"); x.amp = role ("amp"); x.pan = role ("pan"); x.out = role ("out"); x.gate = role ("gate");
            if (auto* ps = j["params"].getArray()) for (auto& p : *ps) { LibParam q; q.name = p["name"].toString(); q.label = p["label"].toString(); q.unit = p["unit"].toString(); q.lo = (float) (double) p["lo"]; q.hi = (float) (double) p["hi"]; q.reset = (float) (double) p["def"]; q.index = p["i"]; const auto c = p["curve"].toString(); q.curve = c == "exp" ? LibParam::exp : c == "steps" ? LibParam::steps : LibParam::lin; x.params.push_back (q); }
            const int d = zip.getIndexOfFileName (x.name + ".scsyndef"); if (d < 0) continue; std::unique_ptr<juce::InputStream> f (zip.createStreamForEntry (d)); f->readIntoMemoryBlock (x.def); x.server = x.name; v.push_back (std::move (x));
        }
        return v;
    }();
    return all;
}
int librarySynth (const String& name) { const auto& l = synthLibrary(); for (size_t i = 0; i < l.size(); ++i) if (l[i].name == name && ! l[i].hidden) return (int) i; return -1; }
String libraryCode (const String& name)
{
    static const juce::var all = [] { juce::MemoryInputStream in (BinaryData::code_zip, (size_t) BinaryData::code_zipSize, false); juce::ZipFile zip (in); std::unique_ptr<juce::InputStream> s (zip.createStreamForEntry (0)); return s ? juce::JSON::parse (s->readEntireStreamAsString()) : juce::var(); }(); return all[juce::Identifier (name)].toString();
}
const char* const kOwnInstrument =
    "// my instrument\n// The first part is the sound: change it as you like. The second plays it.\n"
    "SynthDef(\\mine, { |out, freq = 220, amp = 0.1, gate = 1, pan = 0, cutoff = 2000|\n"
    "\tvar env = EnvGen.kr(Env.adsr(0.01, 0.2, 0.6, 0.3), gate, doneAction: 2);\n"
    "\tvar sig = Saw.ar(freq * [1, 1.005]).sum;\n"
    "\tsig = RLPF.ar(sig, cutoff, 0.4) * env;\n"
    "\tOut.ar(out, Pan2.ar(sig, pan, amp));\n"
    "}).add;\n\n"
    "Pbind(\\instrument, \\mine, \\scale, Scale.minor, \\octave, 4,\n\t\\degree, Pseq([0, 2, 4, 7, 4, 2], inf),\n\t\\dur, 0.5, \\cutoff, Pwhite(600, 4000), \\amp, 0.2)\n";
String libraryBlock (int k)
{
    const auto& s = synthLibrary()[(size_t) k]; const auto code = libraryCode (s.name); if (code.isEmpty()) return {}; const bool plain = s.name.containsOnly ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_"), low = s.bank.containsIgnoreCase ("bass"), hits = s.bank.containsIgnoreCase ("drum");
    String t; t << "// " << s.label.toLowerCase() << "\n" << (s.credit.isNotEmpty() ? "// by " + s.credit + "\n" : String()) << code << ".add;\n\nPbind(\\instrument, " << (plain ? "\\" + s.name : "'" + s.name + "'") << ",\n\t";
    if (! hits) t << "\\scale, Scale.minor, \\octave, " << (low ? 3 : 5) << ", \\degree, Pseq([0, 2, 4, 7, 4, 2], inf),\n\t"; if (s.note >= 0) t << "\\note, Pfunc({ |e| e.use({ ~midinote.value }) }),\n\t"; return t << "\\dur, " << (hits ? 1 : 0.5) << ", \\amp, " << String (juce::jlimit (0.02, 4.0, std::round (s.gain * 0.4 * 100) / 100), 2) << ")\n";
}
InstPtr makeLibrary (int k)
{
    const auto& s = synthLibrary()[(size_t) k]; auto p = std::make_shared<LibPatch>(); p->name = s.name; p->index = k; for (auto& q : s.params) p->v.push_back (q.knob (q.reset));
    auto i = std::make_shared<Instrument>(); i->name = s.label; i->lib = p; i->oneShot = s.gate < 0; i->gain = 0.8f; return i;
}
bool usesLibrary (const Song& s) { for (auto& i : s.instruments) { if (i && i->lib) return true; if (i && i->rack) for (auto& p : i->rack->pads) if (p.lib) return true; } return false; }

// ---------------------------------------------------------------- playing them
std::shared_ptr<LibraryHost> LibraryHost::create (double rate)
{
    std::shared_ptr<LibraryHost> h (new LibraryHost (rate)); auto* me = h.get(); h->loaded.assign (synthLibrary().size(), 0);
    h->server = ScServer::create (rate, 2, (kTracks + kPadBuses) * 2, [me] (const char* d, int n) { if (n >= 16 && std::memcmp (d, "/synced", 8) == 0) me->synced = (int) juce::ByteOrder::bigEndianInt (d + 12); }, {});
    return h->server ? h : nullptr;
}
LibraryHost::LibraryHost (double r) : rate (r) {}
LibraryHost::~LibraryHost() { server.reset(); }
void LibraryHost::ensure (int k)
{
    if (k >= (int) loaded.size()) loaded.resize (synthLibrary().size(), 0); if (k < 0 || k >= (int) loaded.size() || loaded[(size_t) k]) return; loaded[(size_t) k] = 1; const auto& def = synthLibrary()[(size_t) k].def;
    juce::MemoryOutputStream m; auto str = [&] (const char* s) { const int n = (int) std::strlen (s); m.write (s, (size_t) n); for (int i = 0; i < 4 - n % 4; ++i) m.writeByte (0); };
    str ("/d_recv"); str (",b"); m.writeIntBigEndian ((int) def.getSize()); m.write (def.getData(), def.getSize()); while (m.getDataSize() % 4) m.writeByte (0); server->send ((const char*) m.getData(), (int) m.getDataSize());
    juce::MemoryOutputStream q; m.reset(); str ("/sync"); str (",i"); m.writeIntBigEndian (++asked); server->send ((const char*) m.getData(), (int) m.getDataSize());
}
void LibraryHost::ensure (const Song& s, bool wait) { for (auto& i : s.instruments) { if (i && i->lib) ensure (i->lib->index); if (i && i->rack) for (auto& p : i->rack->pads) if (p.lib) ensure (p.lib->index); } if (wait) waitUntilReady (10000); }
bool LibraryHost::waitUntilReady (int ms) // only while nobody else runs it
{
    for (int t = 0; t < ms && synced < asked; ++t) { for (int k = 0; k < 4; ++k) run (nullptr); juce::Thread::sleep (1); } return synced >= asked;
}
void LibraryHost::on (int offset, int track, int id, int k, float note, float level, float pan, const float* v, int n)
{
    const auto& s = synthLibrary()[(size_t) k]; Packet p ("/s_new"); p.s (s.server.toRawUTF8()).i (id).i (0).i (0);
    if (s.out >= 0) p.i (s.out).f ((float) (track * 2)); if (s.freq >= 0) p.i (s.freq).f (440 * std::pow (2.0f, (note - 69) / 12)); if (s.note >= 0) p.i (s.note).f (note); if (s.gate >= 0) p.i (s.gate).f (1); if (s.pan >= 0) p.i (s.pan).f (pan); if (s.amp >= 0) p.i (s.amp).f (level * s.gain);
    for (int i = 0; i < n && i < (int) s.params.size(); ++i) p.i (s.params[(size_t) i].index).f (v[i]); p.done(); server->perform (offset, p.d, p.n);
}
void LibraryHost::off (int offset, int id) { Packet p ("/n_set"); p.i (id).s ("gate").f (0); p.done(); server->perform (offset, p.d, p.n); }
void LibraryHost::kill (int offset, int id) { Packet p ("/n_free"); p.i (id); p.done(); server->perform (offset, p.d, p.n); }
void LibraryHost::set (int id, int k, int param, float v) { Packet p ("/n_set"); p.i (id).i (synthLibrary()[(size_t) k].params[(size_t) param].index).f (v); p.done(); server->perform (0, p.d, p.n); }
void LibraryHost::run (float* const* out) { server->run (nullptr, out, time, rate); time += (juce::int64) (ScServer::kBlock / rate * 4294967296.0); }
} // namespace tl
