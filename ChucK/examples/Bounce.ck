// tl-info effect Delay - echoes that jump from side to side
// beats 0.25 2
// feedback 0 0.95
// mix 0 1
0.5 => global float beats;
0.55 => global float feedback;
0.35 => global float mix;

Gain mid => DelayL a => Gain wetL => dac.left;
adc.left => mid;  adc.right => mid;  0.6 => mid.gain;
a => DelayL b => Gain wetR => dac.right;
b => Gain back => a;
4::second => a.max => b.max;
adc.left => dac.left;  adc.right => dac.right;
while (true)
{
    Math.min(beats * (TL.beat() / second), 3.9)::second => a.delay => b.delay;
    feedback => back.gain;
    mix * 1.6 => wetL.gain => wetR.gain;
    2::ms => now;
}
