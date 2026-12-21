// FRAKTOR — (c) fiftONE3 — FraktorLookAndFeel.cpp
#include "FraktorLookAndFeel.h"
#include "../Plugin/ParameterLayout.h"

namespace fraktor::ui
{

using namespace colours;

FraktorLookAndFeel::FraktorLookAndFeel()
{
    setColour(juce::ResizableWindow::backgroundColourId, background);
    setColour(juce::Label::textColourId, text);
    setColour(juce::TextButton::textColourOffId, text);
    setColour(juce::TextButton::textColourOnId, juce::Colour(0xff1a1206));
    setColour(juce::ComboBox::textColourId, text);
    setColour(juce::ComboBox::backgroundColourId, display);
    setColour(juce::ComboBox::outlineColourId, edge);
    setColour(juce::ComboBox::arrowColourId, text);
    setColour(juce::PopupMenu::backgroundColourId, panel);
    setColour(juce::PopupMenu::textColourId, text);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, amberDim);
    setColour(juce::PopupMenu::highlightedTextColourId, text);
    setColour(juce::TextEditor::backgroundColourId, display);
    setColour(juce::TextEditor::textColourId, text);
    setColour(juce::TextEditor::outlineColourId, edge);
    setColour(juce::TextEditor::focusedOutlineColourId, amber);
    setColour(juce::ListBox::backgroundColourId, display);
    setColour(juce::ScrollBar::thumbColourId, edge);
    setColour(juce::Slider::textBoxTextColourId, text);
    setColour(juce::Slider::textBoxBackgroundColourId, display);
    setColour(juce::Slider::textBoxOutlineColourId, edge);
    setColour(juce::BubbleComponent::backgroundColourId, panelLight);
    setColour(juce::BubbleComponent::outlineColourId, amber);
    setColour(juce::TooltipWindow::textColourId, text);
    setColour(juce::AlertWindow::backgroundColourId, panel);
    setColour(juce::AlertWindow::textColourId, text);
}

void FraktorLookAndFeel::drawPanel(juce::Graphics& g, juce::Rectangle<float> r, bool raised)
{
    juce::ColourGradient grad(raised ? panelLight : panel, r.getX(), r.getY(),
                              raised ? panel : background, r.getX(), r.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(r, 6.f);
    g.setColour(edge);
    g.drawRoundedRectangle(r.reduced(0.5f), 6.f, 1.f);
    g.setColour(juce::Colours::white.withAlpha(0.04f));
    g.drawLine(r.getX() + 6.f, r.getY() + 1.5f, r.getRight() - 6.f, r.getY() + 1.5f, 1.f);
}

void FraktorLookAndFeel::drawScrew(juce::Graphics& g, juce::Point<float> c)
{
    g.setColour(juce::Colour(0xff2f2d2a));
    g.fillEllipse(c.x - 3.5f, c.y - 3.5f, 7.f, 7.f);
    g.setColour(edge.brighter(0.3f));
    g.drawEllipse(c.x - 3.5f, c.y - 3.5f, 7.f, 7.f, 0.8f);
    g.drawLine(c.x - 2.f, c.y, c.x + 2.f, c.y, 0.8f);
}

void FraktorLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos,
                                          float a0, float a1, juce::Slider& s)
{
    const bool cream = s.getProperties()["cream"];
    const float mod = static_cast<float>(static_cast<double>(s.getProperties()["mod"]));
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(w), static_cast<float>(h)).reduced(2.f);
    const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f - 5.f;
    const auto c = bounds.getCentre();
    const float angle = a0 + pos * (a1 - a0);

    // dot ring
    const int dots = 11;
    for (int i = 0; i < dots; ++i)
    {
        const float t = static_cast<float>(i) / (dots - 1);
        const float a = a0 + t * (a1 - a0);
        const auto p = c.getPointOnCircumference(radius + 4.f, a);
        g.setColour(t <= pos + 1.0e-3f ? text.withAlpha(0.9f) : textDim.withAlpha(0.35f));
        g.fillEllipse(p.x - 1.2f, p.y - 1.2f, 2.4f, 2.4f);
    }

    // modulation arc (motion destinations)
    if (std::abs(mod) > 1.0e-4f && s.isEnabled())
    {
        const float m0 = angle, m1 = juce::jlimit(a0, a1, a0 + juce::jlimit(0.f, 1.f, pos + mod) * (a1 - a0));
        juce::Path arc;
        arc.addCentredArc(c.x, c.y, radius + 1.5f, radius + 1.5f, 0.f, std::min(m0, m1), std::max(m0, m1), true);
        g.setColour(amber);
        g.strokePath(arc, juce::PathStrokeType(2.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // body
    const float r = radius - 2.f;
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillEllipse(c.x - r, c.y - r + 2.f, r * 2.f, r * 2.f);                  // drop shadow
    juce::ColourGradient body(cream ? knobCream.brighter(0.15f) : juce::Colour(0xff2a2a2a), c.x, c.y - r,
                              cream ? knobCream.darker(0.35f) : knobBlack, c.x, c.y + r, false);
    g.setGradientFill(body);
    g.fillEllipse(c.x - r, c.y - r, r * 2.f, r * 2.f);
    g.setColour(cream ? juce::Colour(0xff9c9484) : juce::Colour(0xff3c3c3c));
    g.drawEllipse(c.x - r, c.y - r, r * 2.f, r * 2.f, 1.f);
    const float ri = r * 0.78f;
    juce::ColourGradient cap(cream ? knobCream : juce::Colour(0xff1f1f1f), c.x, c.y - ri,
                             cream ? knobCream.darker(0.2f) : juce::Colour(0xff0b0b0b), c.x, c.y + ri, false);
    g.setGradientFill(cap);
    g.fillEllipse(c.x - ri, c.y - ri, ri * 2.f, ri * 2.f);

    // pointer
    const auto p0 = c.getPointOnCircumference(r * 0.30f, angle);
    const auto p1 = c.getPointOnCircumference(r * 0.86f, angle);
    g.setColour(! s.isEnabled() ? textDim : (cream ? juce::Colour(0xff1b1b1b) : juce::Colours::white.withAlpha(0.92f)));
    g.drawLine({ p0, p1 }, std::max(1.6f, r * 0.09f));
}

void FraktorLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                          juce::Slider::SliderStyle, juce::Slider& s)
{
    const auto r = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y) + h * 0.5f - 3.f,
                                          static_cast<float>(w), 6.f);
    g.setColour(display);
    g.fillRoundedRectangle(r, 3.f);
    g.setColour(edge);
    g.drawRoundedRectangle(r, 3.f, 1.f);
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float zero = bipolar ? r.getX() + r.getWidth() * 0.5f : r.getX();
    const float px = juce::jlimit(r.getX(), r.getRight(), pos);
    g.setColour(amber);
    g.fillRoundedRectangle(juce::Rectangle<float>(std::min(zero, px), r.getY() + 1.f, std::abs(px - zero), r.getHeight() - 2.f), 2.f);
    g.setColour(text);
    g.fillRoundedRectangle(px - 2.f, r.getY() - 3.f, 4.f, r.getHeight() + 6.f, 1.5f);
}

void FraktorLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                              bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced(1.f);
    const bool on = b.getToggleState();
    if (on)
    {
        juce::ColourGradient grad(amber.brighter(0.25f), r.getX(), r.getY(), amber.darker(0.35f), r.getX(), r.getBottom(), false);
        g.setGradientFill(grad);
    }
    else
    {
        juce::ColourGradient grad(juce::Colour(0xff2d2b28), r.getX(), r.getY(), juce::Colour(0xff191816), r.getX(), r.getBottom(), false);
        g.setGradientFill(grad);
    }
    g.fillRoundedRectangle(r, 4.f);
    g.setColour(on ? amber.brighter(0.4f).withAlpha(0.8f) : (highlighted ? aluminium : edge));
    g.drawRoundedRectangle(r, 4.f, down ? 1.6f : 1.f);
}

void FraktorLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont(uiFont(std::min(14.f, b.getHeight() * 0.48f), true));
    g.setColour(b.getToggleState() ? juce::Colour(0xff1a1206) : (b.isEnabled() ? text : textDim));
    g.drawFittedText(b.getButtonText(), b.getLocalBounds().reduced(4, 1), juce::Justification::centred, 1);
}

void FraktorLookAndFeel::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float>(0.f, 0.f, static_cast<float>(w), static_cast<float>(h)).reduced(0.5f);
    g.setColour(display);
    g.fillRoundedRectangle(r, 4.f);
    g.setColour(box.hasKeyboardFocus(true) ? amber.withAlpha(0.7f) : edge);
    g.drawRoundedRectangle(r, 4.f, 1.f);
    juce::Path arrow;
    const float ax = static_cast<float>(w) - 14.f, ay = static_cast<float>(h) * 0.5f;
    arrow.addTriangle(ax - 4.f, ay - 2.f, ax + 4.f, ay - 2.f, ax, ay + 3.f);
    g.setColour(box.isEnabled() ? text : textDim);
    g.fillPath(arrow);
}

juce::Font FraktorLookAndFeel::getComboBoxFont(juce::ComboBox& b) { return uiFont(std::min(15.f, b.getHeight() * 0.58f)); }
juce::Font FraktorLookAndFeel::getPopupMenuFont() { return uiFont(15.f); }
juce::Font FraktorLookAndFeel::getLabelFont(juce::Label&) { return uiFont(13.f); }

void FraktorLookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
    label.setBounds(6, 1, box.getWidth() - 26, box.getHeight() - 2);
    label.setFont(getComboBoxFont(box));
}

void FraktorLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int w, int h)
{
    g.fillAll(panel);
    g.setColour(edge);
    g.drawRect(0, 0, w, h, 1);
}

void FraktorLookAndFeel::drawTooltip(juce::Graphics& g, const juce::String& t, int w, int h)
{
    g.fillAll(panelLight);
    g.setColour(amber.withAlpha(0.6f));
    g.drawRect(0, 0, w, h, 1);
    g.setColour(text);
    g.setFont(uiFont(13.f));
    g.drawFittedText(t, 6, 2, w - 12, h - 4, juce::Justification::centredLeft, 4);
}

} // namespace fraktor::ui
