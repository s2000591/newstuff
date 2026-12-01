#include "../Synth/SynthProcessor.h"
#include "PutkiDef.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    synp::SynthInfo info;
    info.def = synp::putkiDef();
    info.accent = 0xffd9a066;
    return new synp::SynthProcessor (std::move (info));
}
