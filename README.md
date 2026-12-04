# Newstuff

Uudet pluginit (VST3, Windows) [kirjaston](https://github.com/s2000591/kirjasto) IDEAT.md-ideoista. DSP tulee kirjastosta
(`lib/kirjasto`, git-submoduli). GitHub Actions ajaa testit ja tekee Windows-buildit. Kun `CMakeLists.txt`:n versiolle
ei vielä ole tagia, mainin build tekee julkaisun (zip, jossa kaikki `.vst3`-kansiot).

| Plugin | Tyyppi | Mitä |
|---|---|---|
| **Liike** | efekti | Modulaatio ja dynamiikka: flanger, trancegate, pumppu, kompressori, transientti, kaaosmodulaattori |
| **Outo** | efekti | Oudot: Pakkaus, Hajoava silmukka, Elämä, Varjo, Kuiskaaja, Modeemi, Kiertorata, Binauraali, Pakkovire, Spektrimorph, Muotoilija, Lo-fi-suodin, Logiikka |
| **Kupla** | syntikka | Fysikaalinen kuplamalli: pulputtava goa-basso, vesipisarat, kiehuva kattila |
| **Usva** | syntikka | Atmosfäärisen black metalin tremolokitaraseinä koskettimilta |
| **Jaa** (Jää) | syntikka | Dispersiivinen jääpingi, laser-piu ja goa-zapit samasta mallista |
| **Pulsari** | syntikka | Pulsarisynteesi: rytmistä säveleen, potkusta bassoon, pulssimaski |
| **Skanneri** | syntikka | Scanned synthesis: heiluva jousi-massa-ketju luetaan aaltomuodoksi (ketju näkyy) |
| **Putki** | syntikka | Puhaltimet: huilu, ruoko (klarinetti, feedback-saksofoni) ja didgeridoo |
| **Mannerlaatta** | syntikka | Drooni geologisella aikaskaalalla: osasävelten vuoristot nousevat ja vajoavat |
| **Korva** | syntikka | Erotussävelet, binauraalinen huojunta ja loputon Shepard-ääni |
| **Myrsky** | syntikka | Tuuli viheltää sävelen, sade on arpeggio, ukkonen on basso |
| **Voimala** | syntikka | Muuntajan hurina, valokaari, releet ja Geiger soittimena |
| **KolmeKappaletta** | syntikka | Kolme toisiaan kiertävää oskillaattoria: etäisyydet = FM (radat näkyvät) |
| **Morse** | syntikka | Kirjoitettu teksti soi morsena nuotin korkeudella (tekstikenttä) |
| **Sauna** | syntikka | Löyly-riser säveleen, narisevat lauteet, vihtavirveli ja naksuva kiuas |
| **Lumi** | syntikka | Askeleet lumella: pakkanen = narinan korkeus, pidetty kosketin kävelee |
| **Ruoste** | syntikka | Syntikka, joka vanhenee soittaessa (kuluma tallentuu projektiin, Huolto-nappi) |
| **Sanelukone** | syntikka | Äänittää tulosta muutaman sekunnin ja soittaa sen koskettimilta kuluneelta nauhalta |
| **Puhuja** | syntikka | Suomenkielinen 80-luvun puhesyntetisaattori, joka laulaa tekstin (kokeellinen) |
| **Numeroasema** | syntikka | Vakoiluasema: numeroryhmiä suomeksi, tunnusmelodia, radiokeli ja häirintä |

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

### Usva

Jokainen kosketin on tuplattu kitarakieli (vasen ja oikea otto eri vireessä ja ajoituksessa), valinnaisesti kvintti ja
oktaavi. Kieliä näpätään tremolona (Hz tai isännän tahti), plektra vaimentaa kieltä ja raapaisee. Perässä HM-2-henkinen
särö, vahvistimen basso/keski/diskantti ja kaappi, etäinen kylmä FDN-halli ja **Kellari**: 0 = siisti tuotanto,
1 = kellarinauhoitus (kaista kapenee, kohina, huojunta, puristus, kapea stereo). Presetit: Kylmä seinä, Kellarin demo,
Usva järvellä, Talvimetsä, Puhdas tremolo, Hiillos, Vaimennettu ryske, Synkka tahti 1/32.

### Jää

Jäässä korkeat taajuudet kulkevat nopeammin, joten napsahdus saapuu laskevana vihellyksenä (sama ilmiö kuin laser-zap).
Heräte (napsahdus tai rätisevä halkeama) kulkee venytettyjen allpassien ketjun läpi ja soi säveleen viritetyssä
silmukassa. Pitkä soitto = jääpingi ja jääkello, Toisto = goa-zapit, Vihellys 100 % = laser-piu. Suunta voi olla myös nouseva.

### Pulsari

Pulsarijono (Curtis Roads): jokainen jakso alkaa pulsaretilla (formanttitaajuinen aalto ikkunan läpi), loput on
hiljaa. Sävel-tilassa tahti = soitettu sävel, Rytmi-tilassa tahti tulee Tiheydestä tai isännän tahdista ja sävel
formantista. **Pudotus** liu'uttaa tahtia ja formanttia nuotin alussa alas: potkurummusta bassoon. **Maski** (8 askelta)
ja todennäköisyys pudottavat pulsseja. **Pultsari**-nappi tekee pulsarista pultsarin: Promillet-nupin mukaan vire
sammaltaa ja lipsuu, pulssit hoipertelevat ja kompastuvat, välillä tulee hikka, ja tahdistettuna kuvio harhailee
tahdista ja löytää takaisin (presetit Pultsari ja Kotimatka).

### Skanneri

Scanned synthesis: 64 massan jousiketju heiluu omaa hidasta tahtiaan ja lukupää kiertää sitä soitetun sävelen
tahdissa. Nuotti tönäisee ketjua (vasara, sini, kohina, näppäys tai kaksi vasaraa), Tönäisy ja modulaatiopyörä
tönäisevät kesken nuotin. Polku valitsee lukujärjestyksen. Ketjun muoto näkyy käyttöliittymässä.

### Putki

Aaltojohdepuhaltimet. **Huilu** ja **Ruoko** soivat suljetun putken silmukalla (vire mitattu ±4 senttiä
110–1760 Hz), Ylipuhallus ja modulaatiopyörä sekoittavat rekisterihanan: huilu hyppää oktaavin, ruoko duodesimin, ja
välissä syntyy kiljuvia moniääniä (feedback-saksofoni). **Didgeridoo**: huulten surina, viritetty putki ja suun
formantit (Vokaali, Wow).

### Mannerlaatta, Korva, Myrsky, Voimala, Kolme kappaletta, Morse

- **Mannerlaatta**: 40 osasävelen maisema liikkuu Aikakauden tahtiin (sekunneista minuutteihin), Eroosio kuluttaa huippuja, Maanjäristys siirtää maisemaa äkisti. Legato liukuu minuutteja. Maisema näkyy pylväinä.
- **Korva**: Erotussävel-tilassa kaiutin soittaa vain kaksi korkeaa siniä ja melodia kuuluu niiden erotuksena (Apu lisää heikon todellisen erotussävelen). Huojunta on binauraalinen (kuulokkeet). Shepard nousee tai laskee loputtomasti ilman naksahduksia.
- **Myrsky**: Sää ↔ Soitin -nuppi. Tuuli viheltää pidettyjä säveliä, pisarat järjestyvät arpeggioksi isännän tahtiin, uusi alin sävel laukaisee ukkosen ja bassoäänen.
- **Voimala**: hurina ja valokaari soitetussa sävelessä (G1 ≈ 50 Hz verkko), releet tahtiin, Geiger tihenee soittaessa.
- **Kolme kappaletta**: kolme oskillaattoria painovoimasimulaatiossa. Kaaos 0 = vakaa kahdeksikkorata, 1 = sinkoilu. FM pysyy sävynä koko alueellaan (v0.3.1: aiemmin ristikkäinen takaisinkytkentä hajosi kohinaksi jo FM 0,5:n yläpuolella); kohinaksi hajoaminen tulee nyt Kaaoksesta (yli noin 0,8 ja iso FM).
- **Morse**: tekstikenttä (myös Ä, Ö, Å), nopeus wpm:nä tai tahdista. Jokainen kosketin lähettää viestin omalla sävelellään.

### Sauna, Lumi, Ruoste, Sanelukone, Puhuja, Numeroasema

- **Sauna**: nuotti heittää löylyä (kohina nousee soitettuun säveleen ja sihisee kivillä), lauteet narisevat sävelessä, vihta on lehtevä virveli ja kiuas naksuu. Lämpötila muuttaa kaiken sävyä.
- **Lumi**: askel on satojen kidemurtumien parvi (kantapää, rulla, varvas). Pakkanen kirkastaa ja nostaa narinaa, joka soi soitetussa sävelessä. Kävely vapaasti tai isännän tahtiin.
- **Ruoste**: tavallinen kahden oskillaattorin syntikka, joka kuluu jokaisesta nuotista: vire ajelehtii, suodin takertelee, kontaktit rätisevät ja pätkivät. Kuluma tallentuu projektiin ja näkyy palkkina. **Huolto** palauttaa uudeksi.
- **Sanelukone**: syntikka, jolla on audiotulo (Cubasessa sivuketju). **Nauhoita** tai valmiustila tallentaa 0,2–8 s, ja koskettimet soittavat sitä varispeedinä (C4 = alkuperäinen) kuluneelta nauhalta. Nauhaa ei tallenneta projektiin.
- **Puhuja**: kirjoita teksti suomeksi, ja jokainen kosketin laulaa sen omalla sävelellään. Numerot luetaan suomeksi. Pieni formanttisyntetisaattori, joten selkeys vaihtelee (kokeellinen).
- **Numeroasema**: jokainen kosketin lukee seuraavan viiden numeron ryhmän, ensin soi tunnusmelodia. Keli ja häirintä säädettävissä.

## Rakentaminen

```sh
git clone --recursive https://github.com/s2000591/newstuff
cmake -B build -A x64 && cmake --build build --config Release     # Windows
# testit ilman JUCEa
g++ -std=c++17 -O2 -Ilib/kirjasto/include tests/AlgoTest.cpp -o algo_test && ./algo_test
g++ -std=c++17 -O2 -Ilib/kirjasto/include tests/SynthTest.cpp -o synth_test && ./synth_test [wav-kansio]
```

Kirjaston päivitys: `git submodule update --remote lib/kirjasto`, minkä jälkeen commit.
