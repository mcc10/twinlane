// tl-info effect Movement - opens and closes in time, with a chance to skip
// per_beat 1 8 steps
// width 0.05 0.95
// skip 0 1
// depth 0 1
4 => global int per_beat;
0.5 => global float width;
0.1 => global float skip;
1 => global float depth;

adc.left => Envelope l => dac.left;
adc.right => Envelope r => dac.right;
2::ms => l.duration => r.duration;
while (true)
{
    TL.beat() / per_beat => dur step;
    if (Math.random2f(0, 1) >= skip) 1 => l.target => r.target;
    width * step => now;
    1 - depth => l.target => r.target;
    TL.sync(1.0 / per_beat);
}
