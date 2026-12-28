# SID-X 0.10.0 · itsenäinen piirikoe

Pohja on 0.7.0:n näppäimistötracker, commit 69ab3914. Piiri käyttää alkuperäistä reSIDfp:tä ja omaa SidXVoice-laskentaa. SID+ ja sen subi sekä FM-oskillaattori eivät kuulu tähän haaraan. Isäntätahdistus on siirretty erikseen. VST3-tunniste Sdx9 on eri kuin alkuperäisen Sid1. Rakennusputken tuottamat tiedostot ovat edelleen Sid.vst3 ja Sid.exe. Säilytä ne SID-X-alikansiossa, jotta vanha asennus ei korvaudu.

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
