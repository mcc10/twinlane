#pragma once
#include "../Source/Font.h"
// ---------------------------------------------------------------- SoundFonts and SFZ, from files made here
namespace fonts
{
struct Bytes { juce::MemoryOutputStream o; void u16 (int v) { o.writeShort ((short) v); } void u32 (juce::int64 v) { o.writeInt ((int) v); } void name (const char* n) { char b[20] {}; std::strncpy (b, n, 19); o.write (b, 20); } };
static void chunk (juce::MemoryOutputStream& to, const char* id, const juce::MemoryOutputStream& b) { to.write (id, 4); to.writeInt ((int) b.getDataSize()); to.write (b.getData(), b.getDataSize()); if (b.getDataSize() & 1) to.writeByte (0); }
using Gen = std::pair<int, int>; using Bag = std::vector<Gen>; static int range (int lo, int hi) { return lo | hi << 8; }
struct Smp { std::vector<float> x; int loopStart = 0, loopEnd = 0, root = 60, cents = 0; double rate = 48000; };
struct Preset { const char* name; int bank, program; std::vector<Bag> bags; };
struct Inst { const char* name; std::vector<Bag> bags; };
static juce::File write (const juce::File& f, const std::vector<Smp>& smps, const std::vector<Inst>& insts, const std::vector<Preset>& presets, bool packed = false)
{
    Bytes smpl, shdr, inst, ibag, igen, phdr, pbag, pgen; juce::int64 at = 0;
    for (auto& s : smps)
    {
        const auto n = (juce::int64) s.x.size(); juce::int64 from = at, to = at + n, ls = at + s.loopStart, le = at + s.loopEnd;
        if (packed) { juce::MemoryBlock m; { juce::OggVorbisAudioFormat ogg; std::unique_ptr<juce::AudioFormatWriter> w (ogg.createWriterFor (new juce::MemoryOutputStream (m, false), s.rate, 1, 16, {}, 8)); juce::AudioBuffer<float> b (1, (int) n); for (int i = 0; i < n; ++i) b.setSample (0, i, s.x[(size_t) i]); w->writeFromAudioSampleBuffer (b, 0, (int) n); } smpl.o.write (m.getData(), m.getSize()); to = at + (juce::int64) m.getSize(); ls = s.loopStart; le = s.loopEnd; at = to; }
        else { for (float v : s.x) smpl.u16 ((int) std::lround (v * 32767)); for (int i = 0; i < 46; ++i) smpl.u16 (0); at = to + 46; }
        shdr.name ("sample"); for (auto v : { from, to, ls, le }) shdr.u32 (v); shdr.u32 ((int) s.rate); shdr.o.writeByte ((char) s.root); shdr.o.writeByte ((char) s.cents); shdr.u16 (0); shdr.u16 (packed ? 0x11 : 1);
    }
    shdr.name ("EOS"); for (int i = 0; i < 26; ++i) shdr.o.writeByte (0);
    Bytes pmods, imods; auto bags = [] (const std::vector<Bag>& v, Bytes& bag, Bytes& gen, Bytes& mods, int& b, int& g) { for (auto& x : v) { bag.u16 (g); bag.u16 ((int) mods.o.getDataSize() / 10); ++b; for (auto& [k, a] : x) { if (k >= 1000) { mods.u16 (k - 1000); mods.u16 (a >> 16); mods.u16 (a & 65535); mods.u32 (0); continue; } gen.u16 (k); gen.u16 (a); ++g; } } };
    int b = 0, g = 0; for (auto& i : insts) { inst.name (i.name); inst.u16 (b); bags (i.bags, ibag, igen, imods, b, g); } inst.name ("EOI"); inst.u16 (b); ibag.u16 (g); ibag.u16 ((int) imods.o.getDataSize() / 10); igen.u32 (0);
    b = g = 0; for (auto& p : presets) { phdr.name (p.name); phdr.u16 (p.program); phdr.u16 (p.bank); phdr.u16 (b); for (int i = 0; i < 3; ++i) phdr.u32 (0); bags (p.bags, pbag, pgen, pmods, b, g); } phdr.name ("EOP"); phdr.u16 (0); phdr.u16 (0); phdr.u16 (b); for (int i = 0; i < 3; ++i) phdr.u32 (0); pbag.u16 (g); pbag.u16 ((int) pmods.o.getDataSize() / 10); pgen.u32 (0);
    juce::MemoryOutputStream info, sdta, pdta, all; { juce::MemoryOutputStream v; v.writeShort (2); v.writeShort (4); info.write ("INFO", 4); chunk (info, "ifil", v); } sdta.write ("sdta", 4); chunk (sdta, "smpl", smpl.o); pdta.write ("pdta", 4);
    for (auto* m : { &pmods, &imods }) for (int i = 0; i < 10; ++i) m->o.writeByte (0); chunk (pdta, "phdr", phdr.o); chunk (pdta, "pbag", pbag.o); chunk (pdta, "pmod", pmods.o); chunk (pdta, "pgen", pgen.o); chunk (pdta, "inst", inst.o); chunk (pdta, "ibag", ibag.o); chunk (pdta, "imod", imods.o); chunk (pdta, "igen", igen.o); chunk (pdta, "shdr", shdr.o);
    all.write ("sfbk", 4); chunk (all, "LIST", info); chunk (all, "LIST", sdta); chunk (all, "LIST", pdta); f.deleteFile(); juce::FileOutputStream o (f); o.write ("RIFF", 4); o.writeInt ((int) all.getDataSize()); o.write (all.getData(), all.getDataSize()); return f;
}
static Smp level (float v, int n = 48000) { Smp s; s.x.assign ((size_t) n, v); return s; } // a constant: its level can be read off
static Smp sine (int period, int n) { Smp s; for (int i = 0; i < n; ++i) s.x.push_back (0.5f * (float) std::sin (2 * juce::MathConstants<double>::pi * i / period)); s.loopStart = period * 10; s.loopEnd = period * 20; return s; }
}
static void testFonts()
{
    using namespace fonts; using juce::File; using juce::String; std::cout << "SoundFonts and SFZ\n"; const double sr = 48000; const auto dir = File::createTempFile ("fonts"); dir.createDirectory(); String wrong;
    auto on = [] (int n, int v = 127) { return juce::MidiMessage::noteOn (1, n, (juce::uint8) v); }; auto off = [] (int n) { return juce::MidiMessage::noteOff (1, n); };
    auto with = [&] (InstPtr i) { auto s = base (nullptr); auto x = std::make_shared<Instrument> (*i); x->gain = 1; s->instruments = { x }; return s; };
    struct Two { float l, r; }; auto play = [&] (InstPtr i, int note, int vel, int at = 4800) { Rig r; r.e.offline = true; r.e.prepare (sr, 256); r.e.setSong (with (i)); r.midi.addEvent (on (note, vel), 0); r.run (at + 256, 256); return Two { r.out.getSample (0, at), r.out.getSample (1, at) }; };
    auto period = [&] (InstPtr i, int note, int from = 4800) { Rig r; r.e.offline = true; r.e.prepare (sr, 256); r.e.setSong (with (i)); r.midi.addEvent (on (note), 0); r.run (from + 24576, 256); double first = -1, last = 0; int n = 0; for (int k = from; k < from + 24000; ++k) { const float a = r.out.getSample (0, k), b = r.out.getSample (0, k + 1); if (a < 0 && b >= 0) { last = k + a / (a - b); if (first < 0) first = last; else ++n; } } return n > 0 ? (last - first) / n : 0.0; }; // samples in a cycle
    const float half = std::sqrt (0.5f);
    const std::vector<Smp> smps { level (0.4f), level (0.2f), sine (96, 4800), level (0.5f, 9600) }; const int p1 = (int) (juce::uint16) (short) 500, p2 = (int) (juce::uint16) (short) -500; enum { gPan = 17, gRelease = 38, gDecay = 36, gSustain = 37, gInst = 41, gKeys = 43, gVels = 44, gAtt = 48, gCoarse = 51, gFine = 52, gSample = 53, gModes = 54, gClass = 57, gRoot = 58 };
    const std::vector<Inst> insts {
        { "pair", { { { gKeys, range (0, 71) }, { gPan, p2 }, { gSample, 0 } }, { { gKeys, range (0, 71) }, { gPan, p1 }, { gSample, 1 } }, { { gKeys, range (72, 127) }, { gVels, range (0, 63) }, { gPan, p2 }, { gSample, 1 } }, { { gKeys, range (72, 127) }, { gVels, range (64, 127) }, { gPan, p2 }, { gSample, 0 } } } },
        { "loop", { { { gModes, 1 }, { gRelease, 0 } }, { { gSample, 2 } } } }, // the first is for all of them
        { "until", { { { gModes, 3 }, { gRelease, 6000 }, { gSample, 2 } } } },
        { "hats", { { { gKeys, range (42, 42) }, { gClass, 1 }, { gPan, p2 }, { gSample, 0 } }, { { gKeys, range (46, 46) }, { gClass, 1 }, { gPan, p2 }, { gSample, 3 } } } },
        { "falls", { { { gPan, p2 }, { gDecay, 0 }, { gSustain, 200 }, { gSample, 0 } } } },
        { "even", { { { gPan, p2 }, { 1000 + 0x502, gAtt << 16 }, { gSample, 0 } } } } }; // the usual curve taken out: always as loud
    const std::vector<Preset> presets { { "Drums", 128, 0, { { { gInst, 3 } } } }, { "Pair", 0, 0, { { { gInst, 0 } } } }, { "Loop", 0, 5, { { { gInst, 1 } } } }, { "Higher", 0, 6, { { { gCoarse, 12 } }, { { gInst, 1 } } } }, { "Until", 0, 7, { { { gInst, 2 } } } }, { "Quieter", 1, 0, { { { gAtt, 250 }, { gInst, 0 } } } }, { "Falls", 1, 1, { { { gInst, 4 } } } }, { "Even", 1, 2, { { { gInst, 5 } } } }, { "Own", 1, 3, { { { 1000 + 0x102, gAtt << 16 | 200 }, { gInst, 5 } } } } };
    const auto sf2 = write (dir.getChildFile ("made here.sf2"), smps, insts, presets);
    { const auto v = fontPresets (sf2, wrong); CHECK (wrong.isEmpty() && v.size() == 9 && v[0].name == "Pair" && v[1].program == 5 && v[4].bank == 1 && v.back().bank == 128 && v.back().name == "Drums"); }
    auto get = [&] (int bank, int program) { auto i = loadFont (sf2, bank, program, wrong); if (! i) { std::cout << wrong << "\n"; i = std::make_shared<Instrument>(); } return i; };
    { const auto i = get (0, 0); std::cout << "        " << i->font->says << "\n"; CHECK (i->name == "Pair" && i->zones && i->zones->size() == 4 && i->font->bank == 0); auto t = play (i, 60, 127); CHECK_NEAR (t.l, 0.4, 0.002); CHECK_NEAR (t.r, 0.2, 0.002); t = play (i, 60, 64); CHECK_NEAR (t.l, 0.4 * 64 * 64 / 16129.0, 0.002); // both sides, and the usual curve for how hard
      t = play (i, 80, 60); CHECK_NEAR (t.l, 0.2 * 60 * 60 / 16129.0, 0.002); t = play (i, 80, 100); CHECK_NEAR (t.l, 0.4 * 100 * 100 / 16129.0, 0.002); CHECK_NEAR (t.r, 0, 0.0001); }
    CHECK_NEAR (play (get (1, 0), 60, 127).l, 0.4 * std::pow (10.0, -0.5), 0.003); CHECK_NEAR (play (get (1, 1), 60, 127, 30000).l, 0.04, 0.002); // a quieter preset; and a decay to 20 dB below
    CHECK_NEAR (period (get (0, 5), 60), 96, 0.05); CHECK_NEAR (period (get (0, 5), 72), 48, 0.05); CHECK_NEAR (period (get (0, 6), 60), 48, 0.05); CHECK_NEAR (period (get (0, 5), 60, 96000), 96, 0.05); // long after the sample has ended
    { Rig r; r.e.offline = true; r.e.prepare (sr, 256); r.e.setSong (with (get (0, 7))); r.midi.addEvent (on (60), 0); r.run (24064, 256); r.midi.addEvent (off (60), 0); r.run (24064, 256); CHECK (r.out.getMagnitude (0, 23000, 1000) > 0.3f && r.out.getMagnitude (0, 25000, 1000) > 0.2f && r.out.getMagnitude (0, 30000, 10000) == 0.0f); } // let go: it plays on past the loop, to the end
    { Rig r; r.e.offline = true; r.e.prepare (sr, 256); r.e.setSong (with (get (128, 0))); r.midi.addEvent (on (46), 0); r.run (2048, 256); CHECK_NEAR (r.out.getSample (0, 2000), 0.5, 0.002); r.midi.addEvent (on (42), 0); r.run (2048, 256); CHECK_NEAR (r.out.getSample (0, 4000), 0.4, 0.002); } // the closed hat cuts the open one
    CHECK_NEAR (play (get (1, 2), 60, 20).l, 0.4, 0.002); CHECK_NEAR (play (get (1, 3), 60, 127).l, 0.4, 0.002); CHECK_NEAR (play (get (1, 3), 60, 1).l, 0.4 * std::pow (10.0, -126.0 / 127), 0.002);
    CHECK (loadFont (sf2, 0, 99, wrong) == nullptr && wrong.isNotEmpty());
    { const auto f = write (dir.getChildFile ("small.sf3"), smps, insts, presets, true); for (const bool cut : { false, true }) { if (cut) { juce::MemoryBlock m; f.loadFileAsData (m); auto* d = static_cast<const char*> (m.getData()); const int at = (int) (std::search (d, d + m.getSize(), "smpl", "smpl" + 4) - d), n = juce::ByteOrder::littleEndianInt (d + at + 4); auto fix = [at] (juce::MemoryBlock& q, int by) { auto* z = static_cast<char*> (q.getData()) + at - 8; const auto v = juce::ByteOrder::littleEndianInt (z) + (juce::uint32) by; for (int k = 0; k < 4; ++k) z[k] = (char) (v >> (8 * k)); }; if (n & 1) { m.removeSection ((size_t) (at + 8 + n), 1); fix (m, -1); f.replaceWithData (m.getData(), m.getSize()); } else { juce::MemoryBlock x; x.append (d, (size_t) (at + 8 + n)); x.append ("\1", 1); x.append (d + at + 8 + n, m.getSize() - (size_t) (at + 8 + n)); auto* y = static_cast<char*> (x.getData()); y[at + 4] = (char) (y[at + 4] | 1); fix (x, 1); f.replaceWithData (x.getData(), x.getSize()); } } // as MuseScore writes it
      auto i = loadFont (f, 0, 5, wrong); if (! i) std::cout << wrong << "\n"; CHECK (i != nullptr); if (i) CHECK_NEAR (period (i, 60, 48000), 96, 0.05); if (auto q = loadFont (f, 0, 0, wrong)) CHECK_NEAR (play (q, 60, 127).l, 0.4, 0.02); } }
    { // in the grid: a note, its own length, an OFF, and more voices than one note had before
        auto s = with (get (0, 0)); auto p = std::make_shared<Pattern> (16); p->tracks[0].cell (0, 0) = { 60, 0, 127, 0 }; p->tracks[0].cell (4, 0).note = kOff; p->tracks[0].cell (8, 0) = { 60, 0, 127, 0 }; p->tracks[0].cell (8, 0).step.len = 2; s->patterns[0] = p; Rig r; r.e.offline = true; r.e.prepare (sr, 256); r.e.setSong (s); r.e.play(); r.run (96000, 256);
        CHECK_NEAR (r.out.getSample (0, 12000), 0.4, 0.003); CHECK (r.out.getMagnitude (0, 26000, 20000) == 0.0f); CHECK_NEAR (r.out.getSample (0, 54000), 0.4, 0.003); CHECK (r.out.getMagnitude (0, 62000, 30000) == 0.0f);
        Rig c; c.e.offline = true; c.e.prepare (sr, 256); c.e.setSong (with (get (0, 0))); for (int k = 40; k < 60; ++k) c.midi.addEvent (on (k), 0); c.run (2560, 256); CHECK_NEAR (c.out.getSample (0, 2000), 8.0, 0.05); // twenty keys, forty voices
    }

    // SFZ
    auto wav = [&] (const String& name, float v, int loopTo = 0) { juce::AudioBuffer<float> b (1, 24000); for (int i = 0; i < 24000; ++i) b.setSample (0, i, loopTo > 0 ? 0.5f * (float) std::sin (i * juce::MathConstants<double>::twoPi / 96) : v); const auto f = dir.getChildFile (name); f.getParentDirectory().createDirectory(); f.deleteFile(); std::unique_ptr<juce::OutputStream> o = f.createOutputStream(); std::unordered_map<String, String> m; if (loopTo > 0) m = { { "NumSampleLoops", "1" }, { "Loop0Start", "960" }, { "Loop0End", String (loopTo - 1) }, { "Loop0Type", "0" }, { "Loop0Identifier", "0" }, { "Loop0Fraction", "0" }, { "Loop0PlayCount", "0" }, { "MidiUnityNote", "72" } };
        if (name.endsWith (".flac")) { juce::FlacAudioFormat x; std::unique_ptr<juce::AudioFormatWriter> w (x.createWriterFor (o.get(), sr, 1, 16, {}, 0)); if (w) { o.release(); w->writeFromAudioSampleBuffer (b, 0, 24000); } } else { juce::WavAudioFormat x; juce::StringPairArray a; for (auto& [k, q] : m) a.set (k, q); std::unique_ptr<juce::AudioFormatWriter> w (x.createWriterFor (o.get(), sr, 1, 16, a, 0)); if (w) { o.release(); w->writeFromAudioSampleBuffer (b, 0, 24000); } } };
    wav ("Samples/long name 1.wav", 0.1f); wav ("Samples/two.flac", 0.2f); wav ("Samples/three.wav", 0.3f); wav ("Samples/four.wav", 0.4f); wav ("Samples/round.wav", 0, 1920);
    const auto sfz = dir.getChildFile ("kit.sfz"); dir.getChildFile ("parts").createDirectory(); dir.getChildFile ("parts/more.sfzh").replaceWithText ("<group> key=$LOW group=5 off_by=6 loop_mode=one_shot\n<region> sample=four.wav\n<group> key=50 group=6 off_by=5\n<region> sample=three.wav\n");
    sfz.replaceWithText ("// a comment <region> sample=nothing.wav\n/* another\n<region> key=1 */\n#define $LOW 48\n#define $LOWER 36\n<control> default_path=Samples\\\n<global> amp_veltrack=0 pan=-100 ampeg_release=0.01\n<master> volume=0\n<group> seq_length=2 key=c4\n<region> seq_position=1 sample=long name 1.wav\n<region> seq_position=2 sample=two.flac\n"
        "<group> key=62 <region> hivel=64 sample=three.wav <region> lovel=65 volume=-6.0206 sample=three.wav\n<region> key=$LOWER sample=four.wav tune=0 // the longer name\n<region> trigger=release key=62 sample=four.wav\n<region> locc1=64 key=62 sample=four.wav\n<region> lokey=70 hikey=90 sample=round.wav pitch_keycenter=sample\n<region> sample=gone.wav key=20\n#include \"parts/more.sfzh\"\n");
    { const auto i = loadFont (sfz, -1, -1, wrong); if (! i) std::cout << wrong << "\n"; CHECK (i != nullptr); if (i)
      {
        std::cout << "        " << i->font->says << "\n"; CHECK (i->name == "kit" && i->zones->size() == 8 && i->font->says.contains ("1 not found") && i->font->says.contains ("gone.wav")); CHECK_NEAR (play (i, 62, 30).l, 0.3, 0.002); CHECK_NEAR (play (i, 62, 100).l, 0.15, 0.002); CHECK_NEAR (play (i, 36, 100).l, 0.4, 0.002);
        CHECK_NEAR (period (i, 72, 48000), 96, 0.05); CHECK_NEAR (period (i, 84, 48000), 48, 0.05); // the loop and the root that the WAV has written in it
        Rig r; r.e.offline = true; r.e.prepare (sr, 256); r.e.setSong (with (i)); for (int k = 0; k < 4; ++k) { r.midi.addEvent (on (60), 0); r.run (2048, 256); CHECK_NEAR (r.out.getSample (0, r.pos - 100), k % 2 ? 0.2 : 0.1, 0.002); r.midi.addEvent (off (60), 0); r.run (4096, 256); CHECK (r.out.getSample (0, r.pos - 1) == 0.0f); } // taking turns
        r.midi.addEvent (on (48), 0); r.midi.addEvent (off (48), 10); r.run (2048, 256); CHECK_NEAR (r.out.getSample (0, r.pos - 1), 0.4, 0.002); r.midi.addEvent (on (50), 0); r.run (2048, 256); CHECK_NEAR (r.out.getSample (0, r.pos - 1), 0.3, 0.002); // one-shot, until the other group cuts it
      } }
    { const auto f = dir.getChildFile ("ways.sfz"); f.replaceWithText ("<global> pan=-100 sw_default=25\n<group> sw_last=24 sw_label=Long notes\n<region> sample=Samples/three.wav\n<group> sw_last=25 sw_label=Short notes\n<region> sample=Samples/four.wav\n"); const auto v = fontPresets (f, wrong); CHECK (v.size() == 2 && v[0].name == "Short notes" && v[0].program == 25 && v[1].name == "Long notes"); auto i = loadFont (f, -1, 24, wrong); CHECK (i && i->name == "Long notes"); if (i) CHECK_NEAR (play (i, 60, 127).l, 0.3, 0.002); }
    { const auto f = dir.getChildFile ("mono.sfz"); f.replaceWithText ("<region> sample=Samples/four.wav"); if (auto i = loadFont (f, -1, -1, wrong)) { const auto t = play (i, 60, 127); CHECK_NEAR (t.l, 0.4 * half, 0.002); CHECK_NEAR (t.r, 0.4 * half, 0.002); } dir.getChildFile ("round.sfz").replaceWithText ("#include \"round.sfz\"\n"); CHECK (loadFont (dir.getChildFile ("round.sfz"), -1, -1, wrong) == nullptr && wrong.isNotEmpty()); }

    { // a song keeps the path, and finds the file again
        auto s = with (get (0, 0)); s->instruments.push_back (loadFont (sfz, -1, -1, wrong)); auto saved = [] (const Song& x) { juce::MemoryOutputStream o; saveSong (x, o); std::cout << "        saved size " << o.getDataSize() << "\n"; return o.getMemoryBlock(); }; auto opened = [] (const juce::MemoryBlock& m) { juce::MemoryInputStream in (m, false); return loadSong (in); };
        const auto m = saved (*s); CHECK (m.getSize() < 20000); auto t = opened (m); CHECK (t && t->instruments[0]->font && t->instruments[0]->zones == s->instruments[0]->zones && t->instruments[1]->zones->size() == 8 && missingFonts (*t).isEmpty());
        const auto away = dir.getChildFile ("elsewhere"); away.createDirectory(); const auto moved = away.getChildFile (sf2.getFileName()); CHECK (sf2.moveFileTo (moved)); t = opened (m); CHECK (t && t->instruments[0]->font->missing && t->instruments[0]->zones->empty() && t->instruments[0]->name == "Pair" && missingFonts (*t) == juce::StringArray (sf2.getFullPathName())); CHECK (play (t->instruments[0], 60, 127).l == 0.0f);
        auto again = opened (saved (*t)); CHECK (again->instruments[0]->font->file == sf2.getFullPathName() && again->instruments[0]->font->preset == "Pair"); // saved while it was gone: nothing is forgotten
        CHECK (mendFonts (*t, dir) == 1 && mendFonts (*t, away) == 0 && ! t->instruments[0]->font->missing && t->instruments[0]->font->file == moved.getFullPathName()); CHECK_NEAR (play (t->instruments[0], 60, 127).l, 0.4, 0.002); const auto other = away.getChildFile ("renamed.sf2"); moved.moveFileTo (other); CHECK (mendFonts (*again, dir, sf2.getFullPathName(), other) == 0); CHECK_NEAR (play (again->instruments[0], 60, 127).r, 0.2, 0.002); other.moveFileTo (sf2);
        again->instruments[0] = std::make_shared<Instrument> (*again->instruments[0]); restoreFont (const_cast<Instrument&> (*again->instruments[0]), { "C:\\Sounds\\Old piano.sf2", "Grand", 0, 0, {}, false }); CHECK (again->instruments[0]->font->missing && fileNameOf (again->instruments[0]->font->file) == "Old piano.sf2");
    }
    { // damaged files do no harm
        juce::MemoryBlock good; write (dir.getChildFile ("tiny.sf2"), { sine (96, 2400), level (0.2f, 200) }, { { "a", { { { gModes, 1 }, { gSample, 0 } }, { { gSample, 1 } } } } }, { { "a", 0, 0, { { { gInst, 0 } } } } }).loadFileAsData (good); const auto text = sfz.loadFileAsString(); juce::Random rnd (5); const auto f = dir.getChildFile ("bad.sf2"), g = dir.getChildFile ("bad.sfz"); int fine = 0; Rig r; r.e.offline = true; r.e.prepare (sr, 256);
        for (int i = 0; i < 1500; ++i)
        {
            auto m = good; const int tail = 5000 < (int) m.getSize() ? 0 : 0; for (int k = 0; k < 4; ++k) { const int at = rnd.nextBool() ? (int) m.getSize() - 1 - rnd.nextInt (500) : tail + rnd.nextInt (60); m[at] = (char) rnd.nextInt (256); } if (rnd.nextInt (8) == 0) m.setSize ((size_t) rnd.nextInt ((int) m.getSize())); f.replaceWithData (m.getData(), m.getSize()); const auto v = fontPresets (f, wrong); InstPtr x; for (auto& q : v) if (! x) x = loadFont (f, q.bank, q.program, wrong); if (! x && i % 5 == 0) { auto s = text; for (int k = 0; k < 6; ++k) { const int at = rnd.nextInt (s.length()); s = s.substring (0, at) + String::charToString ((juce::juce_wchar) (32 + rnd.nextInt (94))) + s.substring (at + rnd.nextInt (4)); } g.replaceWithText (s); x = loadFont (g, -1, -1, wrong); }
            if (! x) continue; ++fine; r.e.setSong (with (x)); r.pos = 0; for (int n : { 36, 48, 60, 72 }) r.midi.addEvent (on (n, 1 + rnd.nextInt (127)), 0); r.run (2048, 256); for (int n : { 36, 48, 60, 72 }) r.midi.addEvent (off (n), 0); r.run (512, 256); if (! std::isfinite (r.out.getMagnitude (0, 2560))) { CHECK (false); break; }
        }
        std::cout << "        " << fine << " of 1500 damaged files still played\n"; CHECK (fine > 100);
    }
    dir.deleteRecursively();
}
// The same sound from memory and from disk.
static void testStreams()
{
    using juce::File; using juce::String; std::cout << "From disk\n"; const double sr = 48000; const auto dir = File::createTempFile ("disk"); dir.createDirectory(); String wrong; const int n = 12 * 44100;
    juce::AudioBuffer<float> b (2, n); for (int i = 0; i < n; ++i) { const double t = i / 44100.0; b.setSample (0, i, (float) (0.4 * std::sin (t * 700) + 0.3 * std::sin (t * t * 90))); b.setSample (1, i, (float) (0.5 * std::sin (t * 1100 + 1))); } const auto f = dir.getChildFile ("long.wav"); writeWav (f, b, 44100, 24);
    auto on = [] (int k, int v = 127) { return juce::MidiMessage::noteOn (1, k, (juce::uint8) v); }; auto play = [&] (const Instrument& x, int note, int vel, int frames, int let) { auto s = base (nullptr); s->instruments = { std::make_shared<Instrument> (x) }; Rig r; r.e.offline = true; r.e.prepare (sr, 256); r.e.setSong (s); r.midi.addEvent (on (note, vel), 0); r.run (let, 256); r.midi.addEvent (juce::MidiMessage::noteOff (1, note), 0); r.run (frames - let, 256); return r.out; };
    auto same = [&] (const char* what, Instrument x, int note, int vel = 127) { x.sample = loadAudioFile (f); auto y = x; if (! toDisk (y, {}, wrong)) { std::cout << wrong << "\n"; CHECK (false); return; } CHECK (y.font->file == f.getFullPathName() && ! y.sample && y.zones->at (0).sample->stream != nullptr); const int all = 480000 / 256 * 256, let = 384000 / 256 * 256; const auto p = play (x, note, vel, all, let), q = play (y, note, vel, all, let); int off = 0; float loud = 0; for (int i = 0; i < all; ++i) for (int c = 0; c < 2; ++c) { off += std::abs (p.getSample (c, i) - q.getSample (c, i)) > 0.002f; loud = std::max (loud, std::abs (q.getSample (c, i))); } std::cout << "        " << what << ": " << off << " of " << all * 2 << " differ\n"; CHECK (off < 600 && loud > 0.1f); };
    Instrument i; i.gain = 1; i.name = "long"; same ("plain", i, 60); same ("higher, softer", i, 75, 60); same ("lower", i, 43); { auto x = i; x.oneShot = false; x.attack = 0.3f; x.decay = 1; x.sustain = 0.4f; x.release = 0.5f; x.fine = 30; same ("envelope", x, 62); } { auto x = i; x.start = 0.3; x.end = 0.6; same ("a part", x, 60); } { auto x = i; x.reverse = true; same ("backwards", x, 64); }
    { auto x = i; x.loop = loopForward; x.loopStart = 0.1; x.loopEnd = 0.3; same ("loop", x, 67); x.loop = loopPingPong; same ("ping-pong", x, 67); x.loopStart = 0.02; x.loopEnd = 0.06; same ("a loop that is in memory", x, 60); }
    { // changed, so it is written to a file of its own; and back
        auto x = i; auto d = std::make_shared<SampleData> (*loadAudioFile (f)); d->audio.applyGain (0.5f); x.sample = d; x.name = "test sound for Twinlane"; auto y = x; CHECK (toDisk (y, {}, wrong) && y.font->file != f.getFullPathName() && File (y.font->file).existsAsFile()); auto s = base (nullptr); s->instruments = { std::make_shared<Instrument> (y) }; juce::MemoryOutputStream o; saveSong (*s, o); CHECK (o.getDataSize() < 20000); juce::MemoryInputStream in (o.getData(), o.getDataSize(), false); const auto t = loadSong (in); CHECK (t && t->instruments[0]->font && t->instruments[0]->font->onDisk() && t->instruments[0]->zones->size() == 1);
        CHECK (toMemory (y, wrong) && y.sample && y.sample->length() == n && ! y.font && y.sample->audio.getSample (0, 99999) == d->audio.getSample (0, 99999)); if (t && t->instruments[0]->font) File (t->instruments[0]->font->file).deleteFile();
    }
    const auto packed = dir.getChildFile ("long.flac"); { juce::FlacAudioFormat x; std::unique_ptr<juce::AudioFormatWriter> w (x.createWriterFor (packed.createOutputStream().release(), 44100, 2, 24, {}, 5)); w->writeFromAudioSampleBuffer (b, 0, n); }
    for (auto& file : { f, packed }) // live, at the speed of a sound card: thirty notes at once and no gap
    {
        auto y = i; y.sample = loadAudioFile (file); toDisk (y, {}, wrong); auto s = base (nullptr); s->instruments = { std::make_shared<Instrument> (y) }; Rig r; r.e.prepare (sr, 256); r.e.setSong (s); for (int k = 45; k < 75; ++k) r.midi.addEvent (on (k), 0); const auto t0 = juce::Time::getMillisecondCounterHiRes(); for (int k = 0; k < 750; ++k) { r.run (256, 256); const double ahead = (k + 1) * 256 / 48.0 - (juce::Time::getMillisecondCounterHiRes() - t0); if (ahead > 1) juce::Thread::sleep ((int) ahead); }
        const int gaps = r.e.gapsFromDisk(); std::cout << "        " << gaps << " gaps live\n"; CHECK (gaps == 0); int quiet = 0, most = 0; for (int k = 1000; k < 190000; ++k) { quiet = std::abs (r.out.getSample (0, k)) < 1.0e-6f ? quiet + 1 : 0; most = std::max (most, quiet); } CHECK (most < 20);
    }
    { auto y = i; y.sample = loadAudioFile (f); toDisk (y, {}, wrong); f.deleteFile(); const auto p = play (y, 60, 127, 240128, 200192); CHECK (p.getMagnitude (0, 0, 40000) > 0.1f && p.getMagnitude (0, 100000, 100000) == 0.0f); } // the file goes while it is in use: it ends, and nothing hangs
    { // instruments too big for memory: the same tests again with next to none allowed
        auto& most = fontsInMemory(); const auto was = std::exchange (most, 1); testFonts(); most = was;
    }
    dir.deleteRecursively();
}
// --font file: its presets. --font file bank preset note velocity out.wav: two seconds held and one let go.
static int hearFont (int argc, char** argv)
{
    const juce::File f (argv[2]); juce::String wrong; if (argc < 8) { for (auto& x : fontPresets (f, wrong)) std::cout << x.bank << "\t" << x.program << "\t" << x.name << "\n"; std::cout << wrong << "\n"; return wrong.isNotEmpty(); }
    const auto t0 = juce::Time::getMillisecondCounterHiRes(); auto i = loadFont (f, juce::String (argv[3]).getIntValue(), juce::String (argv[4]).getIntValue(), wrong); if (! i) { std::cout << wrong << "\n"; return 1; } std::cout << i->name << ": " << i->font->says << ", " << i->zones->size() << " zones, " << (int) (juce::Time::getMillisecondCounterHiRes() - t0) << " ms\n";
    auto s = base (nullptr); auto x = std::make_shared<Instrument> (*i); x->gain = 1; s->instruments = { x }; Rig r; r.e.offline = true; r.e.prepare (48000, 256); r.e.setSong (s); const int note = juce::String (argv[5]).getIntValue(); r.midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) juce::String (argv[6]).getIntValue()), 0); r.run (96000, 256); r.midi.addEvent (juce::MidiMessage::noteOff (1, note), 0); r.run (48000, 256);
    juce::AudioBuffer<float> b (2, 144000); for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, r.out, c, 0, 144000); return writeWav (juce::File (argv[7]), b, 48000, 24) ? 0 : 1;
}
// --allfonts folder: loads every instrument in it and plays a few of its keys.
static int sweepFonts (const juce::File& dir)
{
    int all = 0, bad = 0, silent = 0; double slowest = 0; juce::int64 most = 0; auto files = dir.findChildFiles (juce::File::findFiles, true, kFonts); files.sort();
    for (auto& f : files)
    {
        juce::String wrong; const auto ways = fontPresets (f, wrong); if (ways.empty()) { std::cout << "BAD  " << f.getFileName() << ": " << wrong << "\n"; ++bad; continue; }
        for (auto& w : ways)
        {
            ++all; const auto t0 = juce::Time::getMillisecondCounterHiRes(); const auto i = loadFont (f, w.bank, w.program, wrong); const double ms = juce::Time::getMillisecondCounterHiRes() - t0; if (! i) { std::cout << "BAD  " << f.getFileName() << " / " << w.name << ": " << wrong << "\n"; ++bad; continue; }
            slowest = std::max (slowest, ms); juce::int64 mem = 0; std::map<const SampleData*, bool> seen; for (auto& z : *i->zones) if (! std::exchange (seen[z.sample.get()], true)) mem += (juce::int64) z.sample->length() * z.sample->audio.getNumChannels() * 4; most = std::max (most, mem);
            auto s = base (nullptr); s->instruments = { i }; int mute = 0, tried = 0; float peak = 0; for (size_t k = 0; k < i->zones->size(); k += std::max<size_t> (1, i->zones->size() / 4)) { const auto& z = (*i->zones)[k]; Rig r; r.e.offline = true; r.e.prepare (48000, 256); r.e.setSong (s); r.midi.addEvent (juce::MidiMessage::noteOn (1, juce::jlimit (0, 127, (std::max (0, z.lo) + z.hi) / 2), (juce::uint8) juce::jlimit (1, 127, (z.loVel + z.hiVel) / 2)), 0); r.run (72192, 256); const float m = r.out.getMagnitude (0, 0, 72000); peak = std::max (peak, m); mute += m < 1.0e-4f; ++tried; }
            silent += mute > 0; std::cout << (mute ? "MUTE " : "     ") << f.getFileNameWithoutExtension() << (ways.size() > 1 ? " / " + w.name : juce::String()) << ": " << i->font->says << ", " << (int) ms << " ms, peak " << juce::String (peak, 2) << (mute ? ", " + juce::String (mute) + " of " + juce::String (tried) + " keys silent" : juce::String()) << "\n";
        }
    }
    std::cout << all << " instruments, " << bad << " bad, " << silent << " with silent keys. Slowest " << (int) slowest << " ms, most memory " << most / 1048576 << " MB\n"; return bad;
}
