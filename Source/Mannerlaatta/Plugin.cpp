#include "../Synth/SynthProcessor.h"
#include "MannerlaattaDef.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    synp::SynthInfo info;
    info.def = synp::mannerlaattaDef();
    info.accent = 0xffc49a6c;
    return new synp::SynthProcessor (std::move (info));
}
