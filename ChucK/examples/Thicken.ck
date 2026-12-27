// tl-info effect Movement - a chorus
// rate 0.05 5 exp Hz
// depth 0 1
// mix 0 1
0.4 => global float rate;
0.4 => global float depth;
0.5 => global float mix;

adc.left => Chorus l => dac.left;
adc.right => Chorus r => dac.right;
12::ms => l.baseDelay;  15::ms => r.baseDelay;
while (true)
{
    rate => l.modFreq;  rate * 1.13 => r.modFreq;
    depth * 0.3 => l.modDepth => r.modDepth;
    mix => l.mix => r.mix;
    2::ms => now;
}
