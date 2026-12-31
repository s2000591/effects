#include "../Fx/FxProcessor.h"
#include "Collection.h"
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    auto product = fxp::collection(JucePlugin_Name);
    fxp::PluginInfo info;
    info.name = juce::String::fromUTF8(product.title);
    info.accent = product.accent;
    info.sidechain = product.sidechain;
    info.defs = std::move(product.defs);
    return new fxp::FxProcessor(std::move(info));
}
