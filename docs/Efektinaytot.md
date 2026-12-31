# Efektien näytöt

Näkymät saa suuremmiksi tai pienemmiksi isännän ikkunaa muuttamalla Studio-efekteissä sekä Kaiussa, Viiveessä ja Takaiskussa, jos isäntä tukee koon säätöä. Kuvasuhde pysyy samana.

## Muokkaa suoraan kuvassa

- Avaruus näyttää kuulijan ja äänilähteet. Binauraalissa vedä suuntaa ja etäisyyttä ylhäältä katsottuna. Vaihto pohjassa voit säätää korkeutta. Kiertoradalla vaakaliike säätää sädettä ja pystysuuntainen liike radan soikeutta. Pisteet seuraavat moottorin sijainteja.
- Tulivuoren vasteet ovat erillisellä mallilla laskettuja tilakohtaisia impulssivasteita vasemmasta kanavasta. Korostus seuraa liukua. Alareunan viiva ohjaa morfausta. Sivun numero valitsee muokattavan tilan. Omaksi korvaa oman pankin tehdaspankin kopioilla. Kopioi siirtää tilan seuraavaan, viimeisestä ensimmäiseen. Peilaa kääntää järjestyksen. Väliin korvaa sisätilan naapurien väliarvoilla. Arvo vaihtaa taajuudet ja resonanssit. Pisteiden korkeus on resonanssi. MIDI-viritys ei sisälly malliin.
- Muotoilijassa valitse A tai B ja vedä pistettä. Valkoinen käyrä on moottorin yhdistelmä. Symmetria voi ohittaa vasemman puolen pisteet.
- Liikkeen portissa piirtäminen kopioi ensin valmiin kuvion omaan kuvioon. Ohjauksessa piirtäminen valitsee Askeleet. Suotimen taajuus ja resonanssi muuttuvat vetämällä suodinpankissa ja autowahissa.
- Puristimessa pidä kaistan soolopainiketta pohjassa. Vapautus palauttaa koko miksauksen. Spektriprässissä vie hiiri palkkiin nähdäksesi taajuuden ja korjauksen.

## Mittauksen rajat

Kaiun ja Viiveen neljän sekunnin testipulssi on märkä algoritmi ilman jäädytystä, esiviivettä ja jälkikäsittelyä. Kaiku jakaa monosumman suuntaa antavasti kolmeen kaistaan. Viive erottaa vasemman ja oikean kanavan. Satunnaisuus, MIDI ja aiempi sointi voivat muuttaa tulosta.

Spektrit näyttävät viimeisen 4096 näytteen monosumman Hann-ikkunalla. Sivuketjun käyrä käyttää vasenta kanavaa. Vaakataso näyttää lähtösignaalin jaon keski- ja sivuenergiaan kolmella likimääräisellä kaistalla. Katon erillinen 4x-mittari mittaa tulon ennen vahvistusta ja lopullisen lähdön. Huiput kertyvät ikkunan ollessa auki. Klikkaus nollaa ne. Näyttö voi ohittaa näytteitä käyttöliittymän jäädessä jälkeen. Tarkista koko vienti erikseen.

Äänisäie kirjoittaa rajattuun yhden tuottajan ja yhden lukijan puskuriin. Näyttö ei odota äänisäiettä. EffectTraceTest tarkistaa täyttymisen, laskurin kiertymisen, kanavien järjestyksen ja Puristimen paluun soolosta.
