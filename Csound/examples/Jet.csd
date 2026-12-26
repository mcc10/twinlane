<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Modulation - a flanger with strong feedback

chn_k "speed", 1, 3, 0.2, 0.02, 8 ; Hz
chn_k "depth", 1, 2, 3, 0, 8 ; ms
chn_k "feedback", 1, 2, 0.7, -0.95, 0.95
chn_k "mix", 1, 2, 0.5, 0, 1

instr 1
  ainL, ainR ins
  kd = chnget:k("depth") * 0.5
  aL = tanh(flanger(ainL, interp((kd + 0.1 + lfo:k(kd, chnget:k("speed"))) / 1000), chnget:k("feedback"), 0.05))
  aR = tanh(flanger(ainR, interp((kd + 0.1 - lfo:k(kd, chnget:k("speed"))) / 1000), chnget:k("feedback"), 0.05))
  kmix = chnget:k("mix")
  outs ainL + (aL - ainL) * kmix, ainR + (aR - ainR) * kmix
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
