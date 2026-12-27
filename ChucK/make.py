"""Writes the examples. The files in examples are what Twinlane uses."""
import os
H=os.path.dirname(os.path.abspath(__file__))+'/examples/'
X={}
def x(name,info,code): X[name]='// tl-info '+info+'\n'+code.strip('\n')+'\n'
x('Tape Loop','effect Delay - echoes in time with the song, darker each time','''
// beats 0.25 4
// feedback 0 0.98
// tone 300 9000 exp Hz
// mix 0 1
0.75 => global float beats;
0.5 => global float feedback;
2500 => global float tone;
0.35 => global float mix;

Gain in[2]; DelayL echo[2]; LPF dark[2]; Gain wet[2];
adc.left => in[0] => dac.left;    adc.right => in[1] => dac.right;
for (0 => int i; i < 2; i++)
{
    6::second => echo[i].max;
    in[i] => echo[i] => dark[i] => echo[i];       // round and round
    dark[i] => wet[i] => dac.chan(i);
}
while (true)
{
    Math.min(beats * (TL.beat() / second), 5.9)::second => dur time;
    for (0 => int i; i < 2; i++)
    {
        time => echo[i].delay;
        tone => dark[i].freq;
        feedback => dark[i].gain;
        mix * 1.6 => wet[i].gain;
    }
    2::ms => now;
}
''')
x('Bounce','effect Delay - echoes that jump from side to side','''
// beats 0.25 2
// feedback 0 0.95
// mix 0 1
0.5 => global float beats;
0.55 => global float feedback;
0.35 => global float mix;

Gain mid => DelayL a => Gain wetL => dac.left;
adc.left => mid;  adc.right => mid;  0.6 => mid.gain;
a => DelayL b => Gain wetR => dac.right;
b => Gain back => a;
4::second => a.max => b.max;
adc.left => dac.left;  adc.right => dac.right;
while (true)
{
    Math.min(beats * (TL.beat() / second), 3.9)::second => a.delay => b.delay;
    feedback => back.gain;
    mix * 1.6 => wetL.gain => wetR.gain;
    2::ms => now;
}
''')
x('Jet','effect Movement - a flanger','''
// rate 0.02 5 exp Hz
// depth 0 1
// feedback 0 0.95
0.15 => global float rate;
0.7 => global float depth;
0.6 => global float feedback;

UGen @ side[2];  adc.left @=> side[0];  adc.right @=> side[1];
DelayL line[2]; Gain back[2]; Gain out[2];
for (0 => int i; i < 2; i++)
{
    30::ms => line[i].max;
    side[i] => out[i];  side[i] => line[i] => out[i] => dac.chan(i);
    line[i] => back[i] => line[i];
    0.7 => out[i].gain;
}
0 => float phase;
while (true)
{
    rate * 0.0005 +=> phase;
    for (0 => int i; i < 2; i++)
    {
        (0.4 + (depth * 3.5 * (1 + Math.sin(2 * pi * phase + i * 0.9))))::ms => line[i].delay;
        feedback => back[i].gain;
    }
    0.5::ms => now;
}
''')
x('Thicken','effect Movement - a chorus','''
// rate 0.05 5 exp Hz
// depth 0 1
// mix 0 1
0.4 => global float rate;
0.4 => global float depth;
0.5 => global float mix;

adc.left => Chorus l => dac.left;
adc.right => Chorus r => dac.right;
12::ms => l.baseDelay;  15::ms => r.baseDelay;
while (true)
{
    rate => l.modFreq;  rate * 1.13 => r.modFreq;
    depth * 0.3 => l.modDepth => r.modDepth;
    mix => l.mix => r.mix;
    2::ms => now;
}
''')
x('Old Rooms','effect Reverb - three reverbs from the 1960s to the 1980s','''
// room: chowning, stanford, cook
// mix 0 1
0 => global int room;
0.25 => global float mix;

UGen @ side[2];  adc.left @=> side[0];  adc.right @=> side[1];
JCRev j[2]; NRev n[2]; PRCRev p[2]; Gain dry[2];
for (0 => int i; i < 2; i++)
{
    side[i] => dry[i] => dac.chan(i);
    dry[i] => j[i] => dac.chan(i);  dry[i] => n[i] => dac.chan(i);  dry[i] => p[i] => dac.chan(i);
    1 => j[i].mix => n[i].mix => p[i].mix;
}
while (true)
{
    for (0 => int i; i < 2; i++)
    {
        (room == 0) * mix * 0.6 => j[i].gain;
        (room == 1) * mix * 0.8 => n[i].gain;
        (room == 2) * mix * 0.6 => p[i].gain;
    }
    5::ms => now;
}
''')
x('Random Steps','effect Filter - the filter jumps to another place on every step of the song','''
// steps: 1, 2, 3, 4, 6, 8
// low 60 2000 exp Hz
// high 500 12000 exp Hz
// res 0.7 12 exp
// smooth 0 1
3 => global int steps;
200 => global float low;
5000 => global float high;
4 => global float res;
0.2 => global float smooth;
[1, 2, 3, 4, 6, 8] @=> int often[];

adc.left => LPF l => dac.left;
adc.right => LPF r => dac.right;
800 => float to => float at;
fun void jump()
{
    while (true)
    {
        low * Math.pow(Math.max(1.0, high / low), Math.random2f(0, 1)) => to;
        TL.sync(1.0 / often[steps]);
    }
}
spork ~ jump();
while (true)
{
    (to - at) * (1 - smooth * 0.98) * 0.5 +=> at;
    Math.max(30, at) => l.freq => r.freq;
    res => l.Q => r.Q;
    1::ms => now;
}
''')
x('Beat Chopper','effect Movement - opens and closes in time, with a chance to skip','''
// per_beat 1 8 steps
// width 0.05 0.95
// skip 0 1
// depth 0 1
4 => global int per_beat;
0.5 => global float width;
0.1 => global float skip;
1 => global float depth;

adc.left => Envelope l => dac.left;
adc.right => Envelope r => dac.right;
2::ms => l.duration => r.duration;
while (true)
{
    TL.beat() / per_beat => dur step;
    if (Math.random2f(0, 1) >= skip) 1 => l.target => r.target;
    width * step => now;
    1 - depth => l.target => r.target;
    TL.sync(1.0 / per_beat);
}
''')
x('Stuck Record','effect Delay - now and then a piece of the beat repeats itself','''
// chance 0 1
// piece: quarter, eighth, sixteenth, thirty-second
// times 2 16 steps
0.3 => global float chance;
2 => global int piece;
4 => global int times;
[1.0, 0.5, 0.25, 0.125] @=> float size[];

UGen @ side[2];  adc.left @=> side[0];  adc.right @=> side[1];
Gain dry[2]; LiSa loop[2];
for (0 => int i; i < 2; i++)
{
    side[i] => dry[i] => dac.chan(i);
    side[i] => loop[i] => dac.chan(i);
    4::second => loop[i].duration;
}
while (true)
{
    TL.beat() * size[piece] => dur d;
    if (d > 3.9::second) 3.9::second => d;
    for (0 => int i; i < 2; i++) { 0::ms => loop[i].recPos; 1 => loop[i].record; }
    d => now;
    for (0 => int i; i < 2; i++) 0 => loop[i].record;
    if (Math.random2f(0, 1) < chance)
    {
        for (0 => int i; i < 2; i++) 0 => dry[i].gain;
        for (0 => int n; n < times; n++)
        {
            for (0 => int i; i < 2; i++) { 0::ms => loop[i].playPos; loop[i].rampUp(2::ms); }
            Math.max(1, (d - 3::ms) / ms)::ms => now;
            for (0 => int i; i < 2; i++) loop[i].rampDown(2::ms);
            3::ms => now;
        }
        for (0 => int i; i < 2; i++) 1 => dry[i].gain;
    }
    TL.sync(size[piece]);
}
''')
x('Shifted Voices','effect Pitch - two more voices, a set distance away','''
// one -24 24 steps st
// two -24 24 steps st
// dry 0 1
// wet 0 1
7 => global int one;
-12 => global int two;
1 => global float dry;
0.5 => global float wet;

Gain l => dac.left;   Gain r => dac.right;
adc.left => l;        adc.right => r;
Gain mid;  adc.left => mid;  adc.right => mid;  0.5 => mid.gain;
mid => PitShift a => Gain ga => dac.left;
mid => PitShift b => Gain gb => dac.right;
1 => a.mix => b.mix;
while (true)
{
    Math.pow(2, one / 12.0) => a.shift;
    Math.pow(2, two / 12.0) => b.shift;
    dry => l.gain => r.gain;
    wet * 1.5 => ga.gain => gb.gain;
    5::ms => now;
}
''')
x('Radio Tuning','effect Movement - ring modulation that drifts like a badly tuned radio','''
// carrier 1 4000 exp Hz
// drift 0 1
// mix 0 1
330 => global float carrier;
0.2 => global float drift;
0.6 => global float mix;

SinOsc c;  Gain l => dac.left;  Gain r => dac.right;
3 => l.op => r.op;                          // multiply what comes in
adc.left => Gain inL => l;  c => l;
adc.right => Gain inR => r;  c => r;
adc.left => Gain dryL => dac.left;  adc.right => Gain dryR => dac.right;
0 => float walk;
while (true)
{
    Math.random2f(-0.02, 0.02) +=> walk;  0.998 *=> walk;
    carrier * (1 + walk * drift * 4) => c.freq;
    mix * 1.5 => inL.gain => inR.gain;
    1 - mix => dryL.gain => dryR.gain;
    2::ms => now;
}
''')
x('Warm Push','effect Dirt - gentle overdrive: the wave multiplied by itself, twice','''
// drive 1 12 exp
// level 0 1
3 => global float drive;
0.7 => global float level;

UGen @ side[2];  adc.left @=> side[0];  adc.right @=> side[1];
Dyno hold[2]; Gain x[2]; Gain cube[2]; Gain third[2]; Gain out[2]; Gain a[2]; Gain b[2]; LPF soft[2];
for (0 => int i; i < 2; i++)
{
    hold[i].limit();  0.9 => hold[i].thresh;
    side[i] => x[i] => hold[i];
    3 => cube[i].op;
    hold[i] => cube[i];  hold[i] => a[i] => cube[i];  hold[i] => b[i] => cube[i];
    cube[i] => third[i] => out[i];  hold[i] => out[i] => soft[i] => dac.chan(i);
    -0.4 => third[i].gain;  9000 => soft[i].freq;
}
while (true)
{
    drive => x[0].gain => x[1].gain;
    level => out[0].gain => out[1].gain;
    2::ms => now;
}
''')
x('Sympathetic Strings','effect Filter - six strings that ring along with the sound','''
// root 24 60 steps
// chord: major, minor, fifths, open guitar
// ring 0.8 0.999
// mix 0 1
40 => global int root;
3 => global int chord;
0.985 => global float ring;
0.35 => global float mix;
[[0, 7, 12, 16, 19, 24], [0, 7, 12, 15, 19, 24], [0, 7, 12, 19, 24, 31], [0, 5, 10, 15, 19, 24]] @=> int notes[][];

adc.left => dac.left;  adc.right => dac.right;
Gain in;  adc.left => in;  adc.right => in;  0.025 => in.gain;
DelayA string[6]; OneZero damp[6]; Gain back[6]; Gain wet[2];
wet[0] => HPF h1 => dac.left;  wet[1] => HPF h2 => dac.right;  60 => h1.freq => h2.freq;
for (0 => int i; i < 6; i++)
{
    100::ms => string[i].max;
    in => string[i] => damp[i] => back[i] => string[i];
    string[i] => wet[i % 2];
}
while (true)
{
    for (0 => int i; i < 6; i++)
    {
        (1.0 / Math.mtof(root + notes[chord][i]))::second - 0.5::samp => string[i].delay;
        ring => back[i].gain;
    }
    mix * 3 => wet[0].gain => wet[1].gain;
    10::ms => now;
}
''')
x('Squash','effect Dynamics - a compressor','''
// threshold 0.02 1 exp
// ratio 1 20 exp
// attack 0.5 50 exp ms
// release 20 1000 exp ms
// gain 1 8 exp
0.15 => global float threshold;
4 => global float ratio;
5 => global float attack;
150 => global float release;
2 => global float gain;

adc.left => Dyno l => dac.left;
adc.right => Dyno r => dac.right;
l.compress();  r.compress();
while (true)
{
    threshold => l.thresh => r.thresh;
    1.0 / ratio => l.slopeAbove => r.slopeAbove;
    attack::ms => l.attackTime => r.attackTime;
    release::ms => l.releaseTime => r.releaseTime;
    gain => l.gain => r.gain;
    5::ms => now;
}
''')
# ---- instruments
x('Seven Saws','instrument Synths - wide and bright','''
// detune 0 0.5
// cutoff 200 12000 exp Hz
// attack 0.001 2 exp s
// release 0.02 5 exp s
0.12 => global float detune;
5000 => global float cutoff;
0.01 => global float attack;
0.4 => global float release;

fun void note (int key, float velocity, Event off)
{
    SawOsc s[7]; ADSR env[2]; LPF f[2];
    for (0 => int i; i < 2; i++) { f[i] => env[i] => dac.chan(i); cutoff => f[i].freq; env[i].set(attack::second, 0::ms, 1, release::second); env[i].keyOn(); }
    for (0 => int i; i < 7; i++) { s[i] => f[i % 2]; if (i == 3) s[i] => f[0]; Std.mtof(key + (i - 3) * detune / 3) => s[i].freq; Math.random2f(0, 1) => s[i].phase; velocity * 0.09 => s[i].gain; }
    off => now;
    env[0].keyOff();  env[1].keyOff();
    release::second => now;
}
''')
x('Electric Piano','instrument Keys - the FM piano of the Synthesis ToolKit','''
// bite 0 1
// tremolo 0 1
// speed 0.5 10 exp Hz
// release 0.05 2 exp s
0.4 => global float bite;
0.2 => global float tremolo;
5 => global float speed;
0.25 => global float release;

fun void note (int key, float velocity, Event off)
{
    Rhodey r => ADSR env => dac;
    Std.mtof(key) => r.freq;
    bite => r.controlOne;  tremolo * 0.3 => r.lfoDepth;  speed => r.lfoSpeed;
    env.set(1::ms, 0::ms, 1, release::second);  env.keyOn();
    0.7 => r.gain;
    velocity => r.noteOn;
    off => now;
    env.keyOff();
    release::second => now;
}
''')
x('Mallets','instrument Percussion - nine kinds of bar to hit','''
// bar: marimba, vibraphone, agogo, wood, reso, wood 2, beats, two fixed, clump
// stick 0 1
// place 0 1
1 => global int bar;
0.5 => global float stick;
0.4 => global float place;

fun void note (int key, float velocity, Event off)
{
    ModalBar m => dac;
    bar => m.preset;
    Std.mtof(key) => m.freq;
    stick => m.stickHardness;  place => m.strikePosition;
    2 => m.gain;
    velocity => m.strike;
    4::second => now;           // it rings as long as it likes
}
''')
x('Nylon Neck','instrument Strings - a plucked string you can bend out of tune','''
// place 0.05 0.95
// ring 0.9 1
// stretch 0 1
// release 0.02 2 exp s
0.4 => global float place;
0.99 => global float ring;
0.3 => global float stretch;
0.15 => global float release;

fun void note (int key, float velocity, Event off)
{
    StifKarp s => ADSR env => dac;
    Std.mtof(key) => s.freq;
    place => s.pickupPosition;  stretch => s.stretch;  ring => s.baseLoopGain;
    env.set(1::ms, 0::ms, 1, release::second);  env.keyOn();
    1.4 => s.gain;
    velocity => s.pluck;
    off => now;
    env.keyOff();
    release::second => now;
}
''')
x('Bottle Choir','instrument Winds - breath over glass','''
// breath 0 1
// vibrato 0 1
// release 0.05 4 exp s
0.2 => global float breath;
0.15 => global float vibrato;
0.4 => global float release;

fun void note (int key, float velocity, Event off)
{
    BlowBotl b[2];
    for (0 => int i; i < 2; i++)
    {
        b[i] => dac.chan(i);
        Std.mtof(key + i * 0.07) => b[i].freq;
        breath => b[i].noiseGain;  vibrato * 0.2 => b[i].vibratoGain;  4.5 + i * 0.4 => b[i].vibratoFreq;
        1.3 => b[i].gain;
        b[i].startBlowing(0.4 + velocity * 0.5);
    }
    off => now;
    for (0 => int i; i < 2; i++) b[i].stopBlowing(0.05);
    release::second => now;
}
''')
x('Ladder Bass','instrument Bass - one note at a time, with a filter that closes','''
// cutoff 60 4000 exp Hz
// sweep 0 5 lin oct
// decay 0.03 2 exp s
// res 0.7 12 exp
// sub 0 1
300 => global float cutoff;
2.5 => global float sweep;
0.25 => global float decay;
4 => global float res;
0.4 => global float sub;

fun void note (int key, float velocity, Event off)
{
    SawOsc saw => LPF a => LPF b => ADSR env => dac;
    SqrOsc low => a;
    Std.mtof(key) => saw.freq;  Std.mtof(key - 12) => low.freq;
    0.35 * velocity => saw.gain;  sub * 0.3 * velocity => low.gain;
    env.set(2::ms, 0::ms, 1, 40::ms);  env.keyOn();
    spork ~ close(a, b, velocity);
    off => now;
    env.keyOff();
    45::ms => now;
}
fun void close (LPF a, LPF b, float velocity)
{
    1.0 => float e;
    while (true)
    {
        Math.min(16000, cutoff * Math.pow(2, sweep * velocity * e)) => a.freq => b.freq;
        res => b.Q;
        Math.pow(0.05, 0.001 / decay) *=> e;
        1::ms => now;
    }
}
''')
x('Pattern Player','instrument Machines - hold a note and it plays a pattern in time with the song','''
// pattern: up, down, up and down, random, rising fifths
// per_beat 1 8 steps
// length 0.05 1
// tone 200 8000 exp Hz
0 => global int pattern;
4 => global int per_beat;
0.5 => global float length;
2500 => global float tone;
[[0, 3, 7, 10, 12, 15], [15, 12, 10, 7, 3, 0], [0, 7, 12, 15, 12, 7], [0, 3, 7, 10, 12, 15], [0, 7, 14, 21, 14, 7]] @=> int steps[][];

fun void note (int key, float velocity, Event off)
{
    TriOsc a => LPF f => ADSR env => dac;
    SqrOsc b => f;
    velocity * 0.4 => a.gain;  velocity * 0.12 => b.gain;
    env.set(3::ms, 80::ms, 0.5, 30::ms);
    spork ~ go(key, a, b, f, env) @=> Shred s;
    off => now;
    s.exit();
    env.keyOff();
    40::ms => now;
}
fun void go (int key, TriOsc a, SqrOsc b, LPF f, ADSR env)
{
    0 => int n;
    while (true)
    {
        n % 6 => int i;  if (pattern == 3) Math.random2(0, 5) => i;
        Std.mtof(key + steps[pattern][i]) => a.freq;  a.freq() * 2.003 => b.freq;
        tone => f.freq;
        env.keyOn();
        TL.beat() / per_beat * length => now;
        env.keyOff();
        TL.sync(1.0 / per_beat);
        n++;
    }
}
''')
x('Shred Cloud','instrument Machines - every note throws off a cloud of little ones','''
// density 2 60 exp Hz
// spread 0 24 steps st
// size 0.01 0.5 exp s
// release 0.1 6 exp s
18 => global float density;
12 => global int spread;
0.12 => global float size;
1.5 => global float release;
[0, 2, 3, 5, 7, 8, 10] @=> int scale[];

fun void note (int key, float velocity, Event off)
{
    Gain g => dac;  velocity * 0.5 => g.gain;
    spork ~ rain(key, g) @=> Shred s;
    off => now;
    s.exit();
    1 => float e;
    while (e > 0.01) { velocity * 0.5 * e => g.gain; Math.pow(0.01, 0.005 / release) *=> e; 5::ms => now; }
}
fun void rain (int key, Gain g)
{
    while (true)
    {
        Math.random2(0, spread) => int up;
        spork ~ drop(key + up / 12 * 12 + scale[up % 12 * 7 / 12], g);
        Math.random2f(0.3, 1.7) / density => float w;  w::second => now;
    }
}
fun void drop (int key, Gain g)
{
    SinOsc s => ADSR env => Pan2 p;  p.left => g;  p.right => g;
    Std.mtof(key) => s.freq;  0.2 => s.gain;
    env.set(size * 0.3::second, 0::ms, 1, size * 0.7::second);
    env.keyOn();  size * 0.3::second => now;
    env.keyOff();  size * 0.7::second => now;
}
''')
x('Box of Drums','instrument Drums - a drum on every key: kick, snare, hats, clap, toms, again each octave','''
// tune 0.5 2 exp
// length 0.3 3 exp
// dirt 0 1
1 => global float tune;
1 => global float length;
0.2 => global float dirt;

fun void note (int key, float velocity, Event off)
{
    key % 12 => int k;
    if (k == 0 || k == 1) kick(velocity, k == 0 ? 50 : 70);
    else if (k == 2 || k == 4) snare(velocity, k == 2 ? 190 : 260);
    else if (k == 3) clap(velocity);
    else if (k == 6 || k == 8) hat(velocity, 0.04);
    else if (k == 10) hat(velocity, 0.3);
    else tom(velocity, 80 + k * 14);
}
fun void kick (float v, float hz)
{
    SinOsc s => ADSR e => dac;  Impulse c => dac;
    v * 0.9 => s.gain;  v * 0.8 * dirt => c.next;
    e.set(1::ms, 300::ms * length, 0, 1::ms);  e.keyOn();
    for (0 => int i; i < 300 * length; i++) { hz * tune * (1 + 5 * Math.exp(-i / 14.0)) => s.freq; 1::ms => now; }
}
fun void snare (float v, float hz)
{
    TriOsc t => ADSR a => dac;  Noise n => BPF f => ADSR b => dac;
    hz * tune => t.freq;  v * 0.45 => t.gain;  v * (0.8 + dirt) => n.gain;  3200 * tune => f.freq;  0.6 => f.Q;
    a.set(1::ms, 90::ms * length, 0, 1::ms);  b.set(1::ms, 170::ms * length, 0, 1::ms);
    a.keyOn();  b.keyOn();  200::ms * length => now;
}
fun void clap (float v)
{
    Noise n => BPF f => ADSR e => dac;  1500 * tune => f.freq;  1.5 => f.Q;  v * 1.6 => n.gain;
    for (0 => int i; i < 3; i++) { e.set(1::ms, 9::ms, 0, 1::ms);  e.keyOn();  11::ms => now; }
    e.set(1::ms, 130::ms * length, 0, 1::ms);  e.keyOn();  150::ms * length => now;
}
fun void hat (float v, float secs)
{
    Noise n => HPF f => ADSR e => dac;  7500 * tune => f.freq;  v * 0.35 => n.gain;
    e.set(1::ms, secs * length * 1::second, 0, 1::ms);  e.keyOn();  secs * length * 1.1::second => now;
}
fun void tom (float v, float hz)
{
    SinOsc s => ADSR e => dac;  v * 0.7 => s.gain;
    e.set(1::ms, 250::ms * length, 0, 1::ms);  e.keyOn();
    for (0 => int i; i < 260 * length; i++) { hz * tune * (1 + 0.6 * Math.exp(-i / 40.0)) => s.freq; 1::ms => now; }
}
''')
x('Singing Machine','instrument Voices - sings the vowel you pick','''
// vowel 0 1
// breath 0 1
// vibrato 0 1
// release 0.05 3 exp s
0.3 => global float vowel;
0.1 => global float breath;
0.2 => global float vibrato;
0.3 => global float release;
["eee", "ihh", "ehh", "aaa", "ahh", "aww", "ohh", "uhh", "uuu", "ooo"] @=> string all[];

fun void note (int key, float velocity, Event off)
{
    VoicForm v => ADSR env => dac;
    Std.mtof(key) => v.freq;
    all[Math.min(9, (vowel * 9.99) $ int) $ int] => v.phoneme;
    breath * 0.5 => v.unVoiced;  1 - breath * 0.5 => v.voiced;  vibrato * 0.15 => v.vibratoGain;
    env.set(30::ms, 0::ms, 1, release::second);  env.keyOn();
    0.9 => v.gain;
    velocity => v.noteOn;
    off => now;
    env.keyOff();
    release::second => now;
}
''')
os.makedirs(H,exist_ok=True)
for n,t in X.items(): open(H+n+'.ck','w').write(t)
print(len(X))
