#include "FxEditor.h"
namespace fxp {
using namespace juce;
class MacroPanel final : public FxPanel
{
public:
    explicit MacroPanel (FxProcessor&);
private:
    bool isNote (const PSpec& p) const override { return p.type == PType::Toggle && p.id.size() >= 2 && p.id[0] == 'n' && std::isdigit ((unsigned char) p.id[1]); }
    // makro (vain kun PluginInfo::macro)
    std::unique_ptr<Ctrl> macroKnob;
    juce::ToggleButton macroOnBtn;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> macroOnAtt;
    juce::TextButton storeA { "Tallenna A" }, storeB { "Tallenna B" }, recallA { "Hae A" }, recallB { "Hae B" }, factoryBtn { "Tehdas A/B" };
    std::vector<bool> shownMask;
    bool shownMacroOn = false;
    float shownMacroV = -1.0f;
    void updateMacroMarks (bool force);
    void layoutExtras (Rectangle<int>&) override;
    void refreshExtras (bool force) override {
        if (macroKnob) macroKnob->label.setColour (Label::textColourId, look.accent);
        updateMacroMarks (force);
    }
};

MacroPanel::MacroPanel (FxProcessor& p) : FxPanel (p, 300)
{
    const auto& info = proc.getInfo();
    glob ("mix", "Mix", "%", "Kuiva/märkä: keskellä molemmat täysillä, oikealla pelkkä märkä");
    if (info.predelay) glob ("pre", "Esiviive", "ms", "Märän esiviive (0–250 ms): erottaa kaiun soittimesta");
    glob ("locut", "Matala leik.", "Hz", "Märän ylipäästö (20 Hz = ohi): kaiku ei sumenna bassoa");
    glob ("hicut", "Korkea leik.", "Hz", "Märän alipäästö (20 kHz = ohi)");
    glob ("width", "Leveys", "%", "Märän stereoleveys: 0 = mono, 100 % = ennallaan, 200 % = leveä");
    glob ("duck", "Duckaus", "%", "Märkä painuu alas, kun kuiva soi, ja nousee taukojen ajaksi");
    glob ("out", "Ulos", "dB", "Ulostulotaso");

    if (info.macro)
    {
        PSpec ms; ms.id = "macro"; ms.name = "MAKRO"; ms.unit = "%";
        ms.tip = "Liu'uttaa tilasta A tilaan B ne säätimet, joissa A ja B eroavat (merkitty ◆). Muut säätimet toimivat normaalisti. "
                 "Nupin kääntäminen laittaa makron päälle";
        macroKnob = makeCtrl ("macro", ms);
        macroKnob->slider->onDragStart = [this] {
            if (! proc.macroActive())
                if (auto* on = proc.apvts.getParameter ("macroOn")) on->setValueNotifyingHost (1.0f);
        };
        macroKnob->label.setColour (Label::textColourId, look.accent);
        macroKnob->label.setFont (FontOptions (14.0f, Font::bold));
        macroOnBtn.setButtonText (String::fromUTF8 ("Makro päällä"));
        macroOnBtn.setTooltip (String::fromUTF8 ("Pois päältä nupit soivat sellaisinaan (muokkaa tiloja näin)"));
        macroOnAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "macroOn", macroOnBtn);
        addAndMakeVisible (macroOnBtn);
        storeA.setTooltip ("Nykyiset nupit tilaksi A (makro vasemmalla)");
        storeB.setTooltip ("Nykyiset nupit tilaksi B (makro oikealla)");
        recallA.setTooltip (String::fromUTF8 ("Tila A nuppeihin muokattavaksi. Makro menee pois päältä, jotta kuulet nupit; muokkaa ja tallenna, sitten makro päälle"));
        recallB.setTooltip (String::fromUTF8 ("Tila B nuppeihin muokattavaksi. Makro menee pois päältä, jotta kuulet nupit; muokkaa ja tallenna, sitten makro päälle"));
        factoryBtn.setTooltip ("Palauta nykyisen algoritmin tehtaan A- ja B-asetukset");
        storeA.onClick = [this] { proc.storeSnapshot (proc.currentAlgo(), false); updateMacroMarks (true); };
        storeB.onClick = [this] { proc.storeSnapshot (proc.currentAlgo(), true); updateMacroMarks (true); };
        recallA.onClick = [this] { proc.recallSnapshot (proc.currentAlgo(), false); };
        recallB.onClick = [this] { proc.recallSnapshot (proc.currentAlgo(), true); };
        factoryBtn.onClick = [this] { proc.factorySnapshots (proc.currentAlgo()); updateMacroMarks (true); };
        for (auto* b : { &storeA, &storeB, &recallA, &recallB, &factoryBtn }) addAndMakeVisible (*b);
    }

    finishPanel (10);
}

void MacroPanel::layoutExtras (Rectangle<int>& in)
{
    // makro oikeaan reunaan: iso nuppi ja napit kahdessa sarakkeessa
    if (macroKnob)
    {
        auto mb = in.removeFromRight (330);
        auto knob = mb.removeFromLeft (120);
        macroKnob->label.setBounds (knob.removeFromTop (16));
        macroKnob->slider->setBounds (knob);
        mb.removeFromLeft (6);
        const int bh = mb.getHeight() / 3;
        auto c1 = mb.removeFromLeft (mb.getWidth() / 2), c2 = mb;
        macroOnBtn.setBounds (c1.removeFromTop (bh).reduced (2));
        storeA.setBounds (c1.removeFromTop (bh).reduced (2));
        recallA.setBounds (c1.removeFromTop (bh).reduced (2));
        factoryBtn.setBounds (c2.removeFromTop (bh).reduced (2));
        storeB.setBounds (c2.removeFromTop (bh).reduced (2));
        recallB.setBounds (c2.removeFromTop (bh).reduced (2));
    }
}

// makron ohjaamat säätimet: ◆ nimen edessä, korostusväri ja himmeä nuppi (nupin arvo ei silloin soi)
void MacroPanel::updateMacroMarks (bool force)
{
    if (! proc.getInfo().macro) return;
    const auto mask = proc.macroMask (shown);
    const bool on = proc.macroActive();
    if (! force && mask == shownMask && on == shownMacroOn)
    {
        // makron liikkuessa päivitetään ohjattujen nuppien arvotekstit
        const float mv = proc.macroValue();
        if (on && mv != shownMacroV)
        {
            shownMacroV = mv;
            for (size_t k = 0; k < algoCtrls.size() && k < mask.size(); ++k)
                if (mask[k] && algoCtrls[k]->slider) algoCtrls[k]->slider->updateText();
        }
        return;
    }
    shownMacroV = proc.macroValue();
    shownMask = mask; shownMacroOn = on;
    for (size_t k = 0; k < algoCtrls.size() && k < mask.size(); ++k)
    {
        auto& c = *algoCtrls[k];
        const bool m = mask[k];
        const String nm = String::fromUTF8 (c.spec.name.c_str());
        c.label.setText (m ? String::fromUTF8 ("◆ ") + nm : nm, dontSendNotification);
        c.label.setColour (Label::textColourId, m ? (on ? look.accent : look.accent.withAlpha (0.55f)) : look.dim);
        if (auto* comp = c.main()) comp->setAlpha (m && on ? 0.45f : 1.0f);
        if (c.toggle) c.toggle->setButtonText (m ? String::fromUTF8 ("◆ ") + nm : nm);
        if (c.slider)
        {
            // makron ohjaamassa nupissa arvoteksti näyttää soivan arvon (nuppi itse jää paikalleen)
            const PSpec spec = c.spec; const int a = shown, kk = (int) k;
            if (m && on) c.slider->textFromValueFunction = [this, spec, a, kk] (double) { return formatValue (spec, proc.effectiveValue (a, kk)); };
            else c.slider->textFromValueFunction = [spec] (double v) { return formatValue (spec, (float) v); };
            c.slider->updateText();
        }
    }
}


FxEditor::FxEditor (FxProcessor& p, File root)
    : kh::ui::PluginSurface (p, "effects." + p.getName().toLowerCase(), {}, root, std::make_unique<MacroPanel> (p)) {}
} // namespace fxp
