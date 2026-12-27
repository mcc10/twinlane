; ticking beat
; the song's place, in beats, is in the channel "beat". Every sixteenth starts a drum
instr clock
  ksix = int(chnget:k("beat") * 4 + 0.001)
  if changed2(ksix) == 1 then
    if ksix % 8 == 0 || ksix % 16 == 6 then
      schedulek("kick", 0, 0.3)
    endif
    if ksix % 8 == 4 then
      schedulek("snare", 0, 0.2)
    endif
    schedulek("hat", 0, 0.05)
  endif
endin
instr kick
  asig = poscil(expseg:k(0.8, p3, 0.001), expseg:k(220, 0.05, 50, 1, 45))
  outs asig, asig
endin
instr snare
  asig = butterbp(rand:a(expseg:k(0.9, p3, 0.001)), 1900, 1500) + poscil(expseg:k(0.3, 0.09, 0.001), 190)
  outs asig, asig
endin
instr hat
  asig = butterhp(rand:a(expseg:k(0.15, p3, 0.001)), 7000)
  outs asig, asig
endin
schedule("clock", 0, -1)
