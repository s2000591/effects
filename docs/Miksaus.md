# Miksauksen kuuntelutyökalut

## Riivinrauta

Käynnistä DAW:n toisto. Kun jokin särähtää korvaan, paina **Mikä sattui?** Valitse yksi kolmesta ehdotuksesta tai osoita kohtaa kartalla. Pystysuunnassa on taajuus, vaakasuunnassa aika. Oranssi merkitsee ympäristöstään erottuvaa piikkiä. Myös täysin tarkoituksellinen sävel voi nousta esiin.

Kytke **Silmukka** ja pidä DAW toistossa. Säädä silmukan kestoa, taajuutta ja Q:ta. Vertaa eristettyä kaistaa, vaimennettua ääntä ja erotusta. Erotus on juuri se osa, joka leikkauksella poistuisi. Korostus nostaa kaistan keskikohtaa noin 4 dB. Live / alkup. soittaa silmukassa alkuperäistä.

**Jatka** vapauttaa historian. Jos haluat leikkauksen jäävän projektiin, valitse Live / alkup. ja **Leikkaa livenä**. Se vaikuttaa samaan kaistaan koko toiston ajan. Automatisoi kytkin DAW:ssa, jos haluat sen vain tiettyyn kohtaan. Editorin sulkeminen lopettaa esikuuntelun. Tallennettu historia ei seuraa projektin mukana.

Kartta kattaa 2–16 tahtia nykyisen tempon ja tahtilajin perusteella. Ilman niitä oletus on 120 BPM ja 4/4. Muistiraja on Riivinraudassa 60 sekuntia tai neljä miljoonaa näyteparia, Peitossa 40 sekuntia tai kaksi miljoonaa paria tuloa kohti. Alimmat taajuudet erottuvat karkeammin. Asteikosta näkee toteutuneen ajan.

Turkoosi viiva näyttää keskitaajuuden. Katkoviivat ja niiden välinen varjostus rajaavat eristettävän kaistan −3 dB:n reunat. Ne seuraavat Q-arvoa ja näytetaajuutta myös Peitossa. Pienempi Q leventää aluetta. Leikatessa vaikutus ulottuu vaimeampana myös rajojen ulkopuolelle.

## Mastermittari ja Katto

Nollaa ennen toistoa. Mittari seuraa hetkellistä (400 ms), lyhyttä (3 s) ja integroitua äänekkyyttä, näytehuippua ja interpoloitua huippua. Tavoiteviiva ei säädä ääntä. Historia näyttää kaksi viimeistä minuuttia. Mittaus kertyy käsitellyistä lohkoista myös toiston hypätessä.

Katon oletus on näytehuippurajoitus. True peak -tiloissa kolmen peräkkäisen interpoloidun pisteen paraabeli tarkentaa huipun paikkaa myös näytevälin vaihtuessa. Valitse True peak 4x tai 8x. Ilmoitettu viive pysyy noin kolmessa millisekunnissa. 64 kertoimen interpolointisuodin vaihetta kohti ja ylimpien taajuuksien mukaan säätyvä lisävara (enintään 1,94 dB) vähentävät äkillisten katkosten ja laajakaistaisen kohinan ylityksiä. Erittäin kirkas materiaali voi siksi vaimentua hieman enemmän. Interpolointi ja LUFS-portitus ovat arvioita, eivät sertifioituja. Tarkista valmis vienti erikseen. 48 kHz:n 12 kHz testissä (45°, +4 dB sisään, raja −1 dB, paluu 110 ms) FFmpegin ebur128 näytti vanhassa tilassa +2,0 ja 8x-tilassa −1,0 dBTP. Tämä ei mittaa havaittavaa säröä tai pumppausta.

## Sivuketju ja vertailu

Ohjaa toinen raita erilliseen sivutuloon. Älä summaa referenssiä samalla pääulostuloon.

- **Peitto** näyttää oranssina kahden lähteen samanaikaisen, suunnilleen samantasoisen energian. Tarkista kuuntelemalla pääkaista, sivukaista tai molemmat. Yhteinen energia on vihje. Kartan pysäytys ja 1,5 sekunnin silmukka toimivat kuten Riivinraudassa.
- **Punnus** käyttää Ext SC -kytkimellä ulkoista ohjausta sekä Pika- että laajassa tilassa. Jos sivutuloa ei ole avattu, ohjaus tulee pääraidalta. Aktiivinen hiljainen sivutulo ei aiheuta vaimennusta.
- **Vaisto (Väistö)** vaimentaa vain valittua kaistaa sivuketjun saman kaistan perusteella. Kokeile bassolla 80 Hz, Q 1 ja 3 dB enimmäisvaimennusta. Kuuntele erotus.
- **Vertailu** vaihtaa oman miksauksen ja toisen tulon välillä. Tasonsovitus seuraa RMS-suhdetta ±12 dB:n alueella. Käytä erotusta vain ajallisesti kohdistettujen versioiden kanssa. Erotus on puolitettu. Spektrit näyttävät tulot ennen sovitusta.
- **Leikkuri** toimii ilman sivutuloa. Kaikki neljä muotoa käyttävät 16× ylinäytteistystä. Se vähentää etenkin kovan leikkauksen laskostumista ja vaatii aiempaa enemmän laskentaa. Vertaa neljää muotoa, säädä ajo ja lähtötaso. Erotusta varten kuiva signaali viivästetään 32 näytteellä. Suodatus voi nostaa lähtöhuippuja. Tarkista ne Mastermittarilla.

## Koonti

Päivitä alirepo komennolla `git submodule update --init --recursive`. Kirjaston [yhteiset osat](../lib/kirjasto/docs/Miksaus.md) ja kolme C++17-testiä tulevat samasta versiosta. Aja CMake-asetuksella FX_DSP_ONLY=ON ja CTestillä. Windowsin Tutka-ryhmä rakentaa kuusi uutta VST3-pakettia. Mix sisältää Punnuksen ja Katon.
