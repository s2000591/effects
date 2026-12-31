# Miksaus ja analyysi

Kehityshaaran ensimmäiset toteutukset ovat kohdissa 1 ja 3–6. Katon erillinen FFmpeg-tarkistus tehtiin 12 kHz:n testisignaalilla. Seuraava avoin työ on Koepenkki. [Kokeiluohjeet](Miksaus.md)

1. Riivinrauta. Aika–taajuusvalinta, silmukka, eristetty kaista, vaimennus ja erotus.
2. Koepenkki. Mittaa ulkoisten pluginien särö, IMD, aliasointi, vaihe, taso ja viive. Ensimmäiseksi Katon vertailu LoudMaxiin eri materiaaleilla, samalla LUFS-I-tasolla, true peak -tarkistuksella ja sokkokuuntelulla. Ei vielä omaa pluginia.
3. Mastermittari ja Katon true peak -tila. Varmista myös itsenäisellä mittarilla.
4. Peitto. Paikanna kahden raidan yhteinen energia.
5. Ulkoinen sivuketju Punnukseen ja taajuuskohtainen väistö.
6. Leikkuri ja referenssivertailu.

## Myöhemmin

- Riivinrauta. Hidastus, nuottia seuraavan piikin luokittelu, poikkeamat opitusta spektristä.
- Koepenkki ja Suurennuslasi. Kahden prosessorin viivekorjattu erotus, testivektorit, raportit.
- Rätinä, Haamu, Häntä ja Paino. Epäjatkuvuudet, DC/hurina, kaikuhännät ja sävelkohtainen bassoenergia.
- De-esser, gate/expander, stereokuvan taajuuskohtainen mittaus sekä Vaihemittarin Hilbert-vaihekierto.
- Koko projektin peitto Loimen kanavadatasta ja usean kaistan dynaaminen väistö Spektriprässiin.
- Katto. Mukautuva palautus, stereolinkitys, transienttitila ja erillinen aggressiivinen tila.
- smart:EQ, Tape Fiasco ja KAZU ovat jo käytössä. Vältä päällekkäisiä peruskorjaimia ja nauhaefektejä.
