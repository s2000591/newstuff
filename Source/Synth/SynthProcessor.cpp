#include "SynthProcessor.h"
#include "SynthEditor.h"

#include "../Fx/FxProcessor.h" // fxp::formatValue

namespace synp
{
using namespace juce;

AudioProcessorValueTreeState::ParameterLayout SynthProcessor::makeLayout (const SynthInfo& info)
{
    AudioProcessorValueTreeState::ParameterLayout L;
    for (auto& s : info.def.sections)
        for (auto& p : s.params)
        {
            const String id = String::fromUTF8 (p.id.c_str());
            const String nm = String::fromUTF8 ((s.name + ": " + p.name).c_str());
            switch (p.type)
            {
                case PType::Float:
                {
                    NormalisableRange<float> r (p.min, p.max);
                    if (p.centre > p.min && p.centre < p.max) r.setSkewForCentre (p.centre);
                    const PSpec copy = p;
                    L.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, nm, r, p.def,
                        AudioParameterFloatAttributes().withStringFromValueFunction ([copy] (float v, int) { return fxp::formatValue (copy, v); })));
                    break;
                }
                case PType::Int:
                    L.add (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, nm, (int) p.min, (int) p.max, (int) p.def));
                    break;
                case PType::Choice:
                {
                    StringArray c; c.addTokens (String::fromUTF8 (p.choices.c_str()), "|", "");
                    L.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, nm, c, (int) p.def));
                    break;
                }
                case PType::Toggle:
                    L.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, nm, p.def > 0.5f));
                    break;
            }
        }
    return L;
}

AudioProcessor::BusesProperties SynthProcessor::makeBuses (bool audioIn)
{
    auto b = BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true);
    if (audioIn) b = b.withInput ("Input", AudioChannelSet::stereo(), true);
    return b;
}

SynthProcessor::SynthProcessor (SynthInfo i)
    : AudioProcessor (makeBuses (i.def.audioInput)),
      info (std::move (i)),
      apvts (*this, nullptr, "PARAMS", makeLayout (info))
{
    engine = info.def.make();
    idx = info.def.index();
    for (auto* p : info.def.flat()) prm.push_back (apvts.getRawParameterValue (String::fromUTF8 (p->id.c_str())));
    vals.assign (prm.size(), 0.0f);
    text = String::fromUTF8 (info.def.textDefault.c_str());
    textBuf.reserve (1024);
    // uusi instanssi alkaa ensimmäisestä presetistä (tallennettu tila korvaa tämän)
    if (! info.def.presets.empty()) setCurrentProgram (0);
}

bool SynthProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != AudioChannelSet::stereo()) return false;
    if (info.def.audioInput)
    {
        const auto in = layouts.getMainInputChannelSet();
        return in.isDisabled() || in == AudioChannelSet::stereo() || in == AudioChannelSet::mono();
    }
    return true;
}

void SynthProcessor::prepareToPlay (double sampleRate, int)
{
    engine->prepare (sampleRate);
    engine->reset();
    applied.clear();
    safety.prepare (sampleRate);
    prepared = true;
}

void SynthProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (! prepared || buffer.getNumChannels() < 2) { buffer.clear(); return; }

    for (size_t k = 0; k < prm.size(); ++k) vals[k] = prm[k]->load();
    if (info.def.text && textDirty.exchange (false))
    {
        const SpinLock::ScopedTryLockType sl (textLock);
        if (sl.isLocked()) { textBuf.assign (text.toRawUTF8()); engine->setText (textBuf); }
        else textDirty = true;
    }
    if (vals != applied)
    {
        Params p; p.v = &vals; p.m = &idx;
        engine->apply (p);
        applied = vals;
    }
    Host h;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) h.bpm = *b;
            h.playing = pos->getIsPlaying();
            if (h.playing) if (auto q = pos->getPpqPosition()) h.ppq = *q;
        }
    if (info.def.audioInput && getTotalNumInputChannels() > 0)
    {
        const float* il = buffer.getReadPointer (0);
        const float* ir = getTotalNumInputChannels() > 1 ? buffer.getReadPointer (1) : il;
        engine->input (il, ir, n);
    }

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    int pos = 0;
    const double ppqStep = h.bpm / 60.0 / getSampleRate();
    auto renderTo = [&] (int end) {
        if (end > pos)
        {
            Host hh = h; if (hh.ppq >= 0) hh.ppq += pos * ppqStep;
            engine->render (L + pos, R + pos, end - pos, hh);
            pos = end;
        }
    };
    for (const auto meta : midi)
    {
        renderTo (jlimit (0, n, meta.samplePosition));
        const auto m = meta.getMessage();
        if (m.isNoteOn()) engine->noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) engine->noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine->allOff();
        else if (m.isPitchWheel()) engine->pitchBend ((m.getPitchWheelValue() - 8192) / 8192.0);
        else if (m.isControllerOfType (1)) engine->modWheel (m.getControllerValue() / 127.0);
    }
    renderTo (n);
    safety.process (L, R, n);
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, n);
}

void SynthProcessor::setCurrentProgram (int index)
{
    if (! isPositiveAndBelow (index, (int) info.def.presets.size())) return;
    currentPreset = index;
    if (! info.def.presets[(size_t) index].text.empty()) setText (String::fromUTF8 (info.def.presets[(size_t) index].text.c_str()));
    const auto v = info.def.presetValues (index);
    const auto flat = info.def.flat();
    for (size_t k = 0; k < flat.size(); ++k)
        if (auto* p = apvts.getParameter (String::fromUTF8 (flat[k]->id.c_str())))
            p->setValueNotifyingHost (p->convertTo0to1 (v[k]));
}

const String SynthProcessor::getProgramName (int index)
{
    if (! isPositiveAndBelow (index, (int) info.def.presets.size())) return "Oletus";
    return String::fromUTF8 (info.def.presets[(size_t) index].name.c_str());
}

void SynthProcessor::resetToDefaults()
{
    for (auto* p : info.def.flat())
        if (auto* q = apvts.getParameter (String::fromUTF8 (p->id.c_str())))
            q->setValueNotifyingHost (q->convertTo0to1 (p->def));
}

AudioProcessorEditor* SynthProcessor::createEditor() { return new SynthEditor (*this); }

void SynthProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<XmlElement> xml (state.createXml());
    xml->setAttribute ("version", JucePlugin_VersionString);
    xml->setAttribute ("preset", currentPreset);
    if (info.def.text) xml->setAttribute ("text", getText());
    auto* es = xml->createNewChildElement ("ENGINE");
    for (auto& kv : engine->saveState()) es->setAttribute (Identifier (String::fromUTF8 (kv.first.c_str())), kv.second);
    copyXmlToBinary (*xml, destData);
}

void SynthProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (! xml || ! xml->hasTagName (apvts.state.getType())) return;
    currentPreset = xml->getIntAttribute ("preset", 0);
    if (info.def.text && xml->hasAttribute ("text")) setText (xml->getStringAttribute ("text"));
    xml->removeAttribute ("text");
    if (auto* es = xml->getChildByName ("ENGINE"))
    {
        std::vector<std::pair<std::string, float>> st;
        for (int i = 0; i < es->getNumAttributes(); ++i)
            st.push_back ({ es->getAttributeName (i).toStdString(), (float) es->getAttributeValue (i).getDoubleValue() });
        engine->loadState (st);
        xml->removeChildElement (es, true);
    }
    apvts.replaceState (ValueTree::fromXml (*xml));
}
} // namespace synp
