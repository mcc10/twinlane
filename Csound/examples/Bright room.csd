<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Reverbs - a small lively space for drums and guitars

chn_k "size", 1, 2, 0.6, 0, 0.97
chn_k "damping", 1, 2, 0.3, 0, 1
chn_k "mix", 1, 2, 0.3, 0, 1

instr 1
  ainL, ainR ins
  aL, aR freeverb ainL, ainR, chnget:k("size"), chnget:k("damping")
  kmix = chnget:k("mix")
  outs ainL + (aL - ainL) * kmix, ainR + (aR - ainR) * kmix
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
