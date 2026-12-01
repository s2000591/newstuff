#pragma once
// Snapshot-työkalun syntikkaosa (kehitysapu)
#define NS_HAS_SYNTH_SNAPSHOTS 1
#include "SynthProcessor.h"
#include "../Synths.h"

template <class SaveFn>
static void snapshotSynths (const juce::File& dir, SaveFn save)
{
    for (auto& def : synp::allSynths())
    {
        synp::SynthInfo info; info.def = def;
        synp::SynthProcessor p (std::move (info));
        p.prepareToPlay (48000, 512);
        juce::AudioBuffer<float> buf (2, 512);
        for (int k = 0; k < 100; ++k)
        {
            juce::MidiBuffer mb;
            if (k == 0) for (int n : { 48, 55, 60, 63 }) mb.addEvent (juce::MidiMessage::noteOn (1, n, 0.8f), 0);
            buf.clear();
            p.processBlock (buf, mb);
        }
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        save (*ed, dir.getChildFile (juce::String::fromUTF8 (def.name.c_str()) + ".png"));
    }
}
