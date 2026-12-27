; bouncing bells
; each bell is hit on a beat and bounces to rest
instr clock
  kbeat = int(chnget:k("beat") + 0.001)
  if changed2(kbeat) == 1 && kbeat % 2 == 0 then
    kpick = int(random:k(0, 4.99))
    schedulek("bounce", 0, 2, 60 + kpick * 3)
  endif
endin
instr bounce
  kgap init 0.35
  ktime init 0
  kamp init 0.3
  if timeinsts() >= ktime then
    schedulek("bell", 0, 0.5, p4, kamp)
    ktime = ktime + kgap
    kgap = max(0.02, kgap * 0.8)
    kamp = kamp * 0.82
  endif
endin
instr bell
  asig = foscili(expseg:k(p5, p3, 0.0005), cpsmidinn(p4), 1, 3.5, expseg:k(3, p3, 0.1))
  aL, aR pan2 asig, random:i(0.2, 0.8)
  outs aL, aR
endin
schedule("clock", 0, -1)
