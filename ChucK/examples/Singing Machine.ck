// tl-info instrument Voices - sings the vowel you pick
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
