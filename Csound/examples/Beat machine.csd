<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Generative - a drummer that keeps changing its beat. Hold a note while the song plays: the note tunes the drums

chn_k "density", 1, 2, 0.55, 0, 1
chn_k "swing", 1, 2, 0.15, 0, 0.6
chn_k "change", 1, 2, 0.15, 0, 1 ; how often a step is thought up again
chn_k "bright", 1, 3, 6000, 1500, 12000 ; Hz

gkplan[] init 48                                       ; 16 steps each for kick, snare and hat
gkodds[] fillarray 1,0,0.3,0.2, 0.05,0.1,0.4,0.4, 0.5,0.1,0.8,0.1, 0.05,0.15,0.3,0.2, \
                   0,0.05,0.05,0.2, 1,0.05,0.05,0.4, 0,0.2,0.05,0.1, 1,0.1,0.15,0.4, \
                   1,0.6,1,0.6, 1,0.6,1,0.6, 1,0.6,1,0.6, 1,0.6,1,0.6
instr 1
  inote = notnum()
  iamp = veloc:i(0, 1)
  if timeinstk() == 1 then                             ; a beat to begin with
    kn = 0
    while kn < 48 do
      gkplan[kn] = random:k(0.02, 1)
      kn += 1
    od
  endif
  kbeat = chnget:k("beat")
  kstep = int(kbeat * 4 - (int(kbeat * 4) % 2 == 1 ? chnget:k("swing") : 0) + 0.001)
  if chnget:k("playing") == 1 && changed2(kstep) == 1 && kstep >= 0 then
    kslot = kstep % 16
    kdrum = 0
    while kdrum < 3 do
      kat = kdrum * 16 + kslot
      if random:k(0, 1) < chnget:k("change") then
        gkplan[kat] = random:k(0.02, 1)
      endif
      kodds = gkodds[kat]
      if kodds == 1 || gkplan[kat] < kodds * chnget:k("density") * 1.8 then
        event "i", 2 + kdrum, 0, 0.3, 2 ^ ((inote - 48) / 24), iamp * (kodds == 1 ? 1 : 0.55)
      endif
      kdrum += 1
    od
  endif
endin
instr 2 ; kick
  asig = poscil(expseg:k(1, p3, 0.001), p4 * expseg:k(240, 0.04, 58, 1, 45))
  asig = tanh(asig * 2) * p5 * 0.6
  outs asig, asig
endin
instr 3 ; snare
  asig = butterbp(rand:a(1), chnget:i("bright") * 0.4, 2500) * expseg:k(1, 0.18, 0.001, 1, 0.001) + poscil(expseg:k(0.6, 0.1, 0.001, 1, 0.001), 190 * p4)
  asig *= p5 * 0.55
  outs asig, asig
endin
instr 4 ; hat
  asig = butterhp(rand:a(1), chnget:i("bright")) * expseg:k(1, 0.05, 0.001, 1, 0.001) * p5 * 0.25
  outs asig * 0.8, asig
endin

</CsInstruments>
</CsoundSynthesizer>
