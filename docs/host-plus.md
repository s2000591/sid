# SID 0.8.0 · Isäntätahdistus ja SID+

## Renoise ja muut VST3-isännät

Avaa 6 PATTERN, lataa DEMO tai kirjoita oma ketju. Kytke HOST SYNC päälle ja valitse sama LPB kuin Renoisen kappaleessa. Oletus on 4 riviä iskulla. LPB 8 kaksinkertaistaa rivinopeuden. LPB voi olla 1–32. Isännän tempo, käynnistys, pysäytys ja PPQ-paikka ohjaavat ketjua. Kappaleen ensimmäinen isku vastaa ensimmäisen patternin riviä 00. Esimerkiksi kahden 32-rivisen patternin ketju kiertää LPB 4:llä 16 iskun välein. Tahdistus ei kopioi Renoisen patternien pituuksia, groovea tai nuotteja.

| Näyttö | Merkitys |
| --- | --- |
| LOCAL | F5–F8 ja oma tempo toimivat kuten ennen. HOST BPM yksin lainaa vain tempon. |
| NO HOST | Prosessori ei saanut isännän sijaintitietuetta. Standalone toimii paikallisesti. |
| ARMED | Isäntä on pysähdyksissä. Paikallinen koeajo on mahdollinen. |
| PPQ LOCK | Isännän neljäsosapaikka määrää patternin, rivin ja sen sisäisen ajan. |
| TEMPO ONLY | Paikka puuttuu. Laskuri alkaa nollasta ja seuraa tempoa. Hyppyjä ei tunnisteta. |
| MUTED | F8 mykisti tahdistetun ketjun. F5–F7 tai isännän seuraava käynnistys palauttaa sen. |

Tahdistettuna F5–F7 palaavat isännän kohtaan. Isäntä omistaa toistopaikan. Puuttuvan tempon oletus on 120 BPM. Renoisen pitää käsitellä soitinta myös ilman MIDI-nuotteja. Jos toisto ei käynnisty, tarkista laajennuksen automaattinen keskeytys. Tahdistus koskee PATTERN-ketjua. Erillinen 5 TRACKER toimii edelleen koskettimilla tai käsin. HOST SYNC ja LPB säilyvät sointia vaihdettaessa.

## Miksi rivikello sidottiin PPQ-paikkaan

Prosessori lukee isännän tiedot jokaisen audiopuskurin alussa. Jäljellä oleva riviaika lasketaan uudelleen, jotta eri puskurikoot ja tempovaihdot eivät kerää virhettä. Hyppy tai silmukan paluu alustaa piirit. Tyhjällä solulla haetaan samalta raidalta ketjun alusta viimeisin voimassa oleva nuotti. Se syttyy uudelleen. Vanhaa oskillaattorivaihetta, aiempaa verhokäyrän kohtaa tai kaikuhistoriaa ei rekonstruoida. Ohitettuja rumpuja ei laukaista kesken rivin.

## 7 SID+

SID+ on valinnainen digitaalinen rinnakkaisääni. Alkuperäisen piirin rekistereihin ei kirjoiteta lisää. Uusi voiceEnvelope lukee reSIDfp:n 8-bittisen verhokäyrälaskurin muuttamatta väylän tilaa. Kunkin äänen lisäoskillaattorit seuraavat lopullista taajuusrekisteriä, joten arpeggiot, liu'ut ja vibrato kuuluvat myös lisäkerroksessa. Enintään 32 näytteen osa-alueiden verhokäyräarvot interpoloidaan. Rummut ja DIGI eivät syötä lisäoskillaattoreita.

- SUB LEVEL nostaa oktaavia alemman sinin tai kolmion. Kolmion yläsävelet auttavat pienillä kaiuttimilla.
- FM MIX lisää erillistä sinikantoaaltoa. FM DEPTH säätää sinimodulaattorin vaihemodulaatioindeksiä nollasta kuuteen radiaaniin. Staattisella taajuudella tämä vastaa sinimuotoista FM:ää. Yläpäässä indeksiä rajoitetaan laskostumisen vähentämiseksi.
- FM RATIO valitsee modulaattorin ja kantoaallon suhteen. 2 antaa parittomia osasäveliä, 3.5 ja 7.01 metallisempia sivukaistoja.
- Kaikilla kolmella soittimella on omat asetukset. POLY käyttää MAIN-asetuksia. Monipiirisessä patternissa kutakin soitinta vastaavat raidat jakavat asetukset, mutta jokaisella äänellä on oma vaihe ja verhokäyrä.
- Lisäkerros summataan SIDin sisäisen suotimen jälkeen, ennen piirikohtaista MS-20:tä. Se kulkee myös jälkiefektien ja lähtösuojauksen kautta. Tasot liukuvat noin 4 ms:n aikavakiolla.
- Parametrit ovat automatisoitavissa. Vanhat projektit latautuvat laajennus ja tahdistus pois päältä. Kytke SID+ päälle ja nosta SUB LEVEL tai FM MIX kuullaksesi lisäkerroksen.

## Toistettavuus

tools/plus.cpp renderöi saman 24 sekunnin oman sävellyksen neljä kertaa. Otot 0–3 ovat perusääni, kolmiosubi bassolla, FM melodialla ja arpeggiolla sekä molemmat. Renderöijä syöttää 120 BPM:n PPQ-paikan 256 näytteen välein. tests/HostTest.h tarkistaa rivit muuttuvilla puskureilla ja tempoilla sekä subin oktaavin. RenderTest käyttää JUCE-testi-isäntää ja tallentaa näkymät ui_host.png ja ui_plus.png. Testi ei käynnistä Renoisea.
