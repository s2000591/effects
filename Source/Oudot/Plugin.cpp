#include "../Common/FxProcessor.h"
#include "../Common/BankAlgos.h"

#ifndef FX_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    fxp::PluginInfo info;
    info.name = juce::String::fromUTF8("Oudot");
    info.defs = fxp::bankAlgos(2);
    info.accent = 0xffb49cf5;
    info.macro = true;
    info.mixDefault = 0.35f;
    return new fxp::FxProcessor(std::move(info));
}
#endif
