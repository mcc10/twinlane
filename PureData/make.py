#!/usr/bin/env python3
"""Writes the starter patches in lib/ and examples/. They are ordinary Pd patches: this only saves placing boxes by hand."""
import os, glob
here = os.path.dirname(os.path.abspath(__file__))
def esc(s): return s.replace('$', '\\$').replace(',', ' \\,').replace(';', ' \\;')

class Node:
    def __init__(s, p, i, kind, text, body=None): s.p, s.i, s.kind, s.text, s.body, s.ins = p, i, kind, text, body, []
    def __getitem__(s, k): return (s, k)
class Patch:
    def __init__(s, *notes): s.n, s.w, s.notes, s.raw = [], [], notes, []
    def add(s, kind, text, ins, body=None):
        o = Node(s, len(s.n), kind, text, body); s.n.append(o)
        for k, x in enumerate(ins):
            for y in (x if isinstance(x, list) else [x]):
                if y is not None: s.wire(y, o, k)
        return o
    def wire(s, a, b, k=0):
        a, o = a if isinstance(a, tuple) else (a, 0); s.w.append((a.i, o, b.i, k)); b.ins.append(a)
    def __call__(s, text, *ins): return s.add('obj', text, ins)
    def msg(s, text, *ins): return s.add('msg', text, ins)
    def sub(s, name, body, *ins): return s.add('sub', name, ins, body)
    def knob(s, name, lo, hi, start, *rest): return s('tl-knob %s' % ' '.join(map(str, (name, lo, hi, start) + rest)))
    def knobs(s, name, lo, hi, start, *rest): return s('tl-knob~ %s' % ' '.join(map(str, (name, lo, hi, start) + rest)))
    def layout(s, top):                                               # parts that no cord joins: small ones stacked on the left, the rest beside them
        up = list(range(len(s.n)))
        def f(i):
            while up[i] != i: i = up[i]
            return i
        for a, _, b, _ in s.w: up[f(a)] = f(b)
        parts = {}
        for o in s.n: parts.setdefault(f(o.i), []).append(o)
        small = [q for q in parts.values() if len(q) < 4]; big = [q for q in parts.values() if len(q) >= 4]
        if not big: big, small = small, []
        pos, y, x = {}, top, 20
        for q in small:
            p = s.place(q); pos.update({i: (20 + a, y + b) for i, (a, b) in p.items()}); y += max(b for _, b in p.values()) + 40; x = max(x, 50 + max(a + len(s.n[i].text) * 7 + 20 for i, (a, _) in p.items()))
        for q in big: p = s.place(q); pos.update({i: (x + a, top + b) for i, (a, b) in p.items()}); x += max(a + len(s.n[i].text) * 7 + 20 for i, (a, _) in p.items()) + 30
        return pos
    def place(s, only):
        depth = {}
        def d(o):
            if o.i in depth: return depth[o.i]
            depth[o.i] = 0; depth[o.i] = max([d(x) + 1 for x in o.ins if x.i < o.i] or [0]); return depth[o.i]
        for o in only: d(o)
        out = {o.i: [] for o in s.n}
        for a, _, b, _ in s.w: out[a].append(b)
        for o in reversed(only):                                       # sources sit just above what they feed
            if not o.ins and out[o.i]: depth[o.i] = max(0, min(depth[b] for b in out[o.i]) - 1)
        rows = {}
        for o in only: rows.setdefault(depth[o.i], []).append(o)
        pos, width = {}, lambda o: max(60, int(len(o.text) * 7.5) + 34)
        for r in sorted(rows):
            def want(o):
                xs = [pos[x.i][0] for x in o.ins if x.i in pos]; return sum(xs) / len(xs) if xs else None
            row, x = rows[r], 0; have = [o for o in row if want(o) is not None]; have.sort(key=want); rest = [o for o in row if want(o) is None]
            for o in have: px = max(x, int(want(o))); pos[o.i] = (px, r * 32); x = px + width(o)
            for o in rest: pos[o.i] = (x, r * 32); x += width(o)
        return pos
    def lines(s, name=None, at=None):
        top = 16; out = []
        for t in s.notes: out.append('#X text 20 %d %s;' % (top, esc(t))); top += 24 * (1 + len(t) // 72)
        pos = s.layout(top + 12); w = max([p[0] + len(o.text) * 7 + 60 for o, p in ((o, pos[o.i]) for o in s.n)] + [560]); h = max([p[1] for p in pos.values()] + [200]) + 60
        body = []
        for o in s.n:
            x, y = pos[o.i]
            if o.kind == 'sub': body += o.body.lines(o.text, (x, y))
            else: body.append('#X %s %d %d %s;' % (o.kind, x, y, esc(o.text)))
        cords = ['#X connect %d %d %d %d;' % c for c in s.w]          # notes come last, so they do not shift the numbers
        if name: return ['#N canvas 80 80 %d %d %s 0;' % (min(w, 1100), min(h, 760), name)] + body + s.raw + out + cords + ['#X restore %d %d pd %s;' % (at[0], at[1], name)]
        return ['#N canvas 80 60 %d %d 12;' % (min(w, 1200), min(h, 820))] + body + s.raw + out + cords
    def save(s, folder, name):
        with open(os.path.join(here, folder, name + '.pd'), 'w', newline='\n') as f: f.write('\n'.join(s.lines()) + '\n')

def effect(group, about): return Patch('tl-info effect %s - %s' % (group, about))
def inst(group, about): return Patch('tl-info instrument %s - %s' % (group, about))
def lib(name, p): p.save('lib', 'lib-' + name)
def voice(name, p): p.save('examples', 'voice-' + name)
def ex(name, p): p.save('examples', name)
for f in glob.glob(os.path.join(here, 'examples', '*.pd')): os.remove(f)

def poly(p, name, n, *more):
    nt = p('notein'); po = p('poly %d 1' % n, nt, nt[1]); pk = p('pack f f f', po, po[1], po[2]); return p('clone %s %d%s' % (name, n, ''.join(' ' + m for m in more)), pk)
def mono(p, glide=None):                                              # one note at a time: pitch as a signal in Hz, and velocity
    nt = p('notein'); po = p('poly 1 1', nt, nt[1]); fz = p('mtof', po[1]); t = p('pack f 10', fz, glide); return p('line~', t), po[2], po[1]
def env(p, vel, a, d, s, r):                                          # each may be a number or a knob
    v = [x if isinstance(x, (int, float)) else 0 for x in (a, d, s, r)]; return p('tl-env~ %g %g %g %g' % tuple(v), vel, *[None if isinstance(x, (int, float)) else x for x in (a, d, s, r)])
def voicein(p): i = p('inlet'); u = p('unpack f f', i); return u, u[1]
def lin(vals, v='$f1'):                                               # a line through these values
    e = str(vals[-1])
    for k in range(len(vals) - 2, -1, -1): e = 'if(%s<%d,%g+(%s-%d)*%g,%s)' % (v, k + 1, vals[k], v, k, vals[k + 1] - vals[k], e)
    return 'expr ' + e

# ---------------------------------------------------------------- building blocks
p = Patch('Attack, decay, sustain and release. Send it a velocity: above 0 starts, 0 lets go. Times in ms, sustain 0 to 1.', '[tl-env~ attack decay sustain release]')
i = p('inlet'); a = p('inlet'); d = p('inlet'); s = p('inlet'); r = p('inlet'); v = p('/ 127', i); sel = p('sel 0', v)
pk = p('pack f $1 $2 $3', sel[1], a, d, s); e = p('expr $f1;$f2;$f1*$f4;$f3', pk); m = p('pack f f f f', e, e[1], e[2], e[3]); m = p.msg('$1 $2, $3 $4 $2', m); rr = p('f $4', sel, r); mr = p.msg('0 $1', rr); vl = p('vline~', [m, mr]); p('outlet~', vl); lib('tl-env~', p)

p = Patch('Pitch shifter. Left: sound. Middle: semitones. Right: window in ms. Two moving taps on a delay line cover for each other.', '[tl-shift~ semitones window]')
i = p('inlet~'); st = p('inlet'); w = p('inlet'); lb = p('loadbang'); f1 = p('f $1', lb); f2 = p('f $2', lb); p('delwrite~ $0-s 500', i)
wl = p('line~', p('pack f 30', [w, f2])); rate = p('expr (1-pow(2,$f1/12))*1000/max(5,$f2)', None, [w, f2]); p.wire(st, rate); p.wire(f1, rate); ph = p('phasor~', rate); ph2 = p('wrap~', p('+~ 0.5', ph)); out = []
for x in (ph, ph2): tap = p('delread4~ $0-s', p('+~ 2', p('*~', x, wl))); win = p('expr~ 0.5-0.5*cos($v1*6.2831853)', x); out.append(p('*~', tap, win))
p('outlet~', out); lib('tl-shift~', p)

p = Patch('The song as steps: [tl-clock 4] counts sixteenths, [tl-clock 2] eighths. The number of each step comes out while the song plays.', '[tl-clock steps-in-a-beat]')
b = p('r tl-beat'); on = p('r tl-playing'); bpm = p('r tl-bpm'); t = p('t b b f', b); base = p('* $1', t[2]); ms = p('expr 60000/max(20,$f1)/$1', bpm); go = p.msg('1', t); stop = p.msg('0', p('sel 0', on)); met = p('metro 125', [go, stop], ms); zero = p.msg('0', t[1])
c = p('f', met, zero); p.wire(p('+ 1', c), c, 1); mo = p('moses $1', c); p('outlet', p('+', mo, base)); lib('tl-clock', p)

# ---------------------------------------------------------------- effects
def stereo(p, f, *shared):                                            # the same chain for left and right
    a = p('adc~'); l, r = f(a, 0), f(a, 1); p('dac~', l, r)
def mixed(p, a, l, r, start):
    m = p.knobs('mix', 0, 1, start); return p('dac~', p('expr~ $v1+($v2-$v1)*$v3', a, l, m), p('expr~ $v1+($v2-$v1)*$v3', a[1], r, m))

p = effect('Delays', 'an old tape machine: each repeat gets darker, and the tape is never quite steady')
a = p('adc~'); t = p.knob('time', 30, 1500, 380, 'log', 'ms'); tl = p('line~', p('pack f 250', t)); fb = p.knobs('repeats', 0, 1.05, 0.5); tone = p.knob('tone', 400, 12000, 3200, 'log', 'Hz'); wob = p.knobs('wobble', 0, 1, 0.3); drv = p.knobs('drive', 0.5, 4, 1.2)
lfo = p('*~ 6', p('*~', p('+~', p('osc~ 0.63'), p('*~ 0.3', p('osc~ 5.1'))), wob)); o = []
for c in (0, 1):
    rd = p('delread4~ $0-t%d' % c, p('+~ %d' % (8 + c * 3), p('+~', tl, lfo))); dark = p('hip~ 60', p('lop~', rd, tone)); p('delwrite~ $0-t%d 1700' % c, p('expr~ tanh(($v1+$v2*$v3)*$v4)/max(1,$v4*0.8)', a[c], dark, fb, drv)); o.append(dark)
m = p.knobs('mix', 0, 1, 0.35); p('dac~', p('+~', a, p('*~', o[0], m)), p('+~', a[1], p('*~', o[1], m))); ex('Tape echo', p)

p = effect('Delays', 'the repeats jump from one side to the other')
a = p('adc~'); t = p('line~', p('pack f 200', p.knob('time', 20, 1000, 260, 'log', 'ms'))); fb = p.knobs('repeats', 0, 0.98, 0.55); lo = p.knob('low_cut', 20, 1000, 120, 'log', 'Hz'); hi = p.knob('high_cut', 500, 16000, 6000, 'log', 'Hz')
l = p('delread4~ $0-l', t); r = p('delread4~ $0-r', t); inn = p('*~ 0.7', [a, a[1]]); back = p('*~', p('lop~', p('hip~', r, lo), hi), fb); p('delwrite~ $0-l 1100', p('+~', inn, back)); p('delwrite~ $0-r 1100', l); m = p.knobs('mix', 0, 1, 0.4); p('dac~', p('+~', a, p('*~', l, m)), p('+~', a[1], p('*~', r, m))); ex('Ping pong', p)

p = effect('Delays', 'repeats that follow the tempo of the song')
a = p('adc~'); div = p.knob('length', 0, 7, 3, 'int'); p.notes += ('Length: 0 sixteenth, 1 triplet, 2 eighth, 3 dotted eighth, 4 quarter, 5 dotted quarter, 6 half, 7 bar',)
bl = p('sel 0 1 2 3 4 5 6 7', div); beats = p('f', [p.msg(str(x), bl[k]) for k, x in enumerate((0.25, 0.3333, 0.5, 0.75, 1, 1.5, 2, 4))]); ms = p('expr min(3900,60000/max(20,$f2)*$f1)', beats); tr = p('t b f', p('r tl-bpm')); p.wire(tr, beats); p.wire(tr[1], ms, 1); p.wire(p.msg('120', p('loadbang')), ms, 1)
t = p('line~', p('pack f 60', ms)); fb = p.knobs('repeats', 0, 0.98, 0.45); tone = p.knob('tone', 300, 16000, 5000, 'log', 'Hz'); sp = p.knobs('spread', 0, 40, 12, 'ms'); o = []
for c in (0, 1): rd = p('lop~', p('delread4~ $0-b%d' % c, p('+~', t, sp) if c else t), tone); p('delwrite~ $0-b%d 4000' % c, p('+~', a[c], p('*~', rd, fb))); o.append(rd)
m = p.knobs('mix', 0, 1, 0.35); p('dac~', p('+~', a, p('*~', o[0], m)), p('+~', a[1], p('*~', o[1], m))); ex('Beat delay', p)

p = effect('Reverbs', 'a large hall with a long, smooth tail')
a = p('adc~'); live = p.knob('length', 60, 100, 88); damp = p.knob('damping', 0, 100, 25); xo = p.knob('crossover', 300, 9000, 3000, 'log', 'Hz'); r = p('rev3~ 100 88 3000 25', a, a[1], None, live, xo, damp); mixed(p, a, p('*~ 0.45', r), p('*~ 0.45', r[1]), 0.3); ex('Hall', p)

p = effect('Reverbs', 'a short wooden room: a few early echoes and a quick decay')
a = p('adc~'); inn = p('*~ 0.6', [a, a[1]]); size = p.knob('size', 0.3, 2, 1); dec = p.knobs('decay', 0, 0.92, 0.6); tone = p.knob('tone', 800, 12000, 4500, 'log', 'Hz'); taps = []
for k, ms in enumerate((13.7, 19.3, 27.1, 33.9)):
    rd = p('lop~', p('delread4~ $0-c%d' % k, p('line~', p('pack f 50', p('* %g' % ms, size)))), tone); taps.append(rd)
sm = p('*~ 0.5', taps)                                                # a Householder feedback matrix keeps the energy even
for k in range(4): p('delwrite~ $0-c%d 100' % k, p('expr~ $v1+($v2-$v3)*$v4', inn, taps[k], sm, dec))
mixed(p, a, p('+~', taps[0], taps[2]), p('+~', taps[1], taps[3]), 0.35); ex('Small room', p)

p = effect('Reverbs', 'a hall whose tail climbs in octaves, like an organ far away')
a = p('adc~'); live = p.knob('length', 70, 99, 92); sh = p.knobs('shimmer', 0, 0.9, 0.45); st = p.knob('interval', -12, 24, 12, 'int', 'st'); bk = p('delread~ $0-back 0'); up = p('*~', p('hip~ 200', p('tl-shift~ 12 90', bk, st)), sh); r = p('rev3~ 100 92 4000 20', p('+~', a, up), p('+~', a[1], up), None, live)
l = p('*~ 0.4', r); rr = p('*~ 0.4', r[1]); p('delwrite~ $0-back 100', p('expr~ tanh($v1*0.5+$v2*0.5)', l, rr)); mixed(p, a, l, rr, 0.4); ex('Shimmer', p)

p = effect('Filters', 'the louder you play, the further the filter opens')
a = p('adc~'); s = p.knob('sensitivity', 0, 1, 0.6); base = p.knob('from', 80, 1500, 250, 'log', 'Hz'); top = p.knob('to', 500, 9000, 3000, 'log', 'Hz'); q = p.knob('sharpness', 1, 12, 4); e = p('env~ 512 128', p('*~ 0.7', [a, a[1]]))
f = p('expr $f3*pow($f4/$f3,min(1,max(0,($f1-50)/50*(0.4+$f2))))', e, s, base, top); fl = p('line~', p('pack f 30', f)); bl = p('*~ 0.9', [p('vcf~', a, fl, q), p('vcf~', a, fl, q)[1]]); br = p('*~ 0.9', [p('vcf~', a[1], fl, q), p('vcf~', a[1], fl, q)[1]]); p('dac~', bl, br); ex('Auto wah', p)

p = effect('Filters', 'the fat low-pass of an old synthesizer, with a slow sweep')
a = p('adc~'); cut = p.knobs('cutoff', 40, 12000, 1400, 'log', 'Hz'); res = p.knobs('resonance', 0, 3.8, 1.5); sp = p.knob('sweep_speed', 0.02, 12, 0.3, 'log', 'Hz'); dp = p.knobs('sweep', 0, 3, 0.8, 'oct'); dr = p.knobs('drive', 0.3, 6, 1); l = p('osc~', sp); f = p('expr~ min(15000,$v1*pow(2,$v2*$v3))', cut, l, dp)
g = [p('expr~ $v1/pow($v2,0.7)*(1+$v3*0.5)', p('bob~', p('*~', a[c], dr), f, res), dr, res) for c in (0, 1)]; p('dac~', *g); ex('Ladder filter', p)

p = effect('Filters', 'four tuned strings that ring along with whatever you send in')
a = p('adc~'); root = p.knob('root', 36, 52, 43, 'int'); mn = p.knob('minor', 0, 1, 1, 'int'); ring = p.knobs('ring', 0.7, 0.995, 0.96); br = p.knob('brightness', 500, 12000, 4000, 'log', 'Hz'); inn = p('*~ 0.12', [a, a[1]]); o = []
for k, e in enumerate(('$f1', '$f1+7', '$f1+12', '$f1+16-$f2')):
    ms = p('expr 1000/mtof(%s)' % e, root, mn) if '$f2' in e else p('expr 1000/mtof(%s)' % e, root); rd = p('lop~', p('delread4~ $0-k%d' % k, p('line~', p('pack f 40', ms))), br); p('delwrite~ $0-k%d 60' % k, p('+~', inn, p('*~', rd, ring))); o.append(rd)
mixed(p, a, p('*~ 1.4', [o[0], o[2]]), p('*~ 1.4', [o[1], o[3]]), 0.5); ex('Tuned strings', p)

p = effect('Filters', 'makes anything say a e i o u')
F = ((800, 400, 300, 450, 325), (1150, 1700, 2100, 800, 700), (2800, 2600, 3000, 2830, 2530)); a = p('adc~'); v = p.knob('vowel', 0, 4, 0); mv = p.knob('movement', 0, 2, 0.5); sp = p.knob('speed', 0.05, 8, 0.6, 'log', 'Hz'); q = p.knob('focus', 3, 30, 12); lf = p('snapshot~', p('osc~', sp)); p.wire(p('metro 8', p.msg('1', p('loadbang'))), lf); vv = p('expr min(4,max(0,$f1*$f2+$f3))', lf, mv, v); o = [[], []]
for k, f in enumerate(F):
    fr = p('line~', p('pack f 12', p(lin(f), vv)))
    for c in (0, 1): o[c].append(p('*~ %g' % (3.2, 2.2, 1.2)[k], p('vcf~', a[c], fr, q)))
mixed(p, a, p('*~ 1', o[0]), p('*~ 1', o[1]), 1); ex('Vowels', p)

p = effect('Distortion', 'warm: rounds off the peaks a little more on one side than the other')
dr = p.knobs('drive', 1, 20, 3, 'log'); bi = p.knobs('bias', 0, 0.6, 0.2); tone = p.knob('tone', 800, 16000, 7000, 'log', 'Hz'); lv = p.knobs('level', 0, 2, 0.8); stereo(p, lambda a, c: p('*~', p('hip~ 15', p('lop~', p('expr~ (tanh($v1*$v2+$v3)-tanh($v3))/pow($v2,0.4)', a[c], dr, bi), tone)), lv)); ex('Tube warmth', p)
p = effect('Distortion', 'folds the wave back on itself: quiet notes stay round, loud ones turn metallic')
f = p.knobs('fold', 0.5, 12, 3, 'log'); s = p.knobs('symmetry', -1, 1, 0.2); lv = p.knobs('level', 0, 2, 0.6); tone = p.knob('tone', 800, 16000, 9000, 'log', 'Hz'); stereo(p, lambda a, c: p('*~', p('hip~ 15', p('lop~', p('expr~ sin(($v1*$v2+$v3)*1.5708)', a[c], f, s), tone)), lv)); ex('Wavefolder', p)
p = effect('Distortion', 'fewer bits and fewer samples, like an early sampler')
b = p.knobs('bits', 1, 14, 6); sr = p.knob('sample_rate', 500, 24000, 9000, 'log', 'Hz'); clk = p('phasor~', sr); lv = p.knobs('level', 0, 1.5, 0.9); stereo(p, lambda a, c: p('*~', p('expr~ rint($v1*pow(2,$v2-1))/pow(2,$v2-1)', p('samphold~', a[c], clk), b), lv)); ex('Bit crusher', p)
p = effect('Distortion', 'a ragged fuzz with an octave above, in the manner of the sixties')
g = p.knobs('fuzz', 2, 200, 40, 'log'); oc = p.knobs('octave', 0, 1, 0.5); tone = p.knob('tone', 500, 9000, 2800, 'log', 'Hz'); lv = p.knobs('level', 0, 1, 0.35)
def fz(a, c): h = p('hip~ 90', a[c]); u = p('hip~ 40', p('abs~', h)); return p('*~', p('lop~', p('clip~ -1 1', p('expr~ ($v1*(1-$v2)+$v3*2*$v2)*$v4', h, oc, u, g)), tone), lv)
stereo(p, fz); ex('Octave fuzz', p)

p = effect('Pitch and spectral', 'up or down by semitones, with a second voice of its own')
a = p('adc~'); s1 = p.knob('shift', -24, 24, 7, 'int', 'st'); s2 = p.knob('second', -24, 24, -12, 'int', 'st'); w = p.knob('window', 15, 150, 60, 'ms'); l1 = p.knobs('level', 0, 1, 0.8); l2 = p.knobs('second_level', 0, 1, 0); o = [p('+~', p('*~', p('tl-shift~ 7 60', a[c], s1, w), l1), p('*~', p('tl-shift~ -12 60', a[c], s2, w), l2)) for c in (0, 1)]; mixed(p, a, o[0], o[1], 0.5); ex('Pitch shifter', p)
p = effect('Pitch and spectral', 'moves every partial by the same number of Hz, so harmony comes apart')
a = p('adc~'); f = p.knob('shift', -800, 800, 35, 'Hz'); sd = p.knob('sides', 0, 1, 1, 'int'); p.notes += ('Sides at 1: left goes up while right goes down',); o = []
for c in (0, 1): h = p('hilbert~', a[c]); fr = p('expr $f1*(1-2*$f2*%d)' % c, f, sd); o.append(p('complex-mod~', h, h[1], fr))
mixed(p, a, o[0], o[1], 0.5); ex('Frequency shifter', p)
p = effect('Pitch and spectral', 'multiplies the sound by a tone: bells and robots')
a = p('adc~'); f = p.knobs('frequency', 1, 3000, 180, 'log', 'Hz'); sq = p.knobs('edge', 0, 1, 0); fl = p.knobs('follow', 0, 1, 0.1); e = p('lop~ 20', p('abs~', a)); o = p('osc~', p('*~', f, p('+~ 1', p('*~ 4', p('*~', e, fl))))); m = p('expr~ $v1*(1-$v2)+tanh($v1*8)*$v2', o, sq); mixed(p, a, p('*~', a, m), p('*~', a[1], m), 0.6); ex('Ring modulator', p)

def fft(p, inner, size=1024):                                         # a window with its own block size, overlapped four times
    q = Patch('This part works on %d samples at a time, four overlapping.' % size); q('block~ %d 4' % size); i = q('inlet~'); cnt = q('rpole~ 1', q('sig~ %g' % (1.0 / size))); q.wire(q.msg('set 0', q('bang~')), cnt)
    w = q('expr~ 0.5-0.5*cos($v1*6.2831853)', cnt); f = q('rfft~', q('*~', i, w)); re, im = inner(q, f, f[1]); q('outlet~', q('/~ %g' % (size * 1.5), q('*~', q('rifft~', re, im), w))); return q
p = effect('Pitch and spectral', 'every voice on one note, like a machine reading aloud')
a = p('adc~'); rb = lambda q, r, i: (q('expr~ sqrt($v1*$v1+$v2*$v2)', r, i), None); sz = 512; o = [p.sub('robot', fft(p, rb, sz), a[c]) for c in (0, 1)]; lv = p.knobs('level', 0, 3, 1.5); mixed(p, a, p('*~', o[0], lv), p('*~', o[1], lv), 1); ex('Robot voice', p)
p = effect('Pitch and spectral', 'lets only the strongest partials through; turn it up and music becomes glass')
a = p('adc~')
def gt(q, r, i): m = q('expr~ sqrt($v1*$v1+$v2*$v2)>$v3', r, i, q('sig~', q.knob('threshold', 0.2, 200, 12, 'log'))); return q('*~', r, m), q('*~', i, m)
o = [p.sub('gate', fft(p, gt), a[c]) for c in (0, 1)]; mixed(p, a, o[0], o[1], 1); ex('Spectral gate', p)
p = effect('Pitch and spectral', 'smears sound into a still cloud. Hold keeps the cloud where it is')
a = p('adc~')
def cl(k):
    def f(q, r, i):
        q('table $0-m%d 1024' % k); old = q('tabreceive~ $0-m%d' % k); dc = q('sig~', q.knob('smear', 0.5, 0.995, 0.93)); hd = q('sig~', q.knob('hold', 0, 1, 0, 'int')); m = q('expr~ if($v4>0.5,$v3,max($v3*$v5,sqrt($v1*$v1+$v2*$v2)))', r, i, old, hd, dc); q('tabsend~ $0-m%d' % k, m); an = q('*~ 3.14159', q('noise~')); return q('expr~ $v1*cos($v2)', m, an), q('expr~ $v1*sin($v2)', m, an)
    return f
o = [p.sub('cloud%d' % c, fft(p, cl(c)), a[c]) for c in (0, 1)]; mixed(p, a, o[0], o[1], 0.6); ex('Frozen cloud', p)

p = Patch('One grain: it waits, picks a place in the recording, and fades in and out. $1 is its number, $2 the patch it belongs to.')
sp = p('r $2-rate'); ph = p('phasor~', p('* 1', sp)); st = p('loadbang'); p.wire(p('expr fmod($1*0.137,1)', st), ph, 1); nz = p('samphold~', p('noise~'), ph); pn = p('samphold~', p('noise~'), ph); pos = p('r~ $2-pos'); spr = p('r~ $2-spray'); ra = p('r~ $2-ratio'); rt = p('sig~', sp)
t = p('expr~ 5+$v1+abs($v2)*$v3+max(0,$v4-1)*1000/max(0.5,$v6)+(1-$v4)*$v5*1000/max(0.5,$v6)', pos, nz, spr, ra, ph, rt); g = p('*~', p('delread4~ $2-buf', t), p('expr~ 0.5-0.5*cos($v1*6.2831853)', ph)); p('outlet~', p('expr~ $v1*sqrt(0.5+$v2*0.5)', g, pn)); p('outlet~', p('expr~ $v1*sqrt(0.5-$v2*0.5)', g, pn)); voice('grain', p)
p = effect('Granular', 'takes the last moments apart and scatters them')
a = p('adc~'); inn = p('*~ 0.7', [a, a[1]]); fb = p.knobs('feedback', 0, 0.9, 0.25); p('s $0-rate', p.knob('grains', 1, 40, 9, 'log', 'Hz')); p('s~ $0-pos', p.knobs('delay', 0, 1500, 60, 'ms')); p('s~ $0-spray', p.knobs('scatter', 0, 1500, 300, 'ms')); st = p.knobs('pitch', -24, 24, 0, 'st'); p('s~ $0-ratio', p('expr~ pow(2,$v1/12)', st)); c = p('clone voice-grain 10 $0'); l = p('*~ 0.45', c); r = p('*~ 0.45', c[1]); p('delwrite~ $0-buf 7000', p('expr~ tanh($v1+($v2+$v3)*$v4)', inn, l, r, fb)); mixed(p, a, l, r, 0.6); ex('Grain cloud', p)
p = effect('Granular', 'now and then grabs the last bit and repeats it, in time with the song')
a = p('adc~'); ch = p.knob('chance', 0, 100, 35, '%'); sl = p.knob('slices', 1, 16, 4, 'int'); ck = p('tl-clock 1'); rn = p('random 100', ck); on = p('expr $f1<$f2', rn, ch); bpm = p('r tl-bpm'); ms = p('expr max(2,60000/max(20,$f2)/$f1)', sl, bpm); g = p('line~', p('pack f 3', on)); dl = p('sig~', ms); o = []
for c in (0, 1): rd = p('delread4~ $0-r%d' % c, dl); y = p('expr~ $v1*(1-$v3)+$v2*$v3', a[c], rd, g); p('delwrite~ $0-r%d 3000' % c, y); o.append(y)
p('dac~', *o); ex('Beat repeat', p)

p = effect('Modulation', 'three slightly late copies that drift: wide and soft')
a = p('adc~'); sp = p.knob('speed', 0.05, 6, 0.5, 'log', 'Hz'); dp = p.knobs('depth', 0, 8, 3, 'ms'); o = [[], []]; ph = p('phasor~', sp)
for c in (0, 1):
    p('delwrite~ $0-h%d 60' % c, a[c])
    for k in range(3): o[c].append(p('delread4~ $0-h%d' % c, p('expr~ %g+$v2*(1+sin(6.2831853*($v1+%g)))' % (9 + 4 * k, k / 3 + c * 0.17), ph, dp)))
mixed(p, a, p('*~ 0.5', o[0]), p('*~ 0.5', o[1]), 0.5); ex('Chorus', p)
p = effect('Modulation', 'a jet passing over: one very short delay, moving, fed back')
a = p('adc~'); sp = p.knob('speed', 0.02, 5, 0.15, 'log', 'Hz'); dp = p.knobs('depth', 0, 6, 3.5, 'ms'); fb = p.knobs('feedback', -0.95, 0.95, 0.7); ph = p('phasor~', sp); o = []
for c in (0, 1): rd = p('delread4~ $0-f%d' % c, p('expr~ 1.6+$v2*(0.5+0.5*sin(6.2831853*($v1+%g)))' % (c * 0.25), ph, dp)); p('delwrite~ $0-f%d 20' % c, p('expr~ tanh($v1+$v2*$v3)', a[c], rd, fb)); o.append(rd)
mixed(p, a, o[0], o[1], 0.5); ex('Flanger', p)
p = effect('Modulation', 'six all-pass filters sweep notches through the sound')
a = p('adc~'); sp = p.knob('speed', 0.02, 8, 0.35, 'log', 'Hz'); lo = p.knobs('from', 100, 1000, 250, 'log', 'Hz'); wd = p.knobs('width', 0, 5, 3, 'oct'); fb = p.knobs('feedback', 0, 0.9, 0.4); ph = p('phasor~', sp); o = []
for c in (0, 1):
    co = p('expr~ 1-min(1.9,6.2831853*$v2*pow(2,$v3*(0.5+0.5*sin(6.2831853*($v1+%g))))/44100)' % (c * 0.2), ph, lo, wd); x = p('+~', a[c], p('*~', p('delread~ $0-p%d 0' % c), fb))
    for k in range(6): x = p('rpole~', p('rzero_rev~', x, co), co)
    x = p('hip~ 10', x); p('delwrite~ $0-p%d 20' % c, x); o.append(x)
mixed(p, a, o[0], o[1], 0.5); ex('Phaser', p)
p = effect('Modulation', 'louder and softer, or from side to side')
a = p('adc~'); sp = p.knob('speed', 0.1, 20, 4, 'log', 'Hz'); dp = p.knobs('depth', 0, 1, 0.7); pn = p.knobs('sides', 0, 0.5, 0.5); sh = p.knobs('edge', 1, 20, 1, 'log'); ph = p('phasor~', sp); p('dac~', p('*~', a, p('expr~ 1-$v2*(0.5+0.5*tanh($v3*sin(6.2831853*$v1))/tanh($v3))', ph, dp, sh)), p('*~', a[1], p('expr~ 1-$v2*(0.5+0.5*tanh($v3*sin(6.2831853*($v1+$v4)))/tanh($v3))', ph, dp, sh, pn))); ex('Tremolo and pan', p)

p = effect('Gates', 'chops the sound into a rhythm that follows the song. Eight patterns')
pats = ('1000100010001000', '1010101010101010', '1011101110111011', '1001001000101000', '1110110111011010', '1101101101101101', '1000001000100100', '1111011101110101'); a = p('adc~'); pt = p.knob('pattern', 1, 8, 3, 'int'); s = p('sel ' + ' '.join(map(str, range(1, 9))), pt); pv = [p.msg(str(int(x[::-1], 2)), s[k]) for k, x in enumerate(pats)]; dp = p.knobs('depth', 0, 1, 1); sm = p.knob('smooth', 1, 60, 5, 'ms'); ck = p('tl-clock 4'); b = p('expr (int($f2)>>(int($f1)%16))&1', ck, pv); st = p.msg('1', p('sel 0', p('r tl-playing'))); g = p('line~', p('pack f 5', [b, st], sm)); m = p('expr~ 1-$v2*(1-$v1)', g, dp); p('dac~', p('*~', a, m), p('*~', a[1], m)); ex('Rhythm gate', p)
p = effect('Gates', 'ducks on every beat, as if a kick drum pushed it down')
a = p('adc~'); dp = p.knobs('depth', 0, 1, 0.8); up = p.knob('recover', 40, 900, 260, 'ms'); cv = p.knobs('curve', 0.3, 4, 1.5); b = p('tl-clock 1'); v = p('vline~', p.msg('1 4, 0 $1 4', p('f 260', b, up))); m = p('expr~ 1-$v2*pow($v1,$v3)', v, dp, cv); p('dac~', p('*~', a, m), p('*~', a[1], m)); ex('Pump', p)
p = effect('Gates', 'silence below the threshold, for hum and hiss')
a = p('adc~'); th = p.knob('threshold', -80, 0, -45, 'dB'); hd = p.knob('hold', 1, 500, 60, 'ms'); rl = p.knob('release', 5, 1000, 120, 'ms'); e = p('env~ 256 64', p('+~', a, a[1])); op = p('expr $f1-100>$f2', e, th); ch = p('change', op); s = p('sel 1 0', ch); dl = p('delay 60', s[1], hd); p.wire(p.msg('stop', s), dl); g = p('line~', [p.msg('1 3', s), p.msg('0 $1', p('f 120', dl, rl))]); p('dac~', p('*~', a, g), p('*~', a[1], g)); ex('Noise gate', p)

# ---------------------------------------------------------------- instruments
def out(p, x, *more): p('dac~', x, *(more or [x]))
p = inst('Basses', 'a squelching bass box: saw or square into a filter that shuts by itself. Loud notes open it further')
gl = p.knob('glide', 1, 300, 25, 'log', 'ms'); f, v, _ = mono(p, gl); sq = p.knobs('square', 0, 1, 0); cut = p.knobs('cutoff', 60, 4000, 350, 'log', 'Hz'); res = p.knobs('resonance', 0, 3.9, 2.8); am = p.knobs('envelope', 0, 5, 3, 'oct'); dc = p.knob('decay', 30, 1500, 220, 'log', 'ms'); dr = p.knobs('drive', 0.5, 6, 1.5)
ph = p('phasor~', f); osc = p('expr~ ($v1*2-1)*(1-$v2)+(if($v1>0.5,1,-1))*$v2*0.8', ph, sq); e = env(p, v, 1, dc, 0, 60); fl = p('bob~', p('*~ 0.7', osc), p('expr~ min(14000,$v1*pow(2,$v2*$v3))', cut, e, am), res); amp = env(p, v, 2, 900, 0.7, 40); out(p, p('expr~ tanh($v1*$v2*$v3*1.6)*0.5', fl, amp, dr)); ex('Acid bass', p)
p = inst('Basses', 'nothing but weight: a sine with a little warmth and a knock at the start')
gl = p.knob('glide', 1, 300, 15, 'log', 'ms'); f, v, _ = mono(p, gl); kn = p.knobs('knock', 0, 4, 1, 'oct'); w = p.knobs('warmth', 0.2, 8, 1.5, 'log'); rl = p.knob('release', 10, 1500, 90, 'log', 'ms'); pe = env(p, v, 0, 45, 0, 30); o = p('osc~', p('expr~ $v1*pow(2,$v2*$v3)', f, pe, kn)); out(p, p('*~', p('expr~ tanh($v1*$v2)/pow($v2,0.3)*0.7', o, w), env(p, v, 4, 700, 0.85, rl))); ex('Sub bass', p)
p = inst('Basses', 'detuned saws that beat against each other, dark and moving')
f, v, _ = mono(p, p.knob('glide', 1, 400, 30, 'log', 'ms')); dt = p.knobs('detune', 0, 60, 18, 'cents'); cut = p.knobs('cutoff', 80, 8000, 900, 'log', 'Hz'); mv = p.knobs('movement', 0, 2, 0.7, 'oct'); sp = p.knob('speed', 0.05, 8, 0.4, 'log', 'Hz'); sub = p.knobs('sub', 0, 1, 0.6)
saw = lambda k: p('expr~ $v1*2-1', p('phasor~', p('expr~ $v1*pow(2,$v2*%g/1200)' % k, f, dt))); c = p('expr~ min(12000,$v1*pow(2,$v2*$v3))', cut, p('osc~', sp), mv); e = env(p, v, 4, 400, 0.9, 120); l = p('bob~', p('*~ 0.4', [saw(-1), saw(0.6)]), c); r = p('bob~', p('*~ 0.4', [saw(1), saw(-0.7)]), c); sb = p('*~', p('osc~', p('*~ 0.5', f)), sub); fin = lambda x: p('expr~ tanh(($v1*1.4+$v2*0.6)*$v3)*0.6', x, sb, e); out(p, fin(l), fin(r)); ex('Reese bass', p)
p = inst('Basses', 'two sines, one bending the other: from a finger to a growl')
f, v, _ = mono(p, p.knob('glide', 1, 300, 5, 'log', 'ms')); rt = p.knob('ratio', 0.5, 8, 2); ix = p.knobs('growl', 0, 8, 2.5); dc = p.knob('decay', 30, 2000, 350, 'log', 'ms'); fb = p.knobs('grit', 0, 1, 0.15); m = p('osc~', p('*~', f, p('sig~', rt))); m2 = p('expr~ $v1*(1-$v2)+tanh($v1*6)*$v2', m, fb); i = p('*~', p('+~ 0.15', env(p, v, 1, dc, 0.15, 80)), ix); c = p('cos~', p('+~', p('phasor~', f), p('*~ 0.159', p('*~', m2, i)))); out(p, p('*~ 0.6', p('*~', c, env(p, v, 2, 900, 0.6, 70)))); ex('FM bass', p)

p = Patch('One note of the big saw: seven of them, spread apart'); n, v = voicein(p); f = p('sig~', p('mtof', n)); dt = p('r~ $2-det'); o = [[], []]
for k in range(7): o[k % 2 if k else 0].append(p('phasor~', p('expr~ $v1*pow(2,$v2*%g/1200)' % ((k - 3) / 3.0 * (1 + 0.07 * k)), f, dt)))
o[1].append((o[0][0])); e = env(p, v, p('r $2-att'), 300, 0.8, p('r $2-rel')); cu = p('expr~ min(15000,$v1*(0.6+$v2*0.8))', p('r~ $2-cut'), e); co = p('expr~ exp(-6.2831853*$v1/48000)', cu)
for x in o: y = p('hip~ 60', p('*~ 0.25', x)); y = p('rpole~', p('expr~ $v1*(1-$v2)', y, co), co); y = p('rpole~', p('expr~ $v1*(1-$v2)', y, co), co); p('outlet~', p('*~', y, e))
voice('supersaw', p)
p = inst('Leads', 'seven saws on every note, wide and bright')
p('s~ $0-det', p.knobs('detune', 0, 60, 16, 'cents')); p('s~ $0-cut', p.knobs('cutoff', 200, 14000, 7000, 'log', 'Hz')); p('s $0-att', p.knob('attack', 1, 1500, 5, 'log', 'ms')); p('s $0-rel', p.knob('release', 10, 3000, 180, 'log', 'ms')); c = poly(p, 'voice-supersaw', 6, '$0'); lv = p.knobs('level', 0, 1.5, 0.7); out(p, p('*~', c, lv), p('*~', c[1], lv)); ex('Supersaw', p)
p = inst('Leads', 'a hollow square whose vibrato comes in late, for tunes')
f, v, _ = mono(p, p.knob('glide', 1, 400, 40, 'log', 'ms')); vb = p.knobs('vibrato', 0, 1, 0.25, 'st'); sp = p.knob('speed', 2, 9, 5.5, 'Hz'); w = p.knobs('width', 0.05, 0.5, 0.42); dly = env(p, v, 700, 10, 1, 60); vf = p('expr~ $v1*pow(2,$v2*$v3*$v4*2/12)', f, p('osc~', sp), dly, vb); ph = p('phasor~', vf); s = p('expr~ if($v1<$v2,1,-1)', ph, w); br = p.knob('brightness', 500, 12000, 3500, 'log', 'Hz'); o = p('hip~ 30', p('lop~', p('lop~', s, br), br)); out(p, p('*~ 0.4', p('*~', o, env(p, v, 6, 200, 0.8, p.knob('release', 10, 1500, 90, 'log', 'ms'))))); ex('Square lead', p)
p = inst('Leads', 'one wave forced to restart by another: it tears as it opens')
f, v, _ = mono(p, p.knob('glide', 1, 400, 20, 'log', 'ms')); rt = p.knobs('sync', 1, 8, 2); en = p.knobs('envelope', 0, 6, 2.5); dc = p.knob('decay', 30, 2500, 500, 'log', 'ms'); ph = p('phasor~', f); r = p('expr~ $v1+$v2*$v3', rt, env(p, v, 3, dc, 0, 100), en); s = p('expr~ (fmod($v1*$v2,1)*2-1)*(1-pow($v1,12))', ph, r); out(p, p('*~ 0.4', p('*~', p('hip~ 40', p('lop~ 9000', s)), env(p, v, 3, 300, 0.75, 90)))); ex('Sync lead', p)

p = Patch('One note of the soft pad'); n, v = voicein(p); f = p('sig~', p('mtof', n)); lf = p('osc~', p('expr 0.13+$1*0.031', p('loadbang'))); a = p('expr~ $v1*2-1', p('phasor~', p('expr~ $v1*(1+$v2*0.003)', f, lf))); b = p('expr~ if($v1<0.5+$v2*0.2,1,-1)', p('phasor~', p('*~ 1.004', f)), lf); e = env(p, v, p('r $2-att'), 800, 0.8, p('r $2-rel')); c = p('expr~ min(12000,$v1*(0.5+$v2)*(1+$v3*0.25))', p('r~ $2-cut'), e, lf)
q = p.msg('1.5', p('loadbang')); l = p('vcf~', p('*~ 0.2', [a, b]), c, q); r = p('vcf~', p('*~ 0.2', [b, p('*~ -1', a)]), c, q); p('outlet~', p('*~', l[1], e)); p('outlet~', p('*~', r[1], e)); voice('softpad', p)
p = inst('Pads', 'slow, warm strings of an old synthesizer')
p('s~ $0-cut', p.knobs('cutoff', 150, 8000, 1400, 'log', 'Hz')); p('s $0-att', p.knob('attack', 5, 5000, 700, 'log', 'ms')); p('s $0-rel', p.knob('release', 20, 8000, 1500, 'log', 'ms')); c = poly(p, 'voice-softpad', 8, '$0'); w = p.knobs('space', 0, 0.6, 0.2); rv = p('rev3~ 100 88 2500 30', c, c[1]); lv = p('*~ 0.8', c); p('dac~', p('+~', lv, p('*~', rv, w)), p('+~', p('*~ 0.8', c[1]), p('*~', rv[1], w))); ex('Soft pad', p)
p = Patch('One note of glass: sines a little off the harmonics'); n, v = voicein(p); f = p('sig~', p('mtof', n)); e = env(p, v, p('r $2-att'), 1500, 0.6, p('r $2-rel')); ix = p('r~ $2-ix'); lf = p('osc~', p('expr 0.07+$1*0.023', p('loadbang'))); m = p('*~', p('osc~', p('*~ 3.007', f)), p('expr~ $v1*$v2*(1+0.6*$v3)', ix, e, lf)); ph = p('phasor~', f); a = p('cos~', p('+~', ph, p('*~ 0.159', m))); b = p('cos~', p('+~', p('phasor~', p('*~ 2.003', f)), p('*~ -0.1', m))); p('outlet~', p('*~', p('+~', a, p('*~ 0.3', b)), p('*~ 0.22', e))); p('outlet~', p('*~', p('+~', a, p('*~ -0.3', b)), p('*~ 0.22', e))); voice('glass', p)
p = inst('Pads', 'cold and clear, like a finger on the rim of a glass')
p('s~ $0-ix', p.knobs('shine', 0, 6, 1.6)); p('s $0-att', p.knob('attack', 5, 5000, 400, 'log', 'ms')); p('s $0-rel', p.knob('release', 20, 9000, 2200, 'log', 'ms')); c = poly(p, 'voice-glass', 8, '$0'); w = p.knobs('space', 0, 0.8, 0.3); rv = p('rev3~ 100 92 5000 15', c, c[1]); p('dac~', p('+~', c, p('*~', rv, w)), p('+~', c[1], p('*~', rv[1], w))); ex('Glass pad', p)
p = Patch('One singer: a buzz with breath, before the mouth'); n, v = voicein(p); f = p('mtof', n); vb = p('osc~', p('expr 4.8+$1*0.13', p('loadbang'))); e = env(p, v, p('r $2-att'), 500, 0.9, p('r $2-rel')); ph = p('phasor~', p('expr~ $v1*(1.001+$v2*0.006*$v3)', p('sig~', f), vb, e)); b = p('expr~ pow(1-$v1,6)-0.143+$v2*$v3*0.4', ph, p('noise~'), p('r~ $2-air')); p('outlet~', p('*~ 0.5', p('*~', b, e))); voice('singer', p)
p = inst('Pads', 'a choir that can change its vowel while it holds')
p('s~ $0-air', p.knobs('breath', 0, 1, 0.15)); p('s $0-att', p.knob('attack', 5, 3000, 250, 'log', 'ms')); p('s $0-rel', p.knob('release', 20, 5000, 700, 'log', 'ms')); vw = p.knob('vowel', 0, 4, 0.3); c = poly(p, 'voice-singer', 8, '$0'); o = []
for k, f in enumerate(F): o.append(p('*~ %g' % (3, 1.8, 0.8)[k], p('vcf~', c, p('line~', p('pack f 60', p(lin(f), vw))), p.msg('9', p('loadbang')))))
s = p('*~ 0.5', o); rv = p('rev3~ 100 86 3000 25', s, s); w = p.knobs('space', 0, 0.8, 0.35); p('dac~', p('+~', s, p('*~', rv, w)), p('+~', s, p('*~', rv[1], w))); ex('Choir', p)

p = Patch('One string: a burst of noise runs round a delay as long as the note, and loses its edge on the way.', 'The small block lets it reach high notes.'); p('block~ 16'); n, v = voicein(p); t = p('t b b f', n); m = p('expr 1000/mtof($f1)', t[2]); on = p('moses 0.5', p('f', t, v)); g = p('/ 127', on[1])
nz = p('lop~', p('*~', p('noise~'), p('vline~', p.msg('$1, 0 0 $2', p('pack f 10', g, m)))), p('r $2-pick')); damp = p('line~', [p.msg('0.9 20', on), p('expr pow(0.001,$f2/1000/max(0.05,$f3))', p('t b', on[1]), m, p('r $2-ring'))])
rd = p('delread4~ $0-s', p('sig~', p('expr max(0.4,$f1-159/$f2+0.021)', m, p('r $2-bright')))); lp = p('lop~', rd, p('r $2-bright')); p('delwrite~ $0-s 60', p('+~', nz, p('*~', lp, damp))); p('outlet~', p('hip~ 30', rd)); voice('string', p)
p = inst('Plucks', 'a plucked string made from a burst of noise in a very short echo')
p('s $0-pick', p.knob('pick', 500, 14000, 6000, 'log', 'Hz')); p('s $0-bright', p.knob('brightness', 1500, 18000, 9000, 'log', 'Hz')); p('s $0-ring', p.knob('ring', 0.2, 8, 3, 'log', 's')); c = poly(p, 'voice-string', 8, '$0'); lv = p.knobs('level', 0, 2, 0.9); x = p('*~', c, lv); p('delwrite~ $0-w 30', x); w = p.knobs('width', 0, 1, 0.3); d = p('*~', p('delread~ $0-w 11'), w); out(p, p('+~', x, d), p('-~', x, d)); ex('Plucked string', p)
p = Patch('One bell'); n, v = voicein(p); f = p('sig~', p('mtof', n)); t = p('r $2-ring'); e = env(p, v, 1, t, 0, 400); e2 = env(p, v, 0, p('* 0.35', t), 0, 200); m = p('*~', p('osc~', p('*~', f, p('r~ $2-ratio'))), p('*~', e2, p('r~ $2-ix'))); c = p('cos~', p('+~', p('phasor~', f), p('*~ 0.159', m))); p('outlet~', p('*~ 0.35', p('*~', c, p('*~', e, e)))); voice('bell', p)
p = inst('Plucks', 'bells, chimes and gongs, by the ratio of two sines')
p('s~ $0-ratio', p.knobs('ratio', 0.5, 9, 3.53)); p('s~ $0-ix', p.knobs('metal', 0, 10, 3)); p('s $0-ring', p.knob('ring', 100, 9000, 2600, 'log', 'ms')); c = poly(p, 'voice-bell', 10, '$0'); out(p, c); ex('Bells', p)
p = Patch('One tine: a small hammer sine on top of a pure tone'); n, v = voicein(p); f = p('sig~', p('mtof', n)); e = env(p, v, 1, 2600, 0, 140); h = env(p, v, 0, 180, 0, 60); vel = p('sig~', p('/ 127', p('moses 1', v)[1])); m = p('*~', p('osc~', p('*~ 14', f)), p('expr~ $v1*$v2*0.35', h, p('r~ $2-tine'))); m1 = p('*~', p('osc~', f), p('expr~ $v1*$v2*$v3*1.6', e, p('r~ $2-bark'), vel)); c = p('cos~', p('+~', p('phasor~', f), p('*~ 0.159', p('+~', m, m1)))); p('outlet~', p('*~ 0.4', p('*~', c, e))); voice('tine', p)
p = inst('Plucks', 'an electric piano: soft when you are, barking when you dig in')
p('s~ $0-tine', p.knobs('tine', 0, 3, 1)); p('s~ $0-bark', p.knobs('bark', 0, 3, 1)); c = poly(p, 'voice-tine', 10, '$0'); sp = p.knob('tremolo_speed', 0.5, 10, 4.5, 'Hz'); dp = p.knobs('tremolo', 0, 0.8, 0.25); o = p('osc~', sp); out(p, p('expr~ $v1*(1-$v3*(0.5+0.5*$v2))', c, o, dp), p('expr~ $v1*(1-$v3*(0.5-0.5*$v2))', c, o, dp)); ex('Electric piano', p)

p = inst('Drums', 'a deep kick with a long boom. Notes tune it: C3 is as it comes')
nt = p('notein'); st = p('stripnote', nt, nt[1]); vel = p('t b f', st[1]); f = p.knob('tune', 30, 90, 46, 'log', 'Hz'); nn = p('expr $f2*pow(2,($f1-48)/12)', st, f); p.notes += ('It rings to its end, however short the note is',); fz = p('sig~', nn); dc = p.knob('decay', 60, 2500, 600, 'log', 'ms'); pt = p.knobs('punch', 0, 6, 3, 'oct'); cl = p.knobs('click', 0, 1, 0.3); dr = p.knobs('drive', 0.5, 8, 1.5, 'log')
amp = p('/ 127', st[1]); e = p('vline~', p.msg('$1, 0 $2', p('pack f 600', amp, dc))); pe = p('vline~', p.msg('1, 0 60', vel)); ph = p('osc~', p('expr~ $v1*pow(2,$v2*$v2*$v2*$v3)', fz, pe, pt)); c = p('*~', p('hip~ 2000', p('noise~')), p('*~', p('vline~', p.msg('1, 0 6', vel)), cl)); out(p, p('expr~ tanh(($v1+$v4)*$v2*$v2*$v3)*0.8', ph, e, dr, c)); ex('Boom kick', p)
p = inst('Drums', 'a snare: two drum tones under a rattle of wires')
nt = p('notein'); st = p('stripnote', nt, nt[1]); vel = p('t b f', st[1]); amp = p('/ 127', st[1]); tn = p.knobs('tune', 100, 400, 185, 'log', 'Hz'); bd = p.knobs('body', 0, 1, 0.6); sn = p.knobs('wires', 0, 1, 0.7); dc = p.knob('decay', 40, 900, 190, 'log', 'ms'); br = p.knob('brightness', 800, 6000, 1800, 'log', 'Hz'); pe = p('vline~', p.msg('1, 0 25', vel)); fz = p('*~', tn, p('+~ 1', pe)); b = p('*~', p('+~', p('osc~', fz), p('*~ 0.5', p('osc~', p('*~ 1.72', fz)))), p('*~', p('vline~', p.msg('$1, 0 110', amp)), bd)); w = p('vline~', p.msg('$1, 0 $2', p('pack f 190', amp, dc))); nz = p('*~', p('hip~', p('noise~'), br), p('*~', p('*~', w, w), sn)); out(p, p('expr~ tanh($v1+$v2*1.2)*0.7', b, nz)); ex('Snare', p)
p = Patch('Six square waves that do not agree, the way old drum machines make metal'); s = [p('expr~ if($v1<0.5,1,-1)', p('phasor~ %g' % f)) for f in (263, 400, 421, 474, 587, 845)]; p('outlet~', p('*~ 0.17', s)); voice('metal', p)
p = inst('Drums', 'a whole kit on the notes a drum machine uses: 36 kick, 38 snare, 39 clap, 42 closed hat, 45 tom, 46 open hat, 51 bell')
nt = p('notein'); st = p('stripnote', nt, nt[1]); pk = p('pack f f', st, p('/ 127', st[1])); rt = p('route 36 38 39 42 45 46 51', pk); tune = p.knobs('tune', 0.5, 2, 1, 'log'); dc = p.knob('decay', 0.3, 3, 1, 'log'); o = []; metal = p('voice-metal')
def dec(k, ms, pre='$1, 0 $2'): return p('vline~', p.msg(pre, p('pack f %g' % ms, rt[k], p('* %g' % ms, dc))))
e = dec(0, 420); o.append(p('*~ 0.9', p('*~', p('osc~', p('expr~ $v1*47*(1+pow($v2,14)*5)', tune, e)), e)))
e = dec(1, 180); o += [p('*~ 0.4', p('*~', p('osc~', p('*~ 190', tune)), e)), p('*~ 0.5', p('*~', p('hip~ 1500', p('noise~')), p('*~', e, e)))]
e = p('vline~', p.msg('$1, 0 9, $1 0 10, 0 9 10, $1 0 20, 0 160 20', rt[2])); o.append(p('*~ 1.2', p('*~', p('bp~ 1300 2', p('noise~')), e)))
hp = p('hip~ 7000', p('hip~ 7000', metal)); hh = p('+~', hp, p('*~ 0.3', p('hip~ 8000', p('noise~')))); e = dec(3, 60); o.append(p('*~ 0.8', p('*~', hh, e))); op = p('vline~', [p.msg('$1, 0 $2', p('pack f 420', rt[5], p('* 420', dc))), p.msg('0 4', rt[3])]); o.append(p('*~ 0.7', p('*~', hh, p('*~', op, op))))
e = dec(4, 320); o.append(p('*~ 0.7', p('*~', p('osc~', p('expr~ $v1*105*(1+pow($v2,8)*0.8)', tune, e)), e))); e = dec(6, 700); o.append(p('*~ 0.8', p('*~', p('bp~ 3400 3', metal), e))); out(p, p('expr~ tanh($v1*0.9)*0.8', p('*~ 1', o))); ex('Drum machine', p)

p = Patch('One bar of metal or wood: five ringing filters, hit by a short click'); n, v = voicein(p); s = p('moses 1', v); f = p('mtof', n); cl = p('vline~', p.msg('$1, 0 $2', p('pack f 3', p('/ 127', s[1]), p('r $2-hard')))); x = p('*~', cl, p('+~ 0.5', p('*~ 0.5', p('noise~')))); o = []; T = p('r $2-ring')
for k, (r1, r2, g) in enumerate(((1, 1, 1), (2.76, 3.93, 0.6), (5.4, 9.2, 0.35), (8.93, 16.2, 0.2), (13.3, 24, 0.1))):
    ff = p('expr min(14000,$f1*(%g+$f2*%g))' % (r1, r2 - r1), f, p('r $2-wood')); q = p('expr max(2,$f1*$f2*6.2832/6.9*%g)' % (1.0 / (1 + k * 0.5)), ff, T); o.append(p('*~ %g' % (g * 1.0), p('*~', p('bp~', x, ff, q), p('sig~', p('expr sqrt($f1)*0.8', q)))))
p('outlet~', p('*~ 1', o)); voice('bar', p)
p = inst('Physical models', 'struck bars, from marimba to glockenspiel')
p('s $0-wood', p.knob('shape', 0, 1, 1)); p.notes += ('Shape: 0 is a plain metal bar, 1 is a carved one like a marimba',); p('s $0-ring', p.knob('ring', 0.05, 6, 0.9, 'log', 's')); p('s $0-hard', p.knob('mallet', 0.3, 12, 3, 'log', 'ms')); c = poly(p, 'voice-bar', 8, '$0'); lv = p.knobs('level', 0, 4, 1); out(p, p('expr~ tanh($v1*$v2*2.5)*0.8', c, lv)); ex('Struck bar', p)
p = Patch('One pipe: breath goes into a tube that answers. The small block lets it reach high notes.'); p('block~ 16'); n, v = voicein(p); e = env(p, v, p('r $2-att'), 200, 0.9, 120); ms = p('expr max(0.4,500/$f1-159/$f2+0.021)', p('mtof', n), p('r $2-tone')); bore = p('lop~', p('delread4~ $0-b', p('sig~', ms)), p('r $2-tone')); vb = p('+~ 1', p('*~ 0.06', p('osc~ 4.7'))); g = p('*~', e, vb)
p('delwrite~ $0-b 60', p('expr~ tanh(-1.75*sqrt(max(0,$v2))*$v1+$v3*$v2*(0.02+$v4*0.5))', bore, g, p('noise~'), p('r~ $2-air'))); p('outlet~', p('*~ 0.35', p('hip~ 60', p('*~', bore, e)))); voice('pipe', p)
p = inst('Physical models', 'a pipe blown at one end; more breath brings more hiss')
p('s~ $0-air', p.knobs('breath', 0, 1, 0.2)); p('s $0-tone', p.knob('tone', 1500, 14000, 5000, 'log', 'Hz')); p('s $0-att', p.knob('attack', 5, 400, 40, 'log', 'ms')); c = poly(p, 'voice-pipe', 6, '$0'); rv = p('rev3~ 100 80 3000 30', c, c); w = p.knobs('space', 0, 0.8, 0.25); lv = p('*~ 1.2', c); p('dac~', p('+~', lv, p('*~', rv, w)), p('+~', lv, p('*~', rv[1], w))); ex('Blown pipe', p)

p = inst('Generative', 'makes up a tune over the note you hold, a new one every time. Hold a note while the song plays')
nt = p('notein'); st = p('stripnote', nt, nt[1]); ck = p('spigot 0', p('tl-clock 4'), nt[1]); ch = p.knob('density', 0, 100, 60, '%'); go = p('sel 1', p('expr $f1<$f2', p('random 100', p('t b', ck)), ch)); nxt = p('expr max(0,min(14,$f1+$f2-2))', p('random 5', go)); p.wire(p.msg('7', p('loadbang')), nxt, 1); keep = p('f', nxt); p.wire(keep, nxt, 1)
minor = p.knob('minor', 0, 1, 1, 'int'); deg = p('expr int($f1/5)*12+if($f1%5==0,0,if($f1%5==1,if($f2,3,2),if($f1%5==2,if($f2,5,4),if($f1%5==3,7,if($f2,10,9)))))', nxt, minor); add = p('+ 48', deg, st)
mk = p('makenote 100 120', add); pc = p('poly 8 1', mk, mk[1]); pp = p('pack f f f', pc, pc[1], pc[2]); p('s~ $0-ratio', p.knobs('ratio', 0.5, 9, 2)); p('s~ $0-ix', p.knobs('metal', 0, 8, 1.5)); p('s $0-ring', p.knob('ring', 60, 4000, 700, 'log', 'ms')); c = p('clone voice-bell 8 $0', pp); p('delwrite~ $0-e 1200', p('+~', c, p('*~ 0.45', p('delread~ $0-e 360')))); w = p.knobs('echo', 0, 0.8, 0.3); p('dac~', p('+~', c, p('*~', p('delread~ $0-e 360'), w)), p('+~', c, p('*~', p('delread~ $0-e 540'), w))); ex('Tune maker', p)
p = inst('Generative', 'spreads its hits as evenly as they fit, the way many rhythms of the world do. Hold a note while the song plays')
nt = p('notein'); st = p('stripnote', nt, nt[1]); ck = p('spigot 0', p('tl-clock 4'), nt[1]); hits = p.knob('hits', 1, 16, 5, 'int'); steps = p.knob('steps', 2, 16, 8, 'int'); ro = p.knob('turn', 0, 15, 0, 'int'); on = p('sel 1', p('expr (int($f1+$f4)%int($f3))*int($f2)%int($f3)<int($f2)', ck, hits, steps, ro)); f = p('sig~', p('expr mtof($f1)', st)); dc = p.knob('decay', 20, 1200, 160, 'log', 'ms'); e = p('vline~', p.msg('1, 0 $1', p('f 160', on, dc))); nz = p.knobs('noise', 0, 1, 0.2); b = p.knobs('bend', 0, 4, 1.2, 'oct'); o = p('osc~', p('expr~ $v1*pow(2,$v2*$v2*$v3*$v2)', f, e, b)); out(p, p('expr~ tanh(($v1*(1-$v2)+$v3*$v2)*$v4*$v4*1.5)*0.6', o, nz, p('bp~ 4000 1', p('noise~')), e)); ex('Even hits', p)
p = inst('Generative', 'an eight step line over the note you hold; every knob is one step, in semitones')
nt = p('notein'); st = p('stripnote', nt, nt[1]); ck = p('spigot 0', p('tl-clock 4'), nt[1]); k8 = [p.knob('step_%d' % (k + 1), -12, 24, s, 'int', 'st') for k, s in enumerate((0, 0, 12, 0, 3, 7, 0, 10))]; s8 = p('sel 0 1 2 3 4 5 6 7', p('mod 8', ck)); cells = [p('f %d' % s, s8[k], k8[k]) for k, s in enumerate((0, 0, 12, 0, 3, 7, 0, 10))]; t = p('t b f', cells); n = p('+', p('f 36', t, st), t[1]); f = p('line~', p('pack f 8', p('mtof', n))); b = p('t b', n); cut = p.knobs('cutoff', 80, 6000, 500, 'log', 'Hz'); res = p.knobs('resonance', 0, 3.8, 2); ln = p.knob('length', 20, 600, 130, 'log', 'ms'); e = p('vline~', p.msg('1 2, 0 $1 2', p('f 130', b, ln))); w = p('expr~ $v1*2-1', p('phasor~', f)); fl = p('bob~', p('*~ 0.7', w), p('expr~ min(12000,$v1*pow(2,$v2*3))', cut, e), res); out(p, p('expr~ tanh($v1*$v2*2)*0.5', fl, e)); ex('Step line', p)
p = inst('Generative', 'a drone that never settles. Hold a note and wait')
f, v, _ = mono(p, p.knob('glide', 10, 5000, 1500, 'log', 'ms')); mv = p.knobs('movement', 0, 1, 0.5); br = p.knobs('brightness', 200, 8000, 1500, 'log', 'Hz'); e = env(p, v, p.knob('attack', 50, 9000, 2500, 'log', 'ms'), 100, 1, p.knob('release', 100, 9000, 3500, 'log', 'ms')); o = [[], []]
for k, r in enumerate((0.5, 1, 1.5, 2, 3, 4.02)): lf = p('osc~ %g' % (0.031 + k * 0.017)); s = p('expr~ ($v1*2-1)*(1-$v3+$v3*(0.5+0.5*$v2))*%g' % (0.3 / (1 + k * 0.5)), p('phasor~', p('expr~ $v1*%g*(1+$v2*0.002)' % r, f, lf)), lf, mv); o[k % 2].append(s)
c = p('expr~ $v1*pow(2,$v2*$v3)', br, p('osc~ 0.043'), mv); q = p.msg('2', p('loadbang')); l = p('vcf~', p('*~ 1', o[0]), c, q)[1]; r = p('vcf~', p('*~ 1', o[1]), c, q)[1]; l = p('*~ 0.8', p('*~', l, e)); r = p('*~ 0.8', p('*~', r, e)); rv = p('rev3~ 100 93 2500 25', l, r); p('dac~', p('+~', l, p('*~ 0.3', rv)), p('+~', r, p('*~ 0.3', rv[1]))); ex('Drone', p)
p = inst('Generative', 'wind, and rain if you ask for it. A note starts it, and its pitch sets how high it blows')
f, v, _ = mono(p, None); g = p.knobs('gusts', 0, 1, 0.6); rn = p.knobs('rain', 0, 1, 0.2); wh = p.knob('whistle', 1, 40, 12); lf = p('lop~ 0.4', p('*~ 60', p('lop~ 0.7', p('noise~')))); e = env(p, v, 800, 100, 1, 1500); o = [p('vcf~', p('noise~'), p('expr~ max(40,$v1*%g*pow(2,$v2*$v3*2))' % k, f, lf, g), wh) for k in (1, 1.03)]; am = p('expr~ max(0.1,1+$v1*$v2*1.5)*$v3*0.6', lf, g, e); dr = p('expr~ if($v1>0.9985,$v1,0)', p('abs~', p('noise~'))); drops = p('*~', p('bp~ 5200 4', p('*~ 9', dr)), p('*~', rn, e)); p('dac~', p('+~', p('*~', o[0], am), drops), p('+~', p('*~', o[1], am), p('*~', p('bp~ 3900 4', p('*~ 9', p('expr~ if($v1>0.9985,$v1,0)', p('abs~', p('noise~'))))), p('*~', rn, e)))); ex('Weather', p)
