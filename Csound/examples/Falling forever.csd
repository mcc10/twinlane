<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Generative - a tone that rises or falls without end and never gets anywhere

chn_k "speed", 1, 2, -0.1, -1, 1 ; oct/s
chn_k "width", 1, 2, 5, 2, 8 ; oct
chn_k "bright", 1, 2, 0.3, 0, 1
chn_k "attack", 1, 3, 400, 1, 3000 ; ms
chn_k "release", 1, 3, 1200, 10, 6000 ; ms

gibell = ftgen(0, 0, 16384, 20, 6, 1, 0.8)
gihann = ftgen(0, 0, 8192, 20, 2, 1)
gisine = ftgen(0, 0, 8192, 10, 1)
gisaw = ftgen(0, 0, 8192, 10, 1, 0.5, 0.33, 0.25, 0.2, 0.17)

; how a note starts and ends, the same in every voice
opcode envelope, a, 0
  kenv = madsr:k(max:i(0.002, chnget:i("attack") / 1000), 0.3, 0.8, max:i(0.01, chnget:i("release") / 1000))
  xout a(kenv)
endop

instr 1
  iamp = veloc:i(0, 1) * 0.4
  icps = cpsmidi()
  a1 = hsboscil(0.5, 0, chnget:k("speed"), icps, gisine, gihann, 8)
  a2 = hsboscil(0.5, 0, chnget:k("speed") * 0.97, icps * 1.5, gisaw, gihann, 6)
  asig = (a1 + a2 * chnget:k("bright")) * envelope() * iamp
  aL = vdelay3(asig, a(8 + lfo:k(3, 0.3)), 30)
  outs asig, aL
endin

</CsInstruments>
</CsoundSynthesizer>
