#pragma once
#include "EffectTrace.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include "FxEngine.h"
#include "SafetyChain.h"

namespace fxp
{
struct PluginInfo
{
    enum class Editor { standard, rain };
    juce::String name;           // "Kaiku" / "Viive"
    std::vector<AlgoDef> defs;
    bool predelay = false;       // Esiviive-nuppi (kaiut)
    bool syncDefault = false;
    int divDefault = 9;          // divisions()-indeksi (9 = 1/4)
    bool macro = false;          // makro: A/B-tilojen morffaus
    float macroDefault = 0.0f;   // makronupin oletus
    bool macroOnDefault = false; // makro päällä oletuksena
    float mixDefault = 0.3f;
    juce::uint32 accent = 0xff4fa3d9;
    Editor editor = Editor::standard;
};

// parametrin id algoritmin parametrille
inline juce::String algoParamId (const AlgoDef& a, const PSpec& p) { return juce::String (a.id) + "_" + juce::String (p.id); }
juce::String formatValue (const PSpec& p, float v);

class FxProcessor : public juce::AudioProcessor
{
public:
    kfx::EffectTrace trace;
    explicit FxProcessor (PluginInfo info);

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return info.name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    const PluginInfo& getInfo() const { return info; }
    int currentAlgo() const { return pAlgo ? (int) pAlgo->load() : 0; }
    void resetAlgoToDefaults (int algo);

    // --- makro (vain kun info.macro) ---
    // A ja B ovat tallennettuja tiloja. Makro liu'uttaa niitä säätimiä, joissa A ja B eroavat; muut toimivat normaalisti.
    void storeSnapshot (int algo, bool b);    // nykyiset nupit -> A tai B
    void recallSnapshot (int algo, bool b);   // A tai B -> nupit (ja makro pois, jotta muokkaus kuuluu)
    void factorySnapshots (int algo);         // tehtaan A ja B takaisin
    std::vector<bool> macroMask (int algo) const;
    float effectiveValue (int algo, int k) const;   // mitä säädin oikeasti soi (makron kanssa)
    bool macroActive() const { return info.macro && raw ("macroOn") > 0.5f; }
    float macroValue() const { return info.macro ? raw ("macro") : 0.0f; }

    std::atomic<float> displayBpm { 120.f };
    PluginInfo info;
    juce::UndoManager history;
    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout (const PluginInfo& info);
    float raw (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    std::vector<std::vector<float>> snapA, snapB;
    mutable juce::SpinLock snapLock;
    float macroS = -1.0f;
    FxEngine engine;
    kh::SafetyChain safety;
    std::vector<std::vector<std::atomic<float>*>> algoParams;
    std::atomic<float>* pAlgo = nullptr;
    bool prepared = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FxProcessor)
};
} // namespace fxp
