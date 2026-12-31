#include "FxEditor.h"
#include "../Sadekone/TapMap.h"

namespace fxp
{
using namespace juce;

namespace
{
const Colour bg (0xff15161a), panel (0xff212329), edge (0xff383b42), ink (0xffece6d6), dim (0xff8c877c);
constexpr int kW = 960, kHeader = 54, kDesc = 46, kGlobalH = 138, kCellW = 112, kRowH = 106, kFaderH = 300, kNotesH = 46;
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
    if (s.getProperties().contains ("rainPosition"))
        pos = (float) (double) s.getProperties()["rainPosition"];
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
    if(s.getProperties().contains("effective")){
        float v=float(double(s.getProperties()["effective"]));
        auto pt=c.getPointOnCircumference(r-2,start+v*(end-start));
        g.setColour(Colours::white);
        g.fillEllipse(pt.x-3,pt.y-3,6,6);
    }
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
    return 34 + rows * kRowH + (faders ? kFaderH : 0) + (notes ? kNotesH : 0) + 10;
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
    if (names.size() > 1) algoAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "algo", algoBox);
    addAndMakeVisible (algoBox);
    prevBtn.onClick = [this] { step (-1); };
    nextBtn.onClick = [this] { step (1); };
    resetBtn.setTooltip (info.defs.size() > 1 ? "Palauta tämän algoritmin säätimet oletuksiin" : "Palauta säätimet oletuksiin");
    resetBtn.onClick = [this] { proc.resetAlgoToDefaults (proc.currentAlgo()); };
    addAndMakeVisible (prevBtn); addAndMakeVisible (nextBtn); addAndMakeVisible (resetBtn);

    freezeBtn.setButtonText (String::fromUTF8 ("Jäädytys"));
    freezeBtn.setTooltip (String::fromUTF8 ("Häntä jää soimaan ja tulo ei enää kasva siihen (vain algoritmeissa, jotka tukevat sitä)"));
    freezeAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "freeze", freezeBtn);
    syncBtn.setButtonText ("Tahdistus");
    syncBtn.setTooltip ("Aika tulee isännän tempoista ja Jaosta (algoritmin oma Aika-nuppi ei silloin vaikuta)");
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

    int maxH = 0;
    for (auto& d : info.defs) maxH = jmax (maxH, neededAlgoHeight (d));
    algoAreaH = maxH;
    if (isRain()) setSize (1080,728);
    else setSize (kW, kHeader + kDesc + kGlobalH + algoAreaH + 12);
    if(!isRain()){
        for(auto* b:{&undo,&redo,&compare,&load,&save})addAndMakeVisible(*b);
        undo.onClick=[this]{proc.history.undo();};
        redo.onClick=[this]{proc.history.redo();};
        load.onClick=[this]{preset(false);};
        save.onClick=[this]{preset(true);};
        compare.onClick=[this]{
            MemoryBlock current;proc.getStateInformation(current);
            if(other.getSize())proc.setStateInformation(other.getData(),int(other.getSize()));
            other.swapWith(current);
            comparing=!comparing;
            compare.setButtonText(comparing?"B   /   Vaihda A":"A   /   Vaihda B");
            updateMacroMarks(true);
        };
        compare.setTooltip(String::fromUTF8("Ensimmäinen painallus kopioi kaikki asetukset ja makrot B:hen. Paina uudelleen vertaillaksesi."));
    }
    proc.trace.drain([](auto){});
    addAndMakeVisible(scope);
    buildAlgo (proc.currentAlgo());
    startTimerHz (isRain() ? 30 : 10);
}

FxEditor::~FxEditor() { setLookAndFeel (nullptr); }

void FxEditor::step (int dir)
{
    const int n = (int) proc.getInfo().defs.size();
    const int a = (proc.currentAlgo() + dir + n) % n;
    if (auto* prm = proc.apvts.getParameter ("algo")) prm->setValueNotifyingHost (prm->convertTo0to1 ((float) a));
}

void FxEditor::preset(bool writing)
{
    auto extension="."+proc.getName().toLowerCase()+"fx";
    chooser=std::make_unique<FileChooser>(writing?"Tallenna asetus":"Avaa asetus",File(),"*"+extension);
    int flags=writing ? FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting
                      : FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles;
    chooser->launchAsync(flags,[safe=Component::SafePointer<FxEditor>(this),writing,extension](const FileChooser& chosen){
        auto file=chosen.getResult();
        if(!safe||file==File())return;
        auto& fx=safe->proc;
        if(writing){
            if(!file.getFileName().endsWithIgnoreCase(extension)){
                file=file.getSiblingFile(file.getFileName()+extension);
                if(file.existsAsFile()){
                    AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"Tiedosto on jo olemassa",file.getFullPathName());
                    return;
                }
            }
            MemoryBlock state;fx.getStateInformation(state);
            if(auto xml=AudioProcessor::getXmlFromBinary(state.getData(),int(state.getSize()))){
                xml->setAttribute("effect",fx.getName());
                if(xml->writeTo(file))return;
            }
        }else if(auto xml=XmlDocument::parse(file)){
            if(xml->hasTagName("PARAMS")&&xml->getStringAttribute("effect")==fx.getName()){
                xml->removeAttribute("effect");
                MemoryBlock state;AudioProcessor::copyXmlToBinary(*xml,state);
                fx.setStateInformation(state.getData(),int(state.getSize()));
                safe->updateMacroMarks(true);
                return;
            }
        }
        AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"Tarkista tiedosto ja plugin",file.getFullPathName());
    });
}

void FxEditor::timerCallback()
{
    undo.setEnabled(proc.history.canUndo());
    redo.setEnabled(proc.history.canRedo());
    const int a = proc.currentAlgo();
    if (a != shown) buildAlgo (a);
    updateMacroMarks (false);
    if (isRain()) refreshRain();
}

// makron ohjaamat säätimet: ◆ nimen edessä, korostusväri ja himmeä nuppi (nupin arvo ei silloin soi)
void FxEditor::updateMacroMarks (bool force)
{
    if (! proc.getInfo().macro) return;
    const auto mask = proc.macroMask (shown);
    const bool on = proc.macroActive();
    if(!isRain())for(size_t k=0;k<algoCtrls.size()&&k<mask.size();++k){
        if(auto* slider=algoCtrls[k]->slider.get()){
            if(on&&mask[k])slider->getProperties().set("effective",slider->valueToProportionOfLength(proc.effectiveValue(shown,int(k))));
            else slider->getProperties().remove("effective");
            slider->repaint();
        }
    }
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
        c.label.setColour (Label::textColourId, m ? (on ? look.accent : look.accent.withAlpha (0.55f)) : dim.brighter (0.4f));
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

void FxEditor::buildAlgo (int algo)
{
    const auto& defs = proc.getInfo().defs;
    algo = jlimit (0, (int) defs.size() - 1, algo);
    shown = algo;
    algoCtrls.clear();
    const auto& d = defs[(size_t) algo];
    for (auto& p : d.params) algoCtrls.push_back (makeCtrl (algoParamId (d, p), p));
    gAlgo.setText (String::fromUTF8 (d.name.c_str()));
    desc.setText (String::fromUTF8 (d.desc.c_str()), dontSendNotification);
    freezeBtn.setEnabled (d.freeze);
    syncBtn.setEnabled (d.timed);
    divBox.setEnabled (d.timed);
    divBox.setAlpha (d.timed ? 1.0f : 0.4f);
    shownMask.clear();
    updateMacroMarks (true);
    if (!isRain()) {
        scope.select(algo);
        algoAreaH=neededAlgoHeight(d);
        float scale=getWidth()/float(kW);
        baseH=kHeader+kDesc+kGlobalH+algoAreaH+45+scope.height();
        setResizable(true,false);
        setResizeLimits(kW*2/3,baseH*2/3,kW*2,baseH*2);
        getConstrainer()->setFixedAspectRatio(double(kW)/baseH);
        setSize(juce::roundToInt(kW*scale),juce::roundToInt(baseH*scale));
    } else scope.setVisible(false);
    resized();
    repaint();
}

#include "../Sadekone/RainPanel.inl"

void FxEditor::paint (Graphics& g)
{
    if (isRain()) { paintRain (g); return; }
    g.fillAll (bg);
    g.setColour (look.accent.withAlpha (0.6f));
    g.fillRect (0, kHeader - 3, getWidth(), 2);
}

void FxEditor::resized()
{
    if (isRain()) { layoutRain(); return; }
    float ratio=getWidth()/float(kW);
    for(auto* child:getChildren())child->setTransform(AffineTransform::scale(ratio));
    auto r = Rectangle<int>(0,0,kW,baseH).reduced (12, 0);
    auto head = r.removeFromTop (kHeader).withTrimmedBottom (8).withTrimmedTop (8);
    title.setBounds (head.removeFromLeft (190));
    // yhden algoritmin pluginissa (Sadekone) valitsinta ei näytetä
    const bool many = proc.getInfo().defs.size() > 1;
    prevBtn.setVisible (many); algoBox.setVisible (many); nextBtn.setVisible (many);
    if (many)
    {
        prevBtn.setBounds (head.removeFromLeft (30).reduced (0, 2));
        algoBox.setBounds (head.removeFromLeft (230).reduced (4, 2));
        nextBtn.setBounds (head.removeFromLeft (30).reduced (0, 2));
        head.removeFromLeft (8);
    }
    resetBtn.setBounds (head.removeFromLeft (90).reduced (0, 2));
    divBox.setBounds (head.removeFromRight (90).reduced (2, 2));
    syncBtn.setBounds (head.removeFromRight (100));
    head.removeFromRight (8);
    freezeBtn.setBounds (head.removeFromRight (100));

    desc.setBounds (r.removeFromTop (kDesc).reduced (2, 4));

    auto strip=r.removeFromTop(33).reduced(3,2);
    undo.setBounds(strip.removeFromLeft(94).reduced(2,0));
    redo.setBounds(strip.removeFromLeft(119).reduced(2,0));
    compare.setBounds(strip.removeFromLeft(150).reduced(2,0));
    save.setBounds(strip.removeFromRight(114).reduced(2,0));
    load.setBounds(strip.removeFromRight(98).reduced(2,0));
    auto gb = r.removeFromTop (kGlobalH).reduced (0, 4);
    gGlobal.setBounds (gb);
    {
        auto in = gb.reduced (10).withTrimmedTop (16);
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
        const int gw = macroKnob ? jmin (kCellW, in.getWidth() / jmax (1, (int) globals.size())) : kCellW;
        for (auto& c : globals)
        {
            auto cell = in.removeFromLeft (gw);
            c->label.setBounds (cell.removeFromTop (16));
            c->slider->setBounds (cell);
        }
    }

    scope.setBounds(r.removeFromTop(scope.height()).reduced(0,3));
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
        const int nw = jmin (52, nr.getWidth() / 12);
        for (auto* c : notes) c->toggle->setBounds (nr.removeFromLeft (nw).reduced (2, 0));
    }
}
} // namespace fxp
