<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Physical models - a bow on a string: press harder, or play nearer the bridge

chn_k "pressure", 1, 2, 3, 1, 5
chn_k "position", 1, 2, 0.127, 0.03, 0.23
chn_k "vibrato", 1, 2, 0.3, 0, 1
chn_k "space", 1, 2, 0.25, 0, 1

gisine = ftgen(0, 0, 4096, 10, 1)
gaL init 0
gaR init 0

; one room for all voices
instr 99
  k1 = chnget:k("space")
  aL, aR reverbsc gaL, gaR, 0.86, 9000
  outs aL * k1, aR * k1
  clear gaL, gaR
endin
schedule(99, 0, -1)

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

</CsInstruments>
</CsoundSynthesizer>
