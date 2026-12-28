// The six noise makers of the harsh noise album in one instrument. The note tunes the metal, the oscillators and the low end.
// wall 0 1 lin
// feedback 0 1 lin
// junk 0 1 lin
// ems 0 1 lin
// screech 0 1 lin
// sub 0 1 lin
// harsh 0 1 lin
// motion 0.1 12 exp x
// cuts 0 1 lin
// tape 0 1 lin
// attack 0.001 4 exp s
// release 0.005 6 exp s
SynthDef(\twMerz, { |out = 0, freq = 130.8, amp = 0.3, gate = 1, pan = 0, wall = 0.6, feedback = 0.5, junk = 0.4, ems = 0.3, screech = 0.15, sub = 0.4, harsh = 0.6, motion = 1.5, cuts = 0.1, tape = 0.5, attack = 0.005, release = 0.05|
	var fuzz = { |sig, drive = 4, bias = 0.2| LeakDC.ar((sig * drive + bias).tanh - bias.tanh) }, knob = { |rate, lo, hi| LFNoise2.kr(rate).range(0, 1).linexp(0, 1, lo, hi) };
	var env = EnvGen.kr(Env.asr(attack, 1, release), gate, doneAction: 2), drive = 2 + (harsh * 10), tune = freq / 130.8, sig, f, a, b, fb, nodes, exc, o1, o2, o3, sh, low;
	// wall: noise, fuzz, a swept filter, a comb, fuzz
	a = PinkNoise.ar(1 ! 2) + (LFNoise1.ar([190, 230] * knob.(motion, 0.5, 14)) * 0.7);
	f = knob.(motion, 120, 6000) * LFNoise0.kr(motion * 5).range(0.7, 1.4).lag(0.02);
	a = MoogFF.ar(fuzz.(a * LFNoise1.kr(motion * [9, 11]).range(0.3, 1), drive), f.clip(40, 12000), LFNoise1.kr(motion).range(0.8, 3.3), mul: 2);
	sig = fuzz.(a + CombC.ar(a, 0.03, knob.(motion * 0.4 ! 2, 0.0006, 0.025), 0.06, 0.4), drive, 0.35) * wall * 0.8;
	// feedback: a mixer patched into itself
	fb = LocalIn.ar(4);
	nodes = 4.collect { |i|
		var x = fb[(i + 1) % 4] + (fb[(i + 2) % 4] * LFNoise1.kr(motion * 0.4).range(-0.8, 0.8)) + PinkNoise.ar(0.02) + Dust.ar(3, 0.5);
		x = DelayC.ar(x, 0.12, knob.(motion * 0.12, 0.0003, 0.1).lag(0.08));
		x = BPF.ar(x, knob.(motion * 0.4, 90, 7000), knob.(motion * 0.4, 0.15, 1.5), 1.6) + (x * 0.25);
		fuzz.(x, drive * 0.6 * LFNoise0.kr(motion).range(0.4, 1.3).lag(0.01), 0.15)
	};
	LocalOut.ar(HPF.ar(nodes, 35));
	sig = sig + (Splay.ar(nodes, 0.8) * feedback);
	// junk: scrap metal, struck and scraped
	b = 2.collect {
		exc = Decay2.ar(Dust.ar(motion * 5), 0.0005, 0.02) * PinkNoise.ar(1.5) + (BPF.ar(WhiteNoise.ar, knob.(motion, 500, 6000), 0.4) * LFNoise1.ar(motion * 12).max(0).squared);
		DynKlank.ar(`[{ ExpRand(1, 24) } ! 9 * freq, { ExpRand(0.2, 1) } ! 9, { ExpRand(0.05, 1.2) } ! 9], exc * 0.12, LFNoise2.kr(motion * 0.5).range(0.8, 1.25), 0, 0.6)
	};
	sig = sig + (fuzz.(BPeakEQ.ar(fuzz.(HPF.ar(b, 90), drive * 2, 0.3), knob.(motion, 700, 3500), 0.7, 7), 1.5, 0.1) * junk);
	// ems: oscillators that bend each other
	sh = LFNoise0.kr(motion * [2, 3]).range(0, 1).linexp(0, 1, 0.5, 8).lag(0.004); o3 = LFTri.ar(knob.(0.3, 0.7, 60));
	o2 = SinOsc.ar((freq * 1.9 * sh * (1 + (o3 * 0.8))).clip(1, 12000)); o1 = Saw.ar((freq * 0.7 * (1 + (o2 * knob.(motion * 0.6, 0.1, 5)))).clip(-9000, 9000));
	a = XFade2.ar(o1, o1 * o2 * 2, LFNoise1.kr(motion)) * LFPulse.kr(knob.(0.4, 0.4, 28), 0, 0.7).range(0.15, 1).lag(0.003);
	sig = sig + (fuzz.(MoogFF.ar(a * 2, (knob.(motion * 2, 150, 7000) * (1 + (o3 * 0.5))).clip(40, 12000), 3.4, mul: 2), drive * 0.6, 0.25) * ems);
	// screech: the piercing top
	a = SinOscFB.ar((knob.(motion * 3 ! 2, 900, 7500) * tune.sqrt * (1 + LFNoise1.ar(knob.(1, 20, 900), 0.35))).clip(100, 14000), LFNoise1.kr(motion * 3).range(0.3, 1.8)) * LFNoise1.ar(knob.(motion * 3, 10, 3000)).range(0.1, 1);
	sig = sig + (LPF.ar(HPF.ar(fuzz.(a, drive), 700), 9500) * LFNoise1.kr(motion * 3).range(0.2, 1) * screech * 0.8);
	// sub: a blown speaker
	f = freq * 0.33 * LFNoise2.kr(motion).range(0.75, 1.4);
	low = (LFTri.ar(f) + Pulse.ar(f * 0.501, 0.3, 0.5) + LPF.ar(BrownNoise.ar(2), 160)) * LFNoise1.kr(motion * 14).range(0.4, 1);
	sig = sig + (LPF.ar(fuzz.(low, drive, 0.3), 420) * sub);
	// somebody pulls the cable, and all of it hits the same tape
	sig = sig * (1 - (LFNoise0.kr(motion * 4).range(0, 1) < (cuts * 0.6))).lag(0.002);
	sig = DelayC.ar(Sanitize.ar(sig), 0.02, 0.006 + ((SinOsc.kr(0.6, 0, 0.00035) + LFNoise2.kr(7, 0.00006) + LFNoise2.kr(0.3, 0.0006)) * tape));
	sig = BHiShelf.ar(sig, 3500, 1, 5 * tape); sig = fuzz.(sig, 1 + (tape * 1.6), 0.12); sig = BHiShelf.ar(sig, 3500, 1, -9 * tape); sig = BPeakEQ.ar(sig, 75, 0.8, 4 * tape);
	sig = LPF.ar(BHiPass.ar(sig, 28, 0.9), 19000 - (6000 * tape));
	Out.ar(out, Balance2.ar(sig[0], sig[1], pan, amp) * env);
})

// base 0.2 4 exp x
// ring 0.1 4 exp x
// hits 0.5 40 exp Hz
// scrape 0 1 lin
// drive 1 30 exp x
// release 0.01 6 exp s
SynthDef(\twJunk, { |out = 0, freq = 200, amp = 0.3, gate = 1, pan = 0, base = 1, ring = 0.7, hits = 6, scrape = 0.4, drive = 8, release = 0.3|
	var env = EnvGen.kr(Env.asr(0.002, 1, release), gate, doneAction: 2), sig = 2.collect {
		var exc = (Decay2.ar(Dust.ar(hits) + Impulse.ar(0), 0.0005, 0.02) * PinkNoise.ar(1.5)) + (BPF.ar(WhiteNoise.ar, LFNoise2.kr(2).exprange(500, 6000), 0.4) * LFNoise1.ar(hits * 3).max(0).squared * scrape);
		DynKlank.ar(`[{ ExpRand(1, 24) } ! 10 * freq * base, { ExpRand(0.2, 1) } ! 10, { ExpRand(0.05, 1.2) } ! 10], exc * 0.12, 1, 0, ring) };
	sig = (HPF.ar(sig, 90) * drive + 0.3).tanh; sig = BPeakEQ.ar(LeakDC.ar(sig), LFNoise2.kr(1).exprange(700, 3500), 0.7, 6);
	Out.ar(out, Balance2.ar(sig[0], sig[1], pan, amp) * env);
})
