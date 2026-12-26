<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Physical models - a bar of any stiffness, struck anywhere

chn_k "stiffness", 1, 3, 40, 5, 200
chn_k "strike", 1, 2, 0.3, 0.05, 0.95
chn_k "ring", 1, 3, 3, 0.3, 10 ; s
chn_k "tremolo", 1, 2, 0.3, 0, 1

instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  ir = chnget:i("ring")
  asig = 0
  im1 = icps * ir * 0.7
  aex = linseg:a(0, 0.0008, 1, 0.0012 + (1 - iamp) * 0.002, 0, 1, 0)
  ist = chnget:i("stiffness") / 40
  a1 = mode(aex, icps, im1) * abs(sin($M_PI * chnget:i("strike")))
  a2 = mode(aex, limit:i(icps * (1 + 2.98 * ist ^ 0.3), 20, 15000), im1 * 0.8) * 0.5 * abs(sin(2 * $M_PI * chnget:i("strike")))
  a3 = mode(aex, limit:i(icps * (1 + 8.9 * ist ^ 0.3), 20, 15000), im1 * 0.5) * 0.25 * abs(sin(3 * $M_PI * chnget:i("strike")))
  asig = (a1 + a2 + a3) * 0.02 * iamp * linsegr:a(1, 0.4, 0)
  asig = tanh(asig * 3) * 0.6
  kt = chnget:k("tremolo") * 0.5
  outs asig * (1 - kt + lfo:k(kt, 5)), asig * (1 - kt - lfo:k(kt, 5))
  xtratim 0.4
endin

</CsInstruments>
</CsoundSynthesizer>
