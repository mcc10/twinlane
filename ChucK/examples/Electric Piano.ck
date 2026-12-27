// tl-info instrument Keys - the FM piano of the Synthesis ToolKit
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
