<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Filters - the squelching ladder of a silver box, on anything

chn_k "cutoff", 1, 3, 900, 50, 12000 ; Hz
chn_k "resonance", 1, 2, 8, 0, 16
chn_k "follow", 1, 2, 2, 0, 5 ; oct
chn_k "drive", 1, 2, 0.3, 0, 1

instr 1
  ainL, ainR ins
  kenv = min:k(1, k(follow2((ainL + ainR) * 0.5, 0.005, 0.15)) * 3)
  kcut = limit:k(chnget:k("cutoff") * 2 ^ (kenv * chnget:k("follow")), 30, 16000)
  kd = 1 + chnget:k("drive") * 8
  aL = diodeladder(ainL, kcut, chnget:k("resonance"), 1, kd) * 1.5
  aR = diodeladder(ainR, kcut, chnget:k("resonance"), 1, kd) * 1.5
  outs aL, aR
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
