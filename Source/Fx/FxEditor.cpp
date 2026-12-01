#include "FxEditor.h"

namespace fxp
{
using namespace juce;

namespace
{
const Colour bg (0xff15161a), panel (0xff212329), edge (0xff383b42), ink (0xffece6d6), dim (0xff8c877c);
constexpr int kW = 960, kHeader = 54, kDesc = 46, kGlobalH = 138, kCellW = 112, kRowH = 106, kFaderH = 300, kNotesH = 46, kVisH = 150;
}

// ---------------------------------------------------------------------------
FxLook::FxLook (Colour acc) : accent (acc)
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

void FxLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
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

void FxLook::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle st, Slider& s)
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

void FxLook::drawGroupComponentOutline (Graphics& g, int w, int h, const String& text, const Justification&, GroupComponent& gc)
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

void FxLook::drawToggleButton (Graphics& g, ToggleButton& b, bool over, bool)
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

// ---------------------------------------------------------------------------
std::unique_ptr<FxEditor::Ctrl> FxEditor::makeCtrl (const String& pid, const PSpec& spec)
{
    auto c = std::make_unique<Ctrl>();
    c->spec = spec;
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
        // toimintopainike: jokainen painallus kääntää parametrin, algoritmi tunnistaa muutoksen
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
        return c; // ei erillistä nimeä
    }
    else
    {
        c->slider = std::make_unique<Slider>();
        if (spec.style == PStyle::Fader)
        {
            c->slider->setSliderStyle (Slider::LinearVertical);
            c->slider->setTextBoxStyle (Slider::TextBoxBelow, false, 60, 18);
        }
        else
        {
            c->slider->setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
            c->slider->setTextBoxStyle (Slider::TextBoxBelow, false, spec.style == PStyle::Small ? 64 : 90, 18);
        }
        c->slider->setTooltip (tip);
        c->slider->setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
        c->sAtt = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, pid, *c->slider);
        addAndMakeVisible (*c->slider);
    }
    addAndMakeVisible (c->label);
    return c;
}

int FxEditor::neededAlgoHeight (const AlgoDef& d) const
{
    int knobs = 0; bool faders = false, notes = false;
    for (auto& p : d.params)
    {
        if (isNote (p)) notes = true;
        else if (p.style == PStyle::Fader || p.style == PStyle::Small) faders = true;
        else ++knobs;
    }
    const int perRow = (kW - 40) / kCellW;
    const int rows = (knobs + perRow - 1) / perRow;
    return 34 + rows * kRowH + (faders ? kFaderH : 0) + (notes ? kNotesH : 0) + (d.visual ? kVisH : 0) + 10;
}

FxEditor::FxEditor (FxProcessor& p) : AudioProcessorEditor (&p), proc (p), look (Colour (p.getInfo().accent))
{
    setLookAndFeel (&look);
    const auto& info = proc.getInfo();
    title.setText (info.name.toUpperCase() + "  " + String (JucePlugin_VersionString), dontSendNotification);
    title.setFont (FontOptions (24.0f, Font::bold));
    title.setColour (Label::textColourId, look.accent);
    addAndMakeVisible (title);

    StringArray names;
    for (auto& d : info.defs) names.add (String::fromUTF8 (d.name.c_str()));
    algoBox.addItemList (names, 1);
    algoBox.setTooltip ("Algoritmi. Vaihto häivyttää vanhan ulos ja uuden sisään (~40 ms). Jokainen algoritmi muistaa omat säätönsä");
    algoAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "algo", algoBox);
    addAndMakeVisible (algoBox);
    prevBtn.onClick = [this] { step (-1); };
    nextBtn.onClick = [this] { step (1); };
    resetBtn.setTooltip ("Palauta tämän algoritmin säätimet oletuksiin");
    resetBtn.onClick = [this] { proc.resetAlgoToDefaults (proc.currentAlgo()); };
    addAndMakeVisible (prevBtn); addAndMakeVisible (nextBtn); addAndMakeVisible (resetBtn);

    freezeBtn.setButtonText (String::fromUTF8 ("Jäädytys"));
    freezeBtn.setTooltip (String::fromUTF8 ("Jäädyttää algoritmin tilan (vain algoritmeissa, jotka tukevat sitä)"));
    freezeAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "freeze", freezeBtn);
    syncBtn.setButtonText ("Tahdistus");
    syncBtn.setTooltip ("Aika tulee isännän tempoista ja Jaosta (algoritmin oma aika- tai nopeusnuppi ei silloin vaikuta)");
    syncAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "sync", syncBtn);
    StringArray divs; for (auto& d : divisions()) divs.add (d.first);
    divBox.addItemList (divs, 1);
    divBox.setTooltip ("Tahdistettu aika (T = trioli, piste = pisteellinen)");
    divAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "div", divBox);
    addAndMakeVisible (freezeBtn); addAndMakeVisible (syncBtn); addAndMakeVisible (divBox);

    desc.setFont (FontOptions (14.0f));
    desc.setColour (Label::textColourId, dim.brighter (0.3f));
    desc.setJustificationType (Justification::topLeft);
    desc.setMinimumHorizontalScale (1.0f);
    addAndMakeVisible (desc);

    gGlobal.setText ("Yleiset");
    addAndMakeVisible (gGlobal, 0);
    addAndMakeVisible (gAlgo, 0);

    auto glob = [&] (const char* id, const char* name, const char* unit, const char* tip) {
        PSpec s; s.id = id; s.name = name; s.unit = unit; s.tip = tip;
        globals.push_back (makeCtrl (id, s)); };
    glob ("mix", "Mix", "%", "Kuiva/käsitelty: 0 = pelkkä kuiva, 100 % = pelkkä käsitelty (kuiva viivekompensoitu)");
    glob ("locut", "Matala leik.", "Hz", "Käsitellyn ylipäästö (20 Hz = ohi)");
    glob ("hicut", "Korkea leik.", "Hz", "Käsitellyn alipäästö (20 kHz = ohi)");
    glob ("width", "Leveys", "%", "Käsitellyn stereoleveys: 0 = mono, 100 % = ennallaan, 200 % = leveä");
    glob ("out", "Ulos", "dB", "Ulostulotaso");

    int maxH = 0;
    for (auto& d : info.defs) maxH = jmax (maxH, neededAlgoHeight (d));
    algoAreaH = maxH;
    setSize (kW, kHeader + kDesc + kGlobalH + algoAreaH + 12);
    buildAlgo (proc.currentAlgo());
    startTimerHz (20);
}

FxEditor::~FxEditor() { setLookAndFeel (nullptr); }

void FxEditor::step (int dir)
{
    const int n = (int) proc.getInfo().defs.size();
    const int a = (proc.currentAlgo() + dir + n) % n;
    if (auto* prm = proc.apvts.getParameter ("algo")) prm->setValueNotifyingHost (prm->convertTo0to1 ((float) a));
}

void FxEditor::timerCallback()
{
    const int a = proc.currentAlgo();
    if (a != shown) buildAlgo (a);
    if (visKind) repaint (visArea);
}

void FxEditor::buildAlgo (int algo)
{
    const auto& defs = proc.getInfo().defs;
    algo = jlimit (0, (int) defs.size() - 1, algo);
    shown = algo;
    algoCtrls.clear();
    const auto& d = defs[(size_t) algo];
    for (auto& p : d.params) algoCtrls.push_back (makeCtrl (algoParamId (d, p), p));
    gAlgo.setText (String::fromUTF8 (d.name.c_str()));
    visKind = d.visual;
    desc.setText (String::fromUTF8 (d.desc.c_str()), dontSendNotification);
    freezeBtn.setEnabled (d.freeze);
    syncBtn.setEnabled (d.timed);
    divBox.setEnabled (d.timed);
    divBox.setAlpha (d.timed ? 1.0f : 0.4f);
    resized();
    repaint();
}

void FxEditor::paint (Graphics& g)
{
    g.fillAll (bg);
    g.setColour (look.accent.withAlpha (0.6f));
    g.fillRect (0, kHeader - 3, getWidth(), 2);
}

void FxEditor::paintOverChildren (Graphics& g)
{
    if (! visKind || visArea.isEmpty()) return;
    const auto r = visArea.toFloat();
    g.setColour (Colour (0xff17181c));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (edge);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    if (! proc.algoVisual (visBuf) || visBuf.empty()) return;
    if (visKind == 1)
    {
        // käyrä: visBuf = y-arvot x:lle -1..1
        g.setColour (edge);
        g.drawLine (r.getCentreX(), r.getY() + 4, r.getCentreX(), r.getBottom() - 4, 1.0f);
        g.drawLine (r.getX() + 4, r.getCentreY(), r.getRight() - 4, r.getCentreY(), 1.0f);
        Path p;
        const int n = (int) visBuf.size();
        const float sc = r.getHeight() * 0.42f;
        const float x0 = r.getX() + 8, w = r.getWidth() - 16;
        for (int i = 0; i < n; ++i)
        {
            const float x = x0 + w * (float) i / (float) (n - 1);
            const float y = r.getCentreY() - jlimit (-1.15f, 1.15f, visBuf[(size_t) i]) * sc;
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        g.setColour (look.accent);
        g.strokePath (p, PathStrokeType (2.0f));
    }
    else if (visKind == 2 && visBuf.size() > 3)
    {
        // ruudukko: [rivit, sarakkeet, nykyinen sarake, solut…]
        const int rows = (int) visBuf[0], cols = (int) visBuf[1], cur = (int) visBuf[2];
        if (rows <= 0 || cols <= 0 || (int) visBuf.size() < 3 + rows * cols) return;
        const auto in = r.reduced (6.0f);
        const float cw = in.getWidth() / (float) cols, ch = in.getHeight() / (float) rows;
        for (int c = 0; c < cols; ++c)
            for (int rr = 0; rr < rows; ++rr)
            {
                const bool on = visBuf[(size_t) (3 + c * rows + rr)] > 0.5f;
                if (! on && c != cur) continue;
                const auto cell = Rectangle<float> (in.getX() + c * cw, in.getBottom() - (rr + 1) * ch, cw - 1.0f, ch - 0.5f);
                g.setColour (on ? (c == cur ? look.accent : look.accent.withAlpha (0.55f)) : look.accent.withAlpha (0.07f));
                g.fillRect (cell);
            }
    }
}

void FxEditor::resized()
{
    auto r = getLocalBounds().reduced (12, 0);
    auto head = r.removeFromTop (kHeader).withTrimmedBottom (8).withTrimmedTop (8);
    title.setBounds (head.removeFromLeft (190));
    prevBtn.setBounds (head.removeFromLeft (30).reduced (0, 2));
    algoBox.setBounds (head.removeFromLeft (230).reduced (4, 2));
    nextBtn.setBounds (head.removeFromLeft (30).reduced (0, 2));
    head.removeFromLeft (8);
    resetBtn.setBounds (head.removeFromLeft (90).reduced (0, 2));
    divBox.setBounds (head.removeFromRight (90).reduced (2, 2));
    syncBtn.setBounds (head.removeFromRight (100));
    head.removeFromRight (8);
    freezeBtn.setBounds (head.removeFromRight (100));

    desc.setBounds (r.removeFromTop (kDesc).reduced (2, 4));

    auto gb = r.removeFromTop (kGlobalH).reduced (0, 4);
    gGlobal.setBounds (gb);
    {
        auto in = gb.reduced (10).withTrimmedTop (16);
        for (auto& c : globals)
        {
            auto cell = in.removeFromLeft (kCellW);
            c->label.setBounds (cell.removeFromTop (16));
            c->slider->setBounds (cell);
        }
    }

    auto ab = r.removeFromTop (algoAreaH).reduced (0, 4);
    gAlgo.setBounds (ab);
    auto in = ab.reduced (10).withTrimmedTop (18);
    const int perRow = (in.getWidth()) / kCellW;
    // tavalliset säätimet ruudukkoon
    int col = 0;
    Rectangle<int> row;
    std::vector<Ctrl*> faders, smalls, notes;
    for (auto& c : algoCtrls)
    {
        if (isNote (c->spec)) { notes.push_back (c.get()); continue; }
        if (c->spec.style == PStyle::Fader) { faders.push_back (c.get()); continue; }
        if (c->spec.style == PStyle::Small) { smalls.push_back (c.get()); continue; }
        if (col == 0) row = in.removeFromTop (kRowH);
        auto cell = row.removeFromLeft (kCellW).reduced (3, 0);
        if (c->slider) { c->label.setBounds (cell.removeFromTop (16)); c->slider->setBounds (cell.withTrimmedBottom (4)); }
        else if (c->combo) { c->label.setBounds (cell.removeFromTop (16)); c->combo->setBounds (cell.removeFromTop (30).withTrimmedTop (6)); }
        else if (c->toggle) c->toggle->setBounds (cell.withSizeKeepingCentre (cell.getWidth() - 6, 32));
        else if (c->action) c->action->setBounds (cell.withSizeKeepingCentre (cell.getWidth() - 6, 32));
        if (++col >= perRow) col = 0;
    }
    if (! faders.empty())
    {
        auto fa = in.removeFromTop (kFaderH);
        const int fw = jmin (90, fa.getWidth() / (int) faders.size());
        auto fr = fa.removeFromTop (kFaderH - 80);
        auto sr = fa;
        for (size_t i = 0; i < faders.size(); ++i)
        {
            auto cell = fr.removeFromLeft (fw).reduced (4, 0);
            faders[i]->label.setBounds (cell.removeFromTop (16));
            faders[i]->slider->setBounds (cell);
            auto sc = sr.removeFromLeft (fw).reduced (4, 0);
            if (i < smalls.size())
            {
                smalls[i]->label.setBounds (sc.removeFromTop (14));
                smalls[i]->slider->setBounds (sc);
            }
        }
    }
    if (! notes.empty())
    {
        auto nr = in.removeFromTop (kNotesH).withTrimmedTop (8);
        const int nw = jmin (52, nr.getWidth() / jmax (12, (int) notes.size()));
        for (auto* c : notes) c->toggle->setBounds (nr.removeFromLeft (nw).reduced (2, 0));
    }
    visArea = visKind ? in.removeFromTop (kVisH).reduced (0, 6) : Rectangle<int>();
}
} // namespace fxp
