<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Leads - two waves multiplied and clipped, sharp enough to cut through anything

chn_k "ratio", 1, 2, 1.5, 0.5, 6
chn_k "ring", 1, 2, 0.5, 0, 1
chn_k "glare", 1, 2, 0.4, 0, 1
chn_k "attack", 1, 3, 4, 1, 3000 ; ms
chn_k "release", 1, 3, 120, 10, 6000 ; ms

; how a note starts and ends, the same in every voice
opcode envelope, a, 0
  kenv = madsr:k(max:i(0.002, chnget:i("attack") / 1000), 0.3, 0.8, max:i(0.01, chnget:i("release") / 1000))
  xout a(kenv)
endop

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

</CsInstruments>
</CsoundSynthesizer>
