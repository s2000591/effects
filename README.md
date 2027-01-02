# Effects 0.10.1 · 40 VST3-efektiä

[Uudet mittarit ja korjaimet](docs/Lab.md) · Kehityshaara, ei 0.10.1-jakelussa.

**0.10.1:** uudempi kirjasto. Suotimet, säröt ja osa kaiuista ovat kevyempiä, ja ääni on ennallaan (kirjaston vertailussa suurin ero −154 dB). Mittaukset ovat [kirjaston kuormamittauksissa](https://github.com/s2000591/kirjasto/blob/main/docs/Kuorma.md). Ei kokeiltu DAWissa.

[Riivinraudan ja muiden miksaustyökalujen käyttö](docs/Miksaus.md) · [Työjono](docs/Tyojono-miksaus.md)

**[Teemat, skaalaus ja editorien testaus](docs/Editorit.md)**
**[Kokoelma, käyttöohjeet ja kehitysohjeet](docs/Efektijako.md)**

| Käyttö | Pluginit |
|---|---|
| Kaiut ja viiveet | Kaiku (20), Viive (12), Sadekone |
| Resonanssit ja rakeet | Takaisku (9), Hiukkanen |
| Mittaus ja viimeistely | Riivinrauta, Mastermittari, Peitto, Väistö, Leikkuri, Vertailu |
| Miksaus | Vaihemittari, Punnus, Puristin, Spektriprassi, Isku, Vaakataso, Katto |
| Analyysi | Paino, Leveys, Hanta |
| Korjaus | Portti, Silottaja, Sihti, Ojentaja, Erottelija, Ankkuri, Kuivain, Puhdistaja |
| Väri ja särö | Väri, Särö, Muotoilija |
| Liike ja suodatus | Keinu, Liike, Avaruus, Suodin, Tulivuori |
| Äänimuisti ja muunnokset | Silmukka, Kudos, Häiriö |

Syntikoiden neljän nupin Efektiketju on [kirjastossa](https://github.com/s2000591/kirjasto). Itsenäiset efektit käyttävät DSP-luokkia suoraan. Newstuff on soitinkokoelma.

## Häiriö

Siirtolinja, Modeemi ja PLL:n oskillaattori seuraavat tulon voimakkuutta. Sama koskee
Vastaanottimen kohinaa tai omaa ääntä tuottavia malleja. Kellot jatkavat käyntiään
tauoilla, mutta tyhjästä tulosta ei kuulu kantoääntä. EME:n viivästetyt kaiut saavat
soida loppuun. Siirtolinja seuraa vasenta ja oikeaa kanavaa erikseen. Modeemi käyttää
koodattavaa monosummaa.

StudioTest tarkistaa kaikki seitsemän algoritmia hiljaisella tulolla ja säädinten
vaihtuessa 44,1, 48 ja 96 kHz:llä. Se tarkistaa myös hiljaisen signaalin,
Siirtolinjan sammumisen ja EME:n ensimmäisen kaiun.

## Vaihemittari

Lisää **Vaihemittari bassoraidalle** ja ohjaa bassorumpu Kick-sivuketjuun. A on alkuperäinen basso. B on kokeilu, jossa voit siirtää bassoa ±12 ms, kääntää polariteetin ja kiertää vaihetta taajuuden mukaan. Kartan A- ja B-rivit vertaavat samaa soittoa 2–16 tahdin ajalta. Valitse isku napsauttamalla. **Erotus B − A** soittaa vain muutoksen.

[Kuuntelutavat, kartta ja rajoitukset](docs/Vaihemittari.md)

## 0.9.1 – Auto Gain

Isku, Spektriprässi ja Vaakataso saivat valinnaisen automaattisen tasonkorjauksen.
Punnuksen Pika-tila mittaa nyt ääntä. Punnuksen muut mallit ja Puristin käyttävät edelleen omia säätimiään.
Katossa ulostulon määrää huippuraja. [Käyttö ja mittausperiaate](docs/Efektijako.md#auto-gain)

## Hiukkanen – oma editori

Syötä stereoääntä. Valitse A–D ja vedä yläpalkista lukukohta (vasemmalla 30 s sitten, oikealla nykyhetki).
Palkin väritetyn osan pituus kertoo, kuinka paljon muistissa on. Merkki on pyyntö:
moottori siirtää tarvittaessa raetta, jotta se pysyy puskurissa. Pienet värimerkit
näyttävät todelliset lukukohdat. Freeze pysäyttää kirjoituksen, ei rakeita.

* Cloud näyttää aktiivisten rakeiden panoroinnin ja transponoinnin (asteikon rajat ±24 st).
  Oikealle osoittava kärki soi eteenpäin. Viivan pituus kuvaa kestoa, kirkkaus
  ikkunaa, tasoa ja MIDI-voimakkuutta. Väri kertoo lukupään. Päällekkäiset pisteet
  voivat peittää toisensa, aivan lyhyet rakeet voivat osua kuvien väliin.
* Spectrum näyttää ulostulon monosumman historian (2048 pisteen Hann-FFT, 40 Hz–20 kHz,
  näytetaajuuden sallimissa rajoissa). Yksi sarake per päivitys, uusin oikealla.
* Nebula piirtää soivat rakeet kirkkaiksi ytimiksi pyörivään 3D-pilveen.
  Väri kertoo lukupään. Panorointi, sävelkorkeus ja rakeen ikä vaikuttavat sijaintiin.
  Pöly seuraa ulostulon monosumman kahdeksaa taajuuskaistaa. Se on visuaalinen
  jälki, eikä pölypisteitä lasketa rakeiksi. Pyörähdys kestää noin 35 s tavoitenopeudella.
  - Vedä tyhjää taustaa kääntääksesi näkymää, zoomaa rullalla ja palauta kamera kaksoisklikillä.
  - Vedä kirkasta ydintä vaakasuunnassa säätääksesi samanvärisen lukupään stereotasapainoa.
    PAN, RAIN, WIND ja DRY ovat automatisoitavissa. Kameran asento on editorikohtainen.
  - Oikea klikkaus pudottaa pisaran osutun ytimen ryhmään tai taustalla valittuun ryhmään.
    Tämä on hetkellinen soittotapahtuma. RAIN tuottaa automaattisia pisaroita myös ilman editoria.
  - Pisara putoaa 360 ms, antaa jouselle sivusysäyksen ja kastelee ryhmän. Märkyys
    vaimentaa liikettä ja sekoittaa mukaan 650 Hz alipäästettyä ääntä. DRY on kuivumisaika
    täydestä märkyydestä sekunteina. WIND liikuttaa ryhmiä eri vaiheissa.
    Pisarat kohdistuvat lukupäihin, joten kastuminen jatkuu uusissa rakeissa. Sade ja
    tuuli alkavat nollasta. Muut näkymät eivät sammuta niitä. Init palauttaa säätimet.
  - CYCLE 16 s käynnistää toistuvan kierron. Sade alkaa heti, pakkanen 2,5 s ja
    sulaminen 7,5 s kohdalla. 13 s kohdalla lämpötila palautuu neutraaliksi.
    Kierto ohittaa TEMP-säädön ja ohjaa sadetta sekä höyryn vähimmäismäärää.
    DRY ja sateen määrä vaikuttavat siihen, ehtiikö kaikki kuivua ennen seuraavaa kierrosta.
  - TEMP on suhteellinen lämpötila (−1…1). Jää lukitsee ryhmän liikettä ja pidentää
    uusia rakeita enintään kolminkertaisiksi. VAPOUR synnyttää haihtuvasta vedestä
    oktaavia ylempiä 240 ms rakeita. BOLT säätää salamoiden tiheyttä. Kukin isku
    tuottaa kaksi 76 ms katkelmaa eri puolille stereokuvaa, nopeuksilla 3x ja 4x.
    MIDI-tilassa lisärakeet käyttävät alinta painettua kosketinta.
  - GRAVITY vetää kohti keskustaa, kaventaa stereokuvaa ja hidastaa uusia rakeita
    enintään oktaavin. Toistonopeus lukitaan rakeen syntyessä. Kaikilla rakeilla
    on yhteinen 256 äänen raja. Vanhat efektiasetukset toimivat uusien säätimien nolla-arvoilla.
  - COLLIDE vaihtaa tavalliset rakeet kaksiulotteiseen törmäysmalliin.
    Kuivat rakeet kimpoavat ja osuma korostaa ääntä hetkeksi. Keltainen rengas
    merkitsee iskua. Kun kummankin ryhmän vettä on yli 14 %, 2–6 raetta
    voi yhdistyä siniseksi pisaraksi. Ne liikkuvat yhdessä ja niiden taso
    pienenee joukon koon mukaan. Jäätyminen, kuivuminen, salama, rakeiden
    päättyminen tai BOND-ajan täyttyminen hajottaa pisaran. BOND on yläraja.
    DROPS näyttää ryhmien määrän, CONTACTS ja SPLITS tapahtumat käynnistyksestä.
    Malli tarkistaa lähinaapurit 200 kertaa sekunnissa. Kamera ei muuta
    törmäyksiä. Lisärakeet (höyry ja salamat) eivät itse liimaudu.
  - Kun COLLIDE on päällä, CHARGE säätelee paikallista vetoa ja hylkimistä.
    Tavalliset rakeet syntyvät vuorotellen plus- ja miinusmerkkisinä. Turkoosi viiva
    kuvaa vetoa ja oranssi hylkimistä. Lähietäisyydellä toistensa ohi liikkuvat
    vastakkaismerkkiset rakeet kasvattavat yhteistä varausta. Täysi mittari purkautuu
    voimakkaimman kohtaamisen kohdalla, sytyttää kahden lukupään tai saman pään
    välähdyksen ja laukaisee lyhyet korkeat rakeet. ARCS laskee nämä purkaukset.
    BOLT tuottaa satunnaisia salamoita tästä riippumatta. Kokeile aluksi BOLT 0,
    CHARGE 1 ja Avaruuspöly. Hiljaisessa tai harvassa kentässä purkauksia voi
    syntyä harvoin. FIELD kaartaa eri etumerkkien liikeratoja vastakkaisiin suuntiin.
    FIELDin etumerkki vaihtaa kaarteen suunnan. Kentät toimivat myös editori suljettuna.
* Orbit kiertää neljällä kehällä rakeen elinkaaren ja suunnan mukaan.
* Weave näyttää valitun Cells- tai Weave-pään 16 viimeistä riviä.
  Syttyvä ruutu tarkoittaa Wearin läpäissyttä laukaisuyritystä. MIDI ja puskurin
  täyttö ratkaisevat syntyykö ääntä. Cell rule ja Wear vaikuttavat kaikkiin päihin.
* Expand piilottaa säätimet. Controls palauttaa ne. Valitse 15, 30 tai 60 kuvaa/s.
  Päivitys riippuu myös isännän audiolohkon koosta. Piirto ja FFT tehdään käyttöliittymäsäikeessä.

Load preset kopioi asetukset nykyisiin parametreihin. Avaruuspöly levittää kolme
kerrosta, Jäätynyt kuoro soi pitkin rakein (kokeile Freezeä parin sekunnin jälkeen),
Persialainen matto avaa kudonnan ja Konehuone yhdistää iskut kelloon.
Nämä neljä säilyttävät Freezen ja MIDI-juuren. Init palauttaa kaikki 62 oletusta.
Valinta ei tyhjennä äänipuskuria. Aiemmat parametritunnisteet ja projektit säilyvät.

## 0.8.0 – miksaus

### Puristin ja Punnus

Valitse Punnuksen alareunasta Puhdas tai jokin seitsemästä klassikkotulkinnasta.
Mallin vaihto editorissa asettaa suhteen, alukkeen, palautuksen ja pehmennyksen.
Kynnys, tunnistussuodin, Mix, Auto Gain ja Ulos säilyvät. Isännän automaatiossa
Malli vaihtaa pelkän käyttäytymisen, jotta muut parametrit voi automatisoida erikseen.

| Valinta | Esikuva | Mitä kuunnella |
|---|---|---|
| 76 / FET | 1176 | Nopea iskun hallinta, lyhyt palautus |
| 76 / All Buttons | 1176 kaikkien suhdepainikkeiden yhdistelmällä | Tiukka suhde, epälineaarinen ajoitus ja vahva kyllästys |
| 2A / Opto | LA-2A | Optinen muisti ja pitkittyvä palautuminen |
| 160 / RMS | dbx 160 | RMS-tunnistus ja jyrkkä kynnys |
| 4000 / Bus | SSL-bussikompressori | Hitaampi tartunta ja yhteinen stereovaimennus |
| 33609 / Diodi | Neve 33609 | Diodisillan väritys ja kaksivaiheinen palautus |
| 670 / Vari-Mu | Fairchild 670 | Tason mukaan kasvava suhde ja pitkä muisti |

Kyse on omista käyttäytymismalleista. Ajoitukset ovat lähtökohtia ja niitä voi säätää
esikuvien alueiden ulkopuolelle. Laitteita ei ole käytetty vertailumittauksissa.


Puristin käsittelee neljää taajuusaluetta. Punnus on koko signaalin yhteinen kompressori.
Sininen näyttää tulon huiput, minttu lähdön ja oranssi vaimennuksen samassa dB-asteikossa
yläreunasta alaspäin. Puristimessa näytetään eniten vaimentava kaista ennen Mix- ja
Auto Gain -säätöjä. Pysäytä pysäyttää vain kuvan. Vie hiiri iskun kohdalle tarkistaaksesi
10 ms jakson arvot. 1 s / 4 s vaihtaa näkymän pituutta.

Puristimessa valitse malli ja sen jälkeen piiri. Vertaa piirejä näyttää kuuden tunnistimen
vasteen samasta tulosta samoilla kynnyksillä ja eri palautumisajoilla. Piirivalinta määrää
kuultavan äänen. Nämä ovat käyttäytymismalleja, eivät tiettyjen laitteiden kopioita.
Opto reagoi valokennon tavoin hitaasti, pitkän puristuksen jälkeen hitaammin.
Diodisilta lisää kyllästystä. FET tarttuu iskuun nopeasti. VCA palautuu tasaisesti.
Vari-Mu tiukentaa suhdetta tason kasvaessa. Alkuperäinen säilyttää 0.7:n asetukset.
Kuuntelu ei muuta valittua piiriä.

Punnuksessa kokeile ensin 3:1, Attack 12 ms ja Release 140 ms. Laske kynnystä kunnes
oranssi käyrä käy iskuilla noin 2–4 dB alhaalla. Violetti viiva on kynnys. Oikealla on
staattinen siirtokäyrä ennen ajoitusta ja lisävahvistusta. Jos bassorumpu pumppaa liikaa,
nosta Tunnistus HP noin 80 hertsiin. Se vaikuttaa vain tunnistukseen. Erotus soittaa
kuivan ja kompressoidun erotuksen ennen tasonsovitusta ja rinnakkaissekoitusta.
Kuuntelu päättyy kun suljet editorin. Auto Gain nostaa käsiteltyä ääntä enintään 9 dB.

### Spektriprässi (Spektriprassi.vst3)

Anna efektin kuunnella muutama tahti. Keltainen viiva on opittu suhteellinen tavoite,
alapaneelissa vihreä tarkoittaa nostoa ja oranssi vaimennusta. Jäädytä tavoite
lukitsee jakauman ja tallentaa sen projektin mukana. Vapautus aloittaa uuden oppimisen.
Ilman lukitusta oppiminen jatkuu koko ajan. Käytössä on oletuksena 32 kaistaa,
tarkassa tilassa 64. Näyttö käyttää aina 64 mittauspistettä.

Tasoitus hillitsee tavoitteen ylityksiä, Naapurit pehmentää vierekkäisten alueiden eroja,
Resonanssit hillitsee paikallisia huippuja ja Hännät nostaa tavoitteen alittavia yksityiskohtia.
Kokeile Liioittelua pienellä Tasoituksella ja Resonanssit nollassa. Jätä ulostuloon tilaa.
Kaistat määräytyvät hertseinä. FFT-pisteiden teho jaetaan viereisille kaistoille.
Isännälle ilmoitettu viive on 2048 näytettä taajuuksilla 44,1 ja 48 kHz,
4096 taajuuksilla 88,2 ja 96 kHz sekä 8192 taajuuksilla 176,4 ja 192 kHz.
Tämä vastaa noin 43–46 ms. Opeta vanhojen asetusten jäädytetty vertailukäyrä
uudelleen, koska kaistojen rajat ovat muuttuneet.

### Vaakataso ja Katto

Vaakataso näyttää stereokorrelaation. Vasemmalle punaiselle painuva mittari voi kertoa
monossa häviävistä äänistä. Tarkista Mono- ja Sivut-asennoilla ja palauta Stereo ennen vientiä.
Mono alle vaimentaa sivusignaalia loivasti valitun jakotaajuuden alapuolella. Nolla ohittaa suodatuksen.

Katto linkittää stereokanavat ja ennakoi noin 3 ms. Oletus on näytehuippu. Valitse True peak 4x tai 8x näytteiden välisten huippujen arviointiin. Tulokäyrä näyttää signaalin sisäänmenovahvistuksen jälkeen. Mittaa äänekkyys erikseen Mastermittarilla.

## Puristimen perustoiminnot

Nelikaistainen VST3 rumpubussille, mono tai stereo. Kokeile tavallisen kompressorin jälkeen.
Jätä huippuihin tilaa. Auto Gain sovittaa keskimääräistä sähköistä tehoa
(RMS, enintään ±6 dB), ei mittaa LUFS-arvoa eikä rajoita huippuja.
Ulos on erillinen käsisäätö. Punainen varoitus kertoo 0 dBFS:n ylityksestä.

1. Kierrätä edustavaa rumpuosuutta ja paina Kuuntele. Ääntä ei tallenneta.
2. Kahdeksan aktiivisen sekunnin jälkeen paina Ota käyttöön, jos ehdotus sopii.
   Kuuntelu käyttää kaistojen 10 ms huippujen 90. prosenttipistettä ja koko
   signaalin huipun suhdetta RMS-tasoon. Se ehdottaa Pehmeää tasaiselle tai
   Napakkaa iskevälle materiaalille sekä neljää kynnystä, puristusta, napakkuutta
   ja liimaa. Mix, Auto Gain ja Ulos säilyvät. Keskeytä hylkää kuuntelun.
3. Lisää Napakkuutta päästääksesi iskun alun läpi. Liima yhdistää
   kaistojen vaimennusta voimakkaimman mukaan. Mix sekoittaa käsittelyä.
   Oranssi näyttää vaimennuksen, vihreä noston. Jakotaajuudet ovat noin
   100, 500 ja 5000 Hz. Loivat suotimet summautuvat ykkösvahvistuksella kuivaan.
4. Pehmeä (1,7:1) tasaa rauhallisesti, Napakka (3:1) toimii yleismallina.
   Tehdas (5:1) säröttää kaistoja pehmeästi. Murska (9:1) nostaa myös
   hiljaisempia häntiä. Nämä ovat omia toimintamalleja. Kokeile viimeisiä
   kahta käsin pienellä Mix-arvolla. Vertaa tasoja vasta muutaman sekunnin kuluttua.


## Hiukkanen 0.6 – stereona toimiva VST3-efekti

Syötä ääntä vähintään sekunti, kytke Freeze ja reititä MIDI samalle efektille. A / MIDI chord muuttaa koskettimet yhtä aikaa soiviksi transponoinneiksi suhteessa MIDI root -nuottiin (60 = alkuperäinen korkeus). Kun MIDI on päällä ja nuotteja ei ole pohjassa, uusia rakeita ei synny. Aseta Mix täysille kuullaksesi pelkät rakeet. B–D ovat aluksi pois. Kokeile B:llä rytmiä ilman MIDIä A:n soinnun alla.

Yhteinen 30 s rengaspuskuri, neljä itsenäistä lukupäätä ja enintään 256 yhtäaikaista stereoääntä. Lookback valitsee kohdan sekunteina, Spread hajottaa aikaa ja panorointia. Cloud käyttää Density-arvoa rakeina sekunnissa, muut kellotetut tilat pyöristävät sen neljäsosan askeliksi iskua kohti. Tempo seuraa isäntää, vaihe on vapaa. Transient kuuntelee tulon iskuja. Cells käyttää 32 solun sääntöä, Weave peilaa rivin ja lisää reunuksen. Wear harventaa kumpaakin. Feedback kierrättää märän äänen pehmeän rajoituksen kautta. Freeze pysäyttää kirjoituksen. Säädöt tallentuvat, äänipuskuri ei. Äärimmäiset transponoinnit vaativat pitkän äänityksen tai lyhyemmät rakeet. Kaikki päät summautuvat stereoon.



## Kaiku, Viive, Sadekone ja Takaisku

Yhteisen rungon säätimet vaihtelevat algoritmin mukaan.

- **Algoritmi**: valitsin ja ◀ ▶ -napit. Vaihto häivyttää vanhan ulos ja uuden sisään (~40 ms). Jokainen algoritmi muistaa omat säätönsä, ja **Oletukset** palauttaa nykyisen algoritmin säätimet.
- **Yleiset**:
  - **Mix**: keskellä sekä kuiva että märkä soivat täysillä, oikealla soi pelkkä märkä.
  - **Esiviive** (vain Kaiussa): 0–250 ms.
  - **Matala leikkaus** ja **Korkea leikkaus**: suotimet märälle.
  - **Leveys**: märän stereoleveys, 0–200 %.
  - **Duckaus**: märkä painuu, kun kuiva soi.
  - **Ulos**: ulostulotaso.
- **Jäädytys**: häntä jää soimaan. Toimii algoritmeissa, jotka tukevat sitä; muissa nappi on himmeä.
- **Tahdistus + Jako**: aika tulee isännän tempoista (1/64 … 2/1, trioli ja pisteellinen). Algoritmin oma Aika-nuppi ei silloin vaikuta.
- **MIDI-sisääntulo**: Viritetty ja Sointuviive lisäävät soitetut sävelet valittujen sävelten päälle.
- **Makro**: iso nuppi liu'uttaa tallennetusta tilasta A tilaan B ne säätimet, joissa A ja B eroavat (◆).
  Jokaisella algoritmilla on omat tilansa. Kaiussa ja Viiveessä tehtaan A = oletukset ja B = sama algoritmi villinä
  (isompi, pidempi, feedback, modulaatio ja algoritmin omat erikoisuudet täysillä), ja makro on oletuksena pois päältä,
  joten nupit toimivat kuten ennen. Nupin kääntäminen laittaa makron päälle. Ks. Sadekoneen makro alla.
- **Turvaketju** (`kh::SafetyChain`) on aina viimeisenä: NaN-vahti, DC-esto ja limitteri −1 dBFS:ssä.
- Tulo voi olla mono tai stereo, ja ulos tulee aina stereo.

## Takaiskun alkuperäiset mallit

**Takaisku** tarvitsee ääntä sisään. Kokeile kuivaa rumpua tai lyhyttä syntikkaääntä. Valitse Lasi ja säädä Materiaalia. Vire seuraa viimeisintä MIDI-nuottia, kun MIDI on päällä. Ilman nuottia käytetään Vire-säädintä. Puhtaassa silmukassa pidä Kierto keskellä ja Palaute positiivisena. Käänteinen palaute vaihtaa resonanssien taajuuksia.

Valitse Putki, Valokaari, Aaltojakso, Kuvavirhe, Rengas tai Vaihelukko. Kokeile samalla määrällä sijainteja Ennen, Silmukassa ja Jälkeen. Puhdas ohittaa muunnoksen. Solukossa ja Elinkaaressa Tahdistus kytkee liikkeen isännän tempoon. Jäädytys kierrättää 200 ms märästä äänestä. Kuvavirhe käsittelee 64 näytteen lohkoja, joten märkä haara viivästyy. Muunnokset ovat omia kokeiluja.

Kaiku, Viive ja Sadekone säilyttävät tunnisteet ja algoritmijärjestyksen. Yhteinen prosessori ajoittaa MIDI-nuotit lohkon sisällä.

## Kaiku

| Algoritmi | Esikuva / idea | Mitä tekee | Jäädytys |
|---|---|---|---|
| Sali | FDN-halli | Siisti halli: varhaiset heijastukset ja bassolle oma decay | ✓ |
| Levy | Dattorro | Klassinen levykaiku: tiheä, kirkas ja leveä | ✓ |
| Huone | kuvalähdemalli | Laatikkohuoneen heijastukset (korvat erillään) ja lyhyt häntä. Säätimet: etäisyys ja absorptio | |
| Jousi | jousikaiku | 1–3 jousta: chirp ("piu"), drip ja heilunta | |
| Musta aukko | Eventide Blackhole -henkinen | Valtava moduloitu tila: painovoima aina äärettömään asti, turpoaminen ja takaisinkytkentä | ✓ |
| Ilmakehä | NE **Electus Versio** | Ei aivan kaiku, ei aivan delay (ks. alla) | ✓ |
| Toisaalla | Artists in DSP MYON | Rekursiivinen kaiku: puhtaasta huoneesta harmonisiin drooneihin | |
| Luola | AberrantDSP Lair | Viisi kaikulaitetta, joista kaksi soi rinnakkain | |
| Spektrikaiku | ADPTR Utopia / BLEASS | STFT-kaiku: shimmer, sumennus, portti ja resonanssi. Märkä tulee ~32 ms myöhässä | ✓ |
| Meri | Arturia REV Ocean | Hall ja makrot Syvyys, Vaahto ja Vuorovesi | |
| Viritetty | Eventide Temperance | Kaiun sävy tulee valituista sävelistä (näppäimet ja MIDI) | |
| Valo | Lese Hikari | 90-luvun levykaiku ja satunnaisuuden kartta, jossa on anomalioita | |
| Parvikaiku | Soundtoys SpaceBlender | Tekstuuri muotoilee kaiun. Portti = portitettu 80-luvun rumpukaiku | |
| Turpoama | Strymon BigSky **Swell** | Jokainen isku turpoaa sisään. Kuiva märkään + Mix oikealle = voluumipedaali-swell | ✓ |
| Kukinta | BigSky **Bloom** | Häntä kiertää pitkässä silmukassa, joka kukkii esiin soiton jälkeen | ✓ |
| Kuorokaiku | BigSky **Chorale** | Häntä laulaa vokaaliformanttien kautta, vokaali liikkuu tai seuraa soittoa | ✓ |
| Epälineaarinen | AMS RMX16 **Nonlin** | Portti, takaperin, laskeva ja suhahdus | |
| Katedraali | Meris Mercury7 **Cathedra** | Hännän jokainen kierros liukuu sävelessä (vektori) | ✓ |
| Tumma tähti | Old Blood Noise **Dark Star** | Kaksi sävelsiirtoa, pad-kaiku, murskain ja suodin | ✓ |
| Murska | Eventide **MangledVerb** | Kaiku säröön, särö kaikuun tai molemmat, portti | ✓ |

## Viive

| Algoritmi | Esikuva / idea | Mitä tekee | Jäädytys |
|---|---|---|---|
| Perusviive | perusdelay | Stereo, ping-pong tai ristiin. Feedbackissa HP/LP ja lämpö. Modulaatio ja aikaliuku | ✓ |
| Diffuusioviive | diffuusiodelay | Toistot sumenevat joka kierroksella, kunnes delaysta tulee kaiku | ✓ |
| Aikakone | **Tap-O-Matic** / OAM Time Machine | 8 hanaa (ks. alla) | ✓ |
| Ilmakehä | NE **Electus Versio** | Sama kuin Kaiussa | ✓ |
| Luotain | Qu-Bit Nautilus | Viiveverkko: Sensors, Dispersal, Reversal, Chroma ja beat repeat | ✓ |
| Spektriviive | spektrinen delay | Jokaisella taajuuskaistalla oma viive, sävelsiirto ja jäädytys | ✓ |
| Rakeviive | granulaarinen | Grainit viiveestä: sävel, hajonta, spray ja takaperin | ✓ |
| Kasetti | nauhakaiku | Wow, flutter, kuluminen, kohina, katkot ja kolme lukupäätä | |
| BBD | bucket brigade | Oikeasti kellotettu: laskostuu ilman anti-aliasia | |
| Digiviive | varhainen digitaalinen | Näytetaajuus, bitit, aliasointi, μ-law ja glitch | |
| Sointuviive | sointuun kiteytyvä | Toistot kiteytyvät valittuihin säveliin (näppäimet ja MIDI) | ✓ |
| Parviviive | monihana | 2–32 iskua: tekstuuri, kaari (pomppiva pallo) ja parvi | |

### Aikakone (Tap-O-Matic / Time Machine -henkinen)

- **Faderit**: kuiva "hana 0" ja hanat 1–8. Jokaisen alla on **balanssi**, joka vaimentaa vastakkaista kanavaa (mono-tulolla se toimii panorointina).
- **Aika** = pisimmän hanan (8) aika, enintään 8 s. **Spread**: keskellä hanat ovat tasavälein, vasemmalla ne kasautuvat nykyhetkeen ja oikealla pisimmän ajan päähän.
- **Feedback**: noin 90–100 % on *sound on sound* (ääni ei häviä eikä kasva). Sen yli tulee vahvistinmainen kaaos ja **blur** (hanojen siirtymät satunnaistuvat). **FB-lähde**: kaikki hanat (tasoineen) tai vain hana 8.
- **HP/LP + Reso**, **Suodin**-paikka:
  - **Feedback**: ensimmäinen kierros soi suodattamattomana ja myöhemmät suodattuvat.
  - **Tulo**: kaikki suodattuu.
- **Ajan muutos** ei taivuta säveltä. Hanat siirtyvät uuteen kohtaan ristiinhäivyttäen (~200 ms), kuten esikuvassa.

### Ilmakehä (Electus Versio -henkinen)

- **Koko**: vasemmalla kampamaiset purskeet (4 ms), oikealla pitkät kaiut (2 s). **Tahdistettuna** Koko on kellon kerroin (2/1, 7/4, 3/2, 5/4, 1/1, 7/8, 3/4, 5/8, 1/2), ja kello = Jako.
- **Dense**: 0 = selkeät kaiut, 1 = kaiut sumenevat kaiuksi.
- **Regen**:
  - puoliväliin asti kesyt hännät
  - puolivälin yli 100 % (ikuinen, kehittyvä)
  - yli 3/4 uusi tulo **duckaa** hännän.
- **Sävy**: DJ-suodin silmukassa (vasemmalle alipäästö, oikealle ylipäästö).
- **Nopeus** ja **Index**: LFO linjoihin. Index vasemmalle = satunnainen, oikealle = sini.
- **Tila**:
  - **LIM**: puhdas, rajoitin pitää hännän kurissa
  - **DST**: leikkuri säröttää ja kasvattaa
  - **SHM**: oktaavi ylös takaisin silmukkaan.
- **Rakenne**:
  - **L**: rinnakkaiset kammat (kaiut)
  - **C**: kaikki linjat sekoittuvat (kaikumainen)
  - **R**: ketju kanavalta toiselle.
  - L/C/R-asentojen tarkkaa toimintaa ei ole julkisesti kuvattu, joten tämä on oma tulkinta.

## Sadekone

Rainmakerissa jokaista 16 hanaa säädetään erikseen (taso, panorointi, suodin, sävel). Sadekoneessa hanat säädetään **kaarilla**:
kuvio antaa paikat, ja kaaret liu'uttavat arvoja ensimmäisestä hanasta viimeiseen. Satunnaisuus heittää jokaista hanaa, ja sama
**Siemen** tuottaa aina saman sateen. DSP on kirjastossa (`kfx::Sadekone`, `kfx::Monikampa`, `kfx::rytmiKuvio`).

- **Aika** = koko sateen pituus (viimeisen hanan viive, enintään 10 s). Tahdistettuna Jako, jonka oletus on 1/1 eli koko sade kestää tahdin.
- **Hanat** 1–16 ja **Kuvio**: Tasainen, Kiihtyvä, Hidastuva, Swing, Fibonacci, 3-3-2, Satunnainen ja Pisarat.
- **Tasokaari** (hiljenevä tai voimistuva), **Leveys** (hanat vuorotellen vasemmalle ja oikealle).
- **Suodin** Ohi/LP/BP/HP jokaisella hanalla, **Taajuus**, **Reso** ja **Suodinkaari** (±3 oktaavia tummasta kirkkaaseen tai päinvastoin).
- **Sävel**, **Sävelkaari** (viimeinen hana saa koko kaaren: arpeggio) ja **Rae** (rakeisen sävelsiirron pituus).
- **Feedback** viimeisestä hanasta, **FB-sävy** (DJ-suodin) ja **FB-sävel** (jokainen kierros siirtyy: spiraali).
- **Kampa**: Ohi, Rinnakkain (kuiva tulo kamman läpi märän rinnalle) tai Sarjassa (kampa ennen viivettä). **Kampa Hz**, **Kampa-FB**,
  **Vaimennus**, **Kampahanat** 1–16, **Kampakuvio** (Tasainen, Fibonacci, Karplus = puhdas kieli), **Kampa-taso** ja **MIDI-sävel**
  (kamman sävel tulee soitetusta sävelestä).
- **Jäädytys** pitää sateen soimassa.

### Makro

Iso **MAKRO**-nuppi liu'uttaa tilasta **A** tilaan **B**. Se ohjaa vain niitä säätimiä, joissa A ja B eroavat. Ne on merkitty
◆-merkillä ja himmennetty, ja niiden arvoteksti näyttää soivan arvon. Muut säätimet toimivat normaalisti.

- Tehtaan tilat: **A = tihku** (3 hanaa, tasainen, tumma ja kesy) ja **B = myrsky** (16 hanaa, Pisarat-kuvio, satunnaisuus,
  korkea resonanssi ja feedback, kirkas suodinkaari, sävelkaari +7). Aika, sävel, rae, siemen ja kampa eivät ole mukana.
- Taajuudet ja ajat liukuvat logaritmisesti, hanojen määrä porrastuu yksi kerrallaan, ja valinnat (kuvio) vaihtuvat keskikohdassa.
- Omat tilat:
  1. **Hae A** tuo tilan A nuppeihin ja ottaa makron pois päältä, jotta kuulet nupit sellaisinaan.
  2. Muokkaa nuppeja ja paina **Tallenna A**. Tee samoin B:lle.
  3. Laita **Makro päällä** takaisin.
- **Tehdas A/B** palauttaa tihkun ja myrskyn. Tilat tallentuvat projektiin, ja Makro-nuppia voi automatisoida.

Esimerkkiäänet: kirjaston `samples/sk01`–`sk05` (`sk05` = makro tihkusta myrskyyn ja takaisin).

Kaikki algoritmit ovat omia toteutuksia julkisten kuvausten pohjalta, eivät emulaatioita tai koodikopioita.

## Asennus

GitHub Actions rakentaa jokaisesta pushista Windows-version (artefakti **Effects-Windows**, jossa ovat kaikki 40 VST3-kansiota). Kun `CMakeLists.txt`:n versio nousee, mainin build tekee myös julkaisun (`Effects-vX.Y.Z-Windows.zip`). Kopioi `.vst3`-kansiot hakemistoon `C:\Program Files\Common Files\VST3`.

## Rakentaminen

```sh
git clone --recursive https://github.com/s2000591/effects
cd effects
cmake -B build && cmake --build build --config Release
```

Algoritmikerroksen testi (ei JUCEa: jokainen algoritmi oletuksilla ja satunnaisilla parametreilla, vaihto kesken soiton, suoritinkuorma):

```sh
g++ -std=c++17 -O2 -Ilib/kirjasto/include tests/AlgoTest.cpp -o algo_test && ./algo_test
```

Mitattu suoritinkuorma (48 kHz, oletusarvot, sis. moottorin): suurin osa 0,5–2 %, Huone 3 %, Parvikaiku 8,5 %, Sadekone 1 % (16 hanaa sävelsiirrolla ja kammalla ~10 %).

## Uuden kaiku- tai viivealgoritmin lisääminen

1. Tee luokka kirjastoon (`Reverbs.h` tai `Delays.h`).
2. Lisää `AlgoDef` listan **loppuun** tiedostossa `Source/Kaiku/KaikuAlgos.h` tai `Source/Viive/ViiveAlgos.h`. Kuvaa parametrit `PSpec`-listana, ja kirjoita kaksi lambdaa: `prepare` ja `apply`.
3. Käyttöliittymä ja parametrit syntyvät listasta automaattisesti. Parametrien id:t (`<algoritmi>_<parametri>`) ovat pysyviä, joten vanhat projektit aukeavat ennallaan.

## Muutokset

### 0.4.0 (4.12.2026)

- Kaikuun seitsemän uutta algoritmia (pedaalikaiut): Turpoama, Kukinta, Kuorokaiku, Epälineaarinen, Katedraali, Tumma tähti ja Murska, kaikilla makron B-tila. Esimerkkiäänet kirjaston `samples/pk01`–`pk09`.

### 0.3.0 (4.12.2026)

- Makro myös Kaikuun ja Viiveeseen: jokaiselle 25 algoritmille tehtaan B-tila ("villi"), makro oletuksena pois. `tools/MacroDemo.cpp` renderöi makrodemon mistä tahansa algoritmista.

### 0.2.1 (4.12.2026)

- Sadekoneen **makro**: A/B-tilojen morffaus, tehdastilat tihku ja myrsky (`PluginInfo::macro`, `AlgoDef::macroA/B`).

### 0.2.0 (4.12.2026)

- Uusi plugin **Sadekone** (Rainmaker-henkinen). Yhden algoritmin pluginissa algoritmivalitsin on piilossa, ja pluginille voi antaa oman oletusjaon (`PluginInfo::divDefault`).

### 0.1.0 (1.12.2026)

- Ensimmäinen versio: Kaiku (13 algoritmia) ja Viive (12 algoritmia). Uudet algoritmit tähän versioon: Sali, Levy, Huone, Jousi, Musta aukko, Perusviive, Diffuusioviive, Aikakone ja Ilmakehä.

## Laadunvarmistus

Jokainen Windows-koonti ajaa pluginval 1.0.4:n tasolla 5 ja AudioProben jokaiselle paketointilistan VST3:lle. Viiden ryhmän QA-artefakteissa ovat results.csv, results.json ja pluginikohtaiset lokit, myös osittaisen virheen yhteydessä. Validaattorin tai mittausajon epäonnistuminen estää jakelupaketin ja julkaisun. Mittausten huomautukset vaativat tulkintaa efektin tehtävän mukaan. DSP-reports sisältää erillisten C++-testien tulosteet.

[Ohjeet, testisignaalit ja rajat](lib/kirjasto/tools/qa/README.md)

Testaus ajaa myös pluginvalin tasolla 10. Tämän lisäajon löydökset näkyvät raportissa erillään tasosta 5.

Pelkkä mittausskriptien päivitys voidaan testata uudelleen saman kehityshaaran aiemmilla Windows-binääreillä aloittamalla commit-viesti sanoilla `QA-uusinta 123456`, missä numero on alkuperäisen Build-ajon tunnus. Alkuperäisen ajon viiden Group-paketin ja AudioProben on oltava vielä saatavilla. Työ varmistaa saman haaran, lähteet ja kirjaston käännöksessä käytetyt tiedostot. Uusinta ei tee jakelupakettia. Tavallinen push, käsikäynnistys ja mainin koonti kääntävät kaiken uudelleen.

Ohitustestissä vertailukohta on sisäänmeno siirrettynä isännälle ilmoitetun viiveen verran. Katto, Spektriprässi, Särö, Suodin, Väri ja Muotoilija pitävät käsittelyn käynnissä myös isännän ohituksen aikana, jotta viivelinja ei katkea. Ohitus ei näissä vapauta koko laskentakuormaa. Tarkista raportista sekä bypass_samples että bypass_err_dbfs.

SpectrumTest tarkistaa lisäksi Spektriprässin ohituksen kesken soiton ja vaatii 1 kHz:n sinin tasoeron jäävän alle 1 dB:n näytetaajuuksilla 44,1–192 kHz. Muiden taajuuksien erot voivat olla suurempia.

