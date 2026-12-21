// FRAKTOR — (c) fiftONE3 — EnginePanels.cpp
#include "EnginePanels.h"
#include "../Plugin/PluginProcessor.h"
#include "../Plugin/ParameterLayout.h"

namespace fraktor::ui
{

using namespace colours;

static PID powerFor(EnginePanel::Kind k)
{
    switch (k)
    {
        case EnginePanel::Kind::Classic: return PID::ClassicOn;
        case EnginePanel::Kind::Tube:    return PID::TubeOn;
        default:                         return PID::ExpOn;
    }
}

EnginePanel::EnginePanel(UI& u, Kind k) : ui(u), kind(k), power(u, powerFor(k))
{
    addAndMakeVisible(power);
    std::vector<KnobDef> b, s;
    switch (k)
    {
        case Kind::Classic:
            title = "CLASSIC";
            algo = std::make_unique<ParamCombo>(ui, PID::ClassicAlgo);
            b = { { PID::ClassicDrive, "DRIVE", false }, { PID::ClassicBias, "BIAS", false }, { PID::ClassicTone, "TONE", false },
                  { PID::ClassicPresence, "PRESENCE", false }, { PID::ClassicMix, "MIX", false } };
            s = { { PID::ClassicInput, "INPUT", false }, { PID::ClassicSymmetry, "SYMMETRY", false }, { PID::ClassicClipping, "CLIPPING", false },
                  { PID::ClassicPreEmph, "PRE-EMPH", false }, { PID::ClassicPostEmph, "POST-EMPH", false }, { PID::ClassicOutput, "OUTPUT", false } };
            break;
        case Kind::Tube:
            title = "TUBE";
            algo = std::make_unique<ParamCombo>(ui, PID::TubeAlgo);
            b = { { PID::TubeDrive, "DRIVE", false }, { PID::TubeBias, "BIAS", false }, { PID::TubeSag, "SAG", false },
                  { PID::TubeWarmth, "WARMTH", true }, { PID::TubeMix, "MIX", false } };
            s = { { PID::TubeInput, "INPUT", false }, { PID::TubeHarmonics, "HARMONICS", false }, { PID::TubeLowSat, "LOW SAT", false },
                  { PID::TubeHighSat, "HIGH SAT", false }, { PID::TubeOutput, "OUTPUT", false } };
            break;
        case Kind::Experimental:
            title = "EXPERIMENTAL";
            b = { { PID::ExpInput, "INPUT", false }, { PID::ExpDrive, "DRIVE", false },
                  { PID::ExpOutput, "OUTPUT", false }, { PID::ExpMix, "MIX", true } };
            break;
    }
    if (algo) addAndMakeVisible(*algo);
    for (const auto& d : b) addAndMakeVisible(big.add(new Knob(ui, d.pid, d.label, d.cream)));
    for (const auto& d : s) addAndMakeVisible(small.add(new Knob(ui, d.pid, d.label, d.cream)));
}

void EnginePanel::updateStatus()
{
    auto& core = ui.proc.core();
    auto& g = core.bands().fullGraph();
    float l = 0.f;
    switch (kind)
    {
        case Kind::Classic: l = g.classic().getOutputLevel(); break;
        case Kind::Tube:    l = g.tube().getOutputLevel(); gr = g.tube().getGainReduction(); break;
        case Kind::Experimental:
        {
            l = g.experimental().getOutputLevel();
            const auto mask = g.experimental().activeMask();
            const auto lim = g.experimental().limitedMask();
            juce::StringArray names;
            for (int m : ui.proc.getModuleOrder())
                if (mask & (1u << m)) names.add(juce::String(moduleInfo(static_cast<ModuleId>(m)).name).toUpperCase());
            int active = names.size(), held = 0;
            for (int m = 0; m < kNumModules; ++m) held += (lim >> m) & 1u;
            chainText = (names.isEmpty() ? juce::String("NO MODULES ACTIVE") : names.joinIntoString("  >  "))
                      + "|" + juce::String(active) + " / " + juce::String(kMaxActiveModules) + " ACTIVE"
                      + (held > 0 ? "   " + juce::String(held) + " HELD (LIMIT)" : juce::String());
            break;
        }
    }
    level = l;
    history[historyPos] = juce::jlimit(0.f, 1.f, (juce::Decibels::gainToDecibels(l, -48.f) + 48.f) / 54.f);
    historyPos = (historyPos + 1) % 24;
    repaint(displayArea);
    if (kind == Kind::Experimental) repaint(chainArea);
}

void EnginePanel::paintDisplay(juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour(display);
    g.fillRoundedRectangle(r, 4.f);
    g.setColour(edge);
    g.drawRoundedRectangle(r, 4.f, 1.f);
    const bool on = ui.proc.getParamPlain(powerFor(kind)) > 0.5f;

    if (kind == Kind::Tube)
    {
        // two glowing tubes, brightness follows the output level
        const float glow = on ? 0.25f + 0.75f * history[(historyPos + 23) % 24] : 0.05f;
        for (int t = 0; t < 2; ++t)
        {
            auto tr = juce::Rectangle<float>(r.getX() + r.getWidth() * (0.18f + 0.42f * t), r.getY() + 6.f, r.getWidth() * 0.22f, r.getHeight() - 12.f);
            g.setColour(juce::Colour(0xff2a2724));
            g.fillRoundedRectangle(tr, tr.getWidth() * 0.45f);
            juce::ColourGradient grad(amber.withAlpha(glow), tr.getCentreX(), tr.getCentreY() + 4.f,
                                      amber.withAlpha(0.f), tr.getCentreX(), tr.getY(), true);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(tr.reduced(2.f), tr.getWidth() * 0.4f);
            g.setColour(juce::Colours::white.withAlpha(0.15f));
            g.drawRoundedRectangle(tr, tr.getWidth() * 0.45f, 1.f);
        }
        if (gr > 0.05f)
        {
            g.setColour(textDim); g.setFont(uiFont(10.f, true));
            g.drawText("GR " + juce::String(gr, 1) + " dB", r.reduced(4.f).toNearestInt(), juce::Justification::bottomRight);
        }
        return;
    }
    // level history bars
    const float bw = (r.getWidth() - 8.f) / 24.f;
    for (int i = 0; i < 24; ++i)
    {
        const float v = on ? history[(historyPos + i) % 24] : 0.f;
        const float h = (r.getHeight() - 8.f) * v;
        g.setColour((kind == Kind::Experimental ? amber : text).withAlpha(0.25f + 0.6f * v));
        g.fillRect(r.getX() + 4.f + i * bw + 0.5f, r.getBottom() - 4.f - h, bw - 1.5f, h);
    }
    if (! on)
    {
        g.setColour(textDim); g.setFont(uiFont(11.f, true));
        g.drawText("OFF", r.toNearestInt(), juce::Justification::centred);
    }
}

void EnginePanel::paint(juce::Graphics& g)
{
    FraktorLookAndFeel::drawPanel(g, getLocalBounds().toFloat());
    for (auto p : { juce::Point<float>(8.f, 8.f), juce::Point<float>(getWidth() - 8.f, 8.f),
                    juce::Point<float>(8.f, getHeight() - 8.f), juce::Point<float>(getWidth() - 8.f, getHeight() - 8.f) })
        FraktorLookAndFeel::drawScrew(g, p);
    g.setFont(uiFont(kind == Kind::Experimental ? 21.f : 26.f, true));     // must end before the display box
    g.setColour(text);
    g.drawText(title, 58, 10, displayArea.getX() - 64, 30, juce::Justification::centredLeft);
    paintDisplay(g, displayArea.toFloat());
    if (kind == Kind::Experimental)
    {
        auto r = chainArea;
        g.setColour(display);
        g.fillRoundedRectangle(r.toFloat(), 4.f);
        const auto chain = chainText.upToFirstOccurrenceOf("|", false, false);
        const auto count = chainText.fromFirstOccurrenceOf("|", false, false);
        g.setFont(uiFont(11.5f, true));
        g.setColour(amber);
        g.drawFittedText(chain, r.reduced(8, 4).removeFromTop(r.getHeight() / 2), juce::Justification::centredLeft, 1);
        g.setColour(textDim);
        g.drawFittedText(count, r.reduced(8, 4).removeFromBottom(r.getHeight() / 2), juce::Justification::centredLeft, 1);
    }
}

void EnginePanel::resized()
{
    power.setBounds(14, 12, 34, 28);
    displayArea = { getWidth() - 150, 12, 136, 54 };
    if (algo) algo->setBounds(58, 44, 170, 24);
    const int bigY = 72, bigH = 70;
    const int bw = (getWidth() - 20) / std::max(5, big.size());
    int x = 10 + ((getWidth() - 20) - bw * big.size()) / 2;
    for (auto* k : big) { k->setBounds(x, bigY, bw, bigH); x += bw; }

    if (kind == Kind::Experimental)
    {
        chainArea = { 14, 148, getWidth() - 28, 36 };
        return;
    }
    const int sw = (getWidth() - 20) / 6;
    x = 10 + ((getWidth() - 20) - sw * small.size()) / 2;
    for (auto* k : small) { k->setBounds(x, 146, sw, 42); x += sw; }
}

} // namespace fraktor::ui
