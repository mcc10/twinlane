# Real Blender (pip install bpy) against Twinlane's own test program: AppTests --bridge 40
import importlib.util, sys, time, bpy
spec = importlib.util.spec_from_file_location("twinlane_blender", sys.argv[1]); m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m); m.register()
bad = 0
def check(x, what):
    global bad; bad += not x; print("  ok   " if x else "  FAIL ", what)
def run(s):
    end = time.perf_counter() + s
    while time.perf_counter() < end: m.tick(); time.sleep(1 / 60)
S = bpy.context.scene; S.render.fps = 24; S.frame_start = 1; ob = bpy.data.objects["Cube"]; bpy.context.view_layer.objects.active = ob
import socket as so
x = so.create_connection(("127.0.0.1", m.PORT)); x.sendall(b'POST / HTTP/1.1\r\nHost: a\r\n\r\n{"do":"play"}\n'); x.settimeout(2)
try: got = x.recv(10)
except OSError: got = b""
check(got == b"", "a web page is shown the door")
check(bpy.ops.twinlane.connect() == {"FINISHED"}, "connected"); run(0.4)
check(m.link.names == ["Kick", "Code"], f"channel names {m.link.names}"); check(m.link.state["bpm"] == 120 and not m.link.state["playing"], "stopped, 120 BPM"); check(abs(m.link.state["length"] - 6) < 0.01, f"the song has {m.link.state['length']} s")
bpy.ops.twinlane.length(); check(S.frame_end == 144, f"scene as long as the song: {S.frame_end}")
ob.twinlane.on = True; ob.twinlane.channel = 1; ob.twinlane.move = "SCALE"; ob.twinlane.amount = 1.0; ob.twinlane.fade = 0.2
bpy.ops.twinlane.play(); most, least, worst = 0, 9, 0
t = time.perf_counter() + 3
while time.perf_counter() < t:
    m.tick(); time.sleep(1 / 60)
    if m.link.state["playing"] and time.perf_counter() > t - 2: most, least, worst = max(most, ob.scale[0]), min(least, ob.scale[0]), max(worst, abs(S.frame_current - m.frame_of(S, m.link.seconds())))
check(m.link.state["playing"], "Play in Blender plays Twinlane"); check(S.frame_current > 40, f"the timeline goes along, frame {S.frame_current}"); check(worst < 2.1, f"at most {worst:.2f} frames from Twinlane"); check(most > 1.6 and least < 1.05, f"the kick moves the cube: {least:.2f} to {most:.2f}")
bpy.ops.twinlane.stop(); run(0.4); check(not m.link.state["playing"], "Stop in Blender stops Twinlane"); check(abs(ob.scale[0] - 1) < 0.01, "and the cube is as it was")
S.twinlane.follow = "BLENDER"; S.frame_set(49); m.played(S); run(0.5); a = m.link.seconds(); check(m.link.state["playing"] and 2.3 < a < 3.0, f"Twinlane follows Blender from frame 49, 2 s: {a:.2f}"); m.stopped(S); run(0.3); check(not m.link.state["playing"], "and stops with it")
S.twinlane.follow = "TWINLANE"; ob.select_set(True); ob.location[0] = 3; ob.keyframe_insert("location", frame=10)
check(bpy.ops.twinlane.keys() == {"FINISHED"}, "keyframes written"); keys = [k.co[:] for c in m.curves_of(ob) if c.data_path == "scale" and c.array_index == 0 for k in c.keyframe_points]
tops = [f for f, v in keys if v > 1.5]; check([round(f) for f in tops] == [1 + 12 * i for i in range(12)], f"12 kicks, on every 12th frame: {[round(f, 2) for f in tops]}")
S.frame_set(13); a = ob.scale[0]; S.frame_set(20); b = ob.scale[0]; check(a > 1.6 and abs(b - 1) < 0.02, f"frame 13 {a:.2f}, frame 20 {b:.2f}")
n = len(keys); bpy.ops.twinlane.keys(); check(len([1 for c in m.curves_of(ob) if c.data_path == "scale" and c.array_index == 0 for k in c.keyframe_points]) == n, "writing them again does not double them")
bpy.ops.twinlane.clear(); left = [(c.data_path, len(c.keyframe_points)) for c in m.curves_of(ob) if len(c.keyframe_points)]; check(all(p == "location" for p, _ in left) and len(left) == 3, f"removed, and the user's own stay: {left}")
bpy.ops.twinlane.disconnect(); check(m.link.s is None, "disconnected"); m.unregister(); print("FAILED" if bad else "Blender " + bpy.app.version_string + ": all passed"); sys.exit(bad)
