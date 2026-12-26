<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Pads - a string machine: two saws a voice through a slow ensemble

chn_k "cutoff", 1, 3, 2200, 200, 12000 ; Hz
chn_k "ensemble", 1, 2, 0.5, 0, 1
chn_k "space", 1, 2, 0.3, 0, 1
chn_k "attack", 1, 3, 500, 1, 3000 ; ms
chn_k "release", 1, 3, 1200, 10, 6000 ; ms

gaL init 0
gaR init 0

; how a note starts and ends, the same in every voice
opcode envelope, a, 0
  kenv = madsr:k(max:i(0.002, chnget:i("attack") / 1000), 0.3, 0.8, max:i(0.01, chnget:i("release") / 1000))
  xout a(kenv)
endop

; one room for all voices
instr 99
  k1 = chnget:k("space")
  aL, aR reverbsc gaL, gaR, 0.86, 9000
  outs aL * k1, aR * k1
  clear gaL, gaR
endin
schedule(99, 0, -1)

instr 1
  iamp = veloc:i(0, 1) * 0.3
  icps = cpsmidi()
  asig = vco2:a(0.5, icps) + vco2:a(0.5, icps * 1.003)
  asig = zdf2pole(asig, chnget:k("cutoff"), 0.6) * envelope() * iamp
  kd = chnget:k("ensemble") * 3
  aL = vdelay3(asig, a(6 + lfo:k(kd, 0.61) + lfo:k(kd * 0.2, 5.7)), 30)
  aR = vdelay3(asig, a(7 + lfo:k(kd, 0.53) + lfo:k(kd * 0.2, 6.1)), 30)
  outs aL, aR
  gaL += aL
  gaR += aR
endin

</CsInstruments>
</CsoundSynthesizer>
