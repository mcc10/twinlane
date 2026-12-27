// tl-info effect Dirt - gentle overdrive: the wave multiplied by itself, twice
// drive 1 12 exp
// level 0 1
3 => global float drive;
0.7 => global float level;

UGen @ side[2];  adc.left @=> side[0];  adc.right @=> side[1];
Dyno hold[2]; Gain x[2]; Gain cube[2]; Gain third[2]; Gain out[2]; Gain a[2]; Gain b[2]; LPF soft[2];
for (0 => int i; i < 2; i++)
{
    hold[i].limit();  0.9 => hold[i].thresh;
    side[i] => x[i] => hold[i];
    3 => cube[i].op;
    hold[i] => cube[i];  hold[i] => a[i] => cube[i];  hold[i] => b[i] => cube[i];
    cube[i] => third[i] => out[i];  hold[i] => out[i] => soft[i] => dac.chan(i);
    -0.4 => third[i].gain;  9000 => soft[i].freq;
}
while (true)
{
    drive => x[0].gain => x[1].gain;
    level => out[0].gain => out[1].gain;
    2::ms => now;
}
