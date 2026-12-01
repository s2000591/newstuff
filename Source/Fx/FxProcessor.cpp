#include "FxProcessor.h"
#include "FxEditor.h"

namespace fxp
{
using namespace juce;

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

static String fmtDb (float v, int) { return (v > 0 ? "+" : "") + String (v, 1) + " dB"; }

AudioProcessorValueTreeState::ParameterLayout FxProcessor::makeLayout (const PluginInfo& info)
{
    AudioProcessorValueTreeState::ParameterLayout L;
    StringArray names;
    for (auto& d : info.defs) names.add (String::fromUTF8 (d.name.c_str()));
    L.add (std::make_unique<AudioParameterChoice> (ParameterID { "algo", 1 }, "Algoritmi", names, 0));

    auto pct = [] (float v, int) { return String (std::lround (v * 100.0f)) + " %"; };
    auto hz = [] (float v, int) { return v < 1000.0f ? String (v, 0) + " Hz" : String (v * 0.001f, 1) + " kHz"; };
    auto fl = [&] (const char* id, const char* name, NormalisableRange<float> r, float def, std::function<String (float, int)> f) {
        L.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, String::fromUTF8 (name), r, def,
                                                      AudioParameterFloatAttributes().withStringFromValueFunction (f)));
    };
    fl ("mix", "Mix", { 0.0f, 1.0f }, info.mixDefault, pct);
    { NormalisableRange<float> r (20.0f, 1000.0f); r.setSkewForCentre (120.0f); fl ("locut", "Matala leikkaus", r, 20.0f, hz); }
    { NormalisableRange<float> r (1000.0f, 20000.0f); r.setSkewForCentre (6000.0f); fl ("hicut", "Korkea leikkaus", r, 20000.0f, hz); }
    fl ("width", "Leveys", { 0.0f, 2.0f }, 1.0f, pct);
    fl ("out", "Ulos", { -24.0f, 12.0f }, 0.0f, fmtDb);
    L.add (std::make_unique<AudioParameterBool> (ParameterID { "freeze", 1 }, String::fromUTF8 ("Jäädytys"), false));
    L.add (std::make_unique<AudioParameterBool> (ParameterID { "sync", 1 }, "Tahdistus", info.syncDefault));
    StringArray divs;
    for (auto& d : divisions()) divs.add (d.first);
    L.add (std::make_unique<AudioParameterChoice> (ParameterID { "div", 1 }, "Jako", divs, 9));
    (void) fmtDb;

    for (auto& d : info.defs)
        for (auto& p : d.params)
        {
            const String id = algoParamId (d, p);
            const String nm = String::fromUTF8 (d.name.c_str()) + ": " + String::fromUTF8 (p.name.c_str());
            switch (p.type)
            {
                case PType::Float:
                {
                    NormalisableRange<float> r (p.min, p.max);
                    if (p.centre > p.min && p.centre < p.max) r.setSkewForCentre (p.centre);
                    const PSpec copy = p;
                    L.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, nm, r, p.def,
                        AudioParameterFloatAttributes().withStringFromValueFunction ([copy] (float v, int) { return formatValue (copy, v); })));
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

AudioProcessor::BusesProperties FxProcessor::makeBuses (bool sidechain)
{
    auto b = BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true)
                              .withOutput ("Output", AudioChannelSet::stereo(), true);
    if (sidechain) b = b.withInput ("Sidechain", AudioChannelSet::stereo(), false);
    return b;
}

FxProcessor::FxProcessor (PluginInfo i)
    : AudioProcessor (makeBuses (i.sidechain)),
      info (std::move (i)),
      apvts (*this, nullptr, "PARAMS", makeLayout (info))
{
    engine.init (info.defs);
    pAlgo = apvts.getRawParameterValue ("algo");
    for (auto& d : info.defs)
    {
        std::vector<std::atomic<float>*> v;
        for (auto& p : d.params) v.push_back (apvts.getRawParameterValue (algoParamId (d, p)));
        algoParams.push_back (v);
    }
}

bool FxProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (layouts.inputBuses.size() > 1)
    {
        const auto sc = layouts.getChannelSet (true, 1);
        if (! sc.isDisabled() && sc != AudioChannelSet::stereo() && sc != AudioChannelSet::mono()) return false;
    }
    return out == AudioChannelSet::stereo() && (in == AudioChannelSet::stereo() || in == AudioChannelSet::mono());
}

void FxProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    Globals g; g.algo = (int) pAlgo->load();
    engine.setGlobals (g);
    engine.prepare (sampleRate);
    safety.prepare (sampleRate);
    scBuf.setSize (2, jmax (1, samplesPerBlock));
    latencyReported = engine.latency();
    setLatencySamples (latencyReported);
    prepared = true;
}

void FxProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    auto main = getBusBuffer (buffer, true, 0);
    if (! prepared || buffer.getNumChannels() < 2) return;
    const int inCh = getMainBusNumInputChannels();
    if (inCh == 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);

    // sivuketju (kopioidaan ennen kuin pääväylää muokataan)
    const float* scL = nullptr; const float* scR = nullptr;
    if (info.sidechain && getBusCount (true) > 1)
    {
        auto* bus = getBus (true, 1);
        if (bus && bus->isEnabled())
        {
            auto sc = getBusBuffer (buffer, true, 1);
            if (sc.getNumChannels() > 0)
            {
                scBuf.setSize (2, n, false, false, true);
                scBuf.copyFrom (0, 0, sc, 0, 0, n);
                scBuf.copyFrom (1, 0, sc, sc.getNumChannels() > 1 ? 1 : 0, 0, n);
                scL = scBuf.getReadPointer (0); scR = scBuf.getReadPointer (1);
            }
        }
    }

    Globals g;
    g.algo = jlimit (0, (int) info.defs.size() - 1, (int) pAlgo->load());
    g.mix = raw ("mix");
    g.locut = raw ("locut"); g.hicut = raw ("hicut");
    g.width = raw ("width"); g.outDb = raw ("out");
    g.freeze = raw ("freeze") > 0.5f; g.sync = raw ("sync") > 0.5f; g.div = (int) raw ("div");
    engine.setGlobals (g);
    for (size_t a = 0; a < algoParams.size(); ++a)
    {
        auto& v = engine.values ((int) a);
        for (size_t k = 0; k < algoParams[a].size(); ++k) v[k] = algoParams[a][k]->load();
    }
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOn()) engine.noteOn (m.getNoteNumber());
        else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) for (int k = 0; k < 128; ++k) engine.noteOff (k);
    }
    double bpm = 120.0, ppq = -1.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (pos->getIsPlaying())
                if (auto p = pos->getPpqPosition()) ppq = *p;
        }

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    engine.process (L, R, n, bpm, ppq, scL, scR);
    safety.process (L, R, n);
    for (int ch = 2; ch < main.getNumChannels(); ++ch) main.clear (ch, 0, n);

    const int lat = engine.latency();
    if (lat != latencyReported) { latencyReported = lat; latencyWanted = lat; triggerAsyncUpdate(); }
}

void FxProcessor::resetAlgoToDefaults (int algo)
{
    if (! isPositiveAndBelow (algo, (int) info.defs.size())) return;
    const auto& d = info.defs[(size_t) algo];
    for (auto& p : d.params)
        if (auto* prm = apvts.getParameter (algoParamId (d, p)))
            prm->setValueNotifyingHost (prm->convertTo0to1 (p.def));
}

AudioProcessorEditor* FxProcessor::createEditor() { return new FxEditor (*this); }

void FxProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<XmlElement> xml (state.createXml());
    xml->setAttribute ("version", JucePlugin_VersionString);
    copyXmlToBinary (*xml, destData);
}

void FxProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (ValueTree::fromXml (*xml));
}
} // namespace fxp
