<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Plucks - a bright string whose pitch relaxes after the attack

chn_k "bend", 1, 2, 0.4, 0, 2 ; st
chn_k "bright", 1, 3, 7000, 500, 15000 ; Hz
chn_k "ring", 1, 3, 2500, 200, 9000 ; ms

instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  kbend = expseg:k(2 ^ (chnget:i("bend") / 12), 0.12, 1, 1, 1)
  asig = pluck(0.8, icps * kbend, icps * 0.98, 0, 1)
  asig = tone(asig, chnget:k("bright")) * expseg:a(1, chnget:i("ring") / 1000, 0.001, 1, 0.001)
  asig = asig * linsegr:a(1, 0.15, 0) * iamp * 0.6
  outs asig, asig
endin

</CsInstruments>
</CsoundSynthesizer>
