<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Reverbs - the tail turns into a choir an octave up

chn_k "length", 1, 2, 0.9, 0.5, 0.98
chn_k "ice", 1, 2, 0.5, 0, 1
chn_k "interval", 1, 1, 12, -12, 24 ; st
chn_k "mix", 1, 2, 0.4, 0, 1

instr 1
  ainL, ainR ins
  aL init 0
  aR init 0
  f1 = pvsanal((aL + aR) * 0.5, 2048, 512, 2048, 1)
  f2 = pvscale(f1, 2 ^ (chnget:k("interval") / 12))
  aup = tone(pvsynth(f2), 7000) * chnget:k("ice") * 0.3
  aL, aR reverbsc ainL + tanh(aup), ainR + tanh(aup), chnget:k("length"), 10000
  kmix = chnget:k("mix")
  outs ainL + (aL - ainL) * kmix, ainR + (aR - ainR) * kmix
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
