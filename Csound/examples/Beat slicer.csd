<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Dynamics - cuts the sound into sixteenths of the song, and leaves some out

chn_k "steps", 1, 1, 4, 1, 8
chn_k "chance", 1, 2, 0.7, 0, 1
chn_k "length", 1, 2, 0.6, 0.05, 1

instr 1
  ainL, ainR ins
  kb = chnget:k("beat") * chnget:k("steps")
  kon init 1
  if changed2(int(kb)) == 1 then
    kon = random:k(0, 1) < chnget:k("chance") ? 1 : 0
  endif
  kgate = frac(kb) < chnget:k("length") ? kon : 0
  if chnget:k("playing") == 0 then
    kgate = 1
  endif
  agate = interp(lineto(kgate, 0.004))
  aL = ainL * agate
  aR = ainR * agate
  outs aL, aR
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
