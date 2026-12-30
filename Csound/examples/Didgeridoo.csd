<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Physical models - lips buzzing in a hollow log: move the mouth, sing into it, toot

chn_k "mouth", 1, 2, 0.3, 0, 1
chn_k "wobble", 1, 2, 0.5, 0, 1
chn_k "speed", 1, 3, 3, 0.2, 14 ; Hz
chn_k "growl", 1, 2, 0.2, 0, 1
chn_k "sung_note", 1, 2, 7, -12, 24 ; st
chn_k "breath", 1, 2, 0.25, 0, 1
chn_k "toot", 1, 1, 0, 0, 1
chn_k "space", 1, 2, 0.25, 0, 1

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

; lips buzz into a long tube; the mouth in front of it is two resonances that move; a voice sung into it growls against the drone
instr 1
  iamp = veloc:i(0.2, 1)
  kcps = cpsmidi() * portk(1 + chnget:k("toot") * 1.83, 0.03) * linseg:k(0.94, 0.12, 1, 1, 1) * (1 + randi:k(0.005, 6))
  kcps = limit(kcps, 20, 2000)
  kswing = -lfo:k(1, chnget:k("speed"), 0)
  kshape = limit(chnget:k("mouth") + kswing * chnget:k("wobble") * 0.45 + randi:k(0.06, 2.5), 0, 1)
  kgrowl = chnget:k("growl")
  alips = vco2(0.6, kcps, 2, 0.16) + vco2(0.5, kcps)
  asung = tone(vco2(1, kcps * semitone(chnget:k("sung_note")) * (1 + randi:k(0.01, 7))), 1800)
  aair = pinker() * chnget:k("breath") * (0.35 + max:a(alips, a(0)) * 0.9)
  asig = alips * (1 + asung * kgrowl * 1.8) + asung * kgrowl * 0.5 + aair
  asig -= 0.6 * vdelay3(asig, a(500 / kcps), 60)
  aout = butlp(asig, max:k(kcps * 2.5, 170 * 2.5 ^ kshape)) * 0.9
  kf1 = 290 * 2.62 ^ kshape
  kf2 = 720 * 3.2 ^ kshape
  aout += butbp(asig, kf1, kf1 * 0.22) * 1.5 + butbp(asig, kf2, kf2 * 0.13) * (0.7 + 1.2 * kshape) + butbp(asig, 3100, 620) * kshape * 0.5
  asig = tanh(dcblock2(aout) * 0.7 * (1 - chnget:k("wobble") * 0.35 * (0.5 - 0.5 * kswing))) * linsegr:a(0, 0.06, 1, 0.15, 0) * iamp * 0.5
  outs asig, asig
  gaL += asig * 0.4
  gaR += asig * 0.4
endin

</CsInstruments>
</CsoundSynthesizer>
