// in is the sound of the track, left and right. Every other argument is a knob.
// A line like the next one sets its range: name, lowest, highest, exp or lin, unit
// drive 1 40 exp
// cutoff 100 16000 exp Hz
// mix 0 1

{ |in, drive = 4, cutoff = 6000, mix = 1|
	var wet = (in * drive.lag(0.05)).tanh;
	wet = LPF.ar(wet, cutoff.lag(0.05));
	XFade2.ar(in, wet, mix.lag(0.05) * 2 - 1)
}
