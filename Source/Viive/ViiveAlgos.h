#pragma once
// Viive-pluginin algoritmit. Järjestys ja id:t ovat pysyviä: uudet aina loppuun.
#include "../Common/IlmakehaAlgo.h"
#include "../Common/LambdaAlgo.h"
#include "Delays.h"

namespace fxp
{
inline std::vector<AlgoDef> viiveAlgos()
{
    std::vector<AlgoDef> v;
    const char* timeTip = "Viiveaika. Kun Tahdistus on päällä, aika tulee Jaosta ja tämä nuppi ei vaikuta";
    // ------------------------------------------------------------------ Perusviive
    {
        AlgoDef d; d.id = "perus"; d.name = "Perusviive";
        d.desc = "Siisti stereo- ja ping-pong-delay: suotimet ja lämpö feedbackissa, modulaatio ja aikaliuku (sävel taipuu kuin nauhalla).";
        d.freeze = true; d.timed = true;
        d.params = {
            pf ("time", "Aika", 1, 4000, 375, "ms", timeTip, 400),
            pf ("ratio", "R-suhde", 0.25f, 2, 1.0f, "x", "Oikean kanavan aika suhteessa vasempaan (1 = sama, 1,5 = pisteellinen tuntuma)", 1.0f),
            pf ("fb", "Feedback", 0, 1.1f, 0.4f, "%", "Toistojen määrä. Yli 100 % kasvaa (lämpö ja leikkuri pitävät rajoissa)"),
            pc ("mode", "Tila", "Stereo|Ping-pong|Ristiin", 0, "Stereo = kanavat erikseen, Ping-pong = toistot vuorotellen, Ristiin = toistot sekoittuvat kanavien välillä"),
            pf ("hp", "HP", 20, 2000, 60, "Hz", "Feedbackin ylipäästö (kertautuu joka kierroksella)", 200),
            pf ("lp", "LP", 500, 20000, 9000, "Hz", "Feedbackin alipäästö (kertautuu joka kierroksella)", 4000),
            pf ("mod", "Modulaatio", 0, 1, 0.1f, "%", "Lukukohdan huojunta (enintään ~4 ms)"),
            pf ("rate", "Nopeus", 0.05f, 8, 0.6f, "Hz", "Huojunnan nopeus", 1.0f),
            pf ("warm", "Lämpö", 0, 1, 0.2f, "%", "Pehmeä saturaatio feedbackissa"),
            pf ("glide", "Liuku", 0, 1, 0.12f, "s", "Ajan muutoksen liuku. 0 = hyppää ristiinhäivyttäen (ei sävelen taipumista)", 0.15f),
        };
        d.make = maker<kfx::Perusviive> ([] (kfx::Perusviive& a, double fs) { a.prepare (fs, 4.0); },
            [] (kfx::Perusviive& a, const float* p, const Ctx& c) {
                a.set (timeSec (c, p[0]), p[1], p[2], 1.0); a.setMode ((int) p[3]); a.setFilters (p[4], p[5]);
                a.setMod (p[6], p[7]); a.setWarmth (p[8]); a.setGlide (p[9]); a.setFreeze (c.freeze); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Diffuusioviive
    {
        AlgoDef d; d.id = "diffuusio"; d.name = "Diffuusioviive";
        d.desc = "Toistot kulkevat allpass-ketjun läpi ja sumenevat joka kierroksella, kunnes delaysta tulee kaiku. Diffuusion yläpäässä jo ensimmäinen toisto on pilvi.";
        d.freeze = true; d.timed = true;
        d.params = {
            pf ("time", "Aika", 5, 4000, 400, "ms", timeTip, 400),
            pf ("fb", "Feedback", 0, 1.05f, 0.55f, "%", "Toistojen määrä"),
            pf ("diff", "Diffuusio", 0, 1, 0.6f, "%", "Kuinka paljon jokainen kierros sumentaa"),
            pf ("dsize", "Diff. koko", 0, 1, 0.4f, "%", "Diffuusoreiden pituus 3–60 ms: pieni = tiheä, iso = rakeinen"),
            pf ("mod", "Modulaatio", 0, 1, 0.3f, "%", "Diffuusoreiden huojunta"),
            pf ("tone", "Sävy", 0, 1, 0.7f, "%", "Feedbackin alipäästö 1–18 kHz"),
            pt ("pp", "Ping-pong", false, "Toistot vuorotellen vasemmalle ja oikealle"),
        };
        d.make = maker<kfx::Diffuusioviive> ([] (kfx::Diffuusioviive& a, double fs) { a.prepare (fs, 4.0); },
            [] (kfx::Diffuusioviive& a, const float* p, const Ctx& c) {
                a.set (timeSec (c, p[0]), p[1], p[2], 1.0); a.setDiffuser (p[3], p[4]); a.setTone (p[5]);
                a.setPingPong (p[6] > 0.5f); a.setFreeze (c.freeze); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Aikakone
    {
        AlgoDef d; d.id = "aikakone"; d.name = "Aikakone";
        d.desc = "Tap-O-Matic / Time Machine -henkinen 8 hanan delay: hanoille omat tasot ja balanssit, Spread kasaa hanat alkuun tai loppuun. "
                 "Feedback ~100 % = sound on sound, yli = kaaos ja blur. Ajan muutos siirtää hanoja ristiinhäivyttäen.";
        d.freeze = true; d.timed = true;
        d.params = {
            pf ("time", "Aika", 1, 8000, 1000, "ms", "Pisimmän hanan (8) aika. Tahdistettuna Jako", 800),
            pf ("spread", "Spread", -1, 1, 0, "", "Hanojen paikat: keskellä tasavälein, vasemmalle kasautuvat nykyhetkeen, oikealle pisimmän ajan päähän"),
            pf ("fb", "Feedback", 0, 1.25f, 0.35f, "%", "~90–100 % = sound on sound (ei häviä eikä kasva), yli = kaoottinen ja blur"),
            pc ("fbsrc", "FB-lähde", "Kaikki hanat|Hana 8", 0, "Feedback kaikista hanoista (tasoineen) tai vain hanasta 8"),
            pf ("hp", "HP", 20, 2000, 20, "Hz", "Ylipäästö (20 Hz = ohi)", 200),
            pf ("lp", "LP", 500, 20000, 20000, "Hz", "Alipäästö (20 kHz = ohi)", 4000),
            pf ("res", "Reso", 0, 1, 0, "%", "Suodinten resonanssi (yhteinen)"),
            pc ("fpos", "Suodin", "Feedback|Tulo", 0, "Feedback: ensimmäinen kierros soi suodattamattomana. Tulo: kaikki suodattuu"),
            styled (pf ("dry", "Kuiva", 0, 1, 0.0f, "%", "Kuivan \"hana 0\":n taso (yleinen Mix lisää kuivaa erikseen)"), PStyle::Fader),
            styled (pf ("t1", "1", 0, 1, 0.8f, "%", "Hanan 1 taso"), PStyle::Fader),
            styled (pf ("t2", "2", 0, 1, 0.0f, "%", "Hanan 2 taso"), PStyle::Fader),
            styled (pf ("t3", "3", 0, 1, 0.6f, "%", "Hanan 3 taso"), PStyle::Fader),
            styled (pf ("t4", "4", 0, 1, 0.0f, "%", "Hanan 4 taso"), PStyle::Fader),
            styled (pf ("t5", "5", 0, 1, 0.45f, "%", "Hanan 5 taso"), PStyle::Fader),
            styled (pf ("t6", "6", 0, 1, 0.0f, "%", "Hanan 6 taso"), PStyle::Fader),
            styled (pf ("t7", "7", 0, 1, 0.3f, "%", "Hanan 7 taso"), PStyle::Fader),
            styled (pf ("t8", "8", 0, 1, 0.2f, "%", "Hanan 8 taso"), PStyle::Fader),
            styled (pf ("bd", "Bal", -1, 1, 0, "", "Kuivan balanssi"), PStyle::Small),
            styled (pf ("b1", "Bal", -1, 1, -0.5f, "", "Hanan 1 balanssi (mono-tulolla panorointi)"), PStyle::Small),
            styled (pf ("b2", "Bal", -1, 1, 0.5f, "", "Hanan 2 balanssi"), PStyle::Small),
            styled (pf ("b3", "Bal", -1, 1, 0.5f, "", "Hanan 3 balanssi"), PStyle::Small),
            styled (pf ("b4", "Bal", -1, 1, -0.5f, "", "Hanan 4 balanssi"), PStyle::Small),
            styled (pf ("b5", "Bal", -1, 1, -0.5f, "", "Hanan 5 balanssi"), PStyle::Small),
            styled (pf ("b6", "Bal", -1, 1, 0.5f, "", "Hanan 6 balanssi"), PStyle::Small),
            styled (pf ("b7", "Bal", -1, 1, 0.5f, "", "Hanan 7 balanssi"), PStyle::Small),
            styled (pf ("b8", "Bal", -1, 1, 0.0f, "", "Hanan 8 balanssi"), PStyle::Small),
        };
        d.make = maker<kfx::Aikakone> ([] (kfx::Aikakone& a, double fs) { a.prepare (fs, 8.0); },
            [] (kfx::Aikakone& a, const float* p, const Ctx& c) {
                a.setTime (std::min (8.0, timeSec (c, p[0]))); a.setSpread (p[1]); a.setFeedback (p[2]); a.setFeedbackSource ((int) p[3]);
                a.setFilters (p[4], p[5], p[6], (int) p[7]);
                a.setDry (p[8], p[17]);
                for (int i = 0; i < 8; ++i) a.setTap (i, p[9 + i], p[18 + i]);
                a.setFreeze (c.freeze); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Ilmakehä
    v.push_back (ilmakehaDef());
    // ------------------------------------------------------------------ Luotain
    {
        AlgoDef d; d.id = "luotain"; d.name = "Luotain";
        d.desc = "Nautilus-henkinen viiveverkko: 4 linjaa kanavaa kohti, Sensors, Dispersal, Reversal, viive- ja feedback-tilat, Chroma ja jäädytys (beat repeat).";
        d.freeze = true; d.timed = true;
        d.params = {
            pf ("time", "Aika", 10, 10000, 375, "ms", timeTip, 500),
            pf ("sens", "Sensors", 0, 1, 0.3f, "%", "Aktiiviset linjaparit 1–4"),
            pf ("disp", "Dispersal", 0, 1, 0.2f, "%", "Linjojen välit: linja i soi ajassa t·(1 + i·d)"),
            pf ("rev", "Reversal", 0, 1, 0.0f, "%", "Takaperin soivien linjojen määrä (0–8)"),
            pf ("fb", "Feedback", 0, 1, 0.5f, "%", "Toistojen määrä"),
            pc ("dmode", "Viivetila", "Fade|Doppler|Shimmer|De-Shimmer", 0, "Fade = ajan muutos häivyttäen, Doppler = sävel taipuu, Shimmer/De-Shimmer = toistot nousevat/laskevat"),
            pi ("shst", "Väli", 1, 12, 12, "Shimmerin väli puolisävelaskelina"),
            pc ("fmode", "FB-tila", "Normal|Ping Pong|Cascade|Adrift", 0, "Feedbackin reititys"),
            pc ("chroma", "Chroma", "Absorptio|Kuohu|Taittuminen|Pulssi|Toimintahäiriö|SOS", 0, "Efekti feedbackissa: LP4, HP4, bittimurska, saturaatio, taittaja, raju särö"),
            pf ("cdepth", "Chroma syv.", 0, 1, 0.2f, "%", "Chroman määrä"),
        };
        d.make = maker<kfx::Luotain> ([] (kfx::Luotain& a, double fs) { a.prepare (fs, 10.0); a.setMix (1.0); },
            [] (kfx::Luotain& a, const float* p, const Ctx& c) {
                a.setTime (std::min (10.0, timeSec (c, p[0]))); a.setSensors (p[1]); a.setDispersal (p[2]); a.setReversal (p[3]);
                a.setFeedback (p[4]); a.setDelayMode ((int) p[5]); a.setShimmerInterval ((int) p[6]); a.setFeedbackMode ((int) p[7]);
                a.setChroma ((int) p[8], p[9]); a.setMix (1.0); a.setFreeze (c.freeze); },
            [] (kfx::Luotain& a) { a.purge(); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Spektriviive
    {
        AlgoDef d; d.id = "spektri"; d.name = "Spektriviive";
        d.desc = "Jokaisella taajuuskaistalla oma viive: kallistus (diskantit tai bassot myöhemmin), hajonta, sävelsiirto feedbackissa ja spektrin jäädytys. Lyhin aika ~21 ms.";
        d.freeze = true; d.timed = true;
        d.params = {
            pf ("time", "Aika", 25, 4000, 400, "ms", timeTip, 400),
            pf ("fb", "Feedback", 0, 1, 0.5f, "%", "Kaistakohtainen feedback"),
            pf ("tilt", "Kallistus", -1, 1, 0.3f, "", "+ = diskantit myöhemmin, − = bassot myöhemmin"),
            pf ("scat", "Hajonta", 0, 1, 0.2f, "%", "Satunnainen kaistakohtainen hajonta (sirisevä)"),
            pf ("damp", "Vaimennus", 0, 1, 0.3f, "%", "Feedback heikkenee kohti diskantteja"),
            pi ("shift", "Siirto", -12, 12, 0, "Feedback siirtää spektriä (puolisävelaskelta): spiraali"),
        };
        d.make = maker<kfx::Spektriviive> ([] (kfx::Spektriviive& a, double fs) { a.prepare (fs, 4.0); },
            [] (kfx::Spektriviive& a, const float* p, const Ctx& c) {
                a.set (std::min (4.0, timeSec (c, p[0])), p[1], 1.0); a.setTilt (p[2]); a.setScatter (p[3]); a.setDamp (p[4]);
                a.setShift (p[5]); a.setFreeze (c.freeze); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Rakeviive
    {
        AlgoDef d; d.id = "rake"; d.name = "Rakeviive";
        d.desc = "Granulaarinen delay: grainit luetaan viiveen ympäriltä. Sävel ja hajonta (myös kvantisoitu oktaaveihin ja kvintteihin), spray, takaperin ja jäädytys.";
        d.freeze = true; d.timed = true;
        d.params = {
            pf ("time", "Aika", 10, 6000, 400, "ms", timeTip, 500),
            pf ("gsize", "Koko", 10, 500, 120, "ms", "Grainin pituus", 100),
            pf ("dens", "Tiheys", 1, 100, 20, "/s", "Graineja sekunnissa", 15),
            pf ("fb", "Feedback", 0, 1, 0.4f, "%", "Feedback pilveen"),
            pi ("pitch", "Sävel", -24, 24, 0, "Grainien sävelsiirto (puolisävelaskelta)"),
            pf ("pspread", "Hajonta", 0, 24, 0, "st", "Sävelen satunnainen hajonta"),
            pt ("quant", "Kvantisoi", false, "Hajonta valitsee välit −12, −5, 0, 7, 12, 19"),
            pf ("spray", "Spray", 0, 1, 0.2f, "%", "Lukukohdan satunnaisuus"),
            pf ("rev", "Takaperin", 0, 1, 0.0f, "%", "Takaperin soivien grainien todennäköisyys"),
            pf ("width", "Leveys", 0, 1, 0.5f, "%", "Grainien satunnainen panorointi"),
        };
        d.make = maker<kfx::Rakeviive> ([] (kfx::Rakeviive& a, double fs) { a.prepare (fs, 6.0); },
            [] (kfx::Rakeviive& a, const float* p, const Ctx& c) {
                a.set (std::min (6.0, timeSec (c, p[0])), p[1] * 0.001, p[2], p[3], 1.0); a.setPitch (p[4], p[5], p[6] > 0.5f);
                a.setSpray (p[7]); a.setReverse (p[8]); a.setWidth (p[9]); a.setFreeze (c.freeze); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Kasetti
    {
        AlgoDef d; d.id = "kasetti"; d.name = "Kasetti";
        d.desc = "Nauhakaiku: wow, flutter, kuluminen, kohina, saturaatio, katkot ja kolme lukupäätä. Itseoskilloi, kun feedback yli 100 %.";
        d.timed = true;
        d.params = {
            pf ("time", "Aika", 20, 4000, 350, "ms", timeTip, 400),
            pf ("fb", "Feedback", 0, 1.1f, 0.5f, "%", "Toistojen määrä (yli 100 % itseoskilloi)"),
            pf ("wow", "Wow", 0, 1, 0.25f, "%", "Hidas huojunta"),
            pf ("flut", "Flutter", 0, 1, 0.2f, "%", "Nopea värinä"),
            pf ("age", "Kuluminen", 0, 1, 0.3f, "%", "Kaista kapenee, basso ohenee, wow epäsäännöllistyy"),
            pf ("hiss", "Kohina", 0, 1, 0.15f, "%", "Nauhakohina"),
            pf ("sat", "Saturaatio", 0, 1, 0.3f, "%", "Nauhan saturaatio"),
            pf ("drop", "Katkot", 0, 1, 0.0f, "%", "Satunnaiset katkot"),
            pc ("heads", "Lukupäät", "1|2|1+2|3|1+3|2+3|1+2+3", 3, "Lukupäät ajoissa 1/3, 2/3 ja 1 × aika"),
        };
        d.make = maker<kfx::Kasetti> ([] (kfx::Kasetti& a, double fs) { a.prepare (fs, 4.0); },
            [] (kfx::Kasetti& a, const float* p, const Ctx& c) {
                a.set (std::min (4.0, timeSec (c, p[0])), p[1], 1.0); a.setTape (p[2], p[3], p[4], p[5], p[6], p[7]); a.setHeads ((int) p[8] + 1); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Bbd
    {
        AlgoDef d; d.id = "bbd"; d.name = "BBD";
        d.desc = "Oikeasti kellotettu bucket brigade: pitkillä ajoilla kello laskee, kaista kapenee ja ilman anti-aliasia signaali laskostuu. Kompanderi hengittää.";
        d.timed = true;
        d.params = {
            pf ("time", "Aika", 5, 1000, 300, "ms", timeTip, 200),
            pf ("fb", "Feedback", 0, 1.05f, 0.45f, "%", "Toistojen määrä"),
            pc ("stages", "Asteet", "512|1024|2048|4096", 2, "Asteiden määrä: kello = asteet / (2 · aika)"),
            pf ("aa", "Anti-alias", 0, 1, 1.0f, "%", "1 = suotimet kellon puolikkaassa (aito laite), 0 = laskostuu"),
            pf ("mdep", "Modulaatio", 0, 1, 0.1f, "%", "Kellon modulaatio (vibrato/kuoro)"),
            pf ("mrate", "Nopeus", 0.05f, 8, 0.6f, "Hz", "Modulaation nopeus", 1.0f),
            pf ("noise", "Kohina", 0, 1, 0.3f, "%", "Kohina"),
            pf ("comp", "Kompanderi", 0, 1, 0.7f, "%", "NE570-tyylinen 2:1-kompanderi"),
        };
        d.make = maker<kfx::Bbd> ([] (kfx::Bbd& a, double fs) { a.prepare (fs); },
            [] (kfx::Bbd& a, const float* p, const Ctx& c) {
                a.setStages ((int) p[2]); a.set (timeSec (c, p[0]), p[1], 1.0); a.setAntiAlias (p[3]); a.setMod (p[4], p[5]); a.setColor (p[6], p[7]); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Digiviive
    {
        AlgoDef d; d.id = "digi"; d.name = "Digiviive";
        d.desc = "Varhainen digitaalinen delay: sisäinen näytetaajuus ja bitit, aliasointi (peilikuvat), kiinteä muisti, μ-law, bittivirheet ja glitch-hypyt.";
        d.timed = true;
        d.params = {
            pf ("time", "Aika", 10, 4000, 300, "ms", timeTip, 400),
            pf ("fb", "Feedback", 0, 1.05f, 0.45f, "%", "Toistojen määrä"),
            pf ("rate", "Taajuus", 1000, 48000, 16000, "Hz", "Sisäinen näytetaajuus", 12000),
            pf ("bits", "Bitit", 4, 16, 12, "", "Bittisyvyys"),
            pt ("mu", "μ-law", false, "μ-law-kompandointi (8-bittisen puhelimen sävy)"),
            pf ("alias", "Aliasointi", 0, 1, 0.3f, "%", "0 = suodatettu (tumma), 1 = paljas laskostuminen ja peilikuvat"),
            pf ("mem", "Muisti", 0, 4, 0, "s", "Kiinteä muisti (0 = rajaton). Pitkä aika laskee näytetaajuutta kuten vanhoissa laitteissa"),
            pf ("glitch", "Glitch", 0, 1, 0.0f, "%", "Lyhyet toistot ja hypyt lukukohdassa"),
            pf ("berr", "Bittivirheet", 0, 1, 0.0f, "%", "Satunnaiset käännetyt bitit"),
        };
        d.make = maker<kfx::Digiviive> ([] (kfx::Digiviive& a, double fs) { a.prepare (fs, 4.0); },
            [] (kfx::Digiviive& a, const float* p, const Ctx& c) {
                a.set (timeSec (c, p[0]), p[1], 1.0); a.setRate (p[2]); a.setBits (p[3]); a.setMuLaw (p[4] > 0.5f);
                a.setAlias (p[5]); a.setMemory (p[6]); a.setErrors (p[7], p[8]); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Sointuviive
    {
        AlgoDef d; d.id = "sointu"; d.name = "Sointuviive";
        d.desc = "Feedback kulkee valittujen sävelten moodien läpi: jokainen toisto kiteytyy sointua kohti. MIDI-sävelet lisätään valittujen päälle.";
        d.freeze = true; d.timed = true; d.notes = true;
        d.params = {
            pf ("time", "Aika", 20, 4000, 375, "ms", timeTip, 400),
            pf ("fb", "Feedback", 0, 1, 0.7f, "%", "Toistojen määrä"),
            pf ("kide", "Kide", 0, 1, 0.8f, "%", "Kuinka suuri osa feedbackista kulkee moodien läpi (0 = tavallinen delay)"),
            pf ("width", "Nuotin lev.", 2, 200, 15, "c", "Moodien kaista senteissä", 20),
            pf ("damp", "Vaimennus", 0, 1, 0.3f, "%", "Diskanttien vaimennus"),
        };
        addNoteParams (d.params, 0x211); // A, C, E
        d.make = maker<kfx::Sointuviive> ([] (kfx::Sointuviive& a, double fs) { a.prepare (fs, 4.0); },
            [] (kfx::Sointuviive& a, const float* p, const Ctx& c) {
                a.set (timeSec (c, p[0]), p[1], p[2], 1.0); a.setWidth (p[3]); a.setDamp (p[4]); a.setNotes (noteMask (p, 5)); a.setFreeze (c.freeze); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Parviviive
    {
        AlgoDef d; d.id = "parvi"; d.name = "Parviviive";
        d.desc = "2–32 iskua, joiden voimakkuus seuraa tekstuuria ja ajoitus kaarta (pomppiva pallo). Parvi saa iskut ajelehtimaan (surina, kuoro).";
        d.timed = true;
        d.params = {
            pf ("time", "Aika", 50, 4000, 1000, "ms", "Koko kuvion pituus. Tahdistettuna Jako", 1000),
            pi ("taps", "Iskuja", 2, 32, 12, "Iskujen määrä"),
            pf ("fb", "Feedback", 0, 1, 0.3f, "%", "Koko kuvio toistuu"),
            pc ("tex", "Tekstuuri", "Hajoava|Portti|Pulssi|Turpoaminen|Käänteinen|Sirpaleet|Aalto", 0, "Iskujen voimakkuuden muoto"),
            pf ("curve", "Kaari", -1, 1, 0, "", "Ajoitus: 0 = tasaväli, + = kiihtyy (pomppiva pallo), − = hidastuu"),
            pf ("scat", "Hajonta", 0, 1, 0, "%", "Satunnainen ajoitus"),
            pf ("width", "Leveys", 0, 1, 0.5f, "%", "Satunnainen panorointi"),
            pf ("swd", "Parvi", 0, 1, 0, "%", "Iskut ajelehtivat omia polkujaan"),
            pf ("sws", "Parven nop.", 0, 1, 0.5f, "%", "Ajelehtimisen nopeus"),
            pf ("tone", "Sävy", 0, 1, 0.7f, "%", "Toistojen alipäästö"),
        };
        d.make = maker<kfx::Parviviive> ([] (kfx::Parviviive& a, double fs) { a.prepare (fs, 4.0); },
            [] (kfx::Parviviive& a, const float* p, const Ctx& c) {
                a.set (std::min (4.0, timeSec (c, p[0])), (int) p[1], p[2], 1.0); a.setTexture ((int) p[3]); a.setCurve (p[4]);
                a.setScatter (p[5]); a.setWidth (p[6]); a.setSwarm (p[7], p[8]); a.setTone (p[9]); });
        v.push_back (d);
    }
    // makron tehdastilat: A = oletukset, B = sama delay villinä (feedback, modulaatio ja omat erikoisuudet täysillä)
    setMacroB (v, "perus", { { "fb", 0.85f }, { "mode", 1 }, { "lp", 4000 }, { "mod", 0.5f }, { "warm", 0.6f } });
    setMacroB (v, "diffuusio", { { "fb", 0.9f }, { "diff", 0.95f }, { "dsize", 0.8f }, { "mod", 0.7f }, { "pp", 1 } });
    setMacroB (v, "aikakone", { { "fb", 1.0f }, { "lp", 5000 }, { "res", 0.4f }, { "t2", 0.5f }, { "t4", 0.5f }, { "t6", 0.4f } });
    setMacroB (v, "ilma", { { "size", 0.85f }, { "dense", 0.9f }, { "regen", 0.62f }, { "speed", 2 }, { "index", 0.6f }, { "mode", 2 } });
    setMacroB (v, "luotain", { { "sens", 0.9f }, { "disp", 0.7f }, { "rev", 0.5f }, { "fb", 0.8f }, { "dmode", 2 }, { "cdepth", 0.5f } });
    setMacroB (v, "spektri", { { "fb", 0.85f }, { "tilt", 0.9f }, { "scat", 0.8f }, { "shift", 7 } });
    setMacroB (v, "rake", { { "dens", 60 }, { "fb", 0.7f }, { "pspread", 12 }, { "spray", 0.8f }, { "rev", 0.5f }, { "width", 1.0f } });
    setMacroB (v, "kasetti", { { "fb", 0.95f }, { "wow", 0.7f }, { "flut", 0.5f }, { "age", 0.8f }, { "sat", 0.7f }, { "drop", 0.3f } });
    setMacroB (v, "bbd", { { "fb", 0.95f }, { "aa", 0.2f }, { "mdep", 0.6f }, { "noise", 0.6f } });
    setMacroB (v, "digi", { { "fb", 0.85f }, { "rate", 6000 }, { "bits", 6 }, { "alias", 0.9f }, { "glitch", 0.5f }, { "berr", 0.3f } });
    setMacroB (v, "sointu", { { "fb", 0.95f }, { "kide", 1.0f }, { "damp", 0.1f } });
    setMacroB (v, "parvi", { { "taps", 28 }, { "fb", 0.6f }, { "curve", 0.8f }, { "scat", 0.7f }, { "width", 1.0f }, { "swd", 0.7f } });
    return v;
}
} // namespace fxp
