#pragma once
// Kaiku-pluginin algoritmit. Järjestys ja id:t ovat pysyviä: uudet aina loppuun.
#include "../Common/IlmakehaAlgo.h"
#include "../Common/LambdaAlgo.h"
#include "Reverbs.h"

namespace fxp
{
inline std::vector<AlgoDef> kaikuAlgos()
{
    std::vector<AlgoDef> v;
    // ------------------------------------------------------------------ Sali
    {
        AlgoDef d; d.id = "sali"; d.name = "Sali";
        d.desc = "Siisti halli: 8-linjainen viiveverkko, varhaiset heijastukset ja bassolle oma decay. Työjuhta padeille, laululle ja kaikelle.";
        d.freeze = true;
        d.params = {
            pf ("size", "Koko", 0, 1, 0.6f, "%", "Tilan koko (linjojen pituus ja heijastusten ajat)"),
            pf ("decay", "Decay", 0.2f, 30, 2.5f, "s", "Aika −60 dB:iin keskitaajuuksilla", 2.5f),
            pf ("tone", "Sävy", 0, 1, 0.6f, "%", "Vaimennus: vasemmalla tumma (1,5 kHz), oikealla kirkas (16 kHz)"),
            pf ("diff", "Diffuusio", 0, 1, 0.75f, "%", "Alun tiheys: pieni = erottuvat kaiut alussa, iso = heti tasainen"),
            pf ("mod", "Modulaatio", 0, 1, 0.3f, "%", "Linjojen hidas huojunta: pehmentää metallisuutta, isolla kuoromainen"),
            pf ("bass", "Basso", 0.5f, 2, 1.2f, "x", "Matalien (alle ~250 Hz) decay suhteessa muihin", 1.0f),
            pf ("early", "Heijastukset", 0, 1, 0.35f, "%", "Varhaisten heijastusten taso (tilan tuntu)"),
        };
        d.make = maker<kfx::Sali> ([] (kfx::Sali& a, double fs) { a.prepare (fs); },
            [] (kfx::Sali& a, const float* p, const Ctx& c) { a.set (p[0], p[1], p[2], p[3], p[4], p[5], p[6], 1.0); a.setFreeze (c.freeze); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Levy
    {
        AlgoDef d; d.id = "levy"; d.name = "Levy";
        d.desc = "Dattorron levykaiku: tiheä, kirkas ja leveä. Klassinen plate rummuille ja laululle.";
        d.freeze = true;
        d.params = {
            pf ("size", "Koko", 0, 1, 0.5f, "%", "Tankin pituus (0,55–1,45 × alkuperäinen)"),
            pf ("decay", "Decay", 0, 1, 0.6f, "%", "Hännän pituus"),
            pf ("damp", "Vaimennus", 0, 1, 0.3f, "%", "Tankin alipäästö: 0 = kirkas, 1 = tumma"),
            pf ("bw", "Kaista", 0, 1, 0.85f, "%", "Tulon alipäästö: 1 = täysi kaista"),
            pf ("diff", "Diffuusio", 0, 1, 0.8f, "%", "Tulodiffuusio: pieni = rakeinen alku"),
            pf ("mod", "Modulaatio", 0, 1, 0.35f, "%", "Tankin allpassien huojunta"),
        };
        d.make = maker<kfx::Levy> ([] (kfx::Levy& a, double fs) { a.prepare (fs); },
            [] (kfx::Levy& a, const float* p, const Ctx& c) { a.set (p[0], p[1], p[2], p[3], p[4], p[5], 1.0); a.setFreeze (c.freeze); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Huone
    {
        AlgoDef d; d.id = "huone"; d.name = "Huone";
        d.desc = "Laatikkohuoneen varhaiset heijastukset (kuvalähdemalli, korvat erillään) ja lyhyt häntä. Luonnollinen tila rummuille ja soittimille.";
        d.params = {
            pf ("size", "Koko", 0, 1, 0.35f, "%", "Huoneen koko: kopista (2,8 m) saliin (14 m)"),
            pf ("decay", "Decay", 0.1f, 3, 0.6f, "s", "Hännän pituus", 0.6f),
            pf ("absorb", "Absorptio", 0, 1, 0.4f, "%", "Seinien pehmeys: 0 = kova ja kirkas, 1 = pehmeä ja tumma"),
            pf ("bal", "Heij./häntä", 0, 1, 0.4f, "%", "0 = pelkät heijastukset, 1 = pelkkä häntä"),
            pf ("dist", "Etäisyys", 0, 1, 0.3f, "%", "Lähde lähellä kuulijaa tai huoneen toisessa päässä"),
            pf ("width", "Leveys", 0, 1, 0.6f, "%", "Korvien väli (liioiteltu = leveämpi)"),
        };
        d.make = maker<kfx::Huone> ([] (kfx::Huone& a, double fs) { a.prepare (fs); },
            [] (kfx::Huone& a, const float* p, const Ctx&) { a.set (p[0], p[1], p[2], p[3], p[4], p[5], 1.0); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Jousi
    {
        AlgoDef d; d.id = "jousi"; d.name = "Jousi";
        d.desc = "Jousikaiku: 1–3 jousta, dispersion \"piu\" (chirp), kuuma muunnin (drip) ja kovasta iskusta heiluva jousi.";
        d.params = {
            pf ("len", "Pituus", 0, 1, 0.5f, "%", "Jousen silmukan aika (~25–60 ms)"),
            pf ("decay", "Decay", 0.3f, 8, 2.5f, "s", "Hännän pituus", 2.0f),
            pf ("tone", "Sävy", 0, 1, 0.5f, "%", "Silmukan alipäästö 2–8 kHz"),
            pf ("chirp", "Chirp", 0, 1, 0.6f, "%", "Dispersio: 0 = lähes kampa, 1 = vahva \"piu\""),
            pf ("drip", "Drip", 0, 1, 0.25f, "%", "Muuntimen esikorostus ja yliohjaus (surffikitaran tippa)"),
            pf ("shake", "Heilunta", 0, 1, 0.3f, "%", "Kova isku venyttää jousta hetkeksi (boing)"),
            pi ("springs", "Jousia", 1, 3, 3, "Jousten määrä kanavaa kohti"),
        };
        d.make = maker<kfx::Jousi> ([] (kfx::Jousi& a, double fs) { a.prepare (fs); },
            [] (kfx::Jousi& a, const float* p, const Ctx&) { a.set (p[0], p[1], p[2], p[3], p[4], p[5], (int) p[6], 1.0); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Musta aukko
    {
        AlgoDef d; d.id = "aukko"; d.name = "Musta aukko";
        d.desc = "Valtava moduloitu tila ambientiin ja drooneihin. Painovoima täysillä = ikuinen, Turpoaminen nostaa kaiun hitaasti, Takaisinkytkentä kasaa märkää takaisin sisään.";
        d.freeze = true;
        d.params = {
            pf ("size", "Koko", 0, 1, 0.75f, "%", "Tilan koko"),
            pf ("grav", "Painovoima", 0, 1, 0.65f, "%", "Decay 1 s … 100 s, yläpäässä ääretön"),
            pf ("mod", "Modulaatio", 0, 1, 0.4f, "%", "Linjojen huojunnan syvyys"),
            pf ("rate", "Nopeus", 0.02f, 4, 0.3f, "Hz", "Huojunnan nopeus", 0.4f),
            pf ("tone", "Sävy", 0, 1, 0.5f, "%", "Vaimennus 1,5–15 kHz"),
            pf ("bloom", "Turpoaminen", 0, 1, 0.3f, "%", "Kaiku nousee hitaasti (pitkät diffuusorit tulossa)"),
            pf ("fb", "Takaisinkytk.", 0, 1, 0.0f, "%", "Märkä takaisin sisään: kasautuu ja paisuu"),
        };
        d.make = maker<kfx::MustaAukko> ([] (kfx::MustaAukko& a, double fs) { a.prepare (fs); },
            [] (kfx::MustaAukko& a, const float* p, const Ctx& c) { a.set (p[0], p[1], p[2], p[3], p[4], p[5], p[6], 1.0); a.setFreeze (c.freeze); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Ilmakehä
    v.push_back (ilmakehaDef());
    // ------------------------------------------------------------------ Toisaalla
    {
        AlgoDef d; d.id = "toisaalla"; d.name = "Toisaalla";
        d.desc = "MYON-henkinen rekursiivinen kaiku: Somewhere Else vie puhtaasta huoneesta harmonisiin, itseään ylläpitäviin drooneihin.";
        d.params = {
            pf ("sw", "Somewhere", 0, 1, 0.3f, "%", "0 = puhdas huone, ~0,6 = soiva, 0,85+ = itseään ylläpitävä droone"),
            pf ("decay", "Decay", 0, 1, 0.5f, "%", "0,3–30 s"),
            pf ("size", "Koko", 0, 1, 0.5f, "%", "Huoneen koko; harmonisessa päässä perussävel (iso = matala)"),
            pi ("pitch", "Pitch", -24, 24, 0, "Märän sävelsiirto (puolisävelaskelta); rekursio kasaa siirron spiraaliksi"),
            pf ("mod", "Modulaatio", 0, 1, 0.3f, "%", "Linjojen modulaatio ja sävelsiirron ajelehtiminen"),
        };
        d.make = maker<kfx::Toisaalla> ([] (kfx::Toisaalla& a, double fs) { a.prepare (fs); },
            [] (kfx::Toisaalla& a, const float* p, const Ctx&) { a.set (p[0], p[1], p[2], p[3], p[4], 0.0, 1.0); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Luola
    {
        AlgoDef d; d.id = "luola"; d.name = "Luola";
        d.desc = "Lair-henkinen: viisi kaikulaitetta, joista kaksi rinnakkain. Warp ja modulaattorit tekevät jokaisessa laitteessa eri asioita.";
        d.params = {
            pc ("devA", "Laite A", "Artefakti|Peili|Repeämä|Kaskadi|Parvi", 1, "Artefakti = vääntynyt jousi, Peili = häntä takaperin, Repeämä = repeilevä luola, Kaskadi = diffusoituvat ping-pong-kaiut, Parvi = 16 surisevaa viivettä"),
            pc ("devB", "Laite B", "Ei|Artefakti|Peili|Repeämä|Kaskadi|Parvi", 0, "Toinen laite rinnakkain (tai ei mitään)"),
            pf ("lvlA", "A taso", 0, 1.5f, 1.0f, "x", "Laitteen A taso"),
            pf ("wA", "A leveys", 0, 1.5f, 1.0f, "x", "Laitteen A stereoleveys"),
            pf ("lvlB", "B taso", 0, 1.5f, 0.7f, "x", "Laitteen B taso"),
            pf ("wB", "B leveys", 0, 1.5f, 1.2f, "x", "Laitteen B stereoleveys"),
            pf ("size", "Koko", 0, 1, 0.6f, "%", "Koko"),
            pf ("decay", "Decay", 0, 1, 0.5f, "%", "Decay"),
            pf ("tone", "Sävy", 0, 1, 0.6f, "%", "Sävy"),
            pf ("warp", "Warp", 0, 1, 0.4f, "%", "Laitteen oma vääntö (ks. laitteiden kuvaus)"),
            pf ("m1r", "LFO", 0.02f, 8, 0.3f, "Hz", "Sini-LFO:n nopeus", 0.5f),
            pf ("m1d", "LFO syv.", 0, 1, 0.3f, "%", "Sini-LFO:n syvyys"),
            pf ("m2r", "Satunn.", 0.02f, 8, 1.5f, "Hz", "Liukuvan satunnaisen nopeus", 0.8f),
            pf ("m2d", "Sat. syv.", 0, 1, 0.3f, "%", "Liukuvan satunnaisen syvyys"),
        };
        d.make = maker<kfx::Luola> ([] (kfx::Luola& a, double fs) { a.prepare (fs); },
            [] (kfx::Luola& a, const float* p, const Ctx&) {
                a.setDevices ((int) p[0], (int) p[1] - 1);
                a.setSlot (0, p[2], p[3]); a.setSlot (1, p[4], p[5]);
                a.set (p[6], p[7], p[8], p[9], 1.0);
                a.setMods (p[10], p[11], p[12], p[13]); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Spektrikaiku
    {
        AlgoDef d; d.id = "spektri"; d.name = "Spektrikaiku";
        d.desc = "STFT-kaiku: jokainen taajuuskaista vaimenee omaa tahtiaan. Shimmer, sumennus, portti, resonanssi ja jäädytys. Märkä on ~32 ms myöhässä.";
        d.freeze = true;
        d.params = {
            pf ("decay", "Decay", 0.3f, 30, 4.0f, "s", "Hännän pituus 1 kHz:n kohdalla", 4.0f),
            pf ("attack", "Attack", 0, 1, 0.1f, "%", "Kaiun nousun pehmeys"),
            pf ("width", "Leveys", 0, 1, 0.9f, "%", "Stereoleveys"),
            pf ("lowd", "Basso dec.", 0.2f, 3, 1.0f, "x", "Decay-kerroin 100 Hz:llä", 1.0f),
            pf ("highd", "Diskantti dec.", 0.2f, 3, 0.6f, "x", "Decay-kerroin 10 kHz:llä", 1.0f),
            pf ("shim", "Shimmer", 0, 1, 0.0f, "%", "Energiaa siirtyy kaistalta toiselle (spiraali)"),
            pi ("shimst", "Shimmer väli", -12, 24, 12, "Shimmerin siirto puolisävelaskelina"),
            pf ("blur", "Sumennus", 0, 1, 0.0f, "%", "Energia leviää viereisille kaistoille"),
            pf ("gate", "Portti", 0, 1, 0.0f, "%", "Hiljaiset kaistat vaimenevat"),
            pf ("res", "Resonanssi", 0, 1, 0.0f, "%", "Korostaa spektrin huippuja (lasimainen)"),
            pf ("smooth", "Sileys", 0, 1, 0.5f, "%", "0 = kohinamainen hall, 1 = sointuva, laulava"),
        };
        d.make = maker<kfx::Spektrikaiku> ([] (kfx::Spektrikaiku& a, double fs) { a.prepare (fs); },
            [] (kfx::Spektrikaiku& a, const float* p, const Ctx& c) {
                a.set (p[0], 0.0, p[1], p[2], 1.0);
                a.setDecayMap (p[3], 1.0, p[4]);
                a.setShimmer (p[5], p[6]); a.setBlur (p[7]); a.setGate (p[8]); a.setResonance (p[9]); a.setSmooth (p[10]);
                a.setFreeze (c.freeze); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Meri
    {
        AlgoDef d; d.id = "meri"; d.name = "Meri";
        d.desc = "REV Ocean -henkinen hall ja kolme makroa: Syvyys (käänteinen ja oktaavi alas), Vaahto (kuplakammat), Vuorovesi (faaseri).";
        d.params = {
            pf ("size", "Koko", 0, 1, 0.6f, "%", "Koko (muokkaa myös makroja)"),
            pf ("decay", "Decay", 0, 1, 0.6f, "%", "Decay (vuoroveden tahti)"),
            pf ("tone", "Sävy", 0, 1, 0.5f, "%", "Sävy"),
            pc ("macro", "Makro", "Syvyys|Vaahto|Vuorovesi", 0, "Makroketju"),
            pf ("amt", "Määrä", 0, 1, 0.5f, "%", "Makron määrä"),
        };
        d.make = maker<kfx::Meri> ([] (kfx::Meri& a, double fs) { a.prepare (fs); },
            [] (kfx::Meri& a, const float* p, const Ctx&) { a.set (p[0], p[1], p[2], 0.0, 1.0); a.setMacro ((int) p[3], p[4]); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Viritetty
    {
        AlgoDef d; d.id = "viritetty"; d.name = "Viritetty";
        d.desc = "Temperance-henkinen: kaiun sävy tulee valituista sävelistä. Temper + soittaa sävelet kaiun päällä, − loveaa ne pois. MIDI-sävelet lisätään valittujen päälle.";
        d.notes = true;
        d.params = {
            pf ("size", "Koko", 0, 1, 0.5f, "%", "Koko"),
            pf ("decay", "Decay", 0, 1, 0.6f, "%", "Decay"),
            pf ("tone", "Sävy", 0, 1, 0.6f, "%", "Sävy"),
            pf ("temper", "Temper", -1, 1, 0.8f, "", "+ = moodit soivat kaiun päällä, − = lovetaan pois"),
            pf ("width", "Nuotin lev.", 1, 200, 20, "c", "Moodien kaista senteissä: kapea soi pitkään", 20),
        };
        addNoteParams (d.params, 0x091); // C, E, G
        d.make = maker<kfx::Viritetty> ([] (kfx::Viritetty& a, double fs) { a.prepare (fs); },
            [] (kfx::Viritetty& a, const float* p, const Ctx&) { a.set (p[0], p[1], p[2], p[3], p[4], 1.0); a.setNotes (noteMask (p, 5)); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Valo
    {
        AlgoDef d; d.id = "valo"; d.name = "Valo";
        d.desc = "Hikari-henkinen 90-luvun digitaalinen levykaiku ja satunnaisuuden kartta. Kartan kulmissa anomaliat: Jää, Pudotus, Kipinä ja Kuilu.";
        d.params = {
            pf ("size", "Koko", 0, 1, 0.5f, "%", "Koko"),
            pf ("decay", "Decay", 0, 1, 0.55f, "%", "Decay"),
            pf ("tone", "Sävy", 0, 1, 0.5f, "%", "Sävy"),
            pf ("vint", "Vintage", 0, 1, 0.4f, "%", "Kaistanrajaus ja tankin kvantisointi (vanhan laitteen rouhe)"),
            pf ("x", "Kartta X", 0, 1, 0.5f, "%", "Kartan paikka: satunnaisuuden luonne (vasen ylä = Jää, oikea ylä = Pudotus)"),
            pf ("y", "Kartta Y", 0, 1, 0.5f, "%", "Kartan paikka (vasen ala = Kipinä, oikea ala = Kuilu)"),
            pf ("chaos", "Kaaos", 0, 1, 0.5f, "%", "Satunnaisuuden määrä"),
            pf ("auto", "Autopilotti", 0, 1, 0.0f, "%", "Paikka kulkee kartalla itse"),
            pf ("ill", "Illuusio", 0, 1, 0.0f, "%", "Käännetyt grainit kaikuun; yläpäässä kuristaa kaiun"),
        };
        d.make = maker<kfx::Valo> ([] (kfx::Valo& a, double fs) { a.prepare (fs); },
            [] (kfx::Valo& a, const float* p, const Ctx&) {
                a.set (p[0], p[1], p[2], 0.0, 1.0); a.setVintage (p[3]); a.setMap (p[4], p[5]);
                a.setChaos (p[6]); a.setAutopilot (p[7]); a.setIllusion (p[8]); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Parvikaiku
    {
        AlgoDef d; d.id = "parvi"; d.name = "Parvikaiku";
        d.desc = "SpaceBlender-henkinen: tekstuuri muotoilee kaiun, joka loppuu tarkasti tekstuurin lopussa. Portti = portitettu 80-luvun rumpukaiku.";
        d.params = {
            pf ("len", "Pituus", 0.1f, 60, 2.0f, "s", "Tekstuurin pituus", 2.0f),
            pc ("tex", "Tekstuuri", "Hajoava|Portti|Pulssi|Turpoaminen|Käänteinen|Sirpaleet|Aalto", 0, "Kaiun voimakkuuden muoto pituuden aikana"),
            pf ("tone", "Sävy", 0, 1, 0.6f, "%", "Myöhempien iskujen tummuminen"),
            pf ("mod", "Modulaatio", 0, 1, 0.2f, "%", "Iskujen liike"),
            pf ("dens", "Tiheys", 0, 1, 0.6f, "%", "Iskujen tiheys"),
        };
        d.make = maker<kfx::Parvikaiku> ([] (kfx::Parvikaiku& a, double fs) { a.prepare (fs, 60.0); },
            [] (kfx::Parvikaiku& a, const float* p, const Ctx&) { a.set (p[0], (int) p[1], p[2], p[3], p[4], 1.0); });
        v.push_back (d);
    }
    // makron tehdastilat: A = oletukset, B = sama kaiku villinä (isompi, pidempi, modulaatio ja omat erikoisuudet täysillä)
    setMacroB (v, "sali", { { "size", 1.0f }, { "decay", 12 }, { "tone", 0.85f }, { "diff", 0.95f }, { "mod", 0.75f }, { "early", 0.1f } });
    setMacroB (v, "levy", { { "size", 0.95f }, { "decay", 0.92f }, { "damp", 0.1f }, { "bw", 1.0f }, { "mod", 0.8f } });
    setMacroB (v, "huone", { { "size", 0.9f }, { "decay", 2.2f }, { "absorb", 0.1f }, { "dist", 0.8f }, { "width", 1.0f } });
    setMacroB (v, "jousi", { { "len", 0.9f }, { "decay", 6 }, { "chirp", 1.0f }, { "drip", 0.8f }, { "shake", 0.8f } });
    setMacroB (v, "aukko", { { "size", 1.0f }, { "grav", 0.95f }, { "mod", 0.8f }, { "rate", 0.8f }, { "bloom", 0.8f }, { "fb", 0.6f } });
    setMacroB (v, "ilma", { { "size", 0.85f }, { "dense", 0.9f }, { "regen", 0.62f }, { "speed", 2 }, { "index", 0.6f }, { "mode", 2 } });
    setMacroB (v, "toisaalla", { { "sw", 0.85f }, { "decay", 0.85f }, { "pitch", 12 }, { "mod", 0.6f } });
    setMacroB (v, "luola", { { "lvlB", 1.2f }, { "size", 0.95f }, { "decay", 0.85f }, { "warp", 0.9f }, { "m1d", 0.7f }, { "m2d", 0.6f } });
    setMacroB (v, "spektri", { { "decay", 20 }, { "width", 1.0f }, { "shim", 0.6f }, { "blur", 0.6f }, { "res", 0.4f } });
    setMacroB (v, "meri", { { "size", 1.0f }, { "decay", 0.9f }, { "amt", 1.0f } });
    setMacroB (v, "viritetty", { { "size", 0.9f }, { "decay", 0.9f }, { "temper", 1.0f } });
    setMacroB (v, "valo", { { "size", 0.9f }, { "decay", 0.85f }, { "vint", 0.8f }, { "chaos", 0.9f }, { "auto", 0.6f }, { "ill", 0.6f } });
    setMacroB (v, "parvi", { { "len", 10 }, { "mod", 0.7f }, { "dens", 0.95f } });
    return v;
}
} // namespace fxp
