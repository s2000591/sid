#!/usr/bin/env python3
"""Soitinten purku rekisterilokista: nuotin alun aaltotaulukko, arpeggiot, pulssin pyyhkäisy ja suodin.

Käyttö: soittimet.py loki.json
Ryhmittelee nuotit soittimiksi (ADSR + alun aalto- ja sävelkulku) ja tulostaa kustakin Sidin taulukkomuodon.
"""
import json, math, sys
from collections import Counter, defaultdict
sys.path.insert (0, __import__ ('os').path.dirname (__file__))
from sidanalyysi import tilat, nuotti, nimi

def wl (c):
    s = ''.join (ch for bit, ch in ((0x10, 'T'), (0x20, 'S'), (0x40, 'P'), (0x80, 'N')) if c & bit)
    s += ('R' if c & 4 else '') + ('Y' if c & 2 else '')
    return s or '0'

d = json.load (open (sys.argv[1]))
regs = list (tilat (d['frames']))
soittimet = defaultdict (list)
arps = Counter (); pwm = []; arp_speeds = Counter ()
for v in range (3):
    b = v * 7
    prev_gate = 0
    i = 0
    while i < len (regs):
        r = regs[i]
        gate = r[b + 4] & 1
        if gate and not prev_gate:
            # nuotin pituus: kunnes gate pois
            j = i
            while j < len (regs) and regs[j][b + 4] & 1: j += 1
            L = j - i
            notes = [nuotti (regs[k][b] | (regs[k][b + 1] << 8)) for k in range (i, j)]
            waves = [regs[k][b + 4] for k in range (i, j)]
            pws = [regs[k][b + 2] | ((regs[k][b + 3] & 15) << 8) for k in range (i, j)]
            if L >= 3 and notes[-1] is not None:
                # perussävel = yleisin pyöristetty nuotti jälkiosassa
                tail = [round (n) for n in notes[min (4, L - 1):] if n is not None] or [round (notes[-1])]
                base = Counter (tail).most_common (1)[0][0]
                head = []
                for k in range (min (6, L)):
                    n = notes[k]
                    if n is None: head.append (wl (waves[k]) + '?'); continue
                    off = round (n) - base
                    head.append (f'{wl (waves[k])}{"=" + str (round (n)) if abs (off) > 24 else ("+" if off >= 0 else "") + str (off)}')
                sig = (regs[i][b + 5], regs[i][b + 6], ' '.join (head[:4]))
                soittimet[sig].append ((v, i, L, nimi (base)))
                # arpeggio: sävel vaihtelee jaksollisesti
                rn = [round (n) for n in notes[2:] if n is not None]
                if len (rn) >= 6:
                    rel = tuple (sorted (set (x - min (rn) for x in rn)))
                    changes = sum (1 for a, c in zip (rn, rn[1:]) if a != c)
                    if 2 <= len (rel) <= 5 and changes >= len (rn) * 0.3:
                        arps[rel] += 1
                        arp_speeds[round (len (rn) / max (1, changes))] += 1
                dp = [abs (a - c) for a, c in zip (pws, pws[1:]) if a != c]
                if len (dp) > 4: pwm.append (sum (dp) / len (dp))
            i = j
            prev_gate = 0
            continue
        prev_gate = gate
        i += 1

print (f'nuotteja {sum (len (x) for x in soittimet.values ())}, soittimia {len (soittimet)}')
for (ad, sr, head), lst in sorted (soittimet.items (), key=lambda kv: -len (kv[1]))[:14]:
    vs = Counter (x[0] + 1 for x in lst)
    print (f'{len (lst):4d}x  AD {ad:02x} SR {sr:02x}  alku: {head:28s} äänet {dict (vs)}  esim. {lst[0][3]}, pituus ~{sorted (x[2] for x in lst)[len (lst) // 2]} kehystä')
print ('arpeggiot (intervallit):', ', '.join (f'{list (k)}×{c}' for k, c in arps.most_common (8)))
print ('arpeggion askel (kehystä):', dict (arp_speeds.most_common (5)))
if pwm: print ('PWM: keskim. muutos %.1f yksikköä/kehys (Sidin Sweep-asteikko), %d nuottia' % (sorted (pwm)[len (pwm) // 2], len (pwm)))
cuts = [(r[0x15] & 7) | (r[0x16] << 3) for r in regs]
routes = Counter (r[0x17] & 15 for r in regs)
print ('suodin: reitit', dict (routes.most_common (4)), 'reso', Counter (r[0x17] >> 4 for r in regs).most_common (3),
       'tila', Counter (r[0x18] >> 4 for r in regs).most_common (3),
       'cutoff min/med/max', min (cuts), sorted (cuts)[len (cuts) // 2], max (cuts),
       'cutoff muuttuu %d %% kehyksistä' % (100 * sum (1 for a, c in zip (cuts, cuts[1:]) if a != c) // len (cuts)))
