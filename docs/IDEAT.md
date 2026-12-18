# Ideat ja suunta

## Henki (kehittäjä 18.12.2026)

- Sid ei ole 100-prosenttinen C64-kopio, mutta perus-C64-tila (yksi piiri, kolme ääntä) säilyy aina.
- **Modulaatiomatriisia ei tehdä** (kehittäjän päätös).
- Laajennukset ensisijaisesti sitä, mitä C64-muusikot tekivät soittorutiineillaan (Clauden ehdotus, kehittäjä hyväksyi).

## Jono (ei toteutettu, odottaa lupaa)

- **DIGI-kanava** (kehittäjän idea 18.12.2026, Turbo Outrunin innoittamana): samplet soitetaan SID:n äänenvoimakkuusrekisterin (`$D418`) kautta kuten C64-peleissä, 4 bittiä, valittava näytetaajuus, soi kolmen äänen rinnalla.

- **Suodintaulukko**: cutoff ja suodintyyppi askelittain kuten aaltotaulukossa. 69 klassikon analyysi tukee: puolet säveltäjistä liikuttaa cutoffia 31–100 % kehyksistä (docs/sid-analyysi.md).
- Pulssitaulukko: vapaasti kirjoitettava pulssinleveys, ei vain edestakainen pyyhkäisy.
- Arpeggion swing ja askelpituuskuvio, tahdistus DAW:n iskuun.
- Digi-rummut äänenvoimakkuusrekisterin kautta (C64:n `$D418`-temppu).
- 2SID/3SID stereona (esim. piiri per kanava).
- PAL/NTSC-kellon mikrosäätö: vanhojen kappaleiden huojuva viritys.
- Velocity johonkin hengen mukaiseen kohteeseen (esim. sustain tai suodin), oletuksena pois.

## Ratkaisut

- Ääni: reSIDfp (libresidfp, GPLv2+), tuotu kansioon `lib/residfp` (ks. `TUONTI.md`). Siksi koko plugin on AGPLv3 ja ilmainen.
- Arpeggio vaihtaa vain taajuusrekisteriä (ei uutta verhokäyrää) ja askeltaa näytetarkasti (~0,7 ms), ei vain kehysten välein.
- Hard restart: verhokäyrä nollataan ~1,3 ms ennen uutta iskua (ADSR-bugin kierto, kuten C64-rutiineissa). Pois päältä = pehmeämmät, satunnaisemmat iskut.

## Puretut kappaleet (työkalut `tools/sidloki.py`, `tools/soittimet.py`, `tools/sidtoisto.cpp`)

SID-tiedosto HVSC:stä → 6502-emulaattori (py65) ajaa soittorutiinin → rekisterikirjoitukset kehyksittäin → soittimet.

- **R-Type, intro** (Chris Hülsbeck 1988): ei suodinta lainkaan; nuotit alkavat kohinaiskulla (`N=93 |P+0`, `N+24 P+12 |P+0`);
  lead kaartaa alhaalta (`N+3 P-9 P-4 |P+0`); arpeggiot käännettyinä sointuina `0 5 9` / `0 5 8` yhden kehyksen tahdissa; PWM lähes joka nuotissa.
- **Turbo Outrun, title** (Jeroen Tel 1989): kaikki äänet suotimen läpi (LP+BP, reso 3, cutoff 1568 vakiona); nuotin alku
  `0 N=106 |P+0`; arpeggiot kahden kehyksen tahdissa `0 4 9` / `0 3 8`; lead pulssi + synkka; melodia liukuu alhaalta `0-4 T-4 P-4 |P+0`.
