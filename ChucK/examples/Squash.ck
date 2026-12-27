// tl-info effect Dynamics - a compressor
// threshold 0.02 1 exp
// ratio 1 20 exp
// attack 0.5 50 exp ms
// release 20 1000 exp ms
// gain 1 8 exp
0.15 => global float threshold;
4 => global float ratio;
5 => global float attack;
150 => global float release;
2 => global float gain;

adc.left => Dyno l => dac.left;
adc.right => Dyno r => dac.right;
l.compress();  r.compress();
while (true)
{
    threshold => l.thresh => r.thresh;
    1.0 / ratio => l.slopeAbove => r.slopeAbove;
    attack::ms => l.attackTime => r.attackTime;
    release::ms => l.releaseTime => r.releaseTime;
    gain => l.gain => r.gain;
    5::ms => now;
}
