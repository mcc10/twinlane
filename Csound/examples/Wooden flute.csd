<CsoundSynthesizer>
<CsInstruments>
; tl-info instrument Physical models - a soft tone riding on a stream of breath

chn_k "breath", 1, 2, 0.35, 0, 1
chn_k "vibrato", 1, 2, 0.35, 0, 1
chn_k "overtones", 1, 2, 0.4, 0, 1
chn_k "space", 1, 2, 0.35, 0, 1

gaL init 0
gaR init 0

; one room for all voices
instr 99
  k1 = chnget:k("space")
  aL, aR reverbsc gaL, gaR, 0.86, 9000
  outs aL * k1, aR * k1
  clear gaL, gaR
endin
schedule(99, 0, -1)

instr 1
  iamp = veloc:i(0, 1)
  icps = cpsmidi()
  kvib = lfo:k(chnget:k("vibrato") * 0.008 * linseg:k(0, 0.25, 0, 0.5, 1), 5.1)
  kwob = randi:k(0.002, 7)
  kcps = icps * (1 + kvib + kwob) * linseg:k(0.985, 0.05, 1, 1, 1)
  kblow = linsegr:k(0, 0.04, 1.1, 0.08, 0.85, 0.12, 0) * (1 + kvib * 12)
  ko = chnget:k("overtones") * (0.4 + iamp * 0.6)
  atone = poscil:a(0.5 * kblow, kcps) + poscil:a(0.22 * ko * kblow, kcps * 2) + poscil:a(0.12 * ko * kblow * kblow, kcps * 3) + poscil:a(0.04 * ko, kcps * 4)
  anoise = noise:a(chnget:k("breath") * kblow, 0)
  abreath = butbp(anoise, kcps, kcps * 0.2) * 0.5 + butbp(anoise, kcps * 3, kcps) * 0.15 + anoise * expseg:k(0.12, 0.05, 0.012, 1, 0.012)
  asig = (atone + abreath) * iamp * 0.6
  outs asig, asig
  gaL += asig * 0.5
  gaR += asig * 0.5
endin

</CsInstruments>
</CsoundSynthesizer>
