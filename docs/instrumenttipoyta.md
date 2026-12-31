# Sid 0.5.0 – Instrument Desk

28.12.2026. Aiemmin sävelkuvio piti kirjoittaa aaltotaulukkoon tai rakentaa
painetuista koskettimista. Nyt aaltomuodon voi vaihtaa nopeasti alukkeessa
ja antaa melodian edetä omassa tempossa ilman uutta verhokäyrän iskua.

Jokaisen soittimen taulukkoalueella on Instrument Desk -painike.
Näkymä näyttää neljä ohjelmaa vierekkäin 16 riviä kerrallaan.
Napsautus valitsee askeleen yläkentästä. Kaksoisnapsautus asettaa silmukan
alun tai poistaa sen samalta riviltä. BACK palauttaa tavalliset säätimet.
Kentät ovat yhteisiä vanhan näkymän kanssa ja muokkaukset tulevat heti voimaan.

| Sarake | Ohjaus | Esimerkki |
|---|---|---|
| Wave | Aaltomuoto ja mahdollinen sävelsiirto | `N P` aloittaa kohinalla |
| Pulse | Pulssinleveys | `=400 \|+60x16 -60x16` |
| Arp | Puolisävelaskeleet suhteessa soivaan nuottiin | `0 \|7 12x2 -5` |
| Filter | Piirin yhteinen suodin, Filter valittava | `=1200 -30x20 +0` |

ARP säätää uuden sarakkeen ja vanhan arpeggiaattorin yhteistä kelloa.
TABLE säätää kolmea muuta saraketta kehysten mukaan. Jokaisella sarakkeella
on oma toistokohta. Samalla rivillä olevat solut voivat siksi soida eri aikoina.
Kursori näyttää viimeksi havaitun askeleen. Nopeimmat vaihdot voivat jäädä
näytön päivitysten väliin. Suodin on SID-piirillä yhteinen kaikille äänille.

## Säveltaulukko

Enintään 64 askelta, siirto −48…+48 ja kesto x1…x255. Yksi pystyviiva
merkitsee silmukan alkua. Ilman sitä viimeinen askel jää voimaan.
Tyhjä tai virheellinen ARP ohittaa siirron. Virhe näkyy sarakkeen alla.
Kun Arp mode on Off, lähtökohtana on painettu kosketin. Held- ja Chord-tiloissa
uusi taulukko siirtää jo arpeggioitua säveltä. Kesto x2 pitää siirron kaksi
askelta, vaikka alla oleva sointu etenisi. Aaltotaulukon kiinteä sävel
kuten P=60 ohittaa molemmat. Uusi isku aloittaa taulukon alusta. Legato jatkaa sitä.

Säveltaulukko tallentuu projektin i1_atable-, i2_atable- ja i3_atable-kenttiin.
Vanhojen projektien puuttuvat kentät luetaan tyhjinä. Uudet ohjelmat lisättiin
tehdaspankin loppuun. Teksti jäsennetään ennen siirtoa äänisäikeelle.
Uuden taulukon askeleet ovat kiinteäkokoisessa taulukossa.

## Koekuuntelu

Kaikissa kolmessa alkuperäisessä kokeessa ensimmäiset kaksi tahtia soivat
yhdestä koskettimesta. Kolmannessa tahdissa mukaan tulevat basso ja melodia.

| Ohjelma | Tempo | ARP | Kesto |
|---|---:|---|---:|
| Lyhty | 118 | 1/16, pidennettyjä askelia | 25,91 s |
| Siru | 142 | yksi PAL-kehys, aluke ennen silmukkaa | 21,78 s |
| Vuoksi | 92 | 1/24, kaksi piiriä | 32,80 s |

Käännä tools/trio.cpp [triojen ohjeella](triot.md) ja aja
`python3 tools/desk_scores.py`. Työkalu käyttää suoraan reSIDfp-moottoria.
MP3-kuunteluversiot on tasattu −18 LUFS:iin. Vuoksen monoksi summaaminen
laski RMS-tasoa 2,17 dB. Muissa muutos jäi alle 0,01 dB.

Paikallinen testi tarkisti jäsennyksen, askelrajat, toistot, silmukan,
taajuusrekisterin, gaten, kiinteän sävelen ja taulukon lyhentämisen kesken
äänen. Aiemman seitsemän soinnin mittaustuloste pysyi ennallaan.
JUCE-tilatestiin lisättiin ohjelmanvaihto sekä uuden ja vanhan projektin palautus.
