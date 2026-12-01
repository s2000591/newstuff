#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "FxProcessor.h"
#include "ui/Tooltip.h"

namespace fxp
{
class FxLook : public juce::LookAndFeel_V4
{
public:
    explicit FxLook (juce::Colour accent);
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawGroupComponentOutline (juce::Graphics&, int w, int h, const juce::String& text,
                                    const juce::Justification&, juce::GroupComponent&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& t, juce::Point<int> p, juce::Rectangle<int> a) override
        { return kh::ui::tooltipBounds (t, p, a); }
    void drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) override { kh::ui::drawTooltip (*this, g, t, w, h); }
    juce::Colour accent;
};

class FxEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit FxEditor (FxProcessor&);
    ~FxEditor() override;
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
        juce::Component* main() const { return slider ? (juce::Component*) slider.get() : combo ? (juce::Component*) combo.get() : toggle ? (juce::Component*) toggle.get() : (juce::Component*) action.get(); }
    };
    std::unique_ptr<Ctrl> makeCtrl (const juce::String& pid, const PSpec& spec);
    void timerCallback() override;
    void buildAlgo (int algo);
    void step (int dir);
    int neededAlgoHeight (const AlgoDef& d) const;
    static bool isNote (const PSpec& p) { return p.type == PType::Toggle && p.style == PStyle::Step; }
    juce::Rectangle<int> visArea;
    std::vector<float> visBuf;
    int visKind = 0;

    FxProcessor& proc;
    FxLook look;
    juce::Label title, desc;
    juce::ComboBox algoBox, divBox;
    juce::TextButton prevBtn { juce::String::fromUTF8 ("◀") }, nextBtn { juce::String::fromUTF8 ("▶") }, resetBtn { "Oletukset" };
    juce::ToggleButton freezeBtn, syncBtn;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> algoAtt, divAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freezeAtt, syncAtt;
    juce::GroupComponent gGlobal, gAlgo;
    std::vector<std::unique_ptr<Ctrl>> globals, algoCtrls;
    juce::TooltipWindow tooltips { this, 500 };
    int shown = -1, algoAreaH = 200;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FxEditor)
};
} // namespace fxp
