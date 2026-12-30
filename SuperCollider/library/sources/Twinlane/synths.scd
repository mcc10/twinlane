// cutoff 60 8000 exp Hz
// reso 0 1 lin
// sweep 0 6 lin oct
// decay 0.02 2 exp s
// accent 0 1 lin
// drive 1 20 exp x
SynthDef(\twAcid, { |out = 0, freq = 110, amp = 0.4, gate = 1, pan = 0, cutoff = 300, reso = 0.85, sweep = 4, decay = 0.2, accent = 0.5, drive = 4|
	var env = EnvGen.kr(Env.adsr(0.003, 0.1, 0.8, 0.05), gate, doneAction: 2), f = EnvGen.kr(Env.perc(0.001, decay));
	var sig = Select.ar(accent > 0.5, [Saw.ar(freq), Pulse.ar(freq, 0.4)]);
	sig = RLPF.ar(sig, (cutoff * (2 ** (f * sweep))).clip(30, 16000), reso.linexp(0, 1, 1, 0.06));
	Out.ar(out, Pan2.ar((sig * drive).tanh * env, pan, amp));
})

// cutoff 60 8000 exp Hz
// reso 0 1 lin
// sweep 0 6 lin oct
// decay 0.02 2 exp s
// sub 0 1 lin
// drive 1 20 exp x
SynthDef(\twBass, { |out = 0, freq = 110, amp = 0.3, gate = 1, pan = 0, cutoff = 700, reso = 0.35, sweep = 2.5, decay = 0.25, sub = 0.6, drive = 2|
	var env = EnvGen.kr(Env.adsr(0.003, 0.1, 0.8, 0.06), gate, doneAction: 2), f = EnvGen.kr(Env.perc(0.001, decay));
	var sig = Saw.ar(freq * [0.997, 1.003]).sum * 0.5 + (SinOsc.ar(freq * 0.5) * sub);
	sig = RLPF.ar(sig, (cutoff.lag(0.05) * (2 ** (f * sweep))).clip(30, 18000), reso.linexp(0, 1, 1, 0.07));
	Out.ar(out, Pan2.ar((sig * drive).tanh * drive.pow(-0.4) * env, pan, amp));
})

// decay 0.1 5 exp s
// drive 1 12 exp x
// slide 0 3 lin oct
SynthDef(\tw808, { |out = 0, freq = 50, amp = 0.8, pan = 0, decay = 1.2, drive = 1.5, slide = 0.6|
	var env = EnvGen.ar(Env.perc(0.003, decay, 1, -3), doneAction: 2), sig = SinOsc.ar(freq * (2 ** (EnvGen.ar(Env.perc(0.001, 0.05)) * slide)));
	Out.ar(out, Pan2.ar((sig * drive).tanh * env, pan, amp));
})

// rate 0.2 20 exp Hz
// depth 0 1 lin
// growl 0 1 lin
SynthDef(\twWub, { |out = 0, freq = 60, amp = 0.6, gate = 1, pan = 0, rate = 3, depth = 0.7, growl = 0.4|
	var env = EnvGen.kr(Env.adsr(0.005, 0.1, 0.9, 0.08), gate, doneAction: 2), lfo = SinOsc.kr(rate, -pi / 2).range(1 - depth, 1);
	var sig = Saw.ar(freq * [1, 1.006]).sum + (Pulse.ar(freq * 0.5, 0.4) * 0.7);
	sig = RLPF.ar(sig, (freq * (1 + (lfo * lfo * 28))).clip(40, 14000), 0.35);
	Out.ar(out, Pan2.ar((sig * (1 + (growl * 6))).tanh * 0.7 * env, pan, amp));
})

// cutoff 100 14000 exp Hz
// reso 0 1 lin
// detune 0 40 lin cents
// width 0.05 0.5 lin
// vibrato 0 1 lin st
// attack 0.001 1 exp s
// release 0.01 3 exp s
SynthDef(\twLead, { |out = 0, freq = 440, amp = 0.2, gate = 1, pan = 0, cutoff = 3000, reso = 0.2, detune = 9, width = 0.3, vibrato = 0.2, attack = 0.01, release = 0.2|
	var env = EnvGen.kr(Env.adsr(attack, 0.1, 0.8, release), gate, doneAction: 2);
	var f = freq * (SinOsc.kr(5.5) * vibrato * Line.kr(0, 1, 0.4)).midiratio;
	var sig = Pulse.ar(f * [(detune / -100).midiratio, (detune / 100).midiratio], width) + Saw.ar(f ! 2);
	sig = RLPF.ar(sig * 0.4, cutoff.lag(0.05).clip(40, 18000), reso.linexp(0, 1, 1, 0.08)) * env;
	Out.ar(out, Balance2.ar(sig[0], sig[1], pan, amp));
})

// cutoff 100 10000 exp Hz
// spread 0 40 lin cents
// motion 0 1 lin
// speed 0.02 5 exp Hz
// air 0 1 lin
// attack 0.01 6 exp s
// release 0.05 8 exp s
SynthDef(\twPad, { |out = 0, freq = 220, amp = 0.15, gate = 1, pan = 0, cutoff = 1500, spread = 14, motion = 0.4, speed = 0.2, air = 0.1, attack = 0.6, release = 2|
	var env = EnvGen.kr(Env.asr(attack, 1, release), gate, doneAction: 2);
	var sig = Splay.ar(Array.fill(7, { |i| Saw.ar(freq * (i - 3 / 3 * spread / 100).midiratio, Rand(0.6, 1)) })) * 0.5 + (PinkNoise.ar(air) ! 2 * 0.4);
	sig = LPF.ar(sig, (cutoff.lag(0.1) * (2 ** (LFNoise2.kr(speed ! 2) * motion * 2))).clip(40, 18000));
	Out.ar(out, Balance2.ar(sig[0], sig[1], pan, amp) * env);
})

// ratio 0.5 9 lin x
// index 0 12 lin
// bite 0.02 3 exp s
// decay 0.1 10 exp s
// shimmer 0 1 lin
SynthDef(\twBell, { |out = 0, freq = 440, amp = 0.2, pan = 0, ratio = 3.5, index = 4, bite = 0.6, decay = 3, shimmer = 0.3|
	var env = EnvGen.kr(Env.perc(0.001, decay), doneAction: 2), i = EnvGen.kr(Env.perc(0.001, bite)) * index;
	var sig = SinOsc.ar(freq * [1, 1.002], SinOsc.ar(freq * ratio) * i) + (SinOsc.ar(freq * [2.76, 5.4]) * shimmer * 0.3 * EnvGen.kr(Env.perc(0.001, decay * 0.4)));
	Out.ar(out, Balance2.ar(sig[0], sig[1], pan, amp) * env * 0.7);
})

// mod 0.5 8 lin x
// decay 0.02 2 exp s
// bright 0 3 lin
SynthDef(\twBlip, { |out = 0, freq = 440, amp = 0.25, pan = 0, mod = 2, decay = 0.15, bright = 1|
	var env = EnvGen.ar(Env.perc(0.001, decay), doneAction: 2);
	Out.ar(out, Pan2.ar(SinOsc.ar(freq + SinOsc.ar(freq * mod, 0, freq * 0.5 * bright)) * env, pan, amp));
})

// drift 0 1 lin
// cutoff 80 6000 exp Hz
// dirt 0 1 lin
// attack 0.05 12 exp s
// release 0.1 15 exp s
SynthDef(\twDrone, { |out = 0, freq = 65, amp = 0.2, gate = 1, pan = 0, drift = 0.4, cutoff = 700, dirt = 0.3, attack = 2, release = 4|
	var env = EnvGen.kr(Env.asr(attack, 1, release), gate, doneAction: 2);
	var sig = Splay.ar([0.5, 1, 1.5, 2, 3.01].collect { |r, i| VarSaw.ar(freq * r * LFNoise2.kr(0.15).range(1 - (drift * 0.02), 1 + (drift * 0.02)), 0, LFNoise2.kr(0.1).range(0.2, 0.8), LFNoise2.kr(0.2).range(0.3, 1) / (i + 1).sqrt) });
	sig = RLPF.ar(sig, (cutoff * (2 ** (LFNoise2.kr([0.11, 0.13]) * drift * 2))).clip(40, 16000), 0.5);
	sig = XFade2.ar(sig, (sig * 5).tanh, dirt * 2 - 1);
	Out.ar(out, Balance2.ar(sig[0], sig[1], pan, amp) * env);
})

// mouth 0 1 lin
// wobble 0 1 lin
// speed 0.2 14 exp Hz
// growl 0 1 lin
// voice -12 24 lin st
// breath 0 1 lin
// toot 0 1 lin
// attack 0.01 2 exp s
// release 0.02 3 exp s
SynthDef(\twDidge, { |out = 0, freq = 73, amp = 0.2, gate = 1, pan = 0, mouth = 0.3, wobble = 0.5, speed = 3, growl = 0.2, voice = 7, breath = 0.25, toot = 0, attack = 0.06, release = 0.15|
	// Lips buzz into a long tube; the mouth in front of it is two resonances that move; a voice sung into it growls against the drone.
	var env = EnvGen.kr(Env.asr(attack, 1, release), gate, doneAction: 2);
	var f = (freq * (1 + (toot.round * 1.83)).lag(0.03) * EnvGen.kr(Env([0.94, 1], [0.12], \sin)) * LFNoise2.kr(6).range(0.995, 1.005)).clip(20, 2000);
	var shape = (mouth.lag(0.03) + (SinOsc.kr(speed, -pi / 2) * wobble * 0.45) + (LFNoise2.kr(2.5) * 0.06)).clip(0, 1);
	var lips = (Pulse.ar(f, 0.16) * 0.6) + (Saw.ar(f) * 0.5), sung = LPF.ar(Saw.ar(f * voice.midiratio * LFNoise2.kr(7).range(0.99, 1.01)), 1800);
	var air = PinkNoise.ar(breath) * (0.35 + (lips.max(0) * 0.9));
	var sig = (lips * (1 + (sung * growl * 1.8))) + (sung * growl * 0.5) + air;
	sig = sig + CombC.ar(sig, 0.06, (0.5 / f), -0.18, 0.5);
	sig = (LPF.ar(sig, (f * 2.5).max(shape.linexp(0, 1, 170, 420))) * 0.9) + (BPF.ar(sig, shape.linexp(0, 1, 290, 760), 0.22) * 1.5) + (BPF.ar(sig, shape.linexp(0, 1, 720, 2300), 0.13) * shape.linlin(0, 1, 1, 2.6)) + (BPF.ar(sig, 3100, 0.2) * shape * 0.5);
	sig = (LeakDC.ar(sig) * 0.7 * SinOsc.kr(speed, -pi / 2).range(1 - (wobble * 0.35), 1)).tanh;
	Out.ar(out, Pan2.ar(sig * env, pan, amp));
})
