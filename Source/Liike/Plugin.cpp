#include "../Fx/FxProcessor.h"
#include "LiikeAlgos.h"

#ifndef FX_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    fxp::PluginInfo info;
    info.name = "Liike";
    info.defs = fxp::liikeAlgos();
    info.syncDefault = false;
    info.mixDefault = 1.0f;
    info.accent = 0xff6fd08c; // vihreä
    return new fxp::FxProcessor (std::move (info));
}
#endif
