#include "../Synth/SynthProcessor.h"
#include "PulsariDef.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    synp::SynthInfo info;
    info.def = synp::pulsariDef();
    info.accent = 0xfff0c040; // pulsari;
    return new synp::SynthProcessor (std::move (info));
}
