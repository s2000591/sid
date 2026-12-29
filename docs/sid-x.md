# SID-X 0.12.0 · itsenäinen piirikoe

Pohja on 0.7.0:n näppäimistötracker, commit 69ab3914. Piiri käyttää alkuperäistä reSIDfp:tä ja omaa SidXVoice-laskentaa. SID+ ja sen subi sekä FM-oskillaattori eivät kuulu tähän haaraan. Isäntätahdistus on siirretty erikseen. VST3-tunniste Sdx9 on eri kuin alkuperäisen Sid1.

## Asennus ja päivitys Windowsissa

Hae haaran `kehitys/sid-x-kellot` Actions-paketti `SID-X-Windows`. Vain main-haara julkaisee versionumerolla nimetyn ZIPin. Päivitystyökalun pitää valita juuri SID-X:n tagi ja tiedosto, esimerkiksi `sid-x-v0.12.0` ja `SID-X-v0.12.0-Windows.zip`. Pelkkä repon uusin julkaisu voi kuulua toiselle soittimelle.

Sulje DAW ja erillisohjelma. Varmuuskopioi vanhat projektit ja asennukset. Säilytä alkuperäisen Sidin `Sid.vst3` ja `Sid.exe`. Jos vanha kokeiluversio **Sid X** on asennettu nimellä `Sid.vst3`, tunnista se ensin paketin `Contents/Resources/moduleinfo.json`-tiedoston Audio Module Class -tunnisteesta `ABCDEF019182FAEB53326B3553647839`. Siirrä vain tämä kokeiluversio pois kaikista skannattavista kansioista. Samaa tunnistetta ei kannata jättää kahteen paikkaan.

Kopioi koko `SID-X.vst3`-kansio VST3-hakemistoon ja `SID-X.exe` ohjelmakansioon. [README](../README.md#windows-x64-installation-and-updates) sisältää myös erillisohjelman asetusten siirto-ohjeen. Skannaa pluginit uudelleen ja avaa kopiot vanhoista Sid- ja Sid X -projekteista. Tarkista sointi ja automaatio ennen tallennusta. Jos DAW tallensi polun, osoita sille uusi SID-X-paketti.

## Soitto

Kokeile Trio Loiste -sointia. Avaa 6 PATTERN, lataa DEMO ja paina F5. Avaa 7 SID-X, kytke piiri päälle ja nosta LEAD-rivin SUPER PWM tai CROSS FM. Kaikki tasot ovat aluksi nollassa. Potentiometrit ja kytkin toimivat myös automaatiolla. POLY käyttää MAIN-asetuksia kaikille äänille. Rumpujen lainassa olevat äänet jätetään pois keskinäisestä modulaatiosta.

- Super PWM lisää kaksi hieman erivireistä pulssia. Alkuperäinen pulssinleveysrekisteri liikuttaa kumpaakin, ja hidas vastakkainen liike estää pulssien lukkiutumista. PolyBLEP pehmentää reunoja. Taso säätää samalla virityseroa.
- Cross FM seuraa viereisen SID-äänen 24-bittistä vaiheakkua, taajuusrekisteriä ja verhokäyrälaskuria. Vaihe luetaan jokaisen enintään 32 näytteen jakson alussa ja lasketaan jakson sisällä eteenpäin. Edellisen äänen sinimuotoinen vaihe moduloi kohdeäänen rinnakkaista siniaaltoa. Kuiva siniaalto vähennetään, jotta hiljainen lähde ei lisää sointiin uutta kantoaaltoa. Modulaatiosyvyys pienenee korkeilla taajuuksilla. Kyseessä on vaihemodulaatio. Alkuperäisten SID-äänten rekistereitä ei muuteta.
- Reititys kiertää jokaisessa piirissä erikseen. LEAD ohjaa MAIN-ääntä, MAIN ohjaa BASS-ääntä ja BASS ohjaa LEAD-ääntä. Kahden eri äänen on soitava samalla piirillä.
- Feedback palauttaa kaistanpäästösuotimen lähdön sen tuloon yhden näytteen viiveellä. Tune säätää keskitaajuutta 110–3520 Hz. Ensimmäinen MS-20:n ympärille tehty koekytkentä jäi soimaan. Siksi lopullisella versiolla on oma suodin, pehmeä rajoitus ja kuivan tulon mukaan sulkeutuva paluu. MS-20 voi edelleen käsitellä tulosta erikseen. Kaikilla piireillä on omat suodintilat ja yhteiset säädöt.

## Tahdistus

Valitse 6 PATTERN ja HOST SYNC. Säädä LPB samaksi kuin Renoisessa. Isännän tempo, toistotila ja PPQ-paikka määräävät ketjun rivin. PPQ LOCK kertoo paikkatiedosta. TEMPO ONLY käyttää omaa laskuria, joten hyppyjä ei tunnisteta. F8 mykistää toiston, F5 palauttaa sen isännän kohtaan. Jos isäntä keskeyttää hiljaisen soittimen, poista Auto Suspend käytöstä. Testi-isäntä kattaa käynnistyksen, hyppäämisen, pysäytyksen ja puuttuvan paikkatiedon.

## Kuuntelukoe

tools/sidx.cpp renderöi saman 24 sekunnin oman sävellyksen viitenä ottona. 0 on kuiva, 1 Super PWM, 2 Cross FM, 3 palaute keskitaajuuspyyhkäisyllä ja 4 yhdistelmä. Kaikki käyttävät yhtä 8580-piiriä. Testit ovat tiedostoissa tests/HostTest.h ja tests/RenderTest.cpp. Koodiin sisältyy palautteen vaimenemistesti, hiljaisen modulaattorin testi sekä näppäimistö- ja tallennustestit.

## 0.10.0 · Wave RAM

7 SID-X → WAVE RAM avaa kaksi yhteistä 32 askeleen piirtoaluetta. Kukin askel on kokonaisluku 0–15. A alkaa kolmiona ja B taitettuna aaltona. Reset palauttaa kyseisen aallon. Pidä SID-X ON ja nosta haluamasi äänen RAM LEVEL. MORPH 0 % soittaa A:ta ja 100 % B:tä. Esimerkiksi Renoisessa voi automatisoida i3_xmorph-arvoa yhdellä pitkällä lead-nuotilla ja pitää basson ennallaan.

Piiri jakaa saman muistiparin kaikille soittimille. Näin yhdessä piirroksessa tehty muutos kuuluu heti kaikissa sitä käyttävissä äänissä. Kullekin osalle on oma taso ja sekoitus. SidXVoice seuraa SID-taajuusrekisteriä ja verhokäyrää ja lisää rinnakkaisäänen alkuperäiseen signaaliin. Aaltojen keskiarvo poistetaan tasajännitteen välttämiseksi. Luku interpoloidaan myös askelten 31 ja 0 välillä. Tason, sekoituksen ja piirrosten muutoksia pehmennetään noin 4 ms:n aikavakiolla. Tallennus on nelibittinen, lukusignaali liukulukuinen. Terävissä piirroksissa voi korkealla esiintyä laskostumista.

Solut xcell0–63 sekä kuusi säädintä ovat parametrilistan lopussa projektin tallennusta ja automaatiota varten. Vanhojen projektien puuttuvat tasot palautetaan nollaan. tools/sidx.cpp:n otot 5–7 soittavat 12 sekunnin Lasi-kokeen. Leadin RAM LEVEL on 96 %. Otossa 5 soi A, otossa 6 B ja otossa 7 liu'utaan neljässä sekunnissa A:sta B:hen ja takaisin.

## 0.11.0 · Bit Lab

Valitse 7 SID-X → BITS, kytke SID-X ON ja valitse soiva osa. Nosta RAM LEVEL ja BIT MIX. POLY käyttää MAIN-osaa. Aaltomuisti lisätään emuloidun SIDin rinnalle. Bittikone lukee alkuperäistä piirrosta ja käsittelee sen kopiota joka askeleella. Muutokset eivät kerry pysyvästi.

MAIN, BASS ja LEAD tallentavat erilliset ohjelmat projektiin. Saman osan äänet eri piireillä käyttävät samaa ohjelmaa. Rate on 1–400 askelta sekunnissa, vapaasti juokseva, ei PPQ-lukittu. Lukeminen käynnistyy RAM-tason mukana. Yksittäinen nuotti ei käynnistä silmukkaa uudelleen. Kello etenee näytteittäin, tulos päivittyy seuraavan enintään 32 näytteen alilohkon alussa. Piirrosten 4 ms:n pehmennys pyöristää nopeita muutoksia.

### Ohjelmointi

Anna 1–64 välilyönnillä erotettua heksaparia. Tyhjä ohjelma ohittaa komentokäsittelyn. Ensimmäinen numero on toiminto, jälkimmäinen arvo n (0–F). Valitse tekstistä korvattava pari, säädä neljä bittiä painoilla 8, 4, 2, 1 ja paina INSERT ja APPLY. REVERT palauttaa viimeksi hyväksytyn tekstin. XOR, SPIN, MIRROR ja WRAP vaihtavat heti osan ohjelman. Kopioi oma ohjelma talteen ennen vaihtoa. Esimerkiksi 00 11 13 17 1F C1 soittaa alun kerran ja palaa riville 01.

| Koodi | Toiminto |
|---|---|
| 0n | Alkuperäinen |
| 1n, 2n, 3n | XOR, AND, OR maskilla n |
| 4n | Neljän bitin kierto vasemmalle n modulo 4 |
| 5n | Bittijärjestys takaperin, sitten XOR n |
| 6n, 7n | Osoitteen siirto 2n askelta, 7 myös peilaa aallon |
| 8n, 9n | Lisäys tai kertolasku modulo 16 |
| An | Gray-koodaus ja XOR n |
| Bn | Käännä bitit ja lisää n modulo 16 |
| C0–FF | Hyppy osoitteeseen 00–3F seuraavalla kellolla. Hyppy pitää edellisen tuloksen yhden askeleen |

Jokainen hyppy kuluttaa yhden kellon, joten itseensä hyppäävä ohjelma ei jumita äänisäiettä. Virheellisiä hyppykohteita, puolikkaita pareja ja ylipitkiä ohjelmia ei hyväksytä.

### Sointi ja rajat

PHASE siirtää Wave RAM -jakson puolivälin kohtaa 50 prosentista 8 prosenttiin. BIT ROT vaihtaa yhden bitin valituissa soluissa kellon tahdissa, enintään noin 37,5 prosentissa soluista. Sama alkutila tuottaa saman sarjan. BIT MIX vaikuttaa ohjelmaan, PHASE ja BIT ROT toimivat siitä riippumatta.

DRIFT ja OVERCLOCK vaikuttavat vain RAM-lukijaan. Drift on hidas huojunta ja Overclock nopeuttaa lukua korkeintaan kaksinkertaiseksi. BLEED lisää viereisen äänen vaiheesta johdetun sinin molempien verhokäyrien mukaan. SAG vaimentaa koko piirin yhteissignaalia kuormituksen mukaan ja DAC ERROR tekee siihen epätasaisia kvantisointiaskelmia ennen palautetta. Nämä ovat kuvitteellisia sointikeinoja. SIDin kellotaajuus, tracker ja isännän tempo säilyvät. Jyrkät aallot, nopeat vaihesiirrot ja ylikellotus voivat laskostua korkeilla nuoteilla.

### Rakenne ja tarkistus

BitLane.h rajaa komentokielen ja kellon erilleen JUCEsta. RamVoice.h käsittelee aaltomuistin, ja SidX.h miksaa lisä-äänet. BitPanel.h hoitaa editorin. Teksti jäsennetään parametriluvun ulkopuolella ja kiinteän kokoiset ohjelmat kopioidaan olemassa olevalla try-lock-mekanismilla. 192 uutta askelparametria vältettiin. Vanhat parametri-indeksit säilyvät ja uudet sointia muuttavat tasot alustetaan nollaan.

Engine.h vastaa yhä ajoituksesta, äänijaosta, SID-rekistereistä ja miksauksesta. Seuraava rakenteellinen työ olisi erottaa piirin miksaus omine tiloineen ja testata samaa nuottiraitaa eri lohkokoilla. PluginProcessorin varapuskurit voivat kasvaa äänisäikeessä, jos isäntä ylittää sovitun lohkokoon. Windowsin reaaliaikaista kuormaa ei ole mitattu.

tests/BitTest.h kattaa komentojen rajat, hypyt, muistien säilymisen ja äärisäädöt kolmella näytetaajuudella. tools/bitlab.cpp tuottaa Häiriö-vertailun 0–5 (A–F) samalla käännöstavalla kuin tools/sidx.cpp. Kolme piiriä, 135 BPM, 48 kHz stereo float32. A on lähtöääni, B XOR, C SPIN, D PHASE, E rappeutuminen ja F yhdistelmä. Demo käyttää parametriliikkeitä, joita ei tallenneta neljään ohjelmapainikkeeseen.

Paikallinen Linux-koe 28.12.2026 (g++ -O3, 48 kHz, 256 näytteen lohko, tuloste /dev/null, järjestys A F F A) tuotti 21,33 s kolmipiiristä ääntä A-asetuksella 6,86 ja 6,93 sekunnissa, F-asetuksella 7,70 ja 9,21 sekunnissa. A sisältää jo Wave RAMin ja Super PWM:n. Luvut kuvaavat näitä kahta sovitusta, eivät yksittäisen ominaisuuden hintaa tai lyhyiden äänipuskureiden pahinta suoritusaikaa.

## 0.11.1 · Moottorin ja editorin vastuut

Muutos on tarkoitettu ylläpitoa varten. Uusia säätimiä, projektikenttiä tai ääniä ei lisätty.

- EngineSettings.h sisältää soittimien ja koko syntetisaattorin asetukset. Engine.h vastaa kellotuksesta, äänijaosta, trackerista ja SID-rekistereistä. DIGI-kirjoitukset pysyvät piirin kellotuksen yhteydessä.
- ChipMixer.h omistaa kunkin piirin lisä-äänet, syöttöjännitteen mallin, takaisinkytkennän ja MS-20-suotimen. Mikseri lukee oskillaattorin vaiheen alilohkon alusta ja verhokäyrän lopusta kuten aiemmin. Näiden mittaushetkien vaihtaminen muuttaisi Cross FM:n ääntä. Piirin välipuskurin koko tunnetaan käännösaikana, joten se on nyt kiinteä taulukko.
- PluginEditor.cpp kokoaa välilehdet ja yhteiset säädöt. InstrPanel ja DigiPanel vastaavat omista näkymistään. ui/Controls kytkee samat säädintyypit isäntäparametreihin kaikilla kolmella sivulla. ui/SidLook piirtää säätimet.
- ChipMixerTest.h testaa panoroinnin, summaamisen ja nollauksen RenderTestissä. MixMatrix on erillinen vertailuohjelma. Käännä sama tests/MixMatrix.cpp kahdesti samoilla kääntäjäasetuksilla ja reSIDfp-objekteilla, ensin 0.11.0:n ja sitten nykyisen Source-hakemiston kanssa. Ohjaa kummankin ohjelman stdout eri tiedostoon ja vertaa niitä cmp-komennolla Linuxissa. Vaihtoehtoisesti käytä nykyisessä puussa SD_BUILD_TESTS=ON ja käännä kohde MixMatrix. Tuloste on liukulukuja, vasen ja oikea kanava peräkkäin kunkin lohkon sisällä.
- Paikalliset vertailut täsmäsivät tavuittain 90 yhdistelmällä (44,1/48/96 kHz, 1/31/32/257/1024 näytettä, POLY/ARP/SPLIT ja 1–3 tracker-piiriä) ja kaikilla kuudella Häiriö-otolla. Vertailu koskee samaa kokoonpanoa eri versioissa. Eri lohkokokojen ei oleteta tuottavan keskenään samaa tulosta.

Seuraavaksi kannattaa erottaa trackerin ajanlasku ja äänten varaus toisistaan. Isännän ilmoittamaa enimmäislohkoa suuremman puskurin varakäsittely PluginProcessorissa jäi ennalleen.

## 0.12.0 · Eritahtiset taulukot

DESK-näkymässä TABLE ohjaa aaltomuotoa ja sen mukana kirjoitettuja
sävelmuutoksia. ARP / SEMITONES on itsenäinen sävelrata.
PULSE ja FILTER seuraavat oletuksena TABLE-asetusta (Link).
Kummallekin voi valita oman askelpituuden 1–8 kehystä instrumenttia kohden.
Kokeile TABLE 2, PULSE 3 ja FILTER 5. Kytke äänen FILTER päälle.
Suodin on edelleen yhteinen samalla piirillä soiville äänille.
Vanhan projektin puuttuvat nopeudet palautuvat Link-asentoon.
