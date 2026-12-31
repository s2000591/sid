# Sid 0.6.0 – Tracker ja lainatut äänet

## Miksi kolme ääntä?

Yhdellä piirillä basso, arpeggio ja melodia käyttävät jo kaikki kolme
oskillaattoria. Rumpu saa yhden niistä lyhyeksi aikaa. Sen aikana sävelen
taulukot, liuku, vibrato ja MIDI-tapahtumat etenevät edelleen. Kun isku
päättyy, rekistereihin kirjoitetaan kyseisen hetken arvot. Jos kosketin
vapautui sillä välin, säveltä ei käynnistetä uudestaan.

Sama fyysinen oskillaattori ja verhokäyrä vaihtavat tehtävää. Aaltomuodon
vaihe ja ADSR:n taso voivat siis muuttua iskun seurauksena. Paluussa voi
kuulua uusi aluke. Rumpu ohittaa yhteisen suotimen lainan ajaksi.
2SID-tilassa molemmat piirit tekevät saman lainan. DIGI on edelleen erillinen.

## Soittaminen

Valitse esimerkiksi Trio: Loiste ja avaa viides välilehti TRACKER.
Valitse Motor, Katkos tai Kaarre. Valinta ottaa rytmin käyttöön.
ON seuraa soitettuja nuotteja. PLAY pyörittää kuviota ilman koskettimia.
STOP pysäyttää vapaan toiston ja odottaa pidettyjen nuottien vapautusta.
OFF poistaa myös rumpujen MIDI-ohjauksen. ARP ja SPLIT tukevat rytmiosaa.
POLY säilyttää tavallisen nuottijaon.

Kuvio on projektikohtainen ja säilyy sointia vaihdettaessa. Vanha projekti
aukeaa tyhjällä, poiskytketyllä kuviolla. Vapaa toisto ei tallennu.
Isännästä luetaan tempo. Ilman sitä käytetään 120 BPM. Kello käynnistyy
ensimmäisestä nuotista tai PLAY-painikkeesta. Se ei seuraa DAW:n
tahtipaikkaa tai kuljetuspainikkeita. Lyhyen tauon jälkeen kuvio voi jatkua
seuraavasta askeleesta. Kokonaisen kuudestoistaosan hiljaisuus nollaa sen.

- Pituus on 1–16 kuudestoistaosaa. Swing 0–50 % pidentää parin ensimmäistä
  ja lyhentää toista saman verran. Pariton viimeinen askel pitää peruskestonsa.
- Napsautus vaihtaa voimakkuutta tai komentoa. Vaihto+napsautus kulkee
  taaksepäin ja oikea painike tyhjentää solun. UNDO vaihtaa viimeisten
  kahden tilanteen välillä. CLEAR tyhjentää ruudukon.
- Rumpurivin nimipainike esikuuntelee äänen ja kytkee rytmiosan päälle.
  Pelkkään MIDI-soittoon sopii tyhjä ruudukko ja ON.

| MIDI-kanava 10 | Ääni | Laina | Syntetisointi |
|---|---|---:|---|
| 36 | Bassari | 79 ms | Kohinanapsu, putoava pulssi ja matala kolmio |
| 38 | Virveli | 65 ms | Kohina ja lyhyt pulssirunko |
| 42 | Suljettu hi-hat | 24 ms | Nopea kohina |
| 46 | Avoin hi-hat | 108 ms | Hitaammin vaimeneva kohina |
| 45 | Tomi | 91 ms | Sahasta putoavaan kolmioon |

Kolme iskun tasoa muuttavat vaimenemisaikaa. Hi-hatit katkaisevat toisensa.
Bassari ja tomi suosivat bassoa, muut arpeggiota. Vapaa ääni on etusijalla.
LOCK LEAD suojaa kolmatta ääntä. Yhtäaikaisten ruudukkoiskujen järjestys on
bassari, virveli, tomi, suljettu ja avoin hi-hat. Jos kaikki sallitut äänet
saivat jo uuden iskun, ylimääräinen jää pois. MIDI-iskut käsitellään saapumisjärjestyksessä.

## FX 1–3

Yksi komento ääntä ja askelta kohti. G liukuu edeltävästä korkeudesta
enintään oktaavin, V tekee yhden vibratojakson (±48 senttiä), R katkoo
gaten kolmeksi iskuksi, D pudottaa sävelen oktaavin, F laskee sustainia ja
katkaisee gaten lyhyesti lopussa, U nostaa säveltä kvintin. Komennot
nollaantuvat askelrajalla. Rummun rekisterit ohittavat efektin lainan ajan.

## Kokeet

Käännä [triojen renderöijä](triot.md) ja aja python3 tools/beat_scores.py.
Katkos A, B ja C käyttävät samaa 132 BPM:n nuottiraitaa. A soittaa trion,
B lisää rummut ja C myös FX-rivit. Kaarre käyttää 6581-piiriä ja 18 prosentin
swingiä. Rumpupöytä soittaa vain MIDI-kanavaa 10. Kaikki käyttävät yhtä piiriä.

Testit tarkistavat lainan, arpeggion etenemisen, nuotin vapautuksen kesken
iskun, kolmannen äänen suojan, rumpujen energian, sävelpudotuksen, swingin
ajoituksen, pysäytyksen, MIDI-reitityksen ja kuvion palautuksen.
