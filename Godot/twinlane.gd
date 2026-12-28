extends Node
# Twinlane for Godot 4. What each channel of Twinlane plays arrives here as signals.
# In Twinlane: Windows > Godot, ossia score and OSC > Send and take OSC.
# In Godot: put this file in your project, then Project > Project Settings > Globals > Autoload, add it with the name Twinlane.
# Then, in any script:
#     func _ready():
#         Twinlane.note.connect(func(channel, pitch, how_hard): if channel == 1: $Kick.scale = Vector3.ONE * (1 + how_hard))
#     func _process(_delta):
#         $Light.light_energy = Twinlane.level(2) * 4
#     Twinlane.fire("hit", 0.8)     # starts ChucK, Pure Data, Csound or SuperCollider code that waits for "hit"

signal note(channel: int, pitch: int, how_hard: float) ## a note or a pad; channels count from 1
signal beat(number: int) ## 1 to 4
signal bar(number: int)
signal started
signal stopped

@export var listen_port := 49318
@export var send_port := 49319

var playing := false
var seconds := 0.0 ## where the song is
var bpm := 120.0
var loudness := 0.0 ## of everything together
var levels := {} ## channel: loudness
var names := {} ## channel: its name

var _in := PacketPeerUDP.new()
var _out := PacketPeerUDP.new()

func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	if _in.bind(listen_port, "127.0.0.1") != OK:
		push_warning("Twinlane: another program already listens on port %d" % listen_port)
	_out.connect_to_host("127.0.0.1", send_port)

func level(channel: int) -> float:
	return levels.get(channel, 0.0)

func play() -> void:
	_send("/twinlane/play", [])

func stop() -> void:
	_send("/twinlane/stop", [])

func seek(to_seconds: float) -> void:
	_send("/twinlane/seek", [to_seconds])

func fire(event: String, value := 1.0) -> void:
	_send("/twinlane/fire/" + event, [value])

func _process(delta: float) -> void:
	if playing:
		seconds += delta # smooth between two messages
	while _in.get_available_packet_count() > 0:
		_read(_in.get_packet(), 0)

func _read(p: PackedByteArray, depth: int) -> void:
	if p.size() >= 16 and p.slice(0, 7).get_string_from_ascii() == "#bundle" and depth < 4:
		var i := 16
		while i + 4 <= p.size():
			var n := _int(p, i)
			i += 4
			if n <= 0 or i + n > p.size():
				return
			_read(p.slice(i, i + n), depth + 1)
			i += n
		return
	var at := [0]
	var address := _text(p, at)
	var types := _text(p, at)
	var v := []
	for t in types.substr(1):
		match t:
			"i", "f":
				if at[0] + 4 > p.size():
					return
				v.append(_int(p, at[0]) if t == "i" else _float(p, at[0]))
				at[0] += 4
			"s":
				v.append(_text(p, at))
			_:
				return
	_take(address, v)

func _take(address: String, v: Array) -> void:
	if v.is_empty():
		return
	match address:
		"/twinlane/seconds": seconds = v[0]
		"/twinlane/bpm": bpm = v[0]
		"/twinlane/level": loudness = v[0]
		"/twinlane/beat": beat.emit(int(v[0]))
		"/twinlane/bar": bar.emit(int(v[0]))
		"/twinlane/playing":
			var now: bool = int(v[0]) != 0
			if now != playing:
				playing = now
				if now:
					started.emit()
				else:
					stopped.emit()
		_:
			var part := address.split("/") # /twinlane/channel/3/note
			if part.size() == 5 and part[2] == "channel":
				var c := int(part[3])
				match part[4]:
					"note":
						if v.size() > 1:
							note.emit(c, int(v[0]), float(v[1]))
					"level": levels[c] = v[0]
					"name": names[c] = v[0]

func _int(p: PackedByteArray, i: int) -> int:
	var n := (p[i] << 24) | (p[i + 1] << 16) | (p[i + 2] << 8) | p[i + 3]
	return n - 0x100000000 if n & 0x80000000 else n

func _float(p: PackedByteArray, i: int) -> float:
	return PackedByteArray([p[i + 3], p[i + 2], p[i + 1], p[i]]).decode_float(0)

func _text(p: PackedByteArray, at: Array) -> String:
	var from: int = at[0]
	var to := from
	while to < p.size() and p[to] != 0:
		to += 1
	at[0] = from + ((to - from) / 4 + 1) * 4
	return p.slice(from, to).get_string_from_utf8()

func _send(address: String, values: Array) -> void:
	var p := _padded(address)
	p.append_array(_padded("," + "f".repeat(values.size())))
	for x in values:
		var b := PackedByteArray([0, 0, 0, 0])
		b.encode_float(0, x)
		b.reverse()
		p.append_array(b)
	_out.put_packet(p)

func _padded(text: String) -> PackedByteArray:
	var b := text.to_utf8_buffer()
	b.append(0)
	while b.size() % 4 != 0:
		b.append(0)
	return b
