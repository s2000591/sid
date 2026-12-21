# Ideat ja suunta

## Henki (kehittäjä 18.12.2026)

- Sid ei ole 100-prosenttinen C64-kopio, mutta perus-C64-tila (yksi piiri, kolme ääntä) säilyy aina.
- **Modulaatiomatriisia ei tehdä** (kehittäjän päätös).
- Laajennukset ensisijaisesti sitä, mitä C64-muusikot tekivät soittorutiineillaan (Clauden ehdotus, kehittäjä hyväksyi).

## Jono (ei toteutettu, odottaa lupaa)

- Pulssitaulukko: vapaasti kirjoitettava pulssinleveys, ei vain edestakainen pyyhkäisy.
- Arpeggion swing ja askelpituuskuvio, tahdistus DAW:n iskuun.
- 3SID, tai toinen piiri omilla MIDI-kanavillaan (nyt 2SID soittaa saman osan kahdella piirillä).
- PAL/NTSC-kellon mikrosäätö: vanhojen kappaleiden huojuva viritys.

## Toteutettu

- 0.4.0 (kehittäjän lupa 21.12.2026; NEW-merkit pidetään, kunnes kehittäjä antaa luvan poistaa ne):
  - DIGI-kanava `$D418`:n kautta: 8 paikkaa, tehdasrummut, omat tiedostot, 2–16 kHz, digiboost 8580:lle.
  - 2SID-stereo, askelnäkymä taulukoille, sustain-pedaali, velocity (sustain tai suodin, oletuksena pois).
  - Arpeggion häntä: kun sointu päästetään irti, se kiertää release-ajan. Osittain irrotetut nuotit poistuvat 60 ms:n päästä.
- Suodintaulukko (0.3.0): per soitin, käynnistyy suodatetun soittimen nuotista ja ohjaa piirin suodinta (viimeisin voittaa, kuten C64-rutiineissa).

## Ratkaisut

- Ääni: reSIDfp (libresidfp, GPLv2+), tuotu kansioon `lib/residfp` (ks. `TUONTI.md`). Siksi koko plugin on AGPLv3 ja ilmainen.
- Arpeggio vaihtaa vain taajuusrekisteriä (ei uutta verhokäyrää) ja askeltaa näytetarkasti (~0,7 ms), ei vain kehysten välein.
- Hard restart: gate pois ja ADSR nollaan ~1,3 ms:ksi, ja verhokäyrän tahtilaskuri nollataan (`restartRate`, oma lisäys reSIDfp:hen).
  Oikea C64-rutiini odottaa laskuria noin kaksi kehystä, mikä kuuluisi koskettimilla viiveenä. Ennen 0.4.0:aa laskuria ei nollattu,
  ja toistetut iskut myöhästyivät jopa 35 ms. Pois päältä = piirin oma bugi: pehmeämmät, satunnaisemmat iskut.
- Kehyskello on äänikohtainen ja alkaa nuotista: taulukon ensimmäinen askel on aina yhtä pitkä.

## Puretut kappaleet (työkalut `tools/sidloki.py`, `tools/soittimet.py`, `tools/sidtoisto.cpp`)

SID-tiedosto HVSC:stä → 6502-emulaattori (py65) ajaa soittorutiinin → rekisterikirjoitukset kehyksittäin → soittimet.

- **R-Type, intro** (Chris Hülsbeck 1988): ei suodinta lainkaan; nuotit alkavat kohinaiskulla (`N=93 |P+0`, `N+24 P+12 |P+0`);
  lead kaartaa alhaalta (`N+3 P-9 P-4 |P+0`); arpeggiot käännettyinä sointuina `0 5 9` / `0 5 8` yhden kehyksen tahdissa; PWM lähes joka nuotissa.
- **Turbo Outrun, title** (Jeroen Tel 1989): kaikki äänet suotimen läpi (LP+BP, reso 3, cutoff 1568 vakiona); nuotin alku
  `0 N=106 |P+0`; arpeggiot kahden kehyksen tahdissa `0 4 9` / `0 3 8`; lead pulssi + synkka; melodia liukuu alhaalta `0-4 T-4 P-4 |P+0`.
