<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Basses - a thick saw through a diode ladder that snaps shut

chn_k "cutoff", 1, 3, 300, 40, 4000 ; Hz
chn_k "resonance", 1, 2, 6, 0, 14
chn_k "snap", 1, 2, 3, 0, 6 ; oct
chn_k "decay", 1, 3, 250, 30, 2000 ; ms
chn_k "drive", 1, 2, 0.4, 0, 1

instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  asig = vco2:a(0.5, icps) + vco2:a(0.4, icps * 0.5, 2, 0.45)
  kenv = expsegr:k(1, chnget:i("decay") / 1000, 0.001, 0.05, 0.001)
  kcut = limit:k(chnget:k("cutoff") * 2 ^ (chnget:k("snap") * kenv * iamp), 20, 16000)
  asig = diodeladder(asig, kcut, chnget:k("resonance"), 1, 1 + chnget:k("drive") * 6)
  aenv = linsegr:a(0, 0.003, 1, 0.05, 0)
  asig = tanh(asig * (1 + chnget:k("drive") * 3)) * aenv * iamp * 0.6
  outs asig, asig
endin

</CsInstruments>
</CsoundSynthesizer>
