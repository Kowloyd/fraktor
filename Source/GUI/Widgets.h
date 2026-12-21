// FRAKTOR — (c) fiftONE3 — Widgets.h
// Parameter-bound controls. Every control here is attached to a real host
// parameter (no decorative controls).
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include "FraktorLookAndFeel.h"
#include "../Parameters/ParamTable.h"

class FraktorProcessor;

namespace fraktor::ui
{

class Knob;

/** Shared GUI context. */
struct UI
{
    explicit UI(FraktorProcessor& p) : proc(p) {}
    FraktorProcessor& proc;
    juce::Array<juce::Component::SafePointer<Knob>> knobs;
};

// --------------------------------------------------------------------------
class Knob : public juce::Component, public juce::SettableTooltipClient
{
public:
    Knob(UI& ui, PID p, const juce::String& label, bool cream = false);
    ~Knob() override;
    void rebind(PID p);                               // used by per-channel views
    PID  pid() const noexcept { return param; }
    void setModOffset(float offset);
    void setLabel(const juce::String& l) { labelText = l; repaint(); }

    void resized() override;
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;

    juce::Slider slider;

private:
    UI& ui;
    PID param;
    juce::String labelText;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    float modOffset = 0.f;
};

// --------------------------------------------------------------------------
class ParamButton : public juce::TextButton
{
public:
    ParamButton(UI& ui, PID p, const juce::String& text);
    void rebind(PID p);
private:
    UI& ui;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

// --------------------------------------------------------------------------
class PowerButton : public juce::Button
{
public:
    PowerButton(UI& ui, PID p);
    void rebind(PID p);
    void paintButton(juce::Graphics&, bool highlighted, bool down) override;
private:
    UI& ui;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

// --------------------------------------------------------------------------
class ParamCombo : public juce::ComboBox
{
public:
    ParamCombo(UI& ui, PID p);
    void rebind(PID p);
private:
    UI& ui;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

// --------------------------------------------------------------------------
/** A row of exclusive buttons bound to one choice parameter. */
class ChoiceButtons : public juce::Component
{
public:
    ChoiceButtons(UI& ui, PID p, const juce::StringArray& labels);
    void resized() override;
    std::function<void(int)> onSelect;
private:
    void update(float value);
    UI& ui;
    PID param;
    juce::OwnedArray<juce::TextButton> buttons;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};

// --------------------------------------------------------------------------
class LevelMeter : public juce::Component, public juce::SettableTooltipClient
{
public:
    void setLevel(float linearPeak);
    void paint(juce::Graphics&) override;
private:
    float level = 0.f, hold = 0.f;
};

/** Small engraved section caption. */
void drawCaption(juce::Graphics& g, const juce::String& text, juce::Rectangle<int> r,
                 juce::Justification j = juce::Justification::centredLeft, float size = 15.f);

} // namespace fraktor::ui
