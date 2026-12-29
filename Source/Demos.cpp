#include "Score.h"
#include "Kits.h"
#include "Synth.h"
#include "Effects.h"
#include "Writer.h"
#include "ProjectIO.h"
#include <BinaryData.h>

// The demo songs and the games. Most are project files in Demos/, written by Tests/Songs.cpp and Tests/MakeGames.cpp. Nothing here comes from a recording: every sound is a synth, code, the built-in kit and piano, or made below.
namespace tl
{
using juce::String;
namespace
{
FxSlot& addFx (Song& s, int t, int c, int type) { auto& ch = s.chain (t, c); ch.push_back (makeFx (type, s.newFx (type))); return ch.back(); }

// Two bars of drums at 160, played by nobody: a short kick, a ringing snare, ghost notes and a ride, squashed together in a small room.
SamplePtr makeBreak()
{
    constexpr double sr = 48000, beat = sr * 60 / 160; const int n = (int) (beat * 8); std::vector<float> x ((size_t) n, 0.0f), room ((size_t) n, 0.0f); juce::Random r (160); const double pi2 = juce::MathConstants<double>::twoPi;
    auto at = [&] (double step) { return (int) (step * beat / 4); };
    auto kick = [&] (double step, float g) { double ph = 0; for (int i = 0, a = at (step); i < 12000 && a + i < n; ++i) { const double t = i / sr; ph += pi2 * (52 + 130 * std::exp (-t * 55)) / sr; x[(size_t) (a + i)] += g * (float) (std::sin (ph) * std::exp (-t * 15) + 0.35 * std::exp (-t * 900) * (r.nextDouble() * 2 - 1)); } };
    auto snare = [&] (double step, float g, double tail) { float lo = 0, bp = 0; for (int i = 0, a = at (step); i < 14000 && a + i < n; ++i) { const double t = i / sr; const float w = r.nextFloat() * 2 - 1; const float f = 0.42f; lo += f * bp; bp += f * (w - lo - 0.7f * bp); x[(size_t) (a + i)] += g * (float) (0.55 * bp * std::exp (-t * tail) + 0.5 * std::sin (pi2 * 196 * t) * std::exp (-t * 24) + 0.28 * std::sin (pi2 * 331 * t) * std::exp (-t * 32)); } };
    auto ride = [&] (double step, float g, double tail) { float last = 0, hp = 0; for (int i = 0, a = at (step); i < 16000 && a + i < n; ++i) { const double t = i / sr; double m = 0; for (double f : { 3170.0, 4211.0, 5437.0, 6803.0, 8219.0 }) m += std::sin (pi2 * f * t + 2 * std::sin (pi2 * f * 0.71 * t)); const float v = (float) (m * 0.12) + 0.35f * (r.nextFloat() * 2 - 1); hp = 0.72f * (hp + v - last); last = v; x[(size_t) (a + i)] += g * hp * (float) std::exp (-t * tail); } };
    for (double k : { 0.0, 3.0, 10.0, 16.0, 22.0, 26.0, 27.0 }) kick (k, k == 3 || k == 27 ? 0.65f : 0.95f);
    for (double k : { 4.0, 12.0, 20.0, 29.0 }) snare (k, 0.9f, 13); for (double k : { 7.0, 9.0, 15.0, 23.06, 25.0, 31.0 }) snare (k, 0.2f, 34);
    for (int k = 0; k < 16; ++k) ride (k * 2 + (k % 2 ? 0.05 : 0), k == 13 ? 0.55f : k % 2 ? 0.2f : 0.34f, k == 13 ? 5 : 16);
    const int d[] = { 1009, 1423, 1801, 2203 }; for (int k : d) { std::vector<float> c ((size_t) n, 0.0f); float damp = 0; for (int i = 0; i < n * 2; ++i) { const size_t q = (size_t) (i % n), b = (size_t) ((i % n - k + n) % n); damp += 0.5f * (c[b] - damp); c[q] = x[q] * 0.25f + damp * 0.72f; } for (size_t i = 0; i < room.size(); ++i) room[i] += c[i]; } // twice round, so the end runs into the beginning
    auto s = std::make_shared<SampleData>(); s->rate = sr; s->name = "Chopper"; s->audio.setSize (2, n); for (int i = 0; i < n; ++i) { const float w = room[(size_t) i] * 0.14f, w2 = room[(size_t) ((i + n - 331) % n)] * 0.14f, m = x[(size_t) i]; s->audio.setSample (0, i, std::tanh (1.7f * (m + w)) * 0.8f); s->audio.setSample (1, i, std::tanh (1.7f * (m + w2)) * 0.8f); } s->buildPeaks(); return s;
}


std::pair<const char*, int> packed (const String& file) { for (int i = 0; i < BinaryData::namedResourceListSize; ++i) if (file == BinaryData::originalFilenames[i]) { int n = 0; const char* d = BinaryData::getNamedResource (BinaryData::namedResourceList[i], n); return { d, n }; } return { nullptr, 0 }; }
std::shared_ptr<Song> song (const String& name) { const auto [d, n] = packed (name + ".twinlane"); if (! d) return nullptr; juce::MemoryInputStream in (d, (size_t) n, false); return loadSong (in); }

// ---- Peace Love Music: quiet, and drawn. The high part is three pictures made into sound; a spectrogram shows them. Everything else stays below them, so as not to scribble on the drawing.
std::shared_ptr<Song> drawn()
{
    auto s = std::make_shared<Song>(); s->layout.clear(); s->bpm = 60; s->lpb = 4; s->sheet.title = "Peace Love Music"; s->sheet.composer = "Twinlane demo"; enum { pic, pic2, deep, bows, ground }; enum { peace, ecaep, craig, claude };
    auto picture = [] (const char* file, const char* name, bool back = false) { const auto [d, n] = packed (file); auto i = std::make_shared<Instrument> (*makeInstrument (soundFromPicture (juce::ImageFileFormat::loadFrom (d, (size_t) n), name))); i->name = back ? String (name) + ", backwards" : String (name); i->oneShot = true; i->reverse = back; return i; };
    s->instruments = { picture ("peace.png", "PEACE LOVE MUSIC"), nullptr, picture ("craig.png", "CRAIG and a guitar"), picture ("claude.png", "CLAUDE and a laptop") }; { auto b = std::make_shared<Instrument> (*s->instruments[peace]); b->reverse = true; b->name = "PEACE LOVE MUSIC, backwards"; s->instruments[ecaep] = b; }
    const char* names[] = { "Drawings", "Drawings 2", "Deep bells", "Bows", "Ground" }; const float level[] = { 0.62f, 0.62f, 0.7f, 0.7f, 0.7f }; for (int t = 0; t < 5; ++t) { s->layout.push_back (t); auto& x = s->tracks[(size_t) t]; x.name = names[t]; x.params[pVolume] = level[t]; x.cols = 1; }
    auto pat = [] (int n) { return std::make_shared<Pattern> (n); }; auto in = pat (48), forth = pat (76), back = pat (76), you = pat (48), me = pat (48), both = pat (96), out = pat (48); auto put = [] (std::shared_ptr<Pattern>& p, int t, int line, int inst) { p->tracks[(size_t) t].cell (line, 0) = { 60, inst, 100, 0 }; };
    put (forth, pic, 1, peace); put (back, pic, 1, ecaep); put (you, pic, 1, craig); put (me, pic2, 1, claude); put (both, pic, 1, craig); put (both, pic2, 47, claude);
    for (int t : { ground, deep, bows }) in->tracks[(size_t) t].setCode (t == ground ? 0 : t == deep ? 16 : 32, 0); out->tracks[deep].setCode (16, -1); out->tracks[bows].setCode (24, -1); out->tracks[ground].setCode (44, -1);
    s->patterns = { in, forth, back, you, me, both, out }; s->order = { 0, 1, 2, 3, 4, 5, 6 };
    auto say = [&] (int t, const char* lang, const char* text) { s->tracks[(size_t) t].code.lang[0] = lang; s->tracks[(size_t) t].code.text[0] = String (text).trimStart(); };
    say (ground, "", R"SC(
// ground
// A low D and what lives in it. It stays under 400 Hz: the pictures begin above that.
{
	var f = 36.708 * [1, 2, 3, 4, 6];
	var sig = f.collect { |x, i| SinOsc.ar(x * LFNoise2.kr(0.2).range(0.998, 1.002), 0, LFNoise2.kr(0.13 + (i * 0.03)).range(0.05, 0.3) / (i + 1)) };
	sig = Splay.ar(sig, 0.8) + (LPF.ar(BrownNoise.ar(0.5 ! 2), LFNoise2.kr(0.1).exprange(60, 260)) * LFNoise2.kr(0.17).range(0, 0.12));
	LPF.ar(sig, 380) * 0.55 * Line.kr(0, 1, 5)
}
)SC");
    say (deep, "ck", R"CK(
// deep bells
// One every few beats, from a scale with no wrong notes, and never higher than the drawings.
[50, 52, 54, 57, 59, 62] @=> int scale[];
[2.0, 3.0, 4.0, 1.0, 6.0] @=> float wait[];
SinOsc m => SinOsc s => ADSR e => JCRev r => dac;  2 => s.sync;  0.22 => s.gain;  0.12 => r.mix;
e.set(8::ms, 2600::ms, 0, 10::ms);
while (true)
{
    TL.sync(1);
    Std.mtof(scale[Math.random2(0, 5)] - 12 * Math.random2(0, 1)) => s.freq;
    s.freq() * 1.5 => m.freq;  s.freq() * 0.35 => m.gain;
    e.keyOn();
    wait[Math.random2(0, 4)] * TL.beat() * 0.98 => now;
}
)CK");
    say (bows, "cs", R"CS(
; bows
; Two notes at a time, eight beats long, one leaning on the next.
instr clock
  kstep = int(chnget:k("beat") / 4 + 0.001) % 6
  if changed2(kstep) == 1 then
    klow = (kstep == 0 ? 38 : (kstep == 1 ? 45 : (kstep == 2 ? 43 : (kstep == 3 ? 42 : (kstep == 4 ? 47 : 45)))))
    schedulek("bow", 0, 7, klow, 0.3)
    schedulek("bow", 0.6, 7, klow + 7, 0.7)
  endif
endin
instr bow
  kamp = linsegr:k(0, 3, 0.05, p3 - 5.5, 0.05, 2.5, 0, 1, 0)
  asig = vco2(kamp, cpsmidinn(p4) * (1 + poscil:k(0.003, 4.4 + p5))) + vco2(kamp, cpsmidinn(p4) * 1.003)
  asig = butterlp(butterlp(asig, 330), 420)
  aL, aR pan2 asig, p5
  outs aL, aR
endin
schedule("clock", 0, -1)
)CS");
    addFx (*s, pic, 0, fxReverb).v[kMix] = 0.08f; addFx (*s, pic2, 0, fxReverb).v[kMix] = 0.08f; addFx (*s, 0, kMasterChain, fxLimit); return s;
}
} // namespace

SamplePtr demoBreak() { return makeBreak(); }
const juce::StringArray& demoNames() { static const juce::StringArray n { "Four Minds: four languages play together", "Glass Teeth: breakcore", "Thirteen Stairs: a prog band, for the sheet music", "Peace Love Music: ambient, with pictures in the sound" }; return n; }
std::shared_ptr<Song> demoSong (int k) { return k == 3 ? drawn() : song (demoNames()[k].upToFirstOccurrenceOf (":", false, false)); }
const juce::StringArray& gameNames() { static const juce::StringArray n { "Bell or Duck", "Follow Me", "Keep the Beat", "Higher or Lower", "Spirit Sound" }; return n; }
std::shared_ptr<Song> gameSong (int k) { return song (gameNames()[k]); }
} // namespace tl
