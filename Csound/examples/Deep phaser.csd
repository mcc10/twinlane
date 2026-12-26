<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Modulation - up to twenty-four stages

chn_k "speed", 1, 3, 0.3, 0.02, 8 ; Hz
chn_k "from", 1, 3, 200, 50, 2000 ; Hz
chn_k "width", 1, 2, 3, 0, 5 ; oct
chn_k "feedback", 1, 2, 0.5, -0.9, 0.9
chn_k "mix", 1, 2, 0.5, 0, 1

instr 1
  ainL, ainR ins
  k1 = limit:k(chnget:k("from") * 2 ^ (chnget:k("width") * (0.5 + lfo:k(0.5, chnget:k("speed")))), 20, 15000)
  k2 = limit:k(chnget:k("from") * 2 ^ (chnget:k("width") * (0.5 - lfo:k(0.5, chnget:k("speed")))), 20, 15000)
  aL = tanh(phaser1(ainL, k1, 12, chnget:k("feedback")))
  aR = tanh(phaser1(ainR, k2, 12, chnget:k("feedback")))
  kmix = chnget:k("mix")
  outs ainL + (aL - ainL) * kmix, ainR + (aR - ainR) * kmix
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
