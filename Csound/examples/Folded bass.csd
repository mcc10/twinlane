<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Basses - a sine bent by a polynomial: from smooth to gnarled

chn_k "fold", 1, 2, 0.5, 0, 1
chn_k "decay", 1, 3, 500, 40, 4000 ; ms
chn_k "sub", 1, 2, 0.4, 0, 1

instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  kenv = expsegr:k(1, chnget:i("decay") / 1000, 0.05, 0.06, 0.001)
  kidx = chnget:k("fold") * kenv * (0.4 + 0.6 * iamp)
  aosc = poscil:a(0.2 + kidx * 0.8, icps)
  asig = chebyshevpoly(aosc, 0, 1, kidx * 0.6, kidx * 0.7, kidx * 0.4, kidx * 0.5, kidx * 0.25)
  asig = asig * 0.6 + poscil:a(chnget:k("sub") * 0.6, icps / 2)
  aenv = linsegr:a(0, 0.004, 1, 0.06, 0)
  asig = dcblock2(tanh(asig)) * aenv * iamp * 0.6
  outs asig, asig
endin

</CsInstruments>
</CsoundSynthesizer>
