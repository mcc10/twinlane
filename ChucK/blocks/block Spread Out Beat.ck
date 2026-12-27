// spread out beat
// Euclid's way: so many hits, as evenly as they go, over so many sixteenths
[0.0, 2200.0, 8000.0] @=> float colour[];  [0.0, 0.9, 0.4] @=> float loud[];  [0, 120, 40] @=> int length[];
fun void drum (int hits, int steps, int kind)
{
    0 => int n;
    while (true)
    {
        if ((n * hits) % steps < hits) spork ~ hit(kind);
        n++;
        TL.sync(0.25);                       // wait for the next sixteenth of the song
    }
}
fun void hit (int kind)
{
    if (kind == 0) { SinOsc s => ADSR e => dac; 0.7 => s.gain; e.set(1::ms, 200::ms, 0, 1::ms); e.keyOn(); for (0 => int i; i < 200; i++) { 50 + 180 * Math.exp(-i / 12.0) => s.freq; 1::ms => now; } }
    else { Noise n => BPF f => ADSR e => dac; colour[kind] => f.freq; 1.2 => f.Q; loud[kind] => n.gain; e.set(1::ms, length[kind]::ms, 0, 1::ms); e.keyOn(); 150::ms => now; }
}
spork ~ drum(5, 16, 0);
spork ~ drum(3, 8, 1);
spork ~ drum(11, 16, 2);
while (true) 1::day => now;
