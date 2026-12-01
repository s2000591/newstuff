# Newstuff

Uudet pluginit (VST3, Windows) [kirjaston](https://github.com/s2000591/kirjasto) IDEAT.md-ideoista. DSP tulee kirjastosta
(`lib/kirjasto`, git-submoduli). GitHub Actions ajaa testit ja tekee Windows-buildit. Kun `CMakeLists.txt`:n versiolle
ei vielä ole tagia, mainin build tekee julkaisun (zip, jossa kaikki `.vst3`-kansiot).

| Plugin | Tyyppi | Mitä |
|---|---|---|
| **Liike** | efekti | Modulaatio ja dynamiikka: flanger, trancegate, pumppu, kompressori, transientti, kaaosmodulaattori |
| **Outo** | efekti | Oudot: Pakkaus, Hajoava silmukka, Elämä, Varjo, Kuiskaaja, Modeemi, Kiertorata, Binauraali, Pakkovire, Spektrimorph, Muotoilija, Lo-fi-suodin, Logiikka |
| **Kupla** | syntikka | Fysikaalinen kuplamalli: pulputtava goa-basso, vesipisarat, kiehuva kattila |

## Efektien yhteinen runko (Liike, Outo)

Sama runko kuin Effects-repon Kaiussa ja Viiveessä:

- **Algoritmi**: valitsin ja ◀ ▶. Vaihto häivyttää (~40 ms), jokainen algoritmi muistaa omat säätönsä, **Oletukset** palauttaa nykyisen.
- **Yleiset**: Mix (kuiva viivekompensoitu, joten spektriefektitkään eivät kampasuodata), matala ja korkea leikkaus, leveys ja ulostulotaso.
- **Tahdistus + Jako**: algoritmeille, jotka käyttävät aikaa (Flanger, Hajoava silmukka, Elämä, Kiertorata).
- **MIDI**: Pakkovire ja Spektrimorph ottavat säveliä plugin-raidalta.
- **Sivuketju** (Outo): Spektrimorph voi käyttää isännän sivuketjua kantoaaltona.
- Viive ilmoitetaan isännälle algoritmin mukaan (STFT-algoritmit 1024–2048 näytettä).
- **Turvaketju** (`kh::SafetyChain`) on aina viimeisenä: NaN-vahti, DC-esto ja limitteri −1 dBFS:ssä.

## Liike

| Algoritmi | Mitä tekee |
|---|---|
| Flanger | Perus, through-zero (märkä ohittaa kuivan: täysi nolla), jet (eksponentiaalinen pyyhkäisy) ja barberpole (loputtomasti ylös tai alas). Tahdistettuna yksi kierros = Jako ja vaihe lukittuu tahtiin |
| Trancegate | 12 kuviota + oma 16 askeleen kuvio, askel 1/32–1/4, pituus, attack/release, swing, ping-pong |
| Pumppu | Sidechain-pumppu ilman sivuketjua: syvyys, palautus, muoto, jakso. Kuuntele: tulon omat iskut laukaisevat |
| Kompressori | Määrä (kynnys + suhde), nopeus, luonne (VCA → opto), rinnakkaiskompressio, automaattinen taso |
| Transientti | Isku ja sustain −1..1 |
| Kaaosmodulaattori | Kaksoisheiluri, Lorenz, Rungler, kolme kappaletta tai iskujen laukaisema verhoketju liikuttaa Katkarapu-suodinta, tasoa ja panorointia |

## Outo

| Algoritmi | Mitä tekee |
|---|---|
| Pakkaus | Huono MP3 efektinä 320 → 8 kbps: kaista katoaa, kvantisointi kurlaa, linnut sirisevät, esikaiku, joint stereo -romahdus |
| Hajoava silmukka | Nauhasilmukka, joka kuluu joka kierroksella (Disintegration Loops). Kaappaa-painike, automaattinen kaappaus, Uusi nauha |
| Elämä | Game of Life 48 taajuuskaistan × 16 askeleen ruudukossa. Kuusi sääntöä, ruudukko näkyy käyttöliittymässä |
| Varjo | Äänen negatiivi: kohina tulon spektrin aukkoihin |
| Kuiskaaja | Mikä tahansa ääni kuiskaa (verho säilyy, sävelet kohinaksi) |
| Modeemi | Ääni modeemin piipitykseksi ja takaisin. Linjan laatu ja kellovirhe rikkovat |
| Kiertorata | Ääni kiertää kuulijaa Keplerin radalla: Doppler, etäisyys, binauraalinen suunta. 1–4 kappaletta |
| Binauraali | Suunta, korkeus ja etäisyys kuulokkeille, kierto ja vaeltelu |
| Pakkovire | Resonaattoripankki seuraa MIDI-melodiaa: rummut ja kohina laulavat. Drooni ilman MIDIä |
| Spektrimorph | Vokooderi, ristiinsynteesi ja morph. Kantoaalto: sivuketju tai sisäinen sahasointu (MIDI tai valitut sävelet) |
| Muotoilija | Piirrettävä waveshaper: kaksi 9 pisteen käyrää faderein, morph, leikkaus/taitto/kierto. Käyrä näkyy |
| Lo-fi-suodin | Katkarapu, Villapaita tai Kumiankka, joiden ydin lasketaan alennetulla taajuudella ja bittisyvyydellä |
| Logiikka | CMOS-logiikkakohina rengasmoduloi, amplitudimoduloi tai lisätään tulon verhon mukaan |

## Syntikoiden yhteinen runko

- Säätimet osioittain, **presetit** (valikko ja ◀ ▶, myös isännän ohjelmalistana). Uusi instanssi alkaa ensimmäisestä presetistä.
- Näytetarkka MIDI, pitch bend (alue säädettävä), mono/legato liu'ulla.
- Turvaketju viimeisenä kuten efekteissä.

### Kupla

Jokainen nuotti on virta resonoivia kuplia, joiden sävel nousee pintaa kohti (Minnaertin resonanssi, van den Doelin
malli). **Sävel**-tilassa kuplat soivat soitetussa sävelessä ja tahdistuvat tempoon (pulputtava goa-basso),
**Luonnollinen**-tilassa koot arvotaan (kiehuva kattila), **Pisara**-tilassa nuotti on yksi pisara. Runko soi kuplien
alla, ja perässä on resonoiva alipäästö ja särö. Presetit: Pulputtava goa-basso, Bloop-basso, Vesipisarat, Kiehuva
kattila, Akvaario, Kuplaplingit, Suokaasu, Chip-kuplat.

## Rakentaminen

```sh
git clone --recursive https://github.com/s2000591/newstuff
cmake -B build -A x64 && cmake --build build --config Release     # Windows
# testit ilman JUCEa
g++ -std=c++17 -O2 -Ilib/kirjasto/include tests/AlgoTest.cpp -o algo_test && ./algo_test
g++ -std=c++17 -O2 -Ilib/kirjasto/include tests/SynthTest.cpp -o synth_test && ./synth_test [wav-kansio]
```

Kirjaston päivitys: `git submodule update --remote lib/kirjasto`, minkä jälkeen commit.
