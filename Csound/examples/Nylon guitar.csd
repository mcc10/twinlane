<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Plucks - a waveguide string, plucked where you choose

chn_k "pluck_at", 1, 2, 0.2, 0.05, 0.5
chn_k "pickup", 1, 2, 0.3, 0.05, 0.95
chn_k "damping", 1, 2, 0.35, 0.05, 0.95
chn_k "body", 1, 2, 0.4, 0, 1

instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  asig = wgpluck2(chnget:i("pluck_at"), 0.8, icps, chnget:k("pickup"), chnget:k("damping"))
  asig = dcblock2(asig)
  kb = chnget:k("body")
  abody = mode(asig, 105, 12) * 0.02 + mode(asig, 205, 14) * 0.012 + mode(asig, 390, 16) * 0.006
  asig = (asig + abody * kb) * linsegr:a(1, 0.12, 0) * iamp * 0.6
  outs asig, asig
endin

</CsInstruments>
</CsoundSynthesizer>
