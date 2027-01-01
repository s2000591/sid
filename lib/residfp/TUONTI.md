Tuotu libresidfp:stä (https://github.com/libsidplayfp/libresidfp), commit 17c9c06 (9.12.2026), GPLv2+. Muutokset: siddefs-fp.h ja residfp/sidversion.h luotu käsin .in-tiedostoista (configurea ei ajeta), resample/test.cpp poistettu.

Oma lisäys (Sid 0.4.0): `restartRate(int v)` (EnvelopeGenerator, SID, residfp) nollaa äänen verhokäyrän tahtilaskurin. Hard restart käyttää sitä, jotta ADSR-viivebugi ei viivästytä iskua. Lisättävä uudelleen, jos kirjasto päivitetään.

Oma lisäys (1.1.2027): `convolve` (resample/SincResampler.cpp) käyttää x64:llä SSE2:ta. Kokonaislukulasku, joten tulos on täsmälleen sama. Lisättävä uudelleen, jos kirjasto päivitetään.
