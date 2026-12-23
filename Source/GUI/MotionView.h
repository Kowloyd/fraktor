// FRAKTOR — (c) fiftONE3 — MotionView.h
// MOTION RHYTHMIC DESIGNER page:
//   channel selector A-D, STEP editor (value / probability / velocity /
//   length / repeat / accent / skip lanes), SHAPE (shape, sync, phase,
//   acceleration/deceleration), DRAW (free-hand custom curve), EVOLVE
//   (mutation, evolution, variation, seed, randomize, motion presets),
//   timing row, 8 modulation destinations per channel, modulation overview.
#pragma once

#include "Widgets.h"
#include "../Motion/MotionPattern.h"

namespace fraktor::ui
{

class StepEditor : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum class Lane { Value = 0, Prob, Velocity, Length, Repeat, Accent, Skip, Count };
    explicit StepEditor(UI& ui);
    void setChannel(int c) { channel = c; repaint(); }
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
private:
    void edit(juce::Point<float> p, bool isDown);
    juce::Rectangle<float> barArea() const;
    UI& ui;
    int channel = 0;
    Lane lane = Lane::Value;
    juce::OwnedArray<juce::TextButton> laneButtons;
    bool toggleTarget = false;
};

class DrawEditor : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit DrawEditor(UI& ui);
    void setChannel(int c) { channel = c; repaint(); }
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
private:
    void drawAt(juce::Point<float> p, bool start);
    juce::Rectangle<float> area() const;
    std::array<std::atomic<float>, kCurvePoints>& activeCurve();
    UI& ui;
    int channel = 0, lastIndex = -1;
    float lastValue = 0.f;
    bool envelopeTarget = false;        // false: Custom Curve shape, true: Custom accel/decel envelope
    juce::TextButton target { "SHAPE CURVE" }, smooth { "SMOOTH" }, fromSteps { "FROM STEPS" }, clear { "RESET" };
};

class MotionView : public juce::Component
{
public:
    explicit MotionView(UI& ui);
    void paint(juce::Graphics&) override;
    void resized() override;
    void updateStatus();
    void setChannel(int c);
private:
    void setTab(int t);
    void buildChannelControls();

    UI& ui;
    int channel = 0, tab = 0;
    std::unique_ptr<PowerButton> power;
    juce::TextButton chButtons[kNumMotionChannels];
    juce::TextButton tabButtons[4];
    StepEditor steps;
    DrawEditor draw;

    // SHAPE tab
    juce::Component shapePage, evolvePage;
    std::unique_ptr<ParamCombo> shape, envMode, rate;
    std::unique_ptr<ParamButton> sync, loop, lock;
    std::unique_ptr<Knob> hz, phase, smoothK, envStart, envEnd, hold;
    // EVOLVE tab
    std::unique_ptr<Knob> mutation, evolve, variation, randDepth, seed;
    juce::TextButton randomizeBtn { "RANDOMIZE PATTERN" }, resetBtn { "RESET PATTERN" }, presetLoad { "LOAD MOTION PRESET" };
    juce::ComboBox presetBox;
    // timing row
    std::unique_ptr<Knob> stepsK, swing, accel, decel, curve, humanize, prob;
    juce::TextButton dice { "DICE" };
    // destinations
    struct DestRow { std::unique_ptr<ParamCombo> target; juce::Slider depth; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att; juce::TextButton clear { "x" }; };
    DestRow dest[kNumMotionDest];
    // overview
    static constexpr int kHistory = 96;
    float history[kNumMotionChannels][kHistory] {};
    int historyPos = 0;
    juce::Rectangle<int> overviewArea, destArea;
};

} // namespace fraktor::ui
