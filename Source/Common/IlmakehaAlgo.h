#pragma once
// Ilmakehä (Electus Versio -henkinen) on molemmissa plugineissa: se ei ole aivan kaiku eikä aivan delay.
#include "AlgoCore.h"
#include "Delays.h"

namespace fxp
{
class IlmakehaAlgo : public Algo
{
public:
    void prepare (double fs) override { a.prepare (fs, 4.0); a.setMix (1.0); }
    void reset() override { a.reset(); }
    void apply (const float* v, const Ctx& c) override
    {
        double T;
        if (c.syncSeconds >= 0)
        {
            // tahdistettuna Koko = kellon kerroin/jakaja (2/1 … 1/2), kello = Jako
            const int i = (int) std::lround (v[0] * 8.0);
            T = c.syncSeconds / kfx::Ilmakeha::sizeRatio (i);
            while (T > 3.9) T *= 0.5;
        }
        else T = kfx::Ilmakeha::freeSeconds (v[0]);
        a.setSize (T);
        a.setDense (v[1]);
        a.setRegen (v[2]);
        a.setTone (v[3]);
        a.setLfo (v[4], v[5]);
        a.setMode ((int) v[6]);
        a.setStructure ((int) v[7]);
        a.setFreeze (c.freeze);
    }
    void process (float& l, float& r) override { a.process (l, r); }

private:
    kfx::Ilmakeha a;
};

inline AlgoDef ilmakehaDef()
{
    AlgoDef d;
    d.id = "ilma"; d.name = "Ilmakehä";
    d.desc = "Electus Versio -henkinen: ei aivan kaiku, ei aivan delay. Dense vie selkeistä kaiuista kaiuksi, Regen yli puolivälin = ikuinen häntä ja yli 3/4 duckaus. "
             "Tahdistettuna Koko on kellon kerroin (2/1 … 1/2) ja kello = Jako.";
    d.freeze = true; d.timed = true;
    d.params = {
        pf ("size", "Koko", 0, 1, 0.55f, "%", "Viiveaika: vasemmalla kampamaiset purskeet (4 ms), oikealla pitkät kaiut (2 s). Tahdistettuna kellon kerroin: 2/1, 7/4, 3/2, 5/4, 1/1, 7/8, 3/4, 5/8, 1/2"),
        pf ("dense", "Dense", 0, 1, 0.5f, "%", "Linjojen väli: 0 = selkeät kaiut, 1 = kaiut sumenevat kaiuksi"),
        pf ("regen", "Regen", 0, 1, 0.42f, "%", "Takaisinkytkentä. Puoliväliin asti kesyt hännät, sen yli 100 % (ikuinen, kehittyvä), yli 3/4 uusi tulo duckaa hännän"),
        pf ("tone", "Sävy", -1, 1, 0, "", "DJ-suodin silmukassa: vasemmalle alipäästö, oikealle ylipäästö, keskellä ohi"),
        pf ("speed", "Nopeus", 0.02f, 12, 0.4f, "Hz", "LFO:n nopeus", 0.6f),
        pf ("index", "Index", -1, 1, 0.15f, "", "LFO:n määrä linjoihin: vasemmalle satunnainen, oikealle sini, keskellä pois"),
        pc ("mode", "Tila", "LIM|DST|SHM", 0, "LIM = puhdas (rajoitin), DST = leikkuri säröttää hännän, SHM = oktaavi ylös takaisin silmukkaan"),
        pc ("struct", "Rakenne", "L|C|R", 1, "L = rinnakkaiset kammat (kaiut), C = kaikki linjat sekoittuvat (kaikumainen), R = ketju kanavalta toiselle"),
    };
    d.make = [] { return std::make_unique<IlmakehaAlgo>(); };
    return d;
}
} // namespace fxp
