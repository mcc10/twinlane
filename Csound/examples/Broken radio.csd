<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Distortion - few bits, few samples and a narrow little speaker

chn_k "rate", 1, 3, 6000, 300, 24000 ; Hz
chn_k "bits", 1, 2, 5, 1, 12
chn_k "narrow", 1, 2, 0.6, 0, 1
chn_k "static", 1, 2, 0.1, 0, 1
chn_k "mix", 1, 2, 1, 0, 1

instr 1
  ainL, ainR ins
  kfold = sr / chnget:k("rate")
  kb = 2 ^ (chnget:k("bits") - 1)
  kn = chnget:k("narrow")
  ast = noise:a(chnget:k("static") * 0.05, 0.3) * (1 + dust2:k(1, 6))
  aL = fold(round(ainL * kb) / kb, kfold) + ast
  aR = fold(round(ainR * kb) / kb, kfold) + ast
  aL = butlp(buthp(aL, 30 + kn * 500), 16000 - kn * 13000)
  aR = butlp(buthp(aR, 30 + kn * 500), 16000 - kn * 13000)
  kmix = chnget:k("mix")
  outs ainL + (aL - ainL) * kmix, ainR + (aR - ainR) * kmix
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
