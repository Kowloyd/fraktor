// FRAKTOR — (c) fiftONE3 — HeaderBar.cpp
#include "HeaderBar.h"
#include "../Plugin/PluginProcessor.h"
#include "../Plugin/ParameterLayout.h"
#include "BinaryData.h"

namespace fraktor::ui
{

using namespace colours;

HeaderBar::HeaderBar(UI& u) : ui(u)
{
    logo = juce::ImageCache::getFromMemory(BinaryData::fraktor_logo_png, BinaryData::fraktor_logo_pngSize);
    for (auto* btn : { &prev, &next, &presetName, &save, &fileMenu, &a, &b, &copy, &undo, &redo, &settings })
        addAndMakeVisible(btn);

    prev.setTooltip("Previous preset");
    next.setTooltip("Next preset");
    presetName.setTooltip("Open the preset browser");
    save.setTooltip("Save (user presets) / Save As (factory presets)");
    fileMenu.setTooltip("Save As, rename, delete, import, export, randomize");
    a.setTooltip("Compare: slot A"); b.setTooltip("Compare: slot B");
    copy.setTooltip("Copy the current settings into the other A/B slot");
    undo.setTooltip("Undo"); redo.setTooltip("Redo");
    settings.setTooltip("GUI scale, CPU mode, about");

    prev.onClick = [this] { ui.proc.presets.loadNext(-1); refresh(); };
    next.onClick = [this] { ui.proc.presets.loadNext(1); refresh(); };
    presetName.onClick = [this] { if (onOpenBrowser) onOpenBrowser(); };
    save.onClick = [this] {
        if (! ui.proc.presets.save() && onSaveAs) onSaveAs();
        refresh();
    };
    fileMenu.onClick = [this] { if (onFileMenu) onFileMenu(); };
    a.onClick = [this] { ui.proc.selectAB(0); refresh(); };
    b.onClick = [this] { ui.proc.selectAB(1); refresh(); };
    copy.onClick = [this] { ui.proc.copyCurrentToOtherSlot(); };
    undo.onClick = [this] { ui.proc.undoManager.undo(); refresh(); };
    redo.onClick = [this] { ui.proc.undoManager.redo(); refresh(); };
    settings.onClick = [this] { if (onSettings) onSettings(); };
    refresh();
}

void HeaderBar::refresh()
{
    auto& pm = ui.proc.presets;
    presetName.setButtonText(pm.currentName() + (pm.isDirty() ? " *" : ""));
    a.setToggleState(ui.proc.getABSlot() == 0, juce::dontSendNotification);
    b.setToggleState(ui.proc.getABSlot() == 1, juce::dontSendNotification);
    copy.setButtonText(ui.proc.getABSlot() == 0 ? "A>B" : "B>A");
    undo.setEnabled(ui.proc.undoManager.canUndo());
    redo.setEnabled(ui.proc.undoManager.canRedo());
}

void HeaderBar::paint(juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    juce::ColourGradient grad(juce::Colour(0xff262421), 0.f, 0.f, juce::Colour(0xff151413), 0.f, r.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRect(r);
    g.setColour(edge);
    g.drawLine(0.f, r.getBottom() - 0.5f, r.getRight(), r.getBottom() - 0.5f);

    // logo + product name
    if (logo.isValid())
    {
        const float h = 34.f, w = h * static_cast<float>(logo.getWidth()) / static_cast<float>(logo.getHeight());
        g.drawImage(logo, juce::Rectangle<float>(16.f, (r.getHeight() - h) * 0.5f, w, h), juce::RectanglePlacement::centred);
    }
    g.setColour(text);
    g.setFont(uiFont(34.f, true));
    g.drawText("FRAKTOR", 76, 6, 220, 40, juce::Justification::centredLeft);
    g.setFont(uiFont(10.5f, true));
    g.setColour(textDim);
    g.drawText("DISTORTION  SATURATION", 292, 12, 170, 14, juce::Justification::centredLeft);
    g.drawText("& DESTRUCTION PROCESSOR", 292, 26, 170, 14, juce::Justification::centredLeft);
}

void HeaderBar::resized()
{
    auto r = getLocalBounds().reduced(8, 10);
    r.removeFromLeft(462);
    settings.setBounds(r.removeFromRight(64));
    r.removeFromRight(6);
    redo.setBounds(r.removeFromRight(54));
    undo.setBounds(r.removeFromRight(54));
    r.removeFromRight(10);
    copy.setBounds(r.removeFromRight(46));
    b.setBounds(r.removeFromRight(34));
    a.setBounds(r.removeFromRight(34));
    r.removeFromRight(10);
    auto presetArea = r;
    prev.setBounds(presetArea.removeFromLeft(30));
    fileMenu.setBounds(presetArea.removeFromRight(50));
    save.setBounds(presetArea.removeFromRight(52));
    next.setBounds(presetArea.removeFromRight(30));
    presetName.setBounds(presetArea.reduced(3, 0));
}

} // namespace fraktor::ui
