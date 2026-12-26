<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Dynamics - holds a whole mix or a drum bus together

chn_k "threshold", 1, 2, -18, -50, 0 ; dB
chn_k "ratio", 1, 3, 3, 1, 20
chn_k "attack", 1, 3, 10, 0.5, 100 ; ms
chn_k "release", 1, 3, 150, 20, 1000 ; ms
chn_k "make_up", 1, 2, 4, 0, 24 ; dB

instr 1
  ainL, ainR ins
  acontrol = max:a(abs(ainL), abs(ainR))
  klev = k(follow2(acontrol, chnget:k("attack") / 1000, chnget:k("release") / 1000))
  kover = max:k(0, dbfsamp(max:k(klev, 0.00001)) - chnget:k("threshold"))
  kgain = ampdbfs(-kover * (1 - 1 / chnget:k("ratio")) + chnget:k("make_up"))
  aL = tanh(ainL * interp(kgain))
  aR = tanh(ainR * interp(kgain))
  outs aL, aR
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
