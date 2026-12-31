// Käyttöliittymän kuvakaappaukset (kehitysapu): ./Snapshot <hakemisto>
#include <juce_gui_basics/juce_gui_basics.h>
#include "../Source/Common/FxProcessor.h"
#include "../Source/Kaiku/KaikuAlgos.h"
#include "../Source/Viive/ViiveAlgos.h"
#include <stdexcept>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

// Exercise the same entry point, editor and APVTS as the installed VST3.
static void captureRain (const juce::File& dir)
{
    std::unique_ptr<juce::AudioProcessor> processor (createPluginFilter());
    auto& fx = dynamic_cast<fxp::FxProcessor&> (*processor);
    fx.prepareToPlay (48000, 256);
    auto set = [&] (const char* id, float value)
    {
        auto* p = fx.apvts.getParameter (id);
        if (!p) throw std::runtime_error (id);
        p->setValueNotifyingHost (p->convertTo0to1 (value));
    };
    auto capture = [&] (const juce::String& name)
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor (fx.createEditor());
        if (!editor || editor->getWidth()!=1080 || editor->getHeight()!=728)
            throw std::runtime_error ("Sadekone editor not active");
        auto image = editor->createComponentSnapshot (editor->getLocalBounds());
        auto file = dir.getChildFile (name + ".png");
        file.deleteFile();
        juce::FileOutputStream stream (file);
        if (!stream.openedOk() || !juce::PNGImageFormat().writeImageToStream (image, stream))
            throw std::runtime_error ("Cannot save Sadekone editor");
    };
    capture ("Sadekone_0");
    set ("macro", .94f);
    capture ("Sadekone_myrsky");
    set ("macroOn", 0);
    set ("sync", 0);
    set ("sade_croute", 2);
    set ("sade_pattern", 3);
    set ("sade_pcurve", -9);
    capture ("Sadekone_kampa");
    fx.releaseResources();
}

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
        captureRain (dir);
        return 0;
    }
    fxp::PluginInfo k; k.name = "Kaiku"; k.defs = fxp::kaikuAlgos(); k.predelay = true; k.macro = true; k.accent = 0xff4fa3d9;
    shoot (std::move (k), { 0, 5, 7, 10, 15 }, dir);
    fxp::PluginInfo v; v.name = "Viive"; v.defs = fxp::viiveAlgos(); v.syncDefault = true; v.macro = true; v.accent = 0xffe8893a;
    shoot (std::move (v), { 0, 2, 4, 10 }, dir);
    captureRain (dir);
    return 0;
}
