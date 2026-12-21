// FRAKTOR — (c) fiftONE3 — EnginePanels.h
// CLASSIC / TUBE / EXPERIMENTAL engine panels: ON/OFF, engine status display,
// algorithm, main controls (large) and secondary controls (small).
#pragma once

#include "Widgets.h"

namespace fraktor::ui
{

class EnginePanel : public juce::Component
{
public:
    enum class Kind { Classic, Tube, Experimental };
    struct KnobDef { PID pid; const char* label; bool cream; };

    EnginePanel(UI& ui, Kind kind);
    void paint(juce::Graphics&) override;
    void resized() override;
    void updateStatus();                         // called by the editor timer

private:
    void paintDisplay(juce::Graphics&, juce::Rectangle<float>);

    UI& ui;
    Kind kind;
    juce::String title;
    PowerButton power;
    std::unique_ptr<ParamCombo> algo;
    juce::OwnedArray<Knob> big, small;
    juce::Rectangle<int> displayArea, chainArea;
    float level = 0.f, gr = 0.f;
    float history[24] {};
    int historyPos = 0;
    juce::String chainText;
};

} // namespace fraktor::ui
