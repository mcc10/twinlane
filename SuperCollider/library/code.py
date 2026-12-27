# The SuperCollider code of the synths in library.zip, one SynthDef each, for the help window and the Examples menu: writes code.zip.
# SuperDirt's need classes of its own, and most of Sonic Pi's were written in another language, so those are left out.
import glob, json, re, zipfile, textwrap
def end(t, i):
    depth = 0
    while i < len(t):
        c = t[i]
        if t.startswith('//', i): i = t.find('\n', i); i = len(t) if i < 0 else i; continue
        if t.startswith('/*', i): i = t.index('*/', i) + 2; continue
        if c == '$': i += 2; continue
        if c in '"\'':
            i += 1
            while t[i] != c: i += 2 if t[i] == '\\' else 1
        elif c in '([{': depth += 1
        elif c in ')]}':
            depth -= 1
            if depth == 0: return i + 1
        i += 1
found = {}
for f in glob.glob('sources/S*/**/*.scd', recursive=True):
    if 'SuperDirt' in f: continue
    t = open(f, encoding='utf-8', errors='replace').read().replace('\r', '')
    for m in re.finditer(r'SynthDef(?:\.new)?\s*\(\s*(?:\\([\w]+)|["\']([^"\']+)["\'])', t):
        e = end(t, t.index('(', m.start())); lead = t[t.rfind('\n', 0, m.start()) + 1:m.start()]; body = t[m.start():e]; tab = re.match(r'\s*', lead).group()
        lines = body.split('\n'); found[m.group(1) or m.group(2)] = '\n'.join([lines[0]] + [l[len(tab):] if l.startswith(tab) else l for l in lines[1:]])
z = zipfile.ZipFile('library.zip'); out = {}
for x in json.loads(z.read('index.json')):
    if x['source'] != 'SuperDirt' and x['name'] in found and 'gatedShapedAdsr' not in found[x['name']]: out[x['name']] = found[x['name']]
with zipfile.ZipFile('code.zip', 'w', zipfile.ZIP_DEFLATED) as o: o.writestr(zipfile.ZipInfo('code.json', (2026, 1, 1, 0, 0, 0)), json.dumps(out, ensure_ascii=False), zipfile.ZIP_DEFLATED)
print(len(out), 'synths', sum(map(len, out.values())), 'characters')
