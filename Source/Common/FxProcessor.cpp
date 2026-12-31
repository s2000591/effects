#include "FxProcessor.h"
#include "FxEditor.h"

namespace fxp
{
using namespace juce;

String formatValue (const PSpec& p, float v)
{
    const String u = p.unit;
    if (p.type == PType::Choice)
    {
        StringArray c; c.addTokens (String::fromUTF8 (p.choices.c_str()), "|", "");
        return c[jlimit (0, c.size() - 1, (int) std::lround (v))];
    }
    if (p.type == PType::Toggle) return v > 0.5f ? "päällä" : "pois";
    if (p.type == PType::Int) return String ((int) std::lround (v));
    const bool bip = p.min < 0;
    auto sgn = [&] (const String& s) { return (bip && v > 0.0005f ? "+" : "") + s; };
    if (u == "%") return sgn (String (std::lround (v * 100.0f))) + " %";
    if (u == "ms") return v < 1000.0f ? String (v, v < 10 ? 1 : 0) + " ms" : String (v * 0.001f, 2) + " s";
    if (u == "s") return String (v, v < 10 ? 2 : 1) + " s";
    if (u == "Hz") return v < 1000.0f ? String (v, v < 10 ? 2 : (v < 100 ? 1 : 0)) + " Hz" : String (v * 0.001f, 1) + " kHz";
    if (u == "x") return String::fromUTF8 ("×") + String (v, 2);
    if (u == "c") return String (v, 0) + " snt";
    if (u == "st") return String (v, 1) + " st";
    if (u == "/s") return String (v, 0) + " /s";
    return sgn (String (v, 2));
}

static String fmtDb (float v, int) { return (v > 0 ? "+" : "") + String (v, 1) + " dB"; }

AudioProcessorValueTreeState::ParameterLayout FxProcessor::makeLayout (const PluginInfo& info)
{
    AudioProcessorValueTreeState::ParameterLayout L;
    StringArray names;
    for (auto& d : info.defs) names.add (String::fromUTF8 (d.name.c_str()));
    if (names.size() > 1) L.add (std::make_unique<AudioParameterChoice> (ParameterID { "algo", 1 }, "Algoritmi", names, 0));

    auto pct = [] (float v, int) { return String (std::lround (v * 100.0f)) + " %"; };
    auto hz = [] (float v, int) { return v < 1000.0f ? String (v, 0) + " Hz" : String (v * 0.001f, 1) + " kHz"; };
    auto fl = [&] (const char* id, const char* name, NormalisableRange<float> r, float def, std::function<String (float, int)> f) {
        L.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, String::fromUTF8 (name), r, def,
                                                      AudioParameterFloatAttributes().withStringFromValueFunction (f)));
    };
    fl ("mix", "Mix", { 0.0f, 1.0f }, info.mixDefault, pct);
    if (info.predelay)
        fl ("pre", "Esiviive", { 0.0f, 250.0f, 0.0f, 1.0f }, 0.0f, [] (float v, int) { return String (v, 0) + " ms"; });
    { NormalisableRange<float> r (20.0f, 1000.0f); r.setSkewForCentre (120.0f); fl ("locut", "Matala leikkaus", r, 20.0f, hz); }
    { NormalisableRange<float> r (1000.0f, 20000.0f); r.setSkewForCentre (6000.0f); fl ("hicut", "Korkea leikkaus", r, 20000.0f, hz); }
    fl ("width", "Leveys", { 0.0f, 2.0f }, 1.0f, pct);
    fl ("duck", "Duckaus", { 0.0f, 1.0f }, 0.0f, pct);
    fl ("out", "Ulos", { -24.0f, 12.0f }, 0.0f, fmtDb);
    L.add (std::make_unique<AudioParameterBool> (ParameterID { "freeze", 1 }, String::fromUTF8 ("Jäädytys"), false));
    L.add (std::make_unique<AudioParameterBool> (ParameterID { "sync", 1 }, "Tahdistus", info.syncDefault));
    StringArray divs;
    for (auto& d : divisions()) divs.add (d.first);
    L.add (std::make_unique<AudioParameterChoice> (ParameterID { "div", 1 }, "Jako", divs, info.divDefault));
    if (info.macro)
    {
        fl ("macro", "Makro", { 0.0f, 1.0f }, info.macroDefault, pct);
        L.add (std::make_unique<AudioParameterBool> (ParameterID { "macroOn", 1 }, String::fromUTF8 ("Makro päällä"), info.macroOnDefault));
    }

    for (auto& d : info.defs)
        for (auto& p : d.params)
        {
            const String id = algoParamId (d, p);
            const String nm = String::fromUTF8 (d.name.c_str()) + ": " + String::fromUTF8 (p.name.c_str());
            switch (p.type)
            {
                case PType::Float:
                {
                    NormalisableRange<float> r (p.min, p.max);
                    if (p.centre > p.min && p.centre < p.max) r.setSkewForCentre (p.centre);
                    const PSpec copy = p;
                    L.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, nm, r, p.def,
                        AudioParameterFloatAttributes().withStringFromValueFunction ([copy] (float v, int) { return formatValue (copy, v); })));
                    break;
                }
                case PType::Int:
                    L.add (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, nm, (int) p.min, (int) p.max, (int) p.def));
                    break;
                case PType::Choice:
                {
                    StringArray c; c.addTokens (String::fromUTF8 (p.choices.c_str()), "|", "");
                    L.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, nm, c, (int) p.def));
                    break;
                }
                case PType::Toggle:
                    L.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, nm, p.def > 0.5f));
                    break;
            }
        }
    return L;
}

FxProcessor::FxProcessor (PluginInfo i)
    : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", AudioChannelSet::stereo(), true)),
      info (std::move (i)),
      apvts (*this, info.editor == PluginInfo::Editor::rain ? nullptr : &history, "PARAMS", makeLayout (info))
{
    engine.init (info.defs);
    if (info.defs.size() > 1) pAlgo = apvts.getRawParameterValue ("algo");
    for (auto& d : info.defs)
    {
        std::vector<std::atomic<float>*> v;
        for (auto& p : d.params) v.push_back (apvts.getRawParameterValue (algoParamId (d, p)));
        algoParams.push_back (v);
        snapA.push_back (macroSnapshot (d, false));
        snapB.push_back (macroSnapshot (d, true));
    }
}

bool FxProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    return out == AudioChannelSet::stereo() && (in == AudioChannelSet::stereo() || in == AudioChannelSet::mono());
}

void FxProcessor::prepareToPlay (double sampleRate, int)
{
    Globals g; g.algo = currentAlgo();
    engine.setGlobals (g);
    engine.prepare (sampleRate);
    safety.prepare (sampleRate);
    prepared = true;
}

void FxProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (! prepared || buffer.getNumChannels() < 2) return;
    if (getTotalNumInputChannels() == 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);

    Globals g;
    g.algo = jlimit (0, (int) info.defs.size() - 1, currentAlgo());
    g.mix = raw ("mix");
    g.preMs = info.predelay ? raw ("pre") : 0.0f;
    g.locut = raw ("locut"); g.hicut = raw ("hicut");
    g.width = raw ("width"); g.duck = raw ("duck"); g.outDb = raw ("out");
    g.freeze = raw ("freeze") > 0.5f; g.sync = raw ("sync") > 0.5f; g.div = (int) raw ("div");
    engine.setGlobals (g);
    const bool mOn = macroActive();
    // makro silotetaan blokin välein (~20 ms), ettei hyppy naksahda
    if (mOn) { const float m = macroValue(); macroS = macroS < 0 ? m : macroS + 0.25f * (m - macroS); if (std::abs (m - macroS) < 1e-4f) macroS = m; }
    SpinLock::ScopedTryLockType lock (snapLock);
    for (size_t a = 0; a < algoParams.size(); ++a)
    {
        auto& v = engine.values ((int) a);
        const auto& ps = info.defs[a].params;
        for (size_t k = 0; k < algoParams[a].size(); ++k)
        {
            v[k] = algoParams[a][k]->load();
            if (mOn && lock.isLocked() && snapA[a][k] != snapB[a][k]) v[k] = morphValue (ps[k], snapA[a][k], snapB[a][k], macroS);
        }
    }
    double bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto ppq = pos->getPpqPosition()) if (pos->getIsPlaying()) engine.position (*ppq);
        }

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    // Render up to each event so an attack never retunes samples earlier in the block.
    displayBpm.store(float(bpm > 0 ? bpm : 120.0),std::memory_order_relaxed);
    trace.begin(L,R,n);
    int cursor = 0;
    for (const auto meta : midi)
    {
        if (meta.numBytes > 3) continue;
        const auto m = meta.getMessage();
        if (! (m.isNoteOn() || m.isNoteOff() || m.isAllNotesOff() || m.isAllSoundOff())) continue;
        const int offset = jlimit (cursor, n, meta.samplePosition);
        if (offset > cursor) engine.process (L + cursor, R + cursor, offset - cursor, bpm);
        cursor = offset;
        if (m.isNoteOn()) engine.noteOn (m.getNoteNumber());
        else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber());
        else for (int k = 0; k < 128; ++k) engine.noteOff (k);
    }
    if (cursor < n) engine.process (L + cursor, R + cursor, n - cursor, bpm);
    trace.end(L,R);
    midi.clear();
    safety.process (L, R, n);
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, n);
}

void FxProcessor::resetAlgoToDefaults (int algo)
{
    if (! isPositiveAndBelow (algo, (int) info.defs.size())) return;
    const auto& d = info.defs[(size_t) algo];
    for (auto& p : d.params)
        if (auto* prm = apvts.getParameter (algoParamId (d, p)))
            prm->setValueNotifyingHost (prm->convertTo0to1 (p.def));
}

void FxProcessor::storeSnapshot (int algo, bool b)
{
    if (! isPositiveAndBelow (algo, (int) info.defs.size())) return;
    std::vector<float> v;
    for (auto* p : algoParams[(size_t) algo]) v.push_back (p->load());
    const SpinLock::ScopedLockType lock (snapLock);
    (b ? snapB : snapA)[(size_t) algo] = v;
}

void FxProcessor::recallSnapshot (int algo, bool b)
{
    if (! isPositiveAndBelow (algo, (int) info.defs.size())) return;
    std::vector<float> v;
    { const SpinLock::ScopedLockType lock (snapLock); v = (b ? snapB : snapA)[(size_t) algo]; }
    const auto& d = info.defs[(size_t) algo];
    for (size_t k = 0; k < d.params.size(); ++k)
        if (auto* prm = apvts.getParameter (algoParamId (d, d.params[k])))
            prm->setValueNotifyingHost (prm->convertTo0to1 (v[k]));
    if (auto* on = apvts.getParameter ("macroOn")) on->setValueNotifyingHost (0.0f);
}

void FxProcessor::factorySnapshots (int algo)
{
    if (! isPositiveAndBelow (algo, (int) info.defs.size())) return;
    const SpinLock::ScopedLockType lock (snapLock);
    snapA[(size_t) algo] = macroSnapshot (info.defs[(size_t) algo], false);
    snapB[(size_t) algo] = macroSnapshot (info.defs[(size_t) algo], true);
}

std::vector<bool> FxProcessor::macroMask (int algo) const
{
    std::vector<bool> m;
    if (! isPositiveAndBelow (algo, (int) info.defs.size())) return m;
    const SpinLock::ScopedLockType lock (snapLock);
    for (size_t k = 0; k < snapA[(size_t) algo].size(); ++k) m.push_back (snapA[(size_t) algo][k] != snapB[(size_t) algo][k]);
    return m;
}

float FxProcessor::effectiveValue (int algo, int k) const
{
    if (! isPositiveAndBelow (algo, (int) info.defs.size()) || ! isPositiveAndBelow (k, (int) algoParams[(size_t) algo].size())) return 0.0f;
    const float knob = algoParams[(size_t) algo][(size_t) k]->load();
    if (! macroActive()) return knob;
    const SpinLock::ScopedLockType lock (snapLock);
    const float a = snapA[(size_t) algo][(size_t) k], b = snapB[(size_t) algo][(size_t) k];
    return a != b ? morphValue (info.defs[(size_t) algo].params[(size_t) k], a, b, macroValue()) : knob;
}

AudioProcessorEditor* FxProcessor::createEditor() { return new FxEditor (*this); }

void FxProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<XmlElement> xml (state.createXml());
    xml->setAttribute ("version", JucePlugin_VersionString);
    if (info.macro)
    {
        // makron tilat parametrien id:illä (pysyvät, vaikka parametreja lisättäisiin)
        auto* mk = xml->createNewChildElement ("MAKRO");
        const SpinLock::ScopedLockType lock (snapLock);
        for (size_t a = 0; a < info.defs.size(); ++a)
            for (size_t k = 0; k < info.defs[a].params.size(); ++k)
            {
                const String id = algoParamId (info.defs[a], info.defs[a].params[k]);
                mk->setAttribute ("A_" + id, snapA[a][k]);
                mk->setAttribute ("B_" + id, snapB[a][k]);
            }
    }
    copyXmlToBinary (*xml, destData);
}

void FxProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml && xml->hasTagName (apvts.state.getType()))
    {
        auto* mk = xml->getChildByName ("MAKRO");
        const bool hadMacro = mk != nullptr;
        if (mk)
        {
            const SpinLock::ScopedLockType lock (snapLock);
            for (size_t a = 0; a < info.defs.size(); ++a)
                for (size_t k = 0; k < info.defs[a].params.size(); ++k)
                {
                    const String id = algoParamId (info.defs[a], info.defs[a].params[k]);
                    snapA[a][k] = (float) mk->getDoubleAttribute ("A_" + id, snapA[a][k]);
                    snapB[a][k] = (float) mk->getDoubleAttribute ("B_" + id, snapB[a][k]);
                }
            xml->removeChildElement (mk, true);
        }
        apvts.replaceState (ValueTree::fromXml (*xml));
        // projekti ajalta ennen makroa: makro pois, jotta se soi kuten tallennettaessa
        if (info.macro && ! hadMacro)
            if (auto* on = apvts.getParameter ("macroOn")) on->setValueNotifyingHost (0.0f);
    }
}
} // namespace fxp
