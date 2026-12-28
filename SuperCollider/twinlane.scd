// Twinlane's side of SuperCollider. Twinlane starts sclang with this file and sends it OSC.
// The clip launcher, the sample events and the cc_ sounds follow the user's own codeclips.scd.
(
var port = "TWINLANE_PORT".getenv.asInteger, key = "TWINLANE_KEY".getenv.asSymbol;
var channels = 33, master = 32, fxRow = 12, beatsPerBar = 4;
var outs = channels * 2, ins = outs + 2;                 // the first pair of inputs is the audio input
var chans, shared = Environment.new, pool = IdentityDictionary.new, defCount = 0;
var epoch = -1, running = false, quantBars = 1, masterGroup, options, tell, evalCode, make, prepare, start, launch;
var setClock, toGrid, portal, netOf, nets = IdentityDictionary.new, netSeen = Array.newClear(64), sendNet, getNet, dest, route, stop, applyFx, busOf, dryOf, makeGroups, regionOf, receive, cue, hush, hushes, busy = false, terms = IdentityDictionary.new, termGroup, evalIn, termsOff = 0, sortFx, looses = IdentityDictionary.new, loosen, clipsOff = 0, unplayed, evalLoose;
var sigs = IdentityDictionary.new, sigWhen = IdentityDictionary.new, sigOf, fireSig, onSig;
var pats = Array.newClear(12), patOf = IdentityDictionary.new, patMake, patTime, patStart, patStop, patBang, patPlay, patNotes, patLoop, plainNote;

// Channel 32 is the master and sits on outputs 0 and 1, so a plain { }.play goes there.
dest = { |c| chans[c][\to] ? c };                         // the channel a strip's clips play through
busOf = { |c| if(c == master) { 0 } { c * 2 + 2 } };
dryOf = { |c| outs + 2 + busOf.(c) };

// Values that all blocks share, in every language. ~send.(\name, value) and ~get.(\name, 800) work in sounds and in patterns.
netOf = { |name, other = 0| nets[name] ?? { var k = nets.size; if(k > 63) { Error("There are more than 64 shared values").throw }; nets[name] = k; tell.("net", k, other, name); k } };
sendNet = { |name, value|
	var bus = 15000 + netOf.(name.asSymbol);
	if(UGen.buildSynthDef.notNil) { var x = value.asArray[0]; if(x.isKindOf(UGen) and: { x.rate == \audio }) { x = A2K.kr(x) }; ReplaceOut.kr(bus, if(x.isKindOf(UGen) and: { x.rate == \control }) { x } { DC.kr(x) }) } { s.sendMsg("/c_set", bus, value) };
	value
};
getNet = { |name, other = 0|
	var k = netOf.(name.asSymbol, other);
	if(UGen.buildSynthDef.notNil) { In.kr(15000 + k) } { netSeen[k] ? other }
};

// Events that all languages share, each on its own sample. ~fire.(\hit) or ~fire.(\hit, 0.8) anywhere in code or a pattern; in a sound, ~fire.(\hit, Impulse.ar(4)).
// In a sound, ~on.(\hit) is a trigger: EnvGen.ar(Env.perc, ~on.(\hit)). In code, ~on.(\hit, { |value| ... }) runs that, a few milliseconds late.
sigOf = { |name| name = name.asSymbol; sigs[name] ?? { var k = sigs.size; if(k > 63) { Error("There are more than 64 events").throw }; sigs[name] = k; tell.("sig", k, 0, name); k } };
fireSig = { |name, value = 1|
	var k = sigOf.(name);
	if(UGen.buildSynthDef.notNil) { var x = value.asArray[0]; Out.ar(896 + k, case { x.isKindOf(UGen).not } { Impulse.ar(0) * x } { x.rate == \audio } { x } { Trig1.ar(K2A.ar(x), SampleDur.ir) * K2A.ar(x) }) } { s.sendBundle(s.latency, ["/twinlane/fire", k, value.asFloat]) };
	value
};
onSig = { |name, func|
	var k = sigOf.(name);
	if(UGen.buildSynthDef.notNil) { In.ar(960 + k) } { if(sigWhen[k].isNil) { sigWhen[k] = IdentityDictionary.new }; if(func.isNil) { sigWhen[k].removeAt(currentEnvironment) } { sigWhen[k][currentEnvironment] = func }; nil }
};

// Notes for the grid: ~toGrid.("Drums", [[36, 110, 0], [38, 100, 1, 0.25]])  - note, velocity, beat, length - or a pattern and how many beats of it:
// ~toGrid.("Bass", Pbind(\degree, Pseq([0, 3, 5], inf), \dur, 0.5), 16). The channel is a name or a number; a name that is not there gets a new one.
toGrid = { |to, notes, beats = 16|
	var list, parts;
	if(notes.isKindOf(Pattern)) {
		var stream = notes.asStream, now = 0, e, count = 0; list = List.new;
		while { (now < (beats - 0.0001)) and: { count < 20000 } and: { (e = stream.next(Event.default)).notNil } } {
			count = count + 1;
			e.use { if(e.isRest.not) { ~midinote.value.asArray.do { |m, i| list.add([m, (~velocity ?? { ~amp.value.asArray.wrapAt(i).max(0).sqrt * 127 }).asArray.wrapAt(i), now, ~sustain.value.asArray.wrapAt(i)]) } } }; now = now + (e.delta ? 0.25).max(0.001);
		};
	} { list = notes.asArray.collect { |n| if(n.isKindOf(Event)) { [n[\midinote] ? n[\note] ? 60, n[\velocity] ? n[\vel] ? 100, n[\beat] ? n[\time] ? 0, n[\dur] ? 0.25] } { n.asArray } } };
	list = list.select { |n| (n.size >= 3) and: { n[0].isKindOf(SimpleNumber) } };
	if(list.size == 0) { "~toGrid: there are no notes in that".postln } {
		parts = list.asArray.clump(40);
		parts.do { |c, i| tell.("grid", if(i == 0) { 1 } { 0 }, if(i == (parts.size - 1)) { 1 } { 0 }, to.asString.tr($|, $ ) ++ "|" ++ c.collect { |n| [n[0], n[1], n[2], n[3] ? 0.25].collect { |x| x.asFloat.round(0.0001) }.join(",") }.join(";")) };
	};
	list.size
};

// A patch: { |in, cutoff = 800| ... } is an effect, { |freq, gate, amp| ... } an instrument, and a SynthDef is taken as it is.
portal = { |f|
	var names, fx, gate = { |names|                       // the function's own gate, if it has one: a second of the same name would never hear a note
		var def = UGen.buildSynthDef, own = def.allControlNames.detect { |c| c.name == \gate }, from;
		if(own.isNil) { \gate.kr(1) } { from = def.children.detect { |u| u.isKindOf(Control) and: { own.index >= u.specialIndex } and: { own.index < (u.specialIndex + u.channels.size) } }; from.channels[own.index - from.specialIndex] }
	};
	case { f.isKindOf(SynthDef) } { f } { f.isKindOf(Function).not } { Error("This has to be a function, { |in| ... } or { |freq, gate, amp| ... }, or a SynthDef").throw } {
		names = (f.def.argNames ? []).asArray; fx = [\in, \input].includes(names[0]);
		SynthDef(\tl_patch, {
			var sig = SynthDef.wrap(f, nil, if(fx) { [In.ar(2, 2)] } { [] }), all, free;
			if(sig.isKindOf(SimpleNumber) or: { sig.isNil }) { Error("The last line has to be the sound").throw };
			all = sig.asArray.flat; if(all.any { |x| x.isUGen.not and: { x.isKindOf(SimpleNumber).not } }) { Error("The last line has to be the sound").throw };
			free = all.any { |x| x.isUGen and: { x.canFreeSynth } };
			all = all.collect { |x| case { x.isKindOf(SimpleNumber) } { DC.ar(x) } { x.rate == \audio } { x } { K2A.ar(x) } };
			sig = if(all.size == 1) { all ++ all } { 2.collect { |i| all.select { |x, k| (k % 2) == i }.sum } };
			if(fx.not) {
				if(names.includes(\amp).not and: { names.includesAny([\vel, \velocity]).not }) { sig = sig * \tl_vel.kr(0.5) };
				if(free.not) { sig = sig * Linen.kr(gate.(names), 0.005, 1, 0.1, 2) };
			};
			Out.ar(0, sig);
		})
	}
};

// Lines that start with @tl are for Twinlane, not for the reader.
tell = { |what, c, row, text = ""| ("@tl % % % %".format(what, c, row, text.asString.split(Char.nl)[0])).postln };

options = ServerOptions.new;
options.numOutputBusChannels = outs; options.numInputBusChannels = ins;
options.numAudioBusChannels = 1024; options.numControlBusChannels = 16384;
options.numBuffers = 1024; options.maxNodes = 4096; options.maxSynthDefs = 4096; options.maxLogins = 8;
options.memSize = 131072; options.numWireBufs = 512;
s = Server.remote(\twinlane, NetAddr("127.0.0.1", port), options);
Server.default = s;
s.latency = 0.1;

// ---------- samples: every sample in Twinlane's instrument list, by name ----------
regionOf = { |smp, slice|
	var a = smp[\trim][0], b = smp[\trim][1], pts;
	if(slice.isNil) { [a, b] } {
		pts = [a] ++ smp[\slices].select { |x| x > a and: { x < b } } ++ [b];
		slice = slice.asInteger.mod(pts.size - 1);
		[pts[slice], pts[slice + 1]]
	}
};
Event.addEventType(\sample, { |server|
	var tempo = thisThread.clock.tempo, group = ~group.asControlInput, out = ~out;
	var bundle = [~sample, ~slice, ~rate ? 1, ~pitch ? 0, ~amp.value, ~pan.value, ~offset ? 0].flop.collect { |args|
		var name, slice, rate, pitch, amp, pan, offset, smp, region, len, begin, secs;
		#name, slice, rate, pitch, amp, pan, offset = args;
		smp = pool[name.asSymbol];
		if(smp.isNil) { ("No sample called " ++ name ++ ". There are: " ++ pool.keys.asArray.sort.join(", ")).postln; nil } {
			region = regionOf.(smp, slice);
			rate = rate * pitch.midiratio;
			~loopBeats !? { rate = rate * ((smp[\trim][1] - smp[\trim][0]) / smp[\sr]) / (~loopBeats / tempo) };
			len = (region[1] - region[0]) * (1 - offset.clip(0, 0.999));
			begin = if(rate < 0) { region[0] + len - 1 } { region[1] - len };
			secs = len / smp[\sr] / rate.abs.max(0.001);
			if((~cut ? true) != false) { secs = min(secs, ~dur.value.asFloat * (~stretch.value ? 1) / tempo) };
			[\s_new, \cc_sample, server.nextNodeID, 0, group, \out, out, \buf, smp[\buf].bufnum, \rate, rate,
				\start, begin, \secs, secs, \amp, amp, \pan, pan, \attack, ~attack ? 0.001, \release, ~release ? 0.005]
		}
	}.reject(_.isNil);
	if(bundle.size > 0) { ~schedBundleArray.value(~lag, ~timingOffset, server, bundle, ~latency) };
});

// ---------- drum rack ----------
// Pbind(\type, \pad, \pad, Pseq([1, 5, 2, 5], inf), \dur, 0.5, \velocity, 100).play
// The same as an OSC message, from any code:  s.addr.sendMsg("/twinlane/pad", 1, 100)
// \track sends it to a track by number; without it a pad plays on its own track.
Event.addEventType(\pad, { |server|
	var hits = [~pad ? 1, ~velocity ? 100, ~track ? 0].flop.collect { |x| ["/twinlane/pad", x[0].asInteger, x[1].asInteger, x[2].asInteger] };
	var offs = [~pad ? 1].flop.collect { |x| ["/twinlane/padoff", x[0].asInteger] };
	~schedBundleArray.value(~lag, ~timingOffset, server, hits, ~latency);
	~schedBundleArray.value(~lag, ~sustain.value.asFloat + ~timingOffset, server, offs, ~latency);
});

// ---------- channels ----------
// What the main terminal plays into a channel: its sounds have a group of their own, and whatever that group adds to outputs 0 and 1 is moved
// to the channel. TwinlaneRoute, a class of ours, makes that group the default one for code on the channel's clock, also for what it starts later.
termGroup = { |c|
	var kept, before = chans[0][\group];
	if(terms[c].isNil) {
		kept = Bus.audio(s, 2);
		Synth(\tl_keep, [\bus, 0, \to, kept], before, \addBefore);
		terms[c] = [Group.before(before), Synth(\tl_move, [\bus, 0, \kept, kept, \to, busOf.(c), \open, 1 - termsOff], before, \addBefore), kept];
		\TwinlaneRoute.asClass.groups[chans[c][\clock]] = terms[c][0];
	};
	terms[c][0]
};
// The same for a clip that starts sounds by itself, such as x = Synth(\cc_pad): they go to its channel, and end when the clip does.
loosen = { |c|
	var kept, before = chans[0][\group];
	if(looses[c].isNil) {
		kept = Bus.audio(s, 2);
		Synth(\tl_keep, [\bus, 0, \to, kept], before, \addBefore);
		looses[c] = [Group.before(before), Synth(\tl_move, [\bus, 0, \kept, kept, \to, busOf.(dest.(c)), \open, 1 - clipsOff], before, \addBefore), kept];
	};
	looses[c][0]
};
evalIn = { |c, code|
	var route = \TwinlaneRoute.asClass, was = TempoClock.default;
	if(c == master or: { route.isNil }) { code.interpretPrint } {
		route.now = termGroup.(c); TempoClock.default = chans[c][\clock];
		{ code.interpretPrint }.protect { route.now = nil; TempoClock.default = was };
	};
};

makeGroups = {
	var used = terms.keys.asArray; terms.do { |x| x[2].free }; terms.clear; looses.do { |x| x[2].free }; looses.clear;
	masterGroup = Group.tail(s.defaultGroup);
	chans.do { |ch, c|
		ch[\group] = if(c == master) { masterGroup } { Group.before(masterGroup) };
		ch[\src] = Group.head(ch[\group]);
		ch[\fxGroup] = Group.after(ch[\src]);
		ch[\fx] = IdentityDictionary.new; ch[\synth] = nil;
		ch[\env].use { ~group = ch[\src] };
	};
	chans.do { |ch, c| if(ch[\to].notNil) { ch[\env].use { ~group = chans[ch[\to]][\src] } };
	};
	used.do { |c| termGroup.(c) };
};

// Silences the clips (0) or what a terminal plays (1) and lets it run on underneath, so that it comes back in its place. What drum pads
// play goes to the same buses; so the bus is noted before that code adds to it (keep), and only its own share is taken away after (hush).
hushes = [nil, nil];
hush = { |which, on|
	var put = { |bus, before, after, atEnd|
		var kept = Bus.audio(s, 2), a = Synth(\tl_keep, [\bus, bus, \to, kept], before, \addBefore);
		[a, if(atEnd) { Synth(\tl_hush, [\bus, bus, \kept, kept], after, \addAfter) } { Synth(\tl_hush, [\bus, bus, \kept, kept], after, \addBefore) }, kept]
	};
	if(which == 1) { termsOff = if(on) { 1 } { 0 }; terms.do { |x| x[1].set(\open, 1 - termsOff) } };
	if(which == 0) { clipsOff = if(on) { 1 } { 0 }; looses.do { |x| x[1].set(\open, 1 - clipsOff) } };
	if(on and: { hushes[which].isNil }) {
		hushes[which] = if(which == 0) { chans.collect { |ch, c| put.(busOf.(c), ch[\src], ch[\src], true) } } { [put.(busOf.(master), s.defaultGroup, chans[0][\group], false)] };
	};
	if(on.not and: { hushes[which].notNil }) {
		hushes[which].do { |x| x[0].set(\open, 1); x[1].set(\open, 1); SystemClock.sched(0.5, { x[2].free; nil }) }; hushes[which] = nil;
	};
};

evalCode = { |c, code, group|
	var func, result, err, route = \TwinlaneRoute.asClass, was = TempoClock.default;
	func = code.compile;
	if(func.isNil) { err = "Syntax error. The lines above say where" } {
		if(group.notNil) { route !? { route.now = group }; TempoClock.default = chans[c][\clock] };
		try { chans[c][\env].use { result = func.value } } { |e| err = e.errorString; e.reportError };
		if(group.notNil) { route !? { route.now = nil }; TempoClock.default = was };
		if(err.isNil and: { result.isKindOf(UGen) or: { result.isKindOf(Array) and: { result.size > 0 } and: { result.every(_.isKindOf(UGen)) } } }) { result = func };  // Saw.ar(440) without its braces
	};
	[result, err]
};

// Many examples end in .play. A clip is played by Twinlane, on the beat, so it leaves that off: this gives the code without it, or nil.
unplayed = { |code|
	var i = code.size - 1, rest;
	while { i >= 0 and: { [$ , $;, $), Char.nl, Char.tab, Char.ret].includes(code[i]) } } { i = i - 1 };
	rest = code.drop(i + 1);
	if(i > 0 and: { code[i] == $( }) { rest = rest.drop(rest.indexOf($)) + 1); i = i - 1 };
	if(i > 4 and: { code.copyRange(i - 4, i) == ".play" }) { code.keep(i - 4) ++ rest }
};

// Turns a clip's text into something that can start on a beat.
prepare = { |c, code|
	var ch = chans[c], res, err, name, group = loosen.(c), bare = unplayed.(code), nodes, waits, loose = false;
	if(bare.notNil) { #res, err = evalCode.(c, bare, group); if(err.notNil or: { [Pattern, Function].any { |k| res.isKindOf(k) }.not }) { bare = nil } };
	if(bare.isNil) { nodes = s.nextNodeID; waits = ch[\clock].queue.size; #res, err = evalCode.(c, code, group) } { nodes = s.nextNodeID; waits = 0 };
	if(err.isNil and: { res.isKindOf(Pattern).not } and: { res.isKindOf(Function).not }) {   // did it start sounds by itself?
		loose = (s.nextNodeID - nodes > 1) or: { ch[\clock].queue.size > waits } or: { [Node, Stream, Clock].any { |k| res.isKindOf(k) } };
	};
	if(err.isNil and: { res.isKindOf(Pattern).not } and: { res.isKindOf(Function).not }) {
		err = "A clip must end in a pattern or a function. This one gave: " ++ res.class;
	};
	if(err.isNil and: { res.isKindOf(Function) } and: { res.def.argNames.notNil } and: { res.def.argNames[0] == \in }) {
		err = "{ |in| ... } changes a channel's sound, so it belongs in an effect block";
	};
	if(err.isNil and: { res.isKindOf(Function) }) {
		name = ("tl_clip" ++ (defCount = defCount + 1)).asSymbol;
		try {
			SynthDef(name, { |out|
				var sig = ch[\env].use { SynthDef.wrap(res) }.asArray.flat;
				var env = EnvGen.kr(Env.asr(0.02, 1, 0.1), \tlgate.kr(1), doneAction: 2);
				sig = sig.collect { |x| if(x.rate == \audio) { x } { K2A.ar(x) } };
				if(sig.size < 2) { sig = sig[0] ! 2 };
				Out.ar(out, sig.keep(2) * env);
			}).add;
		} { |e| err = e.errorString };
	};
	[res, name, err, loose, code]
};

stop = { |c|
	var ch = chans[c];
	ch[\token] = ch[\token] + 1;                     // cancels a launch that is still waiting
	ch[\player] !? { ch[\player].stop };
	ch[\synth] !? { ch[\synth].set(\tlgate, 0) };
	ch[\player] = nil; ch[\synth] = nil;
	looses[c] !? { looses[c][0].freeAll }; ch[\loose] !? { if(ch[\loose].isKindOf(Stream)) { ch[\loose].stop } }; ch[\loose] = nil;
};

// Sends a strip's clips through another channel, also while they play.
route = { |c, to|
	var ch = chans[c], bus = busOf.(to), group = chans[to][\src];
	ch[\to] = to; ch[\env].use { ~group = group; ~bus = Bus(\audio, bus, 2, s) };
	looses[c] !? { looses[c][1].set(\to, bus) }; ch[\player] !? { ch[\player].event.put(\out, bus).put(\group, group) };
	ch[\synth] !? { ch[\synth].set(\out, bus).moveToHead(group) };
};

// Starts a prepared clip on the given beat of its channel's own clock, in place of the old one.
start = { |c, row, made, beat|
	var ch = chans[c], res = made[0], name = made[1], token = ch[\token] + 1, clock = ch[\clock];
	ch[\token] = token;
	if(made[3]) { clock.schedAbs(beat, { if(ch[\token] == token) { stop.(c); ch[\loose] = evalCode.(c, made[4], loosen.(c))[0]; tell.("loose", c, row) }; nil }) } { clock.schedAbs(beat - 0.02, {
		if(ch[\token] == token) {
			var secs = clock.beats2secs(beat), player;
			ch[\player] !? { ch[\player].stop }; ch[\player] = nil;
			if(res.isKindOf(Pattern)) {
				ch[\synth] !? { ch[\synth].set(\tlgate, 0) }; ch[\synth] = nil;
				player = EventStreamPlayer(Penvir(ch[\env], res).asStream,
					Event.default.copy.put(\out, busOf.(dest.(c))).put(\group, chans[dest.(c)][\src]));
				ch[\player] = player;
				clock.schedAbs(beat, { if(ch[\player] === player) { player.play(clock, false, 0) }; nil });
			} {
				s.makeBundle(s.latency + (secs - thisThread.seconds), {
					ch[\synth] !? { ch[\synth].set(\tlgate, 0) };
					ch[\synth] = Synth.head(chans[dest.(c)][\src], name, [\out, busOf.(dest.(c))]);
				});
			};
			looses[c] !? { looses[c][0].freeAll }; ch[\loose] !? { if(ch[\loose].isKindOf(Stream)) { ch[\loose].stop } }; ch[\loose] = nil;
			tell.("playing", c, row);
		};
		nil
	}) };
};

// A step in the song says: this clip on this beat, or silence (row -1). Twinlane sends it a little early.
// Several may be waiting at once, so they do not cancel each other as launches do; stopping the song cancels them all.
cue = { |ep, c, row, beat, tries = 0|
	var ch = chans[c], clock = ch[\clock], made, gen = ch[\gen];
	if(ep != epoch) {
		if(ep > epoch and: { tries < 60 }) { SystemClock.sched(0.005, { cue.(ep, c, row, beat, tries + 1); nil }) };  // the song's start has not been heard of here yet
	} {
		made = if(row >= 0) { ch[\cues][row] };
		if(row < 0 or: { made.notNil }) {
			clock.schedAbs(beat - 0.021, {
				if(epoch == ep and: { running } and: { ch[\gen] == gen }) {
					if(row >= 0) { start.(c, row, made, beat) } {
						ch[\token] = ch[\token] + 1;
						ch[\player] !? { ch[\player].stop }; ch[\player] = nil;
						s.makeBundle(s.latency + (clock.beats2secs(beat) - thisThread.seconds), { ch[\synth] !? { ch[\synth].set(\tlgate, 0) } });
						ch[\synth] = nil; tell.("stopped", c, -1);
					};
				};
				nil
			});
		};
	};
};

launch = { |c, row, code, armOnly = false|
	var ch = chans[c], made = prepare.(c, code), beat;
	if(made[2].notNil) { if(made[3]) {
		// it is sounding already: what the channel played before ends, and this one belongs to the clip from now on
		ch[\token] = ch[\token] + 1; ch[\player] !? { ch[\player].stop }; ch[\synth] !? { ch[\synth].set(\tlgate, 0) }; ch[\player] = nil; ch[\synth] = nil;
		ch[\loose] !? { if(ch[\loose].isKindOf(Stream)) { ch[\loose].stop } }; ch[\loose] = made[0]; ch[\want] = row; ch[\made] = made;
		if(armOnly) { stop.(c); tell.("armed", c, row) } { tell.("loose", c, row) }
	} { tell.("error", c, row, made[2]) } } {   // a broken edit never stops what is playing
		ch[\want] = row; ch[\made] = made;
		if(armOnly.not) {
			beat = ch[\clock].beats + 0.05;
			if(running and: { quantBars > 0 }) { beat = beat.roundUp(quantBars * beatsPerBar) };
			tell.("queued", c, row);
			start.(c, row, made, beat);
		} { tell.("armed", c, row) };
	};
};

// ---------- patterns that play the song's instruments ----------
// The Patterns window. Each one has a clock of its own, which follows the master's or a channel's at any ratio, and starts at beat 0. An event of the ordinary
// kind on such a clock is a note for Twinlane: \\degree, \\note, \\midinote, chords, \\dur, \\legato, \\amp or \\velocity all count. \\inst picks another instrument of the
// song by its number, \\track another channel. With an \\instrument it is a SynthDef, and sounds on the pattern's channel.
// ~bang = { ... } is called for each bang; a pattern or an event that it gives back is played. Without one, a bang starts the pattern from the top.
patTime = { |p, secs|                                     // sets its clock by the one it follows
	var k = chans[p[\src]][\clock];
	setClock.(p[\clock], k.tempo * p[\ratio], p[\a] + ((k.secs2beats(secs) - p[\b]) * p[\ratio]), secs);
};
patNotes = { |p, server|
	var own = { |k| currentEnvironment.includesKey(k) }, tempo = thisThread.clock.tempo, strum = ~strum ? 0, notes = ~midinote.value.asArray;
	var vel = case { own.(\velocity) } { ~velocity.value } { own.(\amp) or: { own.(\db) } } { ~amp.value.asArray.collect { |x| if(x > 0) { 127 * (x.min(1) ** 0.15) } { 0 } } } { 100 };
	var secs = ~sustain.value / tempo;
	[notes, vel, ~track ? 0, secs, ~inst ? -1].flop.do { |x, i|
		if(x[0].isKindOf(SimpleNumber) and: { x[1] > 0 }) {
			~schedBundleArray.value(~lag, ~timingOffset + (strum * i), server, [["/twinlane/note", x[0].round.asInteger, x[1].round.asInteger.clip(1, 127), x[2].asInteger, p[\id], x[3].asFloat.max(0.002), x[4].asInteger]], ~latency);
		};
	};
};
plainNote = Event.eventTypes[\note];
Event.addEventType(\note, { |server|
	var p = patOf[thisThread.clock];
	if(p.notNil and: { (~instrument ? \default) == \default }) { patNotes.(p, server) } { plainNote.value(server) };
});
patMake = { |id|
	var p = IdentityDictionary.new, clock = TempoClock(2).permanent_(true);
	p[\id] = id; p[\clock] = clock; p[\src] = master; p[\ratio] = 1; p[\a] = 0; p[\b] = 0; p[\to] = 0; p[\every] = 0; p[\on] = false; p[\token] = 0; p[\extra] = List.new; p[\env] = Environment.new;
	patOf[clock] = p; pats[id] = p; p
};
patPlay = { |p, what, beat, soon|                               // a pattern or an event, on that beat of its clock
	var player, proto = Event.default.copy.put(\out, busOf.(p[\to])).put(\group, chans[p[\to]][\src]);
	if(what.isKindOf(Event)) { p[\clock].schedAbs(beat, { what.copy.putAll((out: busOf.(p[\to]), group: chans[p[\to]][\src])).putAll(if(soon.notNil) { (latency: soon) } { () }).play; nil }); nil } {
		soon !? { proto.put(\latency, soon) }; player = EventStreamPlayer(what.asStream, proto); p[\clock].schedAbs(beat, { if(p[\on]) { player.play(p[\clock], false, 0) }; nil }); player
	};
};
patStop = { |p|
	p[\token] = p[\token] + 1; p[\player] !? { p[\player].stop }; p[\player] = nil; p[\extra].do { |x| x.stop }; p[\extra].clear; p[\clock].clear;
};
patLoop = { |p|                                           // its own bangs, every so many beats
	var token = p[\token], every = p[\every], first;
	p[\loop] = (p[\loop] ? 0) + 1; first = p[\loop];
	if(every > 0) { p[\clock].schedAbs(p[\clock].beats.roundUp(every).max(0), { if(p[\on] and: { p[\token] == token } and: { p[\loop] == first }) { patBang.(p, 0, true); every } { nil } }) };
};
patBang = { |p, quant = 0, onClock = false|
	var clock = p[\clock], beat = if(quant > 0) { clock.beats.roundUp(quant) } { clock.beats }, token = p[\token], go, soon = if(quant <= 0 and: { onClock.not }) { 0.015 };       // a hand on the button does not want to wait
	go = {
		var made, func = p[\env][\bang];
		if(p[\on] and: { p[\token] == token }) {
			tell.("patbang", p[\id], 0);
			if(func.isKindOf(Function)) {
				p[\count] = (p[\count] ? -1) + 1;
				try { p[\env].use { made = func.value(p[\count]) } } { |e| e.reportError };
				if(made.isKindOf(Pattern) or: { made.isKindOf(Event) }) { patPlay.(p, made, clock.beats, soon) !? { |x| p[\extra].select(_.isPlaying.not).do { |y| p[\extra].remove(y) }; p[\extra].add(x) } };
			} { p[\player] !? { p[\player].stop }; p[\player] = nil; p[\made] !? { p[\player] = patPlay.(p, p[\made], clock.beats, soon) } };
		};
		nil
	};
	if(onClock) { go.value } { clock.schedAbs(beat, go) };
};
patStart = { |p, at, bangToo = false|                     // at: a beat of the clock it follows
	patStop.(p); p[\a] = 0; p[\b] = at; p[\count] = nil; patTime.(p, thisThread.seconds);
	tell.("pattern", p[\id], 1);
	p[\made] !? { if((p[\every] > 0 or: { bangToo }).not or: { p[\env][\bang].isKindOf(Function) }) { p[\player] = patPlay.(p, p[\made], 0) } };
	p[\clock].schedAbs(0, { if(p[\on]) { tell.("pattern", p[\id], 2); if(bangToo and: { p[\every] <= 0 }) { patBang.(p, 0, true) } }; nil });
	patLoop.(p);
};

// A channel's effects work on its sound one after another, as their blocks stand.
sortFx = { |c| var ch = chans[c]; ch[\fxOrder].do { |row| ch[\fx][row] !? { |x| x.moveToTail(ch[\fxGroup]) } } };

applyFx = { |c, row, code|
	var ch = chans[c], res, err, name, old;
	#res, err = evalCode.(c, code);
	if(err.isNil and: { res.isKindOf(Function).not }) { err = "FX must be a function: { |in| ... }" };
	if(err.isNil) {
		name = ("tl_fx" ++ (defCount = defCount + 1)).asSymbol;
		try {
			// Twinlane adds the untouched sound itself, so this sends the difference.
			SynthDef(name, { |bus, dryBus|
				var made = In.ar(bus, 2), dry = In.ar(dryBus, 2), wet, env;
				wet = ch[\env].use { SynthDef.wrap(res, prependArgs: [made + dry]) }.asArray.flat;
				wet = wet.collect { |x| if(x.rate == \audio) { x } { K2A.ar(x) } };
				if(wet.size < 2) { wet = wet[0] ! 2 };
				env = EnvGen.kr(Env.asr(0.05, 1, 0.05), \tlgate.kr(1), doneAction: 2);
				ReplaceOut.ar(bus, made + ((Sanitize.ar(wet.keep(2)) - dry - made) * env));
			}).add;
		} { |e| err = e.errorString };
	};
	if(err.notNil) { tell.("error", c, row, err) } {
		fork {
			s.sync; old = ch[\fx][row];
			old !? { old.set(\tlgate, 0) };
			ch[\fx][row] = Synth.tail(ch[\fxGroup], name, [\bus, busOf.(c), \dryBus, dryOf.(c)]); sortFx.(c);
			tell.("playing", c, row);
		};
	};
};

// This clock reads `beat` at `secs`, and runs on from there.
setClock = { |clock, tempo, beat, secs|
	clock.setTempoAtSec(tempo, secs);
	clock.beats = beat + ((thisThread.seconds - secs) * tempo);
};

// ---------- messages from Twinlane ----------
receive = { |path, func|
	OSCdef(path, { |msg, time, addr| if(msg[1] == key) { func.(msg.drop(2), time) } }, path).permanent = true;
};

make = {
	chans = channels.collect { |c|
		var ch = IdentityDictionary.new;
		ch[\clock] = TempoClock(2).permanent_(true);
		ch[\token] = 0; ch[\gen] = 0; ch[\cues] = IdentityDictionary.new;
		ch[\env] = Environment.new; ch[\env].put(\send, sendNet).put(\get, getNet).put(\fire, fireSig).put(\on, onSig).put(\toGrid, toGrid); topEnvironment.put(\send, sendNet).put(\get, getNet).put(\fire, fireSig).put(\on, onSig).put(\toGrid, toGrid);
		ch[\env].use {
			~track = c; ~bus = Bus(\audio, busOf.(c), 2, s); ~clock = ch[\clock]; ~song = shared;
			~buf = { |name| pool[name.asSymbol] !? { pool[name.asSymbol][\buf] } };
		};
		ch
	};
	chans.do { |ch| ch[\env].use { ~master = chans[master][\clock] } };
	TempoClock.default = chans[master][\clock];
	\TwinlaneRoute.asClass !? { |r| r.server = s; r.groups = IdentityDictionary.new };
	makeGroups.value;

	// The song's clocks. `time` is exactly when this beat is heard; code works s.latency ahead of that.
	receive.('/tl/clock', { |m, time|
		var now = m[0], was = running, at = time - s.latency;
		quantBars = m[2];
		m.drop(3).clump(4).do { |q|
			chans[q[0].asInteger] !? { |ch| if(q[2] > 0) { setClock.(ch[\clock], q[2], q[1], at) } };
		};
		pats.do { |p| p !? { if(chans[p[\src]].isNil) { p[\src] = master }; patTime.(p, at) } };
		if(now != epoch) {
			epoch = now; running = m[1] > 0;
			pats.do { |p| p !? {
				var q = m.drop(3).clump(4).detect { |x| x[0].asInteger == p[\src] };
				if(p[\on]) { if(running) { if(q.notNil and: { was.not or: { q[3] > (q[1] + 0.000001) } }) { patStart.(p, q[3]) } } { if(was) { patStop.(p); tell.("pattern", p[\id], 3) } } };
			} };
			chans.do { |ch, c| if(was or: { running }) { stop.(c) } };
			if(running.not) {                       // Stop means silence, not "after this note"
				chans.do { |ch| ch[\src].set(\gate, 0, \tlgate, 0, \ccgate, 0) };
				SystemClock.sched(0.12, { if(epoch == now) { chans.do { |ch| ch[\src].freeAll } }; nil });
			};
			if(running) {
				m.drop(3).clump(4).do { |q|
					var ch = chans[q[0].asInteger];
					if(ch[\want].notNil and: { ch[\made].notNil }) { start.(q[0].asInteger, ch[\want], ch[\made], q[3]) };
				};
			};
		};
	});
	receive.('/tl/run', { |m|
		var c = m[0], row = m[1], code = File.readAllString(m[3].asString);
		AppClock.sched(0, { if(row >= fxRow) { applyFx.(c, row, code) } { launch.(c, row, code, m[2] > 0) }; nil });
	});
	receive.('/tl/ready', { |m|                         // a clip that steps in the song start: read once, ahead of time
		var c = m[0], row = m[1], code = File.readAllString(m[2].asString);
		AppClock.sched(0, { var made = prepare.(c, code); if(made[3]) { stop.(c) }; if(made[2].notNil) { tell.("error", c, row, made[2]) } { chans[c][\cues][row] = made; tell.("cueready", c, row) }; nil });
	});
	12.do { |id| patMake.(id) };
	receive.('/tl/patset', { |m|
		var p = pats[m[0]], secs = thisThread.seconds, src = m[2].asInteger, now = p[\clock].beats, every = p[\every];
		p[\to] = m[1].asInteger; p[\every] = m[4];
		if(src != p[\src] or: { m[3] != p[\ratio] }) { p[\src] = src; p[\ratio] = m[3]; p[\a] = now; p[\b] = chans[src][\clock].secs2beats(secs); patTime.(p, secs) };   // it goes on from where it is
		if(every != p[\every] and: { p[\on] }) { patLoop.(p) };
	});
	receive.('/tl/patrun', { |m|
		var p = pats[m[0]], code = File.readAllString(m[1].asString), atOnce = m[2] == 1, waits = m[2] == 2, bangToo = m[3] > 0;
		AppClock.sched(0, {
			var env = Environment.new, was = TempoClock.default, bare = unplayed.(code), func, res, err, k = chans[p[\src]][\clock], beat;
			env.put(\send, sendNet).put(\get, getNet).put(\fire, fireSig).put(\on, onSig).put(\toGrid, toGrid).put(\clock, p[\clock]).put(\song, shared).put(\master, chans[master][\clock]);
			env.put(\note, { |note = 60, vel = 100, beats = 0.25, track = 0| (midinote: note, velocity: vel, sustain: beats, track: track).play });
			func = (bare ? code).compile;
			if(func.isNil) { err = "Syntax error. The lines above say where" } {
				TempoClock.default = p[\clock];
				try { env.use { res = func.value } } { |e| err = e.errorString; e.reportError };
				TempoClock.default = was;
				if(res.isKindOf(Event)) { res = Pn(Pfunc { res.copy }, 1) };
				if(err.isNil and: { res.isKindOf(Pattern).not } and: { env[\bang].isKindOf(Function).not }) { err = "This has to end in a pattern, such as Pbind(...), or set ~bang = { ... }. It gave: " ++ res.class };
			};
			if(err.notNil) { tell.("pattern", p[\id], 4, err) } {          // a mistake never stops what plays
				p[\env] = env; p[\made] = if(res.isKindOf(Pattern)) { Penvir(env, res) }; p[\on] = true;
				beat = k.beats + 0.02; if(running and: { quantBars > 0 } and: { atOnce.not }) { beat = beat.roundUp(quantBars * beatsPerBar) };
				if(waits and: { running.not }) { patStop.(p); tell.("pattern", p[\id], 3) } { patStart.(p, beat, bangToo) };
			};
			nil
		});
	});
	receive.('/tl/patstop', { |m| var p = pats[m[0]]; p[\on] = false; patStop.(p); tell.("pattern", p[\id], 0) });
	receive.('/tl/patbang', { |m| patBang.(pats[m[0]], m[1]) });
	receive.('/tl/order', { |m| chans[m[0]][\fxOrder] = m.drop(1).asArray; sortFx.(m[0]) });
	receive.('/tl/route', { |m| route.(m[0], m[1]) });
	receive.('/tl/cue', { |m| cue.(m[0], m[1], m[2], m[3]) });
	receive.('/tl/stop', { |m|
		var ch = chans[m[0]];
		ch[\gen] = ch[\gen] + 1;
		if(m[1] >= fxRow) { ch[\fx][m[1]] !? { |x| x.set(\tlgate, 0) }; ch[\fx][m[1]] = nil } { stop.(m[0]); ch[\want] = nil; ch[\made] = nil };
		tell.("stopped", m[0], m[1]);
	});
	receive.('/tl/eval', { |m|                          // the big terminal: a line, a selection or a ( block )
		var code = File.readAllString(m[0].asString);
		AppClock.sched(0, { evalIn.(m[1] ? master, code); nil });
	});
	receive.('/tl/pad', { |m|                           // a drum pad's own code: { |freq, amp| ... } or a SynthDef, made ready so that a hit is instant
		var slot = m[0], pad = m[1], name = ("tl_pad_" ++ slot ++ "_" ++ pad).asSymbol, func, made, err;
		func = File.readAllString(m[2].asString).compile;
		if(func.isNil) { err = "Syntax error. The log says where" } {
			try { made = func.value;
				if(made.isKindOf(Symbol)) {      // \mykick: a SynthDef made elsewhere, in the pool or a terminal
					var desc = SynthDescLib.global.at(made); if(desc.isNil or: { desc.def.isNil }) { Error("There is no SynthDef called " ++ made ++ " yet").throw };
					made = desc.def.copy;   // it is given the pad's own name below, so the original stays as it is
				};
				made = case
				{ made.isKindOf(SynthDef) } { made.name = name.asString; made }
				{ made.isKindOf(Function) } {
					SynthDef(name, { |out = 0, tlpan = 0, tlamp = 0.5|
						var sig = SynthDef.wrap(made), named = made.def.argNames ? #[];
						if(sig.isKindOf(UGen).not and: { sig.isKindOf(Collection).not }) { Error("The function should give back a sound").throw };
						sig = sig.asArray.flat; sig = if(sig.size > 1) { Balance2.ar(sig[0], sig[1], tlpan) } { Pan2.ar(sig[0], tlpan) };
						if(named.includes(\amp).not) { sig = sig * tlamp };
						DetectSilence.ar(sig.asArray.sum + Line.ar(1, 0, 0.02), 0.0003, 0.2, doneAction: 2);     // ends by itself once it is quiet
						Out.ar(out, sig);
					})
				} { Error("Give a function such as { |freq, amp| ... } or a SynthDef").throw };
				made.add;
			} { |e| err = e.errorString; e.reportError };
		};
		tell.(if(err.isNil) { "padok" } { "paderror" }, slot, pad, err ? "");
	});
	receive.('/tl/def', { |m|                           // one of the user's own SynthDefs: made known by name, and compiled into a file for the instrument list
		var id = m[0], def, err, func = File.readAllString(m[1].asString).compile;
		if(func.isNil) { err = "Syntax error" } {
			try { def = func.value; if(def.isKindOf(SynthDef).not) { Error("This is not a SynthDef").throw }; def.add; File.use(m[2].asString, "wb", { |f| f.write(def.asBytes) }) } { |e| err = e.errorString.replace("ERROR: ", ""); e.reportError };
		};
		tell.(if(err.isNil) { "def" } { "deferror" }, id, 0, err ? "");
	});
	receive.('/tl/sig', { |m| sigWhen[m[0].asInteger] !? { |all| all.copy.keysValuesDo { |env, f| env.use { var r = f.value(m[1]); if(r.isKindOf(Pattern) or: { r.isKindOf(Event) }) { r.play(~clock) } } } } });
	receive.('/tl/net', { |m| netSeen[m[0]] = m[1] });
	receive.('/tl/patch', { |m|                         // a function or a SynthDef from a patch window, compiled for Twinlane's own server
		var err, def, func = File.readAllString(m[1].asString).compile;
		if(func.isNil) { err = "Syntax error" } {
			try { def = portal.(func.value); def.name = "tl_patch"; File.use(m[2].asString, "wb", { |f| f.write(def.asBytes) }) } { |e| err = e.errorString.replace("ERROR: ", ""); e.reportError };
		};
		tell.(if(err.isNil) { "def" } { "deferror" }, m[0], 0, err ? "");
	});
	receive.('/tl/sample', { |m|                        // name, path, frames, rate, channels, start, end, slices...
		var name = m[0], old = pool[name], smp;
		smp = (path: m[1].asString, frames: m[2], sr: m[3], trim: [m[5], m[6]], slices: m.drop(7));
		smp[\buf] = if(old.notNil and: { old[\path] == smp[\path] }) { old[\buf] } {
			old !? { old[\buf].free };
			Buffer.readChannel(s, smp[\path], channels: if(m[4] == 1) { [0, 0] } { [0, 1] })
		};
		pool[name] = smp;
	});
	receive.('/tl/hush', { |m| s.bind { hush.(m[0], m[1] > 0) } });
	receive.('/tl/quit', { 0.exit });

	// Ctrl+. frees everything; put the groups back so the next clip works.
	CmdPeriod.add({
		sigWhen.clear;
		hushes.do { |h| h.do { |x| x[2].free } }; hushes = [nil, nil]; pats.do { |p| p !? { p[\on] = false; patStop.(p); tell.("pattern", p[\id], 0) } };
		chans.do { |ch, c| ch[\token] = ch[\token] + 1; ch[\gen] = ch[\gen] + 1; ch[\player] = nil; ch[\synth] = nil; ch[\fx] = IdentityDictionary.new; ch[\want] = nil; ch[\made] = nil };
		AppClock.sched(0.1, { s.bind { makeGroups.value }; nil });
		tell.("allstopped", 0, 0);
	});
	// Is a terminal playing patterns in time? Then the song starts on their next bar.
	SystemClock.sched(0.2, { var now = (([master] ++ terms.keys.asArray).any { |c| chans[c][\clock].queue.size > 1 }) and: { running.not }; if(now != busy) { busy = now; tell.("busy", 0, if(now) { 1 } { 0 }) }; 0.1 });
	tell.("ready", 0, 0, Main.version);

	// Every class and method by name, for the editors' suggestions. A little at a time, so that playing never waits for it.
	{
		var path = thisProcess.nowExecutingPath.dirname +/+ "names.txt", file, count = 0, args;
		args = { |m|
			var names = m.argNames, defs = m.prototypeFrame, last;
			if(names.isNil) { "" } {
				last = names.size - 1;
				names.asArray.collect { |n, i|
					var d = defs !? { defs[i] };
					if(i == 0) { nil } {
						if((i == last) and: { m.varArgs == true }) { "..." ++ n } {
							if(d.isNil) { n.asString } { n.asString ++ " = " ++ d.asCompileString.replace("\n", " ").replace("\t", " ").keep(40) }
						}
					}
				}.reject(_.isNil).join(", ")
			}
		};
		file = File(path, "w");
		Class.allClasses.do { |c|
			if(c.isMetaClass.not) {
				file.write("C " ++ c.name ++ "\t" ++ (c.superclass !? { c.superclass.name } ? "") ++ "\n");
				c.class.methods.do { |m| file.write("S " ++ m.name ++ "\t" ++ args.(m) ++ "\n") };
				c.methods.do { |m| file.write("M " ++ m.name ++ "\t" ++ args.(m) ++ "\n") };
				count = count + 1; if(count % 12 == 0) { 0.002.wait };
			}
		};
		file.close; tell.("names", 0, 0, path);
	}.fork(SystemClock);
};

s.doWhenBooted({
	fork {
		SynthDef(\cc_sample, { |out, buf, rate = 1, start = 0, secs = 1, amp = 0.5, pan = 0, attack = 0.001, release = 0.005, ccgate = 1|
			var sig = PlayBuf.ar(2, buf, rate * BufRateScale.kr(buf), 1, start);
			var env = EnvGen.ar(Env([0, 1, 1, 0], [attack, (secs - attack - release).max(0), release]), doneAction: 2);
			Out.ar(out, Balance2.ar(sig[0], sig[1], pan, amp) * env * EnvGen.kr(Env.asr(0, 1, 0.02), ccgate, doneAction: 2));
		}).add;
		SynthDef(\tl_keep, { |bus, to, open = 0| Out.ar(to, In.ar(bus, 2)); EnvGen.kr(Env([0, 0], [0.1]), open, doneAction: 2) }).add;
		SynthDef(\tl_hush, { |bus, kept, open = 0|
			var all = In.ar(bus, 2), pads = In.ar(kept, 2), g = EnvGen.kr(Env([1, 0, 1], [0.008, 0.008], \lin, 1), 1 - open, doneAction: 2);
			ReplaceOut.ar(bus, pads + ((all - pads) * g));
		}).add;
		SynthDef(\tl_move, { |bus, kept, to, open = 1|
			var all = In.ar(bus, 2), pads = In.ar(kept, 2);
			ReplaceOut.ar(bus, pads); Out.ar(to, (all - pads) * Lag.kr(open, 0.01));
		}).add;
		SynthDef(\cc_kick, { |out, amp = 0.5, pan = 0|
			var env = EnvGen.kr(Env.perc(0.001, 0.25), doneAction: 2);
			Out.ar(out, Pan2.ar((SinOsc.ar(XLine.kr(220, 48, 0.06)) * env * 2).tanh, pan, amp));
		}).add;
		SynthDef(\cc_snare, { |out, amp = 0.5, pan = 0|
			var env = EnvGen.kr(Env.perc(0.001, 0.15), doneAction: 2);
			var sig = HPF.ar(WhiteNoise.ar, 1200) + (SinOsc.ar(XLine.kr(330, 180, 0.04)) * 0.8);
			Out.ar(out, Pan2.ar(sig * env, pan, amp));
		}).add;
		SynthDef(\cc_hat, { |out, amp = 0.2, pan = 0|
			var env = EnvGen.kr(Env.perc(0.001, 0.05), doneAction: 2);
			Out.ar(out, Pan2.ar(HPF.ar(WhiteNoise.ar, 7000) * env, pan, amp));
		}).add;
		SynthDef(\cc_bass, { |out, freq = 55, amp = 0.3, gate = 1, pan = 0|
			var env = EnvGen.kr(Env.adsr(0.005, 0.1, 0.7, 0.05), gate, doneAction: 2);
			var sig = RLPF.ar(Saw.ar(freq) + Pulse.ar(freq * 0.5, 0.4), freq * 8, 0.4);
			Out.ar(out, Pan2.ar((sig * env).tanh, pan, amp));
		}).add;
		SynthDef(\cc_pad, { |out, freq = 220, amp = 0.1, gate = 1, pan = 0|
			var env = EnvGen.kr(Env.asr(0.4, 1, 1), gate, doneAction: 2);
			Out.ar(out, Pan2.ar(LPF.ar(Mix(Saw.ar(freq * [0.995, 1, 1.006])), 1800) * env, pan, amp));
		}).add;
		s.sync;
		make.value;
	};
}, 200);
)
