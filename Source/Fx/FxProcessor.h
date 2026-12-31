#pragma once
#include "EffectTrace.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include "FxEngine.h"
#include "SafetyChain.h"

namespace fxp
{
struct PluginInfo
{
    juce::String name;           // Käyttöliittymän nimi
    std::vector<AlgoDef> defs;
    bool syncDefault = false;
    bool sidechain = false;      // valinnainen sivuketjuväylä
    float mixDefault = 1.0f;
    juce::uint32 accent = 0xff4fa3d9;
};

// parametrin id algoritmin parametrille
inline juce::String algoParamId (const AlgoDef& a, const PSpec& p) { return juce::String (a.id) + "_" + juce::String (p.id); }
juce::String formatValue (const PSpec& p, float v);

class FxProcessor : public juce::AudioProcessor, private juce::AsyncUpdater
{
public:
    kfx::EffectTrace trace;
    explicit FxProcessor (PluginInfo info);

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return info.name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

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
    // käyttöliittymän kuvaaja nykyisestä algoritmista (viestisäikeestä, vain luku)
    bool algoVisual (std::vector<float>& out) {
        const juce::ScopedTryLock guard (getCallbackLock());
        return guard.isLocked() && prepared && engine.current() == currentAlgo()
            && engine.algo (engine.current())->visual (out);
    }

    PluginInfo info;
    std::atomic<float> compensationDb { 0 };
    juce::UndoManager history;
    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout (const PluginInfo& info);
    static BusesProperties makeBuses (bool sidechain);
    void handleAsyncUpdate() override { setLatencySamples (latencyWanted.load()); }
    std::atomic<int> latencyWanted { 0 };
    int latencyReported = 0;
    float raw (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    FxEngine engine;
    juce::AudioBuffer<float> scBuf;
    void render (juce::AudioBuffer<float>&, juce::MidiBuffer&, bool bypass);
    kh::SafetyChain safety;
    std::vector<std::vector<std::atomic<float>*>> algoParams;
    std::atomic<float>* pAlgo = nullptr;
    bool prepared = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FxProcessor)
};
} // namespace fxp
