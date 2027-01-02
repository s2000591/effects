# Analyysi ja korjaus

Lisää yksi VST3 kerrallaan kanavalle. Kaikki toimivat mono- ja stereoraidalla. Pysäytä jäädyttää näytön, ääni jatkuu. Tumma ja vaalea teema. Mittarin historian saat alusta Nollaa-painikkeella.

- Paino (Pno2) arvioi voimakkaimman bassohuipun sävelen C1–H3. Palkki on saman sävelen havaittujen huippuamplitudien neliöllinen keskiarvo desibeleinä, valkoinen viiva viimeinen havainto ja oranssi viiva sävelten tasojen keskiarvo. Yli 3 dB poikkeamat ylöspäin näkyvät oransseina. Yläsävel, sointu, lyhyt isku tai matalan rekisterin rajallinen erotuskyky voi johtaa harhaan. Valitse sävel ja paina Kaista kuunnellaksesi sen ympäristöä.
- Leveys (Lev2) näyttää kaistan alarajan hertseinä. Vihreä on positiivinen ja oranssi negatiivinen korrelaatio. Sininen näyttää sivusignaalin osuuden kokonaisenergiasta. Valitse kaista ja vertaa monoon. Alimpien kaistojen taajuuserotus on karkea (48 kHz / 2048).
- Hanta (Hnt2, Häntä) näyttää kolmen alueen laskun 60 dB:n alueella. Pystyviivat ovat neljäsosia. Uusi isku virittää tunnistuksen, myös voimakas uusi aluke aloittaa käyrän uudelleen. Saat selkeimmän tuloksen erillisellä iskulla. Mittaus ei erota päällekkäisiä häntiä.
- Kaista, Mono ja Sivu vaihtavat kuuntelua. Sivu on puolitettu L−R kummassakin kaiuttimessa. Kaista on loiva kaistanpäästö. Napsauta valintaa uudelleen tai sulje editori ennen vientiä. Erotus soittaa käsittelystä poistetun äänen ennen Mix-säädintä.

## Korjaimet

1. Portti (Prt2). Kynnys avaa portin, sulkeutumisraja on noin 5 dB alempana. Pito 40 ms. Määrä säätää vaimennusta. Avaa Key-sivutulo ulkoiselle ohjaukselle.
2. Silottaja (Slt2). Etsii ympäristöstään erottuvat taajuushuiput ja vaimentaa niitä. Kokeile ensin pientä määrää ja tarkista Erotus.
3. Sihti (Sih2). Yläkaistan tason ohjaama diskantin vaimennus. Taajuus säätää jakoa.
4. Ojentaja (Oje2). Hidas automaattitasaus ennen kompressoria. Tavoite koskee keskimääräistä amplitudia, ei LUFS-arvoa. Jätä huippuvaraa.
5. Erottelija (Ero2). Alukkeet 100 % antaa nopean osan, 0 % jatkuvan osan. Käytä kahta kopiota rinnakkain eri jatkokäsittelyyn. Herkkyys säätelee verhokäyrien erotusta.
6. Ankkuri (Ank2). Luo bassosta parillisia harmonisia, jotta sävel erottuisi myös pienillä kaiuttimilla.
7. Kuivain (Kui2). Lyhentää spektrikaistojen vaimenevia osia. Muisti vaikuttaa siihen miten pitkään edeltävä huippu vaikuttaa.
8. Puhdistaja (Puh2). Paina Opeta kohinan aikana ja poista valinta ennen musiikkia. Uusi opetus korvaa edellisen profiilin. Profiili tallentuu projektiin. Opeta uudelleen jos näytetaajuus muuttuu.

Silottaja, Kuivain ja Puhdistaja ilmoittavat 2048 näytteen viiveen. Tulo- ja lähtökäyrät näyttävät vasemman kanavan huiput todellisessa käsittelyajassa. Muut tuotteet eivät lisää lohkoviivettä. Näytön pysäytys, teema ja esikuuntelu ovat editorikohtaisia.
