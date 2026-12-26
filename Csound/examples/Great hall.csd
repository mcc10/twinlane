<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Reverbs - long, deep and gently moving

chn_k "length", 1, 2, 0.88, 0.5, 0.99
chn_k "tone", 1, 3, 9000, 1000, 16000 ; Hz
chn_k "wait", 1, 2, 20, 0, 150 ; ms
chn_k "mix", 1, 2, 0.3, 0, 1

instr 1
  ainL, ainR ins
  aw = interp(port:k(max:k(chnget:k("wait"), 0.1), 0.05))
  aL, aR reverbsc vdelay3(ainL, aw, 200), vdelay3(ainR, aw, 200), chnget:k("length"), chnget:k("tone")
  kmix = chnget:k("mix")
  outs ainL + (aL - ainL) * kmix, ainR + (aR - ainR) * kmix
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
