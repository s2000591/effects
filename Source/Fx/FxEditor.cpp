#include "FxEditor.h"
#define STUDIO_VIEW
#include "../Common/Inspector.h"
#undef STUDIO_VIEW
namespace fxp {
using namespace juce;
class InsertPanel final : public FxPanel
{
public:
    explicit InsertPanel (FxProcessor&);
private:
    void paintOverChildren (juce::Graphics&) override;
    bool isNote (const PSpec& p) const override { return p.type == PType::Toggle && p.style == PStyle::Step; }
    std::vector<float> visBuf;
    Label correction;
    ComboBox page;
    Inspector scope {proc, &page};
    juce::TextButton undo{"Kumoa"}, redo{"Tee uudelleen"}, ab{"A / B"}, save{"Tallenna"}, load{"Avaa"};
    juce::ValueTree other;
    bool comparing = false;
    std::unique_ptr<juce::FileChooser> chooser;
    void preset (bool writing);
    bool isAction (const PSpec& p) const override { return p.style == PStyle::Action; }
    int visual (const AlgoDef& d) const override { return d.visual == 2 ? 2 : 0; }
    bool included (const AlgoDef& d, size_t i) const override {
        return d.id != "volcano" || i < 10 || int ((i - 10) / 12) == page.getSelectedId() - 1;
    }
    void layoutExtras (Rectangle<int>&) override;
    void refreshExtras (bool) override;
};

InsertPanel::InsertPanel (FxProcessor& p) : FxPanel (p, 220)
{
    const auto& info = proc.getInfo();
    if (info.defs.front().id == "trans")
    {
        correction.setJustificationType (Justification::centred);
        correction.setColour (Label::textColourId, look.accent);
        addAndMakeVisible (correction);
    }
    if (info.defs.front().id == "volcano")
    {
        for (int i = 1; i <= 8; ++i) page.addItem ("Oma / Tila " + String (i), i);
        page.setSelectedId (1, dontSendNotification);
        page.onChange = [this] { buildAlgo (0); };
        addAndMakeVisible (page);
    }
    for (auto* b : { &undo, &redo, &ab, &save, &load }) addAndMakeVisible (*b);
    undo.onClick = [this] { proc.history.undo(); };
    redo.onClick = [this] { proc.history.redo(); };
    save.onClick = [this] { preset (true); };
    load.onClick = [this] { preset (false); };
    ab.setTooltip ("Ensimmäinen painallus kopioi A:n B:hen. Vaihda sitten tilojen välillä.");
    ab.onClick = [this] {
        auto current = proc.apvts.copyState();
        if (other.isValid()) proc.apvts.replaceState (other);
        other = current;
        comparing = ! comparing;
        ab.setButtonText (comparing ? "B > A" : "A > B");
        proc.history.clearUndoHistory();
    };
    glob ("mix", "Mix", "%", "Kuiva/käsitelty: 0 = pelkkä kuiva, 100 % = pelkkä käsitelty (kuiva viivekompensoitu)");
    glob ("locut", "Matala leik.", "Hz", "Käsitellyn ylipäästö (20 Hz = ohi)");
    glob ("hicut", "Korkea leik.", "Hz", "Käsitellyn alipäästö (20 kHz = ohi)");
    glob ("width", "Leveys", "%", "Käsitellyn stereoleveys: 0 = mono, 100 % = ennallaan, 200 % = leveä");
    glob ("out", "Ulos", "dB", "Ulostulotaso");
    finishPanel (20, &scope, scope.displayHeight());
}

void InsertPanel::layoutExtras (Rectangle<int>& in)
{
    page.setBounds (algoBox.getBounds());
    correction.setBounds (algoBox.getBounds());
    auto bar = in.removeFromRight (325).reduced (5, 6);
    auto top = bar.removeFromTop (32);
    undo.setBounds (top.removeFromLeft (95).reduced (3, 0));
    redo.setBounds (top.removeFromLeft (130).reduced (3, 0));
    this->ab.setBounds (top.reduced (3, 0));
    auto bottom = bar.removeFromBottom (32);
    load.setBounds (bottom.removeFromLeft (160).reduced (3, 0));
    save.setBounds (bottom.reduced (3, 0));
}

void InsertPanel::refreshExtras (bool)
{
    correction.setColour (Label::textColourId, look.accent);
    if (correction.isVisible())
        correction.setText ("Auto Gain   " + String (proc.compensationDb.load(), 1) + " dB", dontSendNotification);
    undo.setEnabled (proc.history.canUndo());
    redo.setEnabled (proc.history.canRedo());
    if (shown >= 0 && scope.index != shown) scope.select (shown);
    if (visKind) repaint (visArea);
}

void InsertPanel::preset (bool writing)
{
    const String ext = "." + String (JucePlugin_Name).toLowerCase() + ".xml";
    chooser = std::make_unique<FileChooser> (writing ? "Tallenna asetukset" : "Avaa asetukset",
        File::getSpecialLocation (File::userDocumentsDirectory), "*" + ext);
    const int flags = writing ? FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting
                              : FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles;
    chooser->launchAsync (flags, [safe = Component::SafePointer<InsertPanel> (this), writing, ext] (const FileChooser& fc) {
        auto file = fc.getResult();
        if (safe == nullptr || file == File()) return;
        auto& fx = safe->proc;
        bool ok = false;
        if (writing)
        {
            if (! file.getFileName().endsWithIgnoreCase (ext))
            {
                file = file.getSiblingFile (file.getFileName() + ext);
                if (file.existsAsFile()) {
                    AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "Tiedosto on jo olemassa", file.getFullPathName());
                    return;
                }
            }
            XmlElement doc ("EffectsPreset");
            doc.setAttribute ("plugin", JucePlugin_PluginCode);
            doc.addChildElement (fx.apvts.copyState().createXml().release());
            ok = doc.writeTo (file);
        }
        else if (auto doc = XmlDocument::parse (file))
        {
            if (doc->hasTagName ("EffectsPreset") && doc->getIntAttribute ("plugin") == JucePlugin_PluginCode)
                if (auto* node = doc->getChildByName ("PARAMS"))
                {
                    fx.apvts.replaceState (ValueTree::fromXml (*node));
                    fx.history.clearUndoHistory();
                    ok = true;
                }
        }
        if (! ok) AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "Tarkista tiedosto ja plugin", file.getFullPathName());
    });
}

void InsertPanel::paintOverChildren (Graphics& g)
{
    if (! visKind || visArea.isEmpty()) return;
    const auto r = visArea.toFloat();
    g.setColour (look.bg);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (look.edge);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    if (! proc.algoVisual (visBuf) || visBuf.empty()) return;
    if (visKind == 1 && visBuf.size() > 1)
    {
        // käyrä: visBuf = y-arvot x:lle -1..1
        g.setColour (look.edge);
        g.drawLine (r.getCentreX(), r.getY() + 4, r.getCentreX(), r.getBottom() - 4, 1.0f);
        g.drawLine (r.getX() + 4, r.getCentreY(), r.getRight() - 4, r.getCentreY(), 1.0f);
        Path p;
        const int n = (int) visBuf.size();
        const float sc = r.getHeight() * 0.42f;
        const float x0 = r.getX() + 8, w = r.getWidth() - 16;
        for (int i = 0; i < n; ++i)
        {
            const float x = x0 + w * (float) i / (float) (n - 1);
            const float y = r.getCentreY() - jlimit (-1.15f, 1.15f, visBuf[(size_t) i]) * sc;
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        g.setColour (look.accent);
        g.strokePath (p, PathStrokeType (2.0f));
    }
    else if (visKind == 2 && visBuf.size() > 3)
    {
        // ruudukko: [rivit, sarakkeet, nykyinen sarake, solut…]
        const int rows = (int) visBuf[0], cols = (int) visBuf[1], cur = (int) visBuf[2];
        if (rows <= 0 || cols <= 0 || (int) visBuf.size() < 3 + rows * cols) return;
        const auto in = r.reduced (6.0f);
        const float cw = in.getWidth() / (float) cols, ch = in.getHeight() / (float) rows;
        for (int c = 0; c < cols; ++c)
            for (int rr = 0; rr < rows; ++rr)
            {
                const bool on = visBuf[(size_t) (3 + c * rows + rr)] > 0.5f;
                if (! on && c != cur) continue;
                const auto cell = Rectangle<float> (in.getX() + c * cw, in.getBottom() - (rr + 1) * ch, cw - 1.0f, ch - 0.5f);
                g.setColour (on ? (c == cur ? look.accent : look.accent.withAlpha (0.55f)) : look.accent.withAlpha (0.07f));
                g.fillRect (cell);
            }
    }
}


FxEditor::FxEditor (FxProcessor& p, File root)
    : kh::ui::PluginSurface (p, "effects." + p.getName().toLowerCase(), {}, root, std::make_unique<InsertPanel> (p)) {}
} // namespace fxp
