// The example songs in Examples/. They are ordinary project files, not part of the program: "TwinlaneTests --songs Examples" writes them again.
#include "../Source/Writer.h"
#include "../Source/Effects.h"
#include "../Source/NoteFx.h"
#include "../Source/ProjectIO.h"
#include "../Source/Engine.h"
#include "../Source/Kits.h"
#include "../Source/Score.h"
#include "../Source/SynthText.h"
#include <iostream>
using namespace tl;
using juce::String;

static FxSlot& fx (Song& s, int t, int c, int type, std::initializer_list<std::pair<int, float>> v = {}) { auto& ch = s.chain (t, c); ch.push_back (makeFx (type, s.newFx (type))); for (auto& x : v) ch.back().v[(size_t) x.first] = x.second; return ch.back(); }
static float one (int k, int n) { return ((float) k + 0.5f) / (float) n; }
static InstPtr synth (const char* name, const char* text) { auto i = std::make_shared<Instrument> (*makeSynth (13)); SynthPatch p; String e; if (! patchFromText (*i->synth, text, p, e)) std::cout << "  " << name << ": " << e << "\n"; i->synth = std::make_shared<SynthPatch> (p); i->name = name; return i; }
static InstPtr preset (int k, const char* name) { auto i = std::make_shared<Instrument> (*makeSynth (k)); i->name = name; return i; }
static void track (Song& s, int t, const char* name, float level, float pan = 0.5f, int cols = 1) { s.layout.push_back (t); auto& x = s.tracks[(size_t) t]; x.name = name; x.params[pVolume] = level; x.params[pPan] = pan; x.cols = cols; x.overflow = ovSend; }
static std::shared_ptr<Song> blank (double bpm, const char* title) { auto s = std::make_shared<Song>(); s->layout.clear(); s->bpm = bpm; s->lpb = 4; s->sheet.title = title; s->sheet.composer = "Twinlane example"; return s; }
static void hits (Pattern& p, int t, int line, const String& text, const String& names, std::initializer_list<std::pair<int, int>> what) // a letter for each sound: its instrument and note
{
    for (int i = 0; i < text.length(); ++i) { const int k = names.indexOfChar (juce::CharacterFunctions::toLowerCase (text[i])); if (k < 0 || line + i >= p.lines) continue; const auto w = what.begin()[k]; p.tracks[(size_t) t].cell (line + i, 0) = { w.second, w.first, juce::CharacterFunctions::isUpperCase (text[i]) ? 124 : 84, 0 }; }
}
static void cmd (Pattern& p, int t, int line, char c, int v) { auto& f = p.tracks[(size_t) t].fx[(size_t) line]; if (f.cmd == 0) { f.cmd = c; f.val = v; } else { f.cmd2 = c; f.val2 = v; } }
static void pump (Pattern& p, int t, float level, float down) { Curve c; for (int l = 0; l < p.lines; l += 4) { c.push_back ({ (double) l, level * down }); c.push_back ({ l + 2.4, level }); c.push_back ({ l + 3.95, level }); } p.tracks[(size_t) t].curves[pVolume] = c; } // ducks under every beat
static void ceiling (Song& s) { fx (s, 0, kMasterChain, fxLimit); }

// ---- Save Point: chiptune. Four voices as in an old console, chords as one-note arps, and code for what no console had room for.
static std::shared_ptr<Song> chip()
{
    auto s = blank (150, "Save Point"); enum { lead, echo, arp, bass, drums, code }; enum { sq25, sq12, sq50, tri, kick, snare, hat };
    const char* pulse = "keys: voices mono\nosc: shape square, width %\nenv: attack 0.5 ms, decay 400 ms, sustain 55%, release 25 ms\nvca: level 0%\n  vca.in = osc\n  vca.cv = env\nout: level 50%, velocity 90%\n  out.in = vca";
    auto wide = [&] (const char* name, const char* w) { return synth (name, String (pulse).replace ("%\nenv", String (w) + "%\nenv").toRawUTF8()); };
    s->instruments = { wide ("Pulse 25", "25"), wide ("Pulse 12", "12"), wide ("Pulse 50", "50"),
        synth ("Triangle", "keys: voices mono\nosc: shape triangle\nenv: attack 0.5 ms, decay 100 ms, sustain 100%, release 15 ms\nvca: level 0%\n  vca.in = osc\n  vca.cv = env\nout: level 85%, velocity 40%\n  out.in = vca"),
        synth ("Chip kick", "keys: voices mono\nosc: shape triangle, octave -2\n  osc.pitch = env2 90%\nenv1: attack 0.5 ms, decay 170 ms, sustain 0%, release 60 ms\nenv2: attack 0.5 ms, decay 60 ms, sustain 0%, release 50 ms\nvca: level 0%\n  vca.in = osc\n  vca.cv = env1\nout: level 95%, velocity 70%\n  out.in = vca"),
        synth ("Chip snare", "keys: voices mono\nnoise: colour 10%\nenv: attack 0.5 ms, decay 130 ms, sustain 0%, release 60 ms\nvca: level 0%\n  vca.in = noise\n  vca.cv = env\nout: level 62%, velocity 90%\n  out.in = vca"),
        synth ("Chip hat", "keys: voices mono\nnoise: colour 0%\nenv: attack 0.5 ms, decay 28 ms, sustain 0%, release 15 ms\nvca: level 0%\n  vca.in = noise\n  vca.cv = env\nout: level 42%, velocity 90%\n  out.in = vca") };
    track (*s, lead, "Lead", 0.6f, 0.46f); track (*s, echo, "Second", 0.62f, 0.7f); track (*s, arp, "Chords", 0.5f, 0.28f); track (*s, bass, "Triangle", 0.42f); track (*s, drums, "Noise", 0.7f); track (*s, code, "Code", 0.7f);
    auto pat = [&] { return std::make_shared<Pattern> (64); }; auto intro = pat(), a = pat(), a2 = pat(), b = pat(), fall = pat(), end = pat();
    const std::initializer_list<std::pair<int, int>> kit { { kick, 60 }, { snare, 60 }, { hat, 60 } };
    struct Ch { const char* n; int kind; }; auto chords = [&] (Pattern& p, std::initializer_list<Ch> c) { int l = 0; for (auto& x : c) { for (int k = 0; k < 16; ++k) { if (k % 4 == 0) p.tracks[arp].cell (l + k, 0) = { Writer::note (x.n), sq50, k == 0 ? 112 : 88, 0 }; cmd (p, arp, l + k, 'A', x.kind); } l += 16; } };
    auto low = [&] (Pattern& p, const char* t) { Writer { p }.notes (bass, tri, 0, 2, t); }; auto beat = [&] (Pattern& p, const char* one1, const char* two) { for (int l = 0; l < 64; l += 32) { hits (p, drums, l, one1, "ksh", kit); hits (p, drums, l + 16, two, "ksh", kit); } };
    const char* bassA = "a2' a2 a3 a2 a2 a3 a2 a3  f2' f2 f3 f2 f2 f3 f2 f3  c3' c3 c4 c3 c3 c4 g2 g3  g2' g2 g3 g2 g2 g3 b2 g3";
    const char* tune = "a4' . c5 e5 . d5 c5 .  a4' . c5 f5 . e5 d5 c5  g4' . c5 e5 . g5 e5 .  d5' . b4 g4 . b4 d5 =";
    { chords (*intro, { { "a3", 0x37 }, { "f3", 0x47 }, { "c4", 0x47 }, { "g3", 0x47 } }); for (int l = 32; l < 64; l += 4) hits (*intro, drums, l, "h.hh", "ksh", kit); hits (*intro, drums, 56, "S.SSsSSS", "ksh", kit); cmd (*intro, drums, 63, 'R', 4); intro->tracks[code].setCode (0, 0); }
    { chords (*a, { { "a3", 0x37 }, { "f3", 0x47 }, { "c4", 0x47 }, { "g3", 0x47 } }); low (*a, bassA); beat (*a, "K.h.S.h.k.K.S.hh", "K.h.S.k.h.K.S.sh"); Writer { *a }.notes (lead, sq25, 0, 2, tune, 108); for (int l : { 8, 40 }) cmd (*a, lead, l, 'V', 0x64); a->tracks[code].setCode (0, -1); a->tracks[code].setCode (48, 1); }
    { chords (*a2, { { "a3", 0x37 }, { "f3", 0x47 }, { "c4", 0x47 }, { "g3", 0x47 } }); low (*a2, bassA); beat (*a2, "K.hhS.h.kkK.S.hh", "K.hhS.k.hkK.SsSS"); cmd (*a2, drums, 63, 'R', 3); cmd (*a2, drums, 31, 'R', 3);
      Writer { *a2 }.notes (lead, sq25, 0, 2, "a5' . g5 e5 . g5 a5 .  c6' . a5 f5 . g5 a5 .  g5' . e5 c5 . e5 g5 .  b5' . a5 g5 . d5 g5 b5", 108); Writer { *a2 }.notes (echo, sq12, 0, 2, "e5 . . c5 . e5 . .  a5 . . c5 . c5 . .  e5 . . g4 . g4 . .  g5 . . d5 . b4 . .", 92); for (int l : { 8, 24, 40 }) cmd (*a2, lead, l + 4, 'V', 0x65); a2->tracks[code].setCode (0, 0); a2->tracks[code].setCode (32, 1); }
    { chords (*b, { { "d4", 0x37 }, { "e4", 0x37 }, { "f4", 0x47 }, { "g4", 0x47 } }); low (*b, "d3' . d3 d2 . d3 a2 d3  e3' . e3 e2 . e3 b2 e3  f3' . f3 f2 . f3 c3 f3  g3' . g3 g2 . g3 g2 b2"); beat (*b, "K..kS..hK.k.S..h", "K..kS..hKkk.S.ss");
      Writer { *b }.notes (lead, sq25, 0, 2, "d5' . . . f5 . a5 .  g5' . . . e5 . b4 .  c5' . . a5 . . g5 f5  g5' . . . b5 . d6 .", 108); for (int l : { 2, 3, 4, 5, 18, 19, 20, 21, 50, 51, 52, 53 }) cmd (*b, lead, l, 'V', 0x65); cmd (*b, lead, 60, 'G', 0x40); Writer { *b }.notes (echo, sq12, 0, 2, "a4 d5 a4 f4 a4 d5 a4 f4  b4 e5 b4 g4 b4 e5 b4 g4  a4 c5 a4 f4 a4 c5 a4 f4  b4 d5 b4 g4 b4 d5 g5 b5", 80); b->tracks[code].setCode (0, 2); }
    { low (*fall, "a2' . . . . . . =  f2' . . . . . . =  d2' . . . . . . =  e2' . . . e2 . e3 e2"); for (int l = 0; l < 64; l += 16) hits (*fall, drums, l, l < 32 ? "k.......s......." : "k...h...s...h.hh", "ksh", kit); hits (*fall, drums, 56, "ssssSSSS", "ksh", kit); for (int l = 60; l < 64; ++l) cmd (*fall, drums, l, 'R', l - 58);
      Writer { *fall }.notes (echo, sq12, 32, 2, "d5 . f5 . a5 . f5 .  e5 . g#5 . b5 . d6 .", 84); for (int l = 32; l < 64; ++l) if (l % 4 > 1) cmd (*fall, echo, l, 'T', 0x8a); fall->tracks[code].setCode (0, 3); fall->tracks[code].setCode (32, 2); }
    { Writer w { *end }; w.notes (lead, sq25, 0, 2, "a5' g5 e5 c5 a4 . . .  = . . .", 108); w.notes (bass, tri, 0, 2, "a2' . a2 . a1 . . . ="); for (int k = 0; k < 16; ++k) { if (k == 0) end->tracks[arp].cell (0, 0) = { 57, sq50, 112, 0 }; cmd (*end, arp, k, 'A', 0x37); if (k > 7) cmd (*end, arp, k, 'O', 0x20); } end->tracks[arp].cell (17, 0).note = kOff; hits (*end, drums, 0, "K...S...K", "ksh", kit); end->tracks[code].setCode (0, 1); end->tracks[code].setCode (16, -1); }
    s->patterns = { intro, a, a2, b, fall, end }; s->order = { 0, 1, 2, 3, 1, 4, 2, 3, 2, 5 };
    fx (*s, lead, 0, fxDelay, { { 0, 0.36f }, { 1, 0.35f }, { 3, 1 }, { kMix, 0.22f } }); fx (*s, code, 0, fxDelay, { { 0, 0.45f }, { 1, 0.45f }, { 3, 1 }, { kMix, 0.3f } }); ceiling (*s);
    auto& x = s->tracks[code].code;
    x.text[0] = "// stardust\n// A pulse wave that wanders over the notes of A minor, played by dice.\n(\nSynthDef(\\sp_pulse, { |out, freq = 440, amp = 0.1, pan = 0, width = 0.25, rel = 0.12|\n\tvar env = EnvGen.kr(Env.perc(0.001, rel), doneAction: 2);\n\tOut.ar(out, Pan2.ar(Pulse.ar(freq, width) * env, pan, amp));\n}).add;\nPbind(\\instrument, \\sp_pulse, \\scale, Scale.minorPentatonic, \\root, 9, \\octave, 6,\n\t\\degree, Pbrown(0, 9, 3), \\width, Prand([0.125, 0.25, 0.5], inf),\n\t\\dur, Prand([0.25, 0.25, 0.5, Rest(0.25)], inf), \\pan, Pwhite(-0.8, 0.8), \\amp, Pwhite(0.04, 0.09))\n)";
    x.text[1] = "// coins\n(\nSynthDef(\\sp_coin, { |out, freq = 988, amp = 0.1, pan = 0|\n\tvar env = EnvGen.kr(Env([0, 1, 0.8, 0], [0.001, 0.06, 0.35], -3), doneAction: 2);\n\tOut.ar(out, Pan2.ar(Pulse.ar(Select.kr(Line.kr(0, 5, 0.3) > 1, [freq, freq * 4/3]), 0.5) * env, pan, amp));\n}).add;\nPbind(\\instrument, \\sp_coin, \\midinote, Pwrand([83, 88, 91], [3, 2, 1].normalizeSum, inf),\n\t\\dur, Prand([1, 1.5, 2, 0.5], inf), \\pan, Pwhite(-0.6, 0.6), \\amp, 0.07)\n)";
    x.text[2] = "// runner\n// Follows the chords of the grid: D minor, E minor, F, G, a bar each.\n(\nSynthDef(\\sp_run, { |out, freq = 440, amp = 0.1, pan = 0, width = 0.125|\n\tvar env = EnvGen.kr(Env.perc(0.001, 0.1), doneAction: 2);\n\tOut.ar(out, Pan2.ar(Pulse.ar(freq, width) * env, pan, amp));\n}).add;\nPbind(\\instrument, \\sp_run, \\dur, 0.125, \\pan, Pseq([-0.6, 0.6], inf), \\amp, Pseq([0.09, 0.05, 0.06, 0.05], inf),\n\t\\midinote, Pseq([[62, 65, 69, 74], [64, 67, 71, 76], [65, 69, 72, 77], [67, 71, 74, 79]].collect { |c|\n\t\tPseq(c ++ c.reverse ++ (c + 12) ++ (c + 12).reverse, 2)\n\t}, inf))\n)";
    x.text[3] = "// cave\n// The lights go out: a slow square with an echo of itself.\nPbind(\\instrument, \\cc_bass, \\midinote, Pseq([57, 60, 64, 60, 53, 57, 60, 57], inf),\n\t\\dur, 1, \\legato, 0.3, \\amp, 0.12)";
    return s;
}

// ---- Paper Shredder: breakcore. A break cut up by hand and by code, a kick that bites, and a music box that does not mind.
static std::shared_ptr<Song> breakcore()
{
    auto s = blank (200, "Paper Shredder"); enum { brk, dust, kick, sub, stab, box, code }; enum { chopI, kickI, subI, stabI, boxI };
    { auto i = std::make_shared<Instrument> (*makeInstrument (demoBreak())); const auto hit = findHits (*i->sample); juce::ignoreUnused (hit); for (int k = 0; k < 16; ++k) i->slices.push_back (i->sample->length() / 16 * k); i->release = 0.01f; i->fine = 40; i->name = "Break"; s->instruments = { i, preset (8, "Hard kick"), preset (2, "Reese"), preset (3, "Rave stab"), preset (6, "Music box") }; }
    track (*s, brk, "Break", 0.86f); track (*s, dust, "Break 3:2", 0.5f, 0.3f); track (*s, kick, "Kick", 0.72f); track (*s, sub, "Reese", 0.56f); track (*s, stab, "Stab", 0.76f, 0.6f); track (*s, box, "Music box", 0.56f, 0.44f); track (*s, code, "Code", 0.7f);
    s->tracks[dust].num = 3; s->tracks[dust].den = 2; s->tracks[dust].sync = false;
    auto pat = [&] (int n = 64) { return std::make_shared<Pattern> (n); }; auto a = pat(), b = pat(), c = pat(), d = pat (56), e = pat(), f = pat(), g = pat();
    const char* tune = "d5' . a5 f5 . e5 . a5  bb5' . a5 f5 . d5 . e5  f5' . c6 a5 . g5 . c6  a5' . g5 e5 . c#5 . e5"; auto mb = [&] (Pattern& p, int vol) { Writer { p }.notes (box, boxI, 0, 2, tune, vol); };
    auto low = [&] (Pattern& p, const char* t) { Writer { p }.notes (sub, subI, 0, 4, t, 112); }; auto stabs = [&] (Pattern& p, int l, const char* t) { Writer { p }.notes (stab, stabI, l, 1, t, 104); };
    { mb (*a, 74); Writer w { *a }; w.chop (brk, chopI, 32, "0.......2......."); w.chop (brk, chopI, 48, "0...2...0.2.2222"); for (int l = 60; l < 64; ++l) { cmd (*a, brk, l, 'R', 2 + (l - 60) * 2); a->tracks[brk].cell (l, 0).step.bend = (float) (l - 60) * 2; } a->tracks[code].setCode (0, 1); }
    { Writer w { *b }; w.chop (brk, chopI, 0, "0.1.2.3.4.5.6.7." "0.112.3.0.0a2.6." "8.9.a.b.c.d.e.f." "0.0.2.2.a.22ffff"); cmd (*b, brk, 27, 'R', 4); cmd (*b, brk, 43, 'B', 1); for (int l = 60; l < 64; ++l) cmd (*b, brk, l, 'R', 3 + (l - 60)); low (*b, "d2' . . d2 . . f2 .  bb1' . . bb1 . . a1 ."); mb (*b, 60); b->tracks[code].setCode (0, 1); }
    { Writer w { *c }; w.chop (brk, chopI, 0, "0.0.2..02.5.a.27" "0.1.222.4.a.6.ff" "8.8.a..0a.d.2.a7" "a2a2.0.0ddddeeee"); for (auto [l, r] : std::initializer_list<std::pair<int, int>> { { 7, 3 }, { 14, 6 }, { 22, 3 }, { 31, 8 }, { 46, 5 }, { 53, 4 } }) cmd (*c, brk, l, 'R', r); cmd (*c, brk, 39, 'B', 1); cmd (*c, brk, 14, 'U', 0x30); cmd (*c, brk, 31, 'D', 0x60); for (int l = 56; l < 64; ++l) cmd (*c, brk, l, 'R', 2 + (l - 56));
      Writer { *c }.notes (kick, kickI, 0, 2, "c4' . . c4 . . c4 .  c4' . . . c4 . c4 c4  c4' . . c4 . . c4 .  c4' . c4 . c4' c4' c4' c4'"); for (int l = 56; l < 64; l += 2) cmd (*c, kick, l, 'R', 2); low (*c, "d2' . . d2 . . f2 .  bb1' . . bb1 . . a1 ."); w.chop (dust, chopI, 0, "5..5.b..5...d.5...5...5.b..5..f.5..5.b..5...d.5...5...5.b..5..f.", 72); stabs (*c, 0, "d4' . . d4 . . d4 . . . f4 . . d4 . ."); stabs (*c, 32, "bb3' . . bb3 . . bb3 . . . a3 . . a3 . ."); c->tracks[code].setCode (0, -1); c->tracks[code].setCode (30, 2); c->tracks[code].setCode (32, -1); }
    { // sevens: fourteen steps a bar
        Writer w { *d }; for (int l = 0; l < 56; l += 14) { w.chop (brk, chopI, l, l % 28 ? "0.2.0a2.0.2222" : "0.2.00a.2.0.2."); Writer { *d }.notes (kick, kickI, l, 2, "c4' . c4 . . c4 ."); Writer { *d }.notes (sub, subI, l, 2, l < 28 ? "d2' . d2 f2 . d2 c2" : "bb1' . bb1 d2 . a1 c#2", 112); stabs (*d, l, l < 28 ? "d4' . . . d4 . . f4 . . . d4 . ." : "bb3' . . . bb3 . . a3 . . . a3 . ."); } for (int l : { 12, 26, 40 }) cmd (*d, brk, l, 'R', 6); for (int l = 50; l < 56; ++l) cmd (*d, brk, l, 'R', l - 47); d->tracks[code].setCode (0, 0); d->tracks[code].setCode (42, 2); }
    { mb (*e, 92); low (*e, "d2' . . . . . . .  bb1' . . . . . a1 ."); Writer { *e }.notes (stab, stabI, 0, 16, "d3 f3 c3 a2", 70); Writer { *e }.chop (brk, chopI, 48, "0...a...2...2222"); for (int l = 60; l < 64; ++l) cmd (*e, brk, l, 'R', 4 + (l - 60) * 2); e->tracks[code].setCode (0, 3); }
    { Writer w { *f }; w.chop (brk, chopI, 0, "00.02.0.2.002.aa" "0.222.0.22.0a2ff" "2.2.0.0.a.a.2.2." "0a2a0a2addddffff"); for (int l = 0; l < 64; ++l) { const int r = std::array { 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 6, 8 }[(size_t) l % 16]; if (r) cmd (*f, brk, l, 'R', r); if (l % 16 == 6) cmd (*f, brk, l, 'B', 1); } for (int l = 32; l < 48; l += 4) f->tracks[brk].cell (l, 0).step.bend = (float) (l - 32) / 2; f->tracks[brk].cell (56, 0).step.speed = 2; // the last bar and a half at double speed
      Writer { *f }.notes (kick, kickI, 0, 1, "c4' . . c4 . . c4 . c4' . . c4 . . c4 c4  c4' . . c4 . . c4 . c4' . c4 . c4' c4 c4 c4  c4' . . c4 . . c4 . c4' . . c4 . . c4 c4  c4' c4 . c4' c4 . c4' c4 c4' c4' c4' c4' c4' c4' c4' c4'"); low (*f, "d2' . . d2 . . f2 .  bb1' . . bb1 . . a1 a1"); mb (*f, 84); stabs (*f, 0, "d4' . . d4 . . d4 . . . f4 . . d4 . ."); stabs (*f, 32, "bb3' . . bb3 . . bb3 . . . a3 . . a3 . ."); w.chop (dust, chopI, 0, "5..5.b..5...d.5...5...5.b..5..f.5..5.b..5...d.5...5...5.b..5..f.", 72); f->tracks[code].setCode (0, 0); f->tracks[code].setCode (48, 2); }
    { Writer { *g }.notes (box, boxI, 0, 4, "d5' . a5 f5 . e5 . d5  = ", 74); Writer { *g }.chop (brk, chopI, 0, "0"); Writer { *g }.notes (sub, subI, 0, 16, "d2 . =", 100); g->tracks[code].setCode (0, 1); g->tracks[code].setCode (40, -1); }
    s->patterns = { a, b, c, d, e, f, g }; s->order = { 0, 1, 2, 1, 2, 3, 3, 4, 5, 3, 5, 6 };
    fx (*s, brk, 0, fxDrive, { { 0, 0.32f }, { 3, 0.44f } }); fx (*s, brk, 0, fxComp, { { 4, 0.12f } }); fx (*s, dust, 0, fxCrush, { { 0, 0.6f }, { 1, 0.5f } }); fx (*s, dust, 0, fxDelay, { { 3, 1 }, { kMix, 0.25f } }); fx (*s, kick, 0, fxDrive, { { 0, 0.62f }, { 1, one (1, 4) }, { 3, 0.4f } }); fx (*s, box, 0, fxDelay, { { 1, 0.5f }, { 3, 1 }, { kMix, 0.32f } }); fx (*s, box, 0, fxReverb, { { 0, 0.75f }, { kMix, 0.35f } });
    fx (*s, stab, kNoteChain, nfChord, { { 0, one (7, 18) } }); fx (*s, stab, kNoteChain, nfLength, { { 0, one (5, 16) } }); fx (*s, stab, 0, fxDrive, { { 0, 0.3f }, { 3, 0.42f } }); fx (*s, stab, 0, fxReverb, { { 0, 0.4f }, { kMix, 0.2f } }); ceiling (*s);
    auto& x = s->tracks[code].code; const char* pool = "\\type, \\sample, \\sample, \\";  const String smp = String (pool) + "chopper";
    x.text[0] = "// shredder\n// The break from the grid, torn up by dice: sometimes a slice sticks.\nPbind(" + smp + ",\n\t\\slice, Pdup(Pwrand([1, 2, 4], [6, 2, 1].normalizeSum, inf), Pwrand([0, 2, 5, 10, 13, 15], [5, 5, 2, 3, 1, 1].normalizeSum, inf)),\n\t\\dur, Pdup(4, Pwrand([0.25, 0.125, 1/12], [5, 3, 1].normalizeSum, inf)),\n\t\\rate, Pwrand([1, 1.5, -1, 2], [8, 1, 1, 1].normalizeSum, inf),\n\t\\pan, Pwhite(-0.4, 0.4), \\amp, 0.42)";
    x.text[1] = "// rain\n(\nSynthDef(\\ps_drop, { |out, freq = 2000, amp = 0.1, pan = 0|\n\tvar env = EnvGen.kr(Env.perc(0.001, 0.25), doneAction: 2);\n\tOut.ar(out, Pan2.ar(Ringz.ar(Impulse.ar(0), freq * [1, 1.51, 2.3], [0.1, 0.05, 0.02]).sum * env, pan, amp));\n}).add;\nPbind(\\instrument, \\ps_drop, \\scale, Scale.harmonicMinor, \\root, 2, \\octave, Prand([7, 8], inf),\n\t\\degree, Pwhite(0, 7), \\dur, Pn(Pgeom(0.5, 0.86, 12)), \\pan, Pwhite(-0.9, 0.9), \\amp, Pwhite(0.05, 0.16))\n)";
    x.text[2] = "// drill\n// One snare, faster and faster, and up.\nPbind(" + smp + ",\n\t\\slice, 2, \\dur, Pn(Pgeom(0.25, 0.9, 24)), \\rate, Pn(Pgeom(0.8, 1.05, 24)), \\amp, Pn(Pgeom(0.2, 1.04, 24)))";
    x.text[3] = "// under the floor\n{\n\tvar f = 36.708 * [1, 1.006, 0.994, 2.003];\n\tvar sig = RLPF.ar(Saw.ar(f).sum, LFNoise2.kr(0.6).exprange(90, 900), 0.4);\n\tsig = sig + (PinkNoise.ar * LFNoise2.kr(0.4).range(0, 0.12));\n\tSplay.ar([sig, DelayN.ar(sig, 0.03, 0.021)]) * 0.12 * Line.kr(0, 1, 2)\n}";
    return s;
}

// ---- Long Exposure: trance. One bar of chords does most of the work: the note effects make the arp of it, and code makes the acid and the rise.
static std::shared_ptr<Song> trance()
{
    auto s = blank (138, "Long Exposure"); enum { kick, kit, bass, pad, pluck, lead, code }; enum { kickI, kitI, bassI, padI, pluckI, leadI };
    s->instruments = { preset (8, "Kick"), makeRack (true), preset (1, "Rolling bass"), preset (3, "Wide pad"), preset (4, "Pluck"), preset (3, "Supersaw lead") };
    track (*s, kick, "Kick", 0.7f); track (*s, kit, "Hats and clap", 0.6f, 0.5f, 3); track (*s, bass, "Bass", 0.58f); track (*s, pad, "Pad", 0.6f, 0.5f, 3); track (*s, pluck, "Arp", 0.66f, 0.38f, 3); track (*s, lead, "Lead", 0.8f, 0.56f); track (*s, code, "Code", 0.66f);
    auto pat = [&] { return std::make_shared<Pattern> (64); }; auto intro = pat(), groove = pat(), fall = pat(), build = pat(), drop = pat(), drop2 = pat(), out = pat();
    auto four = [&] (Pattern& p, int from = 0, int to = 64) { for (int l = from; l < to; l += 4) p.tracks[kick].cell (l, 0) = { 60, kickI, 122, 0 }; }; auto tops = [&] (Pattern& p, bool clap, bool busy) { Writer w { p }; for (int l = 0; l < 64; l += 16) { w.drums (kit, kitI, l, 6, "..x...x...x...x."); if (clap) w.drums (kit, kitI, l, 2, "....x.......x..."); if (busy) w.drums (kit, kitI, l, 4, "o.oxo.oxo.oxo.ox"); } };
    auto roll = [&] (Pattern& p) { int l = 0; for (const char* n : { "f#2", "d2", "a2", "e2" }) { for (int k = 0; k < 16; ++k) if (k % 4) p.tracks[bass].cell (l + k, 0) = { Writer::note (n) + (k == 14 ? 12 : 0), bassI, k % 4 == 2 ? 118 : 92, 0 }; l += 16; } for (int k = 0; k < 64; ++k) if (auto& c = p.tracks[bass].cell (k, 0); c.note >= 0) c.step.len = 0.7f; };
    const char* chords = "f#3|a3|c#4 f#3|a3|d4 e3|a3|c#4 e3|g#3|b3"; auto held = [&] (Pattern& p, int t, int inst, int vol) { Writer { p }.notes (t, inst, 0, 16, chords, vol); };
    const char* tune = "c#5' . . b4 . a4 . b4  a4' . . f#4 . a4 . d5  c#5' . . e5 . c#5 . a4  b4' . . g#4 . b4 . e5"; const char* high = "f#5' . . e5 . c#5 . e5  d5' . . f#5 . a5 . f#5  e5' . . c#5 . a5 . e5  g#5' . . b5 . g#5 . e5";
    { four (*intro); tops (*intro, false, false); held (*intro, pluck, pluckI, 84); intro->tracks[pluck].curves[pCutoff] = { { 0, 0.32f }, { 63, 0.6f } }; intro->tracks[code].setCode (0, 0); }
    { four (*groove); tops (*groove, true, true); roll (*groove); held (*groove, pluck, pluckI, 96); groove->tracks[pluck].curves[pCutoff] = { { 0, 0.55f }, { 63, 0.8f } }; groove->tracks[code].setCode (0, 1); }
    { held (*fall, pad, padI, 96); Writer { *fall }.notes (lead, leadI, 0, 2, tune, 78); fall->tracks[lead].curves[pCutoff] = { { 0, 0.45f }, { 63, 0.68f } }; fall->tracks[pad].curves[pCutoff] = { { 0, 0.4f }, { 63, 0.7f } }; fall->tracks[code].setCode (0, 2); }
    { held (*build, pad, padI, 100); held (*build, pluck, pluckI, 96); build->tracks[pluck].curves[pCutoff] = { { 0, 0.4f }, { 60, 0.95f } }; build->tracks[pad].curves[pCutoff] = { { 0, 0.5f }, { 60, 1 } }; Writer w { *build }; for (int l = 0; l < 32; l += 4) w.drums (kit, kitI, l, 1, "x"); for (int l = 32; l < 48; l += 2) w.drums (kit, kitI, l, 1, "x"); for (int l = 48; l < 60; ++l) w.drums (kit, kitI, l, 1, "x"); for (int l = 56; l < 60; ++l) cmd (*build, kit, l, 'R', 2); for (int l = 0; l < 60; ++l) for (int c = 0; c < 3; ++c) if (auto& x = build->tracks[kit].cell (l, c); x.note == 37) x.vol = 40 + l; for (int c = 0; c < 3; ++c) { build->tracks[pad].cell (60, c).note = kOff; build->tracks[pluck].cell (60, c).note = kOff; } build->tracks[code].setCode (0, 3); build->tracks[code].setCode (60, -1); }
    for (auto* p : { drop.get(), drop2.get() }) { four (*p); tops (*p, true, true); roll (*p); held (*p, pad, padI, 100); held (*p, pluck, pluckI, 96); pump (*p, pad, 0.58f, 0.3f); pump (*p, lead, 0.96f, 0.6f); p->tracks[pluck].curves[pCutoff] = { { 0, 0.85f } }; Writer { *p }.notes (lead, leadI, 0, 2, p == drop.get() ? tune : high, 108); Writer { *p }.drums (kit, kitI, 0, 12, "X"); }
    for (int l = 60; l < 64; ++l) cmd (*drop, kit, l, 'R', 2); drop->tracks[code].setCode (0, -1); drop2->tracks[code].setCode (0, 1); for (int l : { 14, 15, 30, 31, 46, 47 }) cmd (*drop2, lead, l, 'V', 0x53);
    { four (*out, 0, 48); tops (*out, false, false); held (*out, pluck, pluckI, 88); out->tracks[pluck].curves[pCutoff] = { { 0, 0.7f }, { 63, 0.25f } }; for (int c = 0; c < 3; ++c) out->tracks[lead].cell (0, 0).note = kOff; out->tracks[code].setCode (0, 0); out->tracks[code].setCode (56, -1); }
    s->patterns = { intro, groove, fall, build, drop, drop2, out }; s->order = { 0, 1, 1, 2, 2, 3, 4, 5, 4, 5, 6 };
    fx (*s, pluck, kNoteChain, nfArp, { { 0, one (2, 8) }, { 2, 0.55f }, { 3, one (1, 4) } }); { auto& x = s->chain (pluck, kNoteChain).back(); const char* r = "XxxXxxXxxXxxXxXx"; for (int k = 0; k < 16; ++k) x.v[(size_t) (kArpStep0 + k)] = r[k] == 'X' ? 1.0f : 0.62f; } // one held chord a bar becomes sixteen notes
    fx (*s, pluck, 0, fxDelay, { { 0, 0.36f }, { 1, 0.45f }, { 3, 1 }, { kMix, 0.35f } }); fx (*s, pluck, 0, fxReverb, { { 0, 0.6f }, { kMix, 0.22f } }); fx (*s, pad, 0, fxReverb, { { 0, 0.85f }, { kMix, 0.35f } }); fx (*s, lead, 0, fxDelay, { { 1, 0.4f }, { 3, 1 }, { kMix, 0.28f } }); fx (*s, lead, 0, fxReverb, { { 0, 0.8f }, { kMix, 0.35f } }); fx (*s, code, 0, fxDelay, { { 1, 0.4f }, { 3, 1 }, { kMix, 0.22f } }); fx (*s, code, 0, fxReverb, { { 0, 0.7f }, { kMix, 0.22f } }); ceiling (*s);
    auto& x = s->tracks[code].code; const char* acid = "(\nSynthDef(\\le_acid, { |out, freq = 110, amp = 0.1, pan = 0, cut = 800, res = 0.2, gate = 1|\n\tvar env = EnvGen.kr(Env.adsr(0.002, 0.12, 0.4, 0.05), gate, doneAction: 2);\n\tvar sig = RLPF.ar(Saw.ar(Lag.kr(freq, 0.03)), (cut * (1 + (env * 3))).clip(60, 12000), res);\n\tOut.ar(out, Pan2.ar((sig * 2).tanh * env, pan, amp));\n}).add;\n";
    x.text[0] = String ("// acid, far away\n") + acid + "Pbind(\\instrument, \\le_acid, \\scale, Scale.minor, \\root, 6, \\octave, 4,\n\t\\degree, Pseq([0, 0, 7, 0, 3, 0, 10, 4, 0, 7, 0, 5, 0, 0, 11, 2], inf),\n\t\\dur, 0.25, \\legato, Prand([0.4, 0.9], inf), \\cut, Pseg(Pseq([200, 900], inf), 32), \\res, 0.18, \\amp, 0.1)\n)";
    x.text[1] = String ("// acid\n// Its filter opens and closes on a slow wave of its own.\n") + acid + "Pbind(\\instrument, \\le_acid, \\scale, Scale.minor, \\root, 6, \\octave, 4,\n\t\\degree, Pseq([0, 0, 7, 0, 3, 0, 10, 4, 0, 7, 0, 5, 0, 0, 11, 2], inf),\n\t\\dur, 0.25, \\legato, Pwrand([0.4, 1.02], [3, 1].normalizeSum, inf), \\cut, Pseg(Pseq([500, 2400, 900], inf), 12, \\exp), \\res, 0.14, \\amp, 0.09)\n)";
    x.text[2] = "// shimmer\n(\nSynthDef(\\le_glass, { |out, freq = 880, amp = 0.1, pan = 0|\n\tvar env = EnvGen.kr(Env.perc(0.01, 1.2), doneAction: 2);\n\tOut.ar(out, Pan2.ar(SinOsc.ar([freq, freq * 1.004], SinOsc.ar(freq * 2) * env).sum * env, pan, amp));\n}).add;\nPbind(\\instrument, \\le_glass, \\scale, Scale.minorPentatonic, \\root, 6, \\octave, Prand([5, 6], inf),\n\t\\degree, Pbrown(0, 7, 2), \\dur, Prand([0.5, 0.75, 1], inf), \\pan, Pwhite(-0.9, 0.9), \\amp, Pwhite(0.03, 0.07))\n)";
    x.text[3] = "// the rise\n// Noise and a siren that climb for four bars. The step after them cuts it off.\n{\n\tvar t = Line.kr(0, 1, 16 * 60 / 138);\n\tvar air = BPF.ar(WhiteNoise.ar(1 ! 2), t.linexp(0, 1, 300, 9000), 0.6);\n\tvar up = LPF.ar(Saw.ar(t.linexp(0, 1, 92.5, 740) * [1, 1.007]), t.linexp(0, 1, 400, 8000));\n\t(air * t.squared * 0.5) + (up * t.squared * 0.1)\n}";
    return s;
}

// ====== The demos that come with the program, in Demos/ (File > Load a demo). "TwinlaneTests --demos Demos" writes them again.
static void speak (Song& s, int t, int k, const char* lang, const char* text) { auto& c = s.tracks[(size_t) t].code; c.lang[(size_t) k] = lang; c.text[(size_t) k] = String::fromUTF8 (text).trimStart(); }

// ---- Four Minds: ChucK picks the chords and the tune, Pure Data walks under it, Csound answers it and SuperCollider hangs the sky. They only know what they tell each other.
static std::shared_ptr<Song> fourMinds()
{
    auto s = blank (96, "Four Minds"); enum { ck, pd, cs, sc, drums }; s->instruments = { makeRack (true) };
    track (*s, ck, "ChucK decides", 0.7f, 0.44f); track (*s, pd, "Pd walks", 0.8f); track (*s, cs, "Csound answers", 0.62f, 0.56f); track (*s, sc, "SuperCollider", 0.62f); track (*s, drums, "Drums", 0.5f, 0.5f, 4);
    auto pat = [&] { return std::make_shared<Pattern> (64); }; auto a = pat(), b = pat(), c = pat(), d = pat(), e = pat(), f = pat(), g = pat(), h = pat(), z = pat();
    auto on = [&] (std::shared_ptr<Pattern>& p, int w, int x, int y, int q) { int v[] = { w, x, y, q }; for (int t = 0; t < 4; ++t) p->tracks[(size_t) t].setCode (0, v[t]); };
    on (a, 0, -1, -1, -1); on (b, 0, 0, -1, -1); on (c, 0, 0, 0, -1); on (d, 0, 0, 0, 0); on (e, 0, 0, 0, 0); on (f, 1, 1, 0, 1); on (g, -1, -1, 1, 0); on (h, 1, 1, 0, 2); on (z, 0, -1, 1, -1); z->tracks[ck].setCode (32, -1); z->tracks[cs].setCode (48, -1);
    auto beat = [&] (Pattern& p, bool full) { Writer w { p }; for (int l = 0; l < 64; l += 16) { w.drums (drums, 0, l, 0, l % 32 ? "X.....x..xx....." : "X.....x...x....."); w.drums (drums, 0, l, full ? 1 : 2, "....X.......X..."); w.drums (drums, 0, l, 4, full ? "x.oxx.ox.oxxx.ox" : "x...x...x...x..."); if (full) w.drums (drums, 0, l, 6, "..............x."); } };
    beat (*d, false); beat (*e, false); beat (*f, true); beat (*h, true); Writer { *f }.drums (drums, 0, 0, 12, "X"); Writer { *h }.drums (drums, 0, 0, 12, "X"); for (int l = 60; l < 64; ++l) { cmd (*e, drums, l, 'R', 2); Writer { *e }.drums (drums, 0, l, 1, "x"); } Writer { *g }.drums (drums, 0, 56, 0, "X.....X.");
    s->patterns = { a, b, c, d, e, f, g, h, z }; s->order = { 0, 1, 2, 3, 4, 5, 5, 6, 7, 7, 8 };
    const char* decides = R"CK(
// decides
// ChucK thinks for the others. It picks a chord for every bar and a tune over it, and it tells them:
//   @next   the root of the next chord, half a bar early
//   @root   the root of this one
//   !say    each note of the tune, at the moment it plays
[38, 34, 31, 33] @=> int root[];
[[0, 3, 7, 10, 14], [0, 4, 7, 11, 14], [0, 3, 7, 10, 14], [0, 5, 7, 10, 16]] @=> int chord[][];
[1, 0, 0, 1, 0, 1, 0, 0,  1, 0, 1, 0, 0, 1, 0, 1] @=> int plays[];
[4, 2, 3, 1, 2, 4, 1, 3] @=> int order[];
SinOsc wobble => SinOsc tone => ADSR e => Gain out => dac;  2 => tone.sync;
out => Delay d => Gain back => d;  d => dac;  0.62::second => d.max => d.delay;  0.35 => back.gain;  0.4 => d.gain;
0.2 => out.gain;  e.set(3::ms, 500::ms, 0.12, 300::ms);
0 => int k;
while (true)
{
    TL.sync(0.5);
    (TL.at() * 2 + 0.25) $ int => int n;
    (n / 8) % 4 => int bar;
    if (n % 8 == 0) TL.send("root", root[bar]);
    if (n % 8 == 4) TL.send("next", root[(bar + 1) % 4]);
    if (plays[n % 16])
    {
        root[bar] + 24 + chord[bar][order[(k * 3 + n / 16) % 8]] => int note;  k + 1 => k;
        Std.mtof(note) => tone.freq => wobble.freq;  3.01 * wobble.freq() => wobble.freq;
        120 + 60 * (n % 3) => wobble.gain;
        e.keyOn();  TL.fire("say", note);  90::ms => now;  e.keyOff();
    }
}
)CK";
    speak (*s, ck, 0, "ck", decides); const String quick = String (decides).trimStart().replace ("// decides\n", "// decides faster\n").replace ("TL.sync(0.5);", "TL.sync(0.25);").replace ("(TL.at() * 2 + 0.25) $ int => int n;", "(TL.at() * 4 + 0.25) $ int => int step;  step / 2 => int n;").replace ("if (n % 8 == 0) TL", "if (step % 16 == 0) TL").replace ("if (n % 8 == 4) TL", "if (step % 16 == 8) TL").replace ("if (plays[n % 16])", "if (plays[step % 16] || step % 8 == 6)").replace ("90::ms => now", "60::ms => now").replace ("500::ms, 0.12", "260::ms, 0.1"); speak (*s, ck, 1, "ck", quick.toRawUTF8());
    auto walk = [] (const char* name, const char* steps, const char* octave, const char* bright) { return String (R"PD(#N canvas 80 60 700 520 12;
#X obj 20 60 tl-clock 4;
#X obj 20 90 mod 16;
#X obj 20 120 sel STEPS;
#X obj 200 120 sel OCTAVE;
#X obj 320 60 r @root;
#X obj 20 170 f 38;
#X obj 200 170 f 38;
#X obj 200 200 + 12;
#X obj 20 240 t f b;
#X obj 20 270 mtof;
#X obj 20 300 sig~;
#X obj 20 330 phasor~;
#X obj 20 360 -~ 0.5;
#X msg 200 270 1 3 \, 0 190 6;
#X obj 200 300 vline~;
#X obj 200 330 *~ BRIGHT;
#X obj 200 360 +~ 140;
#X obj 20 400 vcf~ 2.5;
#X obj 20 430 *~;
#X obj 20 460 *~ 0.55;
#X obj 20 490 dac~;
#X text 20 16 NAME. The root comes from ChucK \, as @root.;
#X connect 0 0 1 0;
#X connect 1 0 2 0;
#X connect 1 0 3 0;
#X connect 4 0 5 1;
#X connect 4 0 6 1;
HITS#X connect 5 0 8 0;
#X connect 6 0 7 0;
#X connect 7 0 8 0;
#X connect 8 0 9 0;
#X connect 8 1 13 0;
#X connect 9 0 10 0;
#X connect 10 0 11 0;
#X connect 11 0 12 0;
#X connect 12 0 17 0;
#X connect 13 0 14 0;
#X connect 14 0 15 0;
#X connect 15 0 16 0;
#X connect 16 0 17 1;
#X connect 17 0 18 0;
#X connect 14 0 18 1;
#X connect 18 0 19 0;
#X connect 19 0 20 0;
#X connect 19 0 20 1;
)PD").replace ("NAME", name).replace ("STEPS", steps).replace ("OCTAVE", octave).replace ("BRIGHT", bright); };
    auto hits2 = [] (String t, int n, int m) { String c; for (int k = 0; k < n; ++k) c << "#X connect 2 " << k << " 5 0;\n"; for (int k = 0; k < m; ++k) c << "#X connect 3 " << k << " 6 0;\n"; return t.replace ("HITS", c); };
    speak (*s, pd, 0, "pd", hits2 (walk ("Walks", "0 6 10", "13", "700"), 3, 1).toRawUTF8()); speak (*s, pd, 1, "pd", hits2 (walk ("Runs", "0 3 6 8 10 14", "2 7 13", "1900"), 6, 3).toRawUTF8()); s->tracks[pd].code.names[0] = "walks"; s->tracks[pd].code.names[1] = "runs";
    speak (*s, cs, 0, "cs", R"CS(
; answers
; Csound hears every note that ChucK says, thinks for a moment, and answers it higher up, twice.
instr on_say
  ibeat = 60 / max(chnget:i("bpm"), 40)
  schedule("bell", ibeat * 0.75, 2.6, p4 + 12, 0.11, 0.2)
  schedule("bell", ibeat * 1.5, 2.6, p4 + 19, 0.06, 0.8)
endin
instr bell
  kbright = expseg:k(4, p3, 0.05)
  a1 = foscili(p5 * expseg:k(1, p3, 0.001), cpsmidinn(p4), 1, 3.5, kbright)
  a2 = poscil(p5 * 0.4 * expseg:k(1, p3 * 0.6, 0.001), cpsmidinn(p4) * 2.76)
  aL, aR pan2 a1 + a2, p6
  outs aL, aR
  chnmix(aL * 0.35, "wet1")
  chnmix(aR * 0.35, "wet2")
endin
instr room
  aL, aR reverbsc chnget:a("wet1"), chnget:a("wet2"), 0.86, 7000
  outs aL, aR
  chnclear("wet1")
  chnclear("wet2")
endin
schedule("room", 0, -1)
)CS");
    speak (*s, cs, 1, "cs", R"CS(
; remembers
; The others are gone. Csound has kept the chords, and bows them.
instr clock
  kbar = int(chnget:k("beat") / 4 + 0.001) % 4
  if changed2(kbar) == 1 then
    kroot = (kbar == 0 ? 50 : (kbar == 1 ? 46 : (kbar == 2 ? 43 : 45)))
    ktop = (kbar == 1 ? 11 : 10)
    schedulek("bow", 0, 3.4, kroot, 0.3)
    schedulek("bow", 0.05, 3.4, kroot + 7, 0.7)
    schedulek("bow", 0.1, 3.4, kroot + ktop, 0.45)
    schedulek("bow", 0.15, 3.4, kroot + 14, 0.6)
  endif
endin
instr bow
  kamp = linsegr:k(0, 0.7, 0.05, p3 - 1.4, 0.04, 0.7, 0, 0.5, 0)
  kvib = 1 + poscil:k(0.004, 4.7 + p5)
  asig = vco2(kamp, cpsmidinn(p4) * kvib) + vco2(kamp, cpsmidinn(p4) * kvib * 1.004)
  asig = butterlp(asig, 900 + 1400 * linseg:k(0, p3 / 2, 1, p3 / 2, 0))
  aL, aR pan2 asig, p5
  aw1, aw2 reverbsc aL, aR, 0.8, 6000
  outs aL + aw1 * 0.4, aR + aw2 * 0.4
endin
schedule("clock", 0, -1)
)CS");
    speak (*s, sc, 0, "", R"SC(
// the sky
// ChucK sends the next root half a bar early, as \next. The pad reads it when it writes the next chord.
(
SynthDef(\fm_sky, { |out, freq = 220, amp = 0.1, pan = 0, gate = 1|
	var env = EnvGen.kr(Env.asr(1.1, 1, 1.6), gate, doneAction: 2);
	var sig = LFSaw.ar(freq * [0.997, 1.003, 1, 2.002], 0, [0.4, 0.4, 0.3, 0.12]).sum;
	sig = RLPF.ar(sig, SinOsc.kr(0.11, freq % 6).exprange(500, 2200), 0.6);
	Out.ar(out, Pan2.ar(sig * env, pan, amp));
}).add;
Pbind(\instrument, \fm_sky,
	\midinote, Pfunc({ var r = ~get.(\next, 38).round; r + 24 + if(r == 34) { [0, 4, 7, 11] } { if(r == 33) { [0, 5, 7, 10] } { [0, 3, 7, 10] } } }),
	\dur, 4, \legato, 0.85, \pan, [-0.6, 0.5, -0.2, 0.6], \amp, 0.13)
)
)SC");
    const char* sparks = R"SC(
// sparks
// SuperCollider hears the tune too: each note of it throws a spark.
{
	var hit = ~on.(\say) > 0, note = ~get.(\say, 60);
	var env = EnvGen.ar(Env.perc(0.001, 0.35), hit);
	var f = TRand.ar(2000, 6000, hit);
	var sig = Ringz.ar(hit * 0.9, f * [1, 1.31, 1.77], 0.08).sum + (HPF.ar(WhiteNoise.ar, 6000) * env * 0.05);
	Pan2.ar(sig, TRand.ar(-0.8, 0.8, hit), 0.25)
}
)SC";
    speak (*s, sc, 1, "", sparks); speak (*s, sc, 2, "", String (s->tracks[sc].code.text[0]).replace ("// the sky", "// the sky, higher").replace ("r + 24", "r + 36").replace ("\\amp, 0.13", "\\amp, 0.1").toRawUTF8());
    fx (*s, ck, 0, fxReverb, { { 0, 0.5f }, { kMix, 0.18f } }); fx (*s, sc, 0, fxReverb, { { 0, 0.85f }, { kMix, 0.35f } }); fx (*s, pd, 0, fxDrive, { { 0, 0.25f }, { 3, 0.45f } }); fx (*s, drums, 0, fxReverb, { { 0, 0.3f }, { kMix, 0.1f } }); ceiling (*s); return s;
}

// ---- Glass Teeth: breakcore. The grid cuts the break; the four languages cut in. The kick in the grid fires the Pd one under it, and the snare rolls are ChucK's.
static std::shared_ptr<Song> glassTeeth()
{
    auto s = blank (208, "Glass Teeth"); enum { brk, kick, sub, pluck, ck, pd, cs, sc }; enum { chopI, kickI, subI, pluckI };
    { auto i = std::make_shared<Instrument> (*makeInstrument (demoBreak())); for (int k = 0; k < 16; ++k) i->slices.push_back (i->sample->length() / 16 * k); i->release = 0.01f; i->fine = 45; i->name = "Break"; s->instruments = { i, preset (8, "Hard kick"), preset (2, "Reese"), preset (4, "Glass pluck") }; }
    track (*s, brk, "Break", 0.82f); track (*s, kick, "Kick", 0.6f); track (*s, sub, "Reese", 0.52f); track (*s, pluck, "Glass", 0.6f, 0.42f, 3); track (*s, ck, "ChucK", 0.6f, 0.6f); track (*s, pd, "Pd", 0.55f); track (*s, cs, "Csound", 0.85f, 0.4f); track (*s, sc, "SuperCollider", 0.6f);
    auto pat = [&] (int n = 64) { return std::make_shared<Pattern> (n); }; auto intro = pat(), a = pat(), b = pat(), trade = pat(), five = pat (60), calm = pat(), wild = pat(), end = pat();
    auto low = [&] (Pattern& p, const char* t) { Writer { p }.notes (sub, subI, 0, 4, t, 112); }; auto glass = [&] (Pattern& p, int vol) { Writer { p }.notes (pluck, pluckI, 0, 2, "c5' g4 eb5 g4 ab5 g4 eb5 d5  c5' ab4 eb5 ab4 g5 ab4 eb5 c5  bb4' f4 d5 f4 ab5 f4 d5 bb4  b4' g4 d5 g4 f5 g4 d5 b4", vol); };
    auto roll = [&] (Pattern& p, std::initializer_list<std::pair<int, int>> r) { for (auto [l, n] : r) cmd (p, brk, l, 'R', n); }; auto kicks = [&] (Pattern& p, const char* t) { Writer { p }.notes (kick, kickI, 0, 1, t); };
    const char* bassA = "c2' . . c2 . . eb2 .  ab1' . . ab1 . . g1 ."; const char* four = "c4' . . c4 . . c4 . . . c4 . . . . .  c4' . . c4 . . c4 . . c4 . . c4 . c4 .  c4' . . c4 . . c4 . . . c4 . . . . .  c4' . . c4 . . c4 . c4 c4 . c4 c4' . c4' c4'";
    { glass (*intro, 80); Writer w { *intro }; w.chop (brk, chopI, 32, "0.......0......."); w.chop (brk, chopI, 48, "0...2...0.2.2f2f"); roll (*intro, { { 60, 2 }, { 61, 3 }, { 62, 4 }, { 63, 8 } }); intro->tracks[cs].setCode (0, 1); }
    { Writer w { *a }; w.chop (brk, chopI, 0, "0.1.2..20.0.2.7." "0.0.2.3.a.0.2222" "8.9.a..a0.0.a.f." "0.2.0.2a0a2affff"); roll (*a, { { 15, 4 }, { 29, 3 }, { 47, 6 }, { 61, 3 }, { 62, 4 }, { 63, 8 } }); low (*a, bassA); glass (*a, 66); a->tracks[cs].setCode (0, -1); a->tracks[ck].setCode (0, 1); }
    { Writer w { *b }; w.chop (brk, chopI, 0, "0.02.2.00.2.a.22" "0a0.2.2.5.0.2fff" "8.0.a.2.0.8aa.2." "02020a0aa2a2dddd"); roll (*b, { { 6, 3 }, { 14, 4 }, { 15, 6 }, { 31, 8 }, { 45, 5 } }); for (int l = 56; l < 64; ++l) cmd (*b, brk, l, 'R', 2 + (l - 56)); cmd (*b, brk, 38, 'B', 1); kicks (*b, four); low (*b, bassA); b->tracks[pd].setCode (0, 0); b->tracks[ck].setCode (0, 1); b->tracks[cs].setCode (0, 0); }
    { // a bar for each language, the grid only holds the kick
        kicks (*trade, "c4' . . . . . . . c4 . . . . . . .  c4' . . . . . . . c4 . . . . . . .  c4' . . . . . . . c4 . . . . . . .  c4' . . . c4' . . . c4 . c4 . c4 c4 c4 c4"); for (int t : { ck, pd, cs, sc }) trade->tracks[(size_t) t].setCode (0, -1); trade->tracks[ck].setCode (0, 0); trade->tracks[ck].setCode (16, -1); trade->tracks[pd].setCode (16, 1); trade->tracks[pd].setCode (32, 0); trade->tracks[cs].setCode (32, 0); trade->tracks[cs].setCode (48, -1); trade->tracks[sc].setCode (48, 0); }
    { // five beats a bar
        Writer w { *five }; for (int l = 0; l < 60; l += 20) { w.chop (brk, chopI, l, l == 40 ? "0.2.0.0a2.0.2.a22222" : "0.2.0.0a2.0.2.a.5.2."); Writer { *five }.notes (kick, kickI, l, 2, "c4' . c4 . . c4 . c4 . c4"); Writer { *five }.notes (sub, subI, l, 2, l == 40 ? "g1' . g1 b1 . g1 . d2 . f2" : "c2' . c2 eb2 . c2 . g1 . bb1", 112); Writer { *five }.notes (pluck, pluckI, l, 4, l == 40 ? "g4|b4|d5 . . g4|b4|f5 ." : "c5|eb5|g5 . . c5|eb5|ab5 .", 84); } roll (*five, { { 7, 4 }, { 19, 6 }, { 27, 4 }, { 39, 8 }, { 56, 3 }, { 57, 4 }, { 58, 6 }, { 59, 8 } }); five->tracks[sc].setCode (0, 0); five->tracks[pd].setCode (0, 0); five->tracks[ck].setCode (0, -1); five->tracks[cs].setCode (0, -1); }
    { glass (*calm, 92); low (*calm, "c2' . . . . . . .  ab1' . . . . . g1 ."); for (int t : { ck, pd, cs, sc }) calm->tracks[(size_t) t].setCode (0, -1); calm->tracks[cs].setCode (0, 1); calm->tracks[sc].setCode (0, 1); calm->tracks[ck].setCode (48, 0); calm->tracks[ck].setCode (63, -1); }
    { Writer w { *wild }; w.chop (brk, chopI, 0, "02.202a022.00aff" "0.2220.2a0a2.222" "2a0a.0.0a.a.0202" "0a2a0a2addddffff"); for (int l = 0; l < 64; ++l) { const int r = std::array { 0, 0, 3, 0, 0, 0, 4, 0, 0, 0, 0, 6, 0, 0, 4, 8 }[(size_t) l % 16]; if (r) cmd (*wild, brk, l, 'R', r); if (l % 32 == 21) cmd (*wild, brk, l, 'B', 1); } for (int l = 32; l < 48; l += 4) wild->tracks[brk].cell (l, 0).step.bend = (float) (l - 32) / 2; wild->tracks[brk].cell (56, 0).step.speed = 2;
      kicks (*wild, four); low (*wild, bassA); glass (*wild, 88); wild->tracks[pd].setCode (0, 0); wild->tracks[ck].setCode (0, 1); wild->tracks[cs].setCode (0, 0); wild->tracks[sc].setCode (0, -1); wild->tracks[sc].setCode (48, 0); }
    { Writer { *end }.notes (pluck, pluckI, 0, 4, "c5' g4 eb5 g4 c5 = ", 80); Writer { *end }.chop (brk, chopI, 0, "0"); Writer { *end }.notes (sub, subI, 0, 16, "c2 . =", 100); Writer { *end }.notes (kick, kickI, 0, 1, "c4'"); for (int t : { ck, pd, sc }) end->tracks[(size_t) t].setCode (0, -1); end->tracks[cs].setCode (0, 1); end->tracks[cs].setCode (40, -1); }
    s->patterns = { intro, a, b, trade, five, calm, wild, end }; s->order = { 0, 1, 2, 1, 2, 3, 4, 4, 5, 3, 6, 4, 4, 6, 7 };
    speak (*s, ck, 0, "ck", R"CK(
// teeth
// A snare that rolls: every eighth it rolls the dice for how many hits, and for how far they climb.
Noise n => BPF f => ADSR e => dac;  SinOsc s => e;  0.3 => s.gain;  2 => f.Q;  1.6 => n.gain;
e.set(0.5::ms, 45::ms, 0, 1::ms);
[1, 2, 3, 4, 6, 8, 12] @=> int many[];
while (true)
{
    TL.sync(0.5);
    many[Math.random2(0, 6)] => int hits;
    Math.random2f(0.94, 1.12) => float climb;
    Math.random2f(900, 2600) => float freq;
    for (0 => int i; i < hits; i++)
    {
        freq => f.freq;  freq / 9 => s.freq;  climb *=> freq;
        e.keyOn();  TL.beat() * 0.48 / hits => now;
    }
}
)CK");
    speak (*s, ck, 1, "ck", R"CK(
// splinters
// The glass tune from the grid, broken: ChucK hears which note it is ("note4") and throws pieces of it.
SinOsc m => SinOsc s => ADSR e => Pan2 p => dac;  2 => s.sync;  0.16 => s.gain;  e.set(1::ms, 60::ms, 0, 1::ms);
while (true)
{
    TL.on("note4") => now;
    if (Math.random2(0, 2) == 0) continue;
    TL.value("note4") => float note;
    Math.random2(2, 5) => int pieces;
    for (0 => int i; i < pieces; i++)
    {
        Std.mtof(note + 12 * Math.random2(0, 2)) => s.freq;  s.freq() * 1.41 => m.freq;  400 => m.gain;
        Math.random2f(-0.8, 0.8) => p.pan;
        e.keyOn();  TL.beat() / 8 => now;
    }
}
)CK");
    speak (*s, pd, 0, "pd", R"PD(#N canvas 80 60 620 420 12;
#X obj 20 60 r !ch2;
#X obj 20 90 t b b;
#X msg 20 130 1 0.5 \, 0 170 8;
#X msg 240 130 1 0 \, 0 60 0;
#X obj 20 170 vline~;
#X obj 240 170 vline~;
#X obj 240 210 expr~ 44 + 420 * $v1 * $v1 * $v1;
#X obj 240 240 osc~;
#X obj 20 280 *~;
#X obj 20 310 *~ 6;
#X obj 20 340 expr~ tanh($v1) * 0.6;
#X obj 20 370 lop~ 5000;
#X obj 20 400 dac~;
#X text 20 16 Every kick in the grid (channel 2) fires this one under it.;
#X connect 0 0 1 0;
#X connect 1 0 2 0;
#X connect 1 1 3 0;
#X connect 2 0 4 0;
#X connect 3 0 5 0;
#X connect 4 0 8 0;
#X connect 5 0 6 0;
#X connect 6 0 7 0;
#X connect 7 0 8 1;
#X connect 8 0 9 0;
#X connect 9 0 10 0;
#X connect 10 0 11 0;
#X connect 11 0 12 0;
#X connect 11 0 12 1;
)PD");
    speak (*s, pd, 1, "pd", R"PD(#N canvas 80 60 620 420 12;
#X obj 20 60 tl-clock 4;
#X obj 20 90 random 9;
#X obj 20 120 * 6;
#X obj 20 150 + 30;
#X obj 20 180 t f b;
#X obj 20 210 mtof;
#X obj 20 240 osc~;
#X obj 20 270 *~ 900;
#X obj 20 300 +~ 300;
#X obj 20 330 osc~;
#X obj 20 360 *~;
#X msg 240 210 1 1 \, 0 85 3;
#X obj 240 240 vline~;
#X obj 20 390 *~ 0.4;
#X obj 20 420 dac~;
#X text 20 16 A machine that talks in sixteenths.;
#X connect 0 0 1 0;
#X connect 1 0 2 0;
#X connect 2 0 3 0;
#X connect 3 0 4 0;
#X connect 4 0 5 0;
#X connect 4 1 11 0;
#X connect 5 0 6 0;
#X connect 6 0 7 0;
#X connect 7 0 8 0;
#X connect 8 0 9 0;
#X connect 9 0 10 0;
#X connect 11 0 12 0;
#X connect 12 0 10 1;
#X connect 10 0 13 0;
#X connect 13 0 14 0;
#X connect 13 0 14 1;
)PD");
    speak (*s, cs, 0, "cs", R"CS(
; tin
; Struck metal on the off-beats, tuned to the song, a different piece each time.
instr clock
  ksix = int(chnget:k("beat") * 4 + 0.001)
  if changed2(ksix) == 1 then
    kdice = random:k(0, 1)
    if ksix % 4 == 2 || kdice > 0.72 then
      schedulek("tin", 0, 0.12 + kdice * 0.25, 72 + int(random:k(0, 4.99)) * 3, 0.16)
    endif
  endif
endin
instr tin
  aex = mpulse(p5 * 3, 0) + rand:a(expseg:k(p5, 0.01, 0.0005, 1, 0.0001))
  icps = cpsmidinn(p4)
  a1 = mode(aex, icps, 60) + mode(aex, icps * 2.71, 90) * 0.6 + mode(aex, icps * 5.18, 120) * 0.4
  a1 = tanh(a1 * 0.6 * linseg:k(1, p3, 0))
  aL, aR pan2 a1 * 0.5, random:i(0.1, 0.9)
  outs aL, aR
endin
schedule("clock", 0, -1)
)CS");
    speak (*s, cs, 1, "cs", R"CS(
; choir behind the glass
instr clock
  kbar = int(chnget:k("beat") / 4 + 0.001) % 4
  if changed2(kbar) == 1 then
    kroot = (kbar == 0 ? 48 : (kbar == 1 ? 44 : (kbar == 2 ? 46 : 43)))
    kthird = (kbar == 0 ? 3 : 4)
    schedulek("voice", 0, 1.6, kroot, 0.3)
    schedulek("voice", 0, 1.6, kroot + kthird, 0.7)
    schedulek("voice", 0, 1.6, kroot + 7, 0.5)
    schedulek("voice", 0, 1.6, kroot + 12, 0.6)
  endif
endin
instr voice
  kamp = linsegr:k(0, 0.25, 0.1, p3 - 0.5, 0.08, 0.3, 0, 0.3, 0)
  asrc = buzz(kamp, cpsmidinn(p4) * (1 + poscil:k(0.005, 5 + p5)), 30, -1)
  av = butterbp(asrc, 650, 90) * 3 + butterbp(asrc, 1080, 110) * 2 + butterbp(asrc, 2650, 170)
  aL, aR pan2 av, p5
  aw1, aw2 reverbsc aL, aR, 0.82, 7000
  outs aL + aw1 * 0.5, aR + aw2 * 0.5
endin
schedule("clock", 0, -1)
)CS");
    speak (*s, sc, 0, "", R"SC(
// chews
// The break from the grid, in SuperCollider's mouth.
Pbind(\type, \sample, \sample, \break,
	\slice, Pdup(Pwrand([1, 2, 4], [4, 3, 2].normalizeSum, inf), Pwrand([0, 2, 5, 10, 15], [4, 5, 1, 3, 2].normalizeSum, inf)),
	\dur, Pdup(6, Pwrand([0.25, 0.125, 1/12, 1/16], [4, 4, 2, 1].normalizeSum, inf)),
	\rate, Pwrand([1, 1.5, -1, 2, 0.75], [6, 2, 2, 1, 1].normalizeSum, inf),
	\pan, Pwhite(-0.5, 0.5), \amp, 0.42)
)SC");
    speak (*s, sc, 1, "", R"SC(
// under the ice
{
	var f = 32.703 * [1, 1.005, 0.995, 2.004];
	var sig = RLPF.ar(Saw.ar(f).sum, LFNoise2.kr(0.6).exprange(90, 800), 0.4);
	sig = sig + (PinkNoise.ar * LFNoise2.kr(0.4).range(0, 0.1));
	Splay.ar([sig, DelayN.ar(sig, 0.03, 0.021)]) * 0.11 * Line.kr(0, 1, 2)
}
)SC");
    s->tracks[pd].code.names[0] = "under the kick"; s->tracks[pd].code.names[1] = "talks";
    fx (*s, brk, 0, fxDrive, { { 0, 0.32f }, { 3, 0.44f } }); fx (*s, brk, 0, fxComp, { { 4, 0.12f } }); fx (*s, kick, 0, fxDrive, { { 0, 0.5f }, { 3, 0.4f } }); fx (*s, pluck, 0, fxDelay, { { 1, 0.45f }, { 3, 1 }, { kMix, 0.28f } }); fx (*s, pluck, 0, fxReverb, { { 0, 0.75f }, { kMix, 0.32f } }); fx (*s, ck, 0, fxDelay, { { 1, 0.3f }, { 3, 1 }, { kMix, 0.18f } }); ceiling (*s); return s;
}

// ---- Thirteen Stairs: a prog band on paper. Sevens, fives, thirteens; two guitars with tab, bass, organ and drums.
static std::shared_ptr<Song> stairs()
{
    auto s = blank (144, "Thirteen Stairs"); enum { left, right, bass, keys, drums, code }; enum { gtrI, leadI, bassI, keyI, kitI };
    auto named = [] (InstPtr x, const char* n) { auto i = std::make_shared<Instrument> (*x); i->name = n; return i; }; s->instruments = { named (makeSynth (7), "Guitar"), named (makeSynth (5), "Lead guitar"), named (makeSynth (1), "Bass guitar"), named (makePiano(), "Piano"), named (makeRack (true), "Kit") };
    track (*s, left, "Guitar", 0.7f, 0.3f, 6); track (*s, right, "Lead guitar", 0.55f, 0.66f, 2); track (*s, bass, "Bass guitar", 0.55f); track (*s, keys, "Piano", 0.72f, 0.58f, 4); track (*s, drums, "Drums", 0.52f, 0.5f, 4); track (*s, code, "Air (code)", 0.6f);
    const int parts[] = { partGuitar, partGuitar, partBassGuitar, partPiano, partDrums, partOut }; for (int t = 0; t < 6; ++t) s->tracks[(size_t) t].part.as = parts[t]; s->sheet.composer = "Twinlane demo"; s->sheet.key = 1; s->sheet.minor = true;
    auto pat = [&] (int n) { return std::make_shared<Pattern> (n); }; auto a = pat (56), a2 = pat (56), b = pat (80), c = pat (52), c2 = pat (52), d = pat (96), e = pat (64);
    auto off = [&] (Pattern& p, std::initializer_list<std::pair<int, int>> which) { for (auto [t, n] : which) for (int k = 0; k < n; ++k) if (auto& x = p.tracks[(size_t) t].cell (0, k); x.note == kEmpty) x = { kOff, -1, -1, 0 }; };
    for (auto* p : { a.get(), a2.get() }) { // 7/8: a riff climbs, first alone, then all of them
        Writer w { *p }; const char* bars[] = { "e2' b2 e3 f#3 g3 b3 a3", "e2' b2 e3 g3 f#3 b3 d4", "c3' g3 c4 e4 d4 b3 g3", "d3' a3 d4 f#4 e4 d4 a3" }; const char* lows[] = { "e2' . e2 . e2 g2 a2", "e2' . e2 . e2 b2 d3", "c2' . c2 . c3 b2 g2", "d2' . d2 . d3 a2 f#2" };
        for (int k = 0; k < 4; ++k) { w.notes (left, gtrI, k * 14, 2, bars[k], 104); if (p == a2.get()) { w.notes (bass, bassI, k * 14, 2, lows[k], 108); w.drums (drums, kitI, k * 14, 0, k % 2 ? "X.....x.x....." : "X.....x..x...."); w.drums (drums, kitI, k * 14, 1, k == 3 ? "....X.....xoxX" : "....X.....X..."); w.drums (drums, kitI, k * 14, 4, "x.x.x.x.x.x.x."); } }
        if (p == a2.get()) { w.notes (right, leadI, 0, 2, "b4' . . . a4 g4 f#4  e4 . . . . . .  g4' . . . a4 b4 d5  a4 . . . . . =", 96); w.drums (drums, kitI, 0, 12, "X"); } else p->tracks[code].setCode (0, 0); }
    { // 5/4: stops, with the piano between them
        Writer w { *b }; const char* ch[] = { "e2|b2|e3", "g2|d3|g3", "a2|e3|a3", "c3|g3|c4" }; const char* lo[] = { "e2", "g2", "a2", "c2" }; const char* run[] = { "e4 g4 b4 e5 d5 b4", "g4 b4 d5 g5 f#5 d5", "a4 c5 e5 a5 g5 e5", "g4 c5 e5 g5 f#5 d#5" };
        for (int k = 0; k < 4; ++k) { const int l = k * 20; const String x (ch[k]), y (lo[k]); w.notes (left, gtrI, l, 2, x + "' . . " + x + " . " + x + "' = . . .", 110); w.notes (bass, bassI, l, 2, y + "' . . " + y + " . " + y + "' . " + y + " . " + y, 108); w.notes (keys, keyI, l + 8, 2, run[k], 88); w.drums (drums, kitI, l, 0, "X.....x...X...x....."); w.drums (drums, kitI, l, 1, k == 3 ? "....X.......X...xxXX" : "....X.......X......."); w.drums (drums, kitI, l, 13, "x...x...x...x...x..."); } w.drums (drums, kitI, 0, 12, "X"); w.notes (right, leadI, 0, 4, "b4' . d5 . b4  d5' . g5 . f#5  e5' . . c5 a4  g4' . b4 d#5 f#5", 92); b->tracks[code].setCode (0, -1); }
    for (auto* p : { c.get(), c2.get() }) { // 13/8: 3 + 3 + 3 + 4, in unison, the second time in harmony
        Writer w { *p }; for (int k = 0; k < 2; ++k) { const int l = k * 26; const char* r = k ? "e2' g2 bb2 a2' c3 eb3 d3' f3 ab3 g3' f#3 d3 b2" : "e2' g2 bb2 a2' c3 eb3 d3' f3 ab3 g3' eb3 c3 bb2"; w.notes (left, gtrI, l, 2, r, 112); w.notes (bass, bassI, l, 2, r, 104); if (p == c2.get()) { w.notes (right, leadI, l, 2, k ? "b4' d5 f5 e5' g5 bb5 a5' c6 eb6 d6' b5 a5 f#5" : "b4' d5 f5 e5' g5 bb5 a5' c6 eb6 d6' bb5 g5 f5", 96); w.notes (keys, keyI, l, 6, "e3|bb3|d4 a3|c4|eb4 d3|ab3|c4 g3|b3|f4", 84); } w.drums (drums, kitI, l, 0, "X.....X.....X.....X...x..."); w.drums (drums, kitI, l, 1, k ? "....x.....x.....x...X.xxXX" : "....x.....x.....x...X....."); w.drums (drums, kitI, l, 4, "x.x.x.x.x.x.x.x.x.x.x.x.x."); } w.drums (drums, kitI, 0, 12, "X"); off (*p, { { keys, 4 }, { right, 1 } }); }
    { // 6/4, wide open: the tune
        Writer w { *d }; w.notes (left, gtrI, 0, 2, "e2' b2 g3 b3 e4 b3 g3 b3 e4 b3 g3 b2  c3' g3 b3 e4 g4 e4 b3 e4 g4 e4 b3 g3  g2' d3 b3 d4 g4 d4 b3 d4 g4 d4 b3 d3  d3' a3 d4 f#4 a4 f#4 d4 f#4 a4 f#4 d4 a3", 88); w.notes (bass, bassI, 0, 4, "e2' . . b2 . g2  c2' . . g2 . e2  g2' . . d2 . b2  d2' . . a2 . f#2", 100);
        w.notes (right, leadI, 0, 4, "g5' . . f#5 e5 b4  e5 . . . d5 b4  d5' . . b4 g4 b4  a4 . . . . =", 98); w.notes (keys, keyI, 0, 12, "e3|b3|g4 e3|b3|f#4 c3|g3|e4 c3|g3|d4 g3|b3|d4 g3|b3|g4 d3|a3|f#4 d3|a3|e4", 72); for (int l = 0; l < 96; l += 24) { w.drums (drums, kitI, l, 0, "X.........x.x..........."); w.drums (drums, kitI, l, 1, "........X...........X..."); w.drums (drums, kitI, l, 13, "x...x...x...x...x...x..."); } w.drums (drums, kitI, 0, 12, "X"); w.drums (drums, kitI, 48, 12, "x"); d->tracks[code].setCode (0, 1); d->tracks[code].setCode (95, -1); }
    { Writer w { *e }; w.notes (left, gtrI, 0, 32, "e2|b2|e3|g3|b3|e4' c3|g3|c4|e4", 104); w.notes (bass, bassI, 0, 32, "e2' c2"); w.notes (keys, keyI, 0, 4, "e4 g4 b4 e5 b4 g4 f#4 b4  e4 g4 c5 e5 c5 g4 e4 =", 70); w.notes (right, leadI, 0, 32, "b4 g4", 80); for (int t = 0; t < 3; ++t) for (int k = 0; k < (t == left ? 6 : 1); ++k) e->tracks[(size_t) t].cell (60, k) = { kOff, -1, -1, 0 }; w.drums (drums, kitI, 0, 12, "X"); w.drums (drums, kitI, 0, 0, "X"); w.drums (drums, kitI, 32, 12, "x"); e->tracks[code].setCode (0, 0); e->tracks[code].setCode (56, -1); }
    for (auto* p : { a.get(), a2.get() }) p->bar = 14; b->bar = 20; for (auto* p : { c.get(), c2.get() }) p->bar = 26; d->bar = 24; s->patterns = { a, a2, b, c, c2, d, e }; s->order = { 0, 1, 1, 2, 3, 4, 1, 5, 5, 3, 4, 2, 6 }; s->master.level = 0.7f;
    fx (*s, left, 0, fxDrive, { { 0, 0.34f }, { 3, 0.42f } }); fx (*s, left, 0, fxCab, { { 0, 0.3f } }); fx (*s, right, 0, fxDrive, { { 0, 0.42f }, { 3, 0.4f } }); fx (*s, right, 0, fxCab, { { 0, 0.45f } }); fx (*s, right, 0, fxDelay, { { kMix, 0.22f } }); fx (*s, keys, 0, fxReverb, { { kMix, 0.2f } }); fx (*s, drums, 0, fxReverb, { { kMix, 0.1f } }); ceiling (*s);
    speak (*s, code, 0, "ck", R"CK(
// organ in the next room
[52, 52, 48, 50] @=> int root[];
SinOsc a[4];  Gain g => LPF f => JCRev r => dac;  0.25 => r.mix;  900 => f.freq;  0.03 => g.gain;
for (0 => int i; i < 4; i++) a[i] => g;
while (true)
{
    (TL.at() / 3.5 + 0.01) $ int => int bar;
    root[bar % 4] => int n;
    Std.mtof(n) => a[0].freq;  Std.mtof(n + 7) => a[1].freq;  Std.mtof(n + 12) => a[2].freq;  Std.mtof(n + 19) => a[3].freq;
    20::ms => now;
}
)CK");
    speak (*s, code, 1, "cs", R"CS(
; strings: they hear what the bass plays ("note3") and hold it, two octaves up
instr on_note3
  schedule("bow", 0, 2.4, p4 + 24, 0.3)
  schedule("bow", 0.1, 2.4, p4 + 31, 0.7)
endin
instr bow
  kamp = linsegr:k(0, 0.6, 0.02, p3 - 1.2, 0.015, 0.6, 0, 0.4, 0)
  asig = vco2(kamp, cpsmidinn(p4) * (1 + poscil:k(0.004, 5))) + vco2(kamp, cpsmidinn(p4) * 1.003)
  asig = butterlp(asig, 2200)
  aL, aR pan2 asig, p5
  aw1, aw2 reverbsc aL, aR, 0.85, 7000
  outs aL + aw1 * 0.5, aR + aw2 * 0.5
endin
)CS");
    return s;
}

static void report (const char* name, const std::shared_ptr<Song>& s, const juce::File& f)
{
    f.deleteFile(); { juce::FileOutputStream o (f); saveSong (*s, o); } juce::FileInputStream i (f); const auto back = loadSong (i); double lines = 0; for (int k : s->order) lines += s->patterns[(size_t) k]->lines;
    std::cout << name << ": " << f.getSize() / 1024 << " KB, " << lines / s->lpb / s->bpm * 60 << " s, " << (back ? "loads" : "DOES NOT LOAD") << "\n";
}
void writeDemos (const juce::File& folder) { folder.createDirectory(); report ("Four Minds", fourMinds(), folder.getChildFile ("Four Minds.twinlane")); report ("Glass Teeth", glassTeeth(), folder.getChildFile ("Glass Teeth.twinlane")); report ("Thirteen Stairs", stairs(), folder.getChildFile ("Thirteen Stairs.twinlane")); }

void writeSongs (const juce::File& folder)
{
    folder.createDirectory(); for (auto& [name, s] : std::initializer_list<std::pair<const char*, std::shared_ptr<Song>>> { { "Save Point - chiptune", chip() }, { "Paper Shredder - breakcore", breakcore() }, { "Long Exposure - trance", trance() } })
    {
        auto f = folder.getChildFile (String (name) + ".twinlane"); f.deleteFile(); { juce::FileOutputStream o (f); saveSong (*s, o); } juce::FileInputStream i (f); const auto back = loadSong (i); double lines = 0; for (int k : s->order) lines += s->patterns[(size_t) k]->lines;
        std::cout << name << ": " << f.getSize() / 1024 << " KB, " << lines / s->lpb / s->bpm * 60 << " s, " << (back ? "loads" : "DOES NOT LOAD") << "\n";
        for (int t : s->layout) // how loud each track is by itself, without its code, where it plays loudest
        {
            auto one2 = std::make_shared<Song> (*s); for (int k : s->layout) one2->tracks[(size_t) k].solo = k == t; one2->master.fx.clear(); const auto b = renderOffline (one2, 44100, true, 0, (juce::int64) (lines / s->lpb / s->bpm * 60 * 44100)); float top = 0; const int n = 44100 * 2; for (int k = 0; k + n < b.getNumSamples(); k += n) top = std::max (top, b.getRMSLevel (0, k, n)); std::cout << "    " << s->tracks[(size_t) t].name << ": " << juce::Decibels::gainToDecibels (top) << " dB, peak " << b.getMagnitude (0, b.getNumSamples()) << "\n";
        }
    }
}
