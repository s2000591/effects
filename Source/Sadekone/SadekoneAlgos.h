#pragma once
// Sadekone-pluginin algoritmi (Intellijel/Cylonix Rainmaker -henkinen, yksinkertaistettu). DSP: kirjaston kfx::Sadekone.
// Parametrien järjestys ja id:t ovat pysyviä: uudet aina loppuun.
#include "../Common/LambdaAlgo.h"
#include "Delays.h"

namespace fxp
{
inline std::vector<AlgoDef> sadekoneAlgos()
{
    std::vector<AlgoDef> v;
    AlgoDef d; d.id = "sade"; d.name = "Sadekone";
    d.desc = "16 hanan rytmiviive ja kampa-resonaattori. Hanojen paikat tulevat kuviosta, ja taso, suodin ja sävel liukuvat "
             "ensimmäisestä hanasta viimeiseen kaarina. Kampa soi rinnakkain tai ennen viivettä, ja sen sävel voi tulla MIDIstä.";
    d.freeze = true; d.timed = true; d.notes = true;
    d.params = {
        // rivi 1: rytmi ja feedback
        pf ("time", "Aika", 10, 10000, 800, "ms", "Koko sateen pituus eli viimeisen hanan viive. Tahdistettuna Jako", 800),
        pi ("taps", "Hanat", 1, 16, 8, "Hanojen määrä"),
        pc ("pattern", "Kuvio", "Tasainen|Kiihtyvä|Hidastuva|Swing|Fibonacci|3-3-2|Satunnainen|Pisarat", 0,
            "Hanojen paikat: Kiihtyvä tihenee loppua kohti, Hidastuva harvenee, Fibonacci kasautuu alkuun, Satunnainen ja Pisarat tulevat Siemenestä"),
        pf ("levels", "Tasokaari", -1, 1, -0.4f, "", "Vasemmalle hanat hiljenevät loppua kohti, oikealle voimistuvat, keskellä tasan"),
        pf ("spread", "Leveys", 0, 1, 0.6f, "%", "Hanat vuorotellen vasemmalle ja oikealle, leviävät loppua kohti"),
        pf ("fb", "Feedback", 0, 1.1f, 0.3f, "%", "Viimeinen hana takaisin alkuun: koko kuvio toistuu. Yli 100 % kasvaa (pehmeä leikkuri pitää rajoissa)"),
        pf ("fbtone", "FB-sävy", -1, 1, 0, "", "DJ-suodin feedbackissa: vasemmalle tummuu, oikealle ohenee joka kierroksella"),
        pf ("fbpitch", "FB-sävel", -12, 12, 0, "st", "Jokainen kierros siirtyy tämän verran: sade nousee tai laskee spiraalina"),
        // rivi 2: hanojen suodin ja sävel
        pc ("ftype", "Suodin", "Ohi|LP|BP|HP", 2, "Jokaisella hanalla oma resonoiva suodin"),
        pf ("fhz", "Taajuus", 40, 16000, 1800, "Hz", "Suodinten keskitaajuus", 1000),
        pf ("res", "Reso", 0, 1, 0.4f, "%", "Suodinten resonanssi. Yläpäässä hanat soivat kuin pisarat"),
        pf ("fcurve", "Suodinkaari", -1, 1, 0.5f, "", "Oikealle ensimmäinen hana on tumma ja viimeinen kirkas (±3 oktaavia), vasemmalle päinvastoin"),
        pf ("pitch", "Sävel", -12, 12, 0, "st", "Kaikkien hanojen sävelsiirto"),
        pf ("pcurve", "Sävelkaari", -12, 12, 0, "st", "Viimeinen hana saa koko kaaren, välissä olevat osan: arpeggio sateesta"),
        pf ("grain", "Rae", 10, 250, 70, "ms", "Sävelsiirron rakeen pituus: lyhyt = surisee, pitkä = pehmeä mutta huojuu", 60),
        pf ("rnd", "Satunnaisuus", 0, 1, 0, "%", "Heittää jokaisen hanan paikkaa, tasoa, panorointia, taajuutta ja säveltä"),
        // rivi 3: siemen ja kampa
        pi ("seed", "Siemen", 1, 99, 1, "Sama siemen = sama sade (Satunnainen- ja Pisarat-kuviot ja Satunnaisuus)"),
        pc ("croute", "Kampa", "Ohi|Rinnakkain|Sarjassa", 0, "Rinnakkain: kuiva tulo kamman läpi märän rinnalle. Sarjassa: kampa ennen rytmiviivettä"),
        pf ("chz", "Kampa Hz", 25, 2000, 110, "Hz", "Kamman sävel (kun MIDI on päällä, tulee soitetusta sävelestä)", 220),
        pf ("cfb", "Kampa-FB", 0, 0.999f, 0.9f, "%", "Kuinka kauan kampa soi"),
        pf ("cdamp", "Vaimennus", 0, 1, 0.3f, "%", "Kamman tummuminen joka kierroksella: 0 = metallinen, 1 = pehmeä kieli"),
        pi ("ctaps", "Kampahanat", 1, 16, 1, "Hanoja kamman silmukasta: lisää yläsävelkuvioita"),
        pc ("cpat", "Kampakuvio", "Tasainen|Fibonacci|Karplus", 0, "Kampahanojen paikat. Karplus = vain pisin hana eli puhdas kieli"),
        pf ("clvl", "Kampa-taso", 0, 1.5f, 1, "%", "Kamman voimakkuus"),
        pt ("cmidi", "MIDI-sävel", false, "Kamman sävel tulee viimeksi soitetusta MIDI-sävelestä"),
    };
    // makron tehdastilat: A = tihku (harva, tumma, kesy), B = myrsky (tiheä, satunnainen, resonoiva, nouseva sävel).
    // Aika, sävel, rae, siemen ja kampa eivät ole mukana, joten ne toimivat aina nupeista
    d.macroA = { { "taps", 3 }, { "pattern", 0 }, { "levels", -0.7f }, { "spread", 0.25f }, { "fb", 0.12f }, { "fbtone", -0.35f },
                 { "fhz", 900 }, { "res", 0.15f }, { "fcurve", 0.1f }, { "pcurve", 0 }, { "rnd", 0 } };
    d.macroB = { { "taps", 16 }, { "pattern", 7 }, { "levels", 0.15f }, { "spread", 1.0f }, { "fb", 0.82f }, { "fbtone", 0.25f },
                 { "fhz", 3800 }, { "res", 0.85f }, { "fcurve", 0.85f }, { "pcurve", 7 }, { "rnd", 0.6f } };
    d.make = maker<kfx::Sadekone> ([] (kfx::Sadekone& a, double fs) { a.prepare (fs, 10.0); a.setMix (1.0); },
        [] (kfx::Sadekone& a, const float* p, const Ctx& c) {
            a.setTime (timeSec (c, p[0])); a.setTaps ((int) p[1]); a.setPattern ((int) p[2]);
            a.setLevels (p[3]); a.setSpread (p[4]); a.setFeedback (p[5], p[6], p[7]);
            a.setFilter ((int) p[8], p[9], p[10], p[11]); a.setPitch (p[12], p[13], p[14] * 0.001);
            a.setRandom (p[15], (int) p[16]);
            a.setComb ((int) p[17], p[18], p[19], p[20], (int) p[21], (int) p[22], p[23]);
            a.setCombFollow (p[24] > 0.5f); a.setFreeze (c.freeze); a.setMix (1.0); });
    v.push_back (d);
    return v;
}
} // namespace fxp
