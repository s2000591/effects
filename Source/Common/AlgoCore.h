#pragma once
// Algoritmikerros (ei JUCEa): jokainen kaiku/delay on Algo, jonka parametrit kuvataan PSpec-listalla.
// Pluginit rakentavat näistä parametrinsa ja käyttöliittymänsä automaattisesti, joten uuden algoritmin
// lisääminen = yksi AlgoDef (ks. Kaiku/KaikuAlgos.h ja Viive/ViiveAlgos.h).
//
// Parametri-id:t ovat pysyviä: "<algoritmi>_<parametri>". Uudet algoritmit ja parametrit lisätään aina
// listojen loppuun, jotta tallennetut projektit aukeavat ennallaan.
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace fxp
{
enum class PType { Float, Int, Choice, Toggle };
enum class PStyle { Knob, Fader, Small };   // Fader = pystyliuku (esim. Aikakoneen hanat), Small = pieni nuppi faderin alla

struct PSpec
{
    std::string id, name;
    PType type = PType::Float;
    float min = 0, max = 1, def = 0.5f;
    float centre = 0;          // > 0: nupin keskikohta (logaritminen tuntuma), 0 = lineaarinen
    std::string unit;          // "ms", "s", "Hz", "%" (0..1 näytetään prosentteina), "st", "x", ""
    std::string choices;       // Choice: "A|B|C"
    std::string tip;
    PStyle style = PStyle::Knob;
};

struct Ctx
{
    double bpm = 120.0;
    double syncSeconds = -1.0;  // >= 0: tahdistus päällä, aika = tämä (Jako × isku)
    bool freeze = false;
};

class Algo
{
public:
    virtual ~Algo() = default;
    virtual void prepare (double fs) = 0;
    virtual void reset() = 0;
    virtual void apply (const float* v, const Ctx& c) = 0;   // v = parametrit PSpec-järjestyksessä
    virtual void process (float& l, float& r) = 0;           // palauttaa pelkän märän
    virtual void noteOn (int) {}
    virtual void noteOff (int) {}
    virtual void position (double) {}
};

struct AlgoDef
{
    std::string id, name, desc;
    std::vector<PSpec> params;
    bool freeze = false;   // tukee jäädytystä
    bool timed = false;    // käyttää tahdistusta (Jako)
    bool notes = false;    // ottaa MIDI-säveliä
    std::function<std::unique_ptr<Algo>()> make;
    // makron tehdastilat A ja B: poikkeamat oletuksista (parametrin id, arvo). Tyhjä = oletus
    std::vector<std::pair<std::string, float>> macroA, macroB;
};

// makron tehdastila B algoritmille id (A = oletukset): "kesystä villiin"
inline void setMacroB (std::vector<AlgoDef>& v, const char* id, std::vector<std::pair<std::string, float>> b)
{
    for (auto& d : v) if (d.id == id) d.macroB = std::move (b);
}

// makron tila (A tai B) täysiksi arvoiksi PSpec-järjestyksessä
inline std::vector<float> macroSnapshot (const AlgoDef& d, bool b)
{
    std::vector<float> v;
    for (auto& p : d.params) v.push_back (p.def);
    for (auto& o : (b ? d.macroB : d.macroA))
        for (size_t k = 0; k < d.params.size(); ++k)
            if (d.params[k].id == o.first) v[k] = o.second;
    return v;
}

// arvo A:n ja B:n välillä (m 0..1): taajuudet ja ajat (logaritminen nuppi) liukuvat geometrisesti, kokonaisluvut
// pyöristetään, valinnat ja kytkimet vaihtuvat keskikohdassa
inline float morphValue (const PSpec& p, float a, float b, float m)
{
    if (p.type == PType::Choice || p.type == PType::Toggle) return m < 0.5f ? a : b;
    if (p.type == PType::Int) return std::round (a + (b - a) * m);
    if (p.centre > 0 && p.min > 0 && a > 0 && b > 0) return a * std::pow (b / a, m);
    return a + (b - a) * m;
}

// --- apurit PSpec-listoihin -------------------------------------------------
inline PSpec pf (const char* id, const char* name, float mn, float mx, float def, const char* unit, const char* tip, float centre = 0)
{
    PSpec p; p.id = id; p.name = name; p.type = PType::Float; p.min = mn; p.max = mx; p.def = def; p.unit = unit; p.tip = tip; p.centre = centre; return p;
}
inline PSpec pi (const char* id, const char* name, int mn, int mx, int def, const char* tip)
{
    PSpec p; p.id = id; p.name = name; p.type = PType::Int; p.min = (float) mn; p.max = (float) mx; p.def = (float) def; p.tip = tip; return p;
}
inline PSpec pc (const char* id, const char* name, const char* choices, int def, const char* tip)
{
    PSpec p; p.id = id; p.name = name; p.type = PType::Choice; p.choices = choices; p.min = 0; p.def = (float) def; p.tip = tip;
    int n = 1; for (const char* c = choices; *c; ++c) if (*c == '|') ++n;
    p.max = (float) (n - 1);
    return p;
}
inline PSpec pt (const char* id, const char* name, bool def, const char* tip)
{
    PSpec p; p.id = id; p.name = name; p.type = PType::Toggle; p.min = 0; p.max = 1; p.def = def ? 1.0f : 0.0f; p.tip = tip; return p;
}
inline PSpec styled (PSpec p, PStyle s) { p.style = s; return p; }

// sävelluokkamaski kahdestatoista Toggle-parametrista alkaen indeksistä i0
inline uint16_t noteMask (const float* v, int i0)
{
    uint16_t m = 0;
    for (int i = 0; i < 12; ++i) if (v[i0 + i] > 0.5f) m |= (uint16_t) (1u << i);
    return m;
}
inline void addNoteParams (std::vector<PSpec>& ps, uint16_t defMask)
{
    static const char* nm[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "H" };
    for (int i = 0; i < 12; ++i)
    {
        PSpec p = pt ((std::string ("n") + std::to_string (i)).c_str(), nm[i], (defMask >> i) & 1, "Sävelluokka mukaan (MIDI-sävelet lisätään näiden päälle)");
        ps.push_back (p);
    }
}

// Tahdistuksen jaot (iskuina)
inline const std::vector<std::pair<const char*, double>>& divisions()
{
    static const std::vector<std::pair<const char*, double>> d = {
        { "1/64", 0.0625 }, { "1/32", 0.125 }, { "1/16T", 1.0 / 6.0 }, { "1/16", 0.25 }, { "1/16.", 0.375 },
        { "1/8T", 1.0 / 3.0 }, { "1/8", 0.5 }, { "1/8.", 0.75 }, { "1/4T", 2.0 / 3.0 }, { "1/4", 1.0 },
        { "1/4.", 1.5 }, { "1/2", 2.0 }, { "1/2.", 3.0 }, { "1/1", 4.0 }, { "2/1", 8.0 } };
    return d;
}
inline std::string divisionChoices()
{
    std::string s;
    for (size_t i = 0; i < divisions().size(); ++i) { if (i) s += "|"; s += divisions()[i].first; }
    return s;
}

// aika: tahdistettuna Jako, muuten oma nuppi (ms)
inline double timeSec (const Ctx& c, float ms) { return c.syncSeconds >= 0 ? c.syncSeconds : ms * 0.001; }
} // namespace fxp
