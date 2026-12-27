// tl-info effect Pitch - two more voices, a set distance away
// one -24 24 steps st
// two -24 24 steps st
// dry 0 1
// wet 0 1
7 => global int one;
-12 => global int two;
1 => global float dry;
0.5 => global float wet;

Gain l => dac.left;   Gain r => dac.right;
adc.left => l;        adc.right => r;
Gain mid;  adc.left => mid;  adc.right => mid;  0.5 => mid.gain;
mid => PitShift a => Gain ga => dac.left;
mid => PitShift b => Gain gb => dac.right;
1 => a.mix => b.mix;
while (true)
{
    Math.pow(2, one / 12.0) => a.shift;
    Math.pow(2, two / 12.0) => b.shift;
    dry => l.gain => r.gain;
    wet * 1.5 => ga.gain => gb.gain;
    5::ms => now;
}
