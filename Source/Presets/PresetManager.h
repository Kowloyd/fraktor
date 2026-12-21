// FRAKTOR — (c) fiftONE3 — PresetManager.h
// Factory + user presets: load, save, save-as, rename, delete, favourites,
// search, category filter, import / export. Message thread only.
// User presets: <user app data>/fiftONE3/FRAKTOR/Presets/*.fraktorpreset
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

class FraktorProcessor;

namespace fraktor
{

class PresetManager : private juce::AudioProcessorParameter::Listener
{
public:
    struct Entry
    {
        juce::String name, category;
        bool factory = true;
        int factoryIndex = -1;
        juce::File file;
        bool favourite = false;
    };

    explicit PresetManager(FraktorProcessor& p);
    ~PresetManager() override;

    void attachListeners();
    void refresh();
    const juce::Array<Entry>& entries() const noexcept { return list; }
    juce::Array<int> filtered(const juce::String& search, const juce::String& category, bool favouritesOnly) const;
    juce::StringArray categories() const;

    bool load(int entryIndex);
    bool loadFactory(int factoryIndex);
    void loadNext(int delta);
    bool saveAs(const juce::String& name, const juce::String& category);
    bool save();                                    // overwrite current user preset
    bool rename(int entryIndex, const juce::String& newName);
    bool remove(int entryIndex);
    void toggleFavourite(int entryIndex);
    bool importFile(const juce::File& f);
    bool exportEntry(int entryIndex, const juce::File& destination);

    juce::String currentName() const { return current; }
    int  currentIndex() const noexcept { return currentEntry; }
    bool isDirty() const noexcept { return dirty.load(); }
    void setCurrentName(const juce::String& n) { current = n; }
    void markDirty() noexcept { dirty = true; }
    static juce::File userDirectory();

private:
    void parameterValueChanged(int, float) override { if (! suppress) dirty = true; }
    void parameterGestureChanged(int, bool) override {}
    juce::File favouritesFile() const { return userDirectory().getChildFile("favourites.txt"); }
    void loadFavourites();
    void saveFavourites() const;
    juce::String keyFor(const Entry& e) const { return (e.factory ? "F:" : "U:") + e.name; }

    FraktorProcessor& proc;
    juce::Array<Entry> list;
    juce::StringArray favourites;
    juce::String current { "Init" };
    int currentEntry = -1;
    std::atomic<bool> dirty { false };
    bool suppress = false;
};

} // namespace fraktor
