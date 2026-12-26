#include "Score.h"
#include "Kits.h"
#include "Synth.h"
#include "Effects.h"

// The demo songs. Nothing here comes from a recording: every sound is a synth, the built-in kit and piano, or made below.
namespace tl
{
using juce::String;
namespace
{
struct Writer // fills tracks from short lines of text
{
    Pattern& p;
    static int note (const String& s) // "e2", "f#3", "bb2"; middle C is c4
    {
        const int k = String ("c d ef g a b").indexOfChar (s[0]); int at = 1, n = std::array<int, 12> { 0, 0, 2, 0, 4, 5, 0, 7, 0, 9, 0, 11 }[(size_t) k]; if (s[1] == '#') { ++n; ++at; } else if (s[1] == 'b' && s.length() > 2) { --n; ++at; } return n + 12 * (s.substring (at).getIntValue() + 1);
    }
    // One word a step: a note, notes together as e2|b2|e3, . for nothing, = to let go. ' after it is loud, , soft.
    void notes (int t, int inst, int line, int step, const String& text, int vol = 100, int base = 0) // base: the first column it uses
    {
        int held = 0;
        for (auto& w : juce::StringArray::fromTokens (text, " ", ""))
        {
            if (w.isEmpty()) continue; auto x = w.retainCharacters ("abcdefg#0123456789|="); const int v = w.containsChar ('\'') ? 124 : w.containsChar (',') ? std::max (1, vol * 6 / 10) : vol;
            if (x.isNotEmpty()) { const auto all = x == "=" ? juce::StringArray() : juce::StringArray::fromTokens (x, "|", ""); for (int c = 0; c < std::max ({ held, all.size(), x == "=" ? 1 : 0 }); ++c) p.tracks[(size_t) t].cell (line, base + c) = c < all.size() ? Cell { note (all[c]), inst, v, 0 } : Cell { kOff, -1, -1, 0 }; held = all.size(); } // strings that are not in the next chord are let go
            line += step;
        }
    }
    void triplet (int t, int inst, int line, const String& a, const String& b, const String& c, int span = 4) // three in the time of 'span' steps
    {
        const String* n[] = { &a, &b, &c }; for (int k = 0; k < 3; ++k) { const int at = (line * 256 * 3 + k * span * 256 + 1) / 3; p.tracks[(size_t) t].cell (at / 256, 0) = { note (*n[k]), inst, 104, at % 256 }; }
    }
    void drums (int t, int inst, int line, int pad, const String& text) // X loud, x normal, o soft, . nothing
    {
        for (int i = 0; i < text.length(); ++i) if (const auto c = text[i]; c != '.') { int k = 0; while (p.tracks[(size_t) t].cell (line + i, k).note != kEmpty && k < kCols - 1) ++k; p.tracks[(size_t) t].cell (line + i, k) = { 36 + pad, inst, c == 'X' ? 122 : c == 'x' ? 96 : 46, 0 }; }
    }
    void chop (int t, int inst, int line, const String& text, int vol = 112) // slices of a break, 0 to f
    {
        for (int i = 0; i < text.length(); ++i) if (const int s = String ("0123456789abcdef").indexOfChar (text[i]); s >= 0) p.tracks[(size_t) t].cell (line + i, 0) = { kSliceBase + s, inst, vol, 0 };
    }
};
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

// ---- A band, written to give the sheet music something to do: tab, two voices, chords, triplets, ties, odd bars, a transposing part and drums.
std::shared_ptr<Song> bandDemo()
{
    auto s = std::make_shared<Song>(); s->bpm = 132; s->lpb = 4; for (auto& t : s->tracks) t.overflow = ovSend;
    enum { rhythm, lead, bass, piano, sax, drums, ride, code }; enum { string, leadI, bassI, pianoI, saxI, kit };
    s->instruments = { makeSynth (7), makeSynth (5), makeSynth (1), makePiano(), makeSynth (5), makeRack (true) }; auto named = [&] (int i, const char* n) { auto x = std::make_shared<Instrument> (*s->instruments[(size_t) i]); x->name = n; s->instruments[(size_t) i] = x; }; named (string, "Guitar"); named (leadI, "Lead guitar"); named (saxI, "Sax"); named (kit, "Kit");
    const char* names[] = { "Guitar", "Lead guitar", "Bass guitar", "Piano", "Alto sax", "Drums", "Ride 3:4", "Code" }; const int parts[] = { partGuitar, partGuitar, partBassGuitar, partPiano, partAlto, partDrums, partDrums, partOut }; const int cols[] = { 6, 1, 1, 4, 1, 4, 1, 1 }; const float level[] = { 0.78f, 0.56f, 0.5f, 0.84f, 0.5f, 0.5f, 0.52f, 0.66f }, pan[] = { 0.36f, 0.6f, 0.5f, 0.66f, 0.42f, 0.5f, 0.6f, 0.5f };
    for (int t = 0; t < 8; ++t) { s->layout.push_back (t); auto& x = s->tracks[(size_t) t]; x.name = names[t]; x.part.as = parts[t]; x.cols = cols[t]; x.params[pVolume] = level[t]; x.params[pPan] = pan[t]; } std::sort (s->layout.begin(), s->layout.end()); s->layout.erase (std::unique (s->layout.begin(), s->layout.end()), s->layout.end());
    s->tracks[ride].num = 3; s->tracks[ride].den = 4; // one step is an eighth-note triplet
    s->sheet.title = "Paper Trail"; s->sheet.composer = "Twinlane demo"; s->sheet.key = 1; s->sheet.minor = true;
    auto pat = [&] (int lines) { return std::make_shared<Pattern> (lines); }; auto a = pat (64), b = pat (64), c = pat (56), d = pat (64);
    { // A: picked chords, then bass and drums
        Writer w { *a }; w.notes (rhythm, string, 0, 2, "e2' b2 e3 g3 b3 g3 e3 b2  c3' g3 b3 e4 b3 g3 e3 g3  g2' d3 g3 b3 d4 b3 g3 d3  d3' a3 d4 f#4 a4 f#4 d4 a3");
        w.notes (bass, bassI, 0, 2, "e2' . . e2 . . g2 .  c2' . . c2 . . e2 .  g2' . . g2 . . b2 .  d2' . . d2 . a2 f#2 .");
        w.notes (sax, saxI, 0, 2, ". . . . . . b4 .  . . g4 . . . . .  . . . . . . a4 .  . . f#4 . . . = .", 84); // held over the bar lines
        for (int l = 0; l < 64; l += 16) { w.drums (drums, kit, l, 0, "X.....x...x....."); w.drums (drums, kit, l, 3, "....x.......x..."); w.drums (drums, kit, l, 4, "x.o.x.o.x.o.x.o."); } w.drums (drums, kit, 60, 10, "x..."); w.drums (drums, kit, 61, 9, "x.."); w.drums (drums, kit, 62, 8, "xx");
        a->tracks[code].setCode (0, 0); // the code lane: pads come in under it
    }
    { // B: the tune, with triplets; chords pushed ahead of the beat; a shuffled ride against straight drums
        Writer w { *b }; w.notes (rhythm, string, 0, 2, "a2|e3|a3' . . a2|e3|a3 = . a2|e3|a3 .  e2|b2|e3' . . e2|b2|e3 = . e2|b2|e3 .  c3|g3|c4' . . c3|g3|c4 = . c3|g3|c4 .  b2|f#3|b3' . . b2|f#3|b3 . b2|f#3|b3, b2|f#3|b3' =");
        w.notes (lead, leadI, 0, 2, "e5' . . d5 c5 . . .  b4 . . . . . . .  g5' . . f#5 e5 . . .  d#5 . . . . . . ."); w.triplet (lead, leadI, 12, "a4", "b4", "c5"); w.triplet (lead, leadI, 24, "e4", "g4", "b4"); w.triplet (lead, leadI, 28, "e5", "d5", "b4"); w.triplet (lead, leadI, 44, "c5", "e5", "g5"); w.notes (lead, leadI, 56, 1, "b4 c5 d#5 f#5 a5 f#5 d#5 b4");
        b->tracks[lead].cell (16, 0).step.bend = 0; w.notes (bass, bassI, 0, 2, "a2' a2 . a2 . a2 g2 a2  e2' e2 . e2 . e2 g2 e2  c2' c2 . c2 . c2 b2 c3  b2' b2 . b2 . f#2 a2 b2");
        w.notes (piano, pianoI, 0, 4, "a2|a4|c5|e5 . e3|a4|c5 .  e2|g4|b4|e5 . b2|g4|b4 .  c3|g4|c5|e5 . g3|g4|c5 .  b2|f#4|a4|d#5 . a4|b4|d#5 =", 78);
        for (int l = 0; l < 64; l += 16) { w.drums (drums, kit, l, 0, "X.....x...x....."); w.drums (drums, kit, l, 1, l == 48 ? "....X.......xoxX" : "....X.......X..."); } w.drums (drums, kit, 0, 12, "X"); for (int l : { 62, 63 }) b->tracks[drums].cell (l, 3) = { 37, kit, 100, 128 }; // a roll into the next part
        for (int l = 0; l < 45; l += 3) w.drums (ride, kit, l, 13, l % 12 == 0 ? "X.o" : "x.o"); b->tracks[code].setCode (0, 1); b->tracks[code].setCode (48, -1);
    }
    { // C: in sevens, everybody together
        Writer w { *c }; w.notes (lead, leadI, 0, 1, "="); w.notes (sax, saxI, 0, 1, "="); for (int k = 0; k < 4; ++k) c->tracks[piano].cell (0, k) = { kOff, -1, -1, 0 }; for (int l = 0; l < 56; l += 14) { const bool last = l == 42; w.notes (rhythm, string, l, 1, last ? "e2|b2' e2 g2 . a2 . bb2 a2 . g2 . b2 d3 d#3" : "e2|b2' e2 g2 . a2 . bb2 a2 . g2 . e2 d3 .", 104); w.notes (bass, bassI, l, 1, last ? "e2' e2 g2 . a2 . bb2 a2 . g2 . b1 d2 d#2" : "e2' e2 g2 . a2 . bb2 a2 . g2 . e2 d2 ."); w.drums (drums, kit, l, 0, "X..x..x...x.x."); w.drums (drums, kit, l, 1, "....X.....X..."); w.drums (drums, kit, l, 4, "x.x.x.x.x.x.x."); }
        w.notes (sax, saxI, 28, 2, "b4' . a4 g4 . e4 .  d4 e4 . g4 . a4 bb4", 92); w.drums (drums, kit, 0, 12, "X"); c->tracks[code].setCode (0, 2); c->tracks[code].setCode (28, 1); c->tracks[code].setCode (42, 2);
    }
    { // D: big open chords, and the tune an octave down on the sax
        Writer w { *d }; w.notes (rhythm, string, 0, 16, "e2|b2|e3|g3|b3|e4' c3|e3|g3|c4|e4 g2|b2|d3|g3|b3|g4' d3|a3|d4|f#4"); w.notes (bass, bassI, 0, 4, "e2 . . b1 c2 . . e2 g2 . . f#2 d2 . . =");
        w.notes (sax, saxI, 0, 2, "g4 . . f#4 e4 . . .  e4 . . d4 c4 . . e4  d4 . . . g4 . a4 b4  a4 . . . . . . =", 88); w.notes (lead, leadI, 32, 2, "b4 . d5 . g5 . . .  f#5 . . . . . . =", 80);
        w.notes (piano, pianoI, 0, 2, "g4 b4 e5 b4 g4 b4 e5 b4  e4 g4 c5 g4 e4 g4 c5 g4  d4 g4 b4 g4 d4 g4 b4 g4  f#4 a4 d5 a4 d5 . . =", 74); w.notes (piano, pianoI, 0, 16, "e2|b2 c3|g3 g2|d3 d3|a3", 70, 1); for (int k = 1; k < 3; ++k) d->tracks[piano].cell (62, k) = { kOff, -1, -1, 0 };
        for (int l = 0; l < 64; l += 16) { w.drums (drums, kit, l, 0, "X.........x....."); w.drums (drums, kit, l, 1, "........X......."); w.drums (drums, kit, l, 13, "x...x...x...x..."); } w.drums (drums, kit, 0, 12, "X"); w.drums (drums, kit, 32, 12, "x"); d->tracks[code].setCode (0, 0); d->tracks[code].setCode (32, 1); d->tracks[code].setCode (60, -1);
    }
    s->patterns = { a, b, c, d }; s->order = { 0, 1, 0, 1, 2, 2, 3 }; s->master.level = 0.66f; // room above the loudest hits
    { auto& x = addFx (*s, rhythm, 0, fxDrive); x.v[0] = 0.3f; x.v[3] = 0.45f; } addFx (*s, rhythm, 0, fxCab).v[0] = 0.3f; { auto& x = addFx (*s, lead, 0, fxDrive); x.v[0] = 0.4f; x.v[3] = 0.4f; } addFx (*s, lead, 0, fxCab).v[0] = 0.45f; { auto& x = addFx (*s, lead, 0, fxDelay); x.v[kMix] = 0.25f; } addFx (*s, sax, 0, fxReverb).v[kMix] = 0.35f; addFx (*s, drums, 0, fxReverb).v[kMix] = 0.1f;
    auto& x = s->tracks[code].code;
    x.text[0] = "// air\n// Started and stopped by the code lane, next to the notes.\nPbind(\\instrument, \\cc_pad,\n\t\\midinote, Pseq([[52, 59, 67], [48, 55, 64], [55, 62, 71], [50, 57, 66]], inf),\n\t\\dur, 4, \\legato, 0.95, \\amp, 0.07)";
    x.text[1] = "// sparks\n(\nSynthDef(\\paper_spark, { |out, freq = 880, amp = 0.1, pan = 0|\n\tvar env = EnvGen.kr(Env.perc(0.002, 0.35), doneAction: 2);\n\tOut.ar(out, Pan2.ar(SinOsc.ar(freq, SinOsc.ar(freq * 3.01) * env * 1.5) * env, pan, amp));\n}).add;\nPbind(\\instrument, \\paper_spark, \\scale, Scale.minorPentatonic, \\root, 4, \\octave, 6,\n\t\\degree, Pbrown(0, 9, 2), \\dur, Prand([0.25, 0.25, 0.5, Rest(0.25)], inf),\n\t\\pan, Pwhite(-0.7, 0.7), \\amp, Pwhite(0.03, 0.08))\n)";
    x.text[2] = "// sevens\nPbind(\\instrument, \\cc_bass, \\midinote, 28 + Pseq([12, 24, 12, 19, 12, 22, 24], inf),\n\t\\dur, 0.5, \\legato, 0.4, \\amp, 0.16)";
    x.text[(size_t) kFxRow] = "// room\n{ |in| FreeVerb2.ar(in[0], in[1], 0.35, 0.8, 0.4) }"; x.setFx (kFxRow, true);
    return s;
}

// ---- Breaks: one sliced break, cut up in the grid and then by code, over lanes that do not line up.
std::shared_ptr<Song> breaksDemo()
{
    auto s = std::make_shared<Song>(); s->bpm = 160; s->lpb = 4; for (auto& t : s->tracks) t.overflow = ovSend;
    enum { brk, dust, sub, bells, acid, code }; enum { chopI, subI, bellI, acidI };
    { auto i = std::make_shared<Instrument> (*makeInstrument (makeBreak())); for (int k = 0; k < 16; ++k) i->slices.push_back (i->sample->length() / 16 * k); i->release = 0.01f; s->instruments = { i, makeSynth (2), makeSynth (6), makeSynth (1) }; auto n = std::make_shared<Instrument> (*s->instruments[acidI]); n->name = "Acid"; s->instruments[acidI] = n; }
    const char* names[] = { "Break", "Dust 3:2", "Sub", "Bells 5:4", "Acid", "Code" }; const float level[] = { 0.84f, 0.56f, 0.52f, 0.42f, 0.54f, 0.68f }, pan[] = { 0.5f, 0.3f, 0.5f, 0.68f, 0.44f, 0.5f }; s->layout.clear(); for (int t = 0; t < 6; ++t) { s->layout.push_back (t); auto& x = s->tracks[(size_t) t]; x.name = names[t]; x.params[pVolume] = level[t]; x.params[pPan] = pan[t]; }
    s->tracks[dust].num = 3; s->tracks[dust].den = 2; s->tracks[dust].sync = false; s->tracks[bells].num = 5; s->tracks[bells].den = 4; s->tracks[bells].sync = false; for (int t : { 2, 3 }) s->tracks[(size_t) t].part.as = 0; s->tracks[code].part.as = partOut; s->sheet.title = "Loose Threads"; s->sheet.composer = "Twinlane demo";
    auto pat = [&] { return std::make_shared<Pattern> (64); }; auto a = pat(), b = pat(), c = pat(), d = pat(), e = pat(); auto fx = [] (Pattern& p, int t, int line, char k, int v) { p.tracks[(size_t) t].fx[(size_t) line] = { k, v }; };
    const char* bellLine = "b5 . . f#5 . . . . d6 . . . . a5 . . . . . e6 . . c#6 . . . . . . f#5 . ."; auto air = [&] (Pattern& p, int from = 0) { Writer w { p }; w.notes (bells, bellI, from, 1, bellLine, 62); w.notes (bells, bellI, from + 32, 1, bellLine, 48); for (int l = 5; l < 64; l += 9) p.tracks[bells].cell (l, 0).step.prob = 0.6f; };
    auto low = [&] (Pattern& p) { Writer w { p }; w.notes (sub, subI, 0, 1, "b1' . . . . . . b1 . . = . . . f#1 .  . . . . a1 . . . . . . . = . . .  g1' . . . . . . g1 . . = . . . d2 .  . . . . c#2 . . . . . . . f#1 . = .", 112); p.tracks[sub].cell (20, 0).step.bend = 0; };
    auto grit = [&] (Pattern& p) { Writer w { p }; for (int l = 0; l < 64; l += 16) w.chop (dust, chopI, l, l % 32 ? "5..5.b..5...d.5." : "..5...5.b..5..f.", 70); for (int l = 0; l < 64; ++l) if (auto& x = p.tracks[dust].cell (l, 0); x.note >= 0) { x.step.prob = 0.65f; x.step.dec = 0.35f; x.step.pan = (float) ((l * 7) % 13) / 6.5f - 1; } };
    auto squelch = [&] (Pattern& p) { Writer w { p }; w.notes (acid, acidI, 0, 1, "b2' . b2 b3 . b2 d3 . b2 . a2' b2 . f#3 . b2  b2' . b2 b3 . c#3 d3 . e3 . d3' b2 . a2 b2 .  g2' . g2 g3 . g2 b2 . g2 . f#2' g2 . d3 . g2  a2' . a2 a3 . b2 c#3 . e3 . c#3' a2 a2 a2 a3 .", 92); for (int l = 0; l < 64; ++l) if (auto& x = p.tracks[acid].cell (l, 0); x.note >= 0) x.step.len = l % 3 ? 0.6f : 1.4f; p.tracks[acid].curves[pCutoff] = { { 0, 0.3f }, { 24, 0.62f }, { 32, 0.36f }, { 56, 0.8f }, { 63, 0.4f } }; };
    { // A: the break almost as it was, bells drifting over it
        Writer w { *a }; w.chop (brk, chopI, 0, "0.1.2.3.4.5.6.7.8.9.a.b.c.d.e.f."); w.chop (brk, chopI, 32, "0.1.2.3.4.5.6.708.9.a.b.c.d.eef2"); fx (*a, brk, 61, 'R', 3); air (*a); a->tracks[code].setCode (0, 0);
    }
    { // B: cut up
        Writer w { *b }; w.chop (brk, chopI, 0, "0.112.0.4.5a2.6." "8..92.a.cc.0e.2f" "0.112.0.4.a52..6" "2.2.a...4.2.dde."); for (int l : { 14, 30, 46 }) fx (*b, brk, l, 'R', 4); fx (*b, brk, 27, 'B', 0); fx (*b, brk, 52, 'R', 6); fx (*b, brk, 60, 'R', 8); fx (*b, brk, 61, 'R', 12); low (*b); air (*b); grit (*b); b->tracks[code].setCode (0, 0); b->tracks[code].setCode (32, 1); b->tracks[code].setCode (62, -1);
    }
    { // C: faster hands, the acid line in
        Writer w { *c }; w.chop (brk, chopI, 0, "0.0.2..02.5.a.27" "0.1.222.4.a.6.ff" "8.8.a..0a.d.2.a7" "a2a2.0.0ddddeeee"); fx (*c, brk, 7, 'R', 2); fx (*c, brk, 14, 'R', 6); fx (*c, brk, 22, 'R', 3); fx (*c, brk, 31, 'R', 8); fx (*c, brk, 39, 'B', 0); fx (*c, brk, 46, 'R', 5); for (int l = 56; l < 64; ++l) { fx (*c, brk, l, 'R', l < 60 ? 2 : 3 + (l - 60) * 2); auto& x = c->tracks[brk].cell (l, 0); x.step.bend = (float) (l - 56) * 1.5f; x.vol = 70 + (l - 56) * 7; } // a roll that climbs
        low (*c); squelch (*c); grit (*c); c->tracks[code].setCode (0, 1); c->tracks[code].setCode (16, 0); c->tracks[code].setCode (48, 3);
    }
    { // D: the grid lets go of the break and the code lane picks it up
        Writer w { *d }; w.chop (brk, chopI, 0, "0.......2......."); d->tracks[brk].cell (0, 0).step.speed = 0; w.chop (brk, chopI, 48, "4.4.2.2.a.a.ffff"); for (int l = 60; l < 64; ++l) fx (*d, brk, l, 'R', 4 + (l - 60) * 2); air (*d); squelch (*d); d->tracks[brk].setCode (0, 0); d->tracks[brk].setCode (32, 1); d->tracks[brk].setCode (48, -1); d->tracks[code].setCode (0, 0); d->tracks[code].setCode (32, 3); d->tracks[code].setCode (48, -1);
    }
    { // E: it falls apart: the break's own lane slows down and speeds up
        Writer w { *e }; w.chop (brk, chopI, 0, "0.1.2.3.4.5.6.7." "0...2...0.2.a..." "8.9.a.b.c.d.e.f." "0..............."); e->tracks[brk].cell (16, 0).step.speed = 0.5f; for (int l = 24; l < 32; ++l) if (auto& x = e->tracks[brk].cell (l, 0); x.note >= 0) x.step.bend = (float) (24 - l); air (*e); Writer { *e }.notes (sub, subI, 0, 16, "b1 g1 b1 =", 100); e->tracks[code].setCode (0, 0); e->tracks[code].setCode (24, 1); e->tracks[code].setCode (40, 2);
    }
    s->patterns = { a, b, c, d, e }; s->order = { 0, 1, 1, 2, 3, 2, 4 };
    { auto& x = addFx (*s, brk, 0, fxComp); x.v[4] = 0.12f; } { auto& x = addFx (*s, dust, 0, fxCrush); x.v[0] = 0.55f; x.v[1] = 0.45f; } { auto& x = addFx (*s, dust, 0, fxDelay); x.v[3] = 1; x.v[kMix] = 0.3f; } { auto& x = addFx (*s, bells, 0, fxDelay); x.v[1] = 0.55f; x.v[3] = 1; x.v[kMix] = 0.4f; } { auto& x = addFx (*s, bells, 0, fxReverb); x.v[0] = 0.8f; x.v[kMix] = 0.45f; } { auto& x = addFx (*s, acid, 0, fxDrive); x.v[0] = 0.4f; x.v[3] = 0.4f; } s->tracks[acid].params[pReso] = 0.62f;
    auto& k = s->tracks[brk].code; // on the break's own track, so its effects apply
    k.text[0] = "// shuffle the break\n// The same slices as in the grid, picked by dice.\nPbind(\\type, \\sample, \\sample, \\chopper,\n\t\\slice, Pwrand([0, 2, 10, 5, 13, 7], [4, 4, 2, 2, 1, 1].normalizeSum, inf),\n\t\\dur, Pwrand([0.5, 0.25, 0.125], [6, 3, 1].normalizeSum, inf),\n\t\\rate, Pwrand([1, 1.5, -1], [8, 1, 1].normalizeSum, inf), \\amp, 0.5)";
    k.text[1] = "// stutter\nPbind(\\type, \\sample, \\sample, \\chopper,\n\t\\slice, Pdup(Prand([2, 4, 6, 8], inf), Prand([0, 2, 10, 14], inf)),\n\t\\dur, Pdup(8, Prand([0.125, 0.25, 1/12], inf)),\n\t\\rate, Pseg(Pseq([1, 2, 0.7], inf), Pseq([4, 2, 2], inf)), \\amp, 0.45)";
    auto& x = s->tracks[code].code;
    x.text[0] = "// glass\nPbind(\\instrument, \\cc_pad, \\midinote, Pseq([[59, 66, 69, 73], [55, 62, 66, 69]], inf),\n\t\\dur, 8, \\legato, 0.9, \\detune, Pwhite(-1.5, 1.5), \\amp, 0.055)";
    x.text[1] = "// insects\n(\nSynthDef(\\loose_click, { |out, freq = 2000, amp = 0.1, pan = 0, rq = 0.05|\n\tvar sig = Ringz.ar(Impulse.ar(0), freq * [1, 1.51, 2.3], [0.03, 0.02, 0.01]).sum;\n\tDetectSilence.ar(sig, doneAction: 2);\n\tOut.ar(out, Pan2.ar(sig, pan, amp * EnvGen.kr(Env.perc(0, 0.2), doneAction: 2)));\n}).add;\nPbind(\\instrument, \\loose_click, \\freq, Pexprand(700, 7000),\n\t\\dur, Pn(Pgeom(0.5, 0.82, 14)), \\pan, Pwhite(-1.0, 1.0), \\amp, Pwhite(0.05, 0.16))\n)";
    x.text[2] = "// undertow\n{\n\tvar f = 61.735 * [0.5, 0.503];\n\tvar sig = LPF.ar(VarSaw.ar(f, 0, LFNoise1.kr(0.4).range(0.2, 0.8)), LFNoise2.kr(0.5).exprange(120, 900));\n\tsig * 0.16 * Line.kr(0, 1, 3)\n}";
    x.text[3] = "// signal\nPbind(\\instrument, \\cc_bass, \\scale, Scale.dorian, \\root, 11, \\octave, 5,\n\t\\degree, Pwalk((0..9), Prand([1, 2, -3, 4], inf), Pseq([1, -1], inf)),\n\t\\dur, Pseq([3, 3, 2, 1, 2, 1, 4], inf) / 4, \\legato, 0.3, \\amp, 0.09)";
    return s;
}
} // namespace

const juce::StringArray& demoNames() { static const juce::StringArray n { "Drum and bass, all synths", "Paper Trail: a band, for the sheet music", "Loose Threads: breaks and code" }; return n; }
std::shared_ptr<Song> demoSong (int k) { return k == 1 ? bandDemo() : k == 2 ? breaksDemo() : starterSong (true); }
} // namespace tl
