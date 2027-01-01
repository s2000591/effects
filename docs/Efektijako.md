# Efektien käyttö ja ylläpito · 0.10.1

[Teemat ja yhteisen editorin ylläpito](Editorit.md)
## Mistä aloitan?

| Tarve | VST3-kansion nimi | Koodi | Mitä kannattaa kokeilla |
|---|---|---|---|
| Häiritsevä sointi | Riivinrauta | Rii1 | Pysäytä kartta ja kuuntele erotus. |
| Äänekkyys | Mastermittari | Mtr1 | Nollaa ennen koko kappaleen mittausta. |
| Päällekkäisyys | Peitto | Pei1 | Tuo toinen raita sivuketjuun. |
| Dynaaminen väistö | Vaisto | Vst9 | Ohjaa bassoa bassorummulla. |
| Huippujen muotoilu | Leikkuri | Lek1 | Kuuntele erotus. |
| A/B | Vertailu | Ver1 | Syötä referenssi sivuketjuun. |
| Jälkikaiku | Kaiku | Kai1 | Kaikki 20 kaikua yhdessä. Spektrikaiussa kolme leveyskaistaa, Parvikaiussa oma 12 pisteen käyrä, Kuorokaiussa jäädytys ja Viritetyssä viritys. |
| Toistot | Viive | Vii1 | 12 viivettä. Ilmakehä löytyy myös Kaiusta. |
| Monihanaviive | Sadekone | Sad1 | 16 hanan sävelkorkeudet ja rytmit, kampa, palaute ja makro. |
| Soivat materiaalit | Takaisku | Tks1 | Viisi alkuperäistä palautemallia sekä Moodiresonaattori, Kielipari, Sointukielet ja Pakkovire. |
| Neljä raepäätä | Hiukkanen | Hiu1 | Tallenna ensin ääntä. Kokeile jäädytystä ja MIDI-sointua. |
| Koko kaistan kompressio | Punnus | Pun8 | Mallit ja käyrä tai Pika, joka yhdistää kynnyksen ja suhteen. |
| Monikaistakompressio | Puristin | Pur7 | Käsittele eri taajuusalueita omilla asetuksilla. |
| Spektridynamiikka | Spektriprassi | Spx8 | Tasoita yksittäisten taajuuksien korostumia. |
| Rumpujen muoto | Isku | Isk9 | Erottele aluke ja häntä. |
| Kickin ja basson yhteissoitto | Vaihemittari | Vhm9 | [Ajoitus, polariteetti, vaihekierto ja erotus](Vaihemittari.md). |
| Stereon tarkistus | Vaakataso | Vaa8 | Basson monotus, leveys ja korrelaatio. |
| Huippujen hallinta | Katto | Kto8 | 3 ms ennakko, näytehuiput tai True peak 4x ja 8x. |
| Studion väri | Vari | Var9 | Väri sisältää nauhan, putken, muuntajan ja konsolin sekä erillisen Exciter-tilan. |
| Pedaalit | Saro | Sar9 | Särön 11 mallia. Fokus ja Kaista rajaavat säröön menevää taajuusaluetta. |
| Aaltomuoto | Muotoilija | Muo9 | Käyrän muokkaus ja aaltojen taitto. |
| Jatkuva liike | Keinu | Kei9 | Juno-chorus, Ensemble, Phaser, Flanger, Demux Phaser ja taajuussiirto. |
| Rytmi | Liike | Lii9 | Trancegate, Pumppu, Raerytmi ja Ohjaus. |
| Sijainti | Avaruus | Ava9 | Binauraali ja Kiertorata. Kuulokkeilla erot kuulee parhaiten. |
| Sävyn liike | Suodin | Suo9 | Suodinpankki ja Z-plane, Autowah, Lo-fi-suodin ja Kaaosmodulaattori. |
| Suodintilojen morfaus | Tulivuori | Tul9 | Viisi valmista pankkia ja oma kahdeksan tilan pankki. |
| Äänimuisti | Silmukka | Sil9 | Hajoava silmukka, Raepilvi ja Venytys. |
| Äänten yhdistäminen | Kudos | Kud9 | Kanavavokooderi, Spektrimorph, Kohtaaminen, Kuiskaaja, Varjo ja Elämä. |
| Signaalin rikkominen | Hairio | Hai9 | Häiriö sisältää Siirtolinjan, Vastaanottimen, PLL:n, Modeemin, Logiikan, Pakkauksen ja bittimurskauksen. |

## Ensimmäinen kokeilu

- **Tulivuori**. Valitse Oma ja aloita kahdesta tilasta. Aseta ensimmäisen tilan kolme taajuutta alas ja toisen ylemmäs. Sivunvaihto valitsee muokattavan tilan. Automatisoi Morfaus kuullaksesi siirtymän. Askellus lukitsee lähimpään tilaan. Tiloja määrää käytetyn pankin pituuden.
- **Liike**. Valitse Ohjaus ja lähteeksi Askeleet. Valitse pituus 1–32, piirrä tasot ja säädä Liukua. Tahdistus ja Jako määräävät askelpituuden. Trancegatella on omat 16 askelta. Raerytmi pilkkoo tulosignaalia, Pumppu muuttaa vain tasoa.
- **Kudos**. Kytke puhe pääsisäänmenoon ja leveä syntikkasointu sivuketjuun. Valitse Kanavavokooderissa Sivuketju. Ilman toista raitaa kokeile sisäistä sahaa ja MIDIä. Kohtaaminen vaatii toisen äänitulon ja päästää muuten suoran äänen läpi.
- **Silmukka**. Anna Hajoavan silmukan äänittää ensin yksi kierros. Raepilvessä Sointu käyttää kuutta alinta MIDI-nuottia. Hiukkasessa on oma pidempi puskuri ja itsenäisesti soitettavat päät.
- **Punnus**. Pika kytkee kirjaston Kompressorin. Määrä, Nopeus ja Luonne ovat omia parametreja. Mix, Ulos ja Auto Gain ovat yhteisiä. Kun palaat laajaan näkymään, vanha malli ja sen säädöt ovat tallella.
- **Takaisku**. Syötä lyhyt isku. Kokeile samasta iskusta puuta ja lasia Moodiresonaattorilla tai viritä ääni MIDI-melodiaan Pakkovireellä. Muunnoksen sijoittelu palautesilmukkaan kuuluu viiteen alkuperäiseen malliin.

Uusissa 12 insertissä Mix on lineaarinen. Yleiset leikkaukset ja leveys koskevat käsiteltyä signaalia. Tahdistus ja jäädytys ovat käytettävissä niitä tukevissa malleissa. Vaihto häivyttää käsitellyn äänen hetkeksi kuivaan. Iskussa ja Tulivuoressa ei tarvita algoritmivalikkoa.

Ensimmäinen A/B-painallus kopioi nykyiset säädöt toiseen vertailutilaan. Muokkaa ja vaihda takaisin. Vertailumuisti on editorin avaamisen ajan käytössä. Avaa ja Tallenna käsittelevät yhden pluginin XML-asetuksia. Tiedostoon ja DAW-projektiin tallentuvat parametrit, äänipuskurit jäävät ulkopuolelle. A/B-vaihto ja asetusten lataus tyhjentävät kumoamishistorian. Oletukset palauttaa vain valitun algoritmin.

## Auto Gain

Valitse edustava kohta raidasta, kytke Auto Gain ja anna mittauksen tasaantua muutama sekunti. Vertaa ohitukseen samalla kuunteluvoimakkuudella. Mittarin dB-luku kertoo automaattisen korjauksen. Ulos jää omaan käyttöösi. Jätä huipuille tilaa, sillä RMS-tasaus voi nostaa hetkellisiä huippuja. LUFS-mittaus ja huippujen rajoitus ovat erillisiä tehtäviä.

| Plugin | Mitä Auto Gain tekee | Oletus |
|---|---|---|
| Isku | Vertaa transienttimuotoilun tulosta kuivaan ääneen ennen Taso- ja Mix-säätöjä. Hidas korjaus jättää alukkeen ja hännän erot kuultaviksi. | Pois |
| Spektriprässi | Vertaa spektrikäsittelyä 2048 näytteellä viivästettyyn kuivaan ääneen. Mix 0 % antaa viivekorjatun kuivan signaalin. | Pois |
| Vaakataso | Tasaa leveyden ja basson monottamisen vaikutusta stereossa. Mono- ja Sivut-kuuntelussa korjaus väistyy ja painike harmaantuu. | Pois |
| Punnus | Laajan tilan korjaus on 0…+9 dB. Pika mittaa käsiteltyä ääntä ja ohittaa kompressorin sisäisen kiinteän noston. Erotuskuuntelu ohittaa korjauksen. | Päällä |
| Puristin | Neljän kaistan yhteinen korjaus on enintään ±6 dB. | Päällä |
| Katto | Rajoittimen jälkeen ei tule automaattista vahvistusta. | Ei valintaa |

Isku, Spektriprässi, Vaakataso ja Punnuksen Pika käyttävät samaa stereoilmaisinta (Source/Common/AutoGain.h). Se vertaa sisään- ja ulostulon keskineliöitä 10 ms jaksoissa. Molemmat kanavat saavat saman korjauksen. Mittauksen aikavakio on 800 ms ja korjauksen 500 ms. Raja on −12…+9 dB. Jos tulo on alle −65 dBFS tai käsitelty ääni alle −90 dBFS, oppiminen pysähtyy. Yli 250 ms tauolla korjaus palautuu kohti nollaa. Asetuksiin tallentuu kytkimen asento. Mittaus alkaa uudessa instanssissa alusta.

### Testaus

AutoGainTest tarkistaa 44,1, 48 ja 96 kHz:n taajuuksilla korjausrajat, hiljaisuuden, kytkimen, stereolinkityksen, kuivasekoituksen, manuaalisen ulostulotason ja kuuntelutilat. Iskun kokeessa käytetään puolen sekunnin välein toistuvaa vaimenevaa iskua. Spektriprässin testi tarkistaa viiveen sekä tilanteen, jossa suodatus ylittää sallitun korjauksen. MixTest ja PuristinTest kattavat lisäksi rajoittimen ja kompressorimallit.

Windows-koonti lataa Mix-ryhmän seitsemän valmista VST3-pakettia JUCE-isäntään (MixHostTest), käsittelee stereoääntä normaalisti ja ohituksella sekä tarkistaa Auto Gain -kytkinten tallentumisen ja palautumisen.

## Mihin uusi algoritmi kuuluu?

1. Ylläpidä DSP-luokkaa ja sen JUCE-riippumatonta testiä kirjasto-repossa. Päivitä alirepon kiinnitys tarkoituksella ja tarkista uudet riippuvuudet puhtaassa kloonissa.
2. Syntikkaan upotettava Efektiketju ja EfektiPaneeli kuuluvat kirjastoon. Neljä vaihtuvaa säädintä on tämän paneelin sopimus. Pidä tunnukset ja järjestys pysyvinä ja lisää uudet vaihtoehdot loppuun.
3. Tee itsenäinen VST3 effects-repoon. Aloita käyttötarkoituksesta ja käytä suoraan luokan parametreja. Uudet insertit löytyvät Source/Studio/Collection.cpp:stä. Source/Fx sisältää niiden moottorin, editorin ja viivekompensaation. Source/Studio/Modulation.h ja Transforms.h määrittelevät itsenäisesti kutsuttavat algoritmit. Kokoa jokainen tuote omista algoritmeistaan Collection.cpp:ssä.
4. Source/Common kuuluu Kaiulle, Viiveelle, Sadekoneelle ja Takaiskulle. Common ja Fx määrittelevät eri versiot samoista fxp-tyypeistä. Pidä ne erillisissä linkityskohteissa.
5. Lisää uusi tuote CMake-kohteeksi ja yhteen package_group-ryhmään. Päivitä määrä CMake- ja Windows-tarkistuksiin, koodi yllä olevaan taulukkoon ja testit. Säilytä parametrien tunnukset ja automaation asteikot. Tee rikkovalle muutokselle uusi plugin-koodi.
6. Newstuffiin kuuluvat instrumentit. Sisäiset soittimen efektit ovat sallittuja. Pidä itsenäiset efektit, niiden editorit ja jakelupaketit effects-repossa.

## Tarkistus ennen julkaisua

~~~sh
git submodule update --init --recursive
cmake -S . -B dsp -DFX_DSP_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build dsp --config Release
ctest --test-dir dsp -C Release --output-on-failure
~~~

Kokeile lisäksi DAW:ssa mono- ja stereotuloa, sivuketjua, MIDIä, taukoa ja uudelleenkäynnistystä, automaatiota, projektin avaamista, XML-tallennusta sekä viivekompensointia. Varmista, että Effects-Windows sisältää 29 VST3-kansiota ja Newstuff-Windows vain soittimia. Kehityshaaran koonti ei tee julkaisua.
