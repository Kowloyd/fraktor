// FRAKTOR — (c) fiftONE3 — GlobalViews.cpp
#include "GlobalViews.h"
#include "../Plugin/PluginProcessor.h"
#include "../Plugin/ParameterLayout.h"

namespace fraktor::ui
{

using namespace colours;

// ============================================================================ GlobalSection
GlobalSection::GlobalSection(UI& u)
    : ui(u),
      input(u, PID::GlobalInput, "INPUT"), lowCut(u, PID::GlobalLowCut, "LOW CUT"), highCut(u, PID::GlobalHighCut, "HIGH CUT"),
      tone(u, PID::GlobalTone, "TONE"), width(u, PID::GlobalWidth, "WIDTH"), mix(u, PID::GlobalMix, "DRY / WET", true),
      ceiling(u, PID::GlobalCeiling, "CEILING"), output(u, PID::GlobalOutput, "OUTPUT")
{
    for (auto* k : { &input, &lowCut, &highCut, &tone, &width, &mix, &ceiling, &output }) addAndMakeVisible(k);
    addAndMakeVisible(inMeter);
    addAndMakeVisible(outMeter);
    inMeter.setTooltip("Input level (after the input gain)");
    outMeter.setTooltip("Output level");
}

void GlobalSection::updateStatus()
{
    auto& gp = ui.proc.core().global();
    inMeter.setLevel(gp.inputPeak());
    outMeter.setLevel(gp.outputPeak());
    limGr = gp.limiterGainReductionDb();
    agDb = gp.autoGainDb();
    repaint(getWidth() - 200, getHeight() - 22, 160, 18);
}

void GlobalSection::paint(juce::Graphics& g)
{
    FraktorLookAndFeel::drawPanel(g, getLocalBounds().toFloat());
    drawCaption(g, "GLOBAL", { 16, 6, 100, 18 }, juce::Justification::centredLeft, 13.f);
    g.setColour(edge);
    for (int x : { 330, 620, 840 }) g.drawVerticalLine(x, 14.f, static_cast<float>(getHeight()) - 14.f);
    g.setFont(uiFont(10.5f, true));
    g.setColour(textDim);
    g.drawText("IN", 18, getHeight() - 18, 30, 14, juce::Justification::centred);
    g.drawText("OUT", getWidth() - 48, getHeight() - 18, 30, 14, juce::Justification::centred);
    juce::String st;
    if (limGr > 0.05f) st << "LIM -" << juce::String(limGr, 1) << " dB   ";
    if (ui.proc.getParamPlain(PID::GlobalAutoGain) > 0.5f) st << "AUTO " << juce::String(agDb, 1) << " dB";
    g.setColour(amber);
    g.drawText(st, getWidth() - 200, getHeight() - 22, 140, 18, juce::Justification::centredRight);
}

void GlobalSection::resized()
{
    const int h = getHeight();
    inMeter.setBounds(26, 28, 14, h - 50);                    // below the GLOBAL caption
    outMeter.setBounds(getWidth() - 40, 28, 14, h - 50);
    const int kw = 92, kh = h - 16, y = 8;
    input.setBounds(60, y, kw, kh);
    lowCut.setBounds(150, y, kw, kh);
    highCut.setBounds(236, y, kw, kh);
    tone.setBounds(350, y, kw, kh);
    width.setBounds(450, y, kw, kh);
    mix.setBounds(650, y - 2, 150, kh + 4);
    ceiling.setBounds(880, y, kw, kh);
    output.setBounds(980, y, kw, kh);
}

// ============================================================================ BottomBar
BottomBar::BottomBar(UI& u)
    : ui(u), oversampling(u, PID::GlobalOversampling),
      eco(u, PID::GlobalEco, "ECO"), delta(u, PID::GlobalDelta, "DELTA"), autoGain(u, PID::GlobalAutoGain, "AUTO GAIN"),
      limiter(u, PID::GlobalLimiter, "LIMITER"), bypass(u, PID::GlobalBypass, "BYPASS")
{
    for (juce::Component* c : std::initializer_list<juce::Component*> { &oversampling, &eco, &delta, &autoGain, &limiter, &bypass, &randomize, &presets })
        addAndMakeVisible(c);
    eco.setTooltip("CPU-conscious mode: caps oversampling at 4x, spectral FFT at 1024, 16 grains");
    delta.setTooltip("Delta monitoring: hear only what FRAKTOR adds or removes");
    randomize.setTooltip("Randomize all unlocked parameters (right-click a knob to lock it)");
    randomize.onClick = [this] { ui.proc.randomize(); };
    presets.onClick = [this] { if (onPresets) onPresets(); };
}

void BottomBar::paint(juce::Graphics& g)
{
    FraktorLookAndFeel::drawPanel(g, getLocalBounds().toFloat(), false);
    drawCaption(g, "OVERSAMPLING", { 16, 0, 120, getHeight() }, juce::Justification::centredLeft, 13.f);
}

void BottomBar::resized()
{
    auto r = getLocalBounds().reduced(8, 7);
    r.removeFromLeft(124);
    oversampling.setBounds(r.removeFromLeft(80));
    r.removeFromLeft(14);
    eco.setBounds(r.removeFromLeft(64));
    r.removeFromLeft(30);
    delta.setBounds(r.removeFromLeft(90));
    r.removeFromLeft(8);
    autoGain.setBounds(r.removeFromLeft(110));
    r.removeFromLeft(8);
    limiter.setBounds(r.removeFromLeft(96));
    r.removeFromLeft(8);
    bypass.setBounds(r.removeFromLeft(96));
    presets.setBounds(r.removeFromRight(180));
    r.removeFromRight(8);
    randomize.setBounds(r.removeFromRight(120));
}

// ============================================================================ Footer
void Footer::paint(juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff121110));
    g.fillRect(r);
    g.setColour(edge);
    g.drawLine(0.f, 0.5f, r.getRight(), 0.5f);

    const juce::String brand = "fiftONE3";
    g.setFont(uiFont(17.f, true));
    const float cx = r.getCentreX();
    g.setColour(aluminium.withAlpha(0.5f));
    g.drawLine(cx - 170.f, r.getCentreY(), cx - 62.f, r.getCentreY(), 1.f);
    g.drawLine(cx + 62.f, r.getCentreY(), cx + 170.f, r.getCentreY(), 1.f);
    g.setColour(text);
    g.drawText(brand, r.withSizeKeepingCentre(120.f, r.getHeight()).toNearestInt(), juce::Justification::centred);

    g.setFont(uiFont(10.f, true));
    g.setColour(textDim);
    g.drawText("FRAKTOR  -  CONTROLLED DESTRUCTION", r.reduced(16.f, 0.f).toNearestInt(), juce::Justification::centredLeft);
    g.drawText(juce::String("v") + JucePlugin_VersionString, r.reduced(16.f, 0.f).toNearestInt(), juce::Justification::centredRight);
}

} // namespace fraktor::ui
