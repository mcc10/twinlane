// tl-info instrument Drums - a drum on every key: kick, snare, hats, clap, toms, again each octave
// tune 0.5 2 exp
// length 0.3 3 exp
// dirt 0 1
1 => global float tune;
1 => global float length;
0.2 => global float dirt;

fun void note (int key, float velocity, Event off)
{
    key % 12 => int k;
    if (k == 0 || k == 1) kick(velocity, k == 0 ? 50 : 70);
    else if (k == 2 || k == 4) snare(velocity, k == 2 ? 190 : 260);
    else if (k == 3) clap(velocity);
    else if (k == 6 || k == 8) hat(velocity, 0.04);
    else if (k == 10) hat(velocity, 0.3);
    else tom(velocity, 80 + k * 14);
}
fun void kick (float v, float hz)
{
    SinOsc s => ADSR e => dac;  Impulse c => dac;
    v * 0.9 => s.gain;  v * 0.8 * dirt => c.next;
    e.set(1::ms, 300::ms * length, 0, 1::ms);  e.keyOn();
    for (0 => int i; i < 300 * length; i++) { hz * tune * (1 + 5 * Math.exp(-i / 14.0)) => s.freq; 1::ms => now; }
}
fun void snare (float v, float hz)
{
    TriOsc t => ADSR a => dac;  Noise n => BPF f => ADSR b => dac;
    hz * tune => t.freq;  v * 0.45 => t.gain;  v * (0.8 + dirt) => n.gain;  3200 * tune => f.freq;  0.6 => f.Q;
    a.set(1::ms, 90::ms * length, 0, 1::ms);  b.set(1::ms, 170::ms * length, 0, 1::ms);
    a.keyOn();  b.keyOn();  200::ms * length => now;
}
fun void clap (float v)
{
    Noise n => BPF f => ADSR e => dac;  1500 * tune => f.freq;  1.5 => f.Q;  v * 1.6 => n.gain;
    for (0 => int i; i < 3; i++) { e.set(1::ms, 9::ms, 0, 1::ms);  e.keyOn();  11::ms => now; }
    e.set(1::ms, 130::ms * length, 0, 1::ms);  e.keyOn();  150::ms * length => now;
}
fun void hat (float v, float secs)
{
    Noise n => HPF f => ADSR e => dac;  7500 * tune => f.freq;  v * 0.35 => n.gain;
    e.set(1::ms, secs * length * 1::second, 0, 1::ms);  e.keyOn();  secs * length * 1.1::second => now;
}
fun void tom (float v, float hz)
{
    SinOsc s => ADSR e => dac;  v * 0.7 => s.gain;
    e.set(1::ms, 250::ms * length, 0, 1::ms);  e.keyOn();
    for (0 => int i; i < 260 * length; i++) { hz * tune * (1 + 0.6 * Math.exp(-i / 40.0)) => s.freq; 1::ms => now; }
}
