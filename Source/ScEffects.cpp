#include "SynthLibrary.h"

// Effect blocks in SuperCollider: the Examples menu and the guide in the help window both list these.
namespace tl
{
const std::vector<ScEffect>& scEffects()
{
    static const std::vector<ScEffect> v {
        { "Filter that moves", "Tone", "A low-pass that opens and closes slowly.", R"(// moving filter
{ |in|
	var cut = SinOsc.kr(0.1).exprange(300, 5000);   // 0.1 times a second, between 300 and 5000 Hz
	RLPF.ar(in, cut, 0.3)                            // 0.3: a smaller number rings more
})" },
        { "Auto-wah", "Tone", "A filter that opens with how hard you play.", R"(// auto-wah
{ |in|
	var loud = Amplitude.kr(in.sum, 0.01, 0.2);
	RLPF.ar(in, (300 + (loud * 6000)).clip(300, 6000), 0.2) * 0.8
})" },
        { "Three-band EQ", "Tone", "Bass, middle and treble, in dB.", R"(// eq
{ |in|
	var sig = BLowShelf.ar(in, 120, 1, 3);           // where, how wide, how many dB
	sig = BPeakEQ.ar(sig, 800, 1, -3);
	BHiShelf.ar(sig, 6000, 1, 2)
})" },
        { "Overdrive", "Dirt", "Warm distortion, with the harsh top taken off.", R"(// overdrive
{ |in|
	var drive = 8;
	var sig = (HPF.ar(in, 80) * drive).tanh;
	LPF.ar(sig, 5000) * 0.4
})" },
        { "Bit crusher", "Dirt", "Fewer steps in level and in time.", R"(// crusher
{ |in|
	var sig = Latch.ar(in, Impulse.ar(8000));        // 8000 samples a second
	(sig * 32).round / 32                            // 32 steps up and down
})" },
        { "Wave folder", "Dirt", "Peaks bend back on themselves.", R"(// folder
{ |in|
	var amount = SinOsc.kr(0.2).range(1, 6);
	LeakDC.ar((in * amount).fold2(0.5)) * 0.7
})" },
        { "Echo in time", "Echo and space", "Repeats every three sixteenths of the song.", R"(// echo
{ |in|
	var time = 0.75 / ~clock.tempo;                  // in beats, turned into seconds
	var echo = CombL.ar(HPF.ar(in, 200), 2, time, 3); // 3: seconds until it is gone
	in + (LPF.ar(echo, 4000) * 0.4)
})" },
        { "Ping-pong echo", "Echo and space", "Repeats that go left, right, left.", R"(// ping-pong
{ |in|
	var time = 0.5 / ~clock.tempo, back = LocalIn.ar(2);
	var left = DelayL.ar(in.sum * 0.5 + (back[1] * 0.6), 2, time);
	var right = DelayL.ar(left, 2, time);
	LocalOut.ar([left, right]);
	in + ([left, right] * 0.5)
})" },
        { "Reverb", "Echo and space", "A room of any size.", R"(// reverb
{ |in| FreeVerb2.ar(in[0], in[1], 0.4, 0.8, 0.4) }   // mix, room, damping, each 0 to 1)" },
        { "Big dark hall", "Echo and space", "A long tail made of many short echoes.", R"(// hall
{ |in|
	var wet = DelayN.ar(HPF.ar(in, 150), 0.05, 0.03);
	6.do { wet = AllpassL.ar(LPF.ar(wet, 5000), 0.1, { Rand(0.02, 0.09) } ! 2, 4) };
	in + (wet * 0.4)
})" },
        { "Chorus", "Movement", "Copies that drift in and out of tune.", R"(// chorus
{ |in|
	var wet = 4.collect { |i| DelayC.ar(in, 0.05, SinOsc.kr(0.3 + (i * 0.13), i).range(0.008, 0.02)) }.sum;
	(in * 0.6) + (wet * 0.2)
})" },
        { "Flanger", "Movement", "A very short delay that sweeps, fed back.", R"(// flanger
{ |in|
	var back = LocalIn.ar(2);
	var wet = DelayC.ar(in + (back * 0.7), 0.02, SinOsc.kr(0.15).exprange(0.0005, 0.008));
	LocalOut.ar(wet);
	(in + wet) * 0.5
})" },
        { "Phaser", "Movement", "Notches that wander up and down.", R"(// phaser
{ |in|
	var wet = in, lfo = SinOsc.kr(0.3).exprange(300, 3000);
	4.do { |i| wet = BAllPass.ar(wet, lfo * (1 + (i * 0.4)), 1) };
	(in + wet) * 0.5
})" },
        { "Tremolo", "Movement", "Louder and softer, four times a beat.", R"(// tremolo
{ |in| in * LFPulse.kr(~clock.tempo * 4, 0, 0.5).lag(0.005) })" },
        { "Ring modulator", "Movement", "Metallic: the sound times a steady tone.", R"(// ring
{ |in| (in * SinOsc.ar(220) * 0.7) + (in * 0.3) })" },
        { "Octave down", "Pitch and grains", "Adds the same sound an octave lower.", R"(// octave
{ |in| (in * 0.6) + (PitchShift.ar(in, 0.1, 0.5, 0, 0.004) * 0.6) }   // 0.5: half the pitch)" },
        { "Grain cloud", "Pitch and grains", "Short pieces of the last second, scattered.", R"(// grains
{ |in|
	var buf = LocalBuf(s.sampleRate, 1).clear, where = Phasor.ar(0, 1, 0, BufFrames.kr(buf));
	var wet;
	BufWr.ar(in.sum * 0.5, buf, where);
	wet = GrainBuf.ar(2, Dust.kr(25), 0.15, buf, 1, (where / BufFrames.kr(buf) - LFNoise1.kr(10).range(0.2, 0.8)).wrap(0, 1), 2, LFNoise1.kr(20));
	(in * 0.5) + wet
})" },
        { "Spectral smear", "Pitch and grains", "Every tone runs into its neighbours.", R"(// smear
{ |in|
	var chain = FFT({ LocalBuf(2048) } ! 2, in);
	chain = PV_MagSmear(chain, 12);
	IFFT(chain) * 0.7 + (in * 0.3)
})" },
        { "Compressor", "Level", "Brings loud and soft closer together.", R"(// compressor
{ |in| Compander.ar(in, in.sum * 0.5, 0.1, 1, 0.25, 0.005, 0.1) * 2 }   // above 0.1, four times less; then twice as loud)" },
        { "Wider", "Level", "Pushes the sides apart.", R"(// wider
{ |in|
	var mid = in.sum * 0.5, side = (in[0] - in[1]) * 0.5;
	side = side * 1.8;
	[mid + side, mid - side]
})" },
        { "Listens to another block", "Level", "Follows a value that another block sends. Try Conductor, a ChucK instrument, on any channel.", R"(// listener
{ |in| RLPF.ar(in, ~get.(\sweep, 800).lag(0.05), 0.25) * 0.7 })" } };
    return v;
}
const char* const kOwnEffect = R"(// my effect
// in: the channel's sound. The last line is what you hear.
{ |in|
	var cutoff = 1500, drive = 3, mix = 0.7;
	var wet = (in * drive).tanh;
	wet = RLPF.ar(wet, cutoff, 0.4) * 0.6;
	(in * (1 - mix)) + (wet * mix)
})";
// What an effect in the guide is tried on: a plucked line, a kick and a hat.
static const char* const kTestLoop = "{ var t = Impulse.kr(4), n = Demand.kr(t, 0, Dseq([45, 57, 60, 64, 52, 60, 55, 67], inf)).midicps, k = Impulse.kr(2); ((RLPF.ar(Saw.ar(n * [1, 1.004]), 2500, 0.5) * Decay2.kr(t, 0.004, 0.25) * 0.25) + (SinOsc.ar(Decay2.kr(k, 0.001, 0.06) * 180 + 48) * Decay2.kr(k, 0.002, 0.3) * 0.35) + (HPF.ar(WhiteNoise.ar(0.12 ! 2), 7000) * Decay2.kr(t, 0.001, 0.05))) }.value";
juce::String tryEffect (const juce::String& code) { return "~clock = ~clock ? TempoClock.default; { var in = " + juce::String (kTestLoop) + "; (\n" + code + "\n).value(in) * 0.7 }.play"; }
juce::String tryInstrument (const juce::String& code) { return "fork { var piece = {\n" + code + "\n}.value; s.sync; piece.play }"; }
} // namespace tl
