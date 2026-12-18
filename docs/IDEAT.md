# Ideat ja suunta

## Henki (kehittäjä 18.12.2026)

- Sid ei ole 100-prosenttinen C64-kopio, mutta perus-C64-tila (yksi piiri, kolme ääntä) säilyy aina.
- **Modulaatiomatriisia ei tehdä** (kehittäjän päätös).
- Laajennukset ensisijaisesti sitä, mitä C64-muusikot tekivät soittorutiineillaan (Clauden ehdotus, kehittäjä hyväksyi).

## Jono (ei toteutettu, odottaa lupaa)

- **Suodintaulukko**: cutoff ja suodintyyppi askelittain kuten aaltotaulukossa (Clauden ehdotus seuraavaksi askeleeksi).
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
