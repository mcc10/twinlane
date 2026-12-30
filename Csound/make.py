#!/usr/bin/env python3
"""Writes the starter patches in examples/. Each is an ordinary .csd: edit them there or here."""
import os, glob
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'examples'); os.makedirs(out, exist_ok=True)
for f in glob.glob(out + '/*.csd'): os.remove(f)
def patch(name, info, code):
    with open(os.path.join(out, name + '.csd'), 'w', newline='\n') as f: f.write('<CsoundSynthesizer>\n<CsInstruments>\n; tl-info %s\n\n%s\n\n</CsInstruments>\n</CsoundSynthesizer>\n' % (info, code.strip('\n')))
def inst(name, group, about, code): patch(name, 'instrument %s - %s' % (group, about), code)
def fx(name, group, about, code): patch(name, 'effect %s - %s' % (group, about), code)
ENV = '''
; how a note starts and ends, the same in every voice
opcode envelope, a, 0
  kenv = madsr:k(max:i(0.002, chnget:i("attack") / 1000), 0.3, 0.8, max:i(0.01, chnget:i("release") / 1000))
  xout a(kenv)
endop
'''
def adsr(a, r): return 'chn_k "attack", 1, 3, %g, 1, 3000 ; ms\nchn_k "release", 1, 3, %g, 10, 6000 ; ms\n' % (a, r)

# ---------------------------------------------------------------- instruments
inst('Rubber bass', 'Basses', 'a thick saw through a diode ladder that snaps shut', '''
chn_k "cutoff", 1, 3, 300, 40, 4000 ; Hz
chn_k "resonance", 1, 2, 6, 0, 14
chn_k "snap", 1, 2, 3, 0, 6 ; oct
chn_k "decay", 1, 3, 250, 30, 2000 ; ms
chn_k "drive", 1, 2, 0.4, 0, 1

instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  asig = vco2:a(0.5, icps) + vco2:a(0.4, icps * 0.5, 2, 0.45)
  kenv = expsegr:k(1, chnget:i("decay") / 1000, 0.001, 0.05, 0.001)
  kcut = limit:k(chnget:k("cutoff") * 2 ^ (chnget:k("snap") * kenv * iamp), 20, 16000)
  asig = diodeladder(asig, kcut, chnget:k("resonance"), 1, 1 + chnget:k("drive") * 6)
  aenv = linsegr:a(0, 0.003, 1, 0.05, 0)
  asig = tanh(asig * (1 + chnget:k("drive") * 3)) * aenv * iamp * 0.6
  outs asig, asig
endin
''')
inst('Folded bass', 'Basses', 'a sine bent by a polynomial: from smooth to gnarled', '''
chn_k "fold", 1, 2, 0.5, 0, 1
chn_k "decay", 1, 3, 500, 40, 4000 ; ms
chn_k "sub", 1, 2, 0.4, 0, 1

instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  kenv = expsegr:k(1, chnget:i("decay") / 1000, 0.05, 0.06, 0.001)
  kidx = chnget:k("fold") * kenv * (0.4 + 0.6 * iamp)
  aosc = poscil:a(0.2 + kidx * 0.8, icps)
  asig = chebyshevpoly(aosc, 0, 1, kidx * 0.6, kidx * 0.7, kidx * 0.4, kidx * 0.5, kidx * 0.25)
  asig = asig * 0.6 + poscil:a(chnget:k("sub") * 0.6, icps / 2)
  aenv = linsegr:a(0, 0.004, 1, 0.06, 0)
  asig = dcblock2(tanh(asig)) * aenv * iamp * 0.6
  outs asig, asig
endin
''')
inst('Talking bass', 'Basses', 'grains shaped like a throat: every note says something', '''
chn_k "vowel", 1, 2, 0.2, 0, 1
chn_k "movement", 1, 2, 0.6, 0, 1
chn_k "speed", 1, 3, 2, 0.1, 12 ; Hz

gisine = ftgen(0, 0, 16384, 10, 1)
girise = ftgen(0, 0, 1024, 19, 0.5, 0.5, 270, 0.5)

instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  kv = limit:k(chnget:k("vowel") + lfo:k(chnget:k("movement") * 0.5, chnget:k("speed")) + chnget:k("movement") * 0.4, 0, 1)
  k1 = port:k(800 - kv * 520, 0.01)
  k2 = port:k(1150 + kv * 1100, 0.01)
  a1 = fof(0.4, icps, k1, 0, 80, 0.003, 0.02, 0.007, 40, gisine, girise, 3600)
  a2 = fof(0.2, icps, k2, 0, 90, 0.003, 0.02, 0.007, 40, gisine, girise, 3600)
  a3 = fof(0.1, icps, 2800, 0, 120, 0.003, 0.02, 0.007, 40, gisine, girise, 3600)
  asig = (a1 + a2 + a3 + poscil:a(0.25, icps)) * linsegr:a(0, 0.01, 1, 0.08, 0) * iamp * 0.8
  outs asig, asig
endin
''')
inst('Hyper saw', 'Leads', 'seven saws spread over the stereo field', '''
chn_k "detune", 1, 2, 0.3, 0, 1
chn_k "cutoff", 1, 3, 8000, 200, 16000 ; Hz
''' + adsr(5, 200) + ENV + '''
instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  kd = chnget:k("detune") * 0.02
  aL = 0
  aR = 0
  indx = 0
  while indx < 7 do
    ipos = indx / 6
    a1 = vco2:a(0.14, icps * (1 + kd * (ipos - 0.5) * 2), 0, 0.5, rnd(1))
    aL += a1 * sqrt(1 - ipos)
    aR += a1 * sqrt(ipos)
    indx += 1
  od
  outs aL * 0, aR * 0
endin
''' if False else '''
chn_k "detune", 1, 2, 0.3, 0, 1
chn_k "cutoff", 1, 3, 8000, 200, 16000 ; Hz
''' + adsr(5, 200) + ENV + '''
opcode saws, aa, iki   ; one saw, then the next ones, until all have been made
  icps, kdet, index xin
  ipos = index / 6
  asaw = vco2:a(0.14, icps * (1 + kdet * (ipos - 0.5) * 2), 0, 0.5, rnd(0.99))
  aL = asaw * sqrt(1 - ipos)
  aR = asaw * sqrt(ipos)
  if index < 6 then
    a1, a2 saws icps, kdet, index + 1
    aL += a1
    aR += a2
  endif
  xout aL, aR
endop

instr 1
  iamp = veloc:i(0, 1)
  aL, aR saws cpsmidi(), chnget:k("detune") * 0.02, 0
  kcut = chnget:k("cutoff")
  aenv = envelope()
  outs K35_lpf(aL, kcut, 1) * aenv * iamp, K35_lpf(aR, kcut, 1) * aenv * iamp
endin
''')
inst('Brass section', 'Leads', 'a rich buzz that brightens as it swells, like brass does', '''
chn_k "brightness", 1, 2, 0.6, 0, 1
chn_k "swell", 1, 3, 120, 10, 1500 ; ms
chn_k "vibrato", 1, 2, 0.3, 0, 1
chn_k "release", 1, 3, 150, 20, 3000 ; ms

gicos = ftgen(0, 0, 16384, 11, 1)

instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  isw = chnget:i("swell") / 1000
  kenv = linsegr:k(0, isw, 1, isw, 0.8, chnget:i("release") / 1000, 0)
  kvib = lfo:k(chnget:k("vibrato") * 0.012 * linseg:k(0, 0.4, 0, 0.4, 1), 5.2)
  kmul = 0.2 + kenv * (0.3 + iamp * 0.35) * (0.5 + chnget:k("brightness") * 0.6)
  inh = int(limit:i(sr / 2 / icps - 1, 4, 60))
  a1 = gbuzz(0.45, icps * (1 + kvib), inh, 1, limit:k(kmul, 0, 0.95), gicos)
  a2 = gbuzz(0.45, icps * 1.004 * (1 - kvib), inh, 1, limit:k(kmul, 0, 0.95), gicos)
  aL = dcblock2(a1) * kenv * iamp * 0.55
  aR = dcblock2(a2) * kenv * iamp * 0.55
  outs aL, aR
endin
''')
inst('Ring lead', 'Leads', 'two waves multiplied and clipped, sharp enough to cut through anything', '''
chn_k "ratio", 1, 2, 1.5, 0.5, 6
chn_k "ring", 1, 2, 0.5, 0, 1
chn_k "glare", 1, 2, 0.4, 0, 1
''' + adsr(4, 120) + ENV + '''
instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  a1 = vco2:a(0.7, icps, 2, 0.35)
  a2 = poscil:a(1, icps * port:k(chnget:k("ratio"), 0.02))
  kring = chnget:k("ring")
  asig = a1 * (1 - kring) + a1 * a2 * kring
  asig = pdclip(asig, chnget:k("glare") * 0.9, 0, 1)
  asig = zdf2pole(asig, 9000, 0.7)
  asig = asig * envelope() * iamp * 0.45
  outs asig, asig
endin
''')
SPACE = '''
; one room for all voices
instr 99
  k1 = chnget:k("space")
  aL, aR reverbsc gaL, gaR, 0.86, 9000
  outs aL * k1, aR * k1
  clear gaL, gaR
endin
schedule(99, 0, -1)
'''
inst('Warm strings', 'Pads', 'a string machine: two saws a voice through a slow ensemble', '''
chn_k "cutoff", 1, 3, 2200, 200, 12000 ; Hz
chn_k "ensemble", 1, 2, 0.5, 0, 1
chn_k "space", 1, 2, 0.3, 0, 1
''' + adsr(500, 1200) + '''
gaL init 0
gaR init 0
''' + ENV + SPACE + '''
instr 1
  iamp = veloc:i(0, 1) * 0.3
  icps = cpsmidi()
  asig = vco2:a(0.5, icps) + vco2:a(0.5, icps * 1.003)
  asig = zdf2pole(asig, chnget:k("cutoff"), 0.6) * envelope() * iamp
  kd = chnget:k("ensemble") * 3
  aL = vdelay3(asig, a(6 + lfo:k(kd, 0.61) + lfo:k(kd * 0.2, 5.7)), 30)
  aR = vdelay3(asig, a(7 + lfo:k(kd, 0.53) + lfo:k(kd * 0.2, 6.1)), 30)
  outs aL, aR
  gaL += aL
  gaR += aR
endin
''')
inst('Grain cloud pad', 'Pads', 'thousands of tiny sines around each note', '''
chn_k "density", 1, 3, 60, 5, 300 ; Hz
chn_k "grain", 1, 3, 90, 10, 400 ; ms
chn_k "scatter", 1, 2, 0.15, 0, 1
chn_k "space", 1, 2, 0.4, 0, 1
''' + adsr(700, 1800) + '''
gisine = ftgen(0, 0, 16384, 10, 1, 0.3, 0.1)
gihann = ftgen(0, 0, 8192, 20, 2, 1)
gaL init 0
gaR init 0
''' + ENV + SPACE + '''
instr 1
  iamp = veloc:i(0, 1) * 0.12
  icps = cpsmidi()
  kspread = chnget:k("scatter") * icps * 0.25
  kd = chnget:k("density")
  kg = chnget:k("grain") / 1000
  aL = grain3(icps, 0.5, kspread, 0.5, kg, kd, 200, gisine, gihann, 0, 0)
  aR = grain3(icps * 2.003, 0.5, kspread, 0.5, kg, kd, 200, gisine, gihann, 0, 0)
  aenv = envelope()
  a1 = (aL + aR * 0.4) * aenv * iamp
  a2 = (aL * 0.4 + aR) * aenv * iamp
  outs a1, a2
  gaL += a1
  gaR += a2
endin
''')
inst('Glass choir', 'Pads', 'partials that come and go by themselves', '''
chn_k "shimmer", 1, 3, 0.3, 0.02, 4 ; Hz
chn_k "stretch", 1, 2, 0, 0, 0.05
chn_k "space", 1, 2, 0.4, 0, 1
''' + adsr(900, 2500) + '''
gaL init 0
gaR init 0
''' + ENV + SPACE + '''
opcode partials, aa, ikki
  icps, kspeed, kstretch, index xin
  kamp = max:k(0, randi:k(1, kspeed * (1 + index * 0.13), 2)) / sqrt(index)
  kfrq = icps * index * (1 + kstretch * index)
  a1 = poscil:a(kfrq < 12000 ? kamp : 0, kfrq)
  ipan = frac(index * 0.618)
  aL = a1 * sqrt(ipan)
  aR = a1 * sqrt(1 - ipan)
  if index < 14 then
    a2, a3 partials icps, kspeed, kstretch, index + 1
    aL += a2
    aR += a3
  endif
  xout aL, aR
endop

instr 1
  iamp = veloc:i(0, 1) * 0.22
  aL, aR partials cpsmidi(), chnget:k("shimmer"), chnget:k("stretch"), 1
  aenv = envelope() * iamp
  aL *= aenv
  aR *= aenv
  outs aL, aR
  gaL += aL
  gaR += aR
endin
''')
inst('Nylon guitar', 'Plucks', 'a waveguide string, plucked where you choose', '''
chn_k "pluck_at", 1, 2, 0.2, 0.05, 0.5
chn_k "pickup", 1, 2, 0.3, 0.05, 0.95
chn_k "damping", 1, 2, 0.35, 0.05, 0.95
chn_k "body", 1, 2, 0.4, 0, 1

instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  asig = wgpluck2(chnget:i("pluck_at"), 0.8, icps, chnget:k("pickup"), chnget:k("damping"))
  asig = dcblock2(asig)
  kb = chnget:k("body")
  abody = mode(asig, 105, 12) * 0.02 + mode(asig, 205, 14) * 0.012 + mode(asig, 390, 16) * 0.006
  asig = (asig + abody * kb) * linsegr:a(1, 0.12, 0) * iamp * 0.6
  outs asig, asig
endin
''')
inst('Kalimba', 'Plucks', 'small metal tongues on a wooden box', '''
chn_k "ring", 1, 3, 1, 0.2, 5
chn_k "buzz", 1, 2, 0.15, 0, 1
chn_k "wood", 1, 2, 0.4, 0, 1

instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  aex = mpulse(0.8, 0) + noise:a(0.25 * iamp, 0.2) * expseg:a(1, 0.012, 0.001, 1, 0.001)
  iq = chnget:i("ring") * icps
  a1 = mode(aex, icps, iq * 0.5)
  a2 = mode(aex, icps * 5.4 < 15000 ? icps * 5.4 : 15000, iq * 0.4) * 0.12
  ab = tanh(a1 * 0.05 * (1 + chnget:k("buzz") * 40)) * chnget:k("buzz") * 0.2
  aw = mode(aex, 180, 6) * chnget:k("wood") * 0.15
  asig = (a1 * 0.03 + a2 * 0.03 + ab + aw * 0.1) * linsegr:a(1, 0.3, 0) * iamp
  asig = tanh(asig * 40)
  outs asig * 0.5, asig * 0.5
  xtratim 0.3
endin
''')
inst('Koto', 'Plucks', 'a bright string whose pitch relaxes after the attack', '''
chn_k "bend", 1, 2, 0.4, 0, 2 ; st
chn_k "bright", 1, 3, 7000, 500, 15000 ; Hz
chn_k "ring", 1, 3, 2500, 200, 9000 ; ms

instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  kbend = expseg:k(2 ^ (chnget:i("bend") / 12), 0.12, 1, 1, 1)
  asig = pluck(0.8, icps * kbend, icps * 0.98, 0, 1)
  asig = tone(asig, chnget:k("bright")) * expseg:a(1, chnget:i("ring") / 1000, 0.001, 1, 0.001)
  asig = asig * linsegr:a(1, 0.15, 0) * iamp * 0.6
  outs asig, asig
endin
''')
inst('Drum synth', 'Drums', 'on the notes of a drum machine: 36 kick, 38 snare, 42 and 46 hats, 45 and 48 toms, 39 clap, 56 bell', '''
chn_k "tune", 1, 2, 0, -12, 12 ; st
chn_k "length", 1, 3, 1, 0.3, 3
chn_k "crunch", 1, 2, 0.2, 0, 1

massign 0, 1
instr 1
  inote = notnum()
  iamp = veloc:i(0, 1)
  schedule(inote == 36 || inote == 35 ? 10 : inote == 38 || inote == 40 ? 11 : inote == 42 || inote == 44 ? 12 : inote == 46 ? 13 : inote == 39 ? 14 : inote == 56 || inote == 51 ? 16 : 15, 0, 1, iamp, inote)
  turnoff
endin

opcode finish, 0, a
  asig xin
  kc = chnget:k("crunch")
  asig = tanh(asig * (1 + kc * 6)) / (1 + kc)
  outs asig * 0.7, asig * 0.7
endop

instr 10 ; kick
  p3 = 0.5 * chnget:i("length")
  it = 2 ^ (chnget:i("tune") / 12)
  kf = expseg:k(260 * it, 0.03, 95 * it, 0.12, 48 * it, p3, 42 * it)
  finish poscil:a(p4, kf) * expseg:a(1, p3, 0.001) + noise:a(0.2 * p4, 0) * expseg:a(1, 0.006, 0.001, 1, 0.001)
endin
instr 11 ; snare
  p3 = 0.28 * chnget:i("length")
  it = 2 ^ (chnget:i("tune") / 12)
  ad = (poscil:a(0.5, 186 * it) + poscil:a(0.3, 331 * it)) * expseg:a(1, 0.12, 0.001, 1, 0.001)
  an = buthp(noise:a(0.6, 0), 1500) * expseg:a(1, p3, 0.001)
  finish (ad + an) * p4
endin
opcode metal, a, 0
  it = 2 ^ (chnget:i("tune") / 12)
  a1 = vco2:a(0.2, 263 * it, 10) + vco2:a(0.2, 400 * it, 10) + vco2:a(0.2, 421 * it, 10) + vco2:a(0.2, 474 * it, 10) + vco2:a(0.2, 587 * it, 10) + vco2:a(0.2, 845 * it, 10)
  xout buthp(buthp(a1, 6500), 6500) + buthp(noise:a(0.15, 0), 8000)
endop
instr 12 ; closed hat, which also stops the open one
  p3 = 0.07 * chnget:i("length")
  turnoff2(13, 0, 1)
  finish metal() * expseg:a(1, p3, 0.001) * p4
endin
instr 13 ; open hat
  p3 = 0.45 * chnget:i("length")
  finish metal() * expsegr:a(1, p3, 0.001, 0.02, 0.001) * p4
endin
instr 14 ; clap
  p3 = 0.25 * chnget:i("length")
  aenv = expseg:a(1, 0.01, 0.05, 0.0005, 1, 0.01, 0.05, 0.0005, 1, 0.01, 0.05, 0.0005, 1, p3, 0.001)
  finish butbp(noise:a(1.6, 0), 1250, 900) * aenv * p4
endin
instr 15 ; toms, by pitch
  p3 = 0.45 * chnget:i("length")
  icps = 105 * 2 ^ ((p5 - 45 + chnget:i("tune")) / 12)
  finish poscil:a(p4 * 0.8, expseg:k(icps * 1.6, 0.05, icps * 1.05, p3, icps * 0.95)) * expseg:a(1, p3, 0.001)
endin
instr 16 ; bell
  p3 = 0.6 * chnget:i("length")
  it = 2 ^ (chnget:i("tune") / 12)
  finish butbp(vco2:a(0.4, 545 * it, 10) + vco2:a(0.4, 815 * it, 10), 1800, 1400) * expseg:a(1, 0.03, 0.4, p3, 0.001) * p4
endin
''')
inst('Shakers', 'Drums', 'beads, bells and bamboo, each a little different every time. Notes choose: C bamboo, D shaker, E sleigh bells, F guiro, G tambourine', '''
chn_k "amount", 1, 2, 0.8, 0.1, 1
chn_k "damp", 1, 2, 0.3, 0, 1

instr 1
  iamp = veloc:i(0, 1)
  ik = notnum() % 12
  id = chnget:i("damp")
  asig = 0
  if ik < 2 then
    asig = bamboo(0.6, 0.01, 0, id * 0.05) * 2
  elseif ik < 4 then
    asig = cabasa(0.8, 0.01, 200, 0.5 + (1 - id) * 0.45) * 3
  elseif ik < 5 then
    asig = sleighbells(0.6, 0.01, 0, id * 0.05) * 1.5
  elseif ik < 7 then
    asig = guiro(0.6, 0.01) * 2
  else
    asig = tambourine(0.6, 0.01, 0, id * 0.05) * 1.5
  endif
  xtratim 0.5
  asig = tanh(asig * chnget:k("amount")) * iamp * linsegr:a(1, 0.5, 0) * 0.8
  outs asig, asig
endin
''')
inst('Bowed string', 'Physical models', 'a bow on a string: press harder, or play nearer the bridge', '''
chn_k "pressure", 1, 2, 3, 1, 5
chn_k "position", 1, 2, 0.127, 0.03, 0.23
chn_k "vibrato", 1, 2, 0.3, 0, 1
chn_k "space", 1, 2, 0.25, 0, 1

gisine = ftgen(0, 0, 4096, 10, 1)
gaL init 0
gaR init 0
''' + SPACE + '''
instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  kenv = linsegr:k(0.3, 0.12, 1, 0.12, 0)
  kvib = chnget:k("vibrato") * 0.012 * linseg:k(0, 0.3, 0, 0.5, 1)
  asig = wgbow(0.5 * kenv, icps, chnget:k("pressure"), chnget:k("position"), 5.3, kvib, gisine, 40)
  asig = dcblock2(asig) * iamp * linsegr:a(1, 0.15, 0)
  asig += butbp(asig, 430, 150) * 0.4 + butbp(asig, 1000, 300) * 0.3
  asig *= 0.8
  outs asig, asig
  gaL += asig * 0.5
  gaR += asig * 0.5
endin
''')
inst('Didgeridoo', 'Physical models', 'lips buzzing in a hollow log: move the mouth, sing into it, toot', '''
chn_k "mouth", 1, 2, 0.3, 0, 1
chn_k "wobble", 1, 2, 0.5, 0, 1
chn_k "speed", 1, 3, 3, 0.2, 14 ; Hz
chn_k "growl", 1, 2, 0.2, 0, 1
chn_k "sung_note", 1, 2, 7, -12, 24 ; st
chn_k "breath", 1, 2, 0.25, 0, 1
chn_k "toot", 1, 1, 0, 0, 1
chn_k "space", 1, 2, 0.25, 0, 1

gaL init 0
gaR init 0
''' + SPACE + '''
; lips buzz into a long tube; the mouth in front of it is two resonances that move; a voice sung into it growls against the drone
instr 1
  iamp = veloc:i(0.2, 1)
  kcps = cpsmidi() * portk(1 + chnget:k("toot") * 1.83, 0.03) * linseg:k(0.94, 0.12, 1, 1, 1) * (1 + randi:k(0.005, 6))
  kcps = limit(kcps, 20, 2000)
  kswing = -lfo:k(1, chnget:k("speed"), 0)
  kshape = limit(chnget:k("mouth") + kswing * chnget:k("wobble") * 0.45 + randi:k(0.06, 2.5), 0, 1)
  kgrowl = chnget:k("growl")
  alips = vco2(0.6, kcps, 2, 0.16) + vco2(0.5, kcps)
  asung = tone(vco2(1, kcps * semitone(chnget:k("sung_note")) * (1 + randi:k(0.01, 7))), 1800)
  aair = pinker() * chnget:k("breath") * (0.35 + max:a(alips, a(0)) * 0.9)
  asig = alips * (1 + asung * kgrowl * 1.8) + asung * kgrowl * 0.5 + aair
  asig -= 0.6 * vdelay3(asig, a(500 / kcps), 60)
  aout = butlp(asig, max:k(kcps * 2.5, 170 * 2.5 ^ kshape)) * 0.9
  kf1 = 290 * 2.62 ^ kshape
  kf2 = 720 * 3.2 ^ kshape
  aout += butbp(asig, kf1, kf1 * 0.22) * 1.5 + butbp(asig, kf2, kf2 * 0.13) * (0.7 + 1.2 * kshape) + butbp(asig, 3100, 620) * kshape * 0.5
  asig = tanh(dcblock2(aout) * 0.7 * (1 - chnget:k("wobble") * 0.35 * (0.5 - 0.5 * kswing))) * linsegr:a(0, 0.06, 1, 0.15, 0) * iamp * 0.5
  outs asig, asig
  gaL += asig * 0.4
  gaR += asig * 0.4
endin
''')
inst('Wooden flute', 'Physical models', 'a soft tone riding on a stream of breath', '''
chn_k "breath", 1, 2, 0.35, 0, 1
chn_k "vibrato", 1, 2, 0.35, 0, 1
chn_k "overtones", 1, 2, 0.4, 0, 1
chn_k "space", 1, 2, 0.35, 0, 1

gaL init 0
gaR init 0
''' + SPACE + '''
instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  kvib = lfo:k(chnget:k("vibrato") * 0.008 * linseg:k(0, 0.25, 0, 0.5, 1), 5.1)
  kwob = randi:k(0.002, 7)
  kcps = icps * (1 + kvib + kwob) * linseg:k(0.985, 0.05, 1, 1, 1)
  kblow = linsegr:k(0, 0.04, 1.1, 0.08, 0.85, 0.12, 0) * (1 + kvib * 12)
  ko = chnget:k("overtones") * (0.4 + iamp * 0.6)
  atone = poscil:a(0.5 * kblow, kcps) + poscil:a(0.22 * ko * kblow, kcps * 2) + poscil:a(0.12 * ko * kblow * kblow, kcps * 3) + poscil:a(0.04 * ko, kcps * 4)
  anoise = noise:a(chnget:k("breath") * kblow, 0)
  abreath = butbp(anoise, kcps, kcps * 0.2) * 0.5 + butbp(anoise, kcps * 3, kcps) * 0.15 + anoise * expseg:k(0.12, 0.05, 0.012, 1, 0.012)
  asig = (atone + abreath) * iamp * 0.6
  outs asig, asig
  gaL += asig * 0.5
  gaR += asig * 0.5
endin
''')
inst('Vibraphone bar', 'Physical models', 'a bar of any stiffness, struck anywhere', '''
chn_k "stiffness", 1, 3, 40, 5, 200
chn_k "strike", 1, 2, 0.3, 0.05, 0.95
chn_k "ring", 1, 3, 3, 0.3, 10 ; s
chn_k "tremolo", 1, 2, 0.3, 0, 1

instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  ir = chnget:i("ring")
  asig = 0
  im1 = icps * ir * 0.7
  aex = linseg:a(0, 0.0008, 1, 0.0012 + (1 - iamp) * 0.002, 0, 1, 0)
  ist = chnget:i("stiffness") / 40
  a1 = mode(aex, icps, im1) * abs(sin($M_PI * chnget:i("strike")))
  a2 = mode(aex, limit:i(icps * (1 + 2.98 * ist ^ 0.3), 20, 15000), im1 * 0.8) * 0.5 * abs(sin(2 * $M_PI * chnget:i("strike")))
  a3 = mode(aex, limit:i(icps * (1 + 8.9 * ist ^ 0.3), 20, 15000), im1 * 0.5) * 0.25 * abs(sin(3 * $M_PI * chnget:i("strike")))
  asig = (a1 + a2 + a3) * 0.02 * iamp * linsegr:a(1, 0.4, 0)
  asig = tanh(asig * 3) * 0.6
  kt = chnget:k("tremolo") * 0.5
  outs asig * (1 - kt + lfo:k(kt, 5)), asig * (1 - kt - lfo:k(kt, 5))
  xtratim 0.4
endin
''')
inst('Beat machine', 'Generative', 'a drummer that keeps changing its beat. Hold a note while the song plays: the note tunes the drums', '''
chn_k "density", 1, 2, 0.55, 0, 1
chn_k "swing", 1, 2, 0.15, 0, 0.6
chn_k "change", 1, 2, 0.15, 0, 1 ; how often a step is thought up again
chn_k "bright", 1, 3, 6000, 1500, 12000 ; Hz

gkplan[] init 48                                       ; 16 steps each for kick, snare and hat
gkodds[] fillarray 1,0,0.3,0.2, 0.05,0.1,0.4,0.4, 0.5,0.1,0.8,0.1, 0.05,0.15,0.3,0.2, \\
                   0,0.05,0.05,0.2, 1,0.05,0.05,0.4, 0,0.2,0.05,0.1, 1,0.1,0.15,0.4, \\
                   1,0.6,1,0.6, 1,0.6,1,0.6, 1,0.6,1,0.6, 1,0.6,1,0.6
instr 1
  inote = notnum()
  iamp = veloc:i(0, 1)
  if timeinstk() == 1 then                             ; a beat to begin with
    kn = 0
    while kn < 48 do
      gkplan[kn] = random:k(0.02, 1)
      kn += 1
    od
  endif
  kbeat = chnget:k("beat")
  kstep = int(kbeat * 4 - (int(kbeat * 4) % 2 == 1 ? chnget:k("swing") : 0) + 0.001)
  if chnget:k("playing") == 1 && changed2(kstep) == 1 && kstep >= 0 then
    kslot = kstep % 16
    kdrum = 0
    while kdrum < 3 do
      kat = kdrum * 16 + kslot
      if random:k(0, 1) < chnget:k("change") then
        gkplan[kat] = random:k(0.02, 1)
      endif
      kodds = gkodds[kat]
      if kodds == 1 || gkplan[kat] < kodds * chnget:k("density") * 1.8 then
        event "i", 2 + kdrum, 0, 0.3, 2 ^ ((inote - 48) / 24), iamp * (kodds == 1 ? 1 : 0.55)
      endif
      kdrum += 1
    od
  endif
endin
instr 2 ; kick
  asig = poscil(expseg:k(1, p3, 0.001), p4 * expseg:k(240, 0.04, 58, 1, 45))
  asig = tanh(asig * 2) * p5 * 0.6
  outs asig, asig
endin
instr 3 ; snare
  asig = butterbp(rand:a(1), chnget:i("bright") * 0.4, 2500) * expseg:k(1, 0.18, 0.001, 1, 0.001) + poscil(expseg:k(0.6, 0.1, 0.001, 1, 0.001), 190 * p4)
  asig *= p5 * 0.55
  outs asig, asig
endin
instr 4 ; hat
  asig = butterhp(rand:a(1), chnget:i("bright")) * expseg:k(1, 0.05, 0.001, 1, 0.001) * p5 * 0.25
  outs asig * 0.8, asig
endin
''')
inst('Falling forever', 'Generative', 'a tone that rises or falls without end and never gets anywhere', '''
chn_k "speed", 1, 2, -0.1, -1, 1 ; oct/s
chn_k "width", 1, 2, 5, 2, 8 ; oct
chn_k "bright", 1, 2, 0.3, 0, 1
''' + adsr(400, 1200) + '''
gibell = ftgen(0, 0, 16384, 20, 6, 1, 0.8)
gihann = ftgen(0, 0, 8192, 20, 2, 1)
gisine = ftgen(0, 0, 8192, 10, 1)
gisaw = ftgen(0, 0, 8192, 10, 1, 0.5, 0.33, 0.25, 0.2, 0.17)
''' + ENV + '''
instr 1
  iamp = veloc:i(0, 1) * 0.4
  icps = cpsmidi()
  a1 = hsboscil(0.5, 0, chnget:k("speed"), icps, gisine, gihann, 8)
  a2 = hsboscil(0.5, 0, chnget:k("speed") * 0.97, icps * 1.5, gisaw, gihann, 6)
  asig = (a1 + a2 * chnget:k("bright")) * envelope() * iamp
  aL = vdelay3(asig, a(8 + lfo:k(3, 0.3)), 30)
  outs asig, aL
endin
''')
inst('Strange attractor', 'Generative', 'three tones steered by a chaotic orbit. Hold a note and it never repeats', '''
chn_k "speed", 1, 3, 0.004, 0.0005, 0.03
chn_k "range", 1, 2, 0.5, 0, 1
chn_k "space", 1, 2, 0.5, 0, 1
''' + adsr(600, 2000) + '''
gaL init 0
gaR init 0
''' + ENV + SPACE + '''
opcode chaos, kkk, k      ; Lorenz, one step for each control period
  kh xin
  kx init 0.6
  ky init 0.6
  kz init 20
  kdx = 10 * (ky - kx)
  kdy = kx * (28 - kz) - ky
  kdz = kx * ky - 2.667 * kz
  kx = limit:k(kx + kdx * kh, -40, 40)
  ky = limit:k(ky + kdy * kh, -60, 60)
  kz = limit:k(kz + kdz * kh, 0, 80)
  xout kx / 20, ky / 27, kz / 48
endop
instr 1
  iamp = veloc:i(0, 1) * 0.3
  icps = cpsmidi()
  kx, ky, kz chaos chnget:k("speed")
  krange = chnget:k("range") * 12
  a1 = poscil:a(0.4, icps * 2 ^ (int(kx * krange) / 12))
  a2 = poscil:a(0.3, icps * 2 ^ (int(ky * krange) / 12 + 1))
  a3 = vco2:a(0.2, icps * 0.5)
  a3 = moogladder(a3, 200 + kz * 3000, 0.4)
  aenv = envelope() * iamp
  aL = (a1 + a3 + a2 * 0.4) * aenv
  aR = (a2 + a3 + a1 * 0.4) * aenv
  outs aL, aR
  gaL += aL
  gaR += aR
endin
''')

# ---------------------------------------------------------------- effects
def effect(name, group, about, knobs, body, start=0.5, pre=''):
    mix = '' if start is None else 'chn_k "mix", 1, 2, %g, 0, 1\n' % start
    end = '  outs aL, aR' if start is None else '  kmix = chnget:k("mix")\n  outs ainL + (aL - ainL) * kmix, ainR + (aR - ainR) * kmix'
    fx(name, group, about, knobs.strip('\n') + '\n' + mix + pre + '\ninstr 1\n  ainL, ainR ins\n' + body.strip('\n') + '\n' + end + '\nendin\nschedule(1, 0, -1)\n')
effect('Analog echo', 'Delays', 'dark, wandering repeats that can howl', '''
chn_k "time", 1, 3, 350, 20, 1500 ; ms
chn_k "repeats", 1, 2, 0.5, 0, 1.1
chn_k "tone", 1, 3, 2500, 300, 12000 ; Hz
chn_k "drift", 1, 2, 0.3, 0, 1
''', '''
  aL init 0
  aR init 0
  atime = interp(port:k(chnget:k("time"), 0.15) + randi:k(chnget:k("drift") * 4, 1.3))
  kfb = chnget:k("repeats")
  aL = vdelay3(tanh(ainL + aL * kfb), atime, 1700)
  aR = vdelay3(tanh(ainR + aR * kfb), atime * 1.013, 1700)
  aL = atone(zdf1pole(aL, chnget:k("tone")), 70)
  aR = atone(zdf1pole(aR, chnget:k("tone")), 70)
''', 0.35)
effect('Spectral echo', 'Delays', 'high and low notes come back at different times', '''
chn_k "time", 1, 2, 0.4, 0.05, 1.9 ; s
chn_k "tilt", 1, 2, 0.5, -1, 1
chn_k "repeats", 1, 2, 0.4, 0, 0.9
''', '''
  aback init 0
  ain = (ainL + ainR) * 0.5
  f1 = pvsanal(ain + aback, 1024, 256, 1024, 1)
  ib, kt pvsbuffer f1, 2
  kd = chnget:k("time")
  kw = chnget:k("tilt") * kd * 0.8
  f2 = pvsbufread(kt - limit:k(kd - kw * 0.5, 0.03, 1.95), ib, 0, 800)
  f3 = pvsbufread(kt - kd, ib, 800, 3000)
  f4 = pvsbufread(kt - limit:k(kd + kw, 0.03, 1.95), ib, 3000, 20000)
  a1 = pvsynth(f2)
  a2 = pvsynth(f3)
  a3 = pvsynth(f4)
  aback = (a1 + a2 + a3) * chnget:k("repeats")
  aL = a1 + a2 + a3 * 0.4
  aR = a1 + a2 * 0.6 + a3
''', 0.4)
effect('Great hall', 'Reverbs', 'long, deep and gently moving', '''
chn_k "length", 1, 2, 0.88, 0.5, 0.99
chn_k "tone", 1, 3, 9000, 1000, 16000 ; Hz
chn_k "wait", 1, 2, 20, 0, 150 ; ms
''', '''
  aw = interp(port:k(max:k(chnget:k("wait"), 0.1), 0.05))
  aL, aR reverbsc vdelay3(ainL, aw, 200), vdelay3(ainR, aw, 200), chnget:k("length"), chnget:k("tone")
''', 0.3)
effect('Bright room', 'Reverbs', 'a small lively space for drums and guitars', '''
chn_k "size", 1, 2, 0.6, 0, 0.97
chn_k "damping", 1, 2, 0.3, 0, 1
''', '''
  aL, aR freeverb ainL, ainR, chnget:k("size"), chnget:k("damping")
''', 0.3)
effect('Ice hall', 'Reverbs', 'the tail turns into a choir an octave up', '''
chn_k "length", 1, 2, 0.9, 0.5, 0.98
chn_k "ice", 1, 2, 0.5, 0, 1
chn_k "interval", 1, 1, 12, -12, 24 ; st
''', '''
  aL init 0
  aR init 0
  f1 = pvsanal((aL + aR) * 0.5, 2048, 512, 2048, 1)
  f2 = pvscale(f1, 2 ^ (chnget:k("interval") / 12))
  aup = tone(pvsynth(f2), 7000) * chnget:k("ice") * 0.3
  aL, aR reverbsc ainL + tanh(aup), ainR + tanh(aup), chnget:k("length"), 10000
''', 0.4)
effect('Acid filter', 'Filters', 'the squelching ladder of a silver box, on anything', '''
chn_k "cutoff", 1, 3, 900, 50, 12000 ; Hz
chn_k "resonance", 1, 2, 8, 0, 16
chn_k "follow", 1, 2, 2, 0, 5 ; oct
chn_k "drive", 1, 2, 0.3, 0, 1
''', '''
  kenv = min:k(1, k(follow2((ainL + ainR) * 0.5, 0.005, 0.15)) * 3)
  kcut = limit:k(chnget:k("cutoff") * 2 ^ (kenv * chnget:k("follow")), 30, 16000)
  kd = 1 + chnget:k("drive") * 8
  aL = diodeladder(ainL, kcut, chnget:k("resonance"), 1, kd) * 1.5
  aR = diodeladder(ainR, kcut, chnget:k("resonance"), 1, kd) * 1.5
''', None)
effect('Dirty high-pass', 'Filters', 'the filter of a small Japanese synth: it screams', '''
chn_k "cutoff", 1, 3, 400, 30, 8000 ; Hz
chn_k "resonance", 1, 2, 6, 1, 10
chn_k "scream", 1, 2, 2, 0.5, 10
''', '''
  aL = K35_hpf(ainL, chnget:k("cutoff"), chnget:k("resonance"), 1, chnget:k("scream")) * 0.7
  aR = K35_hpf(ainR, chnget:k("cutoff"), chnget:k("resonance"), 1, chnget:k("scream")) * 0.7
''', None)
effect('Bell filter bank', 'Filters', 'eight resonators in a chord ring with the sound', '''
chn_k "note", 1, 1, 48, 24, 72
chn_k "ring", 1, 3, 200, 20, 1500
chn_k "spread", 1, 2, 1, 0.5, 2
''', '''
  ain = (ainL + ainR) * 0.5
  k0 = cpsmidinn(chnget:k("note"))
  kq = chnget:k("ring")
  ks = chnget:k("spread")
  aL = 0
  aR = 0
  aL += mode(ain, limit:k(k0, 20, 14000), kq) + mode(ain, limit:k(k0 * (1 + 1 * ks), 20, 14000), kq) + mode(ain, limit:k(k0 * (1 + 3 * ks), 20, 14000), kq) + mode(ain, limit:k(k0 * (1 + 6 * ks), 20, 14000), kq)
  aR += mode(ain, limit:k(k0 * (1 + 0.5 * ks), 20, 14000), kq) + mode(ain, limit:k(k0 * (1 + 2 * ks), 20, 14000), kq) + mode(ain, limit:k(k0 * (1 + 4 * ks), 20, 14000), kq) + mode(ain, limit:k(k0 * (1 + 8 * ks), 20, 14000), kq)
  aL = tanh(aL * 0.6 / sqrt(kq))
  aR = tanh(aR * 0.6 / sqrt(kq))
''', 0.5)
effect('Two-stage amp', 'Distortion', 'a preamp into a speaker-like filter: from warm to furious', '''
chn_k "gain", 1, 3, 8, 1, 200
chn_k "bass", 1, 3, 120, 30, 600 ; Hz
chn_k "treble", 1, 3, 4500, 1000, 12000 ; Hz
chn_k "level", 1, 2, 0.6, 0, 1.5
''', '''
  kg = chnget:k("gain")
  kl = chnget:k("level") / (1 + log10(kg) * 0.4)
  aL = distort1(atone(ainL, chnget:k("bass")), kg, 1, 0.1, 0.2)
  aR = distort1(atone(ainR, chnget:k("bass")), kg, 1, 0.1, 0.2)
  aL = tanh(atone(aL * 2, 60))
  aR = tanh(atone(aR * 2, 60))
  aL = butlp(butlp(aL, chnget:k("treble")), chnget:k("treble") * 1.3) * kl
  aR = butlp(butlp(aR, chnget:k("treble")), chnget:k("treble") * 1.3) * kl
''', None)
effect('Broken radio', 'Distortion', 'few bits, few samples and a narrow little speaker', '''
chn_k "rate", 1, 3, 6000, 300, 24000 ; Hz
chn_k "bits", 1, 2, 5, 1, 12
chn_k "narrow", 1, 2, 0.6, 0, 1
chn_k "static", 1, 2, 0.1, 0, 1
''', '''
  kfold = sr / chnget:k("rate")
  kb = 2 ^ (chnget:k("bits") - 1)
  kn = chnget:k("narrow")
  ast = noise:a(chnget:k("static") * 0.05, 0.3) * (1 + dust2:k(1, 6))
  aL = fold(round(ainL * kb) / kb, kfold) + ast
  aR = fold(round(ainR * kb) / kb, kfold) + ast
  aL = butlp(buthp(aL, 30 + kn * 500), 16000 - kn * 13000)
  aR = butlp(buthp(aR, 30 + kn * 500), 16000 - kn * 13000)
''', 1)
effect('Harmonizer', 'Pitch and spectral', 'two more voices, any interval away, that stay in time', '''
chn_k "first", 1, 1, 4, -24, 24 ; st
chn_k "second", 1, 1, 7, -24, 24 ; st
chn_k "voices", 1, 2, 0.7, 0, 1
chn_k "keep_voice", 1, 1, 1, 0, 1
''', '''
  ain = (ainL + ainR) * 0.5
  fin = pvsanal(ain, 2048, 512, 2048, 1)
  kk = chnget:k("keep_voice")
  f1 = pvscale(fin, 2 ^ (chnget:k("first") / 12), kk)
  f2 = pvscale(fin, 2 ^ (chnget:k("second") / 12), kk)
  a1 = pvsynth(f1) * chnget:k("voices")
  a2 = pvsynth(f2) * chnget:k("voices")
  aL = delay(ainL, 0.0427) + a1 + a2 * 0.3
  aR = delay(ainR, 0.0427) + a2 + a1 * 0.3
''', 1)
effect('Vocoder', 'Pitch and spectral', 'your sound shapes a chord of saws: robots and talking synths', '''
chn_k "note", 1, 1, 48, 24, 72
chn_k "chord", 1, 1, 1, 0, 3
chn_k "bright", 1, 2, 0.5, 0, 1
chn_k "level", 1, 2, 1, 0, 3
''', '''
  k0 = chnget:k("note")
  kc = chnget:k("chord")
  k1 = kc == 0 ? 0 : kc == 1 ? 3 : kc == 2 ? 4 : 5
  k2 = kc == 0 ? 12 : 7
  acar = vco2:a(0.4, cpsmidinn(k0)) + vco2:a(0.3, cpsmidinn(k0 + k1)) + vco2:a(0.3, cpsmidinn(k0 + k2)) + noise:a(chnget:k("bright") * 0.15, 0)
  ain = (ainL + ainR) * 0.5
  fvoice = pvsanal(ain, 1024, 256, 1024, 1)
  fcar = pvsanal(acar, 1024, 256, 1024, 1)
  fout = pvsvoc(fvoice, fcar, 1, 1)
  aL = pvsynth(fout) * chnget:k("level")
  aR = aL
''', 1)
effect('Time freeze', 'Pitch and spectral', 'turn Hold up and the moment stays, blurred at the edges', '''
chn_k "hold", 1, 1, 0, 0, 1
chn_k "blur", 1, 2, 0.3, 0, 1.5 ; s
chn_k "shift", 1, 1, 0, -12, 12 ; st
''', '''
  fL = pvsanal(ainL, 2048, 512, 2048, 1)
  fR = pvsanal(ainR, 2048, 512, 2048, 1)
  kh = chnget:k("hold")
  fL2 = pvsblur(pvsfreeze(fL, kh, kh), chnget:k("blur"), 2)
  fR2 = pvsblur(pvsfreeze(fR, kh, kh), chnget:k("blur"), 2)
  ks = 2 ^ (chnget:k("shift") / 12)
  aL = pvsynth(pvscale(fL2, ks))
  aR = pvsynth(pvscale(fR2, ks))
''', 1)
effect('Dust', 'Granular', 'the last two seconds, crumbled', '''
chn_k "grains", 1, 3, 20, 1, 80 ; Hz
chn_k "size", 1, 3, 90, 10, 500 ; ms
chn_k "reach", 1, 2, 0.4, 0, 1.4 ; s
chn_k "pitch", 1, 2, 0, -24, 24 ; st
chn_k "random_pitch", 1, 2, 0, 0, 12 ; st
''', '''
  aph = phasor:a(sr / ftlen(gibuf))
  tablew (ainL + ainR) * 0.6, aph, gibuf, 1
  kph = downsamp(aph)
  schedkwhen metro(chnget:k("grains")), 0, 60, 2, random:k(0, 0.02), chnget:k("size") / 1000, kph, chnget:k("reach"), chnget:k("pitch") + random:k(-1, 1) * chnget:k("random_pitch")
  aL = gaL
  aR = gaR
  clear gaL, gaR
''', 0.6, '''
gibuf = ftgen(0, 0, 131072, 2, 0)
gihann = ftgen(0, 0, 8192, 20, 2, 1)
gaL init 0
gaR init 0

instr 2 ; one grain
  irate = 2 ^ (p6 / 12)
  ilen = ftlen(gibuf)
  iback = 0.03 + random:i(0, p5) + max:i(0, irate - 1) * p3
  aread = phasor:a(sr / ilen * irate, frac(p4 - iback * sr / ilen + 2))
  asig = table3:a(aread, gibuf, 1, 0, 1) * table3:a(line:a(0, p3, 1), gihann, 1)
  ipan = random:i(0, 1)
  gaL += asig * sqrt(ipan) * 0.5
  gaR += asig * sqrt(1 - ipan) * 0.5
endin
''')
effect('Jet', 'Modulation', 'a flanger with strong feedback', '''
chn_k "speed", 1, 3, 0.2, 0.02, 8 ; Hz
chn_k "depth", 1, 2, 3, 0, 8 ; ms
chn_k "feedback", 1, 2, 0.7, -0.95, 0.95
''', '''
  kd = chnget:k("depth") * 0.5
  aL = tanh(flanger(ainL, interp((kd + 0.1 + lfo:k(kd, chnget:k("speed"))) / 1000), chnget:k("feedback"), 0.05))
  aR = tanh(flanger(ainR, interp((kd + 0.1 - lfo:k(kd, chnget:k("speed"))) / 1000), chnget:k("feedback"), 0.05))
''', 0.5)
effect('Deep phaser', 'Modulation', 'up to twenty-four stages', '''
chn_k "speed", 1, 3, 0.3, 0.02, 8 ; Hz
chn_k "from", 1, 3, 200, 50, 2000 ; Hz
chn_k "width", 1, 2, 3, 0, 5 ; oct
chn_k "feedback", 1, 2, 0.5, -0.9, 0.9
''', '''
  k1 = limit:k(chnget:k("from") * 2 ^ (chnget:k("width") * (0.5 + lfo:k(0.5, chnget:k("speed")))), 20, 15000)
  k2 = limit:k(chnget:k("from") * 2 ^ (chnget:k("width") * (0.5 - lfo:k(0.5, chnget:k("speed")))), 20, 15000)
  aL = tanh(phaser1(ainL, k1, 12, chnget:k("feedback")))
  aR = tanh(phaser1(ainR, k2, 12, chnget:k("feedback")))
''', 0.5)
effect('Rotary speaker', 'Modulation', 'a horn and a drum turning in a wooden box', '''
chn_k "fast", 1, 1, 0, 0, 1
chn_k "depth", 1, 2, 0.7, 0, 1
chn_k "drive", 1, 2, 0.2, 0, 1
''', '''
  ain = tanh((ainL + ainR) * 0.5 * (1 + chnget:k("drive") * 6)) / (1 + chnget:k("drive") * 2)
  kf = chnget:k("fast")
  khorn = phasor:k(port:k(kf == 1 ? 6.7 : 0.8, 0.6))
  kdrum = phasor:k(port:k(kf == 1 ? 5.7 : 0.66, 1.5))
  kd = chnget:k("depth")
  ahi = buthp(ain, 800)
  alo = butlp(ain, 800)
  ks = sin(2 * $M_PI * khorn)
  kc = cos(2 * $M_PI * khorn)
  kl = sin(2 * $M_PI * kdrum)
  a1 = vdelay3(ahi, interp(2 + ks * kd * 0.6), 20) * (1 - kd * 0.4 + ks * kd * 0.4)
  a2 = vdelay3(ahi, interp(2 + kc * kd * 0.6), 20) * (1 - kd * 0.4 + kc * kd * 0.4)
  alo = alo * (1 - kd * 0.25 + kl * kd * 0.25)
  aL = a1 + alo
  aR = a2 + alo
''', 1)
effect('Glue compressor', 'Dynamics', 'holds a whole mix or a drum bus together', '''
chn_k "threshold", 1, 2, -18, -50, 0 ; dB
chn_k "ratio", 1, 3, 3, 1, 20
chn_k "attack", 1, 3, 10, 0.5, 100 ; ms
chn_k "release", 1, 3, 150, 20, 1000 ; ms
chn_k "make_up", 1, 2, 4, 0, 24 ; dB
''', '''
  acontrol = max:a(abs(ainL), abs(ainR))
  klev = k(follow2(acontrol, chnget:k("attack") / 1000, chnget:k("release") / 1000))
  kover = max:k(0, dbfsamp(max:k(klev, 0.00001)) - chnget:k("threshold"))
  kgain = ampdbfs(-kover * (1 - 1 / chnget:k("ratio")) + chnget:k("make_up"))
  aL = tanh(ainL * interp(kgain))
  aR = tanh(ainR * interp(kgain))
''', None)
effect('Beat slicer', 'Dynamics', 'cuts the sound into sixteenths of the song, and leaves some out', '''
chn_k "steps", 1, 1, 4, 1, 8
chn_k "chance", 1, 2, 0.7, 0, 1
chn_k "length", 1, 2, 0.6, 0.05, 1
''', '''
  kb = chnget:k("beat") * chnget:k("steps")
  kon init 1
  if changed2(int(kb)) == 1 then
    kon = random:k(0, 1) < chnget:k("chance") ? 1 : 0
  endif
  kgate = frac(kb) < chnget:k("length") ? kon : 0
  if chnget:k("playing") == 0 then
    kgate = 1
  endif
  agate = interp(lineto(kgate, 0.004))
  aL = ainL * agate
  aR = ainR * agate
''', None)
print(len(glob.glob(out + '/*.csd')), 'patches')
