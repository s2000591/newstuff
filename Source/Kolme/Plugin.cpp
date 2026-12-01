#include "../Synth/SynthProcessor.h"
#include "KolmeDef.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    synp::SynthInfo info;
    info.def = synp::kolmeDef();
    info.accent = 0xffa88cf0;
    return new synp::SynthProcessor (std::move (info));
}
