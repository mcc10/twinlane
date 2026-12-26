<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Pads - partials that come and go by themselves

chn_k "shimmer", 1, 3, 0.3, 0.02, 4 ; Hz
chn_k "stretch", 1, 2, 0, 0, 0.05
chn_k "space", 1, 2, 0.4, 0, 1
chn_k "attack", 1, 3, 900, 1, 3000 ; ms
chn_k "release", 1, 3, 2500, 10, 6000 ; ms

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

opcode partials, aa, ikki
  icps, kspeed, kstretch, index xin
  kamp = max:k(0, randi:k(1, kspeed * (1 + index * 0.13), 2)) / sqrt(index)
  kfrq = icps * index * (1 + kstretch * index)
  a1 = poscil:a(kfrq < 12000 ? kamp : 0, kfrq)
  ipan = frac(index * 0.618)
  aL = a1 * sqrt(ipan)
  aR = a1 * sqrt(1 - ipan)
  if index < 14 then
    a2, a3 partials icps, kspeed, kstretch, index + 1
    aL += a2
    aR += a3
  endif
  xout aL, aR
endop

instr 1
  iamp = veloc:i(0, 1) * 0.22
  aL, aR partials cpsmidi(), chnget:k("shimmer"), chnget:k("stretch"), 1
  aenv = envelope() * iamp
  aL *= aenv
  aR *= aenv
  outs aL, aR
  gaL += aL
  gaR += aR
endin

</CsInstruments>
</CsoundSynthesizer>
