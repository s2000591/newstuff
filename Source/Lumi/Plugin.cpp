#include "../Synth/SynthProcessor.h"
#include "LumiDef.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    synp::SynthInfo info;
    info.def = synp::lumiDef();
    info.accent = 0xffdfe9f2;
    return new synp::SynthProcessor (std::move (info));
}
