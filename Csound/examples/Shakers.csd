<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Drums - beads, bells and bamboo, each a little different every time. Notes choose: C bamboo, D shaker, E sleigh bells, F guiro, G tambourine

chn_k "amount", 1, 2, 0.8, 0.1, 1
chn_k "damp", 1, 2, 0.3, 0, 1

instr 1
  iamp = veloc:i(0, 1)
  ik = notnum() % 12
  id = chnget:i("damp")
  asig = 0
  if ik < 2 then
    asig = bamboo(0.6, 0.01, 0, id * 0.05) * 2
  elseif ik < 4 then
    asig = cabasa(0.8, 0.01, 200, 0.5 + (1 - id) * 0.45) * 3
  elseif ik < 5 then
    asig = sleighbells(0.6, 0.01, 0, id * 0.05) * 1.5
  elseif ik < 7 then
    asig = guiro(0.6, 0.01) * 2
  else
    asig = tambourine(0.6, 0.01, 0, id * 0.05) * 1.5
  endif
  xtratim 0.5
  asig = tanh(asig * chnget:k("amount")) * iamp * linsegr:a(1, 0.5, 0) * 0.8
  outs asig, asig
endin

</CsInstruments>
</CsoundSynthesizer>
