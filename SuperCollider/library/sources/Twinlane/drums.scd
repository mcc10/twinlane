// Drums for the text tracker and the grid. Each line above a sound is one of its knobs: name, lowest, highest, how it runs, unit.

// tone 0 1 lin
// decay 0.05 2 exp s
// bend 1 8 lin x
SynthDef(\twKick, { |out = 0, freq = 50, amp = 0.8, pan = 0, decay = 0.5, tone = 0.5, bend = 3|
	var env = EnvGen.ar(Env.perc(0.001, decay), doneAction: 2), f = freq.clip(20, 400) * EnvGen.ar(Env([bend, 1], [0.03], -4));
	var sig = SinOsc.ar(f) * env + (HPF.ar(WhiteNoise.ar, 1500) * EnvGen.ar(Env.perc(0, 0.006)) * tone);
	Out.ar(out, Pan2.ar((sig * (1 + (tone * 3))).tanh, pan, amp));
})

// decay 0.03 1 exp s
// noise 0 1 lin
// body 0 1 lin
SynthDef(\twSnare, { |out = 0, freq = 200, amp = 0.6, pan = 0, decay = 0.2, noise = 0.7, body = 0.5|
	var e = EnvGen.ar(Env.perc(0.001, decay), doneAction: 2), t = EnvGen.ar(Env.perc(0.002, decay * 0.7));
	var sig = (HPF.ar(WhiteNoise.ar, 1200) * e * noise) + (SinOsc.ar(freq * [1, 1.52] * (1 + (t * 0.3))).sum * 0.5 * t * body);
	Out.ar(out, Pan2.ar((sig * 1.5).tanh, pan, amp));
})

// decay 0.01 1 exp s
// tone 3000 16000 exp Hz
// ring 0 1 lin
SynthDef(\twHat, { |out = 0, amp = 0.4, pan = 0, decay = 0.07, tone = 9000, ring = 0.4|
	var e = EnvGen.ar(Env.perc(0.001, decay), doneAction: 2);
	var sig = (WhiteNoise.ar * (1 - ring)) + (Pulse.ar([2030, 3110, 4173, 5510, 6230], 0.5).sum * 0.3 * ring);
	Out.ar(out, Pan2.ar(HPF.ar(BPF.ar(sig, tone, 0.6) * 2 + (HPF.ar(sig, 7000) * 0.4), 2500) * e, pan, amp));
})

// decay 0.05 1 exp s
// spread 0.003 0.05 exp s
// tone 500 6000 exp Hz
SynthDef(\twClap, { |out = 0, amp = 0.5, pan = 0, decay = 0.2, spread = 0.012, tone = 1500|
	var e = EnvGen.ar(Env.perc(0.001, decay), doneAction: 2) * 0.6 + [0, 1, 2, 3].collect { |i| EnvGen.ar(Env([0, 0, 1, 0], [i * spread + 0.0001, 0.0005, spread], [0, 0, -4])) }.sum;
	Out.ar(out, Pan2.ar(BPF.ar(WhiteNoise.ar, tone, 0.6) * e * 2, pan, amp));
})

// decay 0.05 2 exp s
// bend 0 2 lin oct
SynthDef(\twTom, { |out = 0, freq = 110, amp = 0.7, pan = 0, decay = 0.4, bend = 0.5|
	var e = EnvGen.ar(Env.perc(0.002, decay), doneAction: 2), sig = SinOsc.ar(freq * (2 ** (EnvGen.ar(Env.perc(0.001, 0.09)) * bend))) + (LPF.ar(PinkNoise.ar, 900) * 0.2);
	Out.ar(out, Pan2.ar((sig * 1.4).tanh * e, pan, amp));
})

// decay 0.01 0.5 exp s
// tone 2000 12000 exp Hz
// grain 10 200 exp Hz
SynthDef(\twShaker, { |out = 0, amp = 0.4, pan = 0, decay = 0.08, tone = 8000, grain = 60|
	var e = EnvGen.ar(Env([0, 1, 0], [decay * 0.35, decay], [2, -4]), doneAction: 2);
	Out.ar(out, Pan2.ar(BPF.ar(WhiteNoise.ar, tone, 1.2) * LFNoise1.kr(grain).range(0.4, 1) * e * 2, pan, amp));
})

// decay 0.02 1 exp s
// wander 0.5 20 exp Hz
// colour 200 6000 exp Hz
SynthDef(\twGlitch, { |out = 0, amp = 0.5, pan = 0, decay = 0.12, wander = 3, colour = 500|
	var e = EnvGen.ar(Env.perc(0.001, decay)), sig = HPF.ar(WhiteNoise.ar(0.6) * e, colour);
	sig = AllpassC.ar(sig, 0.2, LFNoise1.kr(wander).range(0.004, 0.06), 0.6);
	Line.kr(0, 1, decay + 0.6, doneAction: 2);
	Out.ar(out, Pan2.ar(sig * 1.5, pan, amp));
})

// ratio 0.2 9 lin x
// index 0 12 lin
// decay 0.02 3 exp s
// drive 0 1 lin
SynthDef(\twFmHit, { |out = 0, freq = 330, amp = 0.35, pan = 0, ratio = 1.41, index = 4, decay = 0.35, drive = 0.2|
	var e = EnvGen.ar(Env.perc(0.001, decay, 1, -5), doneAction: 2);
	var sig = SinOsc.ar(freq + (SinOsc.ar(freq * ratio) * index * freq * e));
	sig = XFade2.ar(sig, (sig * 6).tanh, drive * 2 - 1);
	Out.ar(out, Pan2.ar(sig * e, pan, amp));
})

// decay 0.05 2 exp s
// tone 0 12 lin
// drive 1 8 exp x
SynthDef(\twBrokenKick, { |out = 0, freq = 48, amp = 0.5, pan = 0, decay = 0.3, tone = 6, drive = 2.5|
	var e = EnvGen.ar(Env.perc(0.001, decay, 1, -5), doneAction: 2);
	var sig = SinOsc.ar(freq * (1 + EnvGen.ar(Env.perc(0, 0.06, tone, -6)))) + HPF.ar(WhiteNoise.ar(EnvGen.ar(Env.perc(0, 0.006))), 1500);
	sig = LeakDC.ar((sig * drive + 0.15).tanh - 0.15.tanh);
	Out.ar(out, Pan2.ar(sig * e, pan, amp));
})

// decay 0.02 1 exp s
// tone 0 8 lin
// ratio 1 9 lin x
SynthDef(\twBrokenMetal, { |out = 0, freq = 400, amp = 0.3, pan = 0, decay = 0.25, tone = 3, ratio = 2.41|
	var e = EnvGen.ar(Env.perc(0.0005, decay, 1, -6), doneAction: 2);
	var sig = SinOsc.ar(freq, SinOsc.ar(freq * ratio, SinOsc.ar(freq * ratio * 2.13, 0, tone), tone * e));
	Out.ar(out, Pan2.ar((sig * 2 + 0.2).tanh * e, pan, amp));
})

// decay 0.005 0.3 exp s
// tone 0 8 lin
SynthDef(\twClick, { |out = 0, freq = 5000, amp = 0.3, pan = 0, decay = 0.03, tone = 3|
	var e = EnvGen.ar(Env.perc(0.0003, decay, 1, -7), doneAction: 2);
	Out.ar(out, Pan2.ar((SinOsc.ar(freq.clip(100, 12000), SinOsc.ar(freq * 1.73, 0, tone)) + HPF.ar(WhiteNoise.ar(0.7), 6000)) * e, pan, amp));
})
