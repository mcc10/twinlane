# Twinlane for Blender. Blender and Twinlane start, stop and move together, and what a channel plays moves your objects.
# Install: Edit > Preferences > Add-ons > the arrow at the top right > Install from Disk, then choose this file.
# In Twinlane: Windows > Blender > Let Blender connect. In Blender: the Twinlane tab at the side of the 3D view (press N).
bl_info = {
    "name": "Twinlane",
    "author": "Twinlane",
    "version": (0, 1, 0),
    "blender": (4, 2, 0),
    "location": "3D View > Sidebar > Twinlane",
    "description": "Play together with Twinlane, and animate objects from its notes and loudness",
    "category": "Animation",
}

import json
import math
import socket
import time

import bpy
from bpy.app.handlers import persistent
from bpy.props import BoolProperty, EnumProperty, FloatProperty, IntProperty, PointerProperty, StringProperty

PORT = 49317


class Link:
    """The connection. Everything here runs in Blender's own timer, never in a thread."""

    def __init__(self):
        self.s = None
        self.got = b""
        self.state = {}
        self.at = 0.0  # when the state came
        self.names = []
        self.song = None
        self.seen = {}  # channel: how many notes it had played
        self.struck = {}  # channel: (when, how hard)
        self.error = ""
        self.mine = -1  # the frame that this add-on set last
        self.playing = False

    def open(self, port=PORT):
        self.close()
        try:
            s = socket.create_connection(("127.0.0.1", port), timeout=1.0)
            s.sendall(b'{"hello":"twinlane"}\n')
            s.setblocking(False)
            self.s = s
            self.error = ""
            return True
        except OSError:
            self.error = "Twinlane does not answer. In Twinlane: Windows > Blender > Let Blender connect"
            return False

    def close(self):
        if self.s:
            try:
                self.s.close()
            except OSError:
                pass
        self.__init__()

    def say(self, **what):
        if not self.s:
            return
        try:
            self.s.sendall((json.dumps(what) + "\n").encode())
        except OSError:
            self.lost()

    def lost(self):
        self.close()
        self.error = "Twinlane was closed"

    def read(self):
        while self.s:
            try:
                b = self.s.recv(65536)
            except (BlockingIOError, InterruptedError):
                break
            except OSError:
                self.lost()
                return
            if not b:
                self.lost()
                return
            self.got += b
        lines = self.got.split(b"\n")
        self.got = lines.pop()
        for x in lines:
            try:
                m = json.loads(x)
            except ValueError:
                continue
            if "names" in m:
                self.names = m["names"]
                self.seen = {}
            elif "song" in m:
                self.song = m["song"]
            elif "seconds" in m:
                self.state = m
                self.at = time.perf_counter()
                for c, (n, note, hard) in enumerate(m.get("hits", [])):
                    if c in self.seen and self.seen[c] != n:
                        self.struck[c] = (self.at, hard)
                    self.seen[c] = n

    def seconds(self):
        """Where Twinlane is right now."""
        t = self.state.get("seconds", 0.0)
        return t + (min(0.2, time.perf_counter() - self.at) if self.state.get("playing") else 0.0)

    def value(self, channel, what, fade):
        """What a channel gives at this moment, from 0 to 1 or so."""
        if what == "LEVEL":
            v = self.state.get("levels", [])
            return v[channel] if channel < len(v) else 0.0
        if channel not in self.struck:
            return 0.0
        at, hard = self.struck[channel]
        return hard * max(0.0, 1.0 - (time.perf_counter() - at) / max(0.01, fade)) ** 2


link = Link()


def fps(scene):
    return scene.render.fps / scene.render.fps_base


def frame_of(scene, seconds):
    return scene.frame_start + seconds * fps(scene)


def seconds_of(scene, frame):
    return max(0.0, (frame - scene.frame_start) / fps(scene))


MOVES = [
    ("SCALE", "Size", "It grows"),
    ("X", "Move X", "It moves along X"),
    ("Y", "Move Y", "It moves along Y"),
    ("Z", "Jump (move Z)", "It jumps"),
    ("TURN", "Turn", "It turns around Z"),
    ("CUSTOM", "Custom value", "It sets the custom property 'twinlane' of the object, for drivers and materials (Attribute node, type Object)"),
]
PATHS = {"SCALE": ("scale", (0, 1, 2)), "X": ("location", (0,)), "Y": ("location", (1,)), "Z": ("location", (2,)), "TURN": ("rotation_euler", (2,)), "CUSTOM": ('["twinlane"]', (-1,))}


def rest_of(ob):
    """How the object is when nothing plays. Kept once, so that it always comes back to it."""
    if "twinlane_rest" not in ob:
        ob["twinlane_rest"] = [*ob.scale, *ob.location, ob.rotation_euler[2]]
    return list(ob["twinlane_rest"])


def pose(ob, v):
    how, r, a = ob.twinlane, rest_of(ob), ob.twinlane.amount * v
    if how.move == "SCALE":
        ob.scale = [x * (1.0 + a) for x in r[0:3]]
    elif how.move in "XYZ":
        i = "XYZ".index(how.move)
        ob.location[i] = r[3 + i] + a
    elif how.move == "TURN":
        ob.rotation_euler[2] = r[6] + a
    else:
        ob["twinlane"] = float(a)
        ob.update_tag()


def let_go(ob):
    """Back to how it was."""
    if "twinlane_rest" in ob:
        pose(ob, 0.0)
        del ob["twinlane_rest"]


def curves_of(ob):
    """The object's curves, in Blender 4 and in 5, where they are inside layers."""
    ad = ob.animation_data
    if not ad or not ad.action:
        return []
    a = ad.action
    if getattr(a, "layers", None) and getattr(ad, "action_slot", None):
        return [f for y in a.layers for s in y.strips for f in (lambda b: b.fcurves if b else [])(s.channelbag(ad.action_slot))]
    return getattr(a, "fcurves", [])


def clear_keys(ob):
    """Takes away the keyframes that this add-on wrote, and no others."""
    old = ob.get("twinlane_keys")
    if old is None:
        return False
    path, axes = PATHS[ob.get("twinlane_move", "SCALE")]
    old = set(round(f, 3) for f in old)
    for c in curves_of(ob):
        if c.data_path == path:
            for k in reversed(list(c.keyframe_points)):
                if round(k.co[0], 3) in old:
                    c.keyframe_points.remove(k, fast=True)
            c.update()
    del ob["twinlane_keys"]
    return True


def write_keys(scene, ob, notes):
    """A channel's notes as keyframes: up on the note, and down again until the fade is over or the next note comes."""
    how = ob.twinlane
    clear_keys(ob)
    rest_of(ob)
    path, axes = PATHS[how.move]
    rate = fps(scene)
    hits = {}
    for at, length, note, hard in notes:
        if how.note < 0 or note == how.note:
            f = round(frame_of(scene, at), 3)
            hits[f] = max(hard, hits.get(f, 0.0))  # a chord is one hit
    if not hits:
        return 0
    fade, up = max(1.0, how.fade * rate), 1.0
    keys, order = {}, sorted(hits)
    for i, f in enumerate(order):
        before = order[i - 1] if i else None
        if before is None or f - up > before + fade:
            keys[f - up] = 0.0
        elif f - up > before:
            keys[f - up] = hits[before] * (1.0 - (f - up - before) / fade) ** 2
        keys[f] = hits[f]
        after = order[i + 1] - up if i + 1 < len(order) else math.inf
        for part in (0.25, 0.5, 1.0):
            if f + fade * part < after:
                keys[f + fade * part] = hits[f] * (1.0 - part) ** 2
    if how.move == "CUSTOM":
        ob["twinlane"] = 0.0
    for f in sorted(keys):
        pose(ob, keys[f])
        for a in axes:
            ob.keyframe_insert(path, index=a, frame=f)
    wrote = [round(f, 3) for f in sorted(keys)]
    mine = set(wrote)
    for c in curves_of(ob):
        if c.data_path == path:
            for k in c.keyframe_points:
                if round(k.co[0], 3) in mine:
                    k.interpolation = "LINEAR"
            c.update()
    ob["twinlane_keys"] = wrote
    ob["twinlane_move"] = how.move
    return len(order)


def tick():
    """Sixty times a second while it is connected."""
    if not link.s:
        return None
    link.read()
    if not link.s:
        redraw()
        return None
    scene = bpy.context.scene
    how = scene.twinlane
    playing = bool(link.state.get("playing"))
    if how.follow == "TWINLANE" and link.state:
        if playing or link.playing or how.scrub:
            f = frame_of(scene, link.seconds())
            whole = math.floor(f + 1.0e-6)
            if whole != scene.frame_current:
                link.mine = whole
                scene.frame_set(whole)
    link.playing = playing
    for ob in scene.objects:
        x = ob.twinlane
        if x.on and "twinlane_keys" not in ob:
            pose(ob, link.value(x.channel - 1, x.what, x.fade))
    redraw()
    return 1.0 / 60.0


def redraw():
    for w in bpy.context.window_manager.windows:
        for a in w.screen.areas:
            if a.type == "VIEW_3D":
                a.tag_redraw()


@persistent
def played(scene, *_):
    if link.s and scene.twinlane.follow == "BLENDER":
        link.say(do="play", seconds=seconds_of(scene, scene.frame_current))


@persistent
def stopped(scene, *_):
    if link.s and scene.twinlane.follow == "BLENDER":
        link.say(do="stop")


class TWINLANE_OT_connect(bpy.types.Operator):
    bl_idname = "twinlane.connect"
    bl_label = "Connect"
    bl_description = "Connect to Twinlane on this computer"

    def execute(self, context):
        if not link.open(context.scene.twinlane.port):
            self.report({"WARNING"}, link.error)
            return {"CANCELLED"}
        if not bpy.app.timers.is_registered(tick):
            bpy.app.timers.register(tick)
        return {"FINISHED"}


class TWINLANE_OT_disconnect(bpy.types.Operator):
    bl_idname = "twinlane.disconnect"
    bl_label = "Disconnect"
    bl_description = "End the connection. Objects go back to how they were"

    def execute(self, context):
        link.close()
        for ob in context.scene.objects:
            if ob.twinlane.on and "twinlane_keys" not in ob:
                let_go(ob)
        return {"FINISHED"}


class TWINLANE_OT_play(bpy.types.Operator):
    bl_idname = "twinlane.play"
    bl_label = "Play"
    bl_description = "Twinlane plays, from the frame you are on"

    def execute(self, context):
        link.say(do="play", seconds=seconds_of(context.scene, context.scene.frame_current))
        return {"FINISHED"}


class TWINLANE_OT_stop(bpy.types.Operator):
    bl_idname = "twinlane.stop"
    bl_label = "Stop"
    bl_description = "Twinlane stops"

    def execute(self, context):
        link.say(do="stop")
        return {"FINISHED"}


class TWINLANE_OT_length(bpy.types.Operator):
    bl_idname = "twinlane.length"
    bl_label = "Make the scene as long as the song"
    bl_description = "Sets the last frame of the scene to the end of the song"

    def execute(self, context):
        s = link.state.get("length", 0.0)
        if s <= 0:
            return {"CANCELLED"}
        context.scene.frame_end = max(context.scene.frame_start + 1, math.ceil(frame_of(context.scene, s)) - 1)
        return {"FINISHED"}


class TWINLANE_OT_keys(bpy.types.Operator):
    bl_idname = "twinlane.keys"
    bl_label = "Write keyframes"
    bl_description = "Writes the notes of the channel as keyframes on the selected objects, for the whole song. Rendering then needs no Twinlane"
    bl_options = {"REGISTER", "UNDO"}

    def execute(self, context):
        link.song = None
        link.say(do="song")
        end = time.perf_counter() + 5
        while link.s and link.song is None and time.perf_counter() < end:
            link.read()
            time.sleep(0.005)
        if link.song is None:
            self.report({"WARNING"}, link.error or "Twinlane did not send the song")
            return {"CANCELLED"}
        n = done = 0
        for ob in context.selected_objects:
            c = ob.twinlane.channel - 1
            if ob.twinlane.on and c < len(link.song["channels"]):
                n += write_keys(context.scene, ob, link.song["channels"][c]["notes"])
                done += 1
        context.scene.frame_set(context.scene.frame_current)
        self.report({"INFO"} if n else {"WARNING"}, f"{n} notes on {done} objects" if n else "No notes there. Is the channel right, and has it notes in the grid?")
        return {"FINISHED"}


class TWINLANE_OT_clear(bpy.types.Operator):
    bl_idname = "twinlane.clear"
    bl_label = "Remove them"
    bl_description = "Removes the keyframes that Twinlane wrote on the selected objects. Your own stay"
    bl_options = {"REGISTER", "UNDO"}

    def execute(self, context):
        for ob in context.selected_objects:
            if clear_keys(ob):
                let_go(ob)
        return {"FINISHED"}


def switched(self, context):
    ob = self.id_data
    if not self.on and "twinlane_keys" not in ob:
        let_go(ob)


def another(self, context):
    """Another movement: first back from the old one."""
    ob = self.id_data
    if "twinlane_rest" in ob and "twinlane_keys" not in ob:
        r = list(ob["twinlane_rest"])
        ob.scale, ob.location, ob.rotation_euler[2] = r[0:3], r[3:6], r[6]


class TwinlaneScene(bpy.types.PropertyGroup):
    follow: EnumProperty(
        name="Timeline",
        items=[
            ("TWINLANE", "Blender follows Twinlane", "Play in Twinlane, and Blender's timeline goes along"),
            ("BLENDER", "Twinlane follows Blender", "Play in Blender (the space bar), and Twinlane plays from that frame"),
            ("OFF", "Each on its own", "Only the notes and the loudness come over"),
        ],
        default="TWINLANE",
    )
    scrub: BoolProperty(name="Also when it is stopped", description="Moving through the song in Twinlane moves Blender's timeline too", default=False)
    port: IntProperty(name="Port", default=PORT, min=1024, max=65535)


class TwinlaneObject(bpy.types.PropertyGroup):
    on: BoolProperty(name="Twinlane moves it", default=False, update=switched)
    channel: IntProperty(name="Channel", description="The channel's place in Twinlane, counted from the left", default=1, min=1, max=32)
    what: EnumProperty(name="Listens to", items=[("NOTES", "Its notes", "Every note is a hit"), ("LEVEL", "How loud it is", "The channel's meter. Only live: keyframes are made from notes")], default="NOTES")
    move: EnumProperty(name="Does", items=MOVES, default="SCALE", update=another)
    amount: FloatProperty(name="How much", default=0.5, soft_min=-5, soft_max=5)
    fade: FloatProperty(name="Fades in", description="Seconds until it is back", default=0.3, min=0.01, soft_max=4, subtype="TIME_ABSOLUTE", unit="TIME_ABSOLUTE")
    note: IntProperty(name="Only note", description="For keyframes: only this note, such as 36 for a kick. -1 is every note", default=-1, min=-1, max=127)


class TWINLANE_PT_panel(bpy.types.Panel):
    bl_idname = "TWINLANE_PT_panel"
    bl_label = "Twinlane"
    bl_space_type = "VIEW_3D"
    bl_region_type = "UI"
    bl_category = "Twinlane"

    def draw(self, context):
        l, how = self.layout, context.scene.twinlane
        if not link.s:
            l.operator("twinlane.connect", icon="LINKED")
            if link.error:
                for part in link.error.split(". "):
                    l.label(text=part)
        else:
            s = link.state
            r = l.row(align=True)
            r.operator("twinlane.play", icon="PLAY", depress=bool(s.get("playing")))
            r.operator("twinlane.stop", icon="SNAP_FACE")
            r.operator("twinlane.disconnect", text="", icon="UNLINKED")
            t = link.seconds()
            l.label(text=f"{int(t // 60)}:{t % 60:04.1f}    {s.get('bpm', 0):g} BPM    beat {int(s.get('beat', 0)) + 1}")
        l.prop(how, "follow", text="")
        if how.follow == "TWINLANE":
            l.prop(how, "scrub")
        if link.s:
            l.operator("twinlane.length")
        ob = context.object
        if not ob:
            l.label(text="Select an object to let a channel move it")
            return
        b, x = l.box(), ob.twinlane
        b.prop(x, "on", text=f"Twinlane moves {ob.name}")
        if not x.on:
            return
        r = b.row(align=True)
        r.prop(x, "channel")
        if x.channel <= len(link.names):
            r.label(text=link.names[x.channel - 1])
        elif link.names:
            r.label(text="not there", icon="ERROR")
        b.prop(x, "what", text="")
        b.prop(x, "move", text="")
        b.prop(x, "amount")
        if x.what == "NOTES":
            b.prop(x, "fade")
            b.prop(x, "note")
            if link.s:
                b.operator("twinlane.keys", icon="KEY_HLT")
        if "twinlane_keys" in ob:
            b.label(text=f"{len(ob['twinlane_keys'])} keyframes written")
            b.operator("twinlane.clear")


CLASSES = (TwinlaneScene, TwinlaneObject, TWINLANE_OT_connect, TWINLANE_OT_disconnect, TWINLANE_OT_play, TWINLANE_OT_stop, TWINLANE_OT_length, TWINLANE_OT_keys, TWINLANE_OT_clear, TWINLANE_PT_panel)


def register():
    for c in CLASSES:
        bpy.utils.register_class(c)
    bpy.types.Scene.twinlane = PointerProperty(type=TwinlaneScene)
    bpy.types.Object.twinlane = PointerProperty(type=TwinlaneObject)
    bpy.app.handlers.animation_playback_pre.append(played)
    bpy.app.handlers.animation_playback_post.append(stopped)


def unregister():
    link.close()
    if bpy.app.timers.is_registered(tick):
        bpy.app.timers.unregister(tick)
    for h, f in ((bpy.app.handlers.animation_playback_pre, played), (bpy.app.handlers.animation_playback_post, stopped)):
        if f in h:
            h.remove(f)
    del bpy.types.Scene.twinlane
    del bpy.types.Object.twinlane
    for c in reversed(CLASSES):
        bpy.utils.unregister_class(c)


if __name__ == "__main__":
    register()
