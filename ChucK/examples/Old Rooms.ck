// tl-info effect Reverb - three reverbs from the 1960s to the 1980s
// room: chowning, stanford, cook
// mix 0 1
0 => global int room;
0.25 => global float mix;

UGen @ side[2];  adc.left @=> side[0];  adc.right @=> side[1];
JCRev j[2]; NRev n[2]; PRCRev p[2]; Gain dry[2];
for (0 => int i; i < 2; i++)
{
    side[i] => dry[i] => dac.chan(i);
    dry[i] => j[i] => dac.chan(i);  dry[i] => n[i] => dac.chan(i);  dry[i] => p[i] => dac.chan(i);
    1 => j[i].mix => n[i].mix => p[i].mix;
}
while (true)
{
    for (0 => int i; i < 2; i++)
    {
        (room == 0) * mix * 0.6 => j[i].gain;
        (room == 1) * mix * 0.8 => n[i].gain;
        (room == 2) * mix * 0.6 => p[i].gain;
    }
    5::ms => now;
}
