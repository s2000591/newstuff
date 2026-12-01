#include "../Synth/SynthProcessor.h"
#include "PuhujaDef.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    synp::SynthInfo info;
    info.def = synp::puhujaDef();
    info.accent = 0xff55c2d0;
    return new synp::SynthProcessor (std::move (info));
}
