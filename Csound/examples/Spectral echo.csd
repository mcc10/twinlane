<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Delays - high and low notes come back at different times

chn_k "time", 1, 2, 0.4, 0.05, 1.9 ; s
chn_k "tilt", 1, 2, 0.5, -1, 1
chn_k "repeats", 1, 2, 0.4, 0, 0.9
chn_k "mix", 1, 2, 0.4, 0, 1

instr 1
  ainL, ainR ins
  aback init 0
  ain = (ainL + ainR) * 0.5
  f1 = pvsanal(ain + aback, 1024, 256, 1024, 1)
  ib, kt pvsbuffer f1, 2
  kd = chnget:k("time")
  kw = chnget:k("tilt") * kd * 0.8
  f2 = pvsbufread(kt - limit:k(kd - kw * 0.5, 0.03, 1.95), ib, 0, 800)
  f3 = pvsbufread(kt - kd, ib, 800, 3000)
  f4 = pvsbufread(kt - limit:k(kd + kw, 0.03, 1.95), ib, 3000, 20000)
  a1 = pvsynth(f2)
  a2 = pvsynth(f3)
  a3 = pvsynth(f4)
  aback = (a1 + a2 + a3) * chnget:k("repeats")
  aL = a1 + a2 + a3 * 0.4
  aR = a1 + a2 * 0.6 + a3
  kmix = chnget:k("mix")
  outs ainL + (aL - ainL) * kmix, ainR + (aR - ainR) * kmix
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
