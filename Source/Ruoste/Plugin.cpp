#include "../Synth/SynthProcessor.h"
#include "RuosteDef.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    synp::SynthInfo info;
    info.def = synp::ruosteDef();
    info.accent = 0xffb5652e;
    return new synp::SynthProcessor (std::move (info));
}
