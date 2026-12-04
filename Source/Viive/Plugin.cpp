#include "../Common/FxProcessor.h"
#include "ViiveAlgos.h"

#ifndef FX_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    fxp::PluginInfo info;
    info.name = "Viive";
    info.defs = fxp::viiveAlgos();
    info.predelay = false;
    info.syncDefault = true;
    info.mixDefault = 0.35f;
    info.accent = 0xffe8893a; // oranssi
    info.macro = true;         // makro pois päältä oletuksena: nupit toimivat kuten ennen
    return new fxp::FxProcessor (std::move (info));
}
#endif
