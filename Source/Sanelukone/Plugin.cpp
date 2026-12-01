#include "../Synth/SynthProcessor.h"
#include "SanelukoneDef.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    synp::SynthInfo info;
    info.def = synp::sanelukoneDef();
    info.accent = 0xffc0a878;
    return new synp::SynthProcessor (std::move (info));
}
