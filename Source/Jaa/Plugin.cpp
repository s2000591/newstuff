#include "../Synth/SynthProcessor.h"
#include "JaaDef.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    synp::SynthInfo info;
    info.def = synp::jaaDef();
    info.accent = 0xff9fe3ff; // jää;
    return new synp::SynthProcessor (std::move (info));
}
