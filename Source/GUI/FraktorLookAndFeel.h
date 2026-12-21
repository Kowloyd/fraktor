// FRAKTOR — (c) fiftONE3 — FraktorLookAndFeel.h
// Industrial dark anthracite / matte black hardware look with aluminium
// details, cream accents and amber indicators.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace fraktor::ui
{

namespace colours
{
    const juce::Colour background  { 0xff181716 };
    const juce::Colour panel       { 0xff23221f };
    const juce::Colour panelLight  { 0xff2c2a27 };
    const juce::Colour edge        { 0xff3b3935 };
    const juce::Colour aluminium   { 0xff8d8a84 };
    const juce::Colour text        { 0xffe6dccb };
    const juce::Colour textDim     { 0xff958d82 };
    const juce::Colour amber       { 0xffeaa23b };
    const juce::Colour amberDim    { 0xff6f4c1c };
    const juce::Colour knobBlack   { 0xff111111 };
    const juce::Colour knobCream   { 0xffe8e0cf };
    const juce::Colour display     { 0xff0f0e0d };
    const juce::Colour warning     { 0xffd2553a };
}

class FraktorLookAndFeel : public juce::LookAndFeel_V4
{
public:
    FraktorLookAndFeel();

    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos,
                          float startAngle, float endAngle, juce::Slider&) override;
    void drawLinearSlider(juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                          juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    void drawComboBox(juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont(juce::Label&) override;
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    void drawPopupMenuBackground(juce::Graphics&, int w, int h) override;
    void drawTooltip(juce::Graphics&, const juce::String& text, int w, int h) override;

    static void drawPanel(juce::Graphics&, juce::Rectangle<float> r, bool raised = true);
    static void drawScrew(juce::Graphics&, juce::Point<float> c);
};

} // namespace fraktor::ui
