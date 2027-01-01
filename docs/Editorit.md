# Effects 0.10.1 · teemat ja editorit

## Kokeile ensin

Avaa Kaiku. Valitse yläpalkista **Original**, jos haluat efektin oman värityksen. Kokeile sitten jotain kuudesta vakioteemasta. Algoritmi, säätimet ja A/B-morffaus pysyvät paikoillaan. Valitse suurennus 75–200 %. Jos ikkuna ei mahdu näytölle, kuori pienentää sitä.

Valinta säilyy käyttäjäkohtaisesti kyseiselle tuotteelle. **Set default** asettaa nykyisen teeman ja koon yhteiseksi oletukseksi sitä tukeville plugineille. Valitse toisessa pluginissa **Default** palataksesi yhteiseen asetukseen. Avaa jo näkyvä toinen editori uudelleen, jotta se lukee uuden oletuksen. Ulkoasu on erillään äänipresetistä.

| Tuotteet | Säilyvät erikoistoiminnot | Toteutus |
|---|---|---|
| Kaiku, Viive, Sadekone, Takaisku | A/B-tilojen tallennus ja haku, morffaus ja vaikutuksen merkinnät | Source/Common/FxEditor.cpp, MacroPanel |
| Isku, Väri, Särö, Muotoilija, Keinu, Liike, Avaruus, Suodin, Tulivuori, Silmukka, Kudos, Häiriö | A/B-vertailu, kumous, tiedostopresetit, tuotekohtaiset näytöt ja sivut | Source/Fx/FxEditor.cpp, InsertPanel |
| Hiukkanen, Punnus, Puristin, Spektriprassi, Vaakataso, Katto, Riivinrauta, Mastermittari, Peitto, Väistö, Leikkuri, Vertailu, Vaihemittari | Nykyiset erilliset editorit ennallaan | Tarkista kunkin oma kohde CMakeLists.txt:stä |

Kokoelmassa on 29 tuotetta. Näistä 16 käyttää yhteistä teemakuorta ja 13 omaa editoria. Sadekoneen 16 hanan kartalla on oma asettelu ja tumma pohja. Kaiku, Viive ja Takaisku tarjoavat makron lisäksi kumouksen, vertailun ja tiedostopresetit. Muissa teemakuoren tuotteissa Inspector näyttää valitun algoritmin mittarit. Teeman vaihto ei käynnistä mittausta uudelleen.

## Mihin muutos kuuluu?

- Kaikkia tuotteita koskevat teema-asetukset ja skaalaus kuuluvat kirjasto-repoon. Lue [PluginUI.md](https://github.com/s2000591/kirjasto/blob/main/docs/PluginUI.md). Päivitä alirepon lukitus erillisellä harkitulla muutoksella.
- Molempien perheiden piirto, säädintyypit, parametrikytkennät ja mitoitus kuuluvat Source/UI/FxPanel.cpp:hen. Pidä neededAlgoHeight ja resized yhdenmukaisina. Käytä look-värejä, jotta teksti säilyy luettavana myös vaalealla pohjalla.
- Vain toisen perheen ominaisuus kuuluu yllä mainittuun aliluokkaan. Luo omat komponentit ennen finishPanel-kutsua. layoutExtras varaa niille tilan ja refreshExtras päivittää tiedot. Pidä päivitys kevyenä. Vaihda algoritmin säätimet buildAlgo-kutsulla vain algoritmin tai sivun vaihtuessa.
- Esimerkiksi Tulivuoren sivuvalinta kuuluu InsertPaneliin. Jos muutat sivujakoa, päivitä myös included ja tools/Snapshot.cpp. Pelkkä teemanvaihto kutsuu applySkin-metodia. Silloin saman paneelin, sivun ja automaatiosidontojen on säilyttävä.
- Lisää uusi kohde fx_plugin- tai insert_fx-funktiolla. CMake antaa fx_panelille täsmälleen yhden perheen. Common ja Fx määrittelevät eri tyyppejä samoilla fxp-nimillä. Älä linkitä molempia samaan binääriin. Lisää tuote myös kuvakokeen luetteloon ja tarkista koontiryhmä ja paketin lukumäärä.
- Pidä VST3-koodi, parametrien tunnisteet, järjestys, vaihteluvälit ja tilan serialisointi ennallaan UI-muutoksessa. Tuotteen nimi pienin kirjaimin muodostaa nykyisen effects.-alkuisen asetusavaimen. Jos nimeät tuotteen uudelleen, säilytä vanha avain tai siirrä asetukset.

## Toistettava tarkistus Windowsissa

Aja repon juuressa PowerShellissa Visual Studion C++-työkaluilla ja CMake 3.22:lla tai uudemmalla.

```powershell
git submodule update --init --recursive
cmake -S . -B build-ui -A x64 -DFX_BUILD_SNAPSHOT=ON
cmake --build build-ui --config Release --target Snapshot InsertSnapshot --parallel
.\build-ui\Snapshot_artefacts\Release\Snapshot.exe kuvat-common
.\build-ui\InsertSnapshot_artefacts\Release\InsertSnapshot.exe kuvat-fx
```

Molempien ohjelmien poistumiskoodin pitää olla 0. Virhettä edeltävä rivi kertoo tuotteen ja nollasta alkavan algoritmin numeron. Tarkista rajavirheessä ensin layoutExtras ja rivien korkeus. Ohjelmat käyttävät tilapäisiä asetuksia. Ne vertaavat parametriarvoja, paneelin identiteettiä ja näkyvien säädinten rajoja, vaihtavat teemaa sekä kokeilevat 75 ja 100 prosentin kokoa. Tulivuoren kaikki kahdeksan sivua käydään läpi. Jokaisesta algoritmista tallennetaan Original ja ensimmäisestä myös kuusi teemaa. CI:n kuvat löytyvät nimillä Views-Snapshot ja Views-InsertSnapshot.

## Käsikoe ennen julkaisua

1. Avaa kopio vanhasta projektista. Tarkista automaation kohdistuminen ja äänitaso samalla materiaalilla ennen ja jälkeen. Kokeile myös kahta samanaikaisesti avointa instanssia.
2. Tallenna Kaikuun erilaiset A ja B, liikuta makroa ja vaihda teemaa toiston aikana. Tarkista merkinnät, tahdistus ja haku.
3. Vaihda Tulivuoren sivulle 8, muuta arvoa, vaihda teema ja kumoa. Tarkista A/B ja presetin tallennus sekä avaus. Seuraa Iskun korjausta äänen soidessa.
4. Tarkista tekstit, ponnahdusvalikot, hiiren osumat ja sulkeminen eri näyttöskaaloilla. Kuvakoe ei tunnista kaikkia päällekkäisyyksiä eikä testaa isännän ikkunaa.
5. Kirjaa isäntä, versio, skaalaus ja havainnot. Testaa tarvittaessa rinnakkaisessa työhakemistossa lähtöversio 302c283 ja sen oma alirepolukitus. Uusi päähaaran versionumero käynnistää automaattisen esijulkaisun onnistuneen paketoinnin jälkeen.

## Testihistoria

[Ensimmäisessä ajossa](https://github.com/s2000591/effects/actions/runs/52996003085) DSP-testit ja 12 insertin kuvakoe läpäistiin. Common-koe pysähtyi Sadekoneen parametrivertailuun. Sen ainoaa algoritmia ei pidä normalisoida nollalevyisellä valintavälillä. Ensimmäinen korjaus luki raaka-arvon. Yhdistetyssä versiossa yhden algoritmin tuotteilla ei ole algo-valitsinta. Koe tarkistaa tämän sekä algoritmin indeksin. Muiden parametrien vertailu pysyy täsmällisenä. Avaruuden kulmanäytön korjaukselle on lisäksi tarkistukset nollan molemmin puolin sekä positiivisille ja negatiivisille asteille.

[Uusinta-ajo b7d32dd](https://github.com/s2000591/effects/actions/runs/52996982715) läpäisi kaikki kahdeksan työtä. Linuxissa 7/7 DSP-testiä onnistui. Windowsissa molemmat kuvakokeet, neljän ryhmän käännökset, Hiukkasen renderöinti, MixHostTest ja 22 VST3-efektin paketointi onnistuivat. Kirjasto on lukittu versioon 1dc0df3.

Kuvia syntyi 187, joista 91 on algoritmien omia näkymiä ja 96 vakioteemojen esimerkkejä. Otoksesta tarkistettiin muun muassa Sadekoneen makromerkinnät, Tulivuoren sivuvalinta ja Avaruuden 0°-näyttö. Varsinaista DAW-käsikoetta ei tehty.

## Yhdistetty kokoelma

[29 efektin yhdistämiskokeessa](https://github.com/s2000591/effects/actions/runs/52999210471) läpäistiin 15 DSP-testiä ja molemmat editorikokeet. Kuvien tarkastuksessa Sadekoneen vaalean teeman tekstit erottuivat huonosti tummasta taustasta. Korjauksessa ohjainryhmät seuraavat valittua teemaa ja hanakartta säilyttää oman tumman taustansa. Tarkista myös makron ohjetekstin ääkköset ja signaalitien nuolet.

[Päähaaran Build-ajoista](https://github.com/s2000591/effects/actions/workflows/build.yml?query=branch%3Amain) löytyvät uusimmat kuvapaketit ja viiden ryhmän QA-raportit. Tarkista ajon commit ja paketin sisältö, sillä ensimmäinen 0.10.0-koonti sisälsi 22 efektiä.
