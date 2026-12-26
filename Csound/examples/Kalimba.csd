<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Plucks - small metal tongues on a wooden box

chn_k "ring", 1, 3, 1, 0.2, 5
chn_k "buzz", 1, 2, 0.15, 0, 1
chn_k "wood", 1, 2, 0.4, 0, 1

instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  aex = mpulse(0.8, 0) + noise:a(0.25 * iamp, 0.2) * expseg:a(1, 0.012, 0.001, 1, 0.001)
  iq = chnget:i("ring") * icps
  a1 = mode(aex, icps, iq * 0.5)
  a2 = mode(aex, icps * 5.4 < 15000 ? icps * 5.4 : 15000, iq * 0.4) * 0.12
  ab = tanh(a1 * 0.05 * (1 + chnget:k("buzz") * 40)) * chnget:k("buzz") * 0.2
  aw = mode(aex, 180, 6) * chnget:k("wood") * 0.15
  asig = (a1 * 0.03 + a2 * 0.03 + ab + aw * 0.1) * linsegr:a(1, 0.3, 0) * iamp
  asig = tanh(asig * 40)
  outs asig * 0.5, asig * 0.5
  xtratim 0.3
endin

</CsInstruments>
</CsoundSynthesizer>
