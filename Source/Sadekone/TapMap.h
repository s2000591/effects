#pragma once
#include "Delays.h"

namespace fxp
{
// Target values, before delay smoothing, master width, gain and feedback.
// Match the random stream in kfx::Sadekone::build, including its unused fifth draw.
struct TapMap
{
    using Values = std::array<float, 25>;
    struct Tap { double time, level, pan, hz, pitch; };
    std::array<Tap, 16> taps {};
    int count;
    double seconds;

    TapMap (const Values& p, double duration, double fs)
        : count (std::clamp ((int) p[1], 1, 16)), seconds (std::clamp (duration, .002, 10.0))
    {
        const int shape = (int) p[2];
        kfx::rv::Rng rng ((uint32_t) p[16] * 7919u + 17u);
        double pos[16] {};
        kfx::rytmiKuvio (shape, count, rng, pos);
        for (int i = 0; i < count; ++i)
        {
            const double x = count == 1 ? 1.0 : (double) i / (count - 1);
            const double jitter = rng.bi(), side = rng.bi(), colour = rng.bi(), note = rng.bi();
            (void) rng.bi();
            const double rnd = p[15];
            if (shape < 6 && i < count - 1)
                pos[i] = std::clamp (pos[i] + rnd * .5 / count * jitter, .002, 1.0);
            auto& t = taps[(size_t) i];
            t.time = std::clamp (pos[i] * seconds, 2.0 / fs, 10.0);
            t.level = (1 + p[3] * .93 * (p[3] < 0 ? x : x - 1)) * (1 - .85 * rnd * rng.uni());
            t.pan = std::clamp (p[4] * (i % 2 ? 1.0 : -1.0) * (.35 + .65 * x) + rnd * .6 * side, -1.0, 1.0);
            t.hz = std::clamp (p[9] * std::exp2 (3.0 * p[11] * (2*x - 1) + rnd * 1.5 * colour), 25.0, .45 * fs);
            t.pitch = std::clamp (p[12] + p[13] * x + (p[12] || p[13] ? rnd * 2 * note : 0), -24.0, 24.0);
        }
    }
};
}
