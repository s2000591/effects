#pragma once
#include "FxProcessor.h"
#include "../UI/FxPanel.h"
namespace fxp {
class FxEditor final : public kh::ui::PluginSurface {
public:
    explicit FxEditor (FxProcessor&, juce::File root = kh::ui::appearanceFolder());
};
}
