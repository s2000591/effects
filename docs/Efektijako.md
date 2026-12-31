# Efektien käyttö ja ylläpito · 0.9.0

## Mistä aloitan?

| Tarve | VST3-kansion nimi | Koodi | Mitä kannattaa kokeilla |
|---|---|---|---|
| Jälkikaiku | Kaiku | Kai1 | Kaikki 20 kaikua yhdessä. Spektrikaiussa kolme leveyskaistaa, Parvikaiussa oma 12 pisteen käyrä, Kuorokaiussa jäädytys ja Viritetyssä viritys. |
| Toistot | Viive | Vii1 | 12 viivettä. Ilmakehä löytyy myös Kaiusta, jotta kummankin vanhat projektit toimivat. |
| Monihanaviive | Sadekone | Sad1 | 16 hanan sävelkorkeudet ja rytmit, kampa, palaute ja makro. |
| Soivat materiaalit | Takaisku | Tks1 | Viisi alkuperäistä palautemallia sekä Moodiresonaattori, Kielipari, Sointukielet ja Pakkovire. |
| Neljä raepäätä | Hiukkanen | Hiu1 | Tallenna ensin ääntä. Kokeile jäädytystä ja MIDI-sointua. |
| Koko kaistan kompressio | Punnus | Pun8 | Mallit ja käyrä tai Pika, joka yhdistää kynnyksen ja suhteen. |
| Monikaistakompressio | Puristin | Pur7 | Käsittele eri taajuusalueita omilla asetuksilla. |
| Spektridynamiikka | Spektriprassi | Spx8 | Tasoita yksittäisten taajuuksien korostumia. |
| Rumpujen muoto | Isku | Isk9 | Erottele aluke ja häntä. |
| Stereon tarkistus | Vaakataso | Vaa8 | Basson monotus, leveys ja korrelaatio. |
| Huippujen hallinta | Katto | Kto8 | Ennakollinen näytehuippujen rajoitin. |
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

## Vanhojen projektien siirto

Säilytä vanhat binäärit ja tee koersiirto projektin kopiolla. Valitse uusi efekti toiselle raidalle, sovi tasot, siirrä säädöt ja piirrä automaatio uudelleen. Uudet tunnisteet estävät vanhan automaation ohjautumisen vieraisiin parametreihin. Sama nimi voi tarkoittaa kahta eri VST3-tunnistetta. Älä pura Vari-, Keinu- tai Liike-kansioita vanhojen päälle.

| Lähde | Vanha sisältö | Kohde |
|---|---|---|
| newstuff Liike Lii1 | Flanger | Keinu |
| Lii1 | Trancegate, Pumppu | Liike Lii9 |
| Lii1 | Kompressori, Transientti, Kaaosmodulaattori | Punnuksen Pika, Isku, Suodin |
| newstuff Outo Out1 | Pakkaus, Modeemi, Logiikka | Häiriö |
| Out1 | Hajoava silmukka | Silmukka |
| Out1 | Elämä, Varjo, Kuiskaaja, Spektrimorph | Kudos |
| Out1 | Kiertorata, Binauraali | Avaruus |
| Out1 | Pakkovire, Muotoilija, Lo-fi-suodin | Takaisku, Muotoilija, Suodin |
| effects Väri Var1 | Studiomallit, pedaalit, taittaja ja muotoilija, murska | Väri, Särö, Muotoilija, Häiriö |
| effects Keinu Kei1 | Modulaatiot ja siirto, autowah, portti, kiertorata, moodit | Keinu, Suodin, Liike, Avaruus, Takaisku |
| effects Oudot Oud1 | Raepilvi ja -sirpale, venytys, hajoava | Silmukka. Lyhyt ja terävä Raepilvi kattaa sirpalekäytön. |
| Oud1 | Raerytmi, sointukielet, tulivuori | Liike, Takaisku, Tulivuori |
| Oud1 | Kuiskaaja, Varjo, Elämä, Modeemi | Kolme ensimmäistä Kudokseen, Modeemi Häiriöön |

Viisi aiempaa pluginia saa erilliseen käännöshakemistoon. Niiden valmistajakoodi on S2k5 ja tunnisteet yllä. Säilytä myös alkuperäiset versiot, sillä kirjaston versio voi muuttaa sointia. Takaiskun laajentunut valintalista voi vaikuttaa normalisoituun automaatioon. Tarkista erityisesti automaatiot ja tallennetut makrot.

~~~sh
cmake -S . -B legacy -DFX_LEGACY_ONLY=ON
cmake --build legacy --config Release
~~~

## Mihin uusi algoritmi kuuluu?

1. Ylläpidä DSP-luokkaa ja sen JUCE-riippumatonta testiä kirjasto-repossa. Päivitä alirepon kiinnitys tarkoituksella ja tarkista uudet riippuvuudet puhtaassa kloonissa.
2. Syntikkaan upotettava Efektiketju ja EfektiPaneeli kuuluvat kirjastoon. Neljä vaihtuvaa säädintä on tämän paneelin sopimus. Pidä tunnukset ja järjestys pysyvinä ja lisää uudet vaihtoehdot loppuun.
3. Tee itsenäinen VST3 effects-repoon. Aloita käyttötarkoituksesta ja käytä suoraan luokan parametreja. Uudet insertit löytyvät Source/Studio/Collection.cpp:stä. Source/Fx sisältää niiden moottorin, editorin ja viivekompensaation. Source/Liike ja Source/Outo säilyttävät vanhat määrittelyt, joita käytetään tunnuksen perusteella myös uusissa tuotteissa.
4. Source/Common kuuluu Kaiulle, Viiveelle, Sadekoneelle ja Takaiskulle. Common ja Fx määrittelevät eri versiot samoista fxp-tyypeistä. Pidä ne erillisissä linkityskohteissa. Common/BankAlgos.h sekä vanhat Vari-, Keinu- ja Oudot-kansiot palvelevat vain yhteensopivuutta ja testejä.
5. Lisää uusi tuote CMake-kohteeksi ja yhteen package_group-ryhmään. Päivitä määrä CMake- ja Windows-tarkistuksiin, koodi yllä olevaan taulukkoon ja testit. Säilytä parametrien tunnukset ja automaation asteikot. Tee rikkovalle muutokselle uusi plugin-koodi.
6. Newstuffiin kuuluvat instrumentit. Sisäiset soittimen efektit ovat sallittuja. Pidä itsenäiset efektit, niiden editorit ja jakelupaketit effects-repossa.

## Tarkistus ennen julkaisua

~~~sh
git submodule update --init --recursive
cmake -S . -B dsp -DFX_DSP_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build dsp --config Release
ctest --test-dir dsp -C Release --output-on-failure
~~~

Kokeile lisäksi DAW:ssa mono- ja stereotuloa, sivuketjua, MIDIä, taukoa ja uudelleenkäynnistystä, automaatiota, projektin avaamista, XML-tallennusta sekä viivekompensointia. Varmista, että Effects-Windows sisältää 22 VST3-kansiota ja Newstuff-Windows vain soittimia. Kehityshaaran koonti ei tee julkaisua.
