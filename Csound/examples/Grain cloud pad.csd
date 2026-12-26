<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Pads - thousands of tiny sines around each note

chn_k "density", 1, 3, 60, 5, 300 ; Hz
chn_k "grain", 1, 3, 90, 10, 400 ; ms
chn_k "scatter", 1, 2, 0.15, 0, 1
chn_k "space", 1, 2, 0.4, 0, 1
chn_k "attack", 1, 3, 700, 1, 3000 ; ms
chn_k "release", 1, 3, 1800, 10, 6000 ; ms

gisine = ftgen(0, 0, 16384, 10, 1, 0.3, 0.1)
gihann = ftgen(0, 0, 8192, 20, 2, 1)
gaL init 0
gaR init 0

; how a note starts and ends, the same in every voice
opcode envelope, a, 0
  kenv = madsr:k(max:i(0.002, chnget:i("attack") / 1000), 0.3, 0.8, max:i(0.01, chnget:i("release") / 1000))
  xout a(kenv)
endop

; one room for all voices
instr 99
  k1 = chnget:k("space")
  aL, aR reverbsc gaL, gaR, 0.86, 9000
  outs aL * k1, aR * k1
  clear gaL, gaR
endin
schedule(99, 0, -1)

instr 1
  iamp = veloc:i(0, 1) * 0.12
  icps = cpsmidi()
  kspread = chnget:k("scatter") * icps * 0.25
  kd = chnget:k("density")
  kg = chnget:k("grain") / 1000
  aL = grain3(icps, 0.5, kspread, 0.5, kg, kd, 200, gisine, gihann, 0, 0)
  aR = grain3(icps * 2.003, 0.5, kspread, 0.5, kg, kd, 200, gisine, gihann, 0, 0)
  aenv = envelope()
  a1 = (aL + aR * 0.4) * aenv * iamp
  a2 = (aL * 0.4 + aR) * aenv * iamp
  outs a1, a2
  gaL += a1
  gaR += a2
endin

</CsInstruments>
</CsoundSynthesizer>
