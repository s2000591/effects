#include "../Common/FxProcessor.h"
#include "TakaiskuAlgos.h"

#ifndef FX_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    fxp::PluginInfo info;
    info.name = juce::String::fromUTF8("Takaisku");
    info.defs = fxp::takaiskuAlgos();
    info.accent = 0xfff1bd61;
    info.macro = true;
    info.mixDefault = 0.4f;
    return new fxp::FxProcessor(std::move(info));
}
#endif
