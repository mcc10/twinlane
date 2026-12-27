// tl-info effect Delay - echoes in time with the song, darker each time
// beats 0.25 4
// feedback 0 0.98
// tone 300 9000 exp Hz
// mix 0 1
0.75 => global float beats;
0.5 => global float feedback;
2500 => global float tone;
0.35 => global float mix;

Gain in[2]; DelayL echo[2]; LPF dark[2]; Gain wet[2];
adc.left => in[0] => dac.left;    adc.right => in[1] => dac.right;
for (0 => int i; i < 2; i++)
{
    6::second => echo[i].max;
    in[i] => echo[i] => dark[i] => echo[i];       // round and round
    dark[i] => wet[i] => dac.chan(i);
}
while (true)
{
    Math.min(beats * (TL.beat() / second), 5.9)::second => dur time;
    for (0 => int i; i < 2; i++)
    {
        time => echo[i].delay;
        tone => dark[i].freq;
        feedback => dark[i].gain;
        mix * 1.6 => wet[i].gain;
    }
    2::ms => now;
}
