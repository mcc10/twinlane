// tl-info effect Delay - now and then a piece of the beat repeats itself
// chance 0 1
// piece: quarter, eighth, sixteenth, thirty-second
// times 2 16 steps
0.3 => global float chance;
2 => global int piece;
4 => global int times;
[1.0, 0.5, 0.25, 0.125] @=> float size[];

UGen @ side[2];  adc.left @=> side[0];  adc.right @=> side[1];
Gain dry[2]; LiSa loop[2];
for (0 => int i; i < 2; i++)
{
    side[i] => dry[i] => dac.chan(i);
    side[i] => loop[i] => dac.chan(i);
    4::second => loop[i].duration;
}
while (true)
{
    TL.beat() * size[piece] => dur d;
    if (d > 3.9::second) 3.9::second => d;
    for (0 => int i; i < 2; i++) { 0::ms => loop[i].recPos; 1 => loop[i].record; }
    d => now;
    for (0 => int i; i < 2; i++) 0 => loop[i].record;
    if (Math.random2f(0, 1) < chance)
    {
        for (0 => int i; i < 2; i++) 0 => dry[i].gain;
        for (0 => int n; n < times; n++)
        {
            for (0 => int i; i < 2; i++) { 0::ms => loop[i].playPos; loop[i].rampUp(2::ms); }
            Math.max(1, (d - 3::ms) / ms)::ms => now;
            for (0 => int i; i < 2; i++) loop[i].rampDown(2::ms);
            3::ms => now;
        }
        for (0 => int i; i < 2; i++) 1 => dry[i].gain;
    }
    TL.sync(size[piece]);
}
