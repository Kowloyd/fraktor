// FRAKTOR — (c) fiftONE3 — RoutingViews.cpp
#include "RoutingViews.h"
#include "../Plugin/PluginProcessor.h"
#include "../Plugin/ParameterLayout.h"

namespace fraktor::ui
{

using namespace colours;

static const char* kEngineNames[3] = { "CLASSIC", "TUBE", "EXP" };
static const PID kEngineOn[3] = { PID::ClassicOn, PID::TubeOn, PID::ExpOn };

// ============================================================================ RoutingDiagram
RoutingDiagram::RoutingDiagram(UI& u, bool c) : ui(u), compact(c)
{
    setTooltip("Signal path. Click to edit routing and multiband.");
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void RoutingDiagram::paint(juce::Graphics& g)
{
    ParamSnapshot s; s.setDefaults();
    for (PID p : { PID::RouteMode, PID::RouteOrder, PID::RouteLink2, PID::RouteLink3, PID::MbOn })
        s.at(p) = ui.proc.getParamPlain(p);
    const auto topo = RouteTopology::resolve(s);

    auto r = getLocalBounds().toFloat().reduced(2.f);
    g.setColour(display);
    g.fillRoundedRectangle(r, 4.f);
    g.setColour(edge);
    g.drawRoundedRectangle(r, 4.f, 1.f);

    if (compact)
    {
        // one-line signal path, e.g. "IN > CLASSIC > ( TUBE | EXP ) > OUT"
        auto name = [&](int slot) {
            const int e = topo.engineOfSlot[static_cast<size_t>(slot)];
            return juce::String(kEngineNames[e]);
        };
        juce::String path;
        const auto& src = topo.sourceOfSlot;
        if (src[1] == 0 && src[2] == 1)        path = name(0) + " > " + name(1) + " > " + name(2);
        else if (src[1] < 0 && src[2] < 0)     path = name(0) + " | " + name(1) + " | " + name(2);
        else if (src[1] == 0 && src[2] == 0)   path = name(0) + " > ( " + name(1) + " | " + name(2) + " )";
        else if (src[1] < 0 && src[2] == 1)    path = "( " + name(0) + " | " + name(1) + " > " + name(2) + " )";
        else if (src[1] == 0 && src[2] < 0)    path = "( " + name(0) + " > " + name(1) + " ) | " + name(2);
        else                                   path = "( " + name(0) + " > " + name(2) + " ) | " + name(1);
        g.setFont(uiFont(10.5f, true));
        g.setColour(amber);
        g.drawFittedText("IN > " + path + " > OUT", r.reduced(6.f, 0.f).toNearestInt(), juce::Justification::centred, 1, 0.7f);
        return;
    }
    r = r.reduced(12.f, 10.f);

    const float fs = compact ? 9.5f : 13.f;
    const float ioW = compact ? 20.f : 34.f;
    const auto inBox = r.withWidth(ioW);
    const auto outBox = r.withX(r.getRight() - ioW).withWidth(ioW);
    g.setFont(uiFont(fs, true));
    g.setColour(textDim);
    g.drawText("IN", inBox, juce::Justification::centred);
    g.drawText("OUT", outBox, juce::Justification::centred);

    // place slots: depth = distance from input
    int depth[3] {};
    for (int sIdx = 0; sIdx < 3; ++sIdx)
    {
        const int src = topo.sourceOfSlot[static_cast<size_t>(sIdx)];
        depth[sIdx] = src < 0 ? 0 : depth[src] + 1;
    }
    int maxDepth = 0; for (int d : depth) maxDepth = std::max(maxDepth, d);
    int countAt[3] {}, indexAt[3] {};
    for (int sIdx = 0; sIdx < 3; ++sIdx) indexAt[sIdx] = countAt[depth[sIdx]]++;

    const float innerX = inBox.getRight() + 8.f, innerW = outBox.getX() - 8.f - innerX;
    const float colW = innerW / static_cast<float>(maxDepth + 1);
    juce::Rectangle<float> boxes[3];
    for (int sIdx = 0; sIdx < 3; ++sIdx)
    {
        const int n = countAt[depth[sIdx]];
        const float rowH = r.getHeight() / static_cast<float>(n);
        const float bw = std::min(colW - (compact ? 10.f : 24.f), compact ? 58.f : 120.f);
        const float bh = std::min(rowH - 4.f, compact ? 16.f : 34.f);
        const float cx = innerX + colW * (depth[sIdx] + 0.5f);
        const float cy = r.getY() + rowH * (indexAt[sIdx] + 0.5f);
        boxes[sIdx] = { cx - bw * 0.5f, cy - bh * 0.5f, bw, bh };
    }
    auto wire = [&g](juce::Point<float> a, juce::Point<float> b, bool lit)
    {
        juce::Path p;
        p.startNewSubPath(a);
        const float mx = (a.x + b.x) * 0.5f;
        p.cubicTo(mx, a.y, mx, b.y, b.x, b.y);
        g.setColour(lit ? amber.withAlpha(0.85f) : textDim.withAlpha(0.5f));
        g.strokePath(p, juce::PathStrokeType(1.4f));
    };
    for (int sIdx = 0; sIdx < 3; ++sIdx)
    {
        const int src = topo.sourceOfSlot[static_cast<size_t>(sIdx)];
        const auto from = src < 0 ? juce::Point<float>(inBox.getRight(), inBox.getCentreY()) : boxes[src].getCentre().withX(boxes[src].getRight());
        const bool on = ui.proc.getParamPlain(kEngineOn[topo.engineOfSlot[static_cast<size_t>(sIdx)]]) > 0.5f;
        wire(from, boxes[sIdx].getCentre().withX(boxes[sIdx].getX()), on);
        if (topo.terminal[static_cast<size_t>(sIdx)])
            wire(boxes[sIdx].getCentre().withX(boxes[sIdx].getRight()), { outBox.getX(), outBox.getCentreY() }, on);
    }
    for (int sIdx = 0; sIdx < 3; ++sIdx)
    {
        const int e = topo.engineOfSlot[static_cast<size_t>(sIdx)];
        const bool on = ui.proc.getParamPlain(kEngineOn[e]) > 0.5f;
        g.setColour(on ? panelLight : panel);
        g.fillRoundedRectangle(boxes[sIdx], 3.f);
        g.setColour(on ? amber : edge);
        g.drawRoundedRectangle(boxes[sIdx], 3.f, 1.f);
        g.setColour(on ? text : textDim);
        g.drawFittedText(kEngineNames[e], boxes[sIdx].toNearestInt(), juce::Justification::centred, 1);
    }
    if (! compact)
    {
        g.setFont(uiFont(11.f));
        g.setColour(textDim);
        const int lat = ui.proc.getLatencySamples();
        const double ms = lat * 1000.0 / std::max(1.0, ui.proc.getSampleRate());
        juce::String txt = "LATENCY " + juce::String(lat) + " smp (" + juce::String(ms, 1) + " ms)";
        if (s.b(PID::MbOn)) txt << "   MULTIBAND ON: each band runs its own selected engine";
        g.drawText(txt, getLocalBounds().reduced(10, 4), juce::Justification::bottomLeft);
    }
}

// ============================================================================ CrossoverView
CrossoverView::CrossoverView(UI& u) : ui(u)
{
    setTooltip("Drag the handles to set the LOW/MID and MID/HIGH crossover frequencies");
}

float CrossoverView::xForFreq(float f) const
{
    const float t = std::log(f / 20.f) / std::log(1000.f);   // 20 Hz .. 20 kHz
    return 6.f + t * (static_cast<float>(getWidth()) - 12.f);
}
float CrossoverView::freqForX(float x) const
{
    const float t = juce::jlimit(0.f, 1.f, (x - 6.f) / (static_cast<float>(getWidth()) - 12.f));
    return 20.f * std::pow(1000.f, t);
}

void CrossoverView::paint(juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour(display);
    g.fillRoundedRectangle(r, 4.f);
    g.setColour(edge);
    g.drawRoundedRectangle(r.reduced(0.5f), 4.f, 1.f);
    const float f1 = ui.proc.getParamPlain(PID::MbXLow), f2 = std::max(ui.proc.getParamPlain(PID::MbXHigh), f1 * 1.5f);
    const float x1 = xForFreq(f1), x2 = xForFreq(f2);
    const bool on = ui.proc.getParamPlain(PID::MbOn) > 0.5f;
    const float xs[4] = { 6.f, x1, x2, r.getRight() - 6.f };
    const char* names[3] = { "LOW", "MID", "HIGH" };
    for (int b = 0; b < 3; ++b)
    {
        const bool bandOn = ui.proc.getParamPlain(bandParam(b, PID::BandLowOn)) > 0.5f;
        g.setColour((on && bandOn ? amber : textDim).withAlpha(0.08f + 0.06f * b));
        g.fillRect(juce::Rectangle<float>(xs[b], r.getY() + 2.f, xs[b + 1] - xs[b], r.getHeight() - 4.f));
        g.setColour(on && bandOn ? text : textDim);
        g.setFont(uiFont(11.f, true));
        g.drawText(names[b], juce::Rectangle<float>(xs[b], r.getY() + 4.f, xs[b + 1] - xs[b], 14.f), juce::Justification::centred);
    }
    g.setFont(uiFont(9.5f));
    g.setColour(textDim.withAlpha(0.7f));
    for (float f : { 50.f, 100.f, 500.f, 1000.f, 5000.f, 10000.f })
    {
        const float x = xForFreq(f);
        g.drawVerticalLine(juce::roundToInt(x), r.getBottom() - 14.f, r.getBottom() - 10.f);
        g.drawText(f >= 1000.f ? juce::String(f / 1000.f, 0) + "k" : juce::String(f, 0),
                   juce::Rectangle<float>(x - 15.f, r.getBottom() - 11.f, 30.f, 10.f), juce::Justification::centred);
    }
    for (int h = 0; h < 2; ++h)
    {
        const float x = h == 0 ? x1 : x2;
        g.setColour(amber);
        g.drawLine(x, r.getY() + 18.f, x, r.getBottom() - 16.f, 2.f);
        g.fillEllipse(x - 5.f, r.getCentreY() - 5.f, 10.f, 10.f);
        g.setColour(text);
        g.setFont(uiFont(10.f, true));
        const float f = h == 0 ? f1 : f2;
        g.drawText(f >= 1000.f ? juce::String(f / 1000.f, 2) + " kHz" : juce::String(juce::roundToInt(f)) + " Hz",
                   juce::Rectangle<float>(x + 6.f, r.getCentreY() + 6.f, 60.f, 12.f), juce::Justification::centredLeft);
    }
}

void CrossoverView::mouseDown(const juce::MouseEvent& e)
{
    const float x1 = xForFreq(ui.proc.getParamPlain(PID::MbXLow)), x2 = xForFreq(ui.proc.getParamPlain(PID::MbXHigh));
    dragging = std::abs(e.position.x - x1) < std::abs(e.position.x - x2) ? 0 : 1;
    if (auto* p = ui.proc.param(dragging == 0 ? PID::MbXLow : PID::MbXHigh))
    {
        ui.proc.undoManager.beginNewTransaction("Crossover");
        p->beginChangeGesture();
    }
    mouseDrag(e);
}

void CrossoverView::mouseDrag(const juce::MouseEvent& e)
{
    if (dragging < 0) return;
    if (auto* p = ui.proc.param(dragging == 0 ? PID::MbXLow : PID::MbXHigh))
        p->setValueNotifyingHost(p->convertTo0to1(p->getNormalisableRange().snapToLegalValue(freqForX(e.position.x))));
    repaint();
}

void CrossoverView::mouseUp(const juce::MouseEvent&)
{
    if (dragging >= 0)
        if (auto* p = ui.proc.param(dragging == 0 ? PID::MbXLow : PID::MbXHigh)) p->endChangeGesture();
    dragging = -1;
}

// ============================================================================ RoutingStrip
RoutingStrip::RoutingStrip(UI& u)
    : ui(u), mode(u, PID::RouteMode, { "SERIAL", "PARALLEL", "HYBRID", "CUSTOM" }), diagram(u, true), mbOn(u, PID::MbOn, "MULTIBAND")
{
    addAndMakeVisible(mode);
    addAndMakeVisible(diagram);
    addAndMakeVisible(mbOn);
    for (auto* b : { &low, &mid, &high, &expand }) addAndMakeVisible(b);
    diagram.onClick = [this] { if (onOpenDetail) onOpenDetail(-1); };
    low.onClick  = [this] { if (onOpenDetail) onOpenDetail(0); };
    mid.onClick  = [this] { if (onOpenDetail) onOpenDetail(1); };
    high.onClick = [this] { if (onOpenDetail) onOpenDetail(2); };
    expand.onClick = [this] { if (onOpenDetail) onOpenDetail(-1); };
    low.setTooltip("Edit the LOW band"); mid.setTooltip("Edit the MID band"); high.setTooltip("Edit the HIGH band");
    expand.setTooltip("Routing order, branch levels, custom links and multiband detail");
}

void RoutingStrip::paint(juce::Graphics& g)
{
    FraktorLookAndFeel::drawPanel(g, getLocalBounds().toFloat());
    drawCaption(g, "ROUTING", { 16, 0, 90, getHeight() });
}

void RoutingStrip::resized()
{
    auto r = getLocalBounds().reduced(8, 8);
    r.removeFromLeft(92);
    mode.setBounds(r.removeFromLeft(400));
    r.removeFromLeft(8);
    diagram.setBounds(r.removeFromLeft(220));
    r.removeFromLeft(12);
    expand.setBounds(r.removeFromRight(70));
    r.removeFromRight(8);
    high.setBounds(r.removeFromRight(64));
    mid.setBounds(r.removeFromRight(64));
    low.setBounds(r.removeFromRight(64));
    r.removeFromRight(8);
    mbOn.setBounds(r);
}

// ============================================================================ RoutingDetail
RoutingDetail::RoutingDetail(UI& u)
    : ui(u), diagram(u, false), order(u, PID::RouteOrder), link2(u, PID::RouteLink2), link3(u, PID::RouteLink3),
      levelClassic(u, PID::RouteLevelClassic, "CLASSIC LVL"), levelTube(u, PID::RouteLevelTube, "TUBE LVL"),
      levelExp(u, PID::RouteLevelExp, "EXP LVL"), mbOn(u, PID::MbOn, "MULTIBAND"), crossover(u)
{
    for (auto* c : std::initializer_list<juce::Component*> { &diagram, &order, &link2, &link3, &levelClassic, &levelTube,
                                                             &levelExp, &mbOn, &crossover, &close })
        addAndMakeVisible(c);
    for (int b = 0; b < 3; ++b)
    {
        auto& col = bands[b];
        col.on = std::make_unique<ParamButton>(ui, bandParam(b, PID::BandLowOn), "ON");
        col.solo = std::make_unique<ParamButton>(ui, bandParam(b, PID::BandLowSolo), "SOLO");
        col.bypass = std::make_unique<ParamButton>(ui, bandParam(b, PID::BandLowBypass), "BYPASS");
        col.engine = std::make_unique<ParamCombo>(ui, bandParam(b, PID::BandLowEngine));
        col.drive = std::make_unique<Knob>(ui, bandParam(b, PID::BandLowDrive), "DRIVE");
        col.mix = std::make_unique<Knob>(ui, bandParam(b, PID::BandLowMix), "MIX");
        col.out = std::make_unique<Knob>(ui, bandParam(b, PID::BandLowOutput), "OUTPUT");
        for (auto* c : std::initializer_list<juce::Component*> { col.on.get(), col.solo.get(), col.bypass.get(), col.engine.get(),
                                                                 col.drive.get(), col.mix.get(), col.out.get() })
            addAndMakeVisible(c);
    }
    close.onClick = [this] { if (onClose) onClose(); };
    refresh();
}

void RoutingDetail::refresh()
{
    const bool custom = juce::roundToInt(ui.proc.getParamPlain(PID::RouteMode)) == static_cast<int>(RouteMode::Custom);
    link2.setEnabled(custom);
    link3.setEnabled(custom);
    diagram.repaint();
    crossover.repaint();
}

void RoutingDetail::paint(juce::Graphics& g)
{
    FraktorLookAndFeel::drawPanel(g, getLocalBounds().toFloat());
    drawCaption(g, "ROUTING", { 16, 8, 200, 22 });
    drawCaption(g, "MULTIBAND", { 500, 8, 200, 22 });
    g.setFont(uiFont(11.f, true));
    g.setColour(textDim);
    g.drawText("ENGINE ORDER", 16, 196, 150, 14, juce::Justification::centredLeft);
    g.drawText("SLOT 2 INPUT (CUSTOM)", 176, 196, 150, 14, juce::Justification::centredLeft);
    g.drawText("SLOT 3 INPUT (CUSTOM)", 336, 196, 150, 14, juce::Justification::centredLeft);
    const char* names[3] = { "LOW", "MID", "HIGH" };
    for (int b = 0; b < 3; ++b)
    {
        auto col = juce::Rectangle<int>(500 + b * 160, 118, 152, 206);
        g.setColour(b == highlighted ? amber.withAlpha(0.12f) : panel);
        g.fillRoundedRectangle(col.toFloat(), 4.f);
        g.setColour(b == highlighted ? amber : edge);
        g.drawRoundedRectangle(col.toFloat(), 4.f, 1.f);
        drawCaption(g, names[b], col.removeFromTop(22).reduced(8, 0), juce::Justification::centredLeft, 13.f);
    }
    g.setColour(edge);
    g.drawVerticalLine(488, 12.f, static_cast<float>(getHeight()) - 12.f);
}

void RoutingDetail::resized()
{
    close.setBounds(getWidth() - 84, 8, 72, 24);
    diagram.setBounds(12, 34, 466, 156);
    order.setBounds(16, 212, 150, 24);
    link2.setBounds(176, 212, 150, 24);
    link3.setBounds(336, 212, 142, 24);
    levelClassic.setBounds(40, 248, 110, 72);
    levelTube.setBounds(185, 248, 110, 72);
    levelExp.setBounds(330, 248, 110, 72);

    mbOn.setBounds(620, 8, 110, 24);
    crossover.setBounds(500, 38, 472, 74);
    for (int b = 0; b < 3; ++b)
    {
        const int x = 500 + b * 160;
        auto& col = bands[b];
        col.on->setBounds(x + 104, 121, 44, 18);
        col.engine->setBounds(x + 6, 144, 140, 22);
        col.drive->setBounds(x + 2, 172, 50, 62);
        col.mix->setBounds(x + 51, 172, 50, 62);
        col.out->setBounds(x + 100, 172, 50, 62);
        col.solo->setBounds(x + 8, 244, 66, 22);
        col.bypass->setBounds(x + 78, 244, 66, 22);
    }
}

} // namespace fraktor::ui
