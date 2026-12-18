#!/usr/bin/env python3
"""SID-tiedoston soittorutiinin rekisterikirjoitukset kehys kehykseltä (6502-emulaattori py65:llä).

Käyttö: sidloki.py tiedosto.sid kappale sekunnit loki.json
Tukee PSID-tiedostoja, joissa soittorutiini kutsutaan suoraan (play-osoite) tai joissa init asentaa
keskeytyksen ($0314 KERNALin kautta tai $FFFE). Digisamplet (nopeat $D418-kirjoitukset NMI:ssä) eivät tule mukaan.
"""
import json, struct, sys
from py65.devices.mpu6502 import MPU
from py65.memory import ObservableMemory

PAL_CLOCK = 985248

def lataa(polku):
    d = open(polku, 'rb').read()
    off = struct.unpack('>H', d[6:8])[0]
    load, init, play, songs, start = struct.unpack('>HHHHH', d[8:18])
    speed = struct.unpack('>I', d[18:22])[0]
    data = d[off:]
    if load == 0:
        load = data[0] | (data[1] << 8)
        data = data[2:]
    return dict(load=load, init=init, play=play, songs=songs, speed=speed, data=data)

def aja(polku, kappale, sekunnit):
    t = lataa(polku)
    raw = bytearray(65536)
    mem = ObservableMemory(subject=raw)
    kirjoitukset = []
    cia = {}
    def sid_w(addr, val):
        kirjoitukset.append((addr - 0xD400, val))
    def cia_w(addr, val):
        cia[addr] = val
    mem.subscribe_to_write(range(0xD400, 0xD420), sid_w)
    mem.subscribe_to_write(range(0xDC04, 0xDC06), cia_w)
    mem.subscribe_to_read(range(0xD000, 0xE000), lambda a: 0)   # I/O luetaan nollana (keskeytysten kuittaus)
    raw[t['load']:t['load'] + len(t['data'])] = t['data']
    # KERNALin keskeytyksen loppu: $EA31 / $EA81 = PLA TAY PLA TAX PLA RTI
    for a in (0xEA31, 0xEA81):
        raw[a:a + 6] = bytes([0x68, 0xA8, 0x68, 0xAA, 0x68, 0x40])
    raw[0x01] = 0x37
    SENT = 0xFFF0
    raw[SENT] = 0x00                                    # BRK: pysähtymiskohta
    cpu = MPU(memory=mem)

    def kutsu(osoite, a=0, irq=False, maxsteps=60_000):
        # yksi kehys = 19 656 sykliä; soittorutiini, joka ei palaa 60 000 käskyssä, odottaa jotain mitä ei emuloida
        cpu.sp = 0xFF
        ret = SENT - 1
        if irq:
            # IRQ-kehys: paluuosoite ja tila pinoon; KERNAL-tapauksessa myös A, X, Y
            for b in ((SENT >> 8) & 255, SENT & 255, 0x20):
                mem[0x100 + cpu.sp] = b; cpu.sp -= 1
            if osoite is None:
                for b in (cpu.a, cpu.x, cpu.y):
                    mem[0x100 + cpu.sp] = b; cpu.sp -= 1
                osoite = raw[0x314] | (raw[0x315] << 8)
        else:
            mem[0x100 + cpu.sp] = (ret >> 8) & 255; cpu.sp -= 1
            mem[0x100 + cpu.sp] = ret & 255; cpu.sp -= 1
        cpu.pc = osoite
        cpu.a = a
        n = 0
        while cpu.pc != SENT and n < maxsteps:
            cpu.step(); n += 1
        return n

    kutsu(t['init'], a=kappale - 1, maxsteps=3_000_000)
    kirjoitukset.clear()
    kernal = (raw[0x01] & 2) != 0
    if t['play']:
        play = lambda: kutsu(t['play'])
    elif kernal and (raw[0x314] | raw[0x315]):
        play = lambda: kutsu(None, irq=True)
    else:
        vec = raw[0xFFFE] | (raw[0xFFFF] << 8)
        play = lambda: kutsu(vec, irq=True)
    latch = cia.get(0xDC04, 0) | (cia.get(0xDC05, 0) << 8)
    rate = PAL_CLOCK / (latch + 1) if latch > 1000 else 50.125
    kehykset = []
    for _ in range(int(sekunnit * rate)):
        play()
        kehykset.append(list(kirjoitukset))
        kirjoitukset.clear()
    return dict(rate=rate, kernal=kernal, frames=kehykset)

if __name__ == '__main__':
    tulos = aja(sys.argv[1], int(sys.argv[2]), float(sys.argv[3]))
    json.dump(tulos, open(sys.argv[4], 'w'))
    print('kehyksiä', len(tulos['frames']), 'taajuus %.3f Hz' % tulos['rate'],
          'kirjoituksia', sum(len(f) for f in tulos['frames']))
