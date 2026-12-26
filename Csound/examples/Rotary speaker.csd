<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Modulation - a horn and a drum turning in a wooden box

chn_k "fast", 1, 1, 0, 0, 1
chn_k "depth", 1, 2, 0.7, 0, 1
chn_k "drive", 1, 2, 0.2, 0, 1
chn_k "mix", 1, 2, 1, 0, 1

instr 1
  ainL, ainR ins
  ain = tanh((ainL + ainR) * 0.5 * (1 + chnget:k("drive") * 6)) / (1 + chnget:k("drive") * 2)
  kf = chnget:k("fast")
  khorn = phasor:k(port:k(kf == 1 ? 6.7 : 0.8, 0.6))
  kdrum = phasor:k(port:k(kf == 1 ? 5.7 : 0.66, 1.5))
  kd = chnget:k("depth")
  ahi = buthp(ain, 800)
  alo = butlp(ain, 800)
  ks = sin(2 * $M_PI * khorn)
  kc = cos(2 * $M_PI * khorn)
  kl = sin(2 * $M_PI * kdrum)
  a1 = vdelay3(ahi, interp(2 + ks * kd * 0.6), 20) * (1 - kd * 0.4 + ks * kd * 0.4)
  a2 = vdelay3(ahi, interp(2 + kc * kd * 0.6), 20) * (1 - kd * 0.4 + kc * kd * 0.4)
  alo = alo * (1 - kd * 0.25 + kl * kd * 0.25)
  aL = a1 + alo
  aR = a2 + alo
  kmix = chnget:k("mix")
  outs ainL + (aL - ainL) * kmix, ainR + (aR - ainR) * kmix
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
