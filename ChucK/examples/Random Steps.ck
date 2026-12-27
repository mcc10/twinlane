// tl-info effect Filter - the filter jumps to another place on every step of the song
// steps: 1, 2, 3, 4, 6, 8
// low 60 2000 exp Hz
// high 500 12000 exp Hz
// res 0.7 12 exp
// smooth 0 1
3 => global int steps;
200 => global float low;
5000 => global float high;
4 => global float res;
0.2 => global float smooth;
[1, 2, 3, 4, 6, 8] @=> int often[];

adc.left => LPF l => dac.left;
adc.right => LPF r => dac.right;
800 => float to => float at;
fun void jump()
{
    while (true)
    {
        low * Math.pow(Math.max(1.0, high / low), Math.random2f(0, 1)) => to;
        TL.sync(1.0 / often[steps]);
    }
}
spork ~ jump();
while (true)
{
    (to - at) * (1 - smooth * 0.98) * 0.5 +=> at;
    Math.max(30, at) => l.freq => r.freq;
    res => l.Q => r.Q;
    1::ms => now;
}
