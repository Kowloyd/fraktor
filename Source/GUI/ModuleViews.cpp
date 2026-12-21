// FRAKTOR — (c) fiftONE3 — ModuleViews.cpp
#include "ModuleViews.h"
#include "../Plugin/PluginProcessor.h"
#include "../Plugin/ParameterLayout.h"
#include "../Engines/Experimental/Modules/ChaosModulator.h"

namespace fraktor::ui
{

using namespace colours;

namespace
{
    enum class Ctl { Knob, Combo, Toggle };
    struct Def { PID pid; const char* label; Ctl type; };

    const char* kTitles[kNumModules] = { "WAVE DESTRUCTION", "FREQUENCY DESTRUCTION", "GRANULAR DESTRUCTION",
        "DIGITAL DESTRUCTION", "SPECTRAL DESTRUCTION", "DYNAMIC DESTRUCTION", "FEEDBACK DESTRUCTION",
        "TEMPORAL DESTRUCTION", "STEREO DESTRUCTION", "CHAOS MODULATOR" };
    const char* kNavNames[kNumModules + 1] = { "WAVE", "FREQUENCY", "GRANULAR", "DIGITAL", "SPECTRAL", "DYNAMIC",
        "FEEDBACK", "TEMPORAL", "STEREO", "CHAOS", "MOTION" };

    std::vector<Def> defsFor(int m)
    {
        const Ctl K = Ctl::Knob, C = Ctl::Combo, T = Ctl::Toggle;
        switch (m)
        {
            case 0: return { { PID::WaveAlgo, "ALGORITHM", C }, { PID::WaveFold, "FOLD", K }, { PID::WaveSymmetry, "SYMMETRY", K },
                             { PID::WaveDrive, "DRIVE", K }, { PID::WaveBias, "BIAS", K }, { PID::WaveShape, "SHAPE", K },
                             { PID::WaveDensity, "DENSITY", K }, { PID::WaveFeedback, "FEEDBACK", K }, { PID::WaveMorph, "MORPH", K },
                             { PID::WaveMix, "MIX", K }, { PID::WaveOutput, "OUTPUT", K } };
            case 1: return { { PID::FreqAlgo, "ALGORITHM", C }, { PID::FreqFrequency, "FREQUENCY", K }, { PID::FreqShift, "SHIFT", K },
                             { PID::FreqRate, "RATE", K }, { PID::FreqDepth, "DEPTH", K }, { PID::FreqFeedback, "FEEDBACK", K },
                             { PID::FreqResonance, "RESONANCE", K }, { PID::FreqMix, "MIX", K }, { PID::FreqOutput, "OUTPUT", K } };
            case 2: return { { PID::GranFreeze, "FREEZE", T }, { PID::GranTexture, "TEXTURE FREEZE", T },
                             { PID::GranSize, "SIZE", K }, { PID::GranDensity, "DENSITY", K }, { PID::GranPosition, "POSITION", K },
                             { PID::GranPosRand, "POS RAND", K }, { PID::GranPitchRand, "PITCH RAND", K }, { PID::GranReverse, "REVERSE", K },
                             { PID::GranFeedback, "FEEDBACK", K }, { PID::GranSpread, "SPREAD", K }, { PID::GranScatter, "SCATTER", K },
                             { PID::GranRepeat, "REPEAT", K }, { PID::GranMix, "MIX", K }, { PID::GranOutput, "OUTPUT", K } };
            case 3: return { { PID::DigiBits, "BITS", K }, { PID::DigiRate, "RATE", K }, { PID::DigiQuant, "QUANT", K },
                             { PID::DigiJitter, "JITTER", K }, { PID::DigiNoise, "NOISE", K }, { PID::DigiAlias, "ALIASING", K },
                             { PID::DigiClip, "CLIP", K }, { PID::DigiHold, "HOLD", K }, { PID::DigiFailure, "FAILURE", K },
                             { PID::DigiMix, "MIX", K }, { PID::DigiOutput, "OUTPUT", K } };
            case 4: return { { PID::SpecFftSize, "FFT SIZE", C }, { PID::SpecFreeze, "FREEZE", T },
                             { PID::SpecDensity, "DENSITY", K }, { PID::SpecBlur, "BLUR", K }, { PID::SpecSmear, "SMEAR", K },
                             { PID::SpecShift, "SHIFT", K }, { PID::SpecRandom, "RANDOM", K }, { PID::SpecFeedback, "FEEDBACK", K },
                             { PID::SpecMix, "MIX", K }, { PID::SpecOutput, "OUTPUT", K } };
            case 5: return { { PID::DynMode, "MODE", C }, { PID::DynAttack, "ATTACK", K }, { PID::DynRelease, "RELEASE", K },
                             { PID::DynSensitivity, "SENSITIVITY", K }, { PID::DynThreshold, "THRESHOLD", K },
                             { PID::DynDriveMod, "DRIVE MOD", K }, { PID::DynTransient, "TRANSIENT", K },
                             { PID::DynMix, "MIX", K }, { PID::DynOutput, "OUTPUT", K } };
            case 6: return { { PID::FbAmount, "AMOUNT", K }, { PID::FbTone, "TONE", K }, { PID::FbDelay, "DELAY", K },
                             { PID::FbResonance, "RESONANCE", K }, { PID::FbDamping, "DAMPING", K }, { PID::FbStereo, "STEREO FB", K },
                             { PID::FbModulation, "MODULATED", K }, { PID::FbCross, "CROSS-ENGINE", K },
                             { PID::FbMix, "MIX", K }, { PID::FbOutput, "OUTPUT", K } };
            case 7: return { { PID::TempMode, "MODE", C }, { PID::TempSlice, "SLICE (SYNC)", C }, { PID::TempStutter, "STUTTER", C },
                             { PID::TempSync, "SYNC", T }, { PID::TempSliceMs, "SLICE (FREE)", K }, { PID::TempRepeat, "REPEAT RATE", K },
                             { PID::TempReverse, "REVERSE", K }, { PID::TempRandom, "RANDOM", K }, { PID::TempGate, "GATE", K },
                             { PID::TempMix, "MIX", K }, { PID::TempOutput, "OUTPUT", K } };
            case 8: return { { PID::StWidth, "WIDTH", K }, { PID::StOffset, "L/R OFFSET", K }, { PID::StDrive, "DRIVE", K },
                             { PID::StMsDrive, "M/S DRIVE", K }, { PID::StPhase, "PHASE", K }, { PID::StRate, "PHASE RATE", K },
                             { PID::StShift, "FREQ SHIFT", K }, { PID::StCross, "CROSS FB", K },
                             { PID::StMix, "MIX", K }, { PID::StOutput, "OUTPUT", K } };
            default: return { { PID::ChaosType, "TYPE", C }, { PID::ChaosTarget, "TARGET", C }, { PID::ChaosLock, "CHAOS LOCK", T },
                             { PID::ChaosAmount, "AMOUNT", K }, { PID::ChaosSpeed, "SPEED", K }, { PID::ChaosSmooth, "SMOOTH", K },
                             { PID::ChaosComplexity, "COMPLEXITY", K }, { PID::ChaosProb, "PROBABILITY", K }, { PID::ChaosDepth, "DEPTH", K },
                             { PID::ChaosSeed, "SEED", K }, { PID::ChaosMix, "MIX", K }, { PID::ChaosOutput, "OUTPUT", K } };
        }
    }
}

// ============================================================================ ModuleNav
ModuleNav::ModuleNav(UI& u) : ui(u) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }

juce::Rectangle<int> ModuleNav::rowBounds(int row) const
{
    const int top = 36, h = (getHeight() - top - 8) / (kNumModules + 1);
    return { 8, top + row * h, getWidth() - 16, h - 2 };
}

void ModuleNav::drawIcon(juce::Graphics& g, int row, juce::Rectangle<float> r)
{
    juce::Path p;
    const float x = r.getX(), y = r.getCentreY(), w = r.getWidth(), h = r.getHeight() * 0.35f;
    switch (row)
    {
        case 0: p.startNewSubPath(x, y); for (int i = 1; i <= 16; ++i) p.lineTo(x + w * i / 16.f, y - h * std::sin(i * 0.8f)); break;
        case 1: for (int i = 0; i < 5; ++i) { p.startNewSubPath(x + i * w / 5.f, y + h); p.lineTo(x + i * w / 5.f, y + h - h * 0.5f * (i + 1) * 0.6f); } break;
        case 2: for (int i = 0; i < 9; ++i) p.addEllipse(x + (i % 3) * w / 3.f + 2.f, y - h + (i / 3) * h * 0.8f, 2.f, 2.f); break;
        case 3: p.startNewSubPath(x, y + h); p.lineTo(x, y - h); p.lineTo(x + w * 0.3f, y - h); p.lineTo(x + w * 0.3f, y + h);
                p.lineTo(x + w * 0.6f, y + h); p.lineTo(x + w * 0.6f, y - h); p.lineTo(x + w, y - h); break;
        case 4: p.startNewSubPath(x, y + h); p.lineTo(x + w * 0.3f, y - h * 0.4f); p.lineTo(x + w * 0.5f, y + h * 0.3f);
                p.lineTo(x + w * 0.7f, y - h); p.lineTo(x + w, y + h); break;
        case 5: p.startNewSubPath(x, y); p.lineTo(x + w * 0.2f, y); p.lineTo(x + w * 0.3f, y - h); p.lineTo(x + w * 0.45f, y + h);
                p.lineTo(x + w * 0.55f, y); p.lineTo(x + w, y); break;
        case 6: p.addCentredArc(x + w * 0.5f, y, w * 0.4f, h, 0.f, 0.5f, 5.8f, true); break;
        case 7: for (int i = 0; i < 3; ++i) { p.startNewSubPath(x + i * w / 3.f, y - h); p.lineTo(x + i * w / 3.f + w / 4.f, y); p.lineTo(x + i * w / 3.f, y + h); } break;
        case 8: p.addEllipse(x, y - h, w * 0.6f, h * 2.f); p.addEllipse(x + w * 0.4f, y - h, w * 0.6f, h * 2.f); break;
        case 9: for (int i = 0; i < 3; ++i) p.addCentredArc(x + w * 0.5f, y, w * 0.45f, h * 0.5f, i * 1.05f, 0.f, 6.28f, true); break;
        default: p.startNewSubPath(x, y); for (int i = 1; i <= 16; ++i) p.lineTo(x + w * i / 16.f, y - h * std::sin(i * 0.5f) * (i / 16.f)); break;
    }
    g.strokePath(p, juce::PathStrokeType(1.2f));
}

void ModuleNav::paint(juce::Graphics& g)
{
    FraktorLookAndFeel::drawPanel(g, getLocalBounds().toFloat());
    drawCaption(g, "EXPERIMENTAL ENGINE", { 14, 6, getWidth() - 20, 26 }, juce::Justification::centredLeft, 14.f);
    const auto& exp = ui.proc.core().bands().fullGraph().experimental();
    const auto active = exp.activeMask(), held = exp.limitedMask();
    for (int row = 0; row <= kNumModules; ++row)
    {
        auto r = rowBounds(row).toFloat();
        const bool sel = row == selected;
        if (sel)
        {
            juce::ColourGradient grad(amberDim.brighter(0.3f), r.getX(), r.getY(), amberDim, r.getX(), r.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(r, 3.f);
            g.setColour(amber);
            g.drawRoundedRectangle(r, 3.f, 1.f);
        }
        else
        {
            g.setColour(juce::Colours::black.withAlpha(0.25f));
            g.fillRoundedRectangle(r, 3.f);
        }
        g.setColour(sel ? text : text.withAlpha(0.85f));
        drawIcon(g, row, r.withWidth(26.f).withX(r.getX() + 10.f).reduced(0.f, 2.f));
        g.setFont(uiFont(13.5f, true));
        g.drawText(kNavNames[row], r.withTrimmedLeft(50.f).toNearestInt(), juce::Justification::centredLeft);

        bool on, limited;
        if (row < kNumModules) { on = (active >> row) & 1u; limited = (held >> row) & 1u; }
        else { on = false; limited = false; for (int c = 0; c < kNumMotionChannels; ++c) on |= ui.proc.getParamPlain(motionParam(c, PID::MotionAOn)) > 0.5f; }
        const auto led = juce::Rectangle<float>(r.getRight() - 16.f, r.getCentreY() - 4.f, 8.f, 8.f);
        g.setColour(limited ? warning : (on ? amber : edge));
        g.fillEllipse(led);
    }
}

void ModuleNav::mouseUp(const juce::MouseEvent& e)
{
    for (int row = 0; row <= kNumModules; ++row)
        if (rowBounds(row).contains(e.getPosition()))
        {
            setSelected(row);
            if (onSelect) onSelect(row);
            return;
        }
}

// ============================================================================ ModuleEditor
ModuleEditor::ModuleEditor(UI& u) : ui(u)
{
    addAndMakeVisible(earlier);
    addAndMakeVisible(later);
    earlier.setTooltip("Move this module earlier in the experimental chain");
    later.setTooltip("Move this module later in the experimental chain");
    earlier.onClick = [this] { ui.proc.moveModule(module, -1); repaint(); };
    later.onClick   = [this] { ui.proc.moveModule(module, 1); repaint(); };
    setModule(0);
}

void ModuleEditor::setModule(int m)
{
    module = juce::jlimit(0, kNumModules - 1, m);
    knobs.clear(); combos.clear(); toggles.clear(); comboLabels.clear();
    power = std::make_unique<PowerButton>(ui, moduleInfo(static_cast<ModuleId>(module)).onParam);
    addAndMakeVisible(*power);
    for (const auto& d : defsFor(module))
    {
        switch (d.type)
        {
            case Ctl::Knob:   addAndMakeVisible(knobs.add(new Knob(ui, d.pid, d.label, juce::String(d.label) == "MIX"))); break;
            case Ctl::Combo:  addAndMakeVisible(combos.add(new ParamCombo(ui, d.pid))); comboLabels.add(d.label); break;
            case Ctl::Toggle: addAndMakeVisible(toggles.add(new ParamButton(ui, d.pid, d.label))); break;
        }
    }
    resized();
    repaint();
}

void ModuleEditor::updateStatus()
{
    if (module == static_cast<int>(ModuleId::Chaos))
        if (auto* c = dynamic_cast<ChaosModulator*>(ui.proc.core().bands().fullGraph().experimental().module(ModuleId::Chaos)))
        {
            chaosValue = c->getValue();
            repaint(getWidth() - 220, 44, 200, 20);
        }
}

void ModuleEditor::paint(juce::Graphics& g)
{
    FraktorLookAndFeel::drawPanel(g, getLocalBounds().toFloat());
    g.setFont(uiFont(24.f, true));
    g.setColour(text);
    g.drawText(kTitles[module], 58, 8, 420, 30, juce::Justification::centredLeft);

    const int pos = ui.proc.positionOfModule(module);
    const auto& exp = ui.proc.core().bands().fullGraph().experimental();
    const bool held = (exp.limitedMask() >> module) & 1u;
    g.setFont(uiFont(11.5f, true));
    g.setColour(held ? warning : textDim);
    juce::String status = "CHAIN SLOT " + juce::String(pos + 1) + " / " + juce::String(kNumModules);
    if (held) status << "   HELD: " << kMaxActiveModules << " MODULES ALREADY ACTIVE EARLIER IN THE CHAIN";
    g.drawText(status, getWidth() - 640, 14, 400, 18, juce::Justification::centredRight);

    g.setColour(textDim);
    for (int i = 0; i < combos.size(); ++i)
        g.drawText(comboLabels[i], combos[i]->getBounds().translated(0, -15).withHeight(14), juce::Justification::centredLeft);

    if (module == static_cast<int>(ModuleId::Chaos))
    {
        auto r = juce::Rectangle<float>(static_cast<float>(getWidth()) - 220.f, 46.f, 200.f, 14.f);
        g.setColour(display); g.fillRoundedRectangle(r, 3.f);
        const float cx = r.getCentreX(), v = juce::jlimit(-1.f, 1.f, chaosValue);
        g.setColour(amber);
        g.fillRect(juce::Rectangle<float>(std::min(cx, cx + v * r.getWidth() * 0.5f), r.getY() + 2.f, std::abs(v) * r.getWidth() * 0.5f, r.getHeight() - 4.f));
        g.setColour(textDim); g.setFont(uiFont(10.f, true));
        g.drawText("CHAOS OUTPUT", r.translated(-110.f, 0.f).withWidth(100.f).toNearestInt(), juce::Justification::centredRight);
    }
}

void ModuleEditor::resized()
{
    if (power) power->setBounds(14, 10, 34, 28);
    later.setBounds(getWidth() - 96, 10, 84, 24);
    earlier.setBounds(getWidth() - 186, 10, 84, 24);

    int x = 58;
    for (auto* c : combos) { c->setBounds(x, 60, 170, 24); x += 180; }
    for (auto* t : toggles) { t->setBounds(x, 60, 120, 24); x += 130; }

    const int top = 96, rows = knobs.size() > 7 ? 2 : 1;
    const int perRow = (knobs.size() + rows - 1) / std::max(1, rows);
    const int kw = std::min(110, (getWidth() - 40) / std::max(1, perRow));
    const int kh = rows == 2 ? 108 : 140;
    for (int i = 0; i < knobs.size(); ++i)
    {
        const int row = i / std::max(1, perRow), col = i % std::max(1, perRow);
        const int rowCount = std::min(perRow, knobs.size() - row * perRow);
        const int x0 = (getWidth() - rowCount * kw) / 2;
        knobs[i]->setBounds(x0 + col * kw, top + row * (kh + 6), kw, kh);
    }
}

} // namespace fraktor::ui
