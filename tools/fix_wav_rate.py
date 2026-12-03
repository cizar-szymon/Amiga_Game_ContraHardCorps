"""Poprawka nagłówków nagrań PC (private/sounds/raw/*.wav) bez ponownego nagrywania (3.12.2026).

Nagrania gry NTSC (US_NTSC=1) mają 53 267 próbek na sekundę (zegar 68k NTSC / 7 × 15 / 144), ale
md_audio.c zapisywał w nagłówku zawsze 52 781 Hz (PAL) – konwersja na Amigę brała za długie i za
niskie nagrania (0,9 %). Skrypt zmienia w nagłówku tylko częstotliwość i bajty na sekundę.

Użycie: python tools/fix_wav_rate.py [katalog] [--from 52781] [--to 53267] [--dry]
"""
import argparse
import glob
import os
import struct

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ap = argparse.ArgumentParser()
ap.add_argument('dir', nargs='?', default=os.path.join(ROOT, 'private', 'sounds', 'raw'))
ap.add_argument('--from', dest='src', type=int, default=52781)
ap.add_argument('--to', dest='dst', type=int, default=53267)
ap.add_argument('--dry', action='store_true')
a = ap.parse_args()
n = skip = 0
for f in sorted(glob.glob(os.path.join(a.dir, '*.wav'))):
    with open(f, 'r+b') as fh:
        h = fh.read(44)
        if h[0:4] != b'RIFF' or h[12:16] != b'fmt ':
            print('pominięte (nie WAV):', f); skip += 1; continue
        rate, brate = struct.unpack('<II', h[24:32])
        block = struct.unpack('<H', h[32:34])[0]
        if rate != a.src:
            skip += 1; continue
        if not a.dry:
            fh.seek(24)
            fh.write(struct.pack('<II', a.dst, a.dst * block))
        n += 1
print(f'poprawionych {n}, pominiętych {skip} ({a.src} -> {a.dst} Hz){" (próba)" if a.dry else ""}')
