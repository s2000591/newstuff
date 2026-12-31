// Käyttöliittymän kuvakaappaukset (kehitysapu): ./Snapshot <hakemisto>
#include <juce_gui_basics/juce_gui_basics.h>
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

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::File dir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    dir.createDirectory();
#ifdef NS_HAS_SYNTH_SNAPSHOTS
    snapshotSynths (dir, save);
#endif
    return 0;
}
