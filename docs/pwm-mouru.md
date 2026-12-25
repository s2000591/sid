# Mouru ja kuusi muuta SID-sointia

Kehityshaara `kehitys/sid-mouru`, 25.12.2026. Tehdaspankin lopussa on seitsemän uutta sointia.
Soitto tapahtuu MIDI-kanavalla 1. Ensimmäisen soittimen arpeggio on pois päältä ja legato päällä.

## Miksi pulssi muuttuu useassa vaiheessa?

Pulssinleveys muuttaa yläsävelten keskinäisiä voimakkuuksia. Hyvin kapea pulssi soi ohuesti,
ja puolessa välissä lähellä kanttiaaltoa parilliset yläsävelet vaimenevat. Kun leveyttä muuttaa
ensin nopeasti ja sitten hitaammin, aluke erottuu pitkästä vokaalimaisesta liikkeestä.
Vibrato alkaa vasta liu'un jälkeen. Näin lyhyellä painalluksella saa eri artikulaation kuin
pitämällä koskettimen pohjassa.

Esimerkiksi **Mouru** lähtee noin 225:stä. Ensimmäiset neljä PAL-kehystä lisäävät kukin 315 yksikköä
ja kolme seuraavaa 130. Noin 140 ms:n kohdalla pulssi on jo 1875:ssä. Sen jälkeen tavallinen
Bounce-pyyhkäisy jatkaa 79 yksikköä kehyksessä ja kääntyy rajoilla. Ääni alkaa 85 senttiä
alakanttiin, liukuu keskelle noin 100 ms:ssa ja saa kolmiovibraton 235 ms:n viiveen jälkeen.

| Tehdaspankki | Piiri | Soinnin luonne | PW-rajat pidossa | Askel / kehys |
| --- | --- | --- | --- | --- |
| PWM: Mouru | 8580 | Kirkas alku, nopea edestakainen liike | 266–2088 | 79 |
| PWM: Ilves 6581 | 6581 | Alkaa leveänä ja hieman yläkantista. Resonoiva suodin liikkuu eri jaksossa kuin pulssi. | 336–1966 | 47 |
| PWM: Yosumu 8580 | 8580 | Hitaampi pehmeä liike, sinivibrato ja pulssin jatko nuotista toiseen | 369–2170 | 24 |
| PWM: Kaksoset 2SID | 2 × 8580 | Toisella piirillä peilattu leveys, piirien väli 7 senttiä | 307–1884 (vasen) | 52 |
| Saw: Vaski 6581 | 6581 | Yksi kohinakehys ennen suodatettua sahaa | – | – |
| Tri: Huilu 8580 | 8580 | Yksi kapea pulssikehys ennen kolmiota | – | – |
| Bass: Routa 6581 | 6581 | Saha-aluke, leveä pulssi ja nopeasti sulkeutuva suodin | 1188–1925 | 21 |

Kaikki seitsemän on suunniteltu tätä pankkia varten. Yksikään niistä ei lataa ulkoista äänitettä.
Pankki käyttää piirien omaa suodinta, verhokäyrää ja oskillaattoreita. Lisäkohina, särö ja kaiku
ovat pois päältä. Kaksoset edellyttää kahta emuloitua piiriä. Muut toimivat yhdellä.

## Moottori ja yhteensopivuus

- **TRI VIB** lukee saman nopeuden, syvyyden ja viiveen kuin aiempi sinivibrato. Kolmion
  positiivinen huippu vastaa valittua syvyyttä puolisävelinä. Negatiivinen huippu vähentää
  saman määrän taajuusrekisterin yksiköitä. Se on sentteinä hiukan syvempi.
  Laskenta käyttää nykyistä taajuutta, joten vibraton suhteellinen syvyys säilyy eri rekistereissä.
- **PW MIR** peilaa valmiin 12-bittisen leveyden toisen piirin rekisteriin kaavalla
  `min(4095, 4096 - PW)`. 2048 säilyy keskellä. Ääriarvoilla pulssi voi hiipua lähes tasajännitteeksi,
  joten tehdasasetukset kiertävät ne. Peilaus toimii 2SID-tilassa ARP- ja SPLIT-soitossa.
  POLY jakaa itsenäisiä ääniä piireille, joten siinä kytkimellä ei ole vaikutusta.
- PAL-kello on 985248 Hz ja kehys 19656 jaksoa. NTSC vaihtaa sekä kellon että kehysvälin.
  Pulssiaskeleet nopeutuvat NTSC:llä. Vibraton nopeus on hertseinä.
- Pankki on tiedostossa `Source/LeadBank.h`. `Source/Presets.h` siirtää asetukset pluginin
  parametreihin ja taulukkoteksteihin. Vanhat 38 ohjelmapaikkaa ja aiemmat parametri-indeksit
  säilyvät. Uudet kytkimet ovat pois, jos vanhasta projektista puuttuvat niiden arvot.
- Gate sulkeutuu tavalliseen tapaan ja reSIDfp:n ADSR määrää hännän. Erillinen vapautustaulukko
  jää [ideajonoon](IDEAT.md). Monen soittimen käytössä piirin suodin on edelleen yhteinen.

## Mitä testattiin

`RenderTest --lead-test` ajaa mittaukset ilman tiedostovientiä. Tämän haaran Linux-työn
testikomento käyttää samaa valintaa. Windows-koonti säilyy ennallaan.

- Jokaiselle uudelle soinnille oma reSIDfp-mittaus, MIDI 60, velocity 0,85, 48 kHz,
  pito 4 s ja häntä 2 s. Taulukon rajat mitattiin välillä 0,5–4 s. Molempien kanavien
  näytteet olivat äärellisiä. Huiput olivat 0,335–0,460 ja pidon RMS 0,045–0,092.
  Viimeisen 200 ms:n RMS jäi kaikilla alle kymmenesosaan pidon arvosta.
- Kaksosten pulssirekisterien summa oli 4096 koko mitatun pidon aikana.
  Erillisessä 44,1 kHz:n testissä tarkistettiin viive ja rekisteriarvot kehys kerrallaan
  sekä PAL- että NTSC-kellolla, kummallakin vibratolla.
- JUCE-prosessori sai yhden pidetyn testiäänen kullekin uudelle presetille erikseen.
  Tarkistettiin myös parametrit, taulukkotekstit, vanhojen presettien kytkimet,
  projektin palautus sekä kuuden uuden parametrin puuttuminen vanhasta tilasta.
- Paikalliset testit tehtiin Linuxissa GCC:llä ja JUCE 8.0.15:llä. Projektin CMake käyttää edelleen
  versiota 8.0.17-security. Mittaukset koskevat emulaattoria. Fyysistä SID-piiriä tai
  Windows-isäntäohjelmaa ei käytetty vertailussa.

## Tausta

- [Oman projektin rekisterianalyysi](sid-analyysi.md), erityisesti PWM-leadien toimintaperiaatteet.
- [MOS 6581 -datalehti](https://www.waitingforfriday.com/?p=661), pulssinleveyden rekisterit.
- [Creating Chip Tunes with SID-Wizard](https://c64.cz/data2/download/x11/110444/creating_chip_tunes_with_sid-wizard_first_edition.pdf),
  luku 3.2, soitinten taulukko-ohjaus.
