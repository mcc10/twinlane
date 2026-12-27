// wandering tune
[0, 3, 5, 7, 10] @=> int scale[];
TriOsc s => ADSR e => NRev r => dac;
0.3 => s.gain;  0.12 => r.mix;  e.set(5::ms, 120::ms, 0.4, 150::ms);
0 => int at;
TL.sync(1);                                  // begin on a beat
while (true)
{
    Math.random2(-2, 2) +=> at;  Math.max(-5, Math.min(9, at)) $ int => at;
    Std.mtof(57 + 12 * Math.floor(at / 5.0) + scale[(at + 50) % 5]) => s.freq;
    e.keyOn();
    TL.beat() * 0.3 => now;
    e.keyOff();
    if (maybe) TL.sync(0.5); else TL.sync(0.25);
}
