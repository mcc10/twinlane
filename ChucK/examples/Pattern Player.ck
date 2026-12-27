// tl-info instrument Machines - hold a note and it plays a pattern in time with the song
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
