// Käyttöliittymän kuvakaappaukset (kehitysapu): ./Snapshot <hakemisto>
#include <juce_gui_basics/juce_gui_basics.h>
#include "../Source/Common/FxProcessor.h"
#include "../Source/Kaiku/KaikuAlgos.h"
#include "../Source/Viive/ViiveAlgos.h"
#include "../Source/Sadekone/SadekoneAlgos.h"

static void shoot (fxp::PluginInfo info, std::vector<int> algos, const juce::File& dir)
{
    dir.createDirectory();
    const auto name = info.name;
    fxp::FxProcessor p (std::move (info));
    for (int a : algos)
    {
        if (auto* prm = p.apvts.getParameter ("algo")) prm->setValueNotifyingHost (prm->convertTo0to1 ((float) a));
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = dir.getChildFile (name + "_" + juce::String (a) + ".png");
        f.deleteFile();
        juce::FileOutputStream os (f);
        juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("%s %dx%d\n", f.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight());
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::File dir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    dir.createDirectory();
    if (argc>2 && juce::String (argv[2])=="Sadekone")
    {
        fxp::PluginInfo info;
        info.name="Sadekone"; info.defs=fxp::sadekoneAlgos(); info.syncDefault=true;
        info.divDefault=13; info.macro=true; info.macroDefault=.3f; info.macroOnDefault=true;
        info.mixDefault=.4f; info.accent=0xff4fc3c8;
        shoot (info, {0}, dir);
        info.macroDefault=.94f;
        shoot (info, {0}, dir.getChildFile ("myrsky"));
        return 0;
    }
    fxp::PluginInfo k; k.name = "Kaiku"; k.defs = fxp::kaikuAlgos(); k.predelay = true; k.macro = true; k.accent = 0xff4fa3d9;
    shoot (std::move (k), { 0, 5, 7, 10, 15 }, dir);
    fxp::PluginInfo v; v.name = "Viive"; v.defs = fxp::viiveAlgos(); v.syncDefault = true; v.macro = true; v.accent = 0xffe8893a;
    shoot (std::move (v), { 0, 2, 4, 10 }, dir);
    fxp::PluginInfo s; s.name = "Sadekone"; s.defs = fxp::sadekoneAlgos(); s.syncDefault = true; s.divDefault = 13; s.macro = true; s.macroDefault = 0.3f; s.macroOnDefault = true; s.accent = 0xff4fc3c8;
    shoot (std::move (s), { 0 }, dir);
    return 0;
}
