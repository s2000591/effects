#include "../Source/Common/BankAlgos.h"
#include "../Source/Takaisku/TakaiskuAlgos.h"
// Algoritmikerroksen testi ilman JUCEa: jokainen Kaiku-, Viive- ja Sadekone-algoritmi oletusarvoilla ja satunnaisilla
// parametreilla, algoritmin vaihto kesken soiton, tahdistus, jäädytys ja suoritinkuorma.
// g++ -std=c++17 -O2 -Ilib/kirjasto/include tests/AlgoTest.cpp -o algo_test && ./algo_test
#include <set>
#include <chrono>
#include <cstdio>
#include <random>
#include <string>
#include "../Source/Common/FxEngine.h"
#include "../Source/Kaiku/KaikuAlgos.h"
#include "../Source/Viive/ViiveAlgos.h"
#include "../Source/Sadekone/SadekoneAlgos.h"

using namespace fxp;
static int fails = 0;
static void check (bool ok, const std::string& what) { std::printf ("%s %s\n", ok ? "  ok  " : "  FAIL", what.c_str()); if (! ok) ++fails; }
static const double fs = 48000.0;
static const int B = 256;

struct Stats { bool finite = true; float peak = 0; double e = 0; long n = 0; };
static void acc (Stats& s, const float* l, const float* r, int n)
{
    for (int i = 0; i < n; ++i)
    {
        s.finite &= std::isfinite (l[i]) && std::isfinite (r[i]);
        s.peak = std::max (s.peak, std::max (std::abs (l[i]), std::abs (r[i])));
        s.e += (double) l[i] * l[i] + (double) r[i] * r[i]; s.n += 2;
    }
}
static double dbOf (const Stats& s) { return 10.0 * std::log10 (s.e / std::max (1L, s.n) + 1e-30); }

static void runSet (const char* plugin, const std::vector<AlgoDef>& defs)
{
    std::printf ("\n== %s: %zu algoritmia ==\n", plugin, defs.size());
    char b[300];
    std::mt19937 rng (7);
    std::normal_distribution<float> N (0.0f, 1.0f);
    std::uniform_real_distribution<float> U (0.0f, 1.0f);
    for (size_t a = 0; a < defs.size(); ++a)
    {
        const auto& d = defs[a];
        // parametrien järkevyys
        bool specOk = true;
        for (auto& p : d.params) specOk &= p.min < p.max && p.def >= p.min && p.def <= p.max && ! p.id.empty();
        FxEngine eng; eng.init (defs);
        Globals g; g.algo = (int) a; g.mix = 1.0f;
        eng.setGlobals (g); eng.prepare (fs);
        // 1) oletusarvot: 1 s kohinaa (−12 dBFS rms), sitten hiljaisuutta 3 s
        Stats sIn, sOn, sTail;
        std::vector<float> L (B), R (B);
        for (int blk = 0; blk < (int) (4 * fs / B); ++blk)
        {
            const bool on = blk * B < fs;
            for (int i = 0; i < B; ++i) { L[(size_t) i] = on ? 0.25f * N (rng) : 0.0f; R[(size_t) i] = on ? 0.25f * N (rng) : 0.0f; }
            if (on) acc (sIn, L.data(), R.data(), B);
            eng.process (L.data(), R.data(), B, 120.0);
            acc (on ? sOn : sTail, L.data(), R.data(), B);
        }
        const double rel = dbOf (sOn) - dbOf (sIn);
        std::snprintf (b, sizeof b, "%-15s oletus: äärellinen, märkä %+.1f dB tuloon nähden, huippu %.2f%s", d.name.c_str(), rel, std::max (sOn.peak, sTail.peak), specOk ? "" : " (PSpec virhe!)");
        check (specOk && sOn.finite && sTail.finite && rel > -24 && rel < 9 && std::max (sOn.peak, sTail.peak) < 2.0f, b);

        // 2) satunnaiset parametrit, kova tulo, jäädytys ja tahdistus päälle/pois
        Stats sR;
        for (int it = 0; it < 24; ++it)
        {
            auto& v = eng.values ((int) a);
            for (size_t k = 0; k < d.params.size(); ++k)
            {
                const auto& p = d.params[k];
                float x = p.min + U (rng) * (p.max - p.min);
                if (p.type != PType::Float) x = std::round (x);
                v[k] = x;
            }
            g.freeze = d.freeze && (it % 5 == 3);
            g.sync = d.timed && (it % 3 == 1);
            g.div = (int) (U (rng) * 15);
            g.width = 2.0f * U (rng); g.duck = U (rng); g.locut = 20 + 500 * U (rng); g.hicut = 2000 + 18000 * U (rng);
            g.preMs = 250 * U (rng);
            eng.setGlobals (g);
            for (int blk = 0; blk < (int) (0.4 * fs / B); ++blk)
            {
                for (int i = 0; i < B; ++i) { L[(size_t) i] = 0.7f * N (rng); R[(size_t) i] = 0.7f * N (rng); }
                eng.process (L.data(), R.data(), B, 60.0 + 120.0 * U (rng));
                acc (sR, L.data(), R.data(), B);
            }
        }
        std::snprintf (b, sizeof b, "%-15s satunnaiset parametrit: äärellinen, huippu %.2f", d.name.c_str(), sR.peak);
        check (sR.finite && sR.peak < 4.0f, b);
    }

    // 3) vaihto kesken soiton: kaikki algoritmit peräkkäin 0,25 s välein
    {
        FxEngine eng; eng.init (defs);
        Globals g; g.mix = 0.5f; eng.setGlobals (g); eng.prepare (fs);
        Stats s; std::vector<float> L (B), R (B);
        float maxJump = 0, prev = 0;
        for (int blk = 0; blk < (int) (0.25 * fs / B) * (int) defs.size() * 2; ++blk)
        {
            g.algo = (int) ((blk * B / (0.25 * fs))) % (int) defs.size();
            eng.setGlobals (g);
            for (int i = 0; i < B; ++i) { const float x = 0.2f * std::sin (2 * 3.14159265f * 220.0f * (blk * B + i) / (float) fs); L[(size_t) i] = x; R[(size_t) i] = x; }
            eng.process (L.data(), R.data(), B, 120.0);
            for (int i = 0; i < B; ++i) { maxJump = std::max (maxJump, std::abs (L[(size_t) i] - prev)); prev = L[(size_t) i]; }
            acc (s, L.data(), R.data(), B);
        }
        std::snprintf (b, sizeof b, "%s: algoritmin vaihto kesken soiton, äärellinen (suurin näyteaskel %.3f)", plugin, maxJump);
        check (s.finite && maxJump < 0.5f, b);
    }

    // 4) suoritinkuorma oletusarvoilla
    std::printf ("Suoritinkuorma (48 kHz, oletusarvot, sis. moottori):\n");
    for (size_t a = 0; a < defs.size(); ++a)
    {
        FxEngine eng; eng.init (defs);
        Globals g; g.algo = (int) a; g.mix = 0.5f; eng.setGlobals (g); eng.prepare (fs);
        std::vector<float> L (B), R (B);
        const int blocks = (int) (2.0 * fs / B);
        const auto t0 = std::chrono::steady_clock::now();
        for (int blk = 0; blk < blocks; ++blk)
        {
            for (int i = 0; i < B; ++i) { L[(size_t) i] = 0.2f * N (rng); R[(size_t) i] = 0.2f * N (rng); }
            eng.process (L.data(), R.data(), B, 120.0);
        }
        const double pct = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 2.0 * 100.0;
        std::printf ("  %-15s %5.2f %%\n", defs[a].name.c_str(), pct);
    }
}

int main()
{
    // makro: tehdastilat ja morffaus
    {
        std::printf ("\n== Makro ==\n");
        const auto d = sadekoneAlgos()[0];
        const auto sA = macroSnapshot (d, false), sB = macroSnapshot (d, true);
        int diff = 0; bool inRange = true;
        for (size_t k = 0; k < d.params.size(); ++k)
        {
            diff += sA[k] != sB[k];
            inRange &= sA[k] >= d.params[k].min && sA[k] <= d.params[k].max && sB[k] >= d.params[k].min && sB[k] <= d.params[k].max;
        }
        check (diff == 11 && inRange, "Sadekone: tehtaan A/B eroavat 11 säätimessä, kaikki rajoissa");
        const auto& hz = d.params[9];   // fhz: logaritminen
        check (std::abs (morphValue (hz, 900, 3600, 0.5f) - 1800) < 1, "morph: taajuus liukuu geometrisesti (900 -> 3600, puoliväli 1800)");
        check (morphValue (d.params[1], 3, 16, 0.5f) == 10, "morph: kokonaisluku pyöristyy (3 -> 16, puoliväli 10)");
        check (morphValue (d.params[2], 0, 7, 0.49f) == 0 && morphValue (d.params[2], 0, 7, 0.5f) == 7, "morph: valinta vaihtuu keskellä");
        // koko makroalue soi äärellisenä
        FxEngine e; e.init (sadekoneAlgos()); e.prepare (fs);
        std::mt19937 g (3); std::normal_distribution<float> N (0, 0.3f);
        std::vector<float> L (B), R (B);
        bool fin = true;
        for (int blk = 0; blk < 2000; ++blk)
        {
            const float m = (float) blk / 1999.0f;
            auto& v = e.values (0);
            for (size_t k = 0; k < v.size(); ++k) v[k] = sA[k] != sB[k] ? morphValue (d.params[k], sA[k], sB[k], m) : d.params[k].def;
            for (int i = 0; i < B; ++i) { L[(size_t) i] = N (g); R[(size_t) i] = N (g); }
            e.process (L.data(), R.data(), B, 120);
            for (int i = 0; i < B; ++i) fin &= std::isfinite (L[(size_t) i]) && std::abs (L[(size_t) i]) < 4;
        }
        check (fin, "Sadekone: makro 0 -> 1 kesken soiton, äärellinen");

        // kaikkien pluginien kaikki algoritmit: B:n id:t olemassa, arvot rajoissa, makro koko alueella äärellinen
        for (auto set : { kaikuAlgos(), viiveAlgos() })
        {
            FxEngine en; en.init (set); en.prepare (fs);
            for (size_t a = 0; a < set.size(); ++a)
            {
                const auto& dd = set[a];
                bool idsOk = true, rng = true; int nd = 0;
                for (auto& o : dd.macroB)
                {
                    bool found = false;
                    for (auto& p : dd.params) if (p.id == o.first) { found = true; rng &= o.second >= p.min && o.second <= p.max; }
                    idsOk &= found;
                }
                const auto a0 = macroSnapshot (dd, false), b0 = macroSnapshot (dd, true);
                for (size_t k = 0; k < a0.size(); ++k) nd += a0[k] != b0[k];
                Globals gl; gl.algo = (int) a; gl.mix = 0.5f; en.setGlobals (gl);
                bool f2 = true; float pk = 0;
                for (int blk = 0; blk < 700; ++blk)
                {
                    const float m = std::min (1.0f, blk / 500.0f);
                    auto& v = en.values ((int) a);
                    for (size_t k = 0; k < v.size(); ++k) v[k] = morphValue (dd.params[k], a0[k], b0[k], m);
                    for (int i = 0; i < B; ++i) { L[(size_t) i] = blk < 400 ? N (g) : 0.0f; R[(size_t) i] = L[(size_t) i]; }
                    en.process (L.data(), R.data(), B, 120);
                    for (int i = 0; i < B; ++i) { f2 &= std::isfinite (L[(size_t) i]) && std::isfinite (R[(size_t) i]); pk = std::max (pk, std::abs (L[(size_t) i])); }
                }
                char buf[200];
                std::snprintf (buf, sizeof buf, "makro %-16s B: %d säädintä, id:t %s, rajoissa %s, äärellinen (huippu %.2f)",
                               dd.name.c_str(), nd, idsOk ? "ok" : "VÄÄRIN", rng ? "ok" : "EI", pk);
                check (idsOk && rng && nd >= 3 && f2 && pk < 4.0f, buf);
            }
        }
    }
    for(const auto& bank : {bankAlgos(0),bankAlgos(1),bankAlgos(2),takaiskuAlgos()}) {
        std::set<std::string> ids;
        bool valid=true;
        for(const auto& d:bank){
            const auto a=macroSnapshot(d,false), b=macroSnapshot(d,true);
            valid &= a!=b;
            for(size_t k=0;k<a.size();++k) {
                auto& p=d.params[k];
                valid &= b[k]>=p.min && b[k]<=p.max && ids.insert(d.id+"_"+p.id).second;
            }
        }
        check(valid,bank.front().name+" ym. – A/B ja parametrien tunnukset");
        FxEngine e;
        e.init(bank);
        for(double rate:{44100.,48000.,96000.}) {
            e.prepare(rate);
            Globals gl;
            gl.mix=1;
            for(size_t a=0;a<bank.size();++a) {
                gl.algo=int(a);e.setGlobals(gl);e.noteOn(36+int(a));e.position(4.5);
                for(int block=0;block<50;++block) {
                    float l[197]{},r[197]{};
                    l[0]=r[0]=.3f;
                    if(block==12)e.noteOff(36+int(a));
                    e.process(l,r,197,122.);
                    for(int i=0;i<197;++i) valid &= std::isfinite(l[i]+r[i]);
                }
            }
        }
        check(valid,bank.front().name+" ym. – MIDI, 197 näytteen lohko ja näytetaajuuden vaihto");
    }
    runSet ("Kaiku", kaikuAlgos());
    runSet ("Viive", viiveAlgos());
    runSet ("Sadekone", sadekoneAlgos());
    runSet ("Takaisku", takaiskuAlgos());
    runSet ("Vari", bankAlgos(0));
    runSet ("Liike", bankAlgos(1));
    runSet ("Oudot", bankAlgos(2));
    std::printf (fails ? "\n%d testiä epäonnistui\n" : "\nKaikki testit ok\n", fails);
    return fails ? 1 : 0;
}
