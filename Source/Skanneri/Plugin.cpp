#include "../Synth/SynthProcessor.h"
#include "SkanneriDef.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    synp::SynthInfo info;
    info.def = synp::skanneriDef();
    info.accent = 0xff7ad6a0;
    return new synp::SynthProcessor (std::move (info));
}
