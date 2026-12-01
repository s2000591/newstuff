#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "SynthProcessor.h"
#include "../Fx/FxEditor.h"

namespace synp
{
class SynthEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SynthEditor (SynthProcessor&);
    ~SynthEditor() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

private:
    struct Ctrl
    {
        PSpec spec;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::ComboBox> combo;
        std::unique_ptr<juce::ToggleButton> toggle;
        std::unique_ptr<juce::TextButton> action;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> cAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bAtt;
    };
    struct Group { std::unique_ptr<juce::GroupComponent> box; std::vector<std::unique_ptr<Ctrl>> ctrls; juce::Rectangle<int> area; };
    std::unique_ptr<Ctrl> makeCtrl (const PSpec& spec);
    void timerCallback() override;
    void layoutGroups (int width, bool apply, int& totalH);
    void stepPreset (int dir);

    SynthProcessor& proc;
    fxp::FxLook look;
    juce::Label title, desc;
    juce::TextEditor textBox;
    juce::Label textLabel;
    juce::ComboBox presetBox;
    juce::TextButton prevBtn { juce::String::fromUTF8 ("◀") }, nextBtn { juce::String::fromUTF8 ("▶") }, resetBtn { "Oletukset" };
    std::vector<Group> groups;
    juce::TooltipWindow tooltips { this, 500 };
    juce::Rectangle<int> visArea;
    std::vector<float> visBuf;
    int lastPreset = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthEditor)
};
} // namespace synp
