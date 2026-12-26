<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Generative - three tones steered by a chaotic orbit. Hold a note and it never repeats

chn_k "speed", 1, 3, 0.004, 0.0005, 0.03
chn_k "range", 1, 2, 0.5, 0, 1
chn_k "space", 1, 2, 0.5, 0, 1
chn_k "attack", 1, 3, 600, 1, 3000 ; ms
chn_k "release", 1, 3, 2000, 10, 6000 ; ms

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

opcode chaos, kkk, k      ; Lorenz, one step for each control period
  kh xin
  kx init 0.6
  ky init 0.6
  kz init 20
  kdx = 10 * (ky - kx)
  kdy = kx * (28 - kz) - ky
  kdz = kx * ky - 2.667 * kz
  kx = limit:k(kx + kdx * kh, -40, 40)
  ky = limit:k(ky + kdy * kh, -60, 60)
  kz = limit:k(kz + kdz * kh, 0, 80)
  xout kx / 20, ky / 27, kz / 48
endop
instr 1
  iamp = veloc:i(0, 1) * 0.3
  icps = cpsmidi()
  kx, ky, kz chaos chnget:k("speed")
  krange = chnget:k("range") * 12
  a1 = poscil:a(0.4, icps * 2 ^ (int(kx * krange) / 12))
  a2 = poscil:a(0.3, icps * 2 ^ (int(ky * krange) / 12 + 1))
  a3 = vco2:a(0.2, icps * 0.5)
  a3 = moogladder(a3, 200 + kz * 3000, 0.4)
  aenv = envelope() * iamp
  aL = (a1 + a3 + a2 * 0.4) * aenv
  aR = (a2 + a3 + a1 * 0.4) * aenv
  outs aL, aR
  gaL += aL
  gaR += aR
endin

</CsInstruments>
</CsoundSynthesizer>
