#include "SynthEditor.h"

namespace synp
{
using namespace juce;

namespace
{
const Colour bg (0xff15161a), panel (0xff212329), edge (0xff383b42), ink (0xffece6d6), dim (0xff8c877c);
constexpr int kW = 1000, kHeader = 54, kDesc = 46, kCellW = 96, kRowH = 104, kVisH = 160, kGap = 8, kTextH = 40;
}

std::unique_ptr<SynthEditor::Ctrl> SynthEditor::makeCtrl (const PSpec& spec)
{
    auto c = std::make_unique<Ctrl>();
    c->spec = spec;
    const String pid = String::fromUTF8 (spec.id.c_str());
    const String tip = String::fromUTF8 (spec.tip.c_str());
    c->label.setText (String::fromUTF8 (spec.name.c_str()), dontSendNotification);
    c->label.setJustificationType (Justification::centred);
    c->label.setFont (FontOptions (13.0f));
    c->label.setColour (Label::textColourId, dim.brighter (0.4f));
    if (spec.type == PType::Choice)
    {
        c->combo = std::make_unique<ComboBox>();
        StringArray ch; ch.addTokens (String::fromUTF8 (spec.choices.c_str()), "|", "");
        c->combo->addItemList (ch, 1);
        c->combo->setTooltip (tip);
        c->cAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, pid, *c->combo);
        addAndMakeVisible (*c->combo);
    }
    else if (spec.type == PType::Toggle && spec.style == PStyle::Action)
    {
        c->action = std::make_unique<TextButton> (String::fromUTF8 (spec.name.c_str()));
        c->action->setTooltip (tip);
        auto* prmPtr = proc.apvts.getParameter (pid);
        c->action->onClick = [prmPtr] { if (prmPtr) prmPtr->setValueNotifyingHost (prmPtr->getValue() > 0.5f ? 0.0f : 1.0f); };
        addAndMakeVisible (*c->action);
        return c;
    }
    else if (spec.type == PType::Toggle)
    {
        c->toggle = std::make_unique<ToggleButton> (String::fromUTF8 (spec.name.c_str()));
        c->toggle->setTooltip (tip);
        c->bAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, pid, *c->toggle);
        addAndMakeVisible (*c->toggle);
        return c;
    }
    else
    {
        c->slider = std::make_unique<Slider>();
        c->slider->setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
        c->slider->setTextBoxStyle (Slider::TextBoxBelow, false, 84, 18);
        c->slider->setTooltip (tip);
        c->slider->setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
        c->sAtt = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, pid, *c->slider);
        addAndMakeVisible (*c->slider);
    }
    addAndMakeVisible (c->label);
    return c;
}

SynthEditor::SynthEditor (SynthProcessor& p) : AudioProcessorEditor (&p), proc (p), look (Colour (p.getInfo().accent))
{
    setLookAndFeel (&look);
    const auto& def = proc.getInfo().def;
    title.setText (String::fromUTF8 (def.name.c_str()).toUpperCase() + "  " + String (JucePlugin_VersionString), dontSendNotification);
    title.setFont (FontOptions (24.0f, Font::bold));
    title.setColour (Label::textColourId, look.accent);
    addAndMakeVisible (title);

    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setTooltip ("Presetti");
    presetBox.onChange = [this] { const int i = presetBox.getSelectedId() - 1; if (i >= 0 && i != proc.getCurrentProgram()) proc.setCurrentProgram (i); };
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
    lastPreset = proc.getCurrentProgram();
    addAndMakeVisible (presetBox);
    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (1); };
    resetBtn.setTooltip ("Kaikki säätimet oletuksiin");
    resetBtn.onClick = [this] { proc.resetToDefaults(); };
    addAndMakeVisible (prevBtn); addAndMakeVisible (nextBtn); addAndMakeVisible (resetBtn);

    desc.setText (String::fromUTF8 (def.desc.c_str()), dontSendNotification);
    desc.setFont (FontOptions (14.0f));
    desc.setColour (Label::textColourId, dim.brighter (0.3f));
    desc.setJustificationType (Justification::topLeft);
    addAndMakeVisible (desc);

    if (def.text)
    {
        textLabel.setText ("Teksti", dontSendNotification);
        textLabel.setColour (Label::textColourId, look.accent);
        textLabel.setFont (FontOptions (14.0f, Font::bold));
        addAndMakeVisible (textLabel);
        textBox.setFont (FontOptions (17.0f));
        textBox.setColour (TextEditor::backgroundColourId, panel);
        textBox.setColour (TextEditor::outlineColourId, edge);
        textBox.setColour (TextEditor::focusedOutlineColourId, look.accent);
        textBox.setColour (TextEditor::textColourId, ink);
        textBox.setTooltip (String::fromUTF8 (def.textTip.c_str()));
        textBox.setText (proc.getText(), dontSendNotification);
        textBox.onTextChange = [this] { proc.setText (textBox.getText()); };
        addAndMakeVisible (textBox);
    }
    for (auto& s : def.sections)
    {
        Group g;
        g.box = std::make_unique<GroupComponent>();
        g.box->setText (String::fromUTF8 (s.name.c_str()));
        addAndMakeVisible (*g.box, 0);
        for (auto& ps : s.params) g.ctrls.push_back (makeCtrl (ps));
        groups.push_back (std::move (g));
    }
    int h = 0;
    layoutGroups (kW - 24, false, h);
    setSize (kW, kHeader + kDesc + (def.text ? kTextH : 0) + h + (def.visual ? kVisH + kGap : 0) + 12);
    startTimerHz (def.visual ? 25 : 5);
}

SynthEditor::~SynthEditor() { setLookAndFeel (nullptr); }

void SynthEditor::stepPreset (int dir)
{
    const int n = proc.getNumPrograms();
    proc.setCurrentProgram ((proc.getCurrentProgram() + dir + n) % n);
}

void SynthEditor::timerCallback()
{
    if (proc.getCurrentProgram() != lastPreset)
    {
        lastPreset = proc.getCurrentProgram();
        presetBox.setSelectedId (lastPreset + 1, dontSendNotification);
        if (proc.getInfo().def.text && ! textBox.hasKeyboardFocus (true)) textBox.setText (proc.getText(), dontSendNotification);
    }
    if (! visArea.isEmpty()) repaint (visArea);
}

// osiot riveihin: jokainen osio on niin leveä kuin sen säätimet, ja rivi vaihtuu kun leveys loppuu
void SynthEditor::layoutGroups (int width, bool apply, int& totalH)
{
    int x = 0, y = 0, rowH = 0;
    for (auto& g : groups)
    {
        const int cells = (int) g.ctrls.size();
        const int perRowMax = (width - 20) / kCellW;
        const int cols = jmin (cells, perRowMax);
        const int rows = (cells + cols - 1) / jmax (1, cols);
        const int w = cols * kCellW + 20, h = rows * kRowH + 30;
        if (x > 0 && x + w > width) { x = 0; y += rowH + kGap; rowH = 0; }
        if (apply)
        {
            g.area = { 12 + x, kHeader + kDesc + (proc.getInfo().def.text ? kTextH : 0) + y, w, h };
            g.box->setBounds (g.area);
            auto in = g.area.reduced (10).withTrimmedTop (16);
            int col = 0; Rectangle<int> row;
            for (auto& c : g.ctrls)
            {
                if (col == 0) row = in.removeFromTop (kRowH);
                auto cell = row.removeFromLeft (kCellW).reduced (3, 0);
                if (c->slider) { c->label.setBounds (cell.removeFromTop (16)); c->slider->setBounds (cell.withTrimmedBottom (4)); }
                else if (c->combo) { c->label.setBounds (cell.removeFromTop (16)); c->combo->setBounds (cell.removeFromTop (30).withTrimmedTop (6)); }
                else if (c->toggle) c->toggle->setBounds (cell.withSizeKeepingCentre (cell.getWidth() - 6, 32));
                else if (c->action) c->action->setBounds (cell.withSizeKeepingCentre (cell.getWidth() - 6, 32));
                if (++col >= cols) col = 0;
            }
        }
        x += w + kGap;
        rowH = jmax (rowH, h);
    }
    totalH = y + rowH;
}

void SynthEditor::paint (Graphics& g)
{
    g.fillAll (bg);
    g.setColour (look.accent.withAlpha (0.6f));
    g.fillRect (0, kHeader - 3, getWidth(), 2);
}

void SynthEditor::paintOverChildren (Graphics& g)
{
    const int kind = proc.getInfo().def.visual;
    if (! kind || visArea.isEmpty()) return;
    const auto r = visArea.toFloat();
    g.setColour (Colour (0xff17181c));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (edge);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    if (! proc.engineVisual (visBuf) || visBuf.empty()) return;
    if (kind == 1)
    {
        // aaltomuoto / käyrä: arvot -1..1
        Path p;
        const int n = (int) visBuf.size();
        for (int i = 0; i < n; ++i)
        {
            const float x = r.getX() + 6 + (r.getWidth() - 12) * (float) i / (float) jmax (1, n - 1);
            const float y = r.getCentreY() - jlimit (-1.2f, 1.2f, visBuf[(size_t) i]) * r.getHeight() * 0.42f;
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        g.setColour (look.accent);
        g.strokePath (p, PathStrokeType (2.0f));
    }
    else if (kind == 2)
    {
        // pisteet: [n, x0, y0, koko0, x1, y1, koko1 …] (x, y -1..1)
        const int n = (int) visBuf[0];
        for (int i = 0; i < n && (size_t) (1 + 3 * i + 2) < visBuf.size(); ++i)
        {
            const float x = r.getCentreX() + visBuf[(size_t) (1 + 3 * i)] * r.getWidth() * 0.45f;
            const float y = r.getCentreY() - visBuf[(size_t) (2 + 3 * i)] * r.getHeight() * 0.42f;
            const float s = 4.0f + 10.0f * jlimit (0.0f, 1.0f, visBuf[(size_t) (3 + 3 * i)]);
            g.setColour (look.accent.withAlpha (0.85f));
            g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
        }
    }
    else if (kind == 3)
    {
        // pylväät 0..1
        const int n = (int) visBuf.size();
        const float bw = (r.getWidth() - 12) / (float) n;
        g.setColour (look.accent.withAlpha (0.8f));
        for (int i = 0; i < n; ++i)
        {
            const float hgt = jlimit (0.0f, 1.0f, visBuf[(size_t) i]) * (r.getHeight() - 12);
            g.fillRect (r.getX() + 6 + i * bw, r.getBottom() - 6 - hgt, jmax (1.0f, bw - 1.0f), hgt);
        }
    }
}

void SynthEditor::resized()
{
    auto r = getLocalBounds().reduced (12, 0);
    auto head = r.removeFromTop (kHeader).withTrimmedBottom (8).withTrimmedTop (8);
    title.setBounds (head.removeFromLeft (260));
    prevBtn.setBounds (head.removeFromLeft (30).reduced (0, 2));
    presetBox.setBounds (head.removeFromLeft (260).reduced (4, 2));
    nextBtn.setBounds (head.removeFromLeft (30).reduced (0, 2));
    head.removeFromLeft (8);
    resetBtn.setBounds (head.removeFromLeft (90).reduced (0, 2));
    desc.setBounds (r.removeFromTop (kDesc).reduced (2, 4));
    const bool hasText = proc.getInfo().def.text;
    if (hasText)
    {
        auto tr = r.removeFromTop (kTextH).reduced (2, 4);
        textLabel.setBounds (tr.removeFromLeft (60));
        textBox.setBounds (tr);
    }
    int h = 0;
    layoutGroups (kW - 24, true, h);
    visArea = proc.getInfo().def.visual ? Rectangle<int> (12, kHeader + kDesc + (hasText ? kTextH : 0) + h + kGap, getWidth() - 24, kVisH) : Rectangle<int>();
}
} // namespace synp
