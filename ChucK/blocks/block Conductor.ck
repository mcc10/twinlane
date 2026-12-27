// conductor
// Sends a value that any block can use, in any language. It ticks softly so that you hear it work.
//   SuperCollider  ~get.(\sweep, 800)       ChucK  TL.get("sweep", 800)
//   Csound         chnget:k("@sweep")       Pd     r @sweep
Impulse i => LPF f => dac;  3000 => f.freq;
while (true)
{
    Math.random2f(200, 4000) => float v;
    TL.send("sweep", v);
    0.4 => i.next;
    TL.sync(1);
}
