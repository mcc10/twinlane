#!/usr/bin/env python3
"""Makes chuck-manual.zip, ChucK's pages in Twinlane's help window. Give it ChucK's source folder, the output of docs.cpp (see there), and the output of
   TwinlaneTests --ckexamples, which says which examples can be heard inside Twinlane. What each class says about itself, and the examples, are ChucK's own (MIT);
   the pages about the language are Twinlane's."""
import sys, os, re, zipfile
root, dump, heard = sys.argv[1:4]; here = os.path.dirname(os.path.abspath(__file__))
esc = lambda s: re.sub(r'([_*\[\]`])', r'\\\1', s)
ok = {}
for l in open(heard):
    n, how, peak, printed, ms = l[1:].rstrip('\n').rsplit('|', 4); ok[n] = how == 'ok' and (float(peak) > .001 or int(printed) > 0)
skip = {'@array', '@function', 'CKDoc', 'Teabox', 'void', 'auto', 'MidiFileIn', 'OscRecv', 'OscSend', 'OscEvent', 'OscArg'}
cls = {}; now = None
for l in open(dump):
    f = l.rstrip('\n').split('\t')
    if f[0] == 'class': now = cls.setdefault(f[1], dict(parent=f[2], kind=f[3], doc=f[4], ex=[], fn=[], val=[]))
    elif f[0] == 'example': f[1] in now['ex'] or now['ex'].append(f[1])
    elif f[0] == 'func': tuple(f[1:]) in now['fn'] or now['fn'].append(tuple(f[1:]))
    elif f[0] == 'value': now['val'].append(tuple(f[1:]))
kinds = {'sound': 'Sound', 'analysis': 'Analysis of sound', 'event': 'Events and files', 'other': 'Other classes'}
link = lambda n: '[%s](opcodes/%s.md)' % (n, n)
def sentence(d):
    d = re.sub(r'\s+', ' ', d).strip()
    if d.isupper(): d = d.capitalize()
    return esc(d[:1].upper() + d[1:] + ('' if d[-1:] in '.!?)' else '.')) if d else ''
own = {'SndBuf': 'Give it the whole path of a sound file, with / between the folders: `SndBuf b("C:/Samples/kick.wav") => dac;`. `"special:dope"` is a short sound inside ChucK, to try things with. A song keeps the code, not the sound file.',
       'Std': 'Most used: `Std.mtof(60)` turns a note into hertz and `Std.ftom` back, `Std.dbtorms` a level in decibels into one for gain.',
       'WvOut': 'Inside Twinlane it writes nothing, so that a song from someone else can\'t write over your files. Record the track instead.', 'WvOut2': 'Inside Twinlane it writes nothing. See ' + '[WvOut](opcodes/WvOut.md)' + '.'}
pages = {}
for n, c in cls.items():
    if n in skip or n.startswith('@'): continue
    o = ['<!--', 'category: ' + kinds[c['kind']], 'parent: ' + c['parent'], '-->', '# ' + n, '', sentence(c['doc']) or 'A class of ChucK.', '']
    if c['parent'] and c['parent'] not in ('', '@array'):
        up = []; q = c['parent']
        while q in cls and q not in ('Object', '') and len(up) < 6: up.append(q); q = cls[q]['parent']
        if up: o += ['It is a kind of ' + ', which is a kind of '.join(link(u) for u in up) + (', and can do all that they can.' if len(up) > 1 else ', and can do all that it can.'), '']
    if n in own: o += [own[n], '']
    def part(title, rows):
        if not rows: return
        o.extend(['## ' + title, '']); by = {}
        for sig, doc in rows: by.setdefault(doc, []).append(sig)
        for doc, sigs in by.items(): o.extend(['```'] + sigs + ['```', sentence(doc), ''])
    short = lambda s: re.sub(r'\( ', '(', re.sub(r' \)', ')', s)).replace('( )', '()')
    part('Making one', [(short(re.sub(r'^\w+\.', '', s)), d) for k, b, s, d in c['fn'] if k == 'new'])
    part('What it can do', [(short(s.replace(n + '.', '.', 1)), d) for k, b, s, d in c['fn'] if k == 'member'])
    part('Called on the class itself', [(short(s), d) for k, b, s, d in c['fn'] if k == 'static'])
    part('Values', [((t + ' ' + (n if k == 'static' else '') + '.' + v), d) for k, v, t, d in c['val']])
    def fits(e): # it can be heard, stands by itself (no sound files of its own, writes none), isn't endless, and isn't somebody's song
        t = open(os.path.join(root, 'examples', e), errors='replace').read() if ok.get(e) else ''
        return t and t.count('\n') < 130 and not re.search(r'me\.dir|me\.sourceDir|\.wav"|\.aiff?"|WvOut|autoPrefix', t) and e not in ('deep/smb.ck', 'deep/thx.ck')
    ex = [e for e in c['ex'] if fits(e)][:3]
    if ex:
        o += ['## Example' + ('s' if len(ex) > 1 else ''), '']
        for e in ex: o += ['```', open(os.path.join(root, 'examples', e), errors='replace').read().replace('\t', '    ').rstrip().replace('```', ''), '```', '']
    pages[n] = '\n'.join(o)
def lang(name, about, *body):
    o = ['<!--', 'category: The language', '-->', '# ' + name, '', about, '']
    for b in body: o += (['## Example' if '## Example' not in o else '', '```', b[1:].strip('\n'), '```', ''] if b.startswith('\n') else [b, ''])
    pages[name] = '\n'.join(o)
lang('The arrow', 'The arrow `=>` sends what is on its left to what is on its right. It connects sounds, and it puts values into variables.',
 'Between sound generators it is a cable: `SinOsc s => LPF f => dac;` runs a sine through a filter to the output. `=<` takes the cable out again. `=^` sends sound to an analysis, `@=>` hands over a whole array or object.',
 'With values it reads from left to right: `440 => s.freq;` sets the frequency. `+=>`, `-=>`, `*=>` and `/=>` change a variable: `2 *=> x;` doubles x.', '''
SawOsc s => LPF f => Gain g => dac;
0.3 => g.gain;  110 => s.freq;  3 => f.Q;
200 => float cut;
repeat (12) { cut => f.freq;  1.3 *=> cut;  200::ms => now; }
''')
lang('Time', 'Nothing sounds until time passes. `1::second => now;` waits a second, to the sample, and that is when you hear what you set up.',
 'A length of time is a number, two colons and a unit: `samp`, `ms`, `second`, `minute`, `hour`, `day` or `week`. Its type is `dur`. A point in time is a `time`, and `now` is the present one. `later - now` is a `dur`; `(now - start) / ms` is a number.',
 'A loop that never lets time pass would hold up everything. Twinlane stops it and tells you.',
 'To keep to the song, use `TL.beat() => now;` or `TL.sync(1);`. See ' + link('TL') + '.', '''
SinOsc s => dac;  0.3 => s.gain;
now + 3::second => time end;
while (now < end) { Math.random2 (40, 80) => Std.mtof => s.freq;  100::ms => now; }
''')
lang('Shreds', 'A shred is a piece of the program that runs beside the others, each with its own sense of time. `spork ~ play();` starts one.',
 'It ends when its function does, or when the shred that started it ends. So keep that one alive: `while (true) 1::second => now;`. `me` is the shred you are in; `me.yield();` lets the others go first. `spork ~ play() @=> Shred s;` keeps hold of it, and `s.exit();` ends it.', '''
fun void line (float hz, dur every)
{
    TriOsc t => ADSR e => dac;  0.2 => t.gain;  hz => t.freq;  e.set (2::ms, 80::ms, 0, 1::ms);
    while (true) { e.keyOn();  every => now; }
}
spork ~ line (220, 300::ms);
spork ~ line (330, 400::ms);
spork ~ line (495, 500::ms);
6::second => now;
''')
lang('Arrays', 'A row of values of one kind: `[0, 3, 7] @=> int chord[];` or, empty, `float x[8];`. The first is number 0.',
 '`x.size()` is how many there are, `x << 5;` puts one at the end, `x.popBack();` takes it off. `x["name"]` looks one up by a word. An array handed over with `@=>` is the same array, not a copy; `x.dup()` makes a copy.',
 '`for (int n : chord)` goes through them. `Pluck` below makes three generators at once.', '''
[0, 3, 7, 10] @=> int chord[];
StifKarp s[4];  for (auto x : s) { x => dac;  0.4 => x.gain; }
for (int i; i < 24; i++) { Std.mtof (48 + chord[i % 4] + 12 * (i % 3)) => s[i % 4].freq;  0.7 => s[i % 4].noteOn;  150::ms => now; }
'''.replace('`Pluck`', '')); pages['Arrays'] = pages['Arrays'].replace(' `Pluck` below makes three generators at once.', ' `StifKarp s[4];` makes four generators at once.')
lang('Ifs and loops', 'How a program chooses and repeats. It looks as in C, Java or Processing.',
 '`if (x > 3) ... else ...` chooses. `while (x)`, `until (x)`, `repeat (8)` and `for (int i; i < 8; i++)` repeat; `break;` leaves and `continue;` goes on to the next round. `a ? b : c` is b when a is true, otherwise c.',
 '`==` asks whether two things are equal, `&&` is and, `||` is or, `!` is not. `maybe` is true half of the time.', '''
Impulse i => ResonZ r => dac;  40 => r.Q;  20 => r.gain;
for (int n; n < 32; n++)
{
    if (n % 8 == 0) 200 => r.freq;  else if (maybe) 900 => r.freq;  else 1600 => r.freq;
    1 => i.next;  125::ms => now;
}
''')
lang('Functions', '`fun` names a piece of code so that you can use it again: `fun float twice (float x) { return 2 * x; }`. `void` means that nothing comes back.',
 'Two calls that mean the same: `twice (3)` and `3 => twice`. Functions with the same name may take different things.', '''
fun void pluck (int key, dur length) { Mandolin m => dac;  key => Std.mtof => m.freq;  0.8 => m.pluck;  length => now; }
[57, 60, 64, 69] @=> int keys[];
for (int k : keys) pluck (k, 250::ms);
pluck (57, 2::second);
''')
lang('Events', 'An event lets one shred wait for another. `e => now;` waits; `e.signal();` wakes the first one waiting, `e.broadcast();` wakes them all.',
 'In an instrument of yours, `off` is one: `off => now;` waits until the key is let go. `now + 1::second => now;` and an event cannot be waited for together, so spork one of them.', '''
Event go;
fun void wait (float hz) { SinOsc s => dac;  0 => s.gain;  hz => s.freq;  while (true) { go => now;  0.2 => s.gain;  150::ms => now;  0 => s.gain; } }
spork ~ wait (440);  spork ~ wait (554);  spork ~ wait (659);
repeat (6) { 600::ms => now;  go.broadcast(); }
''')
lang('Numbers and words', 'The kinds of value: `int` is a whole number, `float` has decimals, `string` is text, `dur` and `time` are for ' + link('Time') + ', `complex`, `polar`, `vec2`, `vec3` and `vec4` hold several numbers.',
 '`3 => int x;` makes one and `int x;` starts it at 0. `x $ float` makes it another kind. `7 / 2` is 3, because both are whole; `7.0 / 2` is 3.5.',
 '`<<< x, "is x" >>>;` prints. ' + link('Math') + ' has the sums and the dice, ' + link('Std') + ' turns notes into hertz and decibels into levels.', '''
60 => int key;  Std.mtof (key) => float hz;
<<< "Key", key, "is", hz, "hertz" >>>;
SinOsc s => dac;  0.3 => s.gain;  hz => s.freq;  1::second => now;
''')
lang('Classes', 'A class is a kind of thing of your own, with values and functions inside. `extends Chugraph` makes it something you can put in a chain of sound.',
 'Its function with the name of the class runs when one is made. `static` things belong to the class itself. `inlet` and `outlet` are the two ends of a Chugraph.', '''
class Echo extends Chugraph
{
    inlet => outlet;  inlet => Delay d => Gain back => d;  d => outlet;
    fun void Echo (dur t) { t => d.max => d.delay;  0.6 => back.gain; }
}
Rhodey r => Echo e(300::ms) => dac;
[60, 67, 63, 70] @=> int k[];
for (int n : k) { n => Std.mtof => r.freq;  0.7 => r.noteOn;  600::ms => now; }
2::second => now;
''')
lang('TL', 'Twinlane\'s own part: the time of the song, and values shared with other blocks. It is there in effects, instruments, code blocks and the terminal.',
 '```\nTL.beat()\nTL.bar()\n```', 'How long a beat or a bar of the song is. `TL.beat() / 4 => now;` waits a sixteenth.',
 '```\nTL.sync(float beats)\n```', 'Waits for the next beat of the song, or the next multiple of what you give: `TL.sync(4);` for the next bar, `TL.sync(0.25);` for the next sixteenth.',
 '```\nTL.at()\nTL.bpm()\nTL.on()\n```', 'Where the song is, in beats; its tempo; and 1 while it plays.',
 '```\nTL.send(string name, float value)\nTL.get(string name, float otherwise)\n```', 'Sets a value that any block can read, in any language, and reads one. `otherwise` is what you get while nobody has sent it.',
 '**A slider:** `800 => global float cutoff; // cutoff 50 12000 exp Hz`. The comment gives the lowest, the highest, how it moves and the unit. For choices: `// shape: sine, saw`.',
 '**An instrument:** write `fun void note (int key, float velocity, Event off)`. It is started for every note, each beside the others. `off => now;` waits until the key is let go.',
 '**An effect:** the sound comes from `adc.left` and `adc.right`, and goes to `dac.left` and `dac.right`. End it with `while (true) 1::second => now;`.', '''
fun void note (int key, float velocity, Event off)
{
    SawOsc s => LPF f => ADSR e => dac;  Std.mtof (key) => s.freq;  0.3 * velocity => s.gain;
    1800 => f.freq;  2 => f.Q;  e.set (5::ms, 100::ms, 0.6, 300::ms);
    e.keyOn();  off => now;  e.keyOff();  300::ms => now;
}
''')
pages = {re.sub(r'[^\w ]', '', n): p for n, p in pages.items()}
z = zipfile.ZipFile(os.path.join(here, 'chuck-manual.zip'), 'w', zipfile.ZIP_DEFLATED, compresslevel=9)
def put(n, t): i = zipfile.ZipInfo(n, (2026, 1, 1, 0, 0, 0)); i.compress_type = zipfile.ZIP_DEFLATED; z.writestr(i, t)
for n in sorted(pages): put('pages/' + n + '.md', pages[n])
z.close(); print(len(pages), 'pages,', sum('## Example' in p for p in pages.values()), 'with examples,', os.path.getsize(os.path.join(here, 'chuck-manual.zip')) // 1024, 'KB')
