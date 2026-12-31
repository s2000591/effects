#pragma once
// Kaiku-pluginin algoritmit. Järjestys ja id:t ovat pysyviä: uudet aina loppuun.
#include "../Common/IlmakehaAlgo.h"
#include "../Common/LambdaAlgo.h"
#include "Reverbs.h"
#include "Pedaalikaiut.h"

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
        for (auto band : {"100 Hz", "1 kHz", "10 kHz"}) {
            auto id = "width" + std::to_string(d.params.size());
            d.params.push_back(pf(id.c_str(),band,0,2,1,"x","Kaistan stereoleveys"));
        }
        d.make = maker<kfx::Spektrikaiku> ([] (kfx::Spektrikaiku& a, double fs) { a.prepare (fs); },
            [] (kfx::Spektrikaiku& a, const float* p, const Ctx& c) {
                a.set (p[0], 0.0, p[1], p[2], 1.0);
                a.setDecayMap (p[3], 1.0, p[4]); a.setWidthMap(p[11],p[12],p[13]);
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
        d.params.push_back(pf("a4","A4",400,480,440,"Hz","Referenssiviritys"));
        d.make = maker<kfx::Viritetty> ([] (kfx::Viritetty& a, double fs) { a.prepare (fs); },
            [] (kfx::Viritetty& a, const float* p, const Ctx&) { a.set (p[0], p[1], p[2], p[3], p[4], 1.0); a.setNotes (noteMask (p, 5)); a.setTuning(p[17]); });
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
        d.params.push_back(pt("own","Oma käyrä",false,"Ohittaa tekstuurivalinnan ja käyttää 12 pistettä"));
        for(int i=0;i<12;i++){
            const auto num=std::to_string(i+1);
            auto knot=pf(("env"+num).c_str(),num.c_str(),0,1,1.f-i/12.f,"%","Oman kaiun taso");
            knot.style=PStyle::Fader;
            d.params.push_back(knot);
        }
        d.make = maker<kfx::Parvikaiku> ([] (kfx::Parvikaiku& a, double fs) { a.prepare (fs, 60.0); },
            [] (kfx::Parvikaiku& a, const float* p, const Ctx&) { if(p[5]>.5f)a.setCustomTexture(p+6,12);
                a.set (p[0], p[5]>.5f ? int(kfx::Parvikaiku::Oma) : int(p[1]), p[2], p[3], p[4], 1.0); });
        v.push_back (d);
    }
    // ================================================================== pedaalikaiut (4.12.2026)
    // ------------------------------------------------------------------ Turpoama
    {
        AlgoDef d; d.id = "turpoama"; d.name = "Turpoama";
        d.desc = "Strymon BigSky Swell -henkinen: jokainen uusi isku turpoaa sisään. Kuiva märkään tuo turvonneen kuivan märän mukaan: Mix oikealle = klassinen voluumipedaali-swell ilman iskua.";
        d.freeze = true;
        d.params = {
            pf ("rise", "Nousu", 0.02f, 4, 0.7f, "s", "Kuinka kauan turpoaminen kestää", 0.6f),
            pf ("sens", "Herkkyys", 0, 1, 0.6f, "%", "Kuinka hiljainen isku käynnistää turpoamisen"),
            pf ("dry", "Kuiva märkään", 0, 1, 0.8f, "%", "Turvonnut kuiva ääni märän mukana"),
            pf ("size", "Koko", 0, 1, 0.6f, "%", "Kaiun koko"),
            pf ("decay", "Decay", 0.3f, 20, 3.5f, "s", "Kaiun pituus", 3),
            pf ("tone", "Sävy", 0, 1, 0.6f, "%", "Kaiun kirkkaus"),
            pf ("mod", "Modulaatio", 0, 1, 0.3f, "%", "Hännän huojunta"),
        };
        d.make = maker<kfx::Turpoama> ([] (kfx::Turpoama& a, double fs) { a.prepare (fs); a.setMix (1.0); },
            [] (kfx::Turpoama& a, const float* p, const Ctx& c) { a.setSwell (p[0], p[1], p[2]); a.set (p[3], p[4], p[5], p[6]); a.setFreeze (c.freeze); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Kukinta
    {
        AlgoDef d; d.id = "kukinta"; d.name = "Kukinta";
        d.desc = "BigSky Bloom -henkinen: kaiun häntä kiertää pitkässä diffuusissa silmukassa, joka kukkii esiin vasta soiton jälkeen ja paisuttaa hännän isommaksi kuin alkuperäinen ääni.";
        d.freeze = true;
        d.params = {
            pf ("size", "Koko", 0, 1, 0.7f, "%", "Kaiun koko"),
            pf ("decay", "Decay", 0.3f, 20, 4, "s", "Kaiun pituus", 3),
            pf ("len", "Pituus", 0, 1, 0.6f, "%", "Silmukan pituus 80–900 ms"),
            pf ("fb", "Feedback", 0, 1, 0.7f, "%", "Kuinka kauan silmukka kierrättää: täysillä kukkii pitkään"),
            pf ("bloom", "Kukinta", 0.1f, 6, 2, "s", "Kuinka hitaasti silmukka nousee esiin soiton jälkeen", 1.5f),
            pf ("tone", "Sävy", 0, 1, 0.55f, "%", "Kirkkaus (myös silmukassa)"),
            pf ("mod", "Modulaatio", 0, 1, 0.4f, "%", "Hännän huojunta"),
        };
        d.make = maker<kfx::Kukinta> ([] (kfx::Kukinta& a, double fs) { a.prepare (fs); a.setMix (1.0); },
            [] (kfx::Kukinta& a, const float* p, const Ctx& c) { a.set (p[0], p[1], p[5], p[6]); a.setBloom (p[2], p[3], p[4]); a.setFreeze (c.freeze); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Kuorokaiku
    {
        AlgoDef d; d.id = "kuoro"; d.name = "Kuorokaiku";
        d.desc = "BigSky Chorale -henkinen: kaiun häntä laulaa vokaaliformanttien kautta (a – e – i – o – u). Vokaali liikkuu itsestään tai soiton voimakkuuden mukaan.";
        d.params = {
            pf ("vowel", "Vokaali", 0, 1, 0.2f, "%", "a → e → i → o → u"),
            pf ("motion", "Liike", 0, 1, 0.6f, "%", "Kuinka paljon vokaali liikkuu itsestään"),
            pf ("rate", "Nopeus", 0.01f, 4, 0.15f, "Hz", "Liikkeen nopeus", 0.3f),
            pf ("dyn", "Dynaaminen", 0, 1, 0.3f, "%", "Kovempi soitto avaa vokaalia"),
            pf ("choir", "Kuoro", 0, 1, 0.85f, "%", "Formanttien määrä: 0 = tavallinen kaiku"),
            pf ("height", "Korkeus", -12, 12, 0, "st", "Formanttien siirto: alas = miesääni, ylös = lapsikuoro"),
            pf ("size", "Koko", 0, 1, 0.75f, "%", "Kaiun koko"),
            pf ("decay", "Decay", 0.3f, 20, 5, "s", "Kaiun pituus", 3),
            pf ("tone", "Sävy", 0, 1, 0.6f, "%", "Kirkkaus"),
            pf ("mod", "Modulaatio", 0, 1, 0.3f, "%", "Hännän huojunta"),
        };
        d.freeze = true;
        d.make = maker<kfx::Kuorokaiku> ([] (kfx::Kuorokaiku& a, double fs) { a.prepare (fs); a.setMix (1.0); },
            [] (kfx::Kuorokaiku& a, const float* p, const Ctx& c) { a.setFreeze(c.freeze); a.setChoir (p[0], p[1], p[2], p[4], p[5], p[3]); a.set (p[6], p[7], p[8], p[9]); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Epälineaarinen
    {
        AlgoDef d; d.id = "nonlin"; d.name = "Epälineaarinen";
        d.desc = "AMS RMX16 Nonlin / BigSky Nonlinear: tiheä purske muotoillulla verholla. Portti = 80-luvun rumpukaiku, Takaperin nousee kohti loppua, Suhahdus nousee ja laskee.";
        d.params = {
            pc ("shape", "Muoto", "Portti|Takaperin|Laskeva|Suhahdus", 0, "Pursken verho"),
            pf ("time", "Aika", 50, 1200, 300, "ms", "Pursken pituus", 300),
            pf ("dens", "Tiheys", 0, 1, 0.7f, "%", "Hanoja 16–96"),
            pf ("diff", "Diffuusio", 0, 1, 0.6f, "%", "Kuinka sileä purske on (pieni = rakeinen)"),
            pf ("tone", "Sävy", 0, 1, 0.7f, "%", "Kirkkaus"),
            pf ("width", "Leveys", 0, 1, 0.8f, "%", "0 = mono"),
        };
        d.make = maker<kfx::Epalineaarinen> ([] (kfx::Epalineaarinen& a, double fs) { a.prepare (fs); a.setMix (1.0); },
            [] (kfx::Epalineaarinen& a, const float* p, const Ctx&) { a.setShape ((int) p[0]); a.set (p[1] * 0.001, p[2], p[3], p[4], p[5]); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Katedraali
    {
        AlgoDef d; d.id = "katedraali"; d.name = "Katedraali";
        d.desc = "Meris Mercury7 Cathedra -henkinen: hännän jokainen kierros liukuu sävelessä vektorin verran. Pieni vektori = hitaasti laulava liukuma, iso = portaat ylös tai alas.";
        d.freeze = true;
        d.params = {
            pf ("vec", "Vektori", -12, 12, 0.35f, "st", "Sävelsiirto kierrosta kohti"),
            pf ("amt", "Määrä", 0, 1, 0.7f, "%", "Kuinka paljon liukuvaa häntää palaa kaikuun"),
            pf ("drift", "Ajelehtiminen", 0, 1, 0.3f, "%", "Vektori huojuu hitaasti, kuin kuoro joka ei pysy vireessä"),
            pf ("size", "Koko", 0, 1, 0.8f, "%", "Kaiun koko"),
            pf ("decay", "Decay", 0.3f, 20, 7, "s", "Kaiun pituus", 3),
            pf ("tone", "Sävy", 0, 1, 0.55f, "%", "Kirkkaus"),
            pf ("mod", "Modulaatio", 0, 1, 0.3f, "%", "Hännän huojunta"),
        };
        d.make = maker<kfx::Katedraali> ([] (kfx::Katedraali& a, double fs) { a.prepare (fs); a.setMix (1.0); },
            [] (kfx::Katedraali& a, const float* p, const Ctx& c) { a.setVector (p[0], p[1], p[2]); a.set (p[3], p[4], p[5], p[6]); a.setFreeze (c.freeze); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Tumma tähti
    {
        AlgoDef d; d.id = "tahti"; d.name = "Tumma tähti";
        d.desc = "Old Blood Noise Dark Star -henkinen: kaksi sävelsiirtoa kaiun eteen, iso pad-kaiku, murskain ja yhden nupin suodin. Pehmeä nostaa märän hitaasti.";
        d.freeze = true;
        d.params = {
            pi ("p1", "Sävel 1", -24, 24, -12, "Ensimmäinen sävelsiirto (puolisävelaskelin, 0 = siirtämätön)"),
            pi ("p2", "Sävel 2", -24, 24, 7, "Toinen sävelsiirto"),
            pf ("crush", "Murska", 0, 1, 0.3f, "%", "Näytetaajuus ja bitit alas"),
            pf ("filter", "Suodin", -1, 1, -0.3f, "", "Vasemmalle alipäästö, oikealle ylipäästö, keskellä ohi"),
            pf ("soft", "Pehmeä", 0, 1, 0.4f, "%", "Märkä nousee uudesta iskusta hitaasti (0–3 s)"),
            pf ("size", "Koko", 0, 1, 0.9f, "%", "Kaiun koko"),
            pf ("decay", "Decay", 0.3f, 20, 8, "s", "Kaiun pituus", 3),
            pf ("mod", "Modulaatio", 0, 1, 0.4f, "%", "Hännän huojunta"),
        };
        d.make = maker<kfx::TummaTahti> ([] (kfx::TummaTahti& a, double fs) { a.prepare (fs); a.setMix (1.0); },
            [] (kfx::TummaTahti& a, const float* p, const Ctx& c) { a.setPitch (p[0], p[1]); a.setDark (p[2], p[3], p[4]); a.set (p[5], p[6], p[7]); a.setFreeze (c.freeze); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Murska
    {
        AlgoDef d; d.id = "murska"; d.name = "Murska";
        d.desc = "Eventide MangledVerb -henkinen: kaiku säröön, särö kaiun sisällä (häntä paisuu ja puristuu) tai molemmat. Portti katkaisee hännän, kun soitto loppuu.";
        d.freeze = true;
        d.params = {
            pf ("drive", "Drive", 0, 1, 0.6f, "%", "Särön määrä"),
            pc ("place", "Paikka", "Jälkeen|Silmukassa|Molemmat", 0, "Jälkeen = kaiku säröön, Silmukassa = särö kaiun sisällä"),
            pf ("tone", "Sävy", 0, 1, 0.55f, "%", "Särön jälkeinen alipäästö"),
            pf ("gate", "Portti", 0, 1, 0, "%", "Häntä katkeaa, kun soitto hiljenee (0 = ohi)"),
            pf ("size", "Koko", 0, 1, 0.6f, "%", "Kaiun koko"),
            pf ("decay", "Decay", 0.3f, 20, 3, "s", "Kaiun pituus", 3),
            pf ("mod", "Modulaatio", 0, 1, 0.3f, "%", "Hännän huojunta"),
        };
        d.make = maker<kfx::Murska> ([] (kfx::Murska& a, double fs) { a.prepare (fs); a.setMix (1.0); },
            [] (kfx::Murska& a, const float* p, const Ctx& c) { a.setMangle (p[0], (int) p[1], p[2], p[3]); a.set (p[4], p[5], p[6]); a.setFreeze (c.freeze); });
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
    setMacroB (v, "turpoama", { { "rise", 3 }, { "size", 0.95f }, { "decay", 12 }, { "mod", 0.7f } });
    setMacroB (v, "kukinta", { { "size", 1.0f }, { "decay", 10 }, { "len", 1.0f }, { "fb", 1.0f }, { "bloom", 4 }, { "mod", 0.7f } });
    setMacroB (v, "kuoro", { { "motion", 1.0f }, { "rate", 0.6f }, { "dyn", 0.8f }, { "choir", 1.0f }, { "size", 1.0f }, { "decay", 12 } });
    setMacroB (v, "nonlin", { { "shape", 1 }, { "time", 900 }, { "dens", 1.0f }, { "width", 1.0f } });
    setMacroB (v, "katedraali", { { "vec", 1.0f }, { "amt", 1.0f }, { "drift", 0.8f }, { "size", 1.0f }, { "decay", 14 } });
    setMacroB (v, "tahti", { { "crush", 0.8f }, { "filter", -0.6f }, { "soft", 0.8f }, { "decay", 16 }, { "mod", 0.8f } });
    setMacroB (v, "murska", { { "drive", 1.0f }, { "place", 2 }, { "tone", 0.8f }, { "size", 0.9f }, { "decay", 8 } });
    return v;
}
} // namespace fxp
