// tl-info effect Filter - six strings that ring along with the sound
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
