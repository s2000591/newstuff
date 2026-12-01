#include "../Synth/SynthProcessor.h"
#include "KorvaDef.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    synp::SynthInfo info;
    info.def = synp::korvaDef();
    info.accent = 0xffe07ab8;
    return new synp::SynthProcessor (std::move (info));
}
