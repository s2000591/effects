#include "../Common/FxProcessor.h"
#include "../Common/BankAlgos.h"

#ifndef FX_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    fxp::PluginInfo info;
    info.name = juce::String::fromUTF8("Keinu");
    info.defs = fxp::bankAlgos(1);
    info.accent = 0xff50d4bc;
    info.macro = true;
    info.mixDefault = 0.78f;
    return new fxp::FxProcessor(std::move(info));
}
#endif
