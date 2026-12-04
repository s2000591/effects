#include "../Common/FxProcessor.h"
#include "KaikuAlgos.h"

#ifndef FX_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    fxp::PluginInfo info;
    info.name = "Kaiku";
    info.defs = fxp::kaikuAlgos();
    info.predelay = true;
    info.syncDefault = false;
    info.mixDefault = 0.3f;
    info.accent = 0xff4fa3d9; // sininen
    info.macro = true;         // makro pois päältä oletuksena: nupit toimivat kuten ennen
    return new fxp::FxProcessor (std::move (info));
}
#endif
