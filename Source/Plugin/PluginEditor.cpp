// FRAKTOR — (c) fiftONE3 — PluginEditor.cpp
#include "PluginEditor.h"
#include "ParameterLayout.h"

using namespace fraktor;
using namespace fraktor::ui;

// ============================================================================ Content
FraktorEditor::Content::Content(UI& u)
    : header(u), classic(u, EnginePanel::Kind::Classic), tube(u, EnginePanel::Kind::Tube),
      experimental(u, EnginePanel::Kind::Experimental), routing(u), nav(u), moduleEditor(u), motion(u),
      routingDetail(u), global(u), bottom(u), browser(u)
{
    for (juce::Component* c : std::initializer_list<juce::Component*> { &header, &classic, &tube, &experimental, &routing, &nav,
                                                                        &moduleEditor, &motion, &global, &bottom, &footer })
        addAndMakeVisible(c);
    addChildComponent(routingDetail);
    addChildComponent(browser);

    nav.onSelect = [this](int row) { showMainPage(row); };
    routing.onOpenDetail = [this](int band) { showRoutingDetail(band); };
    routingDetail.onClose = [this] { showMainPage(nav.getSelected()); };

    header.onOpenBrowser = [this] { browser.refresh(); browser.setVisible(true); browser.toFront(true); };
    header.onSaveAs = [this] { browser.showSaveAs(); };
    header.onFileMenu = [this] { browser.showFileMenu(&header); };
    bottom.onPresets = header.onOpenBrowser;
    browser.onClose = [this] { browser.setVisible(false); };
    browser.onChanged = [this] { header.refresh(); };
    showMainPage(ModuleNav::kMotionRow);
}

void FraktorEditor::Content::showMainPage(int row)
{
    routingDetail.setVisible(false);
    const bool motionPage = row == ModuleNav::kMotionRow;
    motion.setVisible(motionPage);
    moduleEditor.setVisible(! motionPage);
    if (! motionPage) moduleEditor.setModule(row);
    nav.setSelected(row);
}

void FraktorEditor::Content::showRoutingDetail(int band)
{
    motion.setVisible(false);
    moduleEditor.setVisible(false);
    routingDetail.highlightBand(band);
    routingDetail.refresh();
    routingDetail.setVisible(true);
}

void FraktorEditor::Content::paint(juce::Graphics& g)
{
    g.fillAll(colours::background);
    // subtle brushed texture
    g.setColour(juce::Colours::white.withAlpha(0.012f));
    for (int y = 0; y < getHeight(); y += 3) g.drawHorizontalLine(y, 0.f, static_cast<float>(getWidth()));
}

void FraktorEditor::Content::resized()
{
    header.setBounds(0, 0, kBaseWidth, 52);
    classic.setBounds(8, 56, 388, 190);
    tube.setBounds(406, 56, 388, 190);
    experimental.setBounds(804, 56, 388, 190);
    routing.setBounds(8, 250, 1184, 44);
    nav.setBounds(8, 298, 200, 330);
    const juce::Rectangle<int> page { 216, 298, 976, 330 };
    moduleEditor.setBounds(page);
    motion.setBounds(page);
    routingDetail.setBounds(page);
    global.setBounds(8, 632, 1184, 108);
    bottom.setBounds(8, 744, 1184, 40);
    footer.setBounds(0, 788, kBaseWidth, 32);
    browser.setBounds(getLocalBounds());
}

// ============================================================================ Editor
FraktorEditor::FraktorEditor(FraktorProcessor& p) : juce::AudioProcessorEditor(p), proc(p), ui(p)
{
    setLookAndFeel(&lnf);
    const float initialScale = proc.guiScale;    // setResizeLimits() below may resize and must not overwrite it
    content = std::make_unique<Content>(ui);
    addAndMakeVisible(*content);
    content->setBounds(0, 0, kBaseWidth, kBaseHeight);

    setResizable(true, true);
    setResizeLimits(juce::roundToInt(kBaseWidth * 0.75f), juce::roundToInt(kBaseHeight * 0.75f),
                    juce::roundToInt(kBaseWidth * 1.5f), juce::roundToInt(kBaseHeight * 1.5f));
    if (auto* c = getConstrainer()) c->setFixedAspectRatio(static_cast<double>(kBaseWidth) / kBaseHeight);

    content->header.onSettings = [this] { showSettings(); };
    scaleReady = true;
    applyScale(initialScale);
    startTimerHz(30);
}

FraktorEditor::~FraktorEditor()
{
    stopTimer();
    content.reset();
    setLookAndFeel(nullptr);
}

void FraktorEditor::applyScale(float s)
{
    s = juce::jlimit(0.75f, 1.5f, s);
    proc.guiScale = s;
    setSize(juce::roundToInt(kBaseWidth * s), juce::roundToInt(kBaseHeight * s));
}

void FraktorEditor::paint(juce::Graphics& g) { g.fillAll(colours::background); }

void FraktorEditor::resized()
{
    const float s = static_cast<float>(getWidth()) / static_cast<float>(kBaseWidth);
    if (scaleReady) proc.guiScale = juce::jlimit(0.75f, 1.5f, s);
    if (content) content->setTransform(juce::AffineTransform::scale(s));
}

void FraktorEditor::showSettings()
{
    juce::PopupMenu scale;
    for (int pct : { 75, 100, 125, 150 })
        scale.addItem(pct, juce::String(pct) + " %", true, std::abs(proc.guiScale * 100.f - pct) < 1.f);
    juce::PopupMenu m;
    m.addSubMenu("GUI scale", scale);
    m.addItem(500, "Eco CPU mode", true, proc.getParamPlain(PID::GlobalEco) > 0.5f);
    m.addItem(501, "Reset all motion patterns (phase)");
    m.addSeparator();
    m.addItem(502, "About FRAKTOR");
    juce::Component::SafePointer<FraktorEditor> safe(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&content->header), [safe](int r) {
        if (safe == nullptr || r == 0) return;
        if (r >= 75 && r <= 150) safe->applyScale(static_cast<float>(r) / 100.f);
        else if (r == 500) safe->proc.setParamPlain(PID::GlobalEco, safe->proc.getParamPlain(PID::GlobalEco) > 0.5f ? 0.f : 1.f);
        else if (r == 501) for (int c = 0; c < kNumMotionChannels; ++c) safe->proc.core().motion().pattern(c).resetRequest = true;
        else if (r == 502)
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "FRAKTOR",
                juce::String("FRAKTOR ") + JucePlugin_VersionString
                + "\nAdvanced Distortion, Saturation & Sound Destruction Processor\n\nfiftONE3\n\nCONTROLLED DESTRUCTION.");
    });
}

void FraktorEditor::timerCallback()
{
    auto& c = *content;
    c.header.refresh();
    c.classic.updateStatus();
    c.tube.updateStatus();
    c.experimental.updateStatus();
    c.routing.repaint();
    c.nav.updateStatus();
    if (c.moduleEditor.isVisible()) c.moduleEditor.updateStatus();
    if (c.motion.isVisible()) c.motion.updateStatus();
    if (c.routingDetail.isVisible()) c.routingDetail.refresh();
    c.global.updateStatus();

    const auto& matrix = proc.core().matrix();
    ui.knobs.removeIf([](const juce::Component::SafePointer<Knob>& k) { return k == nullptr; });   // rebuilt per-channel knobs
    for (auto& k : ui.knobs)
        if (k != nullptr && k->isShowing())
            k->setModOffset(matrix.displayOffset(k->pid()));
}
