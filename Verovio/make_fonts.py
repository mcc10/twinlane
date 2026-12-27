#!/usr/bin/env python3
"""Packs the music fonts that Twinlane uses, from Verovio's data folder, into score-fonts.zip: Leipzig and Bravura (engraved; Verovio wants both), Petaluma (handwritten)."""
import sys, os, zipfile
src = sys.argv[1]; here = os.path.dirname(os.path.abspath(__file__)); z = zipfile.ZipFile(os.path.join(here, 'score-fonts.zip'), 'w', zipfile.ZIP_DEFLATED, compresslevel=9); n = 0
for f in ('Leipzig', 'Bravura', 'Petaluma', 'text'):
    names = [f + '.xml'] if f != 'text' else []; names += [f + '/' + x for x in sorted(os.listdir(os.path.join(src, f)))]
    for x in names: i = zipfile.ZipInfo(x, (2026, 1, 1, 0, 0, 0)); i.compress_type = zipfile.ZIP_DEFLATED; z.writestr(i, open(os.path.join(src, x), 'rb').read()); n += 1
z.close(); print(n, 'files', os.path.getsize(os.path.join(here, 'score-fonts.zip')) // 1024, 'KB')
