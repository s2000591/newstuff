#include "../Synth/SynthProcessor.h"
#include "VoimalaDef.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    synp::SynthInfo info;
    info.def = synp::voimalaDef();
    info.accent = 0xfff2e35b;
    return new synp::SynthProcessor (std::move (info));
}
