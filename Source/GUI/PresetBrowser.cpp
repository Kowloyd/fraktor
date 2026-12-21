// FRAKTOR — (c) fiftONE3 — PresetBrowser.cpp
#include "PresetBrowser.h"
#include "../Plugin/PluginProcessor.h"
#include "../Plugin/ParameterLayout.h"

namespace fraktor::ui
{

using namespace colours;

PresetBrowser::PresetBrowser(UI& u) : ui(u)
{
    search.setTextToShowWhenEmpty("Search presets...", textDim);
    search.onTextChange = [this] { refresh(); };
    category.onChange = [this] { refresh(); };
    favOnly.onClick = [this] { refresh(); };
    favOnly.setColour(juce::ToggleButton::textColourId, text);
    favOnly.setColour(juce::ToggleButton::tickColourId, amber);
    list.setRowHeight(22);
    list.setColour(juce::ListBox::outlineColourId, edge);
    list.setOutlineThickness(1);

    for (juce::Component* c : std::initializer_list<juce::Component*> { &search, &category, &favOnly, &list, &load, &saveAs,
                                                                        &renameBtn, &del, &fav, &imp, &exp, &close })
        addAndMakeVisible(c);

    load.onClick = [this] { if (const int e = selectedEntry(); e >= 0) { ui.proc.presets.load(e); if (onChanged) onChanged(); } };
    saveAs.onClick = [this] { showSaveAs(); };
    renameBtn.onClick = [this] { rename(); };
    del.onClick = [this] { removeSelected(); };
    fav.onClick = [this] { if (const int e = selectedEntry(); e >= 0) { ui.proc.presets.toggleFavourite(e); list.repaint(); } };
    imp.onClick = [this] { importPreset(); };
    exp.onClick = [this] { exportSelected(); };
    close.onClick = [this] { if (onClose) onClose(); };
    renameBtn.setTooltip("Rename the selected user preset");
    del.setTooltip("Move the selected user preset to the trash");
    refresh();
}

void PresetBrowser::refresh()
{
    auto& pm = ui.proc.presets;
    const auto previous = category.getText();
    const auto cats = pm.categories();
    category.clear(juce::dontSendNotification);
    category.addItem("All", 1);
    category.addItemList(cats, 2);
    const int idx = cats.indexOf(previous);
    category.setSelectedId(idx >= 0 ? idx + 2 : 1, juce::dontSendNotification);
    rows = pm.filtered(search.getText(), category.getText(), favOnly.getToggleState());
    list.updateContent();
    list.repaint();
}

int PresetBrowser::selectedEntry() const
{
    const int r = list.getSelectedRow();
    return juce::isPositiveAndBelow(r, rows.size()) ? rows[r] : -1;
}

void PresetBrowser::paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (! juce::isPositiveAndBelow(row, rows.size())) return;
    const auto& e = ui.proc.presets.entries().getReference(rows[row]);
    if (selected) { g.setColour(amberDim); g.fillRect(0, 0, w, h); }
    else if (row % 2) { g.setColour(juce::Colours::white.withAlpha(0.02f)); g.fillRect(0, 0, w, h); }
    const bool current = rows[row] == ui.proc.presets.currentIndex();
    g.setFont(uiFont(13.5f, current));
    g.setColour(current ? amber : text);
    g.drawText((e.favourite ? juce::String(juce::CharPointer_UTF8("\xe2\x98\x85 ")) : juce::String("   ")) + e.name,
               8, 0, w - 220, h, juce::Justification::centredLeft);
    g.setColour(textDim);
    g.setFont(uiFont(12.f));
    g.drawText(e.category + (e.factory ? "  |  FACTORY" : "  |  USER"), w - 210, 0, 200, h, juce::Justification::centredRight);
}

void PresetBrowser::listBoxItemDoubleClicked(int row, const juce::MouseEvent&)
{
    if (juce::isPositiveAndBelow(row, rows.size()))
    {
        ui.proc.presets.load(rows[row]);
        list.repaint();
        if (onChanged) onChanged();
    }
}

void PresetBrowser::showSaveAs()
{
    auto* w = new juce::AlertWindow("Save preset", "Name and category for the new user preset:", juce::MessageBoxIconType::NoIcon);
    w->addTextEditor("name", ui.proc.presets.currentName(), "Name");
    auto cats = ui.proc.presets.categories();
    cats.addIfNotAlreadyThere("User");
    w->addComboBox("category", cats, "Category");
    if (auto* cb = w->getComboBoxComponent("category")) cb->setText("User", juce::dontSendNotification);
    w->addButton("SAVE", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("CANCEL", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    juce::Component::SafePointer<PresetBrowser> safe(this);
    w->enterModalState(true, juce::ModalCallbackFunction::create([safe, w](int result) {
        if (result != 1 || safe == nullptr) return;
        const auto name = w->getTextEditorContents("name");
        juce::String cat = "User";
        if (auto* cb = w->getComboBoxComponent("category")) cat = cb->getText();
        if (! safe->ui.proc.presets.saveAs(name, cat))
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Save preset", "The preset could not be saved.");
        safe->refresh();
        if (safe->onChanged) safe->onChanged();
    }), true);
}

void PresetBrowser::rename()
{
    const int e = selectedEntry();
    if (e < 0 || ui.proc.presets.entries().getReference(e).factory)
    {
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "Rename", "Select a user preset (factory presets are read-only).");
        return;
    }
    auto* w = new juce::AlertWindow("Rename preset", "New name:", juce::MessageBoxIconType::NoIcon);
    w->addTextEditor("name", ui.proc.presets.entries().getReference(e).name, "Name");
    w->addButton("RENAME", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("CANCEL", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    juce::Component::SafePointer<PresetBrowser> safe(this);
    w->enterModalState(true, juce::ModalCallbackFunction::create([safe, w, e](int result) {
        if (result != 1 || safe == nullptr) return;
        safe->ui.proc.presets.rename(e, w->getTextEditorContents("name"));
        safe->refresh();
        if (safe->onChanged) safe->onChanged();
    }), true);
}

void PresetBrowser::removeSelected()
{
    const int e = selectedEntry();
    if (e < 0 || ui.proc.presets.entries().getReference(e).factory) return;
    const auto name = ui.proc.presets.entries().getReference(e).name;
    juce::Component::SafePointer<PresetBrowser> safe(this);
    juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon, "Delete preset",
        "Move \"" + name + "\" to the trash?", "DELETE", "CANCEL", nullptr,
        juce::ModalCallbackFunction::create([safe, e](int result) {
            if (result != 1 || safe == nullptr) return;
            safe->ui.proc.presets.remove(e);
            safe->refresh();
        }));
}

void PresetBrowser::importPreset()
{
    chooser = std::make_unique<juce::FileChooser>("Import FRAKTOR preset", juce::File(), "*.fraktorpreset");
    juce::Component::SafePointer<PresetBrowser> safe(this);
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [safe](const juce::FileChooser& fc) {
            if (safe == nullptr) return;
            const auto f = fc.getResult();
            if (f != juce::File() && ! safe->ui.proc.presets.importFile(f))
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Import", "Not a valid FRAKTOR preset.");
            safe->refresh();
        });
}

void PresetBrowser::exportSelected()
{
    const int e = selectedEntry() >= 0 ? selectedEntry() : ui.proc.presets.currentIndex();
    if (e < 0) return;
    const auto name = ui.proc.presets.entries().getReference(e).name;
    chooser = std::make_unique<juce::FileChooser>("Export FRAKTOR preset",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(name + ".fraktorpreset"), "*.fraktorpreset");
    juce::Component::SafePointer<PresetBrowser> safe(this);
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                         | juce::FileBrowserComponent::warnAboutOverwriting,
        [safe, e](const juce::FileChooser& fc) {
            if (safe == nullptr) return;
            const auto f = fc.getResult();
            if (f != juce::File()) safe->ui.proc.presets.exportEntry(e, f);
        });
}

void PresetBrowser::showFileMenu(juce::Component* anchor)
{
    juce::PopupMenu m;
    m.addItem(1, "Save As...");
    m.addItem(2, "Rename current user preset...");
    m.addItem(3, "Import preset...");
    m.addItem(4, "Export current preset...");
    m.addSeparator();
    m.addItem(5, "Randomize (unlocked parameters)");
    m.addItem(6, "Init (reset everything)");
    juce::Component::SafePointer<PresetBrowser> safe(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(anchor), [safe](int r) {
        if (safe == nullptr) return;
        auto& pm = safe->ui.proc.presets;
        switch (r)
        {
            case 1: safe->showSaveAs(); break;
            case 2:
                if (pm.currentIndex() >= 0) { safe->refresh(); safe->list.selectRow(safe->rows.indexOf(pm.currentIndex())); safe->rename(); }
                break;
            case 3: safe->importPreset(); break;
            case 4: safe->list.deselectAllRows(); safe->exportSelected(); break;
            case 5: safe->ui.proc.randomize(); break;
            case 6: pm.loadFactory(-1); break;
            default: break;
        }
        if (safe->onChanged) safe->onChanged();
    });
}

void PresetBrowser::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black.withAlpha(0.6f));
    auto r = getLocalBounds().reduced(150, 60).toFloat();
    FraktorLookAndFeel::drawPanel(g, r);
    drawCaption(g, "PRESET BROWSER", r.toNearestInt().reduced(16, 8).removeFromTop(24));
}

void PresetBrowser::resized()
{
    auto r = getLocalBounds().reduced(150, 60).reduced(16, 12);
    auto top = r.removeFromTop(24);
    close.setBounds(top.removeFromRight(80));
    r.removeFromTop(8);
    auto filters = r.removeFromTop(26);
    search.setBounds(filters.removeFromLeft(360));
    filters.removeFromLeft(10);
    category.setBounds(filters.removeFromLeft(220));
    filters.removeFromLeft(10);
    favOnly.setBounds(filters.removeFromLeft(140));
    auto buttons = r.removeFromBottom(30);
    r.removeFromBottom(8);
    list.setBounds(r);
    const int bw = buttons.getWidth() / 7;
    for (auto* b : { &load, &saveAs, &renameBtn, &del, &fav, &imp, &exp })
        b->setBounds(buttons.removeFromLeft(bw).reduced(3, 0));
}

} // namespace fraktor::ui
