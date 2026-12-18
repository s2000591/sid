# SID-klassikoiden analyysi (18.12.2026)

69 klassikkoa HVSC:stä (Rob Hubbardilta 18). Kustakin purettiin aloituskappaleen 90 ensimmäistä sekuntia:
6502-emulaattori (py65) ajaa alkuperäisen soittorutiinin, ja jokainen SID-rekisterikirjoitus kirjataan kehyksittäin
(`tools/sidloki.py`, `tools/eraajo.py`). Tilastot ovat nuottitasolla (gate päälle → pois). Raakadata: `sid-analyysi-data.json`.
HVSC:n tiedostoja ei ole repossa.

**Ei onnistunut (alle 40 nuottia, jätetty pois):** Airwolf (Cooksey), Wizball (Galway), Mutants ja Batman (Fred Gray),
Hunter's Moon, Tusker ja Driller (Matt Gray), Glider Rider, Speedball ja Lazy Jones (Whittaker). Nämä käyttävät
ajastimia tai keskeytyksiä, joita kevyt emulaattori ei mallinna (moninopeus, CIA-ajoitus, rasterikeskeytykset).

## Säveltäjittäin (mediaanit)

| Säveltäjä | kpl | suodin päällä | cutoff liikkuu | reso | arpeggio-% | arp-askel | PWM-% pulssinuoteista | PWM/kehys | vibrato-% | vibrato | test-bit HR |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Rob Hubbard | 18 | 0 % | – | – | 3 | 1 kehys (myös 3) | 36 | 32 | 4 | 0,29 st, 5,9 Hz | 0 % |
| Martin Galway | 8 | 0 % | – | – | 1 | 1 | 43 | 40 | 2 | 0,24 st, 3,7 Hz | 0 % |
| Ben Daglish | 6 | 0 % | – | – | 10 | 1 (myös 2) | 86 | 47 | **24** | 0,24 st, 5,2 Hz | 0 % |
| Jeroen Tel | 6 | 92 % | 36 % kehyksistä | 13 | 7 | **3** (myös 1) | 39 | 96 | 1 | 0,38 st, 4,2 Hz | 18 % |
| Chris Hülsbeck | 5 | 100 % | 31 % | 14 | 4 | 1 (myös 2) | 74 | 32 | 1 | 0,37 st, 3,6 Hz | **58 %** |
| Tim Follin | 4 | 78 % | 33 % | 15 | 3 | 3 (myös 1) | 40 | 60 | 0 | – | 0 % |
| Jonathan Dunn | 3 | 0 % | – | – | 0 | – | 43 | **148** | 1 | 0,23 st, 5,1 Hz | 0 % |
| Steve Rowlands | 3 | 100 % | 46 % | 12 | 10 | 3 (myös 1) | 88 | 80 | 0 | 0,23 st, 7,8 Hz | 0 % |
| Mark Cooksey | 2 | 0 % | – | – | 8 | 1–2 | 36 | 28 | 1 | 0,69 st | 0 % |
| Reyn Ouwehand | 2 | 100 % | 71 % | 15 | 0 | – | 13 | 163 | 0 | – | 0 % |
| Laxity | 1 | 100 % | **100 %** | 15 | 0 | – | 28 | 32 | 1 | 0,32 st, 3,6 Hz | **100 %** |

Hülsbeckin R-Type-intro (purettu aiemmin) ei käytä suodinta, mutta muut hänen kappaleensa käyttävät.

## Kaikki yhteensä (52 258 nuottia)

- **Koulukunnat:** varhaiset brittisäveltäjät (Hubbard, Galway, Daglish, Dunn, Cooksey) eivät juuri käytä suodinta.
  Myöhemmät (Tel, Hülsbeck, Follin, Rowlands, Ouwehand, Laxity) ajavat lähes kaiken suotimen läpi ja **liikuttavat
  cutoffia jatkuvasti** (31–100 % kehyksistä). Resonanssi on silloin lähes aina korkea (12–15).
- **Aallot:** pulssi 70 % soivista kehyksistä, kolmio 14 %, kohina 8 %, saha 5 %, kolmio+pulssi 3 %. Rengasmodulaatio 5 %, synkka 3 % nuoteista.
- **Nuotit ovat lyhyitä:** mediaani 4 kehystä (80 ms) gatea. Tyypillinen ADSR: attack 0, decay 8–9,
  sustain 0 tai 4, release 7–15. Yleisimmät: 0-8-4-7, 0-9-0-10, 0-8-0-8, 0-9-0-15, 0-0-10-8.
- **Nuotin alku:** suurin osa alkaa suoraan pulssilla. Seuraavaksi yleisimmät: kohinaklikki toisessa kehyksessä
  (`P N= P`), kohina ensin (`N= P`) ja kolmio-kohina-kolmio (`T N T`, bassot).
- **Arpeggiot:** yleisimmät oktaavi (0 12), sus2 (0 2 7), duuri (0 4 7), käännetyt (0 5 9 / 0 5 8 / 0 3 8),
  kaksi oktaavia ja terssi (0 28). Askel 1 kehys (britit) tai 3 kehystä (Tel, Follin, Rowlands).
- **Hard restart:** ADSR nollaan ennen nuottia 21 % nuoteista. Testibitillä Hülsbeck ja Laxity.

## Mitä tästä seurasi Sidiin (0.2.0)

- Säveltäjätyylien esiasetukset (Hubbard ×3, Galway, Daglish, Follin, Rowlands, Laxity) mediaaniarvoilla.
- TEST-kytkin: hard restart myös testibitillä.

## Mitä Sidistä vielä puuttuu (ehdotus, ei toteutettu)

1. **Suodintaulukko / cutoff-liike:** puolet säveltäjistä liikuttaa cutoffia jatkuvasti, Sidissä on vain nuotin alun Filter env.
   Tämä on datan perusteella selvästi tärkein puuttuva ominaisuus.
2. **Kolmen kehyksen arpeggio tempo-riippumattomana** on jo (3 frames), mutta "arpeggio vain osalle nuotin kestosta"
   (esim. alku arpeggioi, loppu ei) puuttuu.
3. **Monitaajuiset soittorutiinit** (2×, 4×) analyysityökaluun, jotta Matt Gray ja Whittaker saadaan mukaan.
