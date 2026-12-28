extends Node
var notes := []; var beats := []; var bars := []; var began := 0; var ended := 0; var top := 0.0; var bad := 0
func check(ok: bool, what: String) -> void:
	bad += 0 if ok else 1
	print("  ok    " if ok else "  FAIL  ", what)
func _ready() -> void:
	Twinlane.note.connect(func(c, p, h): notes.append([c, p, h]))
	Twinlane.beat.connect(func(n): beats.append(n))
	Twinlane.bar.connect(func(n): bars.append(n))
	Twinlane.started.connect(func(): began += 1)
	Twinlane.stopped.connect(func(): ended += 1)
	await get_tree().create_timer(1.5).timeout
	check(Twinlane.names == {1: "Kick", 2: "Code"}, "names " + str(Twinlane.names))
	check(Twinlane.bpm == 120.0, "tempo")
	Twinlane.seek(0.0)
	Twinlane.play()
	var t0 := Time.get_ticks_msec()
	var fired := false
	while Time.get_ticks_msec() < t0 + 2600:
		await get_tree().process_frame
		if not fired and Twinlane.playing and fmod(Twinlane.seconds, 0.5) > 0.25 and Twinlane.seconds > 1:
			fired = true
			Twinlane.fire("hit", 1.0)
		top = max(top, Twinlane.level(1))
	var s: float = Twinlane.seconds
	Twinlane.stop()
	await get_tree().create_timer(0.4).timeout
	check(began == 1 and ended == 1, "it started and stopped once")
	check(s > 1.8 and s < 2.8, "position %.2f" % s)
	check(notes.size() >= 4 and notes.size() <= 6 and notes[0][0] == 1 and notes[0][1] == 36 and notes[0][2] > 0.5, "notes " + str(notes))
	check(beats.size() >= 4 and beats.slice(0, 4) == [1, 2, 3, 4] and bars[0] == 1, "beats " + str(beats) + " bars " + str(bars))
	check(top > 0.05, "loudness %.2f" % top)
	print("Godot: ", "FAILED" if bad else "all passed")
	get_tree().quit(bad)
