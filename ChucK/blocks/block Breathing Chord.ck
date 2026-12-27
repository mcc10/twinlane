// breathing chord
[45, 52, 57, 60, 64, 67] @=> int notes[];
LPF f => NRev r => dac;  0.2 => r.mix;  1.5 => f.Q;
SawOsc s[6];
for (0 => int i; i < 6; i++) { s[i] => f; Std.mtof(notes[i] + Math.random2f(-0.06, 0.06)) => s[i].freq; 0.05 => s[i].gain; }
while (true)
{
    500 + 1800 * (0.5 - 0.5 * Math.cos(2 * pi * TL.at() / 16)) => f.freq;      // open and closed again every four bars
    2::ms => now;
}
