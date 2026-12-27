// tl-info instrument Bass - one note at a time, with a filter that closes
// cutoff 60 4000 exp Hz
// sweep 0 5 lin oct
// decay 0.03 2 exp s
// res 0.7 12 exp
// sub 0 1
300 => global float cutoff;
2.5 => global float sweep;
0.25 => global float decay;
4 => global float res;
0.4 => global float sub;

fun void note (int key, float velocity, Event off)
{
    SawOsc saw => LPF a => LPF b => ADSR env => dac;
    SqrOsc low => a;
    Std.mtof(key) => saw.freq;  Std.mtof(key - 12) => low.freq;
    0.35 * velocity => saw.gain;  sub * 0.3 * velocity => low.gain;
    env.set(2::ms, 0::ms, 1, 40::ms);  env.keyOn();
    spork ~ close(a, b, velocity);
    off => now;
    env.keyOff();
    45::ms => now;
}
fun void close (LPF a, LPF b, float velocity)
{
    1.0 => float e;
    while (true)
    {
        Math.min(16000, cutoff * Math.pow(2, sweep * velocity * e)) => a.freq => b.freq;
        res => b.Q;
        Math.pow(0.05, 0.001 / decay) *=> e;
        1::ms => now;
    }
}
