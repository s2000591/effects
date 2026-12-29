#pragma once
// Efektimoottori (ei JUCEa): algoritmin vaihto häivyttäen, esiviive, märän suotimet, leveys, duckaus,
// kuiva/märkä-sekoitus ja ulostulotaso. Pluginin processBlock ja testit käyttävät tätä samaa.
#include <algorithm>
#include <cmath>
#include <vector>
#include "AlgoCore.h"
#include "Reverbs.h"

namespace fxp
{
struct Globals
{
    int algo = 0;
    float mix = 0.35f;        // 0..1
    float preMs = 0;          // esiviive märälle (0..250 ms)
    float locut = 20, hicut = 20000;
    float width = 1;          // 0..2
    float duck = 0;           // 0..1
    float outDb = 0;
    bool freeze = false, sync = false;
    int div = 9;              // divisions()-indeksi (1/4)
};

class FxEngine
{
public:
    void init (const std::vector<AlgoDef>& d)
    {
        defs = &d;
        algos.clear();
        for (auto& a : d) algos.push_back (a.make());
        vals.assign (d.size(), {});
        applied.assign (d.size(), {});
        for (size_t i = 0; i < d.size(); ++i)
            { applied[i].reserve (d[i].params.size()); for (auto& p : d[i].params) vals[i].push_back (p.def); }
    }
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        for (auto& a : algos) { a->prepare (fs); a->reset(); }
        for (auto& a : applied) a.clear();
        lastLo = lastHi = -1;
        for (auto& p : pre) p.allocate ((int) (0.26 * fs) + 16);
        fadeStep = 1.0f / (float) (0.02 * fs);
        envAtt = (float) (1.0 - std::exp (-1.0 / (0.003 * fs)));
        envRel = (float) std::exp (-1.0 / (0.3 * fs));
        smoothA = (float) (1.0 - std::exp (-1.0 / (0.02 * fs)));
        cur = pending = std::clamp (g.algo, 0, (int) algos.size() - 1);
        fade = 1.0f;
        reset();
        prepared = true;
    }
    void reset()
    {
        for (auto& p : pre) p.clear();
        for (int c = 0; c < 2; ++c) { hp[c].reset(); lp[c].reset(); }
        env = 0; duckG = 1;
        if (! algos.empty()) algos[(size_t) cur]->reset();
    }
    void setGlobals (const Globals& gl)
    {
        g = gl;
        pending = std::clamp (g.algo, 0, (int) algos.size() - 1);
    }
    std::vector<float>& values (int algo) { return vals[(size_t) algo]; }
    int current() const { return cur; }
    void noteOn (int n) { if (! algos.empty()) for (auto& a : algos) a->noteOn (n); }
    void noteOff (int n) { if (! algos.empty()) for (auto& a : algos) a->noteOff (n); }
    void position (double ppq) { for (auto& a : algos) a->position (ppq); }

    // käsittelee n näytettä paikallaan; bpm isännältä
    void process (float* L, float* R, int n, double bpm)
    {
        if (! prepared || algos.empty()) return;
        Ctx ctx;
        ctx.bpm = bpm > 0 ? bpm : 120.0;
        ctx.freeze = g.freeze;
        ctx.syncSeconds = g.sync ? 60.0 / ctx.bpm * divisions()[(size_t) std::clamp (g.div, 0, (int) divisions().size() - 1)].second : -1.0;
        applyIfChanged (cur, ctx);

        // suotimet ja tasot blokin välein
        const bool hpOn = g.locut > 21.0f, lpOn = g.hicut < 19500.0f;
        if (g.locut != lastLo) { for (auto& f : hp) f.set (g.locut, 0.707, fs); lastLo = g.locut; }
        if (g.hicut != lastHi) { for (auto& f : lp) f.set (g.hicut, 0.707, fs); lastHi = g.hicut; }
        const float mix = std::clamp (g.mix, 0.0f, 1.0f);
        const float dryT = std::min (1.0f, 2.0f * (1.0f - mix)), wetT = std::min (1.0f, 2.0f * mix);
        const float outT = std::pow (10.0f, g.outDb / 20.0f);
        const float widthT = std::clamp (g.width, 0.0f, 2.0f);
        const double preD = std::max (0.0, (double) g.preMs) * 0.001 * fs;

        for (int i = 0; i < n; ++i)
        {
            // algoritmin vaihto: häivytys alas, vaihto, häivytys ylös
            if (pending != cur)
            {
                fade -= fadeStep;
                if (fade <= 0.0f)
                {
                    fade = 0.0f;
                    algos[(size_t) cur]->reset();
                    cur = pending;
                    algos[(size_t) cur]->reset();
                    applied[(size_t) cur].clear();
                    applyIfChanged (cur, ctx);
                }
            }
            else if (fade < 1.0f) fade = std::min (1.0f, fade + fadeStep);

            dryG += smoothA * (dryT - dryG); wetG += smoothA * (wetT - wetG);
            outG += smoothA * (outT - outG); widthG += smoothA * (widthT - widthG);

            const float dl = L[i], dr = R[i];
            float wl = dl, wr = dr;
            if (preD >= 1.0)
            {
                pre[0].push (wl); pre[1].push (wr);
                wl = pre[0].getf (preD); wr = pre[1].getf (preD);
            }
            algos[(size_t) cur]->process (wl, wr);
            if (! std::isfinite (wl) || ! std::isfinite (wr)) { wl = wr = 0; algos[(size_t) cur]->reset(); }
            double bp, h;
            if (hpOn) { hp[0].tick (wl, bp, h); wl = (float) h; hp[1].tick (wr, bp, h); wr = (float) h; }
            if (lpOn) { wl = (float) lp[0].tick (wl, bp, h); wr = (float) lp[1].tick (wr, bp, h); }
            // leveys (M/S)
            const float m = 0.5f * (wl + wr), s = 0.5f * (wl - wr) * widthG;
            wl = m + s; wr = m - s;
            // duckaus: kuivan verho painaa märkää
            const float pk = std::max (std::abs (dl), std::abs (dr));
            env = pk > env ? env + envAtt * (pk - env) : env * envRel;
            const float duckT = 1.0f - 0.92f * g.duck * std::min (1.0f, env * 3.0f);
            duckG += smoothA * (duckT - duckG);
            const float w = wetG * fade * duckG;
            L[i] = outG * (dryG * dl + w * wl);
            R[i] = outG * (dryG * dr + w * wr);
        }
    }

private:
    void applyIfChanged (int a, const Ctx& ctx)
    {
        auto& v = vals[(size_t) a];
        auto& ap = applied[(size_t) a];
        const bool ctxChanged = ctx.syncSeconds != lastCtx.syncSeconds || ctx.freeze != lastCtx.freeze || ctx.bpm != lastCtx.bpm;
        if (ap.size() == v.size() && ! ctxChanged && std::equal (v.begin(), v.end(), ap.begin())) return;
        algos[(size_t) a]->apply (v.data(), ctx);
        ap = v;
        lastCtx = ctx;
    }

    const std::vector<AlgoDef>* defs = nullptr;
    std::vector<std::unique_ptr<Algo>> algos;
    std::vector<std::vector<float>> vals, applied;
    Globals g;
    Ctx lastCtx;
    double fs = 48000;
    int cur = 0, pending = 0;
    bool prepared = false;
    float fade = 1, fadeStep = 0.001f, env = 0, envAtt = 0.1f, envRel = 0.999f, smoothA = 0.001f;
    float dryG = 1, wetG = 0.5f, outG = 1, widthG = 1, duckG = 1, lastLo = -1, lastHi = -1;
    kfx::rv::Delay pre[2];
    kfx::Svf hp[2], lp[2];
};
} // namespace fxp
