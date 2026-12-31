# Vaihemittari

## Ensimmäinen kokeilu

1. Lisää efekti bassoraidalle ja reititä kick myös sen Kick-sivuketjuun. Pää- ja sivutulo saavat olla mono- tai stereopareja. Pidä projektin viivekompensointi päällä. Mittari ilmoittaa isännälle 12 ms ylöspäin pyöristettynä näytteiksi. Myös A ja ohitus kulkevat tuon viiveen kautta.
2. Anna soida useampi tahti. Kartan ylärivi näyttää alkuperäisen basson (A) ja seuraava rivi nykyisen kokeilun (B) suhteessa samaan kickiin. B lasketaan takautuvasti myös A:ta kuunnellessa. Vaihda näkymän pituudeksi 2, 4, 8 tai 16 tahtia. Pysäytä jäädyttää kuvan ja sallii säätämisen. Jatka aloittaa uuden historian, jos väliin jäi ääntä.
3. Napsauta kartalta sinistä iskumerkkiä. Lähikuvassa sininen on kick, keltainen basso B ja turkoosi niiden summa. Vertaa eri bassosäveliä. Kokeile ensin pientä Aika-siirtoa, sitten polariteettia ja lopuksi vaihekiertoa. Negatiivinen aika aikaistaa bassoa. Ajan kaksoisnapsautus palauttaa ajan nollaan. Nollaa B poistaa myös kierron ja polariteetin käännön.
4. Normaalisti ulos tulee vain valittu basso. Kuuntele A:ta ja B:tä muun miksauksen kanssa. Jos käytät **Kuuntele kick + basso** -tilaa, sulje kickin suora reitti masteriin säilyttäen sivuketjusyöttö. Muuten kick soi kahdesti. Summan tasoa lasketaan 6 dB. Tasaa summan RMS vertaa A- ja B-summan energiaa noin 450 ms aikavakiolla ja rajoittaa B:n tasokorjauksen noin ±6 dB:iin. Anna sen asettua. Tämä ei ole äänekkyysmittari tai limitteri.
5. **Erotus B − A** ohittaa kuunteluvalinnan ja toistaa vain basson muutoksen puolitetulla amplitudilla. Kick ja RMS-korjaus jätetään pois. Kun B vastaa A:ta, tulos on hiljainen. Pelkkä polariteetin kääntö antaa alkuperäisen basson käännettynä. Suuri erotus ei yksin kerro parannuksesta. Palaa A/B-kuunteluun ennen päätöstä.

A/B-valinta ja basson säädöt tallentuvat projektiin. Summa ja erotus ovat tilapäisiä ja sammuvat editorin sulkeutuessa. Poista ne ennen vientiä. Palauta myös kickin normaali reititys.

## Mitä värit kertovat?

Mittaus käyttää monoksi summattua matalaa päätä. Turkoosi merkitsee rakentavaa ja punainen kumoavaa yhteisvaikutusta, harmaa liian vähäistä yhteistä energiaa. Solun tunnusluku on 2 Σ(k·b) / Σ(k²+b²). Arvo +1 tarkoittaa identtisiä signaaleja, −1 vastakkaisia ja 0 sitä, ettei summaenergia juuri eroa erillisten energioiden summasta. Suuri tasoero pienentää lukua. Tavoitteena ei tarvitse olla kauttaaltaan turkoosi kartta.

Kartassa on 32 aikaväliä tahtia kohti. B:n kuusi päällekkäistä kaistaa on keskitetty taajuuksille 32, 45, 60, 80, 110 ja 160 Hz. Iskuluvut käyttävät ensimmäistä 100 ms. Lähikuva näyttää 20 ms ennen iskua ja 140 ms sen jälkeen. Historia käyttää noin 2 kHz:n analyysivirtaa, joten se on arvio. Ääni käsitellään täydellä näytetaajuudella stereona. Ensimmäisen asteen allpass tuottaa −90° valitulla taajuudella. Muiden taajuuksien kierto on eri suuruinen.

Isäntä antaa tempon, tahtilajin ja sijainnin, jos ne ovat käytettävissä. Oletus on 120 BPM ja 4/4. Loopin kierrokset jatkuvat peräkkäin. Paikasta toiseen hypättäessä Tyhjennä aloittaa puhtaan tarkastelun. Historia kerätään editorin ollessa auki ja sen yläraja on 240 000 analyysinäytettä.

## Kokeile B:ssä

Ehdotus vertailee molempia polariteetteja ja ±12 millisekunnin siirtoja noin puolen millisekunnin välein. Se suosii yhtenäistä tulosta ja pientä siirtoa. Tarvitaan kolme kokonaista iskua, joissa molemmat signaalit kuuluvat. Luvut ovat alkuperäisen ja ehdotetun yhteisvaikutuksen keskiarvoja. Kokeile B:ssä kopioi ehdotuksen B:hen, kytkee vaihekierron pois ja valitsee B:n. Tunnistus voi erehtyä etenkin valmiista rumpumiksauksesta. Käytä erillistä kickiä. Vaihteleva tulos voi olla syy säilyttää alkuperäinen ajoitus.

## Testaus

VaihemittariTest kattaa viiveen, ohituksen, polariteetin, allpassin, summan RMS-vertailun, erotuksen nollautumisen, iskut, kaistat ja vaihtuvan vaihesuhteen. Windowsin MixHostTest avaa VST3:n ja tarkistaa sivuketjun sekä alkuperäisen basson viiveen.
