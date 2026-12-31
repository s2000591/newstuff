#include "SynthLook.h"

namespace synp
{
using namespace juce;

namespace
{
const Colour bg (0xff15161a), panel (0xff212329), edge (0xff383b42), ink (0xffece6d6), dim (0xff8c877c);
}

// ---------------------------------------------------------------------------
SynthLook::SynthLook (Colour acc) : accent (acc)
{
    setColour (Slider::textBoxTextColourId, ink);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Slider::rotarySliderFillColourId, accent);
    setColour (Slider::trackColourId, accent);
    setColour (Label::textColourId, ink);
    setColour (ComboBox::backgroundColourId, panel);
    setColour (ComboBox::outlineColourId, edge);
    setColour (ComboBox::textColourId, ink);
    setColour (ComboBox::arrowColourId, accent);
    setColour (PopupMenu::backgroundColourId, panel);
    setColour (PopupMenu::textColourId, ink);
    setColour (PopupMenu::highlightedBackgroundColourId, accent.withAlpha (0.3f));
    setColour (PopupMenu::highlightedTextColourId, ink);
    setColour (TextButton::buttonColourId, panel);
    setColour (TextButton::textColourOffId, ink);
    setColour (TextButton::textColourOnId, ink);
    setColour (ToggleButton::tickColourId, accent);
    setColour (GroupComponent::textColourId, accent);
    setColour (TooltipWindow::backgroundColourId, panel.brighter (0.1f));
    setColour (TooltipWindow::textColourId, ink);
    setColour (TooltipWindow::outlineColourId, ink.withAlpha (0.4f));
}

void SynthLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const auto b = Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = start + pos * (end - start);
    const Colour acc = s.findColour (Slider::rotarySliderFillColourId);
    Path track;
    track.addCentredArc (c.x, c.y, r - 2, r - 2, 0.0f, start, end, true);
    g.setColour (edge);
    g.strokePath (track, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
    Path val;
    const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0;
    const float from = bipolar ? (float) (start + (end - start) * s.valueToProportionOfLength (0.0)) : start;
    val.addCentredArc (c.x, c.y, r - 2, r - 2, 0.0f, jmin (from, ang), jmax (from, ang), true);
    g.setColour (acc);
    g.strokePath (val, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
    const float kr = r - 7.0f;
    g.setColour (Colour (0xff2c2e34));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
    g.setColour (ink);
    const Point<float> tip (c.x + (kr - 3) * std::sin (ang), c.y - (kr - 3) * std::cos (ang));
    g.drawLine ({ c.getPointOnCircumference (kr * 0.25f, ang), tip }, 2.0f);
}

void SynthLook::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle st, Slider& s)
{
    if (st != Slider::LinearVertical) { LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, 0, 0, st, s); return; }
    const float cx = x + w * 0.5f;
    g.setColour (edge);
    g.fillRoundedRectangle (cx - 3.0f, (float) y, 6.0f, (float) h, 3.0f);
    g.setColour (accent.withAlpha (0.8f));
    g.fillRoundedRectangle (cx - 3.0f, pos, 6.0f, (float) (y + h) - pos, 3.0f);
    // fader-nuppi
    const Rectangle<float> cap (cx - 14.0f, pos - 7.0f, 28.0f, 14.0f);
    g.setColour (Colour (0xff3a3d45));
    g.fillRoundedRectangle (cap, 3.0f);
    g.setColour (ink);
    g.drawLine (cap.getX() + 4, cap.getCentreY(), cap.getRight() - 4, cap.getCentreY(), 2.0f);
}

void SynthLook::drawGroupComponentOutline (Graphics& g, int w, int h, const String& text, const Justification&, GroupComponent& gc)
{
    const Colour acc = gc.findColour (GroupComponent::textColourId);
    auto b = Rectangle<int> (0, 0, w, h).toFloat().reduced (1.0f).withTrimmedTop (8);
    g.setColour (panel);
    g.fillRoundedRectangle (b, 6.0f);
    g.setColour (acc.withAlpha (0.55f));
    g.fillRect (b.getX() + 6, b.getY(), b.getWidth() - 12, 2.0f);
    g.setColour (edge);
    g.drawRoundedRectangle (b, 6.0f, 1.0f);
    g.setFont (FontOptions (13.0f, Font::bold));
    const int tw = GlyphArrangement::getStringWidthInt (g.getCurrentFont(), text) + 12;
    g.setColour (bg);
    g.fillRect (10, 0, tw, 16);
    g.setColour (acc);
    g.drawText (text, 16, 0, tw, 16, Justification::centredLeft);
}

void SynthLook::drawToggleButton (Graphics& g, ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    const bool on = b.getToggleState();
    const Colour acc = b.findColour (ToggleButton::tickColourId);
    const float a = b.isEnabled() ? 1.0f : 0.35f;
    g.setColour ((on ? acc.withAlpha (0.85f) : panel.brighter (over ? 0.15f : 0.05f)).withMultipliedAlpha (a));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour ((on ? acc : edge).withMultipliedAlpha (a));
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
    g.setColour ((on ? Colours::black : ink).withMultipliedAlpha (a));
    g.setFont (FontOptions (13.0f, Font::bold));
    g.drawText (b.getButtonText(), r, Justification::centred);
}

String formatValue (const PSpec& p, float v)
{
    const String u = p.unit;
    if (p.type == PType::Choice)
    {
        StringArray c; c.addTokens (String::fromUTF8 (p.choices.c_str()), "|", "");
        return c[jlimit (0, c.size() - 1, (int) std::lround (v))];
    }
    if (p.type == PType::Toggle) return v > 0.5f ? "päällä" : "pois";
    if (p.type == PType::Int) return String ((int) std::lround (v));
    const bool bip = p.min < 0;
    auto sgn = [&] (const String& s) { return (bip && v > 0.0005f ? "+" : "") + s; };
    if (u == "%") return sgn (String (std::lround (v * 100.0f))) + " %";
    if (u == "ms") return v < 1000.0f ? String (v, v < 10 ? 1 : 0) + " ms" : String (v * 0.001f, 2) + " s";
    if (u == "s") return v < 1.0f ? String (v * 1000.0f, v < 0.01f ? 1 : 0) + " ms" : String (v, v < 10 ? 2 : 1) + " s";
    if (u == "Hz") return v < 1000.0f ? String (v, v < 10 ? 2 : (v < 100 ? 1 : 0)) + " Hz" : String (v * 0.001f, 1) + " kHz";
    if (u == "x") return String::fromUTF8 ("×") + String (v, 2);
    if (u == "c") return String (v, 0) + " snt";
    if (u == "st") return String (v, 1) + " st";
    if (u == "/s") return String (v, 0) + " /s";
    if (u == "dB") return sgn (String (v, 1)) + " dB";
    if (u == "°") return sgn (String (v, 0)) + String::fromUTF8 ("°");
    if (u.isNotEmpty()) return sgn (String (v, std::abs (v) < 10 ? 2 : (std::abs (v) < 100 ? 1 : 0))) + " " + String::fromUTF8 (p.unit.c_str());
    return sgn (String (v, 2));
}
}
