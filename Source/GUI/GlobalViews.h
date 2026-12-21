// FRAKTOR — (c) fiftONE3 — GlobalViews.h
// Global processing section, bottom control bar and the fiftONE3 footer.
#pragma once

#include "Widgets.h"

namespace fraktor::ui
{

class GlobalSection : public juce::Component
{
public:
    explicit GlobalSection(UI& ui);
    void paint(juce::Graphics&) override;
    void resized() override;
    void updateStatus();
private:
    UI& ui;
    Knob input, lowCut, highCut, tone, width, mix, ceiling, output;
    LevelMeter inMeter, outMeter;
    float limGr = 0.f, agDb = 0.f;
};

class BottomBar : public juce::Component
{
public:
    explicit BottomBar(UI& ui);
    void paint(juce::Graphics&) override;
    void resized() override;
    std::function<void()> onPresets;
private:
    UI& ui;
    ParamCombo oversampling;
    ParamButton eco, delta, autoGain, limiter, bypass;
    juce::TextButton randomize { "RANDOMIZE" }, presets { "PRESETS" };
};

class Footer : public juce::Component
{
public:
    void paint(juce::Graphics&) override;
};

} // namespace fraktor::ui
