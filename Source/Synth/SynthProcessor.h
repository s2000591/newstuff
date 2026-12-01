#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "SynthCore.h"
#include "SafetyChain.h"

namespace synp
{
struct SynthInfo
{
    SynthDef def;
    juce::uint32 accent = 0xffe8893a;
};

class SynthProcessor : public juce::AudioProcessor
{
public:
    explicit SynthProcessor (SynthInfo info);

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return juce::String::fromUTF8 (info.def.name.c_str()); }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return juce::jmax (1, (int) info.def.presets.size()); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    const SynthInfo& getInfo() const { return info; }
    void resetToDefaults();
    bool engineVisual (std::vector<float>& out) const { return engine && engine->visual (out); }
    void setText (const juce::String& t) { { const juce::SpinLock::ScopedLockType sl (textLock); text = t; } textDirty = true; }
    juce::String getText() const { const juce::SpinLock::ScopedLockType sl (textLock); return text; }

    SynthInfo info;
    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout (const SynthInfo& info);
    static BusesProperties makeBuses (bool audioIn);

    std::unique_ptr<Engine> engine;
    kh::SafetyChain safety;
    std::vector<std::atomic<float>*> prm;
    std::vector<float> vals, applied;
    std::unordered_map<std::string, int> idx;
    int currentPreset = 0;
    bool prepared = false;
    juce::String text;
    mutable juce::SpinLock textLock;
    std::atomic<bool> textDirty { true };
    std::string textBuf;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthProcessor)
};
} // namespace synp
