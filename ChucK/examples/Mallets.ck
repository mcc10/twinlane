// tl-info instrument Percussion - nine kinds of bar to hit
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
