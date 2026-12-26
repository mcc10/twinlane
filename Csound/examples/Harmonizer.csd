<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Pitch and spectral - two more voices, any interval away, that stay in time

chn_k "first", 1, 1, 4, -24, 24 ; st
chn_k "second", 1, 1, 7, -24, 24 ; st
chn_k "voices", 1, 2, 0.7, 0, 1
chn_k "keep_voice", 1, 1, 1, 0, 1
chn_k "mix", 1, 2, 1, 0, 1

instr 1
  ainL, ainR ins
  ain = (ainL + ainR) * 0.5
  fin = pvsanal(ain, 2048, 512, 2048, 1)
  kk = chnget:k("keep_voice")
  f1 = pvscale(fin, 2 ^ (chnget:k("first") / 12), kk)
  f2 = pvscale(fin, 2 ^ (chnget:k("second") / 12), kk)
  a1 = pvsynth(f1) * chnget:k("voices")
  a2 = pvsynth(f2) * chnget:k("voices")
  aL = delay(ainL, 0.0427) + a1 + a2 * 0.3
  aR = delay(ainR, 0.0427) + a2 + a1 * 0.3
  kmix = chnget:k("mix")
  outs ainL + (aL - ainL) * kmix, ainR + (aR - ainR) * kmix
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
