// FRAKTOR — (c) fiftONE3 — ModuleViews.h
// Experimental module navigation (10 modules + MOTION) and the contextual
// module editor (all parameters of the selected module, chain position).
#pragma once

#include "Widgets.h"
#include "../Engines/Experimental/ExperimentalModule.h"

namespace fraktor::ui
{

class ModuleNav : public juce::Component
{
public:
    static constexpr int kMotionRow = kNumModules;
    explicit ModuleNav(UI& ui);
    void paint(juce::Graphics&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void setSelected(int row) { selected = row; repaint(); }
    int  getSelected() const noexcept { return selected; }
    void updateStatus() { repaint(); }
    std::function<void(int)> onSelect;
private:
    juce::Rectangle<int> rowBounds(int row) const;
    static void drawIcon(juce::Graphics&, int row, juce::Rectangle<float>);
    UI& ui;
    int selected = kMotionRow;
};

class ModuleEditor : public juce::Component
{
public:
    explicit ModuleEditor(UI& ui);
    void setModule(int moduleIndex);
    void paint(juce::Graphics&) override;
    void resized() override;
    void updateStatus();
private:
    UI& ui;
    int module = 0;
    std::unique_ptr<PowerButton> power;
    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<ParamCombo> combos;
    juce::OwnedArray<ParamButton> toggles;
    juce::StringArray comboLabels;
    juce::TextButton earlier { "< EARLIER" }, later { "LATER >" };
    float chaosValue = 0.f;
};

} // namespace fraktor::ui
