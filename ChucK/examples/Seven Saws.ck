// tl-info instrument Synths - wide and bright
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
