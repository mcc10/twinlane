// rolling bass
[0, 0, 12, 0, 3, 0, 10, 7] @=> int line[];
SawOsc s => LPF f => ADSR e => dac;  0.25 => s.gain;  5 => f.Q;
e.set(2::ms, 90::ms, 0.3, 40::ms);
while (true)
{
    TL.sync(0.25);
    (TL.at() * 4 + 0.5) $ int => int n;
    Std.mtof(33 + line[n % 8]) => s.freq;
    300 + 1500 * Math.random2f(0, 1) => f.freq;
    e.keyOn();  TL.beat() * 0.15 => now;  e.keyOff();
}
