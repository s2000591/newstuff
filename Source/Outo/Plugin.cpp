#include "../Fx/FxProcessor.h"
#include "OutoAlgos.h"

#ifndef FX_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    fxp::PluginInfo info;
    info.name = "Outo";
    info.defs = fxp::outoAlgos();
    info.syncDefault = false;
    info.sidechain = true;
    info.mixDefault = 1.0f;
    info.accent = 0xffc678dd; // violetti
    return new fxp::FxProcessor (std::move (info));
}
#endif
