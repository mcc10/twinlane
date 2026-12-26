<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Pitch and spectral - your sound shapes a chord of saws: robots and talking synths

chn_k "note", 1, 1, 48, 24, 72
chn_k "chord", 1, 1, 1, 0, 3
chn_k "bright", 1, 2, 0.5, 0, 1
chn_k "level", 1, 2, 1, 0, 3
chn_k "mix", 1, 2, 1, 0, 1

instr 1
  ainL, ainR ins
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
  kmix = chnget:k("mix")
  outs ainL + (aL - ainL) * kmix, ainR + (aR - ainR) * kmix
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
