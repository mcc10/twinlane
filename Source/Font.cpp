#include "Font.h"
#include "ProjectIO.h"
#include "Stream.h"
#include <thread>
#include <mutex>

namespace tl
{
using juce::String; using juce::File; using juce::int64; using juce::int16; using juce::uint8; using juce::uint16; using juce::uint32;

int64& fontsInMemory() { static int64 n = 64000000; return n; } // 256 MB
const char* const kFonts = "*.sf2;*.sf3;*.sfz";
bool isFont (const String& path) { return path.endsWithIgnoreCase (".sf2") || path.endsWithIgnoreCase (".sf3") || path.endsWithIgnoreCase (".sfz"); }
String fileNameOf (const String& path) { return path.fromLastOccurrenceOf ("/", false, false).fromLastOccurrenceOf ("\\", false, false); }

namespace
{
constexpr int64 kMostFrames = 400000000; // of one channel: 1.6 GB of memory
struct Loaded { std::shared_ptr<const std::vector<Zone>> zones; FontRef about; String wrong; };
float decibels (double db) { return (float) std::pow (10.0, juce::jlimit (-144.0, 48.0, db) / 20); }
float cutOf (double hz) { return hz >= 19000 ? 1.0f : (float) juce::jlimit (0.0, 1.0, std::log (std::max (20.0, hz) / 20) / std::log (1000.0)); }
// Where a mono sound is: as loud everywhere. A stereo one only loses the side it moves away from.
void place (Zone& z, float gain, float pan, bool stereo)
{
    const float a = (juce::jlimit (-1.0f, 1.0f, pan) + 1) * juce::MathConstants<float>::pi / 4, l = std::cos (a), r = std::sin (a), up = juce::MathConstants<float>::sqrt2;
    z.left = gain * (stereo ? std::min (1.0f, l * up) : l); z.right = gain * (stereo ? std::min (1.0f, r * up) : r);
}
String megabytes (int64 frames) { const double mb = (double) frames * 4 / 1048576; return mb < 10 ? String (mb, 1) + " MB" : String ((int) mb) + " MB"; }
// A loop that ends where its sample does has nothing to read ahead: a few frames from its beginning go after it.
void padLoops (std::vector<Zone>& zones)
{
    std::map<std::tuple<const SampleData*, int, int>, SamplePtr> made; std::vector<SamplePtr> keep;
    for (auto& z : zones)
    {
        if (z.loop == loopOff || z.sample->stream || z.loopEnd + 3 <= z.sample->length()) continue; auto& s = made[{ z.sample.get(), z.loopStart, z.loopEnd }];
        if (! s) { auto d = std::make_shared<SampleData> (*z.sample); const int size = z.loopEnd - z.loopStart; d->audio.setSize (d->audio.getNumChannels(), z.loopEnd + 4, true, true); for (int c = 0; c < d->audio.getNumChannels(); ++c) for (int i = 0; i < 4; ++i) d->audio.setSample (c, z.loopEnd + i, d->audio.getSample (c, z.loopStart + i % size)); s = d; }
        keep.push_back (z.sample); z.sample = s; // the old one stays until all is done, so that no address is used twice
    }
}

// The samples of an instrument. First only their sizes are known, which is enough to make the zones; then they are read, whole or only their beginnings.
struct Samples
{
    struct One { std::shared_ptr<SampleData> data; std::shared_ptr<const Stream> from; int need = 0; bool whole = false; }; std::vector<One> all; int64 inMemory = 0, onDisk = 0;
    SamplePtr add (std::shared_ptr<const Stream> s) { auto d = std::make_shared<SampleData>(); d->rate = s->rate; d->whole = s->frames; all.push_back ({ d, std::move (s) }); return d; }
    String read (const std::vector<Zone>& zones) // empty, or what is wrong
    {
        std::map<const SampleData*, One*> by; for (auto& x : all) by[x.data.get()] = &x; for (auto& z : zones) if (const auto it = by.find (z.sample.get()); it != by.end()) { it->second->need = std::max (it->second->need, z.start); it->second->whole |= z.untilRelease; } // leaving a loop needs all of it at hand
        std::map<const SampleData*, bool> used; for (auto& z : zones) used[z.sample.get()] = true; std::erase_if (all, [&] (auto& x) { return ! used.count (x.data.get()); });
        int64 total = inMemory, channels = 0; for (auto& x : all) { total += (int64) x.from->frames * x.from->channels; channels += x.from->channels; } onDisk = total; const int head = total <= fontsInMemory() ? 0 : (int) juce::jlimit<int64> (16384, 65536, fontsInMemory() / std::max<int64> (1, channels)); // at least a third of a second
        auto size = [head] (const One& x) { const int64 n = (int64) head + x.need; return head == 0 || x.whole || n * 3 / 2 > x.from->frames ? x.from->frames : (int) n; }; for (auto& x : all) inMemory += (int64) size (x) * x.from->channels; if (inMemory > kMostFrames) return "It is too big: even the beginnings of its samples need more than 1.6 GB of memory";
        std::atomic<size_t> next { 0 }; std::atomic<int> bad { 0 }; auto work = [&] { for (size_t k; (k = next++) < all.size();) try { auto& x = all[k]; if (const auto h = x.from->head (size (x))) { x.data->audio = h->audio; x.data->stream = h->stream; x.data->whole = h->whole; x.data->name = h->name; } else { x.data->audio.setSize (1, 2); x.data->audio.clear(); x.data->whole = 0; bad = std::max (1, bad.load()); } } catch (const std::bad_alloc&) { bad = 2; } };
        std::vector<std::thread> hands; for (int i = 0; i < 3 && all.size() > 8; ++i) hands.emplace_back (work); work(); for (auto& t : hands) t.join(); return bad == 2 ? "There is not enough memory for it" : bad == 1 && all.size() == 1 ? "Its sample cannot be read" : "";
    }
    String says (int count) const { return String (count) + (count == 1 ? " sample, " : " samples, ") + (inMemory == onDisk ? megabytes (inMemory) : megabytes (onDisk) + ", played from disk with " + megabytes (inMemory) + " in memory"); }
};

// ---------------------------------------------------------------- SF2
struct Sf2
{
    juce::FileInputStream in; String wrong; int64 smpl = -1, smplSize = 0, sm24 = -1, sm24Size = 0; juce::MemoryBlock phdr, pbag, pgen, pmod, inst, ibag, igen, imod, shdr;
    enum Gen { startAt = 0, endAt = 1, loopStartAt = 2, loopEndAt = 3, startFar = 4, filter = 8, resonance = 9, sweep = 11, endFar = 12, sweepSustain = 29, pan = 17, delay = 33, attack, hold, decay, sustain, release, holdKey, decayKey, instrument = 41, keys = 43, vels = 44, loopStartFar = 45, keynum = 46, velocity = 47, attenuation = 48, loopEndFar = 50, coarse = 51, fine = 52, sampleId = 53, modes = 54, scale = 56, exclusive = 57, rootKey = 58, kGens = 61 };
    struct Mod { int from, to, amount, scale; }; struct Gens { std::vector<Mod> mods; void mod (const Mod& m) { for (auto& x : mods) if (x.from == m.from && x.to == m.to && x.scale == m.scale) { x.amount = m.amount; return; } mods.push_back (m); } std::array<int16, kGens> v {}; std::array<bool, kGens> on {}; void set (int g, int16 x) { v[(size_t) g] = x; on[(size_t) g] = true; } };
    struct Header { String name; int64 start, end, loopStart, loopEnd; double rate; int root, cents, type; };

    explicit Sf2 (const File& f) : in (f)
    {
        if (! in.openedOk()) { wrong = "The file cannot be opened"; return; }
        char id[4]; const auto total = in.getTotalLength(); auto is = [&] (const char* x) { return std::memcmp (id, x, 4) == 0; }; auto read4 = [&] { return in.read (id, 4) == 4; };
        if (! read4() || ! is ("RIFF")) { wrong = "This is not a SoundFont"; return; } in.readInt(); if (! read4() || ! is ("sfbk")) { wrong = "This is not a SoundFont"; return; }
        auto after = [&] (int64 end, int64 size) { if ((size & 1) == 0) return end; in.setPosition (end); return in.readByte() == 0 ? end + 1 : end; }; // a chunk of odd size has a zero after it, but some programs, MuseScore among them, leave it out
        for (int64 at = 12; at + 8 <= total;)
        {
            in.setPosition (at); if (! read4()) break; const auto size = (int64) (uint32) in.readInt(); const int64 body = at + 8, stop = std::min (total, body + size);
            if (is ("LIST") && read4()) for (int64 q = body + 4; q + 8 <= stop;)
            {
                in.setPosition (q); if (! read4()) break; const auto len = (int64) (uint32) in.readInt(); const int64 from = q + 8, most = std::min (len, stop - from);
                if (is ("smpl")) { smpl = from; smplSize = most; } else if (is ("sm24")) { sm24 = from; sm24Size = most; }
                else for (auto [name, to] : std::initializer_list<std::pair<const char*, juce::MemoryBlock*>> { { "phdr", &phdr }, { "pbag", &pbag }, { "pgen", &pgen }, { "pmod", &pmod }, { "inst", &inst }, { "ibag", &ibag }, { "igen", &igen }, { "imod", &imod }, { "shdr", &shdr } }) if (is (name) && most < (1 << 27)) { to->reset(); in.readIntoMemoryBlock (*to, (juce::pointer_sized_int) most); }
                q = after (from + len, len);
            }
            at = after (body + size, size);
        }
        if (smpl < 0 || presets() < 1 || inst.getSize() < 44 || shdr.getSize() < 92) wrong = "This SoundFont is damaged, or has no sounds in it";
    }
    static int u16 (const juce::MemoryBlock& b, size_t at) { return at + 2 <= b.getSize() ? juce::ByteOrder::littleEndianShort (static_cast<const char*> (b.getData()) + at) : 0; }
    static uint32 u32 (const juce::MemoryBlock& b, size_t at) { return at + 4 <= b.getSize() ? juce::ByteOrder::littleEndianInt (static_cast<const char*> (b.getData()) + at) : 0; }
    static String text (const juce::MemoryBlock& b, size_t at) { String s; for (size_t i = 0; i < 20 && at + i < b.getSize(); ++i) { const auto c = (uint8) b[at + i]; if (c == 0) break; if (c >= 32) s << String::charToString ((juce::juce_wchar) c); } return s.trim(); }
    int presets() const { return (int) (phdr.getSize() / 38) - 1; } // the last one only marks the end
    std::vector<FontPreset> list() const
    {
        std::vector<FontPreset> v; for (int i = 0; i < presets(); ++i) { const auto at = (size_t) i * 38; const auto name = text (phdr, at); v.push_back ({ u16 (phdr, at + 22), u16 (phdr, at + 20), name.isEmpty() ? "Preset " + String (i + 1) : name }); }
        std::stable_sort (v.begin(), v.end(), [] (auto& a, auto& b) { return std::pair (a.bank, a.program) < std::pair (b.bank, b.program); }); return v;
    }
    // Hands over each zone of a preset or an instrument, with what the first one says for all of them filled in.
    static void bags (const juce::MemoryBlock& bag, const juce::MemoryBlock& gen, const juce::MemoryBlock& mod, int from, int to, int last, const std::function<void (const Gens&)>& zone)
    {
        Gens all; to = std::min (to, (int) (bag.getSize() / 4) - 1);
        for (int b = from; b < to; ++b)
        {
            auto g = all; const int a = u16 (bag, (size_t) b * 4), z = std::min (u16 (bag, (size_t) b * 4 + 4), (int) (gen.getSize() / 4)); bool ended = false;
            for (int k = a; k < z; ++k) { const int what = u16 (gen, (size_t) k * 4); if (what >= kGens) continue; g.set (what, (int16) u16 (gen, (size_t) k * 4 + 2)); if (what == last) { ended = true; break; } }
            for (int k = u16 (bag, (size_t) b * 4 + 2), y = std::min (u16 (bag, (size_t) b * 4 + 6), (int) (mod.getSize() / 10)); k < y; ++k) if (g.mods.size() < 64) g.mod ({ u16 (mod, (size_t) k * 10), u16 (mod, (size_t) k * 10 + 2), (int16) u16 (mod, (size_t) k * 10 + 4), u16 (mod, (size_t) k * 10 + 6) });
            if (ended) zone (g); else if (b == from) all = g;
        }
    }
    Header header (int i) const
    {
        const auto at = (size_t) i * 46; const auto rate = (double) u32 (shdr, at + 36); const auto root = (int) (uint8) shdr[at + 40];
        return { text (shdr, at), (int64) u32 (shdr, at + 20), (int64) u32 (shdr, at + 24), (int64) u32 (shdr, at + 28), (int64) u32 (shdr, at + 32), rate >= 400 && rate <= 400000 ? rate : 44100.0, root <= 127 ? root : 60, (int) (juce::int8) shdr[at + 41], u16 (shdr, at + 44) };
    }
    SamplePtr sample (const Header& h, Samples& store)
    {
        auto& frames = store.inMemory; auto d = std::make_shared<SampleData>(); d->rate = h.rate; d->name = h.name; const bool packed = (h.type & 0x10) != 0; const auto n = h.end - h.start; if (h.start < 0 || n < 2 || (h.type & 0x8000) != 0) return nullptr;
        if (packed) // SF3: the places count bytes, and each sample is a small Ogg file
        {
            if (h.end > smplSize) return nullptr; juce::MemoryBlock m; in.setPosition (smpl + h.start); in.readIntoMemoryBlock (m, (juce::pointer_sized_int) n); juce::OggVorbisAudioFormat ogg; std::unique_ptr<juce::AudioFormatReader> r (ogg.createReaderFor (new juce::MemoryInputStream (m, false), true));
            if (! r || r->lengthInSamples < 2 || frames + r->lengthInSamples > kMostFrames) return nullptr; d->audio.setSize (1, (int) r->lengthInSamples); r->read (&d->audio, 0, (int) r->lengthInSamples, 0, true, false); frames += r->lengthInSamples; return d;
        }
        if (h.end * 2 > smplSize || n > 0x7ffffff0) return nullptr; auto s = std::make_shared<Stream>(); s->file = in.getFile(); s->at = smpl + h.start * 2; if (sm24 >= 0 && h.end <= sm24Size && sm24Size >= smplSize / 2) s->low = sm24 + h.start; s->frames = (int) n; s->rate = h.rate; return store.add (std::move (s));
    }
    Loaded load (int bank, int program)
    {
        Loaded out; int which = -1; for (int i = 0; i < presets() && which < 0; ++i) if (u16 (phdr, (size_t) i * 38 + 22) == bank && u16 (phdr, (size_t) i * 38 + 20) == program) which = i;
        if (which < 0) { out.wrong = "It has no preset " + String (program) + " in bank " + String (bank); return out; }
        auto zones = std::make_shared<std::vector<Zone>>(); std::map<int, SamplePtr> have; Samples store; int lost = 0; const int samples = (int) (shdr.getSize() / 46) - 1, instruments = (int) (inst.getSize() / 22) - 1;
        bags (pbag, pgen, pmod, u16 (phdr, (size_t) which * 38 + 24), u16 (phdr, (size_t) which * 38 + 62), instrument, [&] (const Gens& p)
        {
            const int k = (uint16) p.v[instrument]; if (k >= instruments) return;
            bags (ibag, igen, imod, u16 (inst, (size_t) k * 22 + 20), u16 (inst, (size_t) k * 22 + 42), sampleId, [&] (const Gens& g)
            {
                const int id = (uint16) g.v[sampleId]; if (id >= samples) return; auto range = [&] (int what, int& lo, int& hi) { lo = 0; hi = 127; for (auto* x : { &p, &g }) if (x->on[(size_t) what]) { const auto v = (uint16) x->v[(size_t) what]; lo = std::max (lo, v & 255); hi = std::min (hi, v >> 8); } return lo <= hi; };
                Zone z; if (! range (keys, z.lo, z.hi) || ! range (vels, z.loVel, z.hiVel)) return; const auto h = header (id);
                if (! have.count (id)) have[id] = sample (h, store); z.sample = have[id]; if (! z.sample) { ++lost; return; }
                auto val = [&] (int what, int def) { return (g.on[(size_t) what] ? (int) g.v[(size_t) what] : def) + (p.on[(size_t) what] ? (int) p.v[(size_t) what] : 0); }; auto own = [&] (int what, int def) { return g.on[(size_t) what] ? (int) g.v[(size_t) what] : def; };
                auto seconds = [&] (int what) { const int x = val (what, -12000); return x <= -11900 ? 0.0f : (float) std::exp2 (std::min (8000, x) / 1200.0); };
                const int root = own (rootKey, -1), key = own (keynum, -1), fixed = own (velocity, -1); z.root = root >= 0 && root <= 127 ? root : h.root; z.perKey = (float) juce::jlimit (0, 1200, val (scale, 100)); z.cents = (float) (val (coarse, 0) * 100 + val (fine, 0) + h.cents);
                if (key >= 0 && key <= 127) { z.cents += (float) (key - z.root) * z.perKey; z.perKey = 0; } float gain = decibels (-0.04 * juce::jlimit (0, 1440, val (attenuation, 0)) - 0.05 * juce::jlimit (0, 960, val (resonance, 0))); /* in tenths of a dB, of which players since the first sound cards take four tenths. A filter that rings is quieter by half of its peak */ if (fixed > 0 && fixed <= 127) { z.velocity = 0; gain *= (float) (fixed * fixed) / 16129.0f; }
                place (z, gain, (float) juce::jlimit (-500, 500, val (pan, 0)) / 500.0f, false); const int cents = val (filter, 13500) + (int) ((float) val (sweep, 0) * (1 - 0.0005f * (float) juce::jlimit (0, 1000, val (sweepSustain, 0)))); /* a filter that moves stands still here, between its peak and where it comes to rest */ z.cut = cents >= 13500 ? 1.0f : cutOf (8.176 * std::exp2 (std::max (1500, cents) / 1200.0));
                z.delay = seconds (delay); z.attack = seconds (attack); z.hold = seconds (hold); z.decay = seconds (decay); z.release = seconds (release); z.sustain = (float) std::pow (10.0, -juce::jlimit (0, 1440, val (sustain, 0)) / 200.0); z.holdPerKey = (float) juce::jlimit (-1200, 1200, val (holdKey, 0)) / 1200; z.decayPerKey = (float) juce::jlimit (-1200, 1200, val (decayKey, 0)) / 1200;
                for (auto* x : { &g, &p }) for (auto& m : x->mods)
                {
                    if (x == &g && m.from == 0x502 && m.to == attenuation && m.scale == 0) { if (z.velocity > 0) z.velocity = 0; else continue; } // it stands for the usual curve
                    if (m.amount == 0 || ! ZoneMod::known (m.from) || (m.scale != 0 && ! ZoneMod::known (m.scale))) continue; const int to = m.to == attenuation ? ZoneMod::loudness : m.to == filter || m.to == sweep ? ZoneMod::brightness : m.to == attack ? ZoneMod::attack : m.to == decay ? ZoneMod::decay : m.to == release ? ZoneMod::release : -1; if (to < 0) continue;
                    z.mods.push_back ({ to, m.from, m.scale, (float) m.amount * (m.to == sweep ? 1 - 0.0005f * (float) juce::jlimit (0, 1000, val (sweepSustain, 0)) : 1.0f) });
                }
                z.group = z.offBy = std::max (0, own (exclusive, 0)); const int len = z.sample->frames(), mode = own (modes, 0) & 3; const bool packed = (h.type & 0x10) != 0; const int64 from = packed ? 0 : h.start;
                auto far = [&] (int near, int more) { return (int64) own (near, 0) + (int64) own (more, 0) * 32768; }; z.start = (int) juce::jlimit<int64> (0, len - 2, far (startAt, startFar)); z.end = (int) juce::jlimit<int64> (z.start + 1, len, len + far (endAt, endFar));
                const auto ls = juce::jlimit<int64> (0, len, h.loopStart - from + far (loopStartAt, loopStartFar)), le = juce::jlimit<int64> (0, z.end, h.loopEnd - from + far (loopEndAt, loopEndFar)); if ((mode == 1 || mode == 3) && le - ls > 1) { z.loop = loopForward; z.loopStart = (int) ls; z.loopEnd = (int) le; z.untilRelease = mode == 3; }
                zones->push_back (z);
            });
        });
        if (zones->empty()) { out.wrong = lost > 0 ? "Its samples cannot be read" : "This preset is empty"; return out; } out.wrong = store.read (*zones); if (out.wrong.isNotEmpty()) return out;
        padLoops (*zones); int used = 0; for (auto& [i, s] : have) used += s != nullptr; out.about.preset = text (phdr, (size_t) which * 38); out.about.says = store.says (used); if (lost > 0) out.about.says << ". " << lost << " could not be read"; out.zones = zones; return out;
    }
};

// ---------------------------------------------------------------- SFZ
struct Sfz
{
    using Ops = std::vector<std::pair<String, String>>; struct Region { Ops ops; String folder; int shift = 0; }; std::vector<Region> regions; std::map<int, String> switches; int firstSwitch = -1; String wrong; File root; std::map<int, float> controls { { 7, 100.0f }, { 10, 64.0f }, { 11, 127.0f } };
    std::vector<std::pair<std::string, std::string>> defines; Ops levels[4]; std::string head; String folder; int notes = 0, octaves = 0, files = 0; juce::int64 read = 0; // levels: global, master, group, region

    static int key (const String& t) // 60, c4 or f#3
    {
        const auto s = t.trim().toLowerCase(); if (s.isEmpty()) return -1; if (juce::CharacterFunctions::isDigit (s[0]) || s[0] == '-') return s.getIntValue();
        static const int steps[] = { 9, 11, 0, 2, 4, 5, 7 }; if (s[0] < 'a' || s[0] > 'g') return -1; int n = steps[s[0] - 'a'], at = 1; if (s[1] == '#') { ++n; ++at; } else if (s[1] == 'b') { --n; ++at; } const auto oct = s.substring (at); return oct.isEmpty() || ! oct.containsOnly ("-0123456789") ? -1 : n + (oct.getIntValue() + 1) * 12;
    }
    explicit Sfz (const File& f) : root (f)
    {
        if (! f.existsAsFile()) { wrong = "The file cannot be opened"; return; } take (f, 0); close(); if (wrong.isEmpty() && regions.empty()) wrong = "There are no sounds in this SFZ file"; controls.erase (-1);
    }
    void take (const File& f, int depth)
    {
        if (depth > 16 || ++files > 2000 || (read += f.getSize()) > (1 << 26)) { if (wrong.isEmpty()) wrong = "Its files include each other without end"; return; }
        const auto text = f.loadFileAsString().toStdString(); std::string clean; clean.reserve (text.size()); // without comments
        for (size_t i = 0; i < text.size(); ++i) { if (text[i] == '/' && i + 1 < text.size() && text[i + 1] == '/') { while (i < text.size() && text[i] != '\n') ++i; clean += '\n'; } else if (text[i] == '/' && i + 1 < text.size() && text[i + 1] == '*') { const auto e = text.find ("*/", i + 2); if (e == std::string::npos) break; i = e + 1; clean += ' '; } else clean += text[i] == '\r' || text[i] == '\t' ? (text[i] == '\r' ? '\n' : ' ') : text[i]; }
        for (size_t i = 0; i < clean.size();) // a letter that is cut short would lead JUCE past the end of its text
        {
            const auto c = (unsigned char) clean[i]; const size_t more = c < 0x80 ? 0 : c >= 0xc2 && c < 0xe0 ? 1 : c >= 0xe0 && c < 0xf0 ? 2 : c >= 0xf0 && c < 0xf5 ? 3 : 9; bool good = more < 9 && i + more < clean.size() && c != 0; for (size_t k = 1; good && k <= more; ++k) good = ((unsigned char) clean[i + k] & 0xc0) == 0x80;
            if (good) i += more + 1; else clean[i++] = '?';
        }
        for (size_t at = 0; at < clean.size() && wrong.isEmpty();) { auto e = clean.find ('\n', at); if (e == std::string::npos) e = clean.size(); line (clean.substr (at, e - at), f, depth); at = e + 1; }
    }
    static bool wordy (char c) { return std::isalnum ((unsigned char) c) != 0 || c == '_'; }
    std::string swapped (std::string s) const // $names for what they stand for: the longest that fits
    {
        for (int turn = 0; turn < 8 && s.find ('$') != std::string::npos; ++turn)
        {
            std::string out; bool any = false; for (size_t i = 0; i < s.size();) { const std::pair<std::string, std::string>* best = nullptr; if (s[i] == '$') for (auto& d : defines) if (s.compare (i, d.first.size(), d.first) == 0 && (best == nullptr || d.first.size() > best->first.size())) best = &d; if (best != nullptr) { out += best->second; i += best->first.size(); any = true; } else out += s[i++]; } s = std::move (out); if (! any || s.size() > 100000) break;
        }
        return s;
    }
    void line (std::string s, const File& f, int depth)
    {
        for (;;)
        {
            const auto def = s.find ("#define"), inc = s.find ("#include"), at = std::min (def, inc); if (at == std::string::npos) return opcodes (swapped (s)); opcodes (swapped (s.substr (0, at)));
            auto word = [&s] (size_t& i) { while (i < s.size() && s[i] == ' ') ++i; const auto a = i; while (i < s.size() && s[i] != ' ') ++i; return s.substr (a, i - a); };
            if (at == def) { size_t i = at + 7; const auto name = word (i), value = word (i); if (name.size() > 1 && name[0] == '$') { std::erase_if (defines, [&] (auto& d) { return d.first == name; }); defines.push_back ({ name, value }); } s = s.substr (std::min (i, s.size())); continue; }
            const auto a = s.find ('"', at), b = a == std::string::npos ? a : s.find ('"', a + 1); if (b == std::string::npos) return; const auto path = String (swapped (s.substr (a + 1, b - a - 1))).replaceCharacter ('\\', '/');
            auto next = root.getParentDirectory().getChildFile (path); if (! next.existsAsFile()) next = f.getParentDirectory().getChildFile (path); if (next.existsAsFile()) take (next, depth + 1); else if (wrong.isEmpty()) wrong = "It needs " + path + ", which is not there"; s = s.substr (b + 1);
        }
    }
    void opcodes (const std::string& s)
    {
        static const char* const heads[] = { "global", "master", "group", "region", "control", "curve", "effect", "midi", "sample" }; auto headAt = [&] (size_t i) -> const char* { for (auto* h : heads) if (const auto n = std::strlen (h); s.compare (i + 1, n, h) == 0 && i + 1 + n < s.size() && s[i + 1 + n] == '>') return h; return nullptr; };
        for (size_t i = 0; i < s.size();)
        {
            if (s[i] == ' ') { ++i; continue; } if (s[i] == '<') { const auto e = s.find ('>', i); if (e == std::string::npos) return; close(); head = s.substr (i + 1, e - i - 1); open(); i = e + 1; continue; }
            const auto eq = s.find ('=', i); if (eq == std::string::npos) return; const auto name = String (s.substr (i, eq - i)).trim(); size_t e = eq + 1;
            for (; e < s.size(); ++e) { if (s[e] == '<' && headAt (e) != nullptr) break; if (s[e] == ' ') { size_t q = e; while (q < s.size() && s[q] == ' ') ++q; size_t w = q; while (w < s.size() && wordy (s[w])) ++w; if (q == s.size() || (w > q && w < s.size() && s[w] == '=')) break; } } // a value may have spaces in it: it ends where the next name begins
            set (name.toLowerCase(), String::fromUTF8 (s.data() + eq + 1, (int) (e - eq - 1)).trim()); i = e;
        }
    }
    int level() const { return head == "global" ? 0 : head == "master" ? 1 : head == "group" ? 2 : head == "region" ? 3 : -1; }
    void open() { const int l = level(); for (int k = std::max (0, l); l >= 0 && k < 4; ++k) levels[k].clear(); }
    void close() { if (head != "region") return; Region r; r.folder = folder; r.shift = notes + 12 * octaves; for (auto& l : levels) r.ops.insert (r.ops.end(), l.begin(), l.end()); if (regions.size() < 200000) regions.push_back (std::move (r)); head.clear(); }
    void set (const String& name, const String& value)
    {
        if (head == "control")
        {
            if (name == "default_path") folder = value; else if (name == "note_offset") notes = value.getIntValue(); else if (name == "octave_offset") octaves = value.getIntValue();
            else if (name.startsWith ("set_cc")) controls[name.substring (6).getIntValue()] = value.getFloatValue(); else if (name.startsWith ("set_hdcc")) controls[name.substring (8).getIntValue()] = value.getFloatValue() * 127; return;
        }
        const int l = level(); if (l < 0) return; levels[l].push_back ({ name, value });
        if (name == "sw_default" && firstSwitch < 0) firstSwitch = key (value); if (name == "sw_last") { const int k = key (value); if (k >= 0) switches.try_emplace (k, String()); } if (name == "sw_label") { int k = -1; for (auto& x : levels) for (auto& [n, v] : x) if (n == "sw_last") k = key (v); if (k >= 0) switches[k] = value; }
    }
    // The label of a switch may stand before its key, so they are matched up once a region is whole.
    std::vector<FontPreset> list()
    {
        for (auto& r : regions) { int k = -1; String label; for (auto& [n, v] : r.ops) { if (n == "sw_last") k = key (v); if (n == "sw_label") label = v; } if (k >= 0 && label.isNotEmpty() && switches[k].isEmpty()) switches[k] = label; }
        if (switches.size() < 2) return { { -1, -1, root.getFileNameWithoutExtension() } };
        std::vector<FontPreset> v; for (auto& [k, label] : switches) v.push_back ({ -1, k, label.isNotEmpty() ? label : "Switched with " + noteName (k).removeCharacters ("-") }); std::stable_partition (v.begin(), v.end(), [&] (auto& x) { return x.program == firstSwitch; }); return v;
    }
    struct Heard { SamplePtr sample; int channels = 1, loopStart = 0, loopEnd = 0, root = -1; };
    static Heard hear (const File& named, Samples& store)
    {
        auto f = named; if (! f.existsAsFile() && f.withFileExtension ("flac").existsAsFile()) f = f.withFileExtension ("flac"); /* the add-ons keep their samples smaller */ Heard h; if (auto s = Stream::of (f)) { h.channels = s->channels; h.sample = store.add (std::move (s)); } else { h.sample = loadAudioFile (f); if (! h.sample) return h; h.channels = h.sample->audio.getNumChannels(); store.inMemory += (int64) h.sample->length() * h.channels; } juce::AudioFormatManager fm; fm.registerBasicFormats(); if (std::unique_ptr<juce::AudioFormatReader> r { fm.createReaderFor (f) })
        {
            const auto& m = r->metadataValues; if (m.getValue ("NumSampleLoops", "0").getIntValue() > 0) { h.loopStart = m.getValue ("Loop0Start", "0").getIntValue(); h.loopEnd = m.getValue ("Loop0End", "0").getIntValue() + 1; } if (m.containsKey ("MidiUnityNote")) h.root = m.getValue ("MidiUnityNote", "60").getIntValue();
        }
        return h;
    }
    Loaded load (int program)
    {
        Loaded out; const auto ways = list(); if (ways.size() > 1 && program < 0) program = ways.front().program; if (ways.size() == 1 && switches.size() == 1) program = switches.begin()->first; for (auto& w : ways) if (w.program == program || ways.size() == 1) out.about.preset = w.name;
        auto zones = std::make_shared<std::vector<Zone>>(); std::map<String, Heard> have; Samples store; int lost = 0, letGo = 0; String firstLost;
        for (auto& r : regions)
        {
            Zone z; String sample; float volume = 0, extra = 0, amplitude = 100, pan = 0, tune = 0, semis = 0, hz = 0; int mode = -1, ls = -1, le = -1, end = 0; bool skip = false, low = true, ownRoot = true; int sw = -1; z.release = 0.001f; std::map<int, std::pair<float, float>> asks;
            for (auto& [n, v] : r.ops)
            {
                const float x = v.getFloatValue(); auto k = [&, &v = v] { const int q = key (v); return q < 0 ? q : q + r.shift; };
                if (n == "sample") sample = v; else if (n == "key") { z.lo = z.hi = z.root = k(); ownRoot = false; } else if (n == "lokey") z.lo = k(); else if (n == "hikey") z.hi = k(); else if (n == "pitch_keycenter") { ownRoot = v == "sample"; if (! ownRoot) z.root = k(); }
                else if (n == "lovel") z.loVel = v.getIntValue(); else if (n == "hivel") z.hiVel = v.getIntValue(); else if (n == "tune" || n == "pitch") tune = x; else if (n == "transpose") semis = x; else if (n == "pitch_keytrack") z.perKey = x;
                else if (n == "volume") volume = x; else if (n == "group_volume" || n == "master_volume" || n == "global_volume") extra += x; else if (n == "amplitude") amplitude = x; else if (n == "pan") pan = x; else if (n == "amp_veltrack") z.velocity = juce::jlimit (-1.0f, 1.0f, x / 100);
                else if (n == "offset") z.start = std::max (0, v.getIntValue()); else if (n == "end") { end = v.getIntValue(); if (end < 0) skip = true; } else if (n == "loop_mode" || n == "loopmode") mode = v == "no_loop" ? 0 : v == "one_shot" ? 1 : v == "loop_continuous" ? 2 : v == "loop_sustain" ? 3 : mode;
                else if (n == "loop_start" || n == "loopstart") ls = v.getIntValue(); else if (n == "loop_end" || n == "loopend") le = v.getIntValue() + 1;
                else if (n == "ampeg_delay") z.delay = x; else if (n == "ampeg_attack") z.attack = x; else if (n == "ampeg_hold") z.hold = x; else if (n == "ampeg_decay") z.decay = x; else if (n == "ampeg_sustain") z.sustain = juce::jlimit (0.0f, 1.0f, x / 100); else if (n == "ampeg_release") z.release = x;
                else if (n == "seq_length") z.turns = juce::jlimit (1, 100, v.getIntValue()); else if (n == "seq_position") z.turn = v.getIntValue() - 1; else if (n == "lorand") z.loRand = x; else if (n == "hirand") z.hiRand = x;
                else if (n == "group" || n == "polyphony_group") z.group = v.getIntValue(); else if (n == "off_by" || n == "offby") z.offBy = v.getIntValue(); else if (n == "off_mode" || n == "offmode") z.offSlowly = v != "fast"; else if (n == "trigger") { skip |= v != "attack" && v != "first"; letGo += v.startsWith ("release"); }
                else if (n == "cutoff") hz = x; else if (n == "fil_type" || n == "filtype") low = v.startsWith ("lpf"); else if (n == "sw_last") sw = key (v); else if (n == "sw_down" || n == "sw_previous") skip = true;
                else if (n.startsWith ("locc")) asks.try_emplace (n.substring (4).getIntValue(), 0.0f, 127.0f).first->second.first = x; else if (n.startsWith ("hicc")) asks.try_emplace (n.substring (4).getIntValue(), 0.0f, 127.0f).first->second.second = x;
            }
            for (auto& [cc, range] : asks) { const auto c = controls.find (cc); const float now = c == controls.end() ? 0.0f : c->second; skip |= now < range.first || now > range.second; } // as the controls stand when it is opened
            if (skip || sample.isEmpty() || sample[0] == '*' || z.hi < z.lo || z.hi < 0 || z.lo > 127 || z.hiVel < z.loVel || z.hiRand <= z.loRand || z.turn < 0 || z.turn >= z.turns || (sw >= 0 && sw != program)) continue;
            const auto path = (r.folder + sample).replaceCharacter ('\\', '/'); auto& h = have[path]; if (! h.sample && ! h.loopStart) { h = hear (root.getParentDirectory().getChildFile (path), store); if (! h.sample) { h.loopStart = -1; if (++lost == 1) firstLost = path; } }
            if (! h.sample) continue; z.sample = h.sample; const int len = h.sample->frames(); if (ownRoot && h.root >= 0) z.root = juce::jlimit (0, 127, h.root); z.start = std::min (z.start, len - 2); z.end = juce::jlimit (z.start + 1, len, end > 0 ? end + 1 : len);
            if (mode < 0) mode = h.loopEnd > h.loopStart ? 2 : 0; z.oneShot = mode == 1; if (mode >= 2) { z.loopStart = juce::jlimit (0, z.end, ls >= 0 ? ls : h.loopEnd > 0 ? h.loopStart : 0); z.loopEnd = juce::jlimit (0, z.end, le > 0 ? le : h.loopEnd > 0 ? h.loopEnd : z.end); if (z.loopEnd - z.loopStart > 1) { z.loop = loopForward; z.untilRelease = mode == 3; } }
            z.cents = tune + semis * 100; for (float* t : { &z.delay, &z.attack, &z.hold, &z.decay, &z.release }) *t = std::isfinite (*t) ? juce::jlimit (0.0f, 100.0f, *t) : 0.0f; z.decay *= 1.28f; z.release *= 1.28f; // SFZ players count to about 78 dB
            if (hz > 0 && low) z.cut = cutOf (hz); place (z, decibels (volume + extra) * juce::jlimit (0.0f, 100.0f, amplitude / 100), pan / 100, h.channels > 1); zones->push_back (z);
        }
        if (zones->empty()) { out.wrong = lost > 0 ? "Its samples are not there. The first one is " + firstLost : "It has no sounds that a key can play"; return out; } out.wrong = store.read (*zones); if (out.wrong.isNotEmpty()) return out;
        padLoops (*zones); int used = 0; for (auto& [p, h] : have) used += h.sample != nullptr; out.about.says = store.says (used); if (lost > 0) out.about.says << ". " << lost << " not found, first " << firstLost; if (letGo > 0) out.about.says << ". Sounds for letting go of a key are left out"; out.zones = zones; return out;
    }
};

bool isSfz (const File& f) { return f.hasFileExtension ("sfz"); }
// The same preset in two slots, or in the copies that Undo keeps, is in memory once.
struct Kept { std::weak_ptr<const std::vector<Zone>> zones; FontRef about; };
std::mutex keptLock; std::map<String, Kept> kept;
Loaded fromDisk (const File& f) // one sound, for the sampler
{
    Loaded l; const auto s = Stream::of (f); const auto h = s ? s->head (65536) : nullptr; if (! h) { l.wrong = "Only WAV, AIFF, FLAC and OGG files can be played from disk"; return l; } Zone z; z.sample = h; l.zones = std::make_shared<const std::vector<Zone>> (1, z); const int sec = (int) (s->frames / s->rate);
    l.about.says = String (sec / 60) + ":" + String (sec % 60).paddedLeft ('0', 2) + (s->channels > 1 ? ", stereo" : ", mono"); return l;
}
Loaded loadZones (const File& f, int bank, int program)
{
    if (! f.existsAsFile()) { Loaded l; l.wrong = "The file is not there"; return l; }
    const auto key = f.getFullPathName() + "|" + String (bank) + "|" + String (program) + "|" + String (f.getLastModificationTime().toMilliseconds()); { const std::lock_guard l (keptLock); std::erase_if (kept, [] (auto& x) { return x.second.zones.expired(); }); if (const auto it = kept.find (key); it != kept.end()) if (auto z = it->second.zones.lock()) return { z, it->second.about, {} }; }
    Loaded l; try { if (bank == FontRef::kOnDisk) l = fromDisk (f); else if (isSfz (f)) { Sfz s (f); if (s.wrong.isEmpty()) l = s.load (program); else l.wrong = s.wrong; } else { Sf2 s (f); if (s.wrong.isEmpty()) l = s.load (bank, program); else l.wrong = s.wrong; } } catch (const std::bad_alloc&) { l = {}; l.wrong = "There is not enough memory for it"; }
    l.about.file = f.getFullPathName(); l.about.bank = bank; l.about.program = program; if (l.zones) { const std::lock_guard g (keptLock); kept[key] = { l.zones, l.about }; } return l;
}
void put (Instrument& i, Loaded l) { i.zones = l.zones ? l.zones : std::make_shared<const std::vector<Zone>>(); i.font = std::make_shared<const FontRef> (std::move (l.about)); }
} // namespace

std::vector<FontPreset> fontPresets (const File& f, String& wrong)
{
    if (isSfz (f)) { Sfz s (f); wrong = s.wrong; return wrong.isEmpty() ? s.list() : std::vector<FontPreset>(); } Sf2 s (f); wrong = s.wrong; return wrong.isEmpty() ? s.list() : std::vector<FontPreset>();
}
InstPtr loadFont (const File& f, int bank, int program, String& wrong)
{
    auto l = loadZones (f, bank, program); wrong = l.wrong; if (! l.zones) return nullptr; auto i = std::make_shared<Instrument>(); i->name = l.about.preset.isNotEmpty() ? l.about.preset : f.getFileNameWithoutExtension(); i->oneShot = false; i->release = 0; put (*i, std::move (l)); return i;
}
void restoreFont (Instrument& i, FontRef r)
{
    Loaded l; if (File::isAbsolutePath (r.file)) l = loadZones (File (r.file), r.bank, r.program); else l.wrong = "The file is not there";
    if (! l.zones) { r.missing = true; r.says = l.wrong; l.about = r; } put (i, std::move (l));
}
bool toDisk (Instrument& i, const File& given, String& wrong)
{
    auto f = given; if (i.sample) // the file it came from, if the sample is still the same; or else a new one
    {
        const auto& a = i.sample->audio; f = File::isAbsolutePath (i.sample->file) ? File (i.sample->file) : File(); bool same = f.existsAsFile() && Stream::of (f) != nullptr; if (same) { const auto was = loadAudioFile (f); same = was && was->rate == i.sample->rate && was->length() == a.getNumSamples() && was->audio.getNumChannels() == a.getNumChannels(); for (int c = 0; same && c < a.getNumChannels(); ++c) same = std::memcmp (a.getReadPointer (c), was->audio.getReadPointer (c), (size_t) a.getNumSamples() * sizeof (float)) == 0; }
        if (! same) { const auto dir = File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Twinlane").getChildFile ("Samples"); dir.createDirectory(); f = dir.getNonexistentChildFile (File::createLegalFileName (i.name.isEmpty() ? "Sample" : i.name).substring (0, 80), ".wav"); if (! writeWav (f, a, i.sample->rate, 32)) { wrong = "The sample could not be written to " + f.getFullPathName(); return false; } }
    }
    auto l = loadZones (f, FontRef::kOnDisk, -1); wrong = l.wrong; if (! l.zones) return false; l.about.preset = i.name; i.sample = nullptr; put (i, std::move (l)); return true;
}
bool toMemory (Instrument& i, String& wrong)
{
    if (! i.font || ! i.font->onDisk()) return false; const auto s = loadAudioFile (File (i.font->file)); if (! s) { wrong = "It is too long, or its file is gone"; return false; } i.sample = s; i.zones = nullptr; i.font = nullptr; return true;
}
juce::StringArray missingFonts (const Song& s) { juce::StringArray a; for (auto& i : s.instruments) if (i && i->font && i->font->missing) a.addIfNotAlreadyThere (i->font->file); return a; }
int mendFonts (Song& s, const File& folder, const String& from, const File& to)
{
    int left = 0; for (auto& i : s.instruments) if (i && i->font && i->font->missing)
    {
        const bool named = from.isNotEmpty() && i->font->file == from; const auto f = named ? to : folder.getChildFile (fileNameOf (i->font->file)); if (! f.existsAsFile()) { ++left; continue; }
        auto n = std::make_shared<Instrument> (*i); auto r = *i->font; r.file = f.getFullPathName(); restoreFont (*n, r); left += n->font->missing; i = n;
    }
    return left;
}
} // namespace tl
