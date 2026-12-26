<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Basses - grains shaped like a throat: every note says something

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

</CsInstruments>
</CsoundSynthesizer>
