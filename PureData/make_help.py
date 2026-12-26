#!/usr/bin/env python3
"""Turns the reference patches that come with Pd into pages for Twinlane's help window. Give it Pd's doc/5.reference folder."""
import sys, os, re, zipfile
src = sys.argv[1]; here = os.path.dirname(os.path.abspath(__file__))
def words(s): return re.sub(r'\s+', ' ', re.sub(r', f \d+$', '', s.replace('\\,', ',').replace('\\;', ';').replace('\\$', '$').replace(' ,', ',').replace(' ;', ';'))).strip()
def read(path):
    t = open(path, errors='replace').read().replace('\n', ' '); depth, name, outer, ref, objs = 0, [], [], [], []
    for s in re.split(r'(?<!\\);', t):
        w = s.strip().split(' ')
        if w[:2] == ['#N', 'canvas']: name.append(w[6] if len(w) > 6 else ''); continue
        if w[0] != '#X' or len(w) < 4: continue
        if w[1] == 'restore': name and name.pop(); continue
        inref = 'reference' in name[1:] ; top = len(name) == 1
        if w[1] == 'text': (ref if inref else outer if top else []).append((int(w[3]), int(w[2]), 'text', words(' '.join(w[4:]))))
        if w[1] == 'obj' and w[4:5] == ['cnv'] and inref and len(w) > 10: ref.append((int(w[3]), int(w[2]), 'cnv', words(w[10] if w[10] != 'empty' else '').replace('_', ' ')))
        if w[1] == 'obj' and top and len(w) > 4 and w[4] not in ('cnv', 'pd', 'declare'): objs.append((int(w[3]), w[4]))
    return outer, ref, objs
index = {}; t = open(os.path.join(src, 'help-intro.pd'), errors='replace').read().replace('\n', ' '); items = []
for s in re.split(r'(?<!\\);', t):
    w = s.strip().split(' ')
    if w[:1] != ['#X'] or len(w) < 5: continue
    if w[1] == 'obj': items.append((int(w[3]), int(w[2]), 'cnv' if w[4] == 'cnv' else 'obj', words(w[10]).replace('_', ' ') if w[4] == 'cnv' else words(' '.join(w[4:]))))
    if w[1] == 'text': items.append((int(w[3]), int(w[2]), 'text', words(' '.join(w[4:]))))
items.sort(); group = 'Objects'
for i, (y, x, k, v) in enumerate(items):
    if k == 'cnv' and v and v != 'empty' and len(v) > 3: group = v.strip(': ').title()
    if k == 'obj' and v.split(' ')[0] not in ('pd', 'declare'):
        d = [q[3] for q in items if q[2] == 'text' and abs(q[0] - y) < 5 and q[3].startswith('-')]; index[v.split(' ')[0]] = (group, d[0].lstrip('- ') if d else '')
alias = {}
for f in os.listdir(src):
    if f.endswith('-help.pd'): alias[f[:-8].replace('-tilde', '~')] = f
for a, b in {'expr~': 'expr', 'fexpr~': 'expr', 'dac~': 'adc~_dac~', 'adc~': 'adc~_dac~'}.items():
    if b + '-help.pd' in os.listdir(src): alias[a] = b + '-help.pd'
pages = {}
for n, (g, about) in index.items():
    f = alias.get(n)
    if f is None:
        for a, b in alias.items():
            try: o, r, objs = read(os.path.join(src, b))
            except Exception: continue
            if n not in ('expr~', 'fexpr~') and any(v == n for _, v in objs) and (n in open(os.path.join(src, b), errors='replace').read()): f = b if f is None or 'binops' in b or 'objects' in b else f
    pages[n] = (g, about, f)
z = zipfile.ZipFile(os.path.join(here, 'pd-manual.zip'), 'w', zipfile.ZIP_DEFLATED, compresslevel=9)
def put(n, t): i = zipfile.ZipInfo(n, (2026, 1, 1, 0, 0, 0)); i.compress_type = zipfile.ZIP_DEFLATED; z.writestr(i, t)
for n, (g, about, f) in sorted(pages.items()):
    md = '<!--\nid:%s\ncategory:%s\n-->\n# %s\n%s\n' % (n, 'Sound objects' if n.endswith('~') else 'Control objects', n, about[:1].upper() + about[1:] + '.' if about else '')
    if f:
        outer, ref, _ = read(os.path.join(src, f))
        if not about:
            h = [v for _, _, k, v in sorted(ref) if k == 'text' and v.startswith('-')]
            if h: md += h[0].lstrip('- ')[:1].upper() + h[0].lstrip('- ')[1:] + '.\n'
        long = [v for _, _, k, v in sorted(outer) if len(v) > 60 and 'updated for' not in v]
        md += '\n' + '\n\n'.join(v.replace('[', '`').replace(']', '`') for v in long) + '\n'
        items = [[k, v] for _, _, k, v in sorted(ref)]; i = 0
        while i + 1 < len(items):
            if items[i][0] == items[i + 1][0] == 'text' and items[i][1].endswith('-') and len(items[i][1]) > 1: items[i][1] += ' ' + items.pop(i + 1)[1]
            i += 1
        for k, v in items:
            if k == 'cnv' and v: md += '\n### %s\n' % v.strip(': ').capitalize()
            elif k == 'text' and not v.startswith('- ') and v: md += '\n* %s\n' % v
        md += '\nThe page in Pd itself, with working examples: %s\n' % f
    put('objects/%s.md' % n.replace('/', 'divide').replace('*', 'times').replace('<', 'less').replace('>', 'more').replace('|', 'or').replace('?', '').replace('\\', ''), md)
z.close(); print(len(pages), 'objects', os.path.getsize(os.path.join(here, 'pd-manual.zip')))
