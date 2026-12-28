#!/usr/bin/env python3
"""Finds newer releases of the languages in Languages.txt, and puts them in.
   newer.py list            names with a newer release, as a JSON list
   newer.py take NAME...    changes the addresses, checksums and version numbers in the source"""
import hashlib, json, os, re, subprocess, sys, urllib.request
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
at = lambda p: os.path.join(root, p)
read = lambda p: open(at(p), encoding='utf8').read()
def write(p, s): open(at(p), 'w', encoding='utf8', newline='\n').write(s)
rows = [l.split('|') for l in read('Languages.txt').splitlines() if l and l[0] != '#']
number = lambda v: tuple(int(x) for x in re.findall(r'\d+', v.split('-dev')[0]))

def newest(row):
    name, have, _, src, tag, *_ = row
    if src.startswith('npm:'):
        found = list(json.load(urllib.request.urlopen('https://registry.npmjs.org/' + src[4:]))['versions'])
    else:
        found = subprocess.check_output(['git', 'ls-remote', '--tags', '--refs', f'https://github.com/{src}.git'], text=True)
        found = [l.split('refs/tags/')[1] for l in found.splitlines()]
    found = [m[1] for m in (re.fullmatch(tag, t) for t in found) if m]   # only real releases: no betas and no tests
    best = max(found, key=number, default=have)
    return best if number(best) > number(have) or (number(best) == number(have) and have.endswith('-dev')) else None

def take(name):
    row = next(r for r in rows if r[0] == name); new = newest(row)
    if not new: return print(name, 'is the newest already')
    have, src, file, address = row[1], row[3], row[5], row[6]
    if src.startswith('npm:'):
        for f in (file, 'Video/Hydra/hydra.js'): write(f, read(f).replace('hydra-synth@' + have, 'hydra-synth@' + new).replace(f'hydra-synth-{have}', f'hydra-synth-{new}').replace('Hydra ' + have, 'Hydra ' + new))
        subprocess.check_call(['sh', at(file)])
    else:
        url = address.replace('{}', new); sha = hashlib.sha256(urllib.request.urlopen(url).read()).hexdigest(); s = read(file)
        s, n = re.subn(r'(URL )https://github\.com/' + re.escape(src) + r'/\S+(\s+URL_HASH SHA256=)[0-9a-f]{64}', lambda m: m[1] + url + m[2] + sha, s)
        if n != 1: sys.exit(f'{file}: the address of {name} was not found')
        if name in ('SuperCollider', 'sc3-plugins'):
            s = s.replace(f'{name} {have} source', f'{name} {new} source')
        if name == 'SuperCollider':
            for part, v in zip(('MAJOR', 'MINOR', 'PATCH'), number(new)): s = re.sub(rf'(set \(SC_VERSION_{part} )\d+', rf'\g<1>{v}', s)
        write(file, s)
    write('Languages.txt', read('Languages.txt').replace(f'{name}|{have}|', f'{name}|{new}|'))
    write('LICENSES.txt', read('LICENSES.txt').replace(f'{name} {have}', f'{name} {new}').replace(f'hydra-synth {have}', f'hydra-synth {new}') if name != 'libpd' else read('LICENSES.txt'))
    print(name, have, '->', new)

if sys.argv[1] == 'list': print(json.dumps([r[0] for r in rows if newest(r)]))
elif sys.argv[1] == 'take':
    for n in sys.argv[2:]: take(n)
elif sys.argv[1] == 'number':   # the program's own version, one step up
    s = read('CMakeLists.txt'); m = re.search(r'project\(Twinlane VERSION (\d+)\.(\d+)\.(\d+)', s)
    v = f'{m[1]}.{m[2]}.{int(m[3]) + 1}'; write('CMakeLists.txt', s.replace(m[0], 'project(Twinlane VERSION ' + v)); print(v)
