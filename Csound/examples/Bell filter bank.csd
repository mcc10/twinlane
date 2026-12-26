<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Filters - eight resonators in a chord ring with the sound

chn_k "note", 1, 1, 48, 24, 72
chn_k "ring", 1, 3, 200, 20, 1500
chn_k "spread", 1, 2, 1, 0.5, 2
chn_k "mix", 1, 2, 0.5, 0, 1

instr 1
  ainL, ainR ins
  ain = (ainL + ainR) * 0.5
  k0 = cpsmidinn(chnget:k("note"))
  kq = chnget:k("ring")
  ks = chnget:k("spread")
  aL = 0
  aR = 0
  aL += mode(ain, limit:k(k0, 20, 14000), kq) + mode(ain, limit:k(k0 * (1 + 1 * ks), 20, 14000), kq) + mode(ain, limit:k(k0 * (1 + 3 * ks), 20, 14000), kq) + mode(ain, limit:k(k0 * (1 + 6 * ks), 20, 14000), kq)
  aR += mode(ain, limit:k(k0 * (1 + 0.5 * ks), 20, 14000), kq) + mode(ain, limit:k(k0 * (1 + 2 * ks), 20, 14000), kq) + mode(ain, limit:k(k0 * (1 + 4 * ks), 20, 14000), kq) + mode(ain, limit:k(k0 * (1 + 8 * ks), 20, 14000), kq)
  aL = tanh(aL * 0.6 / sqrt(kq))
  aR = tanh(aR * 0.6 / sqrt(kq))
  kmix = chnget:k("mix")
  outs ainL + (aL - ainL) * kmix, ainR + (aR - ainR) * kmix
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
