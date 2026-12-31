#include "../Common/FxProcessor.h"
#include "SadekoneAlgos.h"

#ifndef FX_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    fxp::PluginInfo info;
    info.name = "Sadekone";
    info.editor = fxp::PluginInfo::Editor::rain;
    info.defs = fxp::sadekoneAlgos();
    info.predelay = false;
    info.syncDefault = true;
    info.divDefault = 13;      // 1/1: koko sade kestää tahdin
    info.mixDefault = 0.4f;
    info.macro = true;
    info.macroDefault = 0.3f;
    info.macroOnDefault = true;
    info.accent = 0xff4fc3c8; // sadevesi
    return new fxp::FxProcessor (std::move (info));
}
#endif
