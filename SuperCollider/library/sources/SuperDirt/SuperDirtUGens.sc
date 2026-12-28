// Stand-ins for SuperDirt's helpers, for compiling its synths on their own. They add the volume that SuperDirt applies elsewhere.
DirtPan { *ar { |signals, numChannels, pan = 0, mul = 1| var s = signals.asArray; ^if(s.size < 2) { Pan2.ar(s[0], pan, mul * \amp.kr(0.3)) } { Balance2.ar(s[0], s[1], pan, mul * \amp.kr(0.3)) } } }
DirtFreqScale { *kr { |speed = 1, accelerate = 0, sustain = 1| ^speed * (1 + Line.kr(0, accelerate, sustain)) } }
