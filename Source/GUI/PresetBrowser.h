// FRAKTOR — (c) fiftONE3 — PresetBrowser.h
// Preset browser overlay: search, category filter, favourites, load,
// save as, rename, delete, import, export.
#pragma once

#include "Widgets.h"

namespace fraktor::ui
{

class PresetBrowser : public juce::Component, private juce::ListBoxModel
{
public:
    explicit PresetBrowser(UI& ui);
    void paint(juce::Graphics&) override;
    void resized() override;
    void refresh();
    void showSaveAs();
    void showFileMenu(juce::Component* anchor);
    std::function<void()> onClose, onChanged;

private:
    int getNumRows() override { return rows.size(); }
    void paintListBoxItem(int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override;
    int selectedEntry() const;
    void rename();
    void removeSelected();
    void importPreset();
    void exportSelected();

    UI& ui;
    juce::TextEditor search;
    juce::ComboBox category;
    juce::ToggleButton favOnly { "FAVOURITES" };
    juce::ListBox list { "presets", this };
    juce::TextButton load { "LOAD" }, saveAs { "SAVE AS" }, renameBtn { "RENAME" }, del { "DELETE" },
                     fav { "FAVOURITE" }, imp { "IMPORT" }, exp { "EXPORT" }, close { "CLOSE" };
    juce::Array<int> rows;
    std::unique_ptr<juce::FileChooser> chooser;
};

} // namespace fraktor::ui
