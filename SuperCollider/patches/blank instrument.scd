// Every argument is a knob. A line like the next one sets its range: name, lowest, highest, exp or lin, unit
// cutoff 100 12000 exp Hz
// res 0 1
// shape: saw, square, triangle

{ |freq = 220, gate = 1, amp = 0.5, cutoff = 2000, res = 0.3, shape = 0, attack = 0.01, release = 0.3|
	var env = Env.adsr(attack, 0.2, 0.7, release).kr(2, gate);
	var osc = Select.ar(shape, [Saw.ar(freq), Pulse.ar(freq), LFTri.ar(freq)]);
	MoogFF.ar(osc, cutoff.lag(0.05), res * 3.6) * env * amp
}
