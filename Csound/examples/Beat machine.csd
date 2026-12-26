<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Generative - writes a new rhythm around your note. Hold one while the song plays

chn_k "density", 1, 2, 0.55, 0, 1
chn_k "swing", 1, 2, 0.15, 0, 0.6
chn_k "repeat", 1, 2, 0.7, 0, 1
chn_k "bright", 1, 3, 1800, 200, 9000 ; Hz

gkplan[] init 16
instr 1
  inote = notnum()
  iamp = veloc:i(0, 1)
  kbeat = chnget:k("beat")
  kstep = int(kbeat * 4 - (int(kbeat * 4) % 2 == 1 ? chnget:k("swing") : 0))
  if chnget:k("playing") == 1 && changed2(kstep) == 1 && kstep >= 0 then
    kslot = kstep % 16
    if random:k(0, 1) > chnget:k("repeat") then                    ; now and then a step is thought up again
      gkplan[kslot] = random:k(0, 1)
    endif
    if gkplan[kslot] > 1 - chnget:k("density") * (kslot % 4 == 0 ? 1.4 : 1) then
      event "i", 2, 0, 0.3, inote + int(gkplan[kslot] * 37) % 4 * 7 - 7, iamp * (kslot % 4 == 0 ? 1 : 0.6)
    endif
  endif
endin
instr 2
  icps = cpsmidinn(p4)
  kenv = expseg:k(1, p3, 0.001)
  asig = vco2:a(0.5, icps, 2, 0.3)
  asig = tanh(moogladder(asig, 100 + chnget:k("bright") * kenv, 0.4) * 3) * kenv * p5 * 0.6
  ip = random:i(0.3, 0.7)
  outs asig * ip, asig * (1 - ip)
endin

</CsInstruments>
</CsoundSynthesizer>
