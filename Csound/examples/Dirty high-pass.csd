<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Filters - the filter of a small Japanese synth: it screams

chn_k "cutoff", 1, 3, 400, 30, 8000 ; Hz
chn_k "resonance", 1, 2, 6, 1, 10
chn_k "scream", 1, 2, 2, 0.5, 10

instr 1
  ainL, ainR ins
  aL = K35_hpf(ainL, chnget:k("cutoff"), chnget:k("resonance"), 1, chnget:k("scream")) * 0.7
  aR = K35_hpf(ainR, chnget:k("cutoff"), chnget:k("resonance"), 1, chnget:k("scream")) * 0.7
  outs aL, aR
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
