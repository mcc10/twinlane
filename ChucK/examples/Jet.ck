// tl-info effect Movement - a flanger
// rate 0.02 5 exp Hz
// depth 0 1
// feedback 0 0.95
0.15 => global float rate;
0.7 => global float depth;
0.6 => global float feedback;

UGen @ side[2];  adc.left @=> side[0];  adc.right @=> side[1];
DelayL line[2]; Gain back[2]; Gain out[2];
for (0 => int i; i < 2; i++)
{
    30::ms => line[i].max;
    side[i] => out[i];  side[i] => line[i] => out[i] => dac.chan(i);
    line[i] => back[i] => line[i];
    0.7 => out[i].gain;
}
0 => float phase;
while (true)
{
    rate * 0.0005 +=> phase;
    for (0 => int i; i < 2; i++)
    {
        (0.4 + (depth * 3.5 * (1 + Math.sin(2 * pi * phase + i * 0.9))))::ms => line[i].delay;
        feedback => back[i].gain;
    }
    0.5::ms => now;
}
