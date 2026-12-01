#include "../Synth/SynthProcessor.h"
#include "KuplaDef.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    synp::SynthInfo info;
    info.def = synp::kuplaDef();
    info.accent = 0xff4fc3d9; // vesi
    return new synp::SynthProcessor (std::move (info));
}
