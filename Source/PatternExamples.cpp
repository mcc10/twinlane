#include "Patterns.h"
namespace tl
{
// What the Patterns window offers. Each plays whatever instrument is chosen under Plays, on the channel under To.
const std::vector<PatternExample>& patternExamples()
{
    static const std::vector<PatternExample> all {
// ---------------------------------------------------------------- SuperCollider
{ "", "Pbind line", R"(// A Pbind that plays the instrument under Plays. degree, scale, octave, dur, legato, amp and chords all work.
Pbind(
	\scale, Scale.minor,
	\octave, 4,
	\degree, Pseq([0, 0, 7, 0, 3, 4, 2, Pwrand([4, 6, 9], [0.5, 0.3, 0.2])], inf),
	\dur, Pseq([0.5, 0.25, 0.25], inf),
	\legato, 0.8,
	\velocity, Pseq([110, 80, 90, 100], inf) + Pwhite(-8, 8)
)
)" },
{ "", "Bang: a new chord each time", R"(// ~bang runs for every bang: from the button, from its own clock, or from another channel's notes (all under Bang).
// n counts them. What it gives back is played: a pattern, or a single event.
~bang = { |n|
	var root = [0, 5, 3, 4].wrapAt(n);
	Pbind(
		\scale, Scale.minor, \octave, 4,
		\degree, Pseq([root + [0, 2, 4]], 1),
		\strum, 0.05, \dur, 2, \legato, 0.9, \velocity, 90
	)
};
)" },
{ "", "Drums, three lines at once", R"(// Ppar plays patterns side by side. The numbers are General MIDI drums, so choose a drum rack or a kit under Plays.
Ppar([
	Pbind(\midinote, 36, \dur, Pseq([1, 0.75, 0.25, 1, 1], inf), \velocity, 115),
	Pbind(\midinote, Pseq([Rest(), 38], inf), \dur, 1, \velocity, 105),
	Pbind(\midinote, 42, \dur, Pwrand([0.25, Pseq([0.125], 2)], [0.85, 0.15], inf), \velocity, Pseq([95, 50, 70, 50], inf))
])
)" },
{ "", "Euclid against a random walk", R"(// 5 hits spread over 8 steps, and a melody that wanders. Turn on Own BPM and drag it to pull this away from the song.
var hits = { |k, n| n.collect { |i| ((i * k) % n) < k } };
Pbind(
	\scale, Scale.dorian, \octave, 5,
	\hit, Pseq(hits.(5, 8), inf),
	\degree, Pbrown(-4, 9, 2, inf),
	\dur, 0.25, \legato, 0.6,
	\velocity, Pexprand(60, 115, inf),
	\type, Pif(Pkey(\hit), \note, \rest)
)
)" },
{ "", "One pattern, many channels", R"(// \track sends a note to another channel of the song by its number, and \inst picks another instrument by its number in the list.
Pbind(
	\scale, Scale.minorPentatonic, \octave, 4,
	\degree, Pseq([0, 2, 4, 5, 7, 5, 4, 2], inf),
	\track, Pseq([1, 2], inf),
	\dur, 0.25
)
)" },
// ---------------------------------------------------------------- Pure Data
{ "pd", "Step sequence", R"(#N canvas 200 200 700 420 12;
#X text 20 12 tl-step counts sixteenths of this pattern's clock. makenote and noteout play the instrument under Plays.;
#X obj 20 50 r tl-step;
#X obj 20 85 mod 8;
#X obj 20 120 sel 0 2 3 5 6 7;
#X msg 20 165 36;
#X msg 80 165 48;
#X msg 140 165 36;
#X msg 200 165 43;
#X msg 260 165 46;
#X msg 320 165 48;
#X obj 20 230 makenote 100 110;
#X obj 20 275 noteout;
#X text 170 230 loudness and length in ms;
#X text 110 275 noteout 2 to 16 is that channel of the song;
#X connect 1 0 2 0;
#X connect 2 0 3 0;
#X connect 3 0 4 0;
#X connect 3 1 5 0;
#X connect 3 2 6 0;
#X connect 3 3 7 0;
#X connect 3 4 8 0;
#X connect 3 5 9 0;
#X connect 4 0 10 0;
#X connect 5 0 10 0;
#X connect 6 0 10 0;
#X connect 7 0 10 0;
#X connect 8 0 10 0;
#X connect 9 0 10 0;
#X connect 10 0 11 0;
#X connect 10 1 11 1;
)" },
{ "pd", "Bang: a chord", R"(#N canvas 200 200 700 420 12;
#X text 20 12 tl-bang is the Bang button \, its own clock \, or another channel's notes. Choose under Bang.;
#X obj 20 50 r tl-bang;
#X obj 20 85 random 4;
#X obj 20 120 sel 0 1 2 3;
#X msg 20 160 48;
#X msg 80 160 53;
#X msg 140 160 51;
#X msg 200 160 55;
#X obj 20 215 t f f f;
#X obj 80 250 + 7;
#X obj 140 250 + 12;
#X obj 20 300 makenote 95 900;
#X obj 20 340 noteout;
#X connect 1 0 2 0;
#X connect 2 0 3 0;
#X connect 3 0 4 0;
#X connect 3 1 5 0;
#X connect 3 2 6 0;
#X connect 3 3 7 0;
#X connect 4 0 8 0;
#X connect 5 0 8 0;
#X connect 6 0 8 0;
#X connect 7 0 8 0;
#X connect 8 0 11 0;
#X connect 8 1 9 0;
#X connect 8 2 10 0;
#X connect 9 0 11 0;
#X connect 10 0 11 0;
#X connect 11 0 12 0;
#X connect 11 1 12 1;
)" },
{ "pd", "Bang: a burst that slows down", R"(#N canvas 200 200 700 420 12;
#X text 20 12 A bang starts eight notes \, each one a little later than the last. The first number is the gap in ms.;
#X obj 20 50 r tl-bang;
#X obj 20 85 t b b;
#X msg 140 120 40;
#X obj 20 120 0;
#X msg 230 120 0;
#X obj 20 175 f;
#X obj 80 175 + 1;
#X obj 20 215 t f f f;
#X obj 220 250 sel 7;
#X obj 120 250 * 30;
#X obj 120 285 + 40;
#X obj 120 320 delay;
#X obj 20 285 + 60;
#X obj 20 330 makenote 90 60;
#X obj 20 370 noteout;
#X msg 220 285 stop;
#X connect 1 0 2 0;
#X connect 2 0 6 0;
#X connect 2 1 5 0;
#X connect 5 0 6 1;
#X connect 6 0 7 0;
#X connect 6 0 8 0;
#X connect 7 0 6 1;
#X connect 8 0 13 0;
#X connect 8 1 10 0;
#X connect 8 2 9 0;
#X connect 10 0 11 0;
#X connect 11 0 12 0;
#X connect 12 0 6 0;
#X connect 13 0 14 0;
#X connect 14 0 15 0;
#X connect 14 1 15 1;
)" },
// ---------------------------------------------------------------- Csound
{ "cs", "metro and trigseq", R"(; Csound's own sequencer: metro gives the pulse, trigseq reads the next step from tables, schedkwhen starts a note.
; noteondur2 plays the instrument under Plays: channel 1 is this pattern's own, 2 to 16 are those channels of the song.
ginotes ftgen 0, 0, 8, -2, 36, 48, 36, 43, 39, 48, 46, 51
givels  ftgen 0, 0, 8, -2, 110, 70, 90, 80, 105, 70, 95, 85

instr clock
  kpulse = metro(chnget:k("bpm") / 60 * 4)          ; sixteenths of this pattern's own tempo
  knote init 0
  kvel  init 0
  trigseq kpulse, 0, 8, 0, ginotes, knote           ; trigger, first step, how many, where to begin, table
  trigseq kpulse, 0, 8, 0, givels, kvel
  schedkwhen kpulse, 0, 0, "play", 0, 0.1, knote, kvel
endin

instr play
  noteondur2 1, p4, p5, p3
endin

schedule("clock", 0, -1)
)" },
{ "cs", "seqtime: uneven steps", R"(; seqtime reads how long each step lasts from a table, so a rhythm is just a list of lengths. Here in beats.
gilens  ftgen 0, 0, -6, -2, 0.75, 0.75, 0.5, 0.25, 0.75, 1
ginotes ftgen 0, 0, -5, -2, 48, 55, 51, 58, 60

instr clock
  kbeat = 60 / chnget:k("bpm")                      ; how long a beat is: the unit of the lengths
  ktrig seqtime kbeat, 0, 6, 0, gilens
  knote init 0
  trigseq ktrig, 0, 5, 0, ginotes, knote            ; five notes over six lengths, so they shift against each other
  schedkwhen ktrig, 0, 0, "play", 0, 0.2, knote, 95
endin

instr play
  noteondur2 1, p4, p5, p3
endin

schedule("clock", 0, -1)
)" },
{ "cs", "An instrument that calls itself", R"(; Temporal recursion: each note plays, chooses the next one, and schedules itself for when that is due.
instr walk
  ibeat = 60 / chnget:i("bpm")
  noteondur2 1, p4, p5, ibeat * 0.2
  idur = (random:i(0, 1) < 0.7 ? 0.25 : 0.5)
  inext = p4 + int(random:i(-3, 4)) * 2
  inext = (inext < 48 ? 60 : (inext > 76 ? 60 : inext))
  schedule("walk", idur * ibeat, 0.1, inext, random:i(70, 115))
endin

schedule("walk", 0, 0.1, 60, 100)
)" },
{ "cs", "Bang: a flam that spreads", R"(; Every bang starts instr bang. It can last as long as you like by setting p3, and start others.
gkcount init 0
ginotes ftgen 0, 0, 4, -2, 45, 48, 43, 40

instr bang
  icount = i(gkcount)
  gkcount init icount + 1
  ibeat = 60 / chnget:i("bpm")
  inote = table:i(icount % 4, ginotes)
  i1 = 0
  while i1 < 4 do
    schedule("play", i1 * i1 * 0.06 * ibeat, 0.15, inote + i1 * 12 % 24, 110 - i1 * 15)
    i1 += 1
  od
endin

instr play
  noteondur2 1, p4, p5, p3
endin
)" },
// ---------------------------------------------------------------- ChucK
{ "ck", "Shreds side by side", R"(// In ChucK time only moves when you say so, and each shred moves its own.
// A Part is one line of music with its own place in time. step(key, loudness, beats) plays a note and goes on to
// exactly where the next belongs: it never drifts, and follows the tempo even while that is moving.

fun void bass()
{
    Part p;
    [36, 36, 48, 36, 39, 36, 46, 43] @=> int notes[];
    while (true) for (0 => int i; i < notes.size(); i++) p.step(notes[i], i % 4 == 0 ? 0.9 : 0.65, 0.25);
}

fun void top()
{
    Part p;  0.5 => p.gate;  0.2 => p.swing;
    [72, 75, 79, 82, 79] @=> int notes[];           // five against eight
    while (true) for (0 => int i; i < notes.size(); i++) p.step(notes[i], Math.random2f(0.4, 0.8), 0.25);
}

spork ~ bass();
spork ~ top();
while (true) 1::day => now;
)" },
{ "ck", "Phasing: the same line at two speeds", R"(// Two shreds play the same line. One is a hundredth faster, so they slide apart and meet again, after Steve Reich.
[64, 66, 71, 73, 74, 66, 64, 73, 71, 66, 74, 73] @=> int notes[];

fun void line(float speed, float loud)
{
    Part p;  speed => p.speed;  0.6 => p.gate;
    while (true) for (0 => int i; i < notes.size(); i++) p.step(notes[i], loud, 0.25);
}

spork ~ line(1.0, 0.8);
spork ~ line(1.01, 0.6);
while (true) 1::day => now;
)" },
{ "ck", "Time as a number: a ball that bounces", R"(// A duration is a value you can work with. Each bounce here waits a little less than the one before, down to the
// sample, and then the shred walks back onto the grid with join.
Part p;
while (true)
{
    0.5 => float gap;
    while (gap > 0.03)
    {
        TL.note(60, Math.sqrt(gap * 2), 40::ms);
        gap * TL.beat() => now;
        gap * 0.82 => gap;
    }
    TL.at() => p.at;
    p.join(4);                                      // the next bar
}
)" },
{ "ck", "Bang: a shred for each one", R"(// TL.bang() => now sleeps until the next bang. Each bang sporks a shred of its own, so they can overlap as they like.
[0, 3, 7, 10, 12, 15] @=> int steps[];

fun void run(int root)
{
    Part p;  0.7 => p.gate;
    for (0 => int i; i < steps.size(); i++) p.step(root + steps[i], 0.9 - 0.1 * i, 1.0 / 6);
    p.ratchet(root + 24, 0.7, 0.5, 6);              // six quick hits in half a beat, fading
}

[48, 53, 51, 55] @=> int roots[];
0 => int n;
while (true)
{
    TL.bang() => now;
    spork ~ run(roots[n % 4]);
    n++;
}
)" },
    };
    return all;
}
} // namespace tl
