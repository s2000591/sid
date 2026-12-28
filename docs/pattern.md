# SID 0.7.0 · Pattern

## Miksi oma välilehti

Aiempi 2SID-stereo peilaa ARP- ja SPLIT-tilan kolme ääntä. PATTERN tarvitsee jokaiselle piirille oman nuottidatan. Se käyttää samoja reSIDfp-instansseja ja taulukkoja, mutta osoittaa kunkin kolmesta, kuudesta tai yhdeksästä raidasta suoraan fyysiselle äänelle. Jokaisen piirin kolme raitaa käyttävät samoja MAIN-, BASS- ja LEAD-sointiasetuksia. Nuotit, FX, rekisterit, verhokäyrät ja pulssien tila ovat erillisiä. Yksi piiri soi keskellä, kaksi levitetään osittain laidoille ja kolmas jää keskelle. Summa skaalataan piirimäärän neliöjuurella.

Kokeile Trio Loiste -esiasetusta, avaa 6 PATTERN, paina DEMO ja F5. DEMO vaihtaa nuottidatan ja piirisuotimet. Ctrl+Z palauttaa edellisen sisällön. Piirimäärää voi vähentää säilyttäen piiloon jäävät raidat. Muutos pysäyttää soiton. Vanha 5 TRACKER jää käyttöön MIDI-soiton rytmikumppaniksi. PATTERN ottaa äänet yksin käyttöön käynnistyessään. Soiton aikana saapuvat MIDI-nuotit sivuutetaan. F8 vapauttaa piirit. Suljettaessa editori soitto jatkuu prosessorissa.

## Muokkaus

Napsauta ruudukkoa, jos isäntä pitää näppäimistön itsellään. Yläpalkin arvoja muutetaan napsauttamalla, hiiren oikealla painikkeella tai vierittämällä. HOST BPM käyttää isännän tempoa tai 120 BPM. Napsautus vaihtaa omaan tempoon 120, alaspäin arvoa 40 pienemmäksi palaa isäntään. Toisto käynnistetään itse. Isännän aikajanaan ei hypätä. Yksi rivi on 1/16. Patternit 1–4 soitetaan numerojärjestyksessä ja ketju kiertää. ROWS on kaikille yhteinen, 1–64. FOLLOW siirtää kohdistinta.

| Komento | Vaikutus |
| --- | --- |
| F2 | Avaa PATTERN, jos editori saa näppäimen |
| F5 / F6 / F7 / F8 | Koko ketju / nykyinen pattern / nykyiseltä riviltä nykyisessä patternissa / pysäytys |
| Välilyönti | Soita kohdistimesta tai pysäytä |
| Z S X D C V G B H N J M | Kromaattisesti C:stä H:hon |
| Q 2 W 3 E R 5 T 6 Y 7 U I 9 O 0 P | Seuraava oktaavi ja jatko |
| Numeronäppäimistön / ja * sekä − ja + | Oktaavi alas ja ylös sekä edellinen ja seuraava pattern |
| 1 tai miinus | OFF vapauttaa nuotin |
| Numeronäppäimistön 1–5 | Bassorumpu, virveli, suljettu tai avoin hi-hat ja tom |
| Nuoli / Tab / Shift+Tab | Liike / seuraava tai edellinen raita |
| Home / End / Page Up / Page Down | Alku / loppu / 16 riviä kerralla |
| Enter / piste | Vaihda nuotti- ja FX-kenttää / tyhjennä kenttä |
| Shift ja nuolet tai hiiriveto | Valitse suorakulmainen lohko, Esc purkaa valinnan |
| Ctrl+A / C / X / V | Valitse patternin aktiivinen alue, kopioi, leikkaa tai liitä |
| Ctrl+Z / Ctrl+Y tai Ctrl+Shift+Z | Kumoa tai tee uudelleen, 48 muokkausta |
| Insert / Delete | Siirrä yhden raidan soluja alas tai ylös. Delete poistaa valitun lohkon |
| Backspace | Tyhjennä solu tai lohko ilman siirtoa |

STEP määrää syötön jälkeisen rivisiirron. FX-kirjaimet G V R D F U tuottavat liu'un, vibraton, uudelleeniskut, pudotuksen, häivytyksen ja nousun yhdeksi riviksi. Tyhjä nuotti jättää edellisen soimaan. Rumpu korvaa kyseisen raidan nuotin. Leikepöydälle kirjoitetaan SID7-tekstiä. Liittäminen katkeaa aktiivisen alueen reunaan. Tämä näppäinasettelu on Impulse Tracker -vaikutteinen. IT-tiedostojen lukua tai kaikkia efektikomentoja ei ole toteutettu.

## Piirikohtainen lisäsuodatus

Kirjaston Classics.h:n Korg35 käsittelee kunkin piirin monolähdön ennen panorointia ja yhteisiä DIRT-, A/B- ja viivevaiheita. Näin basson voi ajaa resonanssiin samalla kun toisen piirin ylätaajuudet säilyvät. SIDin oma suodin jää käyttöön. FILTER SID valitsee muokattavan piirin. LPF OFF, MS-20 KORG35 ja MS-20 OTA valitsevat ohituksen tai mallin. Asetukset toimivat myös muissa soittotiloissa kolmella ensimmäisellä piirillä.

Cutoff liikkuu logaritmisesti 60 Hz–15,36 kHz ja tasoittuu noin 5 ms:ssa. Resonanssin yläraja on 80 % kirjaston täydestä alueesta. Drive säädetään erikseen. Mallissa on kaksinkertainen ylinäytteistys ja 31 näytteen viive, jota ei kompensoida kuiville piireille. Ohitus vaihtuu 5 ms:n häivytyksellä. Oletusarvo ohittaa lisäsuotimen kokonaan. Suodinarvot ja ruudukko tallennetaan projektin song-ominaisuuteen, eivät DAW-automaatioparametreiksi. Puuttuva tai virheellinen tieto palauttaa tyhjän yhden piirin patternin.

## Tarkistus

tests/PatternTest.h testaa ajoitusta 257 näytteen puskureilla, yhdeksää erillistä nuottia, vapautuksia, esikuuntelua ja syötteen tarkistusta. RenderTest tarkistaa lisäksi JUCE-näppäintapahtumia, leikepöydän, kumoamisen ja projektin palautuksen. tools/pattern.cpp tuottaa omalla moottorilla Yövuoron otot 1–3, suodinpyyhkäisyt 4–6 ja pitkän sovituksen 7. Pitkän sovituksen osavaihdot ja suodinpyyhkäisyn automaatio tehdään renderöijässä. Ne eivät ole erillisiä tallennettuja patterniraitoja.
