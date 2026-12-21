// FRAKTOR — (c) fiftONE3 — Widgets.cpp
#include "Widgets.h"
#include "../Plugin/PluginProcessor.h"
#include "../Plugin/ParameterLayout.h"

namespace fraktor::ui
{

using namespace colours;

void drawCaption(juce::Graphics& g, const juce::String& t, juce::Rectangle<int> r, juce::Justification j, float size)
{
    g.setFont(uiFont(size, true));
    g.setColour(text.withAlpha(0.92f));
    g.drawFittedText(t, r, j, 1);
}

// ============================================================================ Knob
Knob::Knob(UI& u, PID p, const juce::String& label, bool cream) : ui(u), param(p), labelText(label)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
    slider.setPopupDisplayEnabled(true, true, nullptr, 1200);
    slider.getProperties().set("cream", cream);
    slider.getProperties().set("mod", 0.0);
    slider.addMouseListener(this, false);
    addAndMakeVisible(slider);
    ui.knobs.add(this);
    rebind(p);
}

Knob::~Knob() { attachment.reset(); }

void Knob::rebind(PID p)
{
    param = p;
    attachment.reset();
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(ui.proc.apvts, paramId(p), slider);
    slider.setDoubleClickReturnValue(true, spec(p).def);
    setTooltip(juce::String(spec(p).name) + "  (double-click: default, right-click: lock / reset)");
    repaint();
}

void Knob::setModOffset(float off)
{
    if (std::abs(off - modOffset) < 1.0e-3f) return;
    modOffset = off;
    slider.getProperties().set("mod", static_cast<double>(off));
    slider.repaint();
}

void Knob::resized()
{
    auto r = getLocalBounds();
    slider.setBounds(r.removeFromTop(r.getHeight() - 15));
}

void Knob::paint(juce::Graphics& g)
{
    auto r = getLocalBounds().removeFromBottom(15);
    g.setFont(uiFont(getWidth() < 70 ? 9.5f : 12.5f, true));            // small knobs: compact labels
    g.setColour(text.withAlpha(0.88f));
    g.drawFittedText(labelText, r, juce::Justification::centred, 1, 0.8f);
    if (ui.proc.isLocked(param))
    {
        g.setColour(amber);
        g.fillRoundedRectangle(static_cast<float>(getWidth()) - 9.f, 2.f, 6.f, 5.f, 1.f);
        g.drawRoundedRectangle(static_cast<float>(getWidth()) - 8.f, -1.f, 4.f, 5.f, 2.f, 1.f);
    }
}

void Knob::mouseDown(const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu()) return;
    juce::PopupMenu m;
    const bool lockedNow = ui.proc.isLocked(param);
    m.addItem(1, lockedNow ? "Unlock (randomizer)" : "Lock (randomizer)");
    m.addItem(2, "Reset to default");
    juce::Component::SafePointer<Knob> safe(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&slider), [safe, lockedNow](int r) {
        if (safe == nullptr) return;
        if (r == 1) { safe->ui.proc.setLocked(safe->param, ! lockedNow); safe->repaint(); }
        if (r == 2) safe->ui.proc.setParamPlain(safe->param, spec(safe->param).def);
    });
}

// ============================================================================ ParamButton
ParamButton::ParamButton(UI& u, PID p, const juce::String& t) : juce::TextButton(t), ui(u)
{
    setClickingTogglesState(true);
    rebind(p);
}

void ParamButton::rebind(PID p)
{
    attachment.reset();
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(ui.proc.apvts, paramId(p), *this);
    setTooltip(spec(p).name);
}

// ============================================================================ PowerButton
PowerButton::PowerButton(UI& u, PID p) : juce::Button("power"), ui(u)
{
    setClickingTogglesState(true);
    rebind(p);
}

void PowerButton::rebind(PID p)
{
    attachment.reset();
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(ui.proc.apvts, paramId(p), *this);
    setTooltip(spec(p).name);
}

void PowerButton::paintButton(juce::Graphics& g, bool highlighted, bool)
{
    auto r = getLocalBounds().toFloat().reduced(1.5f);
    const bool on = getToggleState();
    juce::ColourGradient grad(on ? amber.brighter(0.2f) : juce::Colour(0xff2c2a27), r.getX(), r.getY(),
                              on ? amber.darker(0.4f) : juce::Colour(0xff151413), r.getX(), r.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(r, 5.f);
    g.setColour(on ? amber.brighter(0.5f) : (highlighted ? aluminium : edge));
    g.drawRoundedRectangle(r, 5.f, 1.f);
    const auto c = r.getCentre();
    const float rad = r.getHeight() * 0.26f;
    juce::Path icon;
    icon.addCentredArc(c.x, c.y + 1.f, rad, rad, 0.f, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
    g.setColour(on ? juce::Colour(0xff1a1206) : textDim);
    g.strokePath(icon, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.drawLine(c.x, c.y - rad - 1.5f, c.x, c.y + 0.5f, 1.8f);
}

// ============================================================================ ParamCombo
ParamCombo::ParamCombo(UI& u, PID p) : ui(u) { rebind(p); }

void ParamCombo::rebind(PID p)
{
    attachment.reset();
    clear(juce::dontSendNotification);
    const auto choices = choiceList(spec(p));
    for (size_t i = 0; i < choices.size(); ++i)
        addItem(juce::String(choices[i]), static_cast<int>(i) + 1);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(ui.proc.apvts, paramId(p), *this);
    setTooltip(spec(p).name);
}

// ============================================================================ ChoiceButtons
ChoiceButtons::ChoiceButtons(UI& u, PID p, const juce::StringArray& labels) : ui(u), param(p)
{
    for (int i = 0; i < labels.size(); ++i)
    {
        auto* b = buttons.add(new juce::TextButton(labels[i]));
        b->setTooltip(juce::String(spec(p).name) + ": " + labels[i]);
        b->onClick = [this, i] {
            if (attachment) attachment->setValueAsCompleteGesture(static_cast<float>(i));
            if (onSelect) onSelect(i);
        };
        addAndMakeVisible(b);
    }
    attachment = std::make_unique<juce::ParameterAttachment>(*ui.proc.param(p), [this](float v) { update(v); }, &ui.proc.undoManager);
    attachment->sendInitialUpdate();
}

void ChoiceButtons::update(float v)
{
    const int sel = juce::roundToInt(v);
    for (int i = 0; i < buttons.size(); ++i) buttons[i]->setToggleState(i == sel, juce::dontSendNotification);
}

void ChoiceButtons::resized()
{
    auto r = getLocalBounds();
    const int w = r.getWidth() / std::max(1, buttons.size());
    for (auto* b : buttons) b->setBounds(r.removeFromLeft(w).reduced(2, 0));
}

// ============================================================================ LevelMeter
void LevelMeter::setLevel(float pk)
{
    const float db = juce::jlimit(-60.f, 6.f, juce::Decibels::gainToDecibels(pk, -60.f));
    const float v = (db + 60.f) / 66.f;
    level = std::max(v, level * 0.85f);
    hold = std::max(level, hold - 0.01f);
    repaint();
}

void LevelMeter::paint(juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour(display);
    g.fillRoundedRectangle(r, 2.f);
    const int segs = 14;
    const float sh = (r.getHeight() - 4.f) / segs;
    for (int i = 0; i < segs; ++i)
    {
        const float t = static_cast<float>(i + 1) / segs;
        const auto seg = juce::Rectangle<float>(r.getX() + 2.f, r.getBottom() - 2.f - (i + 1) * sh + 1.f, r.getWidth() - 4.f, sh - 1.5f);
        const bool lit = t <= level;
        const juce::Colour c = t > 0.92f ? warning : amber;
        g.setColour(lit ? c : c.withAlpha(0.12f));
        g.fillRect(seg);
    }
    g.setColour(text);
    const float hy = r.getBottom() - 2.f - hold * (r.getHeight() - 4.f);
    g.drawLine(r.getX() + 2.f, hy, r.getRight() - 2.f, hy, 1.f);
}

} // namespace fraktor::ui
