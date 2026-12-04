// Makrodemo (kehitysapu, ei JUCEa): melodia algoritmin läpi, makro 0 -> 1 (16 s) ja takaisin (4 s).
// g++ -std=c++17 -O2 -I. -Ilib/kirjasto/include tools/MacroDemo.cpp -o macro_demo
// ./macro_demo <kaiku|viive|sadekone> <algoritmin id> <ulos.wav>     esim. ./macro_demo viive kasetti kasetti.wav
#include "Source/Common/FxEngine.h"
#include "Source/Kaiku/KaikuAlgos.h"
#include "Source/Viive/ViiveAlgos.h"
#include "Source/Sadekone/SadekoneAlgos.h"
#include <cstdio>
#include <cstring>
using namespace fxp;
int main (int argc, char** argv)
{
    const char* plug = argc > 1 ? argv[1] : "sadekone";
    const std::string id = argc > 2 ? argv[2] : "sade";
    const char* out = argc > 3 ? argv[3] : "makro.wav";
    const double fs = 48000;
    auto defs = ! std::strcmp (plug, "kaiku") ? kaikuAlgos() : ! std::strcmp (plug, "viive") ? viiveAlgos() : sadekoneAlgos();
    int ai = -1;
    for (size_t i = 0; i < defs.size(); ++i) if (defs[i].id == id) ai = (int) i;
    if (ai < 0) { std::fprintf (stderr, "ei algoritmia %s\n", id.c_str()); return 1; }
    const auto& d = defs[(size_t) ai];
    const auto A = macroSnapshot (d, false), B = macroSnapshot (d, true);
    FxEngine e; e.init (defs);
    Globals g; g.algo = ai; g.mix = 0.55f; g.sync = ! std::strcmp (plug, "sadekone"); g.div = 13; e.setGlobals (g); e.prepare (fs);
    const double secs = 24; const int n = (int) (secs * fs), blk = 256;
    std::vector<float> L ((size_t) n), R ((size_t) n);
    const int notes[8] = { 69, 72, 76, 74, 72, 79, 76, 81 };
    for (int i = 0; i < n; ++i)
    {
        const double t = i / fs; if (t > 21) continue;
        const int k = (int) (t / 0.25); const double tt = t - k * 0.25;
        const double f = 440 * std::pow (2.0, (notes[k % 8] - 69 - (k / 16 % 2 ? 5 : 0)) / 12.0);
        double v = std::sin (2 * M_PI * f * tt) * std::exp (-tt / 0.08) * std::min (1.0, tt / 0.002);
        if (k % 4 == 3) v = 0;
        L[(size_t) i] = R[(size_t) i] = (float) (0.3 * v);
    }
    for (int i = 0; i < n; i += blk)
    {
        const double t = i / fs, m = t < 16 ? t / 16 : std::max (0.0, 1 - (t - 16) / 4.0);
        auto& v = e.values (ai);
        for (size_t k = 0; k < v.size(); ++k) v[k] = A[k] != B[k] ? morphValue (d.params[k], A[k], B[k], (float) m) : d.params[k].def;
        e.process (&L[(size_t) i], &R[(size_t) i], std::min (blk, n - i), 120);
    }
    float pk = 0; for (int i = 0; i < n; ++i) pk = std::max (pk, std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i])));
    const float nm = 0.8f / pk;
    FILE* f = std::fopen (out, "wb"); if (! f) return 1;
    auto w32 = [&] (uint32_t x) { std::fwrite (&x, 4, 1, f); }; auto w16 = [&] (uint16_t x) { std::fwrite (&x, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); w32 (36 + (uint32_t) n * 4); std::fwrite ("WAVEfmt ", 1, 8, f);
    w32 (16); w16 (1); w16 (2); w32 (48000); w32 (192000); w16 (4); w16 (16); std::fwrite ("data", 1, 4, f); w32 ((uint32_t) n * 4);
    for (int i = 0; i < n; ++i) for (float s : { L[(size_t) i], R[(size_t) i] }) w16 ((uint16_t) (int16_t) std::lround (std::clamp (s * nm, -1.f, 1.f) * 32767));
    std::fclose (f);
    std::printf ("%s %s -> %s\n", plug, d.name.c_str(), out);
    return 0;
}
