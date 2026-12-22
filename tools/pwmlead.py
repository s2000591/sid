#!/usr/bin/env python3
"""Pitkien pulssinuottien (leadien) pulssinleveys ja sävelkulku kehys kehykseltä rekisterilokista.

Käyttö: pwmlead.py loki.json ääni(1-3) [vähimmäispituus kehyksinä=30] [nuotteja=3] [kehyksiä per nuotti=40]
Loki tehdään työkalulla sidloki.py. Tulosteen rivit: pw = pulssirekisteri (0-4095), cents = poikkeama nuotin
mediaanisävelestä, dfreq = taajuusrekisterin muutos kehyksestä toiseen (vibraton muoto ja liu'ut).
"""
import json, math, sys

def nuotti(f):
    return 69 + 12 * math.log2(f * 985248 / 16777216 / 440) if f > 0 else 0

if __name__ == '__main__':
    polku, aani = sys.argv[1], int(sys.argv[2]) - 1
    minpit = int(sys.argv[3]) if len(sys.argv) > 3 else 30
    maara = int(sys.argv[4]) if len(sys.argv) > 4 else 3
    nayta = int(sys.argv[5]) if len(sys.argv) > 5 else 40
    reg, tilat = [0] * 32, []
    for kehys in json.load(open(polku))['frames']:
        for r, x in kehys:
            reg[r] = x
        tilat.append(list(reg))
    b = aani * 7
    F = [s[b] | (s[b + 1] << 8) for s in tilat]
    P = [s[b + 2] | ((s[b + 3] & 15) << 8) for s in tilat]
    C = [s[b + 4] for s in tilat]
    alut = [i for i in range(1, len(tilat)) if (C[i] & 1) and not (C[i - 1] & 1)]
    loydetty = 0
    for j, a in enumerate(alut):
        loppu = alut[j + 1] if j + 1 < len(alut) else len(tilat)
        g = a
        while g < loppu and (C[g] & 1):
            g += 1
        if g - a < minpit or a + 2 >= len(tilat) or not (C[a + 2] & 0x40):
            continue
        n = min(loppu - a, nayta)
        med = sorted(nuotti(x) for x in F[a:g])[(g - a) // 2]
        print(f'nuotti kehyksessä {a}: gate {g - a} kehystä, ADSR {tilat[a + 2][b + 5]:02x}{tilat[a + 2][b + 6]:02x}')
        print('  pw   ', ' '.join(str(x) for x in P[a:a + n]))
        print('  cents', ' '.join('%+d' % round(100 * (nuotti(x) - med)) for x in F[a:a + n]))
        print('  dfreq', ' '.join('%+d' % (F[i + 1] - F[i]) for i in range(a, a + n - 1)))
        loydetty += 1
        if loydetty >= maara:
            break
