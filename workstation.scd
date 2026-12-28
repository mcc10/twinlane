/*
SYNTHESIZER WORKSTATION - plain SuperCollider, nothing to install (JITLib comes with it).

RUN:  click inside the big ( ) block and press Ctrl+Enter (Cmd+Enter on Mac).
      In Twinlane: Windows > SuperCollider terminal > Open, then Run all.

USE:  pick an instrument on the left. It swaps while the music plays.
      Move the sliders; the number box takes an exact value.
      PRESETS   type a name and press Save. Click a preset to bring it back.
                "Save to file" keeps them for next time, in the folder shown in the post window.
      MORPH     choose presets A and B and drag the slider between them.
                "Auto" travels from A to B over the number of beats you set.
      MODULATE  a slow wave moves one setting for you.
      STEPS     click the grid to place notes, click again to remove. Drag to draw.
                The bottom row sets how hard each step hits.

ADD AN INSTRUMENT:  copy one of the add.(...) blocks below. Every setting you name gets a slider.
IN TWINLANE:  it plays through the master channel, and the BPM follows the song.
CODE:  ~wsPlay.()  ~wsStop.()  ~wsUse.(\bell)  ~wsSet.(\cutoff, 800)  ~wsRecall.("dark")  ~wsMorph.(0.5)
*/

(
var insts = IdentityDictionary.new, order = List.new, values = IdentityDictionary.new, presets = IdentityDictionary.new;
var cur, steps = 16, rows = 15, notes, hits, scale = \minor, root = 48, div = 4, gateLen = 0.6, playing = false, now = -1;
var morphA, morphB, morphAt = 0, morphTask, morphBeats = 16, modOn = false, modParam, modRate = 0.25, modDepth = 0.3, modTask, modVal = 0;
var group, win, instList, paramArea, presetList, presetName, aMenu, bMenu, morphSlider, gridView, modMenu, status, playButton, rowsGui = IdentityDictionary.new;
var add, use, setParam, value, savePreset, recall, morph, buildParams, fillPresets, play, stop, path, saveFile, loadFile, say, midiNote, tick, draw, quit;
var bg = Color.grey(0.13), panel = Color.grey(0.2), fg = Color.grey(0.92), hot = Color.new255(255, 170, 60), going = Color.new255(90, 200, 120);

~wsQuit.value;
path = Platform.userAppSupportDir +/+ "workstation-presets.txt";
notes = Array.fill(steps, { |i| [0, nil, nil, 7, nil, nil, 4, nil, 0, nil, 9, nil, 7, nil, 4, nil][i] });   // scale degree, or nil
hits = Array.fill(steps, { |i| if(i % 4 == 0) { 1.0 } { 0.7 } });
say = { |msg| msg.postln; { status !? { if(win.isClosed.not) { status.string = msg } } }.defer };

// An instrument: its name, its settings as [name, lowest, highest, warp, start value, unit], and its sound.
add = { |name, params, func|
	insts[name] = params.collect { |p| (name: p[0], spec: ControlSpec(p[1], p[2], p[3], 0, p[4]), unit: p[5] ? "") };
	if(order.includes(name).not) { order.add(name) };
	values[name] = values[name] ?? { insts[name].collectAs({ |p| p[\name] -> p[\spec].default }, IdentityDictionary) };
	presets[name] = presets[name] ?? { List.new };
	SynthDef(("ws_" ++ name).asSymbol, func).add;
};

s.waitForBoot {
	// ============================ THE INSTRUMENTS ============================
	// freq, amp, gate, pan and out are always there; the rest are yours.
	add.(\bass, [[\cutoff, 60, 8000, \exp, 700, "Hz"], [\reso, 0, 1, \lin, 0.35], [\envAmt, 0, 6, \lin, 2.5, "oct"], [\decay, 0.02, 2, \exp, 0.25, "s"], [\sub, 0, 1, \lin, 0.6], [\drive, 1, 20, \exp, 2, "x"]], {
		|out, freq = 110, amp = 0.3, gate = 1, pan = 0, cutoff = 700, reso = 0.35, envAmt = 2.5, decay = 0.25, sub = 0.6, drive = 2|
		var env = EnvGen.kr(Env.adsr(0.003, 0.1, 0.8, 0.06), gate, doneAction: 2), f = EnvGen.kr(Env.perc(0.001, decay));
		var sig = Saw.ar(freq * [0.997, 1.003]).sum * 0.5 + (SinOsc.ar(freq * 0.5) * sub);
		sig = RLPF.ar(sig, (cutoff.lag(0.05) * (2 ** (f * envAmt))).clip(30, 18000), reso.linexp(0, 1, 1, 0.07));
		Out.ar(out, Pan2.ar((sig * drive).tanh * drive.pow(-0.4) * env, pan, amp));
	});
	add.(\lead, [[\cutoff, 100, 14000, \exp, 3000, "Hz"], [\reso, 0, 1, \lin, 0.2], [\detune, 0, 40, \lin, 9, "cents"], [\width, 0.05, 0.5, \lin, 0.3], [\vibrato, 0, 1, \lin, 0.2, "st"], [\attack, 0.001, 1, \exp, 0.01, "s"], [\release, 0.01, 3, \exp, 0.2, "s"]], {
		|out, freq = 440, amp = 0.2, gate = 1, pan = 0, cutoff = 3000, reso = 0.2, detune = 9, width = 0.3, vibrato = 0.2, attack = 0.01, release = 0.2|
		var env = EnvGen.kr(Env.adsr(attack, 0.1, 0.8, release), gate, doneAction: 2);
		var f = freq * (SinOsc.kr(5.5) * vibrato * Line.kr(0, 1, 0.4)).midiratio;
		var sig = Pulse.ar(f * [(detune / -100).midiratio, (detune / 100).midiratio], width) + Saw.ar(f ! 2);
		Out.ar(out, Balance2.ar(*(RLPF.ar(sig * 0.4, cutoff.lag(0.05).clip(40, 18000), reso.linexp(0, 1, 1, 0.08)) * env ++ [pan, amp])));
	});
	add.(\pad, [[\cutoff, 100, 10000, \exp, 1500, "Hz"], [\spread, 0, 40, \lin, 14, "cents"], [\motion, 0, 1, \lin, 0.4], [\speed, 0.02, 5, \exp, 0.2, "Hz"], [\air, 0, 1, \lin, 0.1], [\attack, 0.01, 6, \exp, 0.6, "s"], [\release, 0.05, 8, \exp, 2, "s"]], {
		|out, freq = 220, amp = 0.15, gate = 1, pan = 0, cutoff = 1500, spread = 14, motion = 0.4, speed = 0.2, air = 0.1, attack = 0.6, release = 2|
		var env = EnvGen.kr(Env.asr(attack, 1, release), gate, doneAction: 2);
		var sig = Splay.ar(Array.fill(7, { |i| Saw.ar(freq * (i - 3 / 3 * spread / 100).midiratio, Rand(0.6, 1)) })) * 0.5 + (PinkNoise.ar(air) ! 2 * 0.4);
		sig = LPF.ar(sig, (cutoff.lag(0.1) * (2 ** (LFNoise2.kr(speed ! 2) * motion * 2))).clip(40, 18000));
		Out.ar(out, Balance2.ar(sig[0], sig[1], pan, amp) * env);
	});
	add.(\pluck, [[\decay, 0.1, 12, \exp, 3, "s"], [\damp, 0, 0.98, \lin, 0.4], [\bright, 200, 15000, \exp, 6000, "Hz"], [\body, 0, 1, \lin, 0.3], [\stereo, 0, 1, \lin, 0.4]], {
		|out, freq = 220, amp = 0.3, gate = 1, pan = 0, decay = 3, damp = 0.4, bright = 6000, body = 0.3, stereo = 0.4|
		var hit = LPF.ar(WhiteNoise.ar ! 2, bright) * EnvGen.ar(Env.perc(0.001, 0.02));
		var sig = Pluck.ar(hit, 1, 0.05, (freq * [1, 1 + (stereo * 0.004)]).reciprocal, decay, damp);
		sig = sig + (BPF.ar(sig, [180, 420], 0.5).sum * body);
		sig = sig * EnvGen.kr(Env.asr(0.001, 1, 0.3), gate);
		DetectSilence.ar(sig.sum, 0.0005, 0.3, doneAction: 2);
		Out.ar(out, Balance2.ar(sig[0], sig[1], pan, amp * 1.5));
	});
	add.(\bell, [[\ratio, 0.5, 9, \lin, 3.5, "x"], [\index, 0, 12, \lin, 4], [\bite, 0.02, 3, \exp, 0.6, "s"], [\decay, 0.1, 10, \exp, 3, "s"], [\shimmer, 0, 1, \lin, 0.3]], {
		|out, freq = 440, amp = 0.2, gate = 1, pan = 0, ratio = 3.5, index = 4, bite = 0.6, decay = 3, shimmer = 0.3|
		var env = EnvGen.kr(Env.perc(0.001, decay), doneAction: 2), i = EnvGen.kr(Env.perc(0.001, bite)) * index;
		var sig = SinOsc.ar(freq * [1, 1.002], SinOsc.ar(freq * ratio) * i) + (SinOsc.ar(freq * [2.76, 5.4]) * shimmer * 0.3 * EnvGen.kr(Env.perc(0.001, decay * 0.4)));
		Out.ar(out, Balance2.ar(sig[0], sig[1], pan, amp) * env * 0.7);
	});
	add.(\organ, [[\sixteen, 0, 1, \lin, 0.7], [\eight, 0, 1, \lin, 1], [\four, 0, 1, \lin, 0.5], [\two, 0, 1, \lin, 0.2], [\click, 0, 1, \lin, 0.2], [\rotor, 0.2, 9, \exp, 1.2, "Hz"], [\depth, 0, 1, \lin, 0.4]], {
		|out, freq = 220, amp = 0.2, gate = 1, pan = 0, sixteen = 0.7, eight = 1, four = 0.5, two = 0.2, click = 0.2, rotor = 1.2, depth = 0.4|
		var env = EnvGen.kr(Env.asr(0.005, 1, 0.05), gate, doneAction: 2), lfo = SinOsc.kr(rotor.lag(1), [0, pi / 2]);
		var sig = (SinOsc.ar(freq * [0.5, 1, 2, 4] * (lfo[0] * depth * 0.1).midiratio) * [sixteen, eight, four, two]).sum * 0.35;
		sig = (sig + (HPF.ar(WhiteNoise.ar, 2000) * EnvGen.kr(Env.perc(0.001, 0.01)) * click)).tanh;
		sig = sig * (1 - (depth * 0.5 * lfo.range(0, 1)));
		Out.ar(out, Balance2.ar(sig[0], sig[1], pan, amp) * env);
	});
	add.(\drum, [[\tune, 30, 400, \exp, 55, "Hz"], [\punch, 0, 4, \lin, 2, "oct"], [\decay, 0.03, 2, \exp, 0.35, "s"], [\noise, 0, 1, \lin, 0.15], [\snap, 0.005, 0.5, \exp, 0.05, "s"], [\drive, 1, 20, \exp, 2, "x"]], {   // the note sets the pitch around "tune"
		|out, freq = 130.8, amp = 0.4, gate = 1, pan = 0, tune = 55, punch = 2, decay = 0.35, noise = 0.15, snap = 0.05, drive = 2|
		var f = tune * freq / 130.8, sig = SinOsc.ar(f * (2 ** (EnvGen.ar(Env.perc(0.001, 0.06)) * punch))) * EnvGen.ar(Env.perc(0.001, decay));
		sig = sig + (HPF.ar(WhiteNoise.ar, 1500) * EnvGen.ar(Env.perc(0.001, snap)) * noise * 2);
		sig = (sig * drive).tanh; DetectSilence.ar(sig + EnvGen.ar(Env.perc(0, 0.05)), 0.0005, 0.1, doneAction: 2);
		Out.ar(out, Pan2.ar(sig, pan, amp));
	});
	s.sync;

	// A few presets to morph between.
	[[\bass, "deep", [\cutoff, 220, \reso, 0.2, \envAmt, 1.5, \sub, 1]], [\bass, "acid", [\cutoff, 300, \reso, 0.9, \envAmt, 4.5, \decay, 0.18, \sub, 0, \drive, 5]],
	[\lead, "soft", [\cutoff, 900, \vibrato, 0.3, \attack, 0.08]], [\lead, "sharp", [\cutoff, 9000, \reso, 0.5, \detune, 22, \width, 0.1]],
	[\pad, "dark", [\cutoff, 400, \motion, 0.2, \air, 0]], [\pad, "open", [\cutoff, 6000, \motion, 0.8, \speed, 0.6, \air, 0.4]],
	[\pluck, "nylon", [\damp, 0.6, \bright, 2500, \body, 0.6]], [\pluck, "wire", [\damp, 0.05, \bright, 13000, \decay, 8]],
	[\bell, "glass", [\ratio, 3.5, \index, 2, \shimmer, 0.8]], [\bell, "gong", [\ratio, 1.41, \index, 9, \bite, 2.5, \decay, 8]],
	[\organ, "church", [\sixteen, 1, \four, 0.8, \two, 0.6, \depth, 0.1]], [\organ, "rotary", [\rotor, 6.5, \depth, 0.9, \click, 0.5]],
	[\drum, "kick", [\tune, 50, \noise, 0.05]], [\drum, "snare", [\tune, 180, \punch, 0.6, \decay, 0.12, \noise, 0.9, \snap, 0.18]]].do { |p|
		var v = values[p[0]].copy; p[2].pairsDo { |k, x| v[k] = x }; presets[p[0]].add([p[1], v]);
	};

	// ============================ PLAYING ============================
	group = Group.new(s.defaultGroup);
	cur = \bass;
	midiNote = { |degree| root + Scale.at(scale).degrees.wrapAt(degree) + (12 * (degree div: Scale.at(scale).degrees.size)) };
	value = { |key|
		var p = insts[cur].detect { |x| x[\name] == key }, v = values[cur][key];
		if(modOn and: { modParam == key }) { p[\spec].map((p[\spec].unmap(v) + (modVal * modDepth)).clip(0, 1)) } { v }
	};
	setParam = { |key, v|
		var p = insts[cur].detect { |x| x[\name] == key };
		if(p.isNil) { say.(cur ++ " has no " ++ key) } {
			values[cur][key] = p[\spec].constrain(v); group.set(key, value.(key));
			{ rowsGui[key] !? { |r| r[0].value = p[\spec].unmap(values[cur][key]); r[1].value = values[cur][key].round(0.001) } }.defer;
		};
	};
	// The pattern asks for the instrument and its settings again on every step, so changes are heard at once.
	Pdef(\ws_steps, Prout({ |ev|
		loop {
			steps.do { |i|
				var d = notes[i], e;
				now = i; { gridView !? { if(win.isClosed.not) { gridView.refresh } } }.defer(s.latency);
				ev = if(d.isNil) { Event.silent(1 / div) } {
					e = (type: \note, instrument: ("ws_" ++ cur).asSymbol, midinote: midiNote.(d), amp: hits[i].squared * 0.5, dur: 1 / div, legato: gateLen, group: group, addAction: \addToHead);
					insts[cur].do { |p| e[p[\name]] = value.(p[\name]) };
					e
				}.yield;
			};
		};
	}));
	play = { if(playing.not) { playing = true; Pdef(\ws_steps).play(TempoClock.default, quant: 1); { playButton !? { if(win.isClosed.not) { playButton.value = 1 } } }.defer } };
	stop = { playing = false; Pdef(\ws_steps).stop; group.set(\gate, 0); now = -1; { if(win.notNil and: { win.isClosed.not }) { playButton.value = 0; gridView.refresh } }.defer };
	use = { |name| if(insts[name].isNil) { say.("No instrument called " ++ name) } { cur = name; morphA = nil; morphB = nil; { buildParams.value }.defer; say.("Instrument: " ++ name) } };

	// ============================ PRESETS AND MORPHING ============================
	savePreset = { |name|
		name = name.asString; if(name.size == 0) { name = "preset " ++ (presets[cur].size + 1) };
		presets[cur].removeAllSuchThat { |p| p[0] == name }; presets[cur].add([name, values[cur].copy]);
		{ fillPresets.value }.defer; say.("Saved " ++ name);
	};
	recall = { |name| var p = presets[cur].detect { |x| x[0] == name.asString }; if(p.isNil) { say.("No preset called " ++ name) } { p[1].keysValuesDo { |k, v| setParam.(k, v) }; say.("Preset: " ++ name) } };
	morph = { |x|
		var a = presets[cur][morphA ? 0], b = presets[cur][morphB ? 1]; morphAt = x.clip(0, 1);
		if(a.isNil or: { b.isNil }) { say.("Save two presets to morph between them") } {
			insts[cur].do { |p| var k = p[\name], sp = p[\spec]; if(a[1][k].notNil and: { b[1][k].notNil }) { setParam.(k, sp.map(blend(sp.unmap(a[1][k]), sp.unmap(b[1][k]), morphAt))) } };
			{ morphSlider !? { morphSlider.value = morphAt } }.defer;
		};
	};
	saveFile = { var f = File(path, "w"); f.write(presets.collect { |l| l.collect { |p| [p[0], p[1].asKeyValuePairs] }.asArray }.asKeyValuePairs.asCompileString); f.close; say.("Presets saved in " ++ path) };
	loadFile = { var d; if(File.exists(path)) { d = try { File.readAllString(path).compile.value }; if(d.isArray) { d.pairsDo { |k, l| if(insts[k].notNil) { presets[k] = List.newFrom(l.collect { |p| [p[0], IdentityDictionary.newFrom(p[1])] }) } }; { fillPresets.value }.defer; say.("Presets loaded") } } { say.("No saved presets yet") } };

	modTask = Task({ var t = 0; loop { t = t + (0.04 * modRate); modVal = (t * 2pi).sin; if(modOn and: { modParam.notNil }) { group.set(modParam, value.(modParam)) }; 0.04.wait } }, SystemClock).play;

	// ============================ THE WINDOW ============================
	{
		var label = { |str| StaticText().string_(str).stringColor_(fg) }, button = { |str, func| Button().states_([[str, fg, panel]]).action_(func) };
		var toggle = { |a, b, on, func| Button().states_([[a, fg, panel], [b, Color.black, on]]).action_(func) }, heading = { |str| label.(str).font_(Font(Font.defaultSansFace, 13, true)).stringColor_(hot) };
		var cell, drawing, lastCell;
		win = Window("Workstation", Rect(80, 80, 1080, 700)).background_(bg);
		status = label.("Ready");
		instList = ListView().items_(order.collect(_.asString).asArray).background_(panel).stringColor_(fg).maxWidth_(130).maxHeight_(170).action_({ |v| use.(order[v.value]) });
		presetList = ListView().background_(panel).stringColor_(fg).maxWidth_(170).mouseUpAction_({ |v| presets[cur][v.value ? 0] !? { |p| recall.(p[0]) } });
		presetName = TextField().maxWidth_(170);
		aMenu = PopUpMenu().action_({ |m| morphA = m.value; morph.(morphAt) }); bMenu = PopUpMenu().action_({ |m| morphB = m.value; morph.(morphAt) });
		morphSlider = Slider().orientation_(\horizontal).action_({ |v| morph.(v.value) });
		modMenu = PopUpMenu().action_({ |m| modParam = insts[cur][m.value][\name] });
		paramArea = View().background_(bg);

		fillPresets = {
			var n = presets[cur].collect { |p| p[0].asString }.asArray; presetList.items = n; aMenu.items = n; bMenu.items = n;
			if(n.size > 1) { aMenu.value = morphA ? 0; bMenu.value = morphB ? 1 };
		};
		buildParams = {
			rowsGui.clear; paramArea.removeAll;
			paramArea.layout = VLayout(*(insts[cur].collect { |p|
				var k = p[\name], sl = Slider().orientation_(\horizontal).value_(p[\spec].unmap(values[cur][k])).action_({ |v| setParam.(k, p[\spec].map(v.value)) });
				var nb = NumberBox().value_(values[cur][k].round(0.001)).decimals_(3).maxWidth_(80).action_({ |v| setParam.(k, v.value) }); rowsGui[k] = [sl, nb];
				HLayout(label.(k.asString).minWidth_(70), [sl, stretch: 1], nb, label.(p[\unit]).minWidth_(38))
			} ++ [nil]));
			instList.value = order.indexOf(cur); modMenu.items = insts[cur].collect { |p| p[\name].asString }; modParam = insts[cur][0][\name]; fillPresets.value;
		};

		gridView = UserView().minHeight_(250).background_(Color.grey(0.08)).drawFunc_({ |v|
			var w = v.bounds.width / steps, h = v.bounds.height / (rows + 2), size = Scale.at(scale).degrees.size;
			steps.do { |i| rows.do { |r|
				var d = rows - 1 - r; Pen.fillColor = case { notes[i] == d } { if(i == now) { Color.white } { hot } } { i == now } { going.alpha_(0.35) } { d % size == 0 } { Color.grey(0.24) } { i % 4 == 0 } { Color.grey(0.18) } { Color.grey(0.14) };
				Pen.fillRect(Rect(i * w + 1, r * h + 1, w - 2, h - 2)) };
				Pen.fillColor = Color.grey(0.12); Pen.fillRect(Rect(i * w + 1, rows * h + 3, w - 2, h * 2 - 4)); Pen.fillColor = going.alpha_(if(notes[i].isNil) { 0.3 } { 0.9 }); Pen.fillRect(Rect(i * w + 1, rows + 2 * h - 1 - (hits[i] * (h * 2 - 4)), w - 2, hits[i] * (h * 2 - 4)));
			};
		});
		cell = { |x, y, first|
			var i = (x / gridView.bounds.width * steps).floor.asInteger.clip(0, steps - 1), r = (y / gridView.bounds.height * (rows + 2)), d;
			if(first) { drawing = if(r >= rows) { \hits } { \notes }; lastCell = nil };
			if(drawing == \hits) { hits[i] = ((rows + 2 - r) / 2).clip(0.05, 1) } {
				d = rows - 1 - r.floor.asInteger.clip(0, rows - 1);
				if(first and: { notes[i] == d }) { notes[i] = nil; drawing = \erase } { if(drawing == \erase) { if([i, d] != lastCell) { notes[i] = nil } } { notes[i] = d } }; lastCell = [i, d];
			};
			gridView.refresh;
		};
		gridView.mouseDownAction_({ |v, x, y| cell.(x, y, true) }).mouseMoveAction_({ |v, x, y| cell.(x, y, false) });

		win.layout = VLayout(
			HLayout(playButton = toggle.("Play", "Stop", going, { |b| if(b.value == 1) { play.value } { stop.value } }),
				label.("BPM"), NumberBox().value_(TempoClock.default.tempo * 60).maxWidth_(60).action_({ |v| TempoClock.default.tempo = v.value.clip(20, 400) / 60 }),
				label.("Steps per beat"), PopUpMenu().items_(["1", "2", "3", "4", "6", "8"]).value_(3).action_({ |m| div = [1, 2, 3, 4, 6, 8][m.value] }),
				label.("Scale"), PopUpMenu().items_(["minor", "major", "dorian", "phrygian", "harmonicMinor", "minorPentatonic", "chromatic"]).action_({ |m| scale = m.item.asSymbol; gridView.refresh }),
				label.("Root"), NumberBox().value_(root).decimals_(0).maxWidth_(50).action_({ |v| root = v.value.clip(12, 96).asInteger }),
				label.("Length"), Slider().orientation_(\horizontal).maxWidth_(110).value_(gateLen / 2).action_({ |v| gateLen = (v.value * 2).max(0.05) }),
				button.("Random", { notes = Array.fill(steps, { if(0.6.coin) { rows.rand } { nil } }); gridView.refresh }), button.("Clear", { notes = Array.newClear(steps); gridView.refresh }), nil),
			[HLayout(
				VLayout(heading.("Instrument"), instList, nil),
				[VLayout(heading.("Sound"), paramArea,
					HLayout(heading.("Modulate"), toggle.("off", "on", hot, { |b| modOn = b.value == 1 }), modMenu, label.("speed"), NumberBox().value_(modRate).decimals_(2).clipLo_(0.01).maxWidth_(55).action_({ |v| modRate = v.value }), label.("Hz   depth"), [Slider().orientation_(\horizontal).value_(modDepth).action_({ |v| modDepth = v.value }), stretch: 1])), stretch: 3],
				VLayout(heading.("Presets"), presetList, presetName, HLayout(button.("Save", { savePreset.(presetName.string) }), button.("Delete", { presets[cur].removeAt(presetList.value ? 0); fillPresets.value })), HLayout(button.("Save to file", { saveFile.value }), button.("Load", { loadFile.value })))
			), stretch: 2],
			HLayout(heading.("Morph"), label.("A"), aMenu, [morphSlider, stretch: 1], label.("B"), bMenu, label.("over"), NumberBox().value_(morphBeats).decimals_(0).clipLo_(1).maxWidth_(50).action_({ |v| morphBeats = v.value }), label.("beats"),
				button.("Auto", { morphTask !? { morphTask.stop }; morphTask = Task({ var n = (morphBeats * 8).asInteger; (n + 1).do { |i| morph.(i / n); 0.125.wait } }, TempoClock.default).play })),
			[gridView, stretch: 3],
			status
		);
		win.onClose = { quit.value };
		buildParams.value; win.front;
	}.defer;

	quit = { stop.value; modTask !? { modTask.stop }; morphTask !? { morphTask.stop }; group !? { SystemClock.sched(2, { group.free; nil }) }; { if(win.notNil and: { win.isClosed.not }) { win.onClose = nil; win.close } }.defer; ~wsQuit = nil };
	~wsPlay = play; ~wsStop = stop; ~wsUse = use; ~wsSet = setParam; ~wsSave = savePreset; ~wsRecall = recall; ~wsMorph = morph; ~wsQuit = quit;
	~wsGet = { |key| values[cur][key] }; ~wsSteps = { |list| notes = list.wrapExtend(steps) };
	~wsSaveFile = saveFile; ~wsLoadFile = loadFile;
	~wsAdd = add;
	"Workstation ready".postln;
};
)
