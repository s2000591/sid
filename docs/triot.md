# Sid 0.4.2 – neljä trioa

28.12.2026. Aiemmat leadit saivat rinnalleen arpeggion ja basson, jotta niitä
voi kokeilla osana kappaletta. Uudet ohjelmat ovat pankin lopussa.
Kanava 1 arpeggioi painetun soinnun, 2 soittaa bassoa ja 3 melodiaa.
SIDin yhteinen suodin on bassolla paitsi Kipinässä, jossa sen tarvitsee Ilves.
Soitin käyttää samoja rekisteritaulukoita kuin aiempi soolopankki.

| Ohjelma | Arpeggio | Melodia | BPM | Kesto |
|---|---|---|---:|---:|
| Loiste | Pulssi ylös, yksi PAL-kehys | Mouru | 128 | 31,50 s |
| Kide | Pulssi ylös ja alas, kaksi oktaavia, 1/16 | Huilu | 106 | 37,73 s |
| Kajo 2SID | Kolmio painallusjärjestyksessä, 1/12 | Kaksoset | 88 | 45,14 s |
| Kipina 6581 | Saha alas, kaksi PAL-kehystä | Ilves | 144 | 28,17 s |

## Kuuntelukoe

Neljä tätä vertailua varten sävellettyä 16 tahdin katkelmaa. Loiste alkaa
yhdellä äänellä. Kide jättää alun kuviolle tilaa. Kajo aloittaa melodialla,
joka saa kolmannen tahdin alussa seurakseen arpeggion. Kipinässä on taukoja
sahan ja basson iskujen välissä. Kaikki äänet tulevat reSIDfp-moottorista.

Aja Linuxissa repon juuresta seuraavat komennot. Ohjelma lukee tapahtumat
Pythonilta ja kirjoittaa 48 kHz:n stereoääntä (float32 LE). Yksi askel
nuottitiedoston melodiassa on kuudestoistaosa. Luvut ovat MIDI-nuotteja,
nolla merkitsee taukoa.

```sh
g++ -std=c++17 -O3 -pthread -ISource -Ilib/residfp tools/trio.cpp lib/residfp/*.cpp lib/residfp/resample/*.cpp lib/residfp/residfp/*.cpp -o trio
python3 tools/trio_scores.py
ffplay -f f32le -ar 48000 -ac 2 Loiste.f32
```

Koekuuntelun versioissa on 32 Hz:n ylipäästö ja 10 ms:n alku- sekä 500 ms:n
loppuhäivytys. MP3 on 320 kbit/s, 48 kHz, stereo. Kaikki neljä purettiin
ja mitattiin tasolle −18,0 LUFS. Todellinen huippu jäi enintään −5,7 dBTP.
Monosumman (L+R)/2 RMS verrattuna kanavien yhteiseen RMS-arvoon laski
Kajossa 2,11 dB. Yhden piirin otoissa muutos oli alle 0,01 dB.
Tämä ei mittaa yksittäisen puhelimen kaiutinta.

Source/TrioBank.h sisältää molempien soittimien käyttämät asetukset.
Komentorivityökalu ohittaa JUCE-kuoren ja sen jälkikäsittelyn.
