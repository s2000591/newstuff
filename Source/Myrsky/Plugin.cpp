#include "../Synth/SynthProcessor.h"
#include "MyrskyDef.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    synp::SynthInfo info;
    info.def = synp::myrskyDef();
    info.accent = 0xff6fa8dc;
    return new synp::SynthProcessor (std::move (info));
}
