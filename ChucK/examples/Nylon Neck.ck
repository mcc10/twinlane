// tl-info instrument Strings - a plucked string you can bend out of tune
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
