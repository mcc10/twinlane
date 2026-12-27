; slow strings
; a chord that changes every two bars, bowed by many saws
instr conductor
  kbar = int(chnget:k("beat") / 8 + 0.001)
  if changed2(kbar) == 1 then
    kroot = 45 + (kbar % 2) * -4
    schedulek("bow", 0, 480 / max(40, chnget:k("bpm")) + 1.5, kroot)
    schedulek("bow", 0, 480 / max(40, chnget:k("bpm")) + 1.5, kroot + 7)
    schedulek("bow", 0, 480 / max(40, chnget:k("bpm")) + 1.5, kroot + 15)
    schedulek("bow", 0, 480 / max(40, chnget:k("bpm")) + 1.5, kroot + 19)
  endif
endin
instr bow
  aenv = linsegr:a(0, 1.2, 0.05, p3 - 2.7, 0.05, 1.4, 0)
  kfreq = cpsmidinn(p4)
  aL = vco2(1, kfreq * 1.003) + vco2(1, kfreq * 0.996)
  aR = vco2(1, kfreq * 0.998) + vco2(1, kfreq * 1.005)
  kcut = 700 + 500 * lfo:k(1, 0.13)
  outs moogladder(aL, kcut, 0.1) * aenv, moogladder(aR, kcut, 0.1) * aenv
endin
schedule("conductor", 0, -1)
