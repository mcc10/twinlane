// tl-info effect Movement - ring modulation that drifts like a badly tuned radio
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
