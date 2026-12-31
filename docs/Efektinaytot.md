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

## Vertailu ja erikoisnäkymät

Kaiun, Viiveen ja Takaiskun ylärivin Vertaa kopioi ensimmäisellä painalluksella nykyiset asetukset toiseen muistipaikkaan. Seuraavat painallukset vaihtavat muistipaikkoja. Vertailu kestää ikkunan sulkemiseen. Tallenna ja Avaa käsittelevät yhden kokonaisen asetuksen makroineen. Kumoa ja Tee uudelleen koskevat parametrimuutoksia, eivät makron tallennuspaikkoja.

Värin vasemman laidan pylväät näyttävät erillisen −6 dBFS testisinin perustaajuuden ja sitä seuraavat 11 harmonista. Suotimen kullanvärinen viiva kuvaa pienen testipulssin vastetta. Nämä eivät mittaa soivaa musiikkia. Vieressä näkyvät tulo- ja lähtöspektrit tulevat soivasta signaalista.

Särön piste säätää kaistaa ja fokusta. Häiriön siirtolinjalla silmä sulkeutuu taajuuksien lähestyessä toisiaan. Säädä vastaanotinta vetämällä ja lähetintä Vaihto pohjassa. Silmä kertoo asetusten erosta, ei PLL-lukituksesta. Keinussa vasen ja oikea kanava näkyvät 20 millisekunnin ajalta. Silmukan hajoavassa silmukassa rengas seuraa nauhurin todellista sijaintia. Takaiskun viivat ovat käsivirityksen vertailukohtia. Ne eivät seuraa MIDIä.
