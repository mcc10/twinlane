<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Distortion - a preamp into a speaker-like filter: from warm to furious

chn_k "gain", 1, 3, 8, 1, 200
chn_k "bass", 1, 3, 120, 30, 600 ; Hz
chn_k "treble", 1, 3, 4500, 1000, 12000 ; Hz
chn_k "level", 1, 2, 0.6, 0, 1.5

instr 1
  ainL, ainR ins
  kg = chnget:k("gain")
  kl = chnget:k("level") / (1 + log10(kg) * 0.4)
  aL = distort1(atone(ainL, chnget:k("bass")), kg, 1, 0.1, 0.2)
  aR = distort1(atone(ainR, chnget:k("bass")), kg, 1, 0.1, 0.2)
  aL = tanh(atone(aL * 2, 60))
  aR = tanh(atone(aR * 2, 60))
  aL = butlp(butlp(aL, chnget:k("treble")), chnget:k("treble") * 1.3) * kl
  aR = butlp(butlp(aR, chnget:k("treble")), chnget:k("treble") * 1.3) * kl
  outs aL, aR
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
