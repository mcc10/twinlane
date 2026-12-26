<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Drums - on the notes of a drum machine: 36 kick, 38 snare, 42 and 46 hats, 45 and 48 toms, 39 clap, 56 bell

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

</CsInstruments>
</CsoundSynthesizer>
