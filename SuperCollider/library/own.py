# Adds the synths of sources/Twinlane to library.zip and code.zip:  python3 own.py [gains.json]
# A knob is a line in front of its SynthDef:  // name lowest highest lin|exp unit
import glob, json, os, re, subprocess, sys, zipfile
from scsyndef import parse, quicken
LABEL = dict(twKick='Kick', twSnare='Snare', twHat='Hat', twClap='Clap', twTom='Tom', twShaker='Shaker', twGlitch='Glitch', twFmHit='FM percussion', twBrokenKick='Broken kick', twBrokenMetal='Broken metal', twClick='Click', twAcid='Acid', twBass='Bass', tw808='808', twWub='Wub', twLead='Lead', twPad='Pad', twBell='Bell', twBlip='Blip', twDrone='Drone', twDidge='Didgeridoo', twMerz='Merzsynth', twJunk='Scrap metal')
KNOB = dict(voice='Sung note', reso='Resonance', cutoff='Cutoff', ems='EMS', bend='Pitch drop', sweep='Filter sweep', hits='Hits', index='FM amount', ratio='FM ratio', bite='Bite', motion='Speed', cuts='Cable pulls', wall='Noise wall', junk='Scrap metal', sub='Low end')
def close(t, i):
    d = 0
    while True:
        c = t[i]
        if t.startswith('//', i): i = t.index('\n', i)
        elif c in '([{': d += 1
        elif c in ')]}':
            d -= 1
            if d == 0: return i + 1
        i += 1
defs = []
for f in ['drums', 'synths', 'noise']:
    t = open(f'sources/Twinlane/{f}.scd').read()
    for m in re.finditer(r'((?://[^\n]*\n)*)SynthDef\(\\(\w+)', t):
        i = m.end(1); defs.append((f, m.group(2), t[i:close(t, t.index('(', i))], [l[2:].split() for l in m.group(1).splitlines()]))
out = '/tmp/owndefs'; os.makedirs(out, exist_ok=True); [os.remove(x) for x in glob.glob(out + '/*')]
open('/tmp/own.scd', 'w').write('(\n' + '\n'.join(f'try {{ File("{out}/{n}.scsyndef", "wb").write(({c}).asBytes).close }} {{ |e| ("BAD {n} " ++ e.errorString).postln }};' for _, n, c, _ in defs) + '\n0.exit;\n)\n')
print('\n'.join(l for l in subprocess.run(['sclang', '/tmp/own.scd'], capture_output=True, text=True, stdin=subprocess.DEVNULL, timeout=90, env=dict(os.environ, QT_QPA_PLATFORM='offscreen', QTWEBENGINE_DISABLE_SANDBOX='1')).stdout.splitlines() if 'BAD' in l or 'ERROR' in l))
gains = json.load(open(sys.argv[1])) if len(sys.argv) > 1 else {}
idx, files, code = [], {}, {}
for bank, n, c, knobs in defs:
    raw = open(f'{out}/{n}.scsyndef', 'rb').read(); b = quicken(raw); _, _, ctl, _ = parse(b); at, start, pos = {}, {}, 0
    for k, d, w in ctl: at[k] = pos; start[k] = d; pos += w
    e = dict(name=n, label=LABEL[n], bank='twinlane ' + bank, credit='', source='Twinlane'); e.update({k: at[k] for k in ('freq', 'amp', 'pan', 'out', 'gate') if k in at}); ps = []
    for k in knobs:
        if len(k) < 4 or k[0] not in at or k[3] not in ('lin', 'exp'): continue
        ps.append({'name': k[0], 'label': KNOB.get(k[0], k[0].capitalize()), 'lo': float(k[1]), 'hi': float(k[2]), 'def': round(start[k[0]], 6), 'curve': k[3], 'unit': k[4] if len(k) > 4 else '', 'i': at[k[0]]})
    missing = set(at) - {'freq', 'amp', 'pan', 'out', 'gate'} - {p['name'] for p in ps}
    if missing: print('no knob for', n, missing)
    e['params'] = ps; e['gain'] = gains.get(n, 1.0); idx.append(e); files[n + '.scsyndef'] = b; code[n] = c
def rewrite(name, change):
    z = zipfile.ZipFile(name); all = {i: z.read(i) for i in z.namelist()}; z.close(); change(all)
    with zipfile.ZipFile(name, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as o:
        for k, v in all.items(): o.writestr(zipfile.ZipInfo(k, (2026, 12, 28, 0, 0, 0)), v, zipfile.ZIP_DEFLATED)
def lib(a): a['index.json'] = json.dumps(idx + [x for x in json.loads(a['index.json']) if x['source'] != 'Twinlane'], separators=(',', ':')).encode(); [a.pop(k) for k in list(a) if k.startswith('tw') and k.endswith('.scsyndef')]; a.update(files)
def txt(a): j = {k: v for k, v in json.loads(a['code.json']).items() if not k.startswith('tw')}; j.update(code); a['code.json'] = json.dumps(j, ensure_ascii=False).encode()
rewrite('library.zip', lib); rewrite('code.zip', txt); print(len(idx), 'synths added')
