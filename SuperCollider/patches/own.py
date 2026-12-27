"""Twinlane's own SuperCollider effects and instruments. Each: kind, group, name, about, ranges, code."""
E='effect'; I='instrument'
P=[
(E,'Guitar','Tube Amp','a valve preamp with tone controls and a speaker behind it','drive 1 60 exp\nbass -15 15 lin dB\nmid -15 15 lin dB\ntreble -15 15 lin dB\nspeaker 0 1\nlevel 0 1','''{ |in, drive = 8, bass = 2, mid = -2, treble = 3, speaker = 1, level = 0.5|
	var x = HPF.ar(in, 70) * drive.lag(0.05);
	x = (x + 0.15).tanh - 0.15.tanh;                      // the first valve, a little lopsided
	x = LPF.ar(LeakDC.ar(x), 9000);
	x = BLowShelf.ar(x, 120, 1, bass.lag(0.05));
	x = BPeakEQ.ar(x, 650, 1.2, mid.lag(0.05));
	x = BHiShelf.ar(x, 2600, 1, treble.lag(0.05));
	x = (x * 1.6).tanh;                                   // the power valves
	x = XFade2.ar(x, LPF.ar(BPeakEQ.ar(HPF.ar(LPF.ar(x, 4800), 85), 2400, 0.7, 5), 5200), speaker.lag(0.05) * 2 - 1);
	x * level.lag(0.05)
}'''),
(E,'Guitar','Fuzz','two germanium-style stages that starve at the end of a note','fuzz 1 400 exp\nstarve 0 0.4\ntone 300 9000 exp Hz\nlevel 0 1','''{ |in, fuzz = 60, starve = 0.06, tone = 3500, level = 0.35|
	var x = HPF.ar(in, 60) * fuzz.lag(0.05), size = Amplitude.ar(in, 0.002, 0.08);
	x = (x + (starve.lag(0.05) * fuzz)).clip2(1);         // pushed to one side: small notes fall off the edge
	x = LeakDC.ar(x) * (size * 40).clip(0, 1);
	x = LPF.ar((x * 3).softclip, tone.lag(0.05));
	x * level.lag(0.05)
}'''),
(E,'Guitar','Octave Fuzz','the note an octave up on top of the fuzz, clearest high on the neck','fuzz 1 200 exp\noctave 0 1\ntone 400 9000 exp Hz\nlevel 0 1','''{ |in, fuzz = 30, octave = 0.7, tone = 4000, level = 0.35|
	var x = LPF.ar(HPF.ar(in, 100), 3500), up = LeakDC.ar(x.abs) * 2;
	x = XFade2.ar(x, up, octave.lag(0.05) * 2 - 1);
	LPF.ar(LeakDC.ar((x * fuzz.lag(0.05)).tanh), tone.lag(0.05)) * level.lag(0.05)
}'''),
(E,'Guitar','Touch Wah','a wah that opens as you play harder','touch 0 1\nlow 150 1200 exp Hz\nhigh 600 5000 exp Hz\npeak 0.05 0.8 exp\nmix 0 1','''{ |in, touch = 0.6, low = 350, high = 2300, peak = 0.18, mix = 1|
	var size = Amplitude.kr(in.sum, 0.008, 0.18), open = (size * touch.squared * 12).clip(0, 1);
	var wet = RLPF.ar(HPF.ar(in, low * 0.7), low * ((high / low) ** open), peak.lag(0.05));
	XFade2.ar(in, wet.softclip, mix.lag(0.05) * 2 - 1)
}'''),
(E,'Guitar','Spring Tank','the drip and chirp of a spring reverb','length 0.5 6 exp s\ndrip 0 1\ntone 800 6000 exp Hz\nmix 0 1','''{ |in, length = 2.4, drip = 0.6, tone = 3200, mix = 0.35|
	var x = HPF.ar(in.sum, 180), wet;
	12.do { |i| x = AllpassN.ar(x, 0.01, 0.0011 + (0.00037 * i), 0.05 * drip) };      // high notes arrive later: the chirp
	wet = [0.0373, 0.0411, 0.0337].collect { |t, i| CombL.ar(x, 0.06, t + SinOsc.kr(0.3 + (i * 0.17), i, 0.0002), length) };
	wet = [wet[0] + wet[2], wet[1] - wet[2]] * 0.18;
	wet = LPF.ar(wet, tone.lag(0.05));
	(in * (1 - (mix * 0.5))) + (wet * mix * 2)
}'''),
(E,'Guitar','Slow Gear','swells every note in, like a violin','rise 0.02 1.5 exp s\nsense 0.002 0.3 exp','''{ |in, rise = 0.25, sense = 0.02|
	var size = Amplitude.kr(in.sum, 0.002, 0.05), on = Schmidt.kr(size, sense * 0.5, sense);
	in * Env.asr(rise, 1, 0.03, 2).kr(0, on)
}'''),
(E,'Delay','Tape Echo','echoes in time with the song that wobble and darken','beats 0.25 2\nfeedback 0 1.05\nwobble 0 1\ntone 500 9000 exp Hz\ndrive 1 6\nmix 0 1','''{ |in, beats = 0.75, feedback = 0.5, wobble = 0.3, tone = 3000, drive = 1.6, mix = 0.35, bpm = 120|
	var time = (beats * 60 / bpm).clip(0.02, 3).lag(0.3);
	var drift = SinOsc.kr(0.7, 0, 0.0012 * wobble) + LFNoise2.kr(6, 0.0005 * wobble) + 0.002;
	var back = LocalIn.ar(2) * feedback.lag(0.05);
	var wet = DelayC.ar(in + back, 3.1, time + drift - ControlDur.ir);
	wet = HPF.ar(LPF.ar((wet * drive).tanh / drive.sqrt, tone.lag(0.05)), 90);
	LocalOut.ar(wet);
	in + (wet * mix.lag(0.05) * 1.5)
}'''),
(E,'Delay','Ping Pong','echoes that jump from side to side, in time with the song','beats 0.25 2\nfeedback 0 0.98\ntone 500 14000 exp Hz\nmix 0 1','''{ |in, beats = 0.75, feedback = 0.5, tone = 6000, mix = 0.35, bpm = 120|
	var time = (beats * 60 / bpm).clip(0.02, 3).lag(0.1), back = LocalIn.ar(2);
	var wet = DelayC.ar([in.sum * 0.6 + (back[1] * feedback), back[0]], 3.1, time - ControlDur.ir);
	wet = LPF.ar(wet, tone.lag(0.05));
	LocalOut.ar(wet);
	in + (wet * mix.lag(0.05) * 1.5)
}'''),
(E,'Delay','Stutter','catches a piece of the beat and repeats it. Automate hold','hold: off, on\nsize 0.0625 1 exp beats\nshape 0 1','''{ |in, hold = 0, size = 0.25, shape = 0.1, bpm = 120|
	var buf = LocalBuf(SampleRate.ir * 3, 2).clear, frames = size * 60 / bpm * SampleRate.ir;
	var at = Phasor.ar(0, 1, 0, SampleRate.ir * 3), on = K2A.ar(hold > 0.5), from = Latch.ar(at, on);
	var spot = Phasor.ar(on, 1, 0, frames.max(64)), edge = (spot.min(frames - spot) / (shape * 2000 + 40)).clip(0, 1);
	BufWr.ar(in, buf, at);                                     // always listening
	SelectX.ar(on.lag(0.003), [in, BufRd.ar(2, buf, (from - frames + spot).wrap(0, SampleRate.ir * 3)) * edge])
}'''),
(E,'Reverb','Plate','a bright, dense plate','decay 0.3 20 exp s\npredelay 0 0.15 lin s\ndamp 800 16000 exp Hz\nmix 0 1','''{ |in, decay = 2.5, predelay = 0.01, damp = 7000, mix = 0.3|
	var x = DelayN.ar(HPF.ar(in.sum * 0.4, 120), 0.2, predelay), fb, a, b;
	[0.0047, 0.0036, 0.0127, 0.0093].do { |t| x = AllpassC.ar(x, 0.02, t, 0.09) };
	fb = LocalIn.ar(2);
	a = AllpassC.ar(x + fb[1], 0.1, 0.0226 + SinOsc.kr(0.9, 0, 0.0002), 0.3); a = DelayN.ar(a, 0.2, 0.1495);
	b = AllpassC.ar(x + fb[0], 0.1, 0.0305 + SinOsc.kr(0.7, 1, 0.0002), 0.3); b = DelayN.ar(b, 0.2, 0.1249);
	LocalOut.ar(LPF.ar([a, b], damp.lag(0.05)) * (0.001 ** (0.17 / decay)));
	(in * (1 - (mix * 0.5))) + ([a + DelayN.ar(b, 0.1, 0.011), b + DelayN.ar(a, 0.1, 0.013)] * mix.lag(0.05))
}'''),
(E,'Reverb','Shimmer','a long reverb that climbs in octaves','size 0.5 1\nshimmer 0 1\npitch -12 24 lin st\nmix 0 1','''{ |in, size = 0.85, shimmer = 0.5, pitch = 12, mix = 0.4|
	var back = LocalIn.ar(2), x = in + (PitchShift.ar(back, 0.2, pitch.midiratio, 0.002, 0.03) * shimmer * 0.7);
	x = DelayN.ar(x, 0.1, 0.03);
	8.do { x = AllpassC.ar(x, 0.12, [Rand(0.01, 0.11), Rand(0.01, 0.11)], size * 5) };
	x = LeakDC.ar(LPF.ar(x, 7000)) * 0.6;
	LocalOut.ar(x.softclip * size);
	(in * (1 - (mix * 0.5))) + (x * mix.lag(0.05))
}'''),
(E,'Movement','Chorus','six moving voices','rate 0.05 6 exp Hz\ndepth 0 1\nmix 0 1','''{ |in, rate = 0.5, depth = 0.4, mix = 0.5|
	var wet = 3.collect { |i| DelayC.ar(in, 0.05, SinOsc.kr(rate * (1 + (i * 0.13)), [0, 1.6] + (i * 2.1), depth * 0.004, 0.012 + (i * 0.003))) }.sum * 0.5;
	XFade2.ar(in, wet, mix.lag(0.05) * 2 - 1)
}'''),
(E,'Movement','Flanger','a jet, or a metal pipe with more feedback','rate 0.02 5 exp Hz\ndepth 0 1\nfeedback -0.97 0.97\nmix 0 1','''{ |in, rate = 0.15, depth = 0.7, feedback = 0.6, mix = 0.5|
	var back = LocalIn.ar(2), time = SinOsc.ar(rate, [0, 0.6]).range(0.0004, 0.0004 + (0.007 * depth.lag(0.1)));
	var wet = DelayC.ar(in + (back * feedback.lag(0.05)), 0.02, time);
	LocalOut.ar(wet.softclip);
	XFade2.ar(in, wet, mix.lag(0.05) * 2 - 1)
}'''),
(E,'Movement','Phaser','eight stages','rate 0.02 8 exp Hz\ndepth 0 1\nfeedback 0 0.95\nmix 0 1','''{ |in, rate = 0.3, depth = 0.8, feedback = 0.4, mix = 0.5|
	var back = LocalIn.ar(2), x = in + (back * feedback.lag(0.05)), sweep = SinOsc.kr(rate, [0, 0.5]).exprange(200, 200 + (3000 * depth));
	8.do { |i| x = BAllPass.ar(x, sweep * (1 + (i * 0.35)), 1.2) };
	LocalOut.ar(x.softclip);
	XFade2.ar(in, x, mix.lag(0.05) * 2 - 1)
}'''),
(E,'Movement','Trance Gate','chops in time with the song','notes: 1, 2, 3, 4, 6, 8, 12, 16\nwidth 0.05 0.95\nsoft 0.001 0.1 exp s\ndepth 0 1','''{ |in, notes = 3, width = 0.5, soft = 0.004, depth = 1, beat = 0|
	var n = Select.kr(notes, [1, 2, 3, 4, 6, 8, 12, 16]);          // how many in a beat
	var on = (beat * n).frac < width;
	in * (1 - (depth.lag(0.05) * (1 - on.lag(soft))))
}'''),
(E,'Movement','Ring Modulator','bells and robots','carrier 1 4000 exp Hz\nwobble 0 1\nmix 0 1','''{ |in, carrier = 220, wobble = 0, mix = 0.7|
	var osc = SinOsc.ar(carrier.lag(0.05) * LFNoise2.kr(4, wobble * 0.3, 1));
	XFade2.ar(in, in * osc * 1.4, mix.lag(0.05) * 2 - 1)
}'''),
(E,'Movement','Frequency Shifter','every partial up or down by the same amount, so harmony comes apart','shift -500 500 lin Hz\nfeedback 0 0.95\nmix 0 1','''{ |in, shift = 3, feedback = 0.3, mix = 0.5|
	var back = LocalIn.ar(2), wet = FreqShift.ar(in + (back * feedback.lag(0.05)), shift.lag(0.05));
	LocalOut.ar(DelayN.ar(LeakDC.ar(wet), 0.05, 0.03).softclip);
	XFade2.ar(in, wet, mix.lag(0.05) * 2 - 1)
}'''),
(E,'Dirt','Bit Crusher','fewer bits, fewer samples','bits 1 16\nrate 200 44100 exp Hz\nmix 0 1','''{ |in, bits = 6, rate = 9000, mix = 1|
	var wet = Latch.ar(in, Impulse.ar(rate.lag(0.05))).round(0.5 ** (bits.lag(0.05) - 1));
	XFade2.ar(in, wet, mix.lag(0.05) * 2 - 1)
}'''),
(E,'Dirt','Wave Folder','folds the tops over, brighter the harder it is pushed','fold 1 30 exp\nlean -1 1\ntone 500 16000 exp Hz\nlevel 0 1','''{ |in, fold = 4, lean = 0, tone = 9000, level = 0.5|
	var x = LeakDC.ar(((in * fold.lag(0.05)) + lean.lag(0.05)).fold2(1));
	LPF.ar(x, tone.lag(0.05)) * level.lag(0.05)
}'''),
(E,'Filter','Moog Ladder','low-pass with a sweep in time with the song','cutoff 40 14000 exp Hz\nres 0 1\nsweep 0 5 lin oct\nbeats 0.25 16 exp\ndrive 1 10 exp','''{ |in, cutoff = 900, res = 0.4, sweep = 0, beats = 4, drive = 1.5, beat = 0|
	var move = 2 ** (SinOsc.kr(0, (beat / beats).frac * 2pi) * sweep * 0.5);
	MoogFF.ar((in * drive).tanh, (cutoff.lag(0.03) * move).clip(20, 18000), res * 3.8) * (1 + (res * 1.5))
}'''),
(E,'Filter','Talk Box','vowels: from ah through eh, ee and oh to oo','vowel 0 4\nsharp 0.02 0.3 exp\nmix 0 1','''{ |in, vowel = 0, sharp = 0.08, mix = 1|
	var table = [[730, 530, 270, 570, 300], [1090, 1840, 2290, 840, 870], [2440, 2480, 3010, 2410, 2240]];
	var wet = table.collect { |f, i| BPF.ar(in, SelectX.kr(vowel.lag(0.05), f), sharp) * [1, 0.6, 0.35][i] }.sum * (2.2 / sharp.sqrt);
	XFade2.ar(in, wet, mix.lag(0.05) * 2 - 1)
}'''),
(E,'Filter','Resonator','strings tuned to a chord that ring with whatever you play','root 24 72 steps\nchord: major, minor, sus 4, fifths, octaves\ndecay 0.1 12 exp s\nmix 0 1','''{ |in, root = 45, chord = 1, decay = 3, mix = 0.4|
	var steps = [[0, 4, 7, 12], [0, 3, 7, 12], [0, 5, 7, 12], [0, 7, 14, 21], [0, 12, 24, 36]];
	var wet = 4.collect { |i| var f = (root + Select.kr(chord, steps.flop[i])).midicps; Pan2.ar(CombC.ar(in.sum * 0.12, 0.05, f.reciprocal, decay), [-0.6, 0.5, -0.2, 0.7][i]) }.sum;
	XFade2.ar(in, LeakDC.ar(LPF.ar(wet, 6000)).softclip, mix.lag(0.05) * 2 - 1)
}'''),
(E,'Pitch','Harmonizer','two more voices, each at its own interval','one -24 24 steps st\ntwo -24 24 steps st\ndetune 0 30 lin cents\ndry 0 1\nwet 0 1','''{ |in, one = 7, two = -12, detune = 8, dry = 1, wet = 0.6|
	var a = PitchShift.ar(in.sum * 0.5, 0.08, (one + (detune / 100)).midiratio, 0, 0.004);
	var b = PitchShift.ar(in.sum * 0.5, 0.08, (two - (detune / 100)).midiratio, 0, 0.004);
	(in * dry.lag(0.05)) + (Pan2.ar(a, -0.5) + Pan2.ar(b, 0.5) * wet.lag(0.05) * 1.4)
}'''),
(E,'Spectral','Freeze','holds the sound of one moment for as long as you like. Automate freeze','freeze: off, on\nblur 0 1\nmix 0 1','''{ |in, freeze = 0, blur = 0.2, mix = 1|
	var c = FFT(LocalBuf([4096, 4096]), in, 0.25, 1);
	c = PV_MagFreeze(c, freeze > 0.5); c = PV_MagSmear(c, blur * 40);
	XFade2.ar(in, IFFT(c, 1), mix.lag(0.05) * 2 - 1)
}'''),
(E,'Spectral','Grain Cloud','a cloud of little pieces of what just went by','size 0.01 0.5 exp s\ndensity 2 120 exp Hz\npitch -24 24 lin st\nspray 0 1.5 lin s\nmix 0 1','''{ |in, size = 0.12, density = 25, pitch = 0, spray = 0.3, mix = 0.5|
	var buf = LocalBuf(SampleRate.ir * 4, 1).clear, at = Phasor.ar(0, 1, 0, SampleRate.ir * 4), t = Dust.kr(density), wet;
	BufWr.ar(in.sum * 0.7, buf, at);
	wet = GrainBuf.ar(2, t, size, buf, (pitch + TRand.kr(-0.08, 0.08, t)).midiratio, (A2K.kr(at) / (SampleRate.ir * 4) - ((TRand.kr(0, 1, t) * spray + (size * 4.2) + 0.05) / 4)).wrap(0, 1), 2, TRand.kr(-0.9, 0.9, t), -1, 64);
	XFade2.ar(in, wet * 0.8, mix.lag(0.05) * 2 - 1)
}'''),
(E,'Dynamics','Compressor','evens out the level, or squashes it flat','threshold -50 0 lin dB\nratio 1 20 exp\nattack 0.001 0.1 exp s\nrelease 0.02 1 exp s\ngain 0 30 lin dB','''{ |in, threshold = -20, ratio = 4, attack = 0.005, release = 0.12, gain = 6|
	Compander.ar(in, in.sum * 0.5, threshold.dbamp, 1, ratio.reciprocal, attack, release) * gain.dbamp.lag(0.05)
}'''),
(E,'Dynamics','Ducker','dips on every beat, as if a kick drum pushed it down','depth 0 1\nlength 0.1 1 lin beats\nevery: beat, half beat, two beats, bar','''{ |in, depth = 0.8, length = 0.6, every = 0, beat = 0|
	var span = Select.kr(every, [1, 0.5, 2, 4]), at = (beat / span).frac * span;
	in * (1 - (depth.lag(0.05) * (1 - (at / length).clip(0, 1).squared))).lag(0.004)
}'''),
(E,'Space','Wide','spreads a mono sound, and leaves the low end in the middle','width 0 2\nbass 40 500 exp Hz','''{ |in, width = 1.3, bass = 150|
	var mid = in.sum * 0.5, side = (in[0] - in[1]) * 0.5 + (DelayN.ar(mid, 0.03, 0.013) * 0.35 * (width - 1).max(0));
	side = HPF.ar(side, bass) * width.lag(0.05);
	[mid + side, mid - side]
}'''),
(I,'Starters','Two Saws','a plain synth to build on','cutoff 100 12000 exp Hz\nres 0 1\ndetune 0 40 lin cents\nattack 0.001 4 exp s\nrelease 0.01 6 exp s','''{ |freq = 220, gate = 1, amp = 0.8, cutoff = 2500, res = 0.25, detune = 9, attack = 0.01, release = 0.4|
	var env = Env.adsr(attack, 0.3, 0.7, release).kr(2, gate);
	var x = Saw.ar(freq * [detune.neg, detune].div(1).collect { |c| (c / 100).midiratio }) * 0.6;
	MoogFF.ar(x, (cutoff.lag(0.05) * (1 + env)).clip(40, 18000), res * 3.6) * env * amp
}'''),
(I,'Starters','Plucked String','a string on a neck, muted or ringing','decay 0.1 12 exp s\npick 0.02 0.5\nbright 0 0.95\nbody 0 1','''{ |freq = 220, gate = 1, amp = 0.4, decay = 5, pick = 0.15, bright = 0.6, body = 0.4|
	var burst = PinkNoise.ar(1) * Env.perc(0.001, 0.02).ar;
	var x = Pluck.ar(burst - DelayN.ar(burst, 0.05, pick / freq), 1, 0.05, freq.reciprocal, decay, 1 - bright) * 3;
	x = x + (BPF.ar(x, [110, 240, 420], 0.3).sum * body);
	DetectSilence.ar(x + Env.perc(0, 0.1).ar, 0.0004, 0.2, 2);
	x * Env.asr(0.001, 1, 0.12).kr(2, gate) * amp
}'''),
(I,'Starters','FM Bell','two sines, one inside the other','ratio 0.5 9\nindex 0 12\ndecay 0.1 12 exp s','''{ |freq = 440, amp = 0.3, ratio = 3.51, index = 4, decay = 3|
	var env = Env.perc(0.002, decay).ar(2), inner = SinOsc.ar(freq * ratio) * index * env.squared;
	SinOsc.ar(freq * [0.999, 1.001], inner) * env * amp
}'''),
(I,'Starters','Drone Choir','a voice for every note you hold, breathing','cutoff 200 6000 exp Hz\nbreath 0 1\nattack 0.05 8 exp s\nrelease 0.1 12 exp s','''{ |freq = 110, gate = 1, amp = 1.4, cutoff = 1400, breath = 0.3, attack = 1.5, release = 3|
	var env = Env.asr(attack, 1, release).kr(2, gate);
	var x = 6.collect { |i| Pan2.ar(LFSaw.ar(freq * LFNoise2.kr(0.6, 0.006, 1) * [1, 1, 2, 0.5, 1, 1.5][i], i), i.linlin(0, 5, -0.8, 0.8)) }.sum * 0.2;
	x = BPF.ar(x, cutoff.lag(0.05) * [1, 1.7], 0.5).sum + (PinkNoise.ar(breath * 0.1) ! 2);
	x * env * amp * LFNoise2.kr(0.3).range(0.7, 1)
}'''),
(I,'Starters','Kick','a drum in three parts: thump, drop and click','tune 30 90 exp Hz\ndrop 1 12 exp\nlength 0.05 2 exp s\nclick 0 1\ndirt 1 20 exp','''{ |amp = 0.7, tune = 48, drop = 5, length = 0.4, click = 0.4, dirt = 2|
	var env = Env.perc(0.001, length, 1, -5).ar(2), sweep = Env([drop, 1], [0.06], -5).ar;
	var x = SinOsc.ar(tune * sweep) * env + (HPF.ar(WhiteNoise.ar, 2500) * Env.perc(0.0005, 0.012).ar * click);
	(x * dirt).tanh / dirt.sqrt * amp
}'''),
]
