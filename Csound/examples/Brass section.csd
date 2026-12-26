<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Leads - a rich buzz that brightens as it swells, like brass does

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

</CsInstruments>
</CsoundSynthesizer>
