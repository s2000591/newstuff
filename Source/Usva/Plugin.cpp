#include "../Synth/SynthProcessor.h"
#include "UsvaDef.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    synp::SynthInfo info;
    info.def = synp::usvaDef();
    info.accent = 0xffb0b8c8; // usva;
    return new synp::SynthProcessor (std::move (info));
}
