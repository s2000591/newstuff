#include "../Synth/SynthProcessor.h"
#include "SaunaDef.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    synp::SynthInfo info;
    info.def = synp::saunaDef();
    info.accent = 0xffd8734a;
    return new synp::SynthProcessor (std::move (info));
}
