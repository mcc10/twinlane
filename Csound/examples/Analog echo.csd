<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Delays - dark, wandering repeats that can howl

chn_k "time", 1, 3, 350, 20, 1500 ; ms
chn_k "repeats", 1, 2, 0.5, 0, 1.1
chn_k "tone", 1, 3, 2500, 300, 12000 ; Hz
chn_k "drift", 1, 2, 0.3, 0, 1
chn_k "mix", 1, 2, 0.35, 0, 1

instr 1
  ainL, ainR ins
  aL init 0
  aR init 0
  atime = interp(port:k(chnget:k("time"), 0.15) + randi:k(chnget:k("drift") * 4, 1.3))
  kfb = chnget:k("repeats")
  aL = vdelay3(tanh(ainL + aL * kfb), atime, 1700)
  aR = vdelay3(tanh(ainR + aR * kfb), atime * 1.013, 1700)
  aL = atone(zdf1pole(aL, chnget:k("tone")), 70)
  aR = atone(zdf1pole(aR, chnget:k("tone")), 70)
  kmix = chnget:k("mix")
  outs ainL + (aL - ainL) * kmix, ainR + (aR - ainR) * kmix
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
