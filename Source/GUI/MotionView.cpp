// FRAKTOR — (c) fiftONE3 — MotionView.cpp
#include "MotionView.h"
#include "../Plugin/PluginProcessor.h"
#include "../Plugin/ParameterLayout.h"
#include "../Motion/MotionPresets.h"

namespace fraktor::ui
{

using namespace colours;

static const char* kLaneNames[] = { "VALUE", "PROB", "VELOCITY", "LENGTH", "REPEAT", "ACCENT", "SKIP" };

// ============================================================================ StepEditor
StepEditor::StepEditor(UI& u) : ui(u)
{
    for (int i = 0; i < static_cast<int>(Lane::Count); ++i)
    {
        auto* b = laneButtons.add(new juce::TextButton(kLaneNames[i]));
        b->setTooltip(juce::String("Edit the step ") + kLaneNames[i] + " lane");
        b->onClick = [this, i] {
            lane = static_cast<Lane>(i);
            for (int k = 0; k < laneButtons.size(); ++k) laneButtons[k]->setToggleState(k == i, juce::dontSendNotification);
            repaint();
        };
        addAndMakeVisible(b);
    }
    laneButtons[0]->setToggleState(true, juce::dontSendNotification);
    setTooltip("Click / drag to edit steps. Right-click a step to toggle SKIP.");
}

void StepEditor::resized()
{
    auto r = getLocalBounds().removeFromTop(18);
    const int w = r.getWidth() / laneButtons.size();
    for (auto* b : laneButtons) b->setBounds(r.removeFromLeft(w).reduced(1, 0));
}

juce::Rectangle<float> StepEditor::barArea() const
{
    return getLocalBounds().toFloat().withTrimmedTop(22.f).withTrimmedBottom(18.f);
}

void StepEditor::paint(juce::Graphics& g)
{
    auto& pat = ui.proc.core().motion().pattern(channel);
    const int n = juce::jlimit(1, kMotionSteps, juce::roundToInt(ui.proc.getParamPlain(motionParam(channel, PID::MotionASteps))));
    const int playing = ui.proc.core().motion().channel(channel).currentStep();
    const bool on = ui.proc.getParamPlain(motionParam(channel, PID::MotionAOn)) > 0.5f;
    auto area = barArea();
    g.setColour(display);
    g.fillRoundedRectangle(area, 3.f);
    const float w = area.getWidth() / static_cast<float>(n);

    juce::Path curve;
    for (int i = 0; i < n; ++i)
    {
        const auto k = static_cast<size_t>(i);
        const auto col = juce::Rectangle<float>(area.getX() + i * w, area.getY(), w, area.getHeight());
        g.setColour(edge.withAlpha(i % 4 == 0 ? 0.9f : 0.4f));
        g.drawVerticalLine(juce::roundToInt(col.getX()), col.getY(), col.getBottom());
        const bool skipped = pat.skip[k].load();
        float v = 0.f;
        switch (lane)
        {
            case Lane::Value:    v = pat.value[k]; break;
            case Lane::Prob:     v = pat.prob[k]; break;
            case Lane::Velocity: v = pat.velocity[k]; break;
            case Lane::Length:   v = pat.length[k]; break;
            case Lane::Repeat:   v = (pat.repeat[k] - 1) / 3.f; break;
            case Lane::Accent:   v = pat.accent[k] ? 1.f : 0.f; break;
            case Lane::Skip:     v = skipped ? 1.f : 0.f; break;
            default: break;
        }
        const float y = col.getBottom() - v * (col.getHeight() - 6.f) - 3.f;
        if (lane == Lane::Value)
        {
            juce::ColourGradient grad(amber.withAlpha(skipped ? 0.08f : 0.45f), col.getX(), y,
                                      amber.withAlpha(0.03f), col.getX(), col.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRect(col.withTop(y).reduced(1.f, 0.f));
            const auto pt = juce::Point<float>(col.getCentreX(), y);
            if (i == 0) curve.startNewSubPath(pt); else curve.lineTo(pt);
            g.setColour(skipped ? textDim : (pat.accent[k] ? text : amber.brighter(0.3f)));
            g.fillEllipse(pt.x - 3.5f, pt.y - 3.5f, 7.f, 7.f);
        }
        else
        {
            g.setColour(lane == Lane::Skip ? warning.withAlpha(0.7f) : amber.withAlpha(0.7f));
            g.fillRect(col.withTop(y).reduced(2.f, 0.f));
            if (lane == Lane::Repeat)
            {
                g.setColour(text); g.setFont(uiFont(10.f, true));
                g.drawText(juce::String(pat.repeat[k].load()) + "x", col.withHeight(14.f).translated(0.f, 2.f), juce::Justification::centred);
            }
        }
        // step number + playhead indicator
        auto numR = juce::Rectangle<float>(col.getX(), area.getBottom() + 2.f, w, 14.f);
        const bool now = on && i == playing;
        g.setColour(now ? amber : (skipped ? textDim.withAlpha(0.4f) : textDim));
        g.setFont(uiFont(10.f, now));
        g.drawText(juce::String(i + 1), numR, juce::Justification::centred);
        if (now)
        {
            g.setColour(amber.withAlpha(0.18f));
            g.fillRect(col);
        }
    }
    if (lane == Lane::Value && ! curve.isEmpty())
    {
        g.setColour(amber);
        g.strokePath(curve.createPathWithRoundedCorners(w * 0.6f), juce::PathStrokeType(1.6f));
    }
}

void StepEditor::edit(juce::Point<float> p, bool isDown)
{
    auto& pat = ui.proc.core().motion().pattern(channel);
    const int n = juce::jlimit(1, kMotionSteps, juce::roundToInt(ui.proc.getParamPlain(motionParam(channel, PID::MotionASteps))));
    const auto area = barArea();
    const int i = juce::jlimit(0, n - 1, static_cast<int>((p.x - area.getX()) / area.getWidth() * n));
    const float v = juce::jlimit(0.f, 1.f, (area.getBottom() - 3.f - p.y) / (area.getHeight() - 6.f));
    const auto k = static_cast<size_t>(i);
    switch (lane)
    {
        case Lane::Value:    pat.value[k] = v; break;
        case Lane::Prob:     pat.prob[k] = v; break;
        case Lane::Velocity: pat.velocity[k] = v; break;
        case Lane::Length:   pat.length[k] = std::max(0.05f, v); break;
        case Lane::Repeat:   pat.repeat[k] = 1 + juce::roundToInt(v * 3.f); break;
        case Lane::Accent:
            if (isDown) toggleTarget = ! pat.accent[k].load();
            pat.accent[k] = toggleTarget; break;
        case Lane::Skip:
            if (isDown) toggleTarget = ! pat.skip[k].load();
            pat.skip[k] = toggleTarget; break;
        default: break;
    }
    ui.proc.presets.markDirty();
    repaint();
}

void StepEditor::mouseDown(const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        const auto area = barArea();
        const int n = juce::jlimit(1, kMotionSteps, juce::roundToInt(ui.proc.getParamPlain(motionParam(channel, PID::MotionASteps))));
        const int i = juce::jlimit(0, n - 1, static_cast<int>((e.position.x - area.getX()) / area.getWidth() * n));
        ui.proc.beginPatternEdit(channel);
        auto& s = ui.proc.core().motion().pattern(channel).skip[static_cast<size_t>(i)];
        s = ! s.load();
        ui.proc.endPatternEdit(channel, "Toggle step skip");
        ui.proc.presets.markDirty();
        repaint();
        return;
    }
    if (barArea().contains(e.position))
    {
        ui.proc.beginPatternEdit(channel);
        edit(e.position, true);
    }
}

void StepEditor::mouseDrag(const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu()) edit(e.position, false);
}

void StepEditor::mouseUp(const juce::MouseEvent&)
{
    ui.proc.endPatternEdit(channel, "Edit steps");     // no-op if nothing was started or changed
}

// ============================================================================ DrawEditor
DrawEditor::DrawEditor(UI& u) : ui(u)
{
    for (auto* b : { &target, &smooth, &fromSteps, &clear }) addAndMakeVisible(b);
    setTooltip("Draw a custom curve: SHAPE CURVE feeds the Custom Curve shape, ENV CURVE the Custom accel/decel envelope");
    target.setTooltip("Choose which curve to draw");
    target.onClick = [this] {
        envelopeTarget = ! envelopeTarget;
        target.setButtonText(envelopeTarget ? "ENV CURVE" : "SHAPE CURVE");
        target.setToggleState(envelopeTarget, juce::dontSendNotification);
        repaint();
    };
    smooth.onClick = [this] {
        ui.proc.beginPatternEdit(channel);
        auto& c = activeCurve();
        float tmp[kCurvePoints];
        for (int i = 0; i < kCurvePoints; ++i)
        {
            float s = 0.f; int cnt = 0;
            for (int d = -3; d <= 3; ++d) { const int j = i + d; if (j >= 0 && j < kCurvePoints) { s += c[static_cast<size_t>(j)]; ++cnt; } }
            tmp[i] = s / static_cast<float>(cnt);
        }
        for (int i = 0; i < kCurvePoints; ++i) c[static_cast<size_t>(i)] = tmp[i];
        ui.proc.endPatternEdit(channel, "Smooth curve");
        ui.proc.presets.markDirty(); repaint();
    };
    fromSteps.onClick = [this] {
        ui.proc.beginPatternEdit(channel);
        auto& pat = ui.proc.core().motion().pattern(channel);
        const int n = juce::jlimit(1, kMotionSteps, juce::roundToInt(ui.proc.getParamPlain(motionParam(channel, PID::MotionASteps))));
        for (int i = 0; i < kCurvePoints; ++i)
        {
            const float pos = static_cast<float>(i) / kCurvePoints * n;
            const int a = static_cast<int>(pos) % n, b = (a + 1) % n;
            const float f = pos - std::floor(pos);
            activeCurve()[static_cast<size_t>(i)] = pat.value[static_cast<size_t>(a)] + (pat.value[static_cast<size_t>(b)] - pat.value[static_cast<size_t>(a)]) * f;
        }
        ui.proc.endPatternEdit(channel, "Curve from steps");
        ui.proc.presets.markDirty(); repaint();
    };
    clear.onClick = [this] {
        ui.proc.beginPatternEdit(channel);
        auto& c = activeCurve();
        for (int i = 0; i < kCurvePoints; ++i) c[static_cast<size_t>(i)] = static_cast<float>(i) / (kCurvePoints - 1);
        ui.proc.endPatternEdit(channel, "Reset curve");
        ui.proc.presets.markDirty(); repaint();
    };
}

juce::Rectangle<float> DrawEditor::area() const { return getLocalBounds().toFloat().withTrimmedTop(24.f); }

std::array<std::atomic<float>, kCurvePoints>& DrawEditor::activeCurve()
{
    auto& pat = ui.proc.core().motion().pattern(channel);
    return envelopeTarget ? pat.envCurve : pat.curve;
}

void DrawEditor::resized()
{
    auto r = getLocalBounds().removeFromTop(20);
    target.setBounds(r.removeFromLeft(110).withX(170));
    clear.setBounds(r.removeFromRight(70));
    fromSteps.setBounds(r.removeFromRight(90));
    smooth.setBounds(r.removeFromRight(70));
}

void DrawEditor::paint(juce::Graphics& g)
{
    auto a = area();
    g.setColour(display);
    g.fillRoundedRectangle(a, 3.f);
    g.setColour(edge);
    for (int i = 1; i < 8; ++i) g.drawVerticalLine(juce::roundToInt(a.getX() + a.getWidth() * i / 8.f), a.getY(), a.getBottom());
    g.drawHorizontalLine(juce::roundToInt(a.getCentreY()), a.getX(), a.getRight());
    const auto& c = activeCurve();
    juce::Path p, fill;
    for (int i = 0; i < kCurvePoints; ++i)
    {
        const float x = a.getX() + a.getWidth() * i / (kCurvePoints - 1);
        const float y = a.getBottom() - 3.f - c[static_cast<size_t>(i)] * (a.getHeight() - 6.f);
        if (i == 0) { p.startNewSubPath(x, y); fill.startNewSubPath(x, a.getBottom()); }
        else p.lineTo(x, y);
        fill.lineTo(x, y);
    }
    fill.lineTo(a.getRight(), a.getBottom()); fill.closeSubPath();
    g.setColour(amber.withAlpha(0.15f)); g.fillPath(fill);
    g.setColour(amber); g.strokePath(p, juce::PathStrokeType(1.8f));
    g.setColour(textDim); g.setFont(uiFont(11.f, true));
    g.drawText(envelopeTarget ? "DRAW: ENVELOPE CURVE" : "DRAW: SHAPE CURVE", getLocalBounds().removeFromTop(20), juce::Justification::centredLeft);
}

void DrawEditor::drawAt(juce::Point<float> pt, bool start)
{
    const auto a = area();
    const int i = juce::jlimit(0, kCurvePoints - 1, juce::roundToInt((pt.x - a.getX()) / a.getWidth() * (kCurvePoints - 1)));
    const float v = juce::jlimit(0.f, 1.f, (a.getBottom() - 3.f - pt.y) / (a.getHeight() - 6.f));
    auto& c = activeCurve();
    if (start || lastIndex < 0) c[static_cast<size_t>(i)] = v;
    else
    {
        // interpolate between drag events so fast strokes leave no gaps
        const int lo = std::min(i, lastIndex), hi = std::max(i, lastIndex);
        for (int j = lo; j <= hi; ++j)
        {
            const float t = hi == lo ? 1.f : static_cast<float>(j - lastIndex) / static_cast<float>(i - lastIndex);
            c[static_cast<size_t>(j)] = juce::jlimit(0.f, 1.f, lastValue + (v - lastValue) * t);
        }
    }
    lastIndex = i; lastValue = v;
    ui.proc.presets.markDirty();
    repaint();
}

void DrawEditor::mouseDown(const juce::MouseEvent& e)
{
    if (! area().contains(e.position)) return;
    ui.proc.beginPatternEdit(channel);
    drawAt(e.position, true);
}
void DrawEditor::mouseDrag(const juce::MouseEvent& e) { drawAt(e.position, false); }
void DrawEditor::mouseUp(const juce::MouseEvent&)     { ui.proc.endPatternEdit(channel, "Draw curve"); lastIndex = -1; }

// ============================================================================ MotionView
MotionView::MotionView(UI& u) : ui(u), steps(u), draw(u)
{
    const char* tabs[4] = { "STEP", "SHAPE", "DRAW", "EVOLVE" };
    for (int t = 0; t < 4; ++t)
    {
        tabButtons[t].setButtonText(tabs[t]);
        tabButtons[t].onClick = [this, t] { setTab(t); };
        addAndMakeVisible(tabButtons[t]);
    }
    const char* names[4] = { "A", "B", "C", "D" };
    for (int c = 0; c < kNumMotionChannels; ++c)
    {
        chButtons[c].setButtonText(names[c]);
        chButtons[c].setTooltip(juce::String("Motion channel ") + names[c]);
        chButtons[c].onClick = [this, c] { setChannel(c); };
        addAndMakeVisible(chButtons[c]);
    }
    addAndMakeVisible(steps);
    addChildComponent(draw);
    addChildComponent(shapePage);
    addChildComponent(evolvePage);

    for (int i = 0; i < numMotionPresets(); ++i) presetBox.addItem(motionPresetName(i), i + 1);
    presetBox.setSelectedId(1, juce::dontSendNotification);
    presetBox.setTooltip("Motion presets (applied to the selected channel)");
    evolvePage.addAndMakeVisible(presetBox);
    evolvePage.addAndMakeVisible(presetLoad);
    evolvePage.addAndMakeVisible(randomizeBtn);
    evolvePage.addAndMakeVisible(resetBtn);
    presetLoad.onClick = [this] {
        ui.proc.undoManager.beginNewTransaction("Motion preset");
        ui.proc.beginPatternEdit(channel);
        ui.proc.applyMotionPreset(presetBox.getSelectedId() - 1, channel);
        ui.proc.endPatternEdit(channel, {}, false);          // same undo step as the parameter changes
        ui.proc.presets.markDirty();
    };
    randomizeBtn.onClick = [this] {
        ui.proc.beginPatternEdit(channel);
        ui.proc.randomizeMotionPattern(channel);
        ui.proc.endPatternEdit(channel, "Randomize pattern");
        ui.proc.presets.markDirty();
    };
    resetBtn.onClick = [this] { ui.proc.core().motion().pattern(channel).resetRequest = true; };
    dice.setTooltip("Randomize the step values (Random Depth / Seed)");
    dice.onClick = [this] { randomizeBtn.triggerClick(); };
    addAndMakeVisible(dice);

    for (int s = 0; s < kNumMotionDest; ++s)
    {
        auto& d = dest[s];
        d.depth.setSliderStyle(juce::Slider::LinearHorizontal);
        d.depth.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 18);
        d.depth.setTooltip("Modulation depth (positive or negative)");
        d.clear.setTooltip("Remove this destination");
        d.clear.onClick = [this, s] { ui.proc.setParamPlain(motionDestTarget(channel, s), 0.f); ui.proc.setParamPlain(motionDestDepth(channel, s), 0.f); };
        addAndMakeVisible(d.depth);
        addAndMakeVisible(d.clear);
    }
    setChannel(0);
    setTab(0);
}

void MotionView::buildChannelControls()
{
    const int c = channel;
    auto mp = [c](PID p) { return motionParam(c, p); };
    power = std::make_unique<PowerButton>(ui, mp(PID::MotionAOn));
    addAndMakeVisible(*power);

    shape = std::make_unique<ParamCombo>(ui, mp(PID::MotionAShape));
    envMode = std::make_unique<ParamCombo>(ui, mp(PID::MotionAEnv));
    rate = std::make_unique<ParamCombo>(ui, mp(PID::MotionARate));
    sync = std::make_unique<ParamButton>(ui, mp(PID::MotionASync), "HOST SYNC");
    loop = std::make_unique<ParamButton>(ui, mp(PID::MotionALoop), "LOOP");
    lock = std::make_unique<ParamButton>(ui, mp(PID::MotionALock), "REPEAT LOCK");
    hz = std::make_unique<Knob>(ui, mp(PID::MotionAHz), "FREE RATE");
    phase = std::make_unique<Knob>(ui, mp(PID::MotionAPhase), "PHASE");
    smoothK = std::make_unique<Knob>(ui, mp(PID::MotionASmooth), "SMOOTH");
    envStart = std::make_unique<Knob>(ui, mp(PID::MotionAEnvStart), "START");
    envEnd = std::make_unique<Knob>(ui, mp(PID::MotionAEnvEnd), "END");
    hold = std::make_unique<Knob>(ui, mp(PID::MotionAHold), "HOLD");
    for (juce::Component* x : std::initializer_list<juce::Component*> { shape.get(), envMode.get(), sync.get(), loop.get(), hz.get(),
                                                                        phase.get(), smoothK.get(), envStart.get(), envEnd.get(), hold.get() })
        shapePage.addAndMakeVisible(x);

    mutation = std::make_unique<Knob>(ui, mp(PID::MotionAMutation), "MUTATION");
    evolve = std::make_unique<Knob>(ui, mp(PID::MotionAEvolve), "EVOLUTION");
    variation = std::make_unique<Knob>(ui, mp(PID::MotionAVariation), "VARIATION");
    randDepth = std::make_unique<Knob>(ui, mp(PID::MotionARandDepth), "RAND DEPTH");
    seed = std::make_unique<Knob>(ui, mp(PID::MotionASeed), "SEED");
    for (juce::Component* x : std::initializer_list<juce::Component*> { mutation.get(), evolve.get(), variation.get(),
                                                                        randDepth.get(), seed.get(), lock.get() })
        evolvePage.addAndMakeVisible(x);

    stepsK = std::make_unique<Knob>(ui, mp(PID::MotionASteps), "STEPS");
    swing = std::make_unique<Knob>(ui, mp(PID::MotionASwing), "SWING");
    accel = std::make_unique<Knob>(ui, mp(PID::MotionARise), "ACCEL");
    decel = std::make_unique<Knob>(ui, mp(PID::MotionAFall), "DECEL");
    curve = std::make_unique<Knob>(ui, mp(PID::MotionACurve), "CURVE");
    humanize = std::make_unique<Knob>(ui, mp(PID::MotionAHumanize), "HUMANIZE");
    prob = std::make_unique<Knob>(ui, mp(PID::MotionAProb), "PROB");
    accel->setTooltip("Acceleration: rise time in bars (active when an Accel/Decel mode is selected on the SHAPE page)");
    decel->setTooltip("Deceleration: fall time in bars (Rise/Hold/Fall and Fall/Hold/Rise modes)");
    for (juce::Component* x : std::initializer_list<juce::Component*> { rate.get(), stepsK.get(), swing.get(), accel.get(), decel.get(),
                                                                        curve.get(), humanize.get(), prob.get() })
        addAndMakeVisible(x);

    for (int s = 0; s < kNumMotionDest; ++s)
    {
        auto& d = dest[s];
        d.att.reset();
        d.target = std::make_unique<ParamCombo>(ui, motionDestTarget(c, s));
        addAndMakeVisible(*d.target);
        d.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(ui.proc.apvts, paramId(motionDestDepth(c, s)), d.depth);
    }
    steps.setChannel(c);
    draw.setChannel(c);
}

void MotionView::setChannel(int c)
{
    channel = juce::jlimit(0, kNumMotionChannels - 1, c);
    for (int i = 0; i < kNumMotionChannels; ++i) chButtons[i].setToggleState(i == channel, juce::dontSendNotification);
    buildChannelControls();
    resized();
    repaint();
}

void MotionView::setTab(int t)
{
    tab = t;
    for (int i = 0; i < 4; ++i) tabButtons[i].setToggleState(i == t, juce::dontSendNotification);
    steps.setVisible(t == 0);
    shapePage.setVisible(t == 1);
    draw.setVisible(t == 2);
    evolvePage.setVisible(t == 3);
}

void MotionView::updateStatus()
{
    for (int c = 0; c < kNumMotionChannels; ++c)
        history[c][historyPos] = ui.proc.core().motion().channel(c).currentValue();
    historyPos = (historyPos + 1) % kHistory;
    if (steps.isVisible()) steps.repaint();
    repaint(overviewArea);
    repaint(getWidth() - 300, 8, 120, 28);
}

void MotionView::paint(juce::Graphics& g)
{
    FraktorLookAndFeel::drawPanel(g, getLocalBounds().toFloat());
    g.setFont(uiFont(26.f, true));
    g.setColour(text);
    g.drawText("MOTION", 58, 8, 130, 30, juce::Justification::centredLeft);
    auto sub = juce::Rectangle<float>(186.f, 12.f, 190.f, 22.f);
    g.setColour(display); g.fillRoundedRectangle(sub, 3.f);
    g.setColour(textDim); g.setFont(uiFont(12.f, true));
    g.drawText("RHYTHMIC DESIGNER", sub.toNearestInt(), juce::Justification::centred);

    // tempo / sync display
    const bool playing = ui.proc.hostPlaying.load();
    g.setColour(playing ? amber : textDim);
    g.setFont(uiFont(12.f, true));
    g.drawText(juce::String(ui.proc.hostBpm.load(), 1) + " BPM" + (playing ? "  >" : "  ||"),
               getWidth() - 300, 8, 120, 28, juce::Justification::centredRight);

    g.setColour(textDim); g.setFont(uiFont(11.f, true));
    g.drawText("RATE", 110, 214, 110, 14, juce::Justification::centredLeft);

    // destinations
    g.setColour(panel); g.fillRoundedRectangle(destArea.toFloat(), 4.f);
    g.setColour(edge); g.drawRoundedRectangle(destArea.toFloat(), 4.f, 1.f);
    drawCaption(g, "DESTINATIONS  " + juce::String::charToString(static_cast<juce::juce_wchar>('A' + channel)),
                destArea.withHeight(18).translated(8, 2), juce::Justification::centredLeft, 12.f);

    // modulation overview
    auto ov = overviewArea;
    g.setColour(textDim); g.setFont(uiFont(11.f, true));
    g.drawText("MODULATION OVERVIEW", ov.removeFromLeft(150), juce::Justification::centredLeft);
    const int sw = ov.getWidth() / kNumMotionChannels;
    for (int c = 0; c < kNumMotionChannels; ++c)
    {
        auto r = ov.removeFromLeft(sw).reduced(4, 2).toFloat();
        g.setColour(display); g.fillRoundedRectangle(r, 3.f);
        const bool on = ui.proc.getParamPlain(motionParam(c, PID::MotionAOn)) > 0.5f;
        g.setColour(c == channel ? amber : edge); g.drawRoundedRectangle(r, 3.f, 1.f);
        juce::Path p;
        for (int i = 0; i < kHistory; ++i)
        {
            const float v = history[c][(historyPos + i) % kHistory];
            const float x = r.getX() + 3.f + (r.getWidth() - 6.f) * i / (kHistory - 1);
            const float y = r.getBottom() - 3.f - v * (r.getHeight() - 6.f);
            if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
        }
        g.setColour(on ? amber : textDim.withAlpha(0.4f));
        g.strokePath(p, juce::PathStrokeType(1.3f));
        g.setColour(on ? text : textDim);
        g.drawText(juce::String::charToString(static_cast<juce::juce_wchar>('A' + c)), r.reduced(5.f, 2.f).toNearestInt(), juce::Justification::topLeft);
    }
}

void MotionView::resized()
{
    if (power) power->setBounds(14, 10, 34, 28);
    for (int c = 0; c < kNumMotionChannels; ++c) chButtons[c].setBounds(400 + c * 52, 10, 48, 26);
    for (int t = 0; t < 4; ++t) tabButtons[t].setBounds(10, 48 + t * 38, 84, 32);

    const juce::Rectangle<int> page { 104, 46, 596, 160 };
    steps.setBounds(page);
    draw.setBounds(page);
    shapePage.setBounds(page);
    evolvePage.setBounds(page);

    if (shape)
    {
        // SHAPE page layout (local coordinates)
        shape->setBounds(0, 16, 170, 24);
        sync->setBounds(180, 16, 110, 24);
        envMode->setBounds(300, 16, 170, 24);
        loop->setBounds(480, 16, 80, 24);
        const int ky = 58, kw = 84, kh = 96;
        hz->setBounds(0, ky, kw, kh); phase->setBounds(kw, ky, kw, kh); smoothK->setBounds(kw * 2, ky, kw, kh);
        envStart->setBounds(300, ky, kw, kh); envEnd->setBounds(300 + kw, ky, kw, kh); hold->setBounds(300 + kw * 2, ky, kw, kh);
        // EVOLVE page
        mutation->setBounds(0, 10, kw, kh); evolve->setBounds(kw, 10, kw, kh); variation->setBounds(kw * 2, 10, kw, kh);
        randDepth->setBounds(kw * 3, 10, kw, kh); seed->setBounds(kw * 4, 10, kw, kh);
        lock->setBounds(kw * 5 + 10, 40, 150, 26);
        presetBox.setBounds(0, 124, 200, 26); presetLoad.setBounds(206, 124, 160, 26);
        randomizeBtn.setBounds(372, 124, 120, 26); resetBtn.setBounds(498, 124, 98, 26);
    }

    destArea = { 708, 46, 266, 160 };
    for (int s = 0; s < kNumMotionDest; ++s)
    {
        auto& d = dest[s];
        const int y = destArea.getY() + 22 + s * 17;
        if (d.target) d.target->setBounds(destArea.getX() + 6, y, 120, 16);
        d.depth.setBounds(destArea.getX() + 130, y, 108, 16);
        d.clear.setBounds(destArea.getRight() - 24, y, 18, 16);
    }

    // timing row
    const int ry = 212, rh = 64;
    if (rate) rate->setBounds(110, ry + 18, 110, 24);
    int x = 230;
    for (auto* k : { stepsK.get(), swing.get(), accel.get(), decel.get(), curve.get(), humanize.get(), prob.get() })
        if (k != nullptr) { k->setBounds(x, ry, 76, rh); x += 78; }
    dice.setBounds(x + 8, ry + 18, 70, 26);
    overviewArea = { 14, 282, getWidth() - 28, 42 };
}

} // namespace fraktor::ui
