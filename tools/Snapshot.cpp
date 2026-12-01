// Käyttöliittymän kuvakaappaukset (kehitysapu): ./Snapshot <hakemisto>
#include <juce_gui_basics/juce_gui_basics.h>
#include "../Source/Fx/FxProcessor.h"
#include "../Source/Liike/LiikeAlgos.h"
#include "../Source/Outo/OutoAlgos.h"
#if __has_include("../Source/Synth/SnapshotSynths.h")
 #include "../Source/Synth/SnapshotSynths.h"
#endif

static void save (juce::AudioProcessorEditor& ed, const juce::File& f)
{
    auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
    f.deleteFile();
    juce::FileOutputStream os (f);
    juce::PNGImageFormat().writeImageToStream (img, os);
    std::printf ("%s %dx%d\n", f.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight());
}

static void shoot (fxp::PluginInfo info, std::vector<int> algos, const juce::File& dir)
{
    const auto name = info.name;
    fxp::FxProcessor p (std::move (info));
    p.prepareToPlay (48000, 512);
    for (int a : algos)
    {
        if (auto* prm = p.apvts.getParameter ("algo")) prm->setValueNotifyingHost (prm->convertTo0to1 ((float) a));
        // muutama blokki ääntä, jotta kuvaajissa on jotain
        juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer mb;
        for (int k = 0; k < 200; ++k)
        {
            for (int i = 0; i < 512; ++i) { const float x = 0.3f * (float) std::sin (0.03 * (k * 512 + i)) + 0.05f * (float) ((i * 7919 % 97) / 48.0 - 1.0); buf.setSample (0, i, x); buf.setSample (1, i, x); }
            p.processBlock (buf, mb);
        }
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        save (*ed, dir.getChildFile (name + "_" + juce::String (a) + ".png"));
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::File dir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    dir.createDirectory();
    fxp::PluginInfo l; l.name = "Liike"; l.defs = fxp::liikeAlgos(); l.accent = 0xff6fd08c;
    shoot (std::move (l), { 0, 1, 5 }, dir);
    fxp::PluginInfo o; o.name = "Outo"; o.defs = fxp::outoAlgos(); o.sidechain = true; o.accent = 0xffc678dd;
    shoot (std::move (o), { 0, 1, 2, 10 }, dir);
#ifdef NS_HAS_SYNTH_SNAPSHOTS
    snapshotSynths (dir, save);
#endif
    return 0;
}
