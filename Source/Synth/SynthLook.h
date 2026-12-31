#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "ui/Tooltip.h"

namespace synp
{
class SynthLook : public juce::LookAndFeel_V4
{
public:
    explicit SynthLook (juce::Colour accent);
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

juce::String formatValue (const PSpec&, float);
}
