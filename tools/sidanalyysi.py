#!/usr/bin/env python3
"""Rekisterilokin purku soittimiksi: äänikohtaiset nuotit, aallot, gatet, pulssi ja suodin kehyksittäin.

Käyttö: sidanalyysi.py loki.json [alku_kehys] [kehyksiä]
"""
import json, math, sys

NIMET = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B']

def nuotti(f, clock=985248):
    if f <= 0:
        return None
    hz = f * clock / 16777216.0
    return 69 + 12 * math.log2(hz / 440.0)

def nimi(n):
    if n is None:
        return '---'
    k = int(round(n))
    return f'{NIMET[k % 12]}{k // 12 - 1}'

def aalto(c):
    s = ''.join(ch for bit, ch in ((0x10, 'T'), (0x20, 'S'), (0x40, 'P'), (0x80, 'N')) if c & bit)
    s += ('R' if c & 4 else '') + ('Y' if c & 2 else '') + ('t' if c & 8 else '')
    return (s or '0') + ('+' if c & 1 else '-')

def tilat(frames):
    reg = [0] * 32
    for f in frames:
        for r, v in f:
            reg[r] = v
        yield list(reg)

if __name__ == '__main__':
    d = json.load(open(sys.argv[1]))
    a = int(sys.argv[2]) if len(sys.argv) > 2 else 0
    n = int(sys.argv[3]) if len(sys.argv) > 3 else 100
    for i, reg in enumerate(tilat(d['frames'])):
        if i < a: continue
        if i >= a + n: break
        rivi = f'{i:5d} '
        for v in range(3):
            b = v * 7
            f = reg[b] | (reg[b + 1] << 8)
            pw = (reg[b + 2] | ((reg[b + 3] & 15) << 8)) * 100 // 4095
            rivi += f'| {nimi(nuotti(f)):>4} {aalto(reg[b + 4]):>6} pw{pw:3d} ad{reg[b + 5]:02x} sr{reg[b + 6]:02x} '
        cut = (reg[0x15] & 7) | (reg[0x16] << 3)
        rivi += f'| cut{cut:5d} res{reg[0x17] >> 4:x} rt{reg[0x17] & 15:x} md{reg[0x18] >> 4:x} vol{reg[0x18] & 15:x}'
        print(rivi)
