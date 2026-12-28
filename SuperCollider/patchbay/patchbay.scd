(
// The modules of the Patchbay: Matt's guitar synth (guitar_synth.scd), as an instrument in Twinlane. The modules and their sound are his; added
// for Twinlane are SAW STACK, MIXER 2, AMP + CAB, ENSEMBLE, Beef and Width in the output, and notes from the grid in the tracker.
// make.sh compiles each to a SynthDef. The program (Source/Bay.cpp) makes, orders and patches them, so SuperCollider itself is not needed.
var modules, scales, tabs, dir = "PATCHBAY_OUT".getenv, q, str;
scales = [(0..11), [0,2,4,5,7,9,11], [0,2,3,5,7,8,10], [0,2,3,5,7,8,11],
	[0,2,3,5,7,9,10], [0,2,4,5,7,9,10], [0,3,5,7,10], [0,3,5,6,7,10]];
tabs = { var deg = [], semi = [];
	scales.do { |sc|
		12.do { |pc| deg = deg.add((sc.size + 1).collect { |j| j }.minItem { |j| ((if(j == sc.size) { 12 + sc[0] } { sc[j] }) - pc).abs }) };
		semi = semi ++ sc.extend(12, 0) };
	[deg, semi, scales.collect(_.size)] }.value;

modules = [
	[\gtr, "GUITAR IN", 0.10, [], [\out, \raw],
		[[\gain, -12, 36, \lin, 0, 0], [\gate, -90, -30, \lin, 0, -75], [\lowcut, 20, 200, \exp, 0, 40], [\test, 0, 1, \lin, 1, 0]],
		{ |i, k|
			var raw, sig, trig, midi, amp, open;
			raw = In.ar(NumOutputBuses.ir, 2).sum * 0.5;
			// built-in plucked string, for trying patches with no guitar
			trig = Impulse.ar(2.5) * (k[\test] > 0.5);
			midi = Demand.ar(trig, 0, Dseq([40, 52, 55, 59, 64, 62, 59, 55, 45, 57, 60, 64, 69, 67, 64, 60], inf));
			sig = Pluck.ar(PinkNoise.ar(0.7), trig, 0.05, midi.max(28).midicps.reciprocal, 5, 0.35);
			raw = Select.ar(k[\test] > 0.5, [raw, LeakDC.ar(sig)]) * k[\gain].dbamp;
			sig = HPF.ar(raw, k[\lowcut]);
			amp = Amplitude.ar(sig, 0.001, 0.15);
			open = LagUD.ar(amp > k[\gate].dbamp, 0.001, 0.08);
			[sig * open, raw]
		}],

	[\track, "PITCH TRACKER", 0.10, [\in], [\pitch, \gate, \trig, \env, \vel],
		[[\sens, -65, -15, \lin, 0, -42], [\sure, 0.5, 0.98, \lin, 0, 0.85], [\snap, 0, 1, \lin, 0, 0],
			[\glide, 0, 1, 4, 0, 0], [\semis, -24, 24, \lin, 1, 0], [\pick, 1.2, 6, \exp, 0, 1.6]],
		{ |i, k|
			// Pitch.kr in many SuperCollider versions reads one sample too early, straight
			// out of the neighbouring wire. LocalIn gives two neighbouring wires, and the
			// first one carries the previous block, so the stray read lands on the right sample.
			// (LocalIn has to stay the first thing in this function)
			var wire = LocalIn.ar(2);
			var key = \key.kr(60), kgate = \kgate.kr(0), kvel = \kvel.kr(0.8), hit = \khit.tr(0), byKey, khit;
			var x, freq, clar, amp, thr, gate, on, good, raw, nt, vel, pluck, fund, prev, cross, frac, period, fine;
			x = HPF.ar(i[\in], 60);
			thr = k[\sens].dbamp;
			amp = Amplitude.ar(x, 0.002, 0.12);
			gate = Schmidt.ar(amp, K2A.ar(thr * 0.5), K2A.ar(thr));
			// pick attack: the level, or just the bright top end, jumps past where it was 6 ms ago
			pluck = [[HPF.ar(x, 3500), 0.05], [x, 0.5]].sum { |b|
				var lev = Amplitude.ar(b[0], 0.0005, 0.07);
				lev > (DelayN.ar(lev, 0.01, 0.006) * k[\pick] + (thr * b[1]))
			};
			pluck = Trig1.ar(pluck * (amp > thr), 0.07);
			on = Trig1.ar(pluck + Trig1.ar(gate, 0.001), 0.05);
			LocalOut.ar([wire[1], LPF.ar(x, 800)]);
			# freq, clar = Pitch.kr(wire[1], 220, 70, 1400, 375, 32, 1, 0.003, 0.7, 1, 1);
			raw = freq.clip(60, 1500).cpsmidi - 60;
			// Pitch finds the note quickly but can sit 20-40 cents off. So: isolate the
			// fundamental, time its cycles to a fraction of a sample, and correct with that
			fund = LPF.ar(BPF.ar(BPF.ar(x, freq.clip(60, 1500), 0.7), freq.clip(60, 1500), 0.7), freq.clip(60, 1500) * 1.5);
			prev = Delay1.ar(fund);
			cross = (fund > 0) * (prev <= 0);
			frac = Latch.ar(fund / (fund - prev).max(1e-9), cross);
			period = Timer.ar(cross) * SampleRate.ir + Latch.ar(Delay1.ar(frac), cross) - frac;
			fine = A2K.kr((SampleRate.ir / period.max(16)).max(20).cpsmidi) - 60 - raw;
			fine = fine * (fine.abs < 0.7);
			raw = raw + Lag.kr(Median.kr(5, fine), 0.012);
			// accept a pitch only when the detector is sure and it has settled
			good = (clar > k[\sure]) * (Trig1.kr(A2K.kr(Trig1.ar(on, 0.004)), 0.02) < 0.5) * (A2K.kr(gate) > 0.5) * ((raw - DelayN.kr(raw, 0.02, 0.004)).abs < 0.7);
			nt = Gate.kr(raw, good);
			nt = nt + ((nt.round(1) - nt) * k[\snap]);
			nt = Lag.kr(nt, k[\glide]) + k[\semis];
			vel = Latch.ar(amp.max(0.0001).ampdb.linlin(k[\sens], k[\sens] + 32, 0.35, 1), DelayN.ar(on, 0.02, 0.012)).lag(0.003);
			// notes from the grid or a keyboard take over from the guitar, until the next pick with no key down
			khit = K2A.ar(hit);
			byKey = SetResetFF.kr(hit, A2K.kr(Trig1.ar(on, 0.004)) * (kgate < 0.5));
			nt = Select.kr(byKey, [nt, Lag.kr(key - 60, k[\glide]) + k[\semis]]);
			gate = Select.ar(K2A.ar(byKey), [gate, K2A.ar(kgate)]);
			on = Select.ar(K2A.ar(byKey), [on, khit]);
			amp = Select.ar(K2A.ar(byKey), [amp, K2A.ar(LagUD.kr(kgate * kvel * 0.25, 0.004, 0.2))]);
			vel = Select.ar(K2A.ar(byKey), [vel, K2A.ar(kvel.linlin(0, 1, 0.35, 1))]);
			SendReply.kr(Impulse.kr(20), '/gs_trk', [nt, A2K.kr(gate), clar, A2K.kr(amp), byKey]);
			// the gate dips for 2 ms on every pick so envelopes restart
			[K2A.ar(nt / 12), gate * (1 - Trig1.ar(on, 0.002)), Trig1.ar(on, 0.004), (amp * 4).clip(0, 1), vel]
		}],

	[\quant, "SCALE HARMONY", 0.10, [\pitch], [\note, \harm1, \harm2],
		[[\scale, 0, 7, \lin, 1, 1], [\root, 0, 11, \lin, 1, 0], [\deg1, -14, 14, \lin, 1, 2], [\deg2, -14, 14, \lin, 1, 4], [\bend, 0, 1, \lin, 0, 1]],
		{ |i, k|
			var degB = LocalBuf.newFrom(tabs[0]), semiB = LocalBuf.newFrom(tabs[1]), sizeB = LocalBuf.newFrom(tabs[2]);
			var p = A2K.kr(i[\pitch]) * 12, rnd = p.round(1), rel = rnd - k[\root];
			var oct = (rel / 12).floor, pc = rel - (oct * 12), base = k[\scale] * 12;
			var deg = Index.kr(degB, base + pc), size = Index.kr(sizeB, k[\scale]);
			var get = { |d| var o = (d / size).floor; Index.kr(semiB, base + (d - (o * size))) + (o * 12) };
			[0, k[\deg1], k[\deg2]].collect { |d|
				K2A.ar((get.(deg + d) + (oct * 12) + k[\root] + ((p - rnd) * k[\bend])) / 12)
			}
		}],

	[\divide, "STRING DIVIDER", 0.10, [\in], [\fuzz, \sub1, \sub2, \up],
		[[\tone, 100, 3000, \exp, 0, 700], [\follow, 0, 1, \lin, 0, 1], [\level, 0, 2, \lin, 0, 1]],
		{ |i, k|
			// works on the string itself: no tracking, no delay
			var x = i[\in], amp = Amplitude.ar(x, 0.002, 0.1), lp, sq, e, d1, d2;
			lp = LeakDC.ar(LPF.ar(LPF.ar(x, k[\tone]), k[\tone]));
			e = Amplitude.ar(lp, 0.001, 0.06);
			sq = Schmidt.ar(lp, e * -0.25, e * 0.25);
			d1 = ToggleFF.ar(sq); d2 = ToggleFF.ar(d1);
			e = ((amp * 3).clip(0, 1) * k[\follow]) + ((amp > 0.004).lag(0.02) * (1 - k[\follow]));
			[(x * 60).tanh * e * 0.5, LeakDC.ar(d1 - 0.5) * e, LeakDC.ar(d2 - 0.5) * e,
				LeakDC.ar((x * 4).tanh.abs) * e] * k[\level]
		}],

	[\lfo1, "LFO 1", 0.45, [\rate, \reset], [\sin, \tri, \sqr, \rnd],
		[[\rate, 0.02, 40, \exp, 0, 5], [\width, 0.02, 0.98, \lin, 0, 0.5]], \lfo],
	[\lfo2, "LFO 2", 0.45, [\rate, \reset], [\sin, \tri, \sqr, \rnd],
		[[\rate, 0.02, 40, \exp, 0, 0.3], [\width, 0.02, 0.98, \lin, 0, 0.5]], \lfo],

	[\noise, "NOISE + S/H", 0.45, [\in, \trig], [\white, \pink, \hold],
		[[\tone, 200, 18000, \exp, 0, 18000], [\clock, 0, 20, 4, 0, 4], [\slew, 0, 1, 4, 0, 0]],
		{ |i, k, n|
			var w = WhiteNoise.ar, src = Select.ar(n[\in], [w, i[\in]]);
			var t = Select.ar(n[\trig], [Impulse.ar(k[\clock]), i[\trig] - 0.1]);
			[LPF.ar(w, k[\tone]) * 0.5, LPF.ar(PinkNoise.ar, k[\tone]), Lag.ar(Latch.ar(src, t), k[\slew])]
		}],

	[\env1, "ENVELOPE 1", 0.33, [\gate, \vel], [\out, \inv],
		[[\a, 0.001, 4, \exp, 0, 0.003], [\d, 0.01, 6, \exp, 0, 0.4], [\s, 0, 1, \lin, 0, 0.7], [\r, 0.01, 8, \exp, 0, 0.25]], \env],
	[\env2, "ENVELOPE 2", 0.33, [\gate, \vel], [\out, \inv],
		[[\a, 0.001, 4, \exp, 0, 0.003], [\d, 0.01, 6, \exp, 0, 0.6], [\s, 0, 1, \lin, 0, 0.1], [\r, 0.01, 8, \exp, 0, 0.3]], \env],

	[\vco1, "OSCILLATOR 1", 0.58, [\pitch, \fm, \pwm, \sync], [\saw, \pulse, \tri, \sin, \sub],
		[[\semis, -36, 36, \lin, 1, 0], [\fine, -1, 1, \lin, 0, 0], [\fm, 0, 10, 4, 0, 1], [\width, 0.05, 0.95, \lin, 0, 0.5]], \vco],
	[\vco2, "OSCILLATOR 2", 0.58, [\pitch, \fm, \pwm, \sync], [\saw, \pulse, \tri, \sin, \sub],
		[[\semis, -36, 36, \lin, 1, 0], [\fine, -1, 1, \lin, 0, 0.07], [\fm, 0, 10, 4, 0, 1], [\width, 0.05, 0.95, \lin, 0, 0.5]], \vco],

	[\uni, "SAW STACK", 0.58, [\pitch, \fm, \detune], [\l, \r, \mono],
		[[\semis, -36, 36, \lin, 1, 0], [\detune, 0, 1, \lin, 0, 0.35], [\spread, 0, 1, \lin, 0, 0.8], [\sub, 0, 1, \amp, 0, 0.3]],
		{ |i, k|
			// seven saws a little apart, spread over left and right, and a square an octave below in the middle
			var f = 261.6256 * (2 ** (i[\pitch] + (k[\semis] / 12)).clip(-8, 5)) * (1 + (i[\fm] * 0.5)), d = (k[\detune] + i[\detune]).clip(0, 1).squared * 0.06;
			var off = [0, -1, 0.93, -0.57, 0.6, -0.18, 0.2], pan = [0, -0.9, 0.9, 0.6, -0.6, -0.3, 0.3], lev = [1, 0.8, 0.8, 0.8, 0.8, 0.8, 0.8];
			var v = off.collect { |o, n| var p = pan[n] * k[\spread], x = Saw.ar((f * (1 + (o * d)) + (LFNoise2.kr(0.6) * 0.15)).clip(8, 16000)) * lev[n]; [x * (1 - p).sqrt, x * (1 + p).sqrt] }.sum * 0.24;
			var low = LPF.ar(Pulse.ar((f * 0.5).clip(8, 8000), 0.5), (f * 4).clip(40, 9000)) * k[\sub];
			[v[0] + low, v[1] + low, (v.sum * 0.6) + low]
		}],

	[\ring, "RING MOD", 0.75, [\a, \b], [\ring, \min, \max],
		[[\drive, 1, 20, \exp, 0, 1]],
		{ |i, k| var a = (i[\a] * k[\drive]).tanh, b = i[\b]; [a * b, a.min(b), a.max(b)].collect { |x| LeakDC.ar(x) } }],

	[\mix, "MIXER", 0.0, [\in1, \in2, \in3, \in4, \in5], [\out, \inv],
		[[\in1, 0, 1.5, \amp, 0, 0.7], [\in2, 0, 1.5, \amp, 0, 0.7], [\in3, 0, 1.5, \amp, 0, 0.7],
			[\in4, 0, 1.5, \amp, 0, 0.7], [\in5, 0, 1.5, \amp, 0, 0.7], [\level, 0, 1.5, \amp, 0, 0.7]],
		{ |i, k| var m = [\in1, \in2, \in3, \in4, \in5].sum { |x| i[x] * k[x] } * k[\level]; [m, m.neg] }],

	[\mix2, "MIXER 2", 0.0, [\in1, \in2, \in3, \in4, \in5], [\out, \inv],
		[[\in1, 0, 1.5, \amp, 0, 0.7], [\in2, 0, 1.5, \amp, 0, 0.7], [\in3, 0, 1.5, \amp, 0, 0.7],
			[\in4, 0, 1.5, \amp, 0, 0.7], [\in5, 0, 1.5, \amp, 0, 0.7], [\level, 0, 1.5, \amp, 0, 0.7]],
		{ |i, k| var m = [\in1, \in2, \in3, \in4, \in5].sum { |x| i[x] * k[x] } * k[\level]; [m, m.neg] }],

	[\fold, "FOLD + DRIVE", 0.75, [\in, \cv], [\fold, \drive],
		[[\amount, 1, 30, \exp, 0, 2], [\bias, -1, 1, \lin, 0, 0], [\cv, 0, 20, 4, 0, 5], [\level, 0, 1, \amp, 0, 0.7]],
		{ |i, k|
			var x = (i[\in] * (k[\amount] + (i[\cv].max(0) * k[\cv]))) + k[\bias];
			[(x * 0.5pi).sin, x.tanh].collect { |y| LeakDC.ar(y) * k[\level] }
		}],

	[\vcf1, "FILTER 1", 0.88, [\in, \cv, \pitch, \res], [\lp, \bp, \hp],
		[[\cutoff, 30, 16000, \exp, 0, 900], [\res, 0, 1, \lin, 0, 0.3], [\cv, -7, 7, \lin, 0, 3], [\drive, 0.5, 8, \exp, 0, 1]], \vcf],
	[\vcf2, "FILTER 2", 0.88, [\in, \cv, \pitch, \res], [\lp, \bp, \hp],
		[[\cutoff, 30, 16000, \exp, 0, 900], [\res, 0, 1, \lin, 0, 0.3], [\cv, -7, 7, \lin, 0, 3], [\drive, 0.5, 8, \exp, 0, 1]], \vcf],

	[\vca1, "AMP 1", 0.0, [\in, \cv], [\out], [[\gain, 0, 2, \amp, 0, 1], [\open, 0, 1, \lin, 0, 0]], \vca],
	[\vca2, "AMP 2", 0.0, [\in, \cv], [\out], [[\gain, 0, 2, \amp, 0, 1], [\open, 0, 1, \lin, 0, 0]], \vca],

	[\amp, "AMP + CAB", 0.04, [\in, \cv], [\cab, \line],
		[[\drive, 1, 200, \exp, 0, 8], [\bass, -15, 15, \lin, 0, 3], [\mid, -15, 15, \lin, 0, 0], [\treble, -15, 15, \lin, 0, 0], [\cab, 0, 1, \lin, 0, 1], [\level, 0, 1, \amp, 0, 0.6]],
		{ |i, k|
			// two valve stages with the tone controls between them, then a speaker in a box
			var g = k[\drive] * (1 + (i[\cv].max(0) * 4)), x = HPF.ar(i[\in], 60), y;
			x = LeakDC.ar(((x * g.sqrt * 1.5) + 0.12).tanh);
			x = BHiShelf.ar(BPeakEQ.ar(BLowShelf.ar(x, 160, 1, k[\bass]), 650, 1.2, k[\mid]), 2800, 1, k[\treble]);
			x = LeakDC.ar(((x * g.sqrt) - 0.08).tanh);
			y = LPF.ar(LPF.ar(BPeakEQ.ar(BPeakEQ.ar(HPF.ar(x, 85), 115, 0.8, 4), 2600, 0.9, 5), 4800), 6200);
			[XFade2.ar(x * 0.7, y, k[\cab] * 2 - 1), x * 0.7] * k[\level]
		}],

	[\ens, "ENSEMBLE", 0.67, [\l, \r], [\l, \r],
		[[\mix, 0, 1, \lin, 0, 0.5], [\depth, 0, 1, \lin, 0, 0.4], [\rate, 0.05, 6, \exp, 0, 0.6]],
		{ |i, k, n|
			// three moving copies on each side, as in a string machine
			var in = [i[\l], Select.ar(n[\r], [i[\l], i[\r]])], w;
			w = in.collect { |x, c| 3.collect { |v| DelayC.ar(x, 0.05, 0.012 + (v * 0.004) + (SinOsc.kr(k[\rate] * [1, 1.31, 0.77][v], v * 2pi / 3 + (c * 1.7)) * k[\depth] * 0.0045)) }.sum * 0.45 };
			in + ((w - (in * 0.35)) * k[\mix])
		}],

	[\delay, "DELAY", 0.67, [\in, \time], [\l, \r],
		[[\time, 0.005, 1.5, \exp, 0, 0.35], [\fb, 0, 1.05, \lin, 0, 0.4], [\tone, 300, 12000, \exp, 0, 4000], [\mix, 0, 1, \lin, 0, 0.3]],
		{ |i, k|
			var fb = LocalIn.ar(2), tm = (k[\time].lag(0.2) * (2 ** i[\time].clip(-4, 2))).clip(0.002, 2) - ControlDur.ir;
			var w = DelayC.ar([i[\in] + (fb[1] * k[\fb]), fb[0]], 2.1, tm);
			w = HPF.ar(LPF.ar(w, k[\tone]), 60).tanh;
			LocalOut.ar(w);
			(i[\in] * (1 - (k[\mix] * 0.5))) + (w * k[\mix])
		}],

	[\reverb, "REVERB", 0.67, [\l, \r], [\l, \r],
		[[\mix, 0, 1, \lin, 0, 0.25], [\size, 0, 1, \lin, 0, 0.7], [\damp, 0, 1, \lin, 0, 0.4]],
		{ |i, k, n| FreeVerb2.ar(i[\l], Select.ar(n[\r], [i[\l], i[\r]]), k[\mix], k[\size], k[\damp]) }],

	[\out, "BLEND + OUTPUT", 0.10, [\l, \r, \clean], [],
		[[\blend, 0, 1, \lin, 0, 0.6], [\clean, 0, 2, \amp, 0, 1], [\synth, 0, 2, \amp, 0, 1], [\master, 0, 1, \amp, 0, 0.7], [\beef, 0, 1, \lin, 0, 0.5], [\width, 0, 1, \lin, 0, 0.5]],
		{ |i, k, n|
			var syn = [i[\l], Select.ar(n[\r], [i[\l], i[\r]])], ang = k[\blend] * 0.5pi, sig, fat, mid, lev, b = k[\beef];
			// Beef: more bottom, a compressor that holds the level up, soft saturation and width. At 0 the synth goes through untouched
			fat = BLowShelf.ar(HPF.ar(LeakDC.ar(syn), 28), 140, 0.9, 5 * b);
			lev = Amplitude.kr(fat[0].abs.max(fat[1].abs), 0.004, 0.14).max(0.0001);
			fat = fat * ((0.16 / lev).clip(0.3, 4) ** (0.62 * b)).lag(0.006);
			fat = (fat * (1 + (1.6 * b))).tanh / (1 + (0.7 * b));
			mid = HPF.ar(fat.sum * 0.5, 180);
			fat = fat + ([DelayN.ar(mid, 0.03, 0.0113), DelayN.ar(mid, 0.03, 0.0173).neg] * k[\width] * 0.55 * b);
			syn = (syn * (1 - (b * 8).min(1))) + (fat * (b * 8).min(1));
			sig = (i[\clean] * k[\clean] * cos(ang)) + (LeakDC.ar(syn) * k[\synth] * sin(ang));
			sig = Sanitize.ar(sig) * k[\master] ;
			// untouched up to 0.8, then rounds off. No look-ahead, so no added delay
			sig = sig.clip2(0.8) + (sig.excess(0.8) * 5).tanh.madd(0.19);
			SendReply.kr(Impulse.kr(15), '/gs_out', [Amplitude.kr(sig.sum * 0.5, 0.01, 0.2), Amplitude.kr(In.ar(NumOutputBuses.ir, 2).sum * 0.5, 0.005, 0.25)]);
			Out.ar(0, sig);
			[]
		}]
].collect { |m|
	(name: m[0], title: m[1], hue: m[2], ins: m[3], outs: m[4], knobs: m[5], dsp: m[6])
};

// shared dsp for modules that exist twice
modules.do { |m|
	m[\dsp] = switch(m[\dsp],
		\lfo, { { |i, k|
			var rate = (k[\rate] * (2 ** i[\rate])).clip(0.001, 200);
			var ph = Phasor.ar(i[\reset] - 0.1, rate * SampleDur.ir, 0, 1), w = k[\width], sq = ph < w;
			[(ph * 2pi).sin, (Select.ar(sq, [(1 - ph) / (1 - w), ph / w]) * 2) - 1, (sq * 2) - 1, Latch.ar(WhiteNoise.ar, sq)]
		} },
		\env, { { |i, k, n|
			var e = EnvGen.ar(Env.adsr(k[\a], k[\d], k[\s], k[\r], 1, -4), i[\gate] > 0.1);
			e = e * Select.ar(n[\vel], [DC.ar(1), i[\vel]]);
			[e, 1 - e]
		} },
		\vco, { { |i, k|
			var f, dt, ph, w, blep, saw, saw2, sub, sdt;
			f = 261.6256 * (2 ** (i[\pitch] + ((k[\semis] + k[\fine]) / 12)).clip(-8, 6));
			f = (f + (f * i[\fm] * k[\fm])).clip2(SampleRate.ir * 0.45);   // through-zero FM
			ph = Phasor.ar(i[\sync], f * SampleDur.ir, 0, 1);
			dt = (f.abs * SampleDur.ir).max(1e-6);
			blep = { |p, d|
				var a = p / d, b = (p - 1) / d;
				((p < d) * ((a + a) - (a * a) - 1)) + ((p > (1 - d)) * ((b * b) + (b + b) + 1))
			};
			saw = (ph * 2) - 1 - blep.(ph, dt);
			w = (k[\width] + (i[\pwm] * 0.45)).clip(0.03, 0.97);
			saw2 = (ph + w).wrap(0, 1); saw2 = (saw2 * 2) - 1 - blep.(saw2, dt);
			sub = Phasor.ar(i[\sync], f * SampleDur.ir * 0.5, 0, 1); sdt = dt * 0.5;
			sub = ((sub * 2) - 1 - blep.(sub, sdt)) - ((((sub + 0.5).wrap(0, 1)) * 2) - 1 - blep.((sub + 0.5).wrap(0, 1), sdt));
			[saw, LeakDC.ar(saw - saw2), ((ph * 2 - 1).abs * 2) - 1, (ph * 2pi).sin, sub] * 0.6
		} },
		\vcf, { { |i, k|
			var f = (k[\cutoff] * (2 ** ((A2K.kr(i[\cv]) * k[\cv]) + A2K.kr(i[\pitch])).clip(-9, 9))).clip(20, 18000);
			var r = (k[\res] + A2K.kr(i[\res])).clip(0, 1), x = (i[\in] * k[\drive]).tanh, rq = r.linexp(0, 1, 1.4, 0.05);
			[MoogFF.ar(x, f, r * 3.8) * (1 + (r * 1.5)), BPF.ar(x, f, rq) * (1 + r), RHPF.ar(x, f, rq.max(0.1))]
		} },
		\vca, { { |i, k| [i[\in] * (i[\cv] + k[\open]).clip(-1, 1.5) * k[\gain]] } },
		{ m[\dsp] });
};

q = { |x| "\"" ++ x ++ "\"" };
str = "[";
modules.do { |m, at|
	SynthDef(("gs_" ++ m.name).asSymbol, {
		var i = IdentityDictionary.new, k = IdentityDictionary.new, n = IdentityDictionary.new, sigs;
		if(m.ins.size > 0) { sigs = In.ar(\inBus.kr(0), m.ins.size).asArray };
		m.ins.do { |x, j| i[x] = sigs[j]; n[x] = NamedControl.kr(("plug_" ++ x).asSymbol, 0) };
		m.knobs.do { |x| k[x[0]] = NamedControl.kr(("knob_" ++ x[0]).asSymbol, x[5], if(x[4] == 0) { 0.03 } { nil }) };
		sigs = m[\dsp].value(i, k, n);
		if(m.outs.size > 0) { Out.ar(\outBus.kr(0), sigs) };
	}).writeDefFile(dir);
	str = str ++ if(at > 0) { ",\n" } { "" } ++ "{\"name\":" ++ q.(m.name) ++ ",\"title\":" ++ q.(m.title) ++ ",\"hue\":" ++ m.hue
		++ ",\"ins\":[" ++ m.ins.collect(q).join(",") ++ "],\"outs\":[" ++ m.outs.collect(q).join(",") ++ "],\"knobs\":["
		++ m.knobs.collect { |x| "[" ++ [q.(x[0]), x[1], x[2], q.(x[3]), x[4], x[5]].join(",") ++ "]" }.join(",") ++ "]}";
};
SynthDef(\gs_cable, { |src, dst, amt = 1, gate = 1|
	var x = Sanitize.ar(InFeedback.ar(src, 1)).clip2(20);
	Out.ar(dst, x * amt.lag(0.03) * Linen.kr(gate, 0.005, 1, 0.01, 2));
}).writeDefFile(dir);
File.use(dir +/+ "modules.json", "w") { |f| f.write(str ++ "]\n") };
"PATCHBAY DONE".postln;
0.exit;
)
