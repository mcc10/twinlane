<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Leads - seven saws spread over the stereo field

chn_k "detune", 1, 2, 0.3, 0, 1
chn_k "cutoff", 1, 3, 8000, 200, 16000 ; Hz
chn_k "attack", 1, 3, 5, 1, 3000 ; ms
chn_k "release", 1, 3, 200, 10, 6000 ; ms

; how a note starts and ends, the same in every voice
opcode envelope, a, 0
  kenv = madsr:k(max:i(0.002, chnget:i("attack") / 1000), 0.3, 0.8, max:i(0.01, chnget:i("release") / 1000))
  xout a(kenv)
endop

opcode saws, aa, iki   ; one saw, then the next ones, until all have been made
  icps, kdet, index xin
  ipos = index / 6
  asaw = vco2:a(0.14, icps * (1 + kdet * (ipos - 0.5) * 2), 0, 0.5, rnd(0.99))
  aL = asaw * sqrt(1 - ipos)
  aR = asaw * sqrt(ipos)
  if index < 6 then
    a1, a2 saws icps, kdet, index + 1
    aL += a1
    aR += a2
  endif
  xout aL, aR
endop

instr 1
  iamp = veloc:i(0, 1)
  aL, aR saws cpsmidi(), chnget:k("detune") * 0.02, 0
  kcut = chnget:k("cutoff")
  aenv = envelope()
  outs K35_lpf(aL, kcut, 1) * aenv * iamp, K35_lpf(aR, kcut, 1) * aenv * iamp
endin

</CsInstruments>
</CsoundSynthesizer>
