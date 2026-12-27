// tl-info instrument Machines - every note throws off a cloud of little ones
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
