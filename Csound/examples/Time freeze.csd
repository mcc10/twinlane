<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Pitch and spectral - turn Hold up and the moment stays, blurred at the edges

chn_k "hold", 1, 1, 0, 0, 1
chn_k "blur", 1, 2, 0.3, 0, 1.5 ; s
chn_k "shift", 1, 1, 0, -12, 12 ; st
chn_k "mix", 1, 2, 1, 0, 1

instr 1
  ainL, ainR ins
  fL = pvsanal(ainL, 2048, 512, 2048, 1)
  fR = pvsanal(ainR, 2048, 512, 2048, 1)
  kh = chnget:k("hold")
  fL2 = pvsblur(pvsfreeze(fL, kh, kh), chnget:k("blur"), 2)
  fR2 = pvsblur(pvsfreeze(fR, kh, kh), chnget:k("blur"), 2)
  ks = 2 ^ (chnget:k("shift") / 12)
  aL = pvsynth(pvscale(fL2, ks))
  aR = pvsynth(pvscale(fR2, ks))
  kmix = chnget:k("mix")
  outs ainL + (aL - ainL) * kmix, ainR + (aR - ainR) * kmix
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
