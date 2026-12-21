// FRAKTOR — (c) fiftONE3 — RoutingViews.h
// Routing strip, signal-path diagram, multiband crossover editor and the
// routing / multiband detail page.
#pragma once

#include "Widgets.h"

namespace fraktor::ui
{

/** Draws the current signal path (IN -> engines -> OUT) from the parameters. */
class RoutingDiagram : public juce::Component, public juce::SettableTooltipClient
{
public:
    RoutingDiagram(UI& ui, bool compact);
    void paint(juce::Graphics&) override;
    void mouseUp(const juce::MouseEvent&) override { if (onClick) onClick(); }
    std::function<void()> onClick;
private:
    UI& ui;
    bool compact;
};

class CrossoverView : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit CrossoverView(UI& ui);
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
private:
    float xForFreq(float f) const;
    float freqForX(float x) const;
    UI& ui;
    int dragging = -1;
};

class RoutingStrip : public juce::Component
{
public:
    explicit RoutingStrip(UI& ui);
    void paint(juce::Graphics&) override;
    void resized() override;
    std::function<void(int band)> onOpenDetail;     // band -1 = routing page
private:
    UI& ui;
    ChoiceButtons mode;
    RoutingDiagram diagram;
    ParamButton mbOn;
    juce::TextButton low { "LOW" }, mid { "MID" }, high { "HIGH" }, expand { "DETAIL" };
};

class RoutingDetail : public juce::Component
{
public:
    explicit RoutingDetail(UI& ui);
    void paint(juce::Graphics&) override;
    void resized() override;
    void highlightBand(int band) { highlighted = band; repaint(); }
    void refresh();
    std::function<void()> onClose;
private:
    struct BandColumn
    {
        std::unique_ptr<ParamButton> on, solo, bypass;
        std::unique_ptr<ParamCombo> engine;
        std::unique_ptr<Knob> drive, mix, out;
    };
    UI& ui;
    RoutingDiagram diagram;
    ParamCombo order, link2, link3;
    Knob levelClassic, levelTube, levelExp;
    ParamButton mbOn;
    CrossoverView crossover;
    BandColumn bands[3];
    juce::TextButton close { "CLOSE" };
    int highlighted = -1;
};

} // namespace fraktor::ui
