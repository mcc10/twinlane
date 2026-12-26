<CsoundSynthesizer>
<CsInstruments>
; tl-info effect Granular - the last two seconds, crumbled

chn_k "grains", 1, 3, 20, 1, 80 ; Hz
chn_k "size", 1, 3, 90, 10, 500 ; ms
chn_k "reach", 1, 2, 0.4, 0, 1.4 ; s
chn_k "pitch", 1, 2, 0, -24, 24 ; st
chn_k "random_pitch", 1, 2, 0, 0, 12 ; st
chn_k "mix", 1, 2, 0.6, 0, 1

gibuf = ftgen(0, 0, 131072, 2, 0)
gihann = ftgen(0, 0, 8192, 20, 2, 1)
gaL init 0
gaR init 0

instr 2 ; one grain
  irate = 2 ^ (p6 / 12)
  ilen = ftlen(gibuf)
  iback = 0.03 + random:i(0, p5) + max:i(0, irate - 1) * p3
  aread = phasor:a(sr / ilen * irate, frac(p4 - iback * sr / ilen + 2))
  asig = table3:a(aread, gibuf, 1, 0, 1) * table3:a(line:a(0, p3, 1), gihann, 1)
  ipan = random:i(0, 1)
  gaL += asig * sqrt(ipan) * 0.5
  gaR += asig * sqrt(1 - ipan) * 0.5
endin

instr 1
  ainL, ainR ins
  aph = phasor:a(sr / ftlen(gibuf))
  tablew (ainL + ainR) * 0.6, aph, gibuf, 1
  kph = downsamp(aph)
  schedkwhen metro(chnget:k("grains")), 0, 60, 2, random:k(0, 0.02), chnget:k("size") / 1000, kph, chnget:k("reach"), chnget:k("pitch") + random:k(-1, 1) * chnget:k("random_pitch")
  aL = gaL
  aR = gaR
  clear gaL, gaR
  kmix = chnget:k("mix")
  outs ainL + (aL - ainL) * kmix, ainR + (aR - ainR) * kmix
endin
schedule(1, 0, -1)

</CsInstruments>
</CsoundSynthesizer>
