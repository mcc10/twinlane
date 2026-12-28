#include "Bay.h"
#include "Packet.h"
#include "ScServer.h"
#include "BinaryData.h"
namespace tl
{
using juce::String; using juce::File; using juce::StringArray;
// ---------------------------------------------------------------- the modules
float BayKnob::value (float k) const
{
    k = juce::jlimit (0.0f, 1.0f, k); float v = lo; switch (warp) { case exp: v = lo * std::pow (hi / lo, k); break; case amp: v = lo + (hi - lo) * k * k; break; case bent: v = lo + (hi - lo) * (1 - std::exp (curve * k)) / (1 - std::exp (curve)); break; default: v = lo + (hi - lo) * k; } return step > 0 ? std::round (v / step) * step : v;
}
float BayKnob::knob (float v) const
{
    v = juce::jlimit (std::min (lo, hi), std::max (lo, hi), v); const float t = (v - lo) / (hi - lo); switch (warp) { case exp: return std::log (v / lo) / std::log (hi / lo); case amp: return std::sqrt (std::max (0.0f, t)); case bent: return std::log (1 - t * (1 - std::exp (curve))) / curve; default: return t; }
}
static juce::MemoryBlock part (const String& name) // out of patchbay.zip
{
    static const auto all = [] { std::map<String, juce::MemoryBlock> m; int n = 0; if (const char* d = BinaryData::getNamedResource ("patchbay_zip", n)) { juce::MemoryInputStream in (d, (size_t) n, false); juce::ZipFile z (in); for (int i = 0; i < z.getNumEntries(); ++i) if (std::unique_ptr<juce::InputStream> s { z.createStreamForEntry (i) }) s->readIntoMemoryBlock (m[z.getEntry (i)->filename.fromLastOccurrenceOf ("/", false, false)]); } return m; }(); const auto i = all.find (name); if (name == "*") { String names; for (auto& [k, v] : all) names << k << "\n"; return { names.toRawUTF8(), names.getNumBytesAsUTF8() }; } return i == all.end() ? juce::MemoryBlock() : i->second;
}
const std::vector<BayModule>& bayModules()
{
    static const auto all = []
    {
        std::vector<BayModule> v; const auto j = juce::JSON::parse (part ("modules.json").toString()); if (auto* a = j.getArray()) for (auto& m : *a)
        {
            BayModule x; x.name = m["name"].toString(); x.title = m["title"].toString(); x.hue = (float) (double) m["hue"]; for (int i = 0; i < m["ins"].size(); ++i) x.ins.add (m["ins"][i].toString()); for (int i = 0; i < m["outs"].size(); ++i) x.outs.add (m["outs"][i].toString());
            for (int i = 0; i < m["knobs"].size(); ++i) { const auto& k = m["knobs"][i]; BayKnob b; b.name = k[0].toString(); b.lo = (float) (double) k[1]; b.hi = (float) (double) k[2]; const auto w = k[3].toString(); b.warp = w == "exp" ? BayKnob::exp : w == "amp" ? BayKnob::amp : w == "lin" ? BayKnob::lin : BayKnob::bent; b.curve = w.getFloatValue(); b.step = (float) (double) k[4]; b.start = (float) (double) k[5]; x.knobs.push_back (b); } v.push_back (std::move (x));
        } return v;
    }(); return all;
}
int bayModule (const String& n) { const auto& v = bayModules(); for (int i = 0; i < (int) v.size(); ++i) if (v[(size_t) i].name == n) return i; return -1; }
static int knobIn (const BayModule& m, const String& n) { for (int i = 0; i < (int) m.knobs.size(); ++i) if (m.knobs[(size_t) i].name == n) return i; return -1; }
static String number (float v) { auto s = String (v, 4); if (s.containsChar ('.')) s = s.trimCharactersAtEnd ("0").trimCharactersAtEnd ("."); return s == "-0" ? "0" : s; }
BayPatch BayPatch::read (const String& t)
{
    BayPatch p; const auto& ms = bayModules(); for (auto& m : ms) { p.knobs.emplace_back(); for (auto& k : m.knobs) p.knobs.back().push_back (k.start); } bool top = true;
    for (auto& raw : StringArray::fromLines (t))
    {
        if (top && raw.trim().startsWithChar ('#')) { p.head << raw.trimEnd() << "\n"; continue; } const auto l = raw.upToFirstOccurrenceOf ("#", false, false).trim(); if (l.isEmpty()) continue; top = false; auto split = [] (const String& s) { return std::pair<String, String> (s.trim().upToFirstOccurrenceOf (".", false, false), s.trim().fromFirstOccurrenceOf (".", false, false)); };
        if (l.containsChar ('>')) { const auto [a, b] = split (l.upToFirstOccurrenceOf (">", false, false)); const auto rest = StringArray::fromTokens (l.fromFirstOccurrenceOf (">", false, false).trim(), " \t", ""); const auto [c, d] = split (rest[0]); BayCable x; x.from = bayModule (a); x.to = bayModule (c); if (x.from >= 0 && x.to >= 0) { x.out = ms[(size_t) x.from].outs.indexOf (b); x.in = ms[(size_t) x.to].ins.indexOf (d); if (rest.size() > 1) x.amount = juce::jlimit (-4.0f, 4.0f, rest[rest.size() - 1].getFloatValue()); if (x.out >= 0 && x.in >= 0) { bool had = false; for (auto& q : p.cables) if (q.same (x)) { q.amount = x.amount; had = true; } if (! had) p.cables.push_back (x); continue; } } p.wrong.add (l); }
        else if (l.containsChar ('=')) { const auto [a, b] = split (l.upToFirstOccurrenceOf ("=", false, false)); const int m = bayModule (a), k = m < 0 ? -1 : knobIn (ms[(size_t) m], b); if (k < 0) { p.wrong.add (l); continue; } const auto& q = ms[(size_t) m].knobs[(size_t) k]; p.knobs[(size_t) m][(size_t) k] = juce::jlimit (q.lo, q.hi, l.fromFirstOccurrenceOf ("=", false, false).getFloatValue()); } else p.wrong.add (l);
    } return p;
}
String BayPatch::write() const
{
    const auto& ms = bayModules(); String s = head; for (auto& c : cables) { s << ms[(size_t) c.from].name << "." << ms[(size_t) c.from].outs[c.out] << " > " << ms[(size_t) c.to].name << "." << ms[(size_t) c.to].ins[c.in]; if (std::abs (c.amount - 1) > 1.0e-5f) s << " " << number (c.amount); s << "\n"; }
    for (size_t m = 0; m < ms.size(); ++m) for (size_t k = 0; k < ms[m].knobs.size(); ++k) if (std::abs (knobs[m][k] - ms[m].knobs[k].start) > 1.0e-4f) s << ms[m].name << "." << ms[m].knobs[k].name << " = " << number (knobs[m][k]) << "\n"; return s;
}
String bayText (int m, int k, float v)
{
    const auto& q = bayModules()[(size_t) m].knobs[(size_t) k]; const auto key = bayModules()[(size_t) m].name + "." + q.name; static const char* const scales[] = { "chrom", "major", "minor", "harm min", "dorian", "mixolyd", "min pent", "blues" }; static const char* const notes[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    if (key == "quant.scale") return scales[juce::jlimit (0, 7, juce::roundToInt (v))]; if (key == "quant.root") return notes[juce::jlimit (0, 11, juce::roundToInt (v))]; if (key == "gtr.test") return v > 0.5f ? "on" : "off"; const float a = std::abs (v); if (q.step >= 1) return String (juce::roundToInt (v)); return a >= 1000 ? String (v / 1000, 1) + "k" : a >= 20 ? String (juce::roundToInt (v)) : a >= 1 ? String (v, 1) : String (v, a < 0.1f && a > 0 ? 3 : 2);
}

// ---------------------------------------------------------------- playing it
// The knobs that songs can automate: a patch has near a hundred, and a plug-in here shows 32.
static const char* const outside[] = { "out.blend", "out.beef", "vcf1.cutoff", "vcf1.res", "vcf1.cv", "vcf2.cutoff", "vcf2.res", "amp.drive", "fold.amount", "uni.detune", "track.glide", "env1.a", "env1.d", "env1.s", "env1.r", "env2.a", "env2.d", "env2.s", "lfo1.rate", "lfo2.rate", "vco1.fm", "vco2.fine", "ens.mix", "delay.mix", "delay.time", "delay.fb", "reverb.mix", "reverb.size", "track.sens", "gtr.gain", "out.synth", "out.master" };
struct Bay : BayCore
{
    std::unique_ptr<ScServer> server; const double rate; std::atomic<int> synced { 0 }; std::atomic<bool> failed { false }; juce::int64 clock = 1; bool ok = false; BayPatch now; std::vector<int> inBus, outBus; int nextId = 5000; std::map<String, std::vector<int>> index; std::vector<std::pair<int, int>> open; // index: where each control of a def is
    struct Wire { BayCable c; int id = 0; }; std::vector<Wire> wires; std::vector<int> keys; float wheel = 0; std::vector<std::string> openNames;
    static constexpr int kBus = 16, group0 = 100, node0 = 300, wires0 = 200;
    Bay (const String& text, double r) : rate (r)
    {
        const auto& ms = bayModules(); if (ms.empty()) { broken = true; problem = "The modules are missing from this program"; return; } now = BayPatch::read (text); tellWrong();
        for (auto* o : outside) { const String s (o); const int m = bayModule (s.upToFirstOccurrenceOf (".", false, false)), k = m < 0 ? -1 : knobIn (ms[(size_t) m], s.fromFirstOccurrenceOf (".", false, false)); if (k < 0) continue; const auto& q = ms[(size_t) m].knobs[(size_t) k]; PatchKnob p; p.id = s; auto title = ms[(size_t) m].title.toLowerCase(); p.name = title.substring (0, 1).toUpperCase() + title.substring (1) + " " + q.name; if (ms[(size_t) m].name == "out") p.name = q.name.substring (0, 1).toUpperCase() + q.name.substring (1); p.lo = q.lo; p.hi = q.hi; p.log = q.warp == BayKnob::exp; p.start = now.knobs[(size_t) m][(size_t) k]; knobs.push_back (p); open.push_back ({ m, k }); openNames.push_back (("knob_" + q.name).toStdString()); } keys.reserve (32);
        server = ScServer::create (r, 2, 2, [this] (const char* p, int n) { reply (p, n); }, {}, true); if (! server) { broken = true; problem = "The sound server could not be started"; return; }
        int bus = kBus; for (auto& m : ms) { inBus.push_back (bus); bus += m.ins.size(); outBus.push_back (bus); bus += m.outs.size(); } for (auto& m : ms) sendDef ("gs_" + m.name + ".scsyndef"); sendDef ("gs_cable.scsyndef"); send ("/notify", { 1 }); /* so that it says what it hears */ settle (1);
        for (int i = 0; i < (int) ms.size(); ++i)
        {
            const auto& m = ms[(size_t) i]; send ("/g_new", { group0 + i, 1, 0 }); send ("/g_new", { wires0 + i, 0, group0 + i }); juce::MemoryOutputStream o; put (o, "/s_new"); String tags (",siii"); juce::MemoryOutputStream a; auto str = [&a] (const String& s) { put (a, s.toRawUTF8()); }; auto add = [&] (const String& n, float v) { tags << "sf"; str (n); a.writeFloatBigEndian (v); }; str ("gs_" + m.name); for (int x : { node0 + i, 1, group0 + i }) a.writeIntBigEndian (x);
            if (! m.ins.isEmpty()) add ("inBus", (float) inBus[(size_t) i]); if (! m.outs.isEmpty()) add ("outBus", (float) outBus[(size_t) i]); for (size_t k = 0; k < m.knobs.size(); ++k) add ("knob_" + m.knobs[k].name, now.knobs[(size_t) i][k]); for (int k = 0; k < m.ins.size(); ++k) add ("plug_" + m.ins[k], plugged (now, i, k)); put (o, tags.toRawUTF8()); o << a; send (o);
        }
        for (auto& c : now.cables) wire (c); settle (2); if (failed) { broken = true; problem = "A module could not be started"; return; } ok = true;
    }
    static void put (juce::MemoryOutputStream& m, const char* s) { const int n = (int) std::strlen (s); m.write (s, (size_t) n); for (int i = 0; i < 4 - n % 4; ++i) m.writeByte (0); }
    void send (juce::MemoryOutputStream& m) { server->send ((const char*) m.getData(), (int) m.getDataSize()); } void send (const char* a, std::initializer_list<int> v) { juce::MemoryOutputStream m; put (m, a); String t (","); for (size_t i = 0; i < v.size(); ++i) t << "i"; put (m, t.toRawUTF8()); for (int x : v) m.writeIntBigEndian (x); send (m); }
    void setNamed (int node, const String& n, float v) { juce::MemoryOutputStream m; put (m, "/n_set"); put (m, ",isf"); m.writeIntBigEndian (node); put (m, n.toRawUTF8()); m.writeFloatBigEndian (v); send (m); }
    void sendDef (const String& n) { const auto d = part (n); if (d.getSize() < 12) { failed = true; return; } juce::MemoryOutputStream m; put (m, "/d_recv"); put (m, ",b"); m.writeIntBigEndian ((int) d.getSize()); m.write (d.getData(), d.getSize()); while (m.getDataSize() % 4) m.writeByte (0); send (m); }
    void settle (int n) { synced = 0; send ("/sync", { n }); for (int t = 0; t < 4000 && synced == 0; ++t) { step (nullptr, nullptr); if (synced == 0) juce::Thread::sleep (1); } } // before it plays: the server works through what it was sent
    void step (const float* const* in, float* const* out) { server->run (in, out, clock, rate); clock += (juce::int64) (ScServer::kBlock / rate * 4294967296.0); }
    static float plugged (const BayPatch& p, int m, int in) { for (auto& c : p.cables) if (c.to == m && c.in == in) return 1; return 0; }
    void wire (const BayCable& c) { const int id = nextId++; juce::MemoryOutputStream m; put (m, "/s_new"); put (m, ",siiisisisf"); put (m, "gs_cable"); for (int x : { id, 1, wires0 + c.to }) m.writeIntBigEndian (x); put (m, "src"); m.writeIntBigEndian (outBus[(size_t) c.from] + c.out); put (m, "dst"); m.writeIntBigEndian (inBus[(size_t) c.to] + c.in); put (m, "amt"); m.writeFloatBigEndian (c.amount); send (m); wires.push_back ({ c, id }); }
    void tellWrong() { problem = now.wrong.isEmpty() ? String() : "Not understood: " + now.wrong[0] + (now.wrong.size() > 1 ? "  (and " + String (now.wrong.size() - 1) + " more)" : String()); }
    void reply (const char* p, int n)
    {
        if (n >= 16 && std::memcmp (p, "/synced", 8) == 0) { synced = 1; return; } if (n >= 8 && std::memcmp (p, "/fail", 6) == 0) { failed = true; return; } auto f = [&] (int from, int i) { juce::uint32 u; if (from + i * 4 + 4 > n) return 0.0f; std::memcpy (&u, p + from + i * 4, 4); u = juce::ByteOrder::swapIfLittleEndian (u); float v; std::memcpy (&v, &u, 4); return std::isfinite (v) ? v : 0.0f; };
        if (n > 40 && std::memcmp (p, "/gs_trk", 8) == 0) { const int at = 8 + 12 + 8; heard.note = f (at, 0); heard.gate = f (at, 1); heard.sure = f (at, 2); heard.level = f (at, 3); heard.keys = f (at, 4); } else if (n > 28 && std::memcmp (p, "/gs_out", 8) == 0) { const int at = 8 + 8 + 8; heard.out = f (at, 0); heard.in = f (at, 1); } // address, then the kinds (",iifffff" fills 12 bytes, ",iiff" 8), then the node and a number
    }
    int knobOf (int m, int k) const override { for (size_t i = 0; i < open.size(); ++i) if (open[i] == std::pair<int, int> (m, k)) return (int) i; return -1; }
    bool take (const String& text) override // only what is different changes, so a cable can be moved while it plays
    {
        if (! ok) return false; const auto p = BayPatch::read (text); for (size_t i = wires.size(); i-- > 0;) { bool stays = false; for (auto& c : p.cables) if (c.same (wires[i].c)) { stays = true; if (c.amount != wires[i].c.amount) { wires[i].c.amount = c.amount; setNamed (wires[i].id, "amt", c.amount); } } if (! stays) { setNamed (wires[i].id, "gate", 0); wires.erase (wires.begin() + (std::ptrdiff_t) i); } }
        for (auto& c : p.cables) if (std::none_of (wires.begin(), wires.end(), [&] (auto& w) { return w.c.same (c); })) wire (c); const auto& ms = bayModules(); for (int m = 0; m < (int) ms.size(); ++m) { for (int k = 0; k < ms[(size_t) m].ins.size(); ++k) if (const float x = plugged (p, m, k); x != plugged (now, m, k)) setNamed (node0 + m, "plug_" + ms[(size_t) m].ins[k], x); for (int k = 0; k < (int) ms[(size_t) m].knobs.size(); ++k) if (const float x = p.knobs[(size_t) m][(size_t) k]; x != now.knobs[(size_t) m][(size_t) k] && knobOf (m, k) < 0) setNamed (node0 + m, "knob_" + ms[(size_t) m].knobs[(size_t) k].name, x); }
        now = p; for (size_t i = 0; i < open.size(); ++i) knobs[i].start = p.knobs[(size_t) open[i].first][(size_t) open[i].second]; tellWrong(); return true;
    }
    void direct (Packet& p) { p.done(); server->perform (0, p.d, p.n); } // audio thread
    void run (float* l, float* r, int n) override
    {
        constexpr int b = ScServer::kBlock; if (! ok) { std::fill_n (l, n, 0.0f); std::fill_n (r, n, 0.0f); return; } for (int i = 0; i + b <= n; i += b) { float a[2][b], o[2][b]; std::copy_n (l + i, b, a[0]); std::copy_n (r + i, b, a[1]); const float* in[2] = { a[0], a[1] }; float* out[2] = { o[0], o[1] }; step (in, out); std::copy_n (o[0], b, l + i); std::copy_n (o[1], b, r + i); }
    }
    int track() const { static const int t = bayModule ("track"); return node0 + t; }
    void midi (int s, int a, int b) override // one note at a time, the last one pressed, as on an old synth
    {
        if (! ok) return; const int k = s & 0xf0; auto play = [&] (int note, int vel) { Packet p ("/n_set"); p.i (track()).s ("key").f ((float) note + wheel).s ("kvel").f ((float) vel / 127.0f).s ("kgate").f (1).s ("khit").f (1); direct (p); }; auto off = [&] { Packet p ("/n_set"); p.i (track()).s ("kgate").f (0); direct (p); };
        if (k == 0x90 && b > 0) { keys.erase (std::remove (keys.begin(), keys.end(), a), keys.end()); if (keys.size() < 16) keys.push_back (a); last = b; play (a, b); } else if (k == 0x80 || k == 0x90) { const bool was = ! keys.empty() && keys.back() == a; keys.erase (std::remove (keys.begin(), keys.end(), a), keys.end()); if (keys.empty()) off(); else if (was) play (keys.back(), last); }
        else if (k == 0xe0) { wheel = (float) (a + b * 128 - 8192) / 8192.0f * 2; if (! keys.empty()) { Packet p ("/n_set"); p.i (track()).s ("key").f ((float) keys.back() + wheel); direct (p); } } else if (k == 0xb0 && (a == 123 || a == 120)) { keys.clear(); off(); }
    }
    int last = 100; void set (int i, float v) override { if (! ok || i >= (int) open.size()) return; const int m = open[(size_t) i].first; Packet p ("/n_set"); p.i (node0 + m).s (openNames[(size_t) i].c_str()).f (v); direct (p); } void time (double, double, bool) override {}
};
static const std::vector<PatchExample>& bayExamples()
{
    static const auto all = [] { std::vector<PatchExample> v; for (auto& n : StringArray::fromLines (part ("*").toString())) if (n.endsWith (".txt")) { const auto t = part (n).toString().replace ("\r", ""); PatchExample e; e.name = n.dropLastCharacters (4).fromFirstOccurrenceOf (" ", false, false); e.group = t.fromFirstOccurrenceOf ("# group:", false, false).upToFirstOccurrenceOf ("\n", false, false).trim(); e.text = t.fromFirstOccurrenceOf ("\n", false, false); const auto first = e.text.trimStart(); e.about = first.startsWithChar ('#') ? first.substring (1).upToFirstOccurrenceOf ("\n", false, false).trim() : e.group == "Your patches" ? String ("from the patchbay guitar synth, with Beef on the end. Beef at 0 is the original") : String ("a guitar synth patch"); for (const bool i : { true, false }) { e.instrument = i; v.push_back (e); } } std::stable_sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.group < b.group; }); return v; }(); return all;
}
PatchLanguage bayLanguage()
{
    PatchLanguage l; l.key = "pb"; l.name = "Patchbay"; l.extension = "patchbay"; l.program = "Patchbay"; l.site = ""; l.make = [] (const String& t, const File&, double r) -> std::shared_ptr<PatchCore> { return std::make_shared<Bay> (t, r); }; l.examples = [] { return bayExamples(); }; l.gather = [] (const String& t, const File&) { return t; }; l.isInstrument = [] (const String&) { return true; }; l.either = true; l.listens = true;
    l.empty = "gtr.out > track.in\ngtr.out > out.clean\ntrack.pitch > vco1.pitch\ntrack.gate > env1.gate\nvco1.saw > vca1.in\nenv1.out > vca1.cv\nvca1.out > out.l\n"; l.change = [] (PatchCore& c, const String& t) { auto* b = dynamic_cast<BayCore*> (&c); return b != nullptr && b->take (t); }; return l;
}
} // namespace tl
