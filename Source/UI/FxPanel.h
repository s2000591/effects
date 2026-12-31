#pragma once
// Each target supplies its own FxProcessor.h and AlgoCore.h via its private include path.
#include "FxProcessor.h"
#include "ui/PluginSurface.h"
namespace fxp
{
class FxLook : public juce::LookAndFeel_V4
{
public:
    void apply (juce::Colour original, const kh::ui::Skin*);
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawGroupComponentOutline (juce::Graphics&, int w, int h, const juce::String& text,
                                    const juce::Justification&, juce::GroupComponent&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& t, juce::Point<int> p, juce::Rectangle<int> a) override
        { return kh::ui::tooltipBounds (t, p, a); }
    void drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) override { kh::ui::drawTooltip (*this, g, t, w, h); }
    juce::Colour accent, bg, panel, edge, ink, dim, dial;
};

class FxPanel : public kh::ui::ThemedPanel, private juce::Timer
{
public:
    explicit FxPanel (FxProcessor&, int faderHeight);
    ~FxPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void applySkin (const kh::ui::Skin*) override;
protected:
    virtual bool isNote (const PSpec&) const = 0;
    virtual bool isAction (const PSpec&) const { return false; }
    virtual bool included (const AlgoDef&, size_t) const { return true; }
    virtual int visual (const AlgoDef&) const { return 0; }
    virtual void layoutExtras (juce::Rectangle<int>&) = 0;
    virtual void refreshExtras (bool force) = 0;
    virtual void layoutToolbar (juce::Rectangle<int>&) {}
    void finishPanel (int hz, juce::Component* display, int height, int toolbarHeight = 0);
    juce::Component* inspector = nullptr;
    int displayHeight = 0;
    void glob (const char* id, const char* name, const char* unit, const char* tip);
    const int kFaderH;
    struct Ctrl
    {
        PSpec spec;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::ComboBox> combo;
        std::unique_ptr<juce::ToggleButton> toggle;
        std::unique_ptr<juce::TextButton> action;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> cAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bAtt;
        juce::Component* main() const { return slider ? (juce::Component*) slider.get() : combo ? (juce::Component*) combo.get() : toggle ? (juce::Component*) toggle.get() : (juce::Component*) action.get(); }
    };
    std::unique_ptr<Ctrl> makeCtrl (const juce::String& pid, const PSpec& spec);
    void timerCallback() override;
    void buildAlgo (int algo);
    void step (int dir);
    int neededAlgoHeight (const AlgoDef& d) const;
    juce::Rectangle<int> visArea;
    int visKind = 0;

    FxProcessor& proc;
    FxLook look;
    juce::Label title, desc;
    juce::ComboBox algoBox, divBox;
    juce::TextButton prevBtn { juce::String::fromUTF8 ("◀") }, nextBtn { juce::String::fromUTF8 ("▶") }, resetBtn { "Oletukset" };
    juce::ToggleButton freezeBtn, syncBtn;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> algoAtt, divAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freezeAtt, syncAtt;
    juce::GroupComponent gGlobal, gAlgo;
    std::vector<std::unique_ptr<Ctrl>> globals, algoCtrls;
    int shown = -1, algoAreaH = 200;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FxPanel)
};
} // namespace fxp
