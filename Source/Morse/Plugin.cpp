#include "../Synth/SynthProcessor.h"
#include "MorseDef.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    synp::SynthInfo info;
    info.def = synp::morseDef();
    info.accent = 0xff8fd18f;
    return new synp::SynthProcessor (std::move (info));
}
