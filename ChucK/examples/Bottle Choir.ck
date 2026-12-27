// tl-info instrument Winds - breath over glass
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
