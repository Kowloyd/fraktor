// FRAKTOR — (c) fiftONE3 — HeaderBar.h
// Top section: logo + FRAKTOR name, preset navigation / browser, save,
// preset file menu, A/B comparison, undo / redo, settings.
#pragma once

#include "Widgets.h"

namespace fraktor::ui
{

class HeaderBar : public juce::Component
{
public:
    explicit HeaderBar(UI& ui);
    void paint(juce::Graphics&) override;
    void resized() override;
    void refresh();                         // preset name / dirty / A-B / undo state

    std::function<void()> onOpenBrowser, onSaveAs, onSettings, onFileMenu;

private:
    UI& ui;
    juce::Image logo;
    juce::TextButton prev { "<" }, next { ">" }, presetName, save { "SAVE" }, fileMenu { "FILE" },
                     a { "A" }, b { "B" }, copy { "A>B" }, undo { "UNDO" }, redo { "REDO" }, settings { "SETUP" };
};

} // namespace fraktor::ui
