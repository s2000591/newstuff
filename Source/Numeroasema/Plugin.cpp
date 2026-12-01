#include "../Synth/SynthProcessor.h"
#include "NumeroasemaDef.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    synp::SynthInfo info;
    info.def = synp::numeroasemaDef();
    info.accent = 0xffcf5f5f;
    return new synp::SynthProcessor (std::move (info));
}
