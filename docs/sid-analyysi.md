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

## PWM-leadit (22.12.2026)

Kysymys: miten oikeat "mouruavat" PWM-leadit tehdään, ja pystyykö Sid samaan? Yhdeksästä kappaleesta purettiin 80 sekuntia
(`tools/sidloki.py`) ja pitkät pulssinuotit tulostettiin kehys kehykseltä (`tools/pwmlead.py`).

| Kappale (ääni) | Pulssin alku | Liike nuotin aikana | Nuotista toiseen | Vibrato | Liuku alussa |
|---|---|---|---|---|---|
| Cybernoid, Tel (3) | 1536 (37,5 %) | +192 ×2, +160 ×2, +80 ×12, sitten ±16 välillä 1536–3328 | alkaa alusta | 32 kehyksen viive, 5 Hz, noin ±0,5 st | osassa −1 tai −2 st, 12 kehystä |
| Hawkeye, Tel (3) | 768 (18,8 %) | +96 ×3, +64 ×3, +32 ×3, sitten ±48 välillä 1248–2592 | alkaa alusta | 16 kehyksen viive, 5 Hz, ±0,3 st | osassa −2 st, 12 kehystä |
| Ocean Loader 2, Galway (1) | 100 (2,4 %) | +70 ×20, sitten +25 ja kierros ympäri | alkaa alusta | 40 kehyksen viive, 4,2 Hz, ±0,2 st | – |
| Great Giana Sisters, Hülsbeck (3) | 256 (6,3 %) | ±112 välillä 256–1936 | alkaa alusta | 9 kehyksen viive, 3,6 Hz, ±0,12 st | – |
| Commando, Hubbard (1) | vaihtelee | ±224 välillä 2080–3648 | **jatkaa** (34/38 nuotista) | heti, 6,3 Hz, ±0,19 st | – |
| Monty on the Run, Hubbard (1) | vaihtelee | ±256 tai paikallaan | **jatkaa** (33/38) | heti, 6,3 Hz, ±0,19 st | – |

Last Ninja, Parallax ja Sanxion: liian vähän pitkiä pulssinuotteja ensimmäisessä 80 sekunnissa.

Havainnot:

- **Nopea alku, hidas jatko.** Tel ja Galway avaavat pulssin nopeasti nuotin alussa ja hidastavat sitten. Tämä on "mouru".
  Sidin yksi pyyhkäisynopeus ei riittänyt: parhaallakin nopeudella 27 kehystä 30:stä poikkesi Cybernoidista.
- **Kaksi koulukuntaa:** Tel, Galway ja Hülsbeck aloittavat pulssin joka nuotilla alusta, Hubbard antaa sen jatkaa.
- **Pulssi voi alkaa pyyhkäisyalueen ulkopuolelta** (Hawkeye: alku 768, alue 1248–2592). Sid hyppäsi heti alueen reunaan.
- **Vibrato** on kolmioaalto taajuusyksiköissä ja alkaa viiveen jälkeen nollasta. Sidissä sävel saattoi hypätä alkaessa.
- **Liuku:** Telin lead alkaa osassa nuoteista 1–2 puolisäveltä alhaalta ja nousee 12 kehyksessä tasaisesti.

Seuraukset Sidiin (0.4.1): pulssitaulukko, New note: Restart / Keep running, Scoop ja korjaukset. Testi (`RenderTest`)
vertaa pulssirekisteriä kehys kehykseltä Cybernoidiin (30 kehystä) ja Hawkeyeen (38 kehystä): ei eroja.
Vertaamatta jäi itse ääni (suodin, verhokäyrä, piirin yksilö): esiasetukset ovat tyylejä, eivät kopioita.
