// Build twice: the processor families have separate, incompatible fxp types.
#include "FxEditor.h"
#include <iostream>
#include <stdexcept>
#if FX_INSERT_SNAPSHOT
#include "../Source/Studio/Collection.h"
#else
#include "../Source/Kaiku/KaikuAlgos.h"
#include "../Source/Viive/ViiveAlgos.h"
#include "../Source/Sadekone/SadekoneAlgos.h"
#include "../Source/Takaisku/TakaiskuAlgos.h"
#endif

using namespace juce;
static void require (bool ok, const char* message)
{
    if (!ok) throw std::runtime_error (message);
}

static fxp::FxPanel* findPanel (Component& parent)
{
    if (auto* panel = dynamic_cast<fxp::FxPanel*> (&parent)) return panel;
    for (auto* child : parent.getChildren())
        if (auto* panel = findPanel (*child)) return panel;
    return nullptr;
}

static void shoot (fxp::PluginInfo info, const String& id, const File& dir, const File& settings)
{
    fxp::FxProcessor p (std::move (info));
    p.prepareToPlay (48000, 256);
    for (int a = 0; a < (int) p.getInfo().defs.size(); ++a)
    {
        std::cout << id << " / " << a << std::endl;
        // Sadekone retains a one-choice parameter for old sessions. Its range
        // has zero width, so never normalise or write it to select index 0.
        const bool fixed = p.getInfo().defs.size() == 1;
        auto* selector = p.apvts.getParameter ("algo");
        if (! fixed) {
            require (selector != nullptr, "Missing algorithm selector");
            selector->setValueNotifyingHost (selector->convertTo0to1 ((float) a));
        }
        auto read = [&] (AudioProcessorParameter* param) {
            if (fixed && param == selector) return p.apvts.getRawParameterValue ("algo")->load();
            return param->getValue();
        };
        require (p.currentAlgo() == a, "Wrong algorithm");
        std::vector<float> state;
        for (auto* param : p.getParameters()) state.push_back (read (param));
        fxp::FxEditor ed (p, settings);
        auto* panel = findPanel (ed);
        require (panel && ed.parameterCount() == 0, "Missing panel or duplicate controls");
        auto verify = [&] {
            require (panel->isVisible() && findPanel (ed) == panel, "Panel replaced");
            int sliders = 0;
            for (auto* child : panel->getChildren())
            {
                if (!child->isVisible()) continue;
                if (dynamic_cast<Slider*> (child)) ++sliders;
                if (dynamic_cast<Slider*> (child) || dynamic_cast<Button*> (child) || dynamic_cast<ComboBox*> (child))
                    require (!child->getBounds().isEmpty() && panel->getLocalBounds().contains (child->getBounds()), "Control out of bounds");
            }
            require (sliders >= 5, "Missing global controls");
            size_t i = 0;
            for (auto* param : p.getParameters())
                if (read (param) != state.at (i++))
                    throw std::runtime_error ("Theme changed parameter: " + param->getName (90).toStdString());
        };
        for (int theme : {2,10,11,12,13,14,15})
        {
            ed.selectTheme (theme);
            require (ed.currentTheme() == (theme == 2 ? "original" : kh::ui::skins[theme-10].id), "Wrong theme");
            verify();
            if (theme != 2 && a != 0) continue;
            auto image = ed.createComponentSnapshot (ed.getLocalBounds());
            auto file = dir.getChildFile (id + "_" + String (a) + "_" + ed.currentTheme() + ".png");
            FileOutputStream out (file);
            out.setPosition (0); out.truncate();
            require (image.isValid() && out.openedOk() && PNGImageFormat().writeImageToStream (image, out), "PNG failed");
        }
        if (id == "Tulivuori")
        {
            ComboBox* pages = nullptr;
            for (auto* child : panel->getChildren())
                if (auto* box = dynamic_cast<ComboBox*> (child); box && box->getItemText(0).startsWith ("Oma / Tila"))
                {
                    pages = box;
                    break;
                }
            require (pages, "Tulivuori pages missing");
            for (int page = 2; page <= 8; ++page) { pages->setSelectedId (page, sendNotificationSync); verify(); }
        }
        ed.selectScale (75); verify();
        ed.selectScale (100); ed.selectTheme (2); verify();
    }
    p.releaseResources();
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    auto dir = File::getCurrentWorkingDirectory();
    if (argc > 1) dir = dir.getChildFile (String (argv[1]));
    auto settings = File::getSpecialLocation (File::tempDirectory).getChildFile (Uuid().toString());
    try {
        require (dir.createDirectory().wasOk(), "Invalid output directory");
#if FX_INSERT_SNAPSHOT
        fxp::PSpec angle;
        angle.unit = "°"; angle.type = fxp::PType::Float; angle.min = -180;
        for (float v : { -0.0000038f, 0.0000038f })
            require (fxp::formatValue (angle, v) == String::fromUTF8 ("0°"), "Angle rounding");
        require (fxp::formatValue (angle, 59.9f) == String::fromUTF8 ("+60°"), "Positive angle");
        require (fxp::formatValue (angle, -59.9f) == String::fromUTF8 ("-60°"), "Negative angle");
        for (auto name : {"Isku","Vari","Saro","Muotoilija","Keinu","Liike","Avaruus","Suodin","Tulivuori","Silmukka","Kudos","Hairio"})
        {
            auto product = fxp::collection (name);
            fxp::PluginInfo info;
            info.name = String::fromUTF8 (product.title);
            info.accent = product.accent; info.sidechain = product.sidechain;
            info.defs = std::move (product.defs);
            shoot (std::move (info), name, dir, settings);
        }
#else
        fxp::PluginInfo k; k.name = "Kaiku"; k.defs = fxp::kaikuAlgos(); k.predelay = true; k.macro = true; k.accent = 0xff4fa3d9;
        shoot (std::move (k), "Kaiku", dir, settings);
        fxp::PluginInfo v; v.name = "Viive"; v.defs = fxp::viiveAlgos(); v.syncDefault = true; v.mixDefault = 0.35f; v.macro = true; v.accent = 0xffe8893a;
        shoot (std::move (v), "Viive", dir, settings);
        fxp::PluginInfo s; s.name = "Sadekone"; s.defs = fxp::sadekoneAlgos(); s.syncDefault = true; s.divDefault = 13; s.mixDefault = 0.4f; s.macro = true; s.macroDefault = 0.3f; s.macroOnDefault = true; s.accent = 0xff4fc3c8;
        shoot (std::move (s), "Sadekone", dir, settings);
        fxp::PluginInfo t; t.name = "Takaisku"; t.defs = fxp::takaiskuAlgos(); t.macro = true; t.accent = 0xfff1bd61; t.mixDefault = 0.4f;
        shoot (std::move (t), "Takaisku", dir, settings);
#endif
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl; settings.deleteRecursively(); return 1;
    }
    settings.deleteRecursively();
    return 0;
}
