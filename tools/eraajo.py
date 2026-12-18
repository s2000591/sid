#!/usr/bin/env python3
"""Eräajo: joukko SID-tiedostoja → rekisterilokit → tilastot soittimista ja tekniikoista (JSON).

Käyttö: eraajo.py kansio_jossa_sid_tiedostot tulos.json [sekunnit]
Tiedostonimet muodossa Saveltaja__Kappale.sid. Analysoidaan aloituskappale (PSID:n start song).
"""
import json, math, os, struct, sys, statistics as st, traceback
from collections import Counter
sys.path.insert (0, os.path.dirname (__file__))
import sidloki

def nuotti (f):
    if f <= 0: return None
    return 69 + 12 * math.log2 (f * 985248 / 16777216.0 / 440.0)

def tilat (frames):
    reg = [0] * 32
    out = []
    for f in frames:
        for r, v in f: reg[r] = v
        out.append (list (reg))
    return out

def aalto (c):
    return ''.join (ch for bit, ch in ((0x10, 'T'), (0x20, 'S'), (0x40, 'P'), (0x80, 'N')) if c & bit) or '0'

def analysoi (regs):
    S = dict (notes=0, adsr=Counter (), attack_first=Counter (), attack_seq=Counter (), arp_notes=0, arp_step=Counter (),
              arp_sets=Counter (), pulse_notes=0, pwm_notes=0, pwm_rate=[], vib_notes=0, vib_depth=[], vib_rate=[],
              slide_notes=0, waves=Counter (), ring=0, sync=0, test_hr=0, adsr0_hr=0, lengths=[], gateoff_hr=0)
    n = len (regs)
    for v in range (3):
        b = v * 7
        i = 1
        while i < n:
            r, p = regs[i], regs[i - 1]
            if (r[b + 4] & 1) and not (p[b + 4] & 1):
                j = i
                while j < n and regs[j][b + 4] & 1: j += 1
                L = j - i
                S['notes'] += 1
                S['lengths'].append (L)
                S['adsr'][(r[b + 5] >> 4, r[b + 5] & 15, r[b + 6] >> 4, r[b + 6] & 15)] += 1
                # hard restart -merkit edellisissä kehyksissä
                pre = regs[max (0, i - 3):i]
                if any (q[b + 4] & 8 for q in pre + [r]): S['test_hr'] += 1
                if any ((q[b + 5] | q[b + 6]) == 0 for q in pre): S['adsr0_hr'] += 1
                notes = [nuotti (regs[k][b] | (regs[k][b + 1] << 8)) for k in range (i, j)]
                waves = [regs[k][b + 4] for k in range (i, j)]
                for w in waves: S['waves'][aalto (w)] += 1
                if any (w & 4 for w in waves): S['ring'] += 1
                if any (w & 2 for w in waves): S['sync'] += 1
                if L >= 2:
                    S['attack_first'][aalto (waves[0]) + ('>' + aalto (waves[1]) if aalto (waves[1]) != aalto (waves[0]) else '')] += 1
                if L >= 4 and all (x is not None for x in notes[:4]):
                    tail = [round (x) for x in notes[min (4, L - 1):] if x is not None]
                    base = Counter (tail).most_common (1)[0][0] if tail else round (notes[-1])
                    seq = ' '.join (f'{aalto (waves[k])}{"=" if abs (round (notes[k]) - base) > 24 else ""}{round (notes[k]) - base if abs (round (notes[k]) - base) <= 24 else ""}' for k in range (3))
                    S['attack_seq'][seq] += 1
                # sävelen kulku nuotin aikana (kehyksestä 3 alkaen)
                body = [x for x in notes[3:] if x is not None]
                if len (body) >= 6:
                    rn = [round (x) for x in body]
                    ch = sum (1 for a, c in zip (rn, rn[1:]) if a != c)
                    distinct = sorted (set (x - min (rn) for x in rn))
                    if 2 <= len (distinct) <= 6 and ch >= 0.3 * len (rn) and max (distinct) >= 3:
                        S['arp_notes'] += 1
                        S['arp_step'][max (1, round (len (rn) / max (1, ch)))] += 1
                        S['arp_sets'][tuple (distinct)] += 1
                    else:
                        dev = [x - round (st.median (body)) for x in body]
                        span = max (dev) - min (dev)
                        if 0.08 < span < 1.6:
                            # vibrato: nollakohtien määrä
                            m = st.mean (dev)
                            zc = sum (1 for a, c in zip (dev, dev[1:]) if (a - m) * (c - m) < 0)
                            if zc >= 3:
                                S['vib_notes'] += 1
                                S['vib_depth'].append (span / 2)
                                S['vib_rate'].append (zc / 2 / (len (body) / 50.125))
                        elif span >= 1.6 and ch <= 0.3 * len (rn):
                            mono = all (a <= c for a, c in zip (body, body[1:])) or all (a >= c for a, c in zip (body, body[1:]))
                            if mono: S['slide_notes'] += 1
                # pulssi
                if any (w & 0x40 for w in waves):
                    S['pulse_notes'] += 1
                    pws = [regs[k][b + 2] | ((regs[k][b + 3] & 15) << 8) for k in range (i, j)]
                    d = [abs (a - c) for a, c in zip (pws, pws[1:]) if 0 < abs (a - c) < 600]
                    if len (d) >= 3:
                        S['pwm_notes'] += 1
                        S['pwm_rate'].append (st.median (d))
                i = j
                continue
            i += 1
    cuts = [(r[0x15] & 7) | (r[0x16] << 3) for r in regs]
    S['filter_frames'] = sum (1 for r in regs if r[0x17] & 7) / max (1, n)
    S['filter_voices'] = st.mean ([bin (r[0x17] & 7).count ('1') for r in regs]) if regs else 0
    S['cutoff_moves'] = sum (1 for a, c in zip (cuts, cuts[1:]) if a != c) / max (1, n)
    used = [r for r in regs if r[0x17] & 7]
    S['reso'] = st.mean ([r[0x17] >> 4 for r in used]) if used else None
    S['fmodes'] = Counter ({1: 'LP', 2: 'BP', 3: 'LP+BP', 4: 'HP', 5: 'LP+HP', 6: 'BP+HP', 7: 'ALL'}.get ((r[0x18] >> 4) & 7, '-') for r in used)
    S['cutoff_med'] = st.median ([c for c, r in zip (cuts, regs) if r[0x17] & 7]) if used else None
    return S

def json_ok (S):
    out = {}
    for k, v in S.items ():
        if isinstance (v, Counter): out[k] = {str (a): b for a, b in v.most_common (12)}
        elif isinstance (v, list): out[k] = round (st.median (v), 2) if v else None
        else: out[k] = round (v, 3) if isinstance (v, float) else v
    return out

if __name__ == '__main__':
    kansio, ulos = sys.argv[1], sys.argv[2]
    sek = float (sys.argv[3]) if len (sys.argv) > 3 else 90
    tulos = json.load (open (ulos)) if os.path.exists (ulos) else {}
    osa, osia = (int (sys.argv[4]), int (sys.argv[5])) if len (sys.argv) > 5 else (0, 1)
    for k, f in enumerate (sorted (os.listdir (kansio))):
        if not f.endswith ('.sid') or f in tulos or k % osia != osa: continue
        polku = os.path.join (kansio, f)
        d = open (polku, 'rb').read ()
        ver = struct.unpack ('>H', d[4:6])[0]
        start = struct.unpack ('>H', d[16:18])[0]
        flags = struct.unpack ('>H', d[118:120])[0] if ver >= 2 else 0
        try:
            loki = sidloki.aja (polku, start, sek)
            regs = tilat (loki['frames'])
            S = json_ok (analysoi (regs))
            S.update (model={1: '6581', 2: '8580', 3: 'both'}.get ((flags >> 4) & 3, '?'), rate=round (loki['rate'], 2),
                      writes=sum (len (x) for x in loki['frames']), name=d[22:54].rstrip (b'\0').decode ('latin1'),
                      author=d[54:86].rstrip (b'\0').decode ('latin1'), year=d[86:118].rstrip (b'\0').decode ('latin1'))
            tulos[f] = S
            print (f'{f:55s} nuotteja {S["notes"]:5d} suodin {S["filter_frames"]:.2f} arp {S["arp_notes"]:4d} pwm {S["pwm_notes"]:4d}', flush=True)
        except Exception as e:
            tulos[f] = dict (error=str (e)[:200])
            print (f'{f:55s} VIRHE {e}', flush=True)
        json.dump (tulos, open (ulos, 'w'), indent=1)
