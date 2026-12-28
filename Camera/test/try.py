"""Runs the app in an emulator, and talks to it as Twinlane Video and OBS do."""
import json, re, socket, struct, subprocess, sys, time, urllib.request, urllib.error
def adb(*a, **k): return subprocess.run(["adb", *a], capture_output=True, text=True, timeout=90, **k).stdout
def ui():
    for _ in range(12):
        adb("shell", "uiautomator", "dump", "/sdcard/ui.xml"); t = adb("shell", "cat", "/sdcard/ui.xml")
        if "Ready. In Twinlane" in t or "Sending to" in t: return t
        if 'package="com.twinlane.camera"' not in t: adb("shell", "input", "keyevent", "BACK"); adb("shell", "am", "start", "-n", "com.twinlane.camera/.MainActivity")
        time.sleep(4)
    print(t[:3000]); print(adb("logcat", "-d", "-t", "200", "*:E")); sys.exit("the app did not come up")
def shot(n): open(n, "wb").write(subprocess.run(["adb", "exec-out", "screencap", "-p"], capture_output=True, timeout=60).stdout)
def right(ok, what):
    print(("ok   " if ok else "BAD  ") + what, flush=True)
    if not ok: shot("bad.png"); print(adb("logcat", "-d", "-t", "150", "*:W")); sys.exit(1)
def get(s, n):
    b = b""
    while len(b) < n:
        k = s.recv(n - len(b))
        if not k: raise EOFError
        b += k
    return b
def line(s):
    b = b""
    while not b.endswith(b"\n"): b += get(s, 1)
    return b.decode().strip()
def join(code): s = socket.create_connection(("127.0.0.1", 47801), 10); s.settimeout(20); s.sendall(f"TLCAM1 {code}\n".encode()); return s, line(s)
def part(s): h = get(s, 20); n, turn = struct.unpack(">II", h[4:12]); return h[:4], turn, get(s, n)
def size(j):
    i = 2
    while j[i] == 0xFF:
        if j[i + 1] in (0xC0, 0xC2): return struct.unpack(">HH", j[i + 5:i + 9])[::-1]
        i += 2 + struct.unpack(">H", j[i + 2:i + 4])[0]
def last_words(kind, e, tb):
    import traceback; traceback.print_exception(kind, e, tb); shot("bad.png"); print("APP PROCESS:", adb("shell", "pidof", "com.twinlane.camera")); print(adb("logcat", "-b", "crash", "-d")[-5000:]); t = adb("logcat", "-b", "main,system,events", "-d")
    print("\n".join([l for l in t.splitlines() if re.search(r"twinlane|lowmemory|lmkd|am_kill|am_proc_died|am_crash|CameraX|TwinCam", l, re.I)][-70:]))
sys.excepthook = last_words
adb("shell", "settings", "put", "global", "hide_error_dialogs", "1"); time.sleep(20); adb("install", "-r", sys.argv[1]); adb("shell", "pm", "grant", "com.twinlane.camera", "android.permission.CAMERA"); adb("shell", "pm", "grant", "com.twinlane.camera", "android.permission.RECORD_AUDIO"); adb("shell", "am", "start", "-W", "-n", "com.twinlane.camera/.MainActivity"); adb("forward", "tcp:47801", "tcp:47801"); print(adb("emu", "redir", "add", "udp:47800:47800"))
t = ui(); code = re.search(r'text="(\d{3} \d{3})"', t).group(1).replace(" ", ""); right(len(code) == 6, "the code is on the screen"); time.sleep(4); shot("app.png")
u = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); u.settimeout(3); who = None
for _ in range(4):
    u.sendto(b"TWINLANE-CAMERA?1", ("127.0.0.1", 47800))
    try: who = json.loads(u.recv(1000)); break
    except socket.timeout: pass
print(who); right(bool(who) and who["app"] == "twinlane-camera" and who["port"] == 47801, "it answers who is there")
right(join("000000" if code != "000000" else "111111")[1] == "NO code", "a wrong code is refused")
s, a = join(code); print(a); right(a.startswith("OK "), "the right code is taken"); st = json.loads(a[3:]); right(st["lenses"][st["lens"]] == "Back", "it starts with the back camera")
k, turn, j = part(s)
while k != b"TLJF": k, turn, j = part(s)
print(size(j), "turn", turn, len(j), "bytes"); right(min(size(j)) >= 480, "pictures come"); open("frame.jpg", "wb").write(j); t0 = time.time(); n = 0
while time.time() - t0 < 4: n += part(s)[0] == b"TLJF"
print(n / 4, "pictures a second in the emulator"); right(n >= 4, "and go on coming"); shot("sending.png")
def state(f, secs=15):
    t0 = time.time()
    while time.time() - t0 < secs:
        k, _, b = part(s)
        if k == b"TLJS" and f(json.loads(b)): return True
    return False
s.sendall(b"HEIGHT 1080\n"); right(state(lambda v: v["height"] == 1080), "it changes the size"); time.sleep(1); s.sendall(b"ZOOM 2\nRUBBISH\nLENS 99\n"); print("zoom", state(lambda v: v["zoom"] > 1.5, 6))
if len(st["lenses"]) > 1: front = st["lenses"].index("Front"); s.sendall(f"LENS {front}\n".encode()); right(state(lambda v: v["lens"] == front), "it changes the camera"); k = b""; t0 = time.time(); 
while time.time() - t0 < 10 and part(s)[0] != b"TLJF": pass
def web(p):
    try: r = urllib.request.urlopen("http://127.0.0.1:47801" + p, timeout=10); return r.status, r.read(60000)
    except urllib.error.HTTPError as e: return e.code, b""
right(web(f"/obs?code={code}")[0] == 200, "the page for OBS opens"); right(web("/obs?code=1")[0] == 403, "but not without the code"); x = web(f"/video?code={code}")[1]; right(x.count(b"--twinlane") >= 1 and b"\xff\xd8" in x, "and has pictures"); s.close()
s, a = join(code + " sound"); right(json.loads(a[3:])["mic"] is True, "the microphone is on"); t0 = time.time(); got = 0; rate = 0
while time.time() - t0 < 6:
    k, turn, b = part(s)
    if k == b"TLJA": got += len(b); rate = turn
print(got / 6 / 2, "numbers of sound a second"); right(rate == 48000 and 40000 < got / 6 / 2 < 56000, "its sound comes at the right speed")
s.sendall(b"MIC 0\n"); right(state(lambda v: v["mic"] is False), "it can be switched off from the computer"); time.sleep(1); t0 = time.time(); got = 0; seen = 0
while time.time() - t0 < 3: k = part(s)[0]; seen += 1; got += k == b"TLJA"
right(got < 60 and seen > 10, f"and then it is silent ({got} pieces left on the way)"); s.sendall(b"MIC 1\n"); right(state(lambda v: v["mic"] is True), "and on again"); s.close()
r = urllib.request.urlopen(f"http://127.0.0.1:47801/sound?code={code}", timeout=10); right(len(r.read(96000)) == 96000, "OBS gets the sound"); r.close(); right(web("/sound?code=1")[0] == 403, "but not without the code")
s, _ = join(code); pictures = 0
for i in range(24): # one connection has to live through all of it
    s.sendall([b"HEIGHT 720\n", b"LENS 0\n", b"HEIGHT 1080\n", b"LENS 1\n"][i % 4]); t0 = time.time()
    while time.time() - t0 < 2.5: pictures += part(s)[0] == b"TLJF"
right(pictures > 60, f"24 changes on one connection, {pictures} pictures")
for v in ("0", "null", "0"): # the screen is taken down and built again, as after a change of theme
    adb("shell", "wm", "density", "360" if v == "0" else "reset"); adb("shell", "cmd", "overlay", "enable" if v == "0" else "disable", "com.android.internal.systemui.navbar.threebutton"); time.sleep(3)
print(len(re.findall("handleRelaunchActivity", adb("logcat", "-b", "events", "-d"))) // 2, "times built again"); t0 = time.time(); pictures = 0
while time.time() - t0 < 12: pictures += part(s)[0] == b"TLJF"
adb("shell", "wm", "density", "reset"); right(pictures > 20, f"the connection lives through that, {pictures} pictures"); s.close()
s, _ = join(code); s.sendall(f"HEIGHT 720\nLENS {st['lens']}\n".encode()); s.close(); time.sleep(2); subprocess.run(["timeout", "40", "google-chrome", "--headless=new", "--no-sandbox", "--disable-gpu", "--window-size=640,360", "--timeout=6000", "--screenshot=obs.png", f"http://127.0.0.1:47801/obs?code={code}"], capture_output=True)
adb("shell", "input", "keyevent", "HOME"); gone = False
for _ in range(15):
    time.sleep(1)
    try: join(code)[0].close()
    except Exception: gone = True; break
right(gone, "it stops when the app is left"); adb("shell", "am", "start", "-W", "-n", "com.twinlane.camera/.MainActivity"); time.sleep(4); s, a = join(code); right(a.startswith("OK "), "and starts again"); k = part(s)[0]
while k != b"TLJF": k = part(s)[0]
for _ in range(5): last = join("123")[1]
right(last == "NO wait", "five wrong codes make it wait"); print("All right")
