// FRAKTOR — (c) fiftONE3 — PluginEditor.h
// 1200 x 820 base layout, scalable 75 % .. 150 % (fixed aspect ratio).
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "PluginProcessor.h"
#include "../GUI/FraktorLookAndFeel.h"
#include "../GUI/Widgets.h"
#include "../GUI/HeaderBar.h"
#include "../GUI/EnginePanels.h"
#include "../GUI/RoutingViews.h"
#include "../GUI/ModuleViews.h"
#include "../GUI/MotionView.h"
#include "../GUI/GlobalViews.h"
#include "../GUI/PresetBrowser.h"

class FraktorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int kBaseWidth = 1200, kBaseHeight = 820;

    explicit FraktorEditor(FraktorProcessor&);
    ~FraktorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class Content : public juce::Component
    {
    public:
        explicit Content(fraktor::ui::UI& ui);
        void paint(juce::Graphics&) override;
        void resized() override;
        void showMainPage(int row);              // module index or ModuleNav::kMotionRow
        void showRoutingDetail(int band);

        fraktor::ui::HeaderBar header;
        fraktor::ui::EnginePanel classic, tube, experimental;
        fraktor::ui::RoutingStrip routing;
        fraktor::ui::ModuleNav nav;
        fraktor::ui::ModuleEditor moduleEditor;
        fraktor::ui::MotionView motion;
        fraktor::ui::RoutingDetail routingDetail;
        fraktor::ui::GlobalSection global;
        fraktor::ui::BottomBar bottom;
        fraktor::ui::Footer footer;
        fraktor::ui::PresetBrowser browser;
    };

    void timerCallback() override;
    void showSettings();
    void applyScale(float s);

    FraktorProcessor& proc;
    fraktor::ui::FraktorLookAndFeel lnf;
    fraktor::ui::UI ui;
    std::unique_ptr<Content> content;
    juce::TooltipWindow tooltips { this, 700 };
    bool scaleReady = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FraktorEditor)
};
