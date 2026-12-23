// FRAKTOR — (c) fiftONE3 — PresetManager.cpp
#include "PresetManager.h"
#include "FactoryPresets.h"
#include "../Plugin/PluginProcessor.h"

namespace fraktor
{

static const char* kExt = ".fraktorpreset";

PresetManager::PresetManager(FraktorProcessor& p) : proc(p) {}

PresetManager::~PresetManager()
{
    for (auto* prm : proc.getParameters()) prm->removeListener(this);
}

void PresetManager::attachListeners()
{
    for (auto* prm : proc.getParameters()) prm->addListener(this);
}

juce::File PresetManager::userDirectory()
{
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                   .getChildFile("fiftONE3").getChildFile("FRAKTOR").getChildFile("Presets");
    if (! dir.exists()) dir.createDirectory();
    return dir;
}

void PresetManager::loadFavourites()
{
    favourites.clear();
    const auto f = favouritesFile();
    if (f.existsAsFile()) favourites.addLines(f.loadFileAsString());
    favourites.removeEmptyStrings();
}

void PresetManager::saveFavourites() const
{
    favouritesFile().replaceWithText(favourites.joinIntoString("\n"));
}

void PresetManager::refresh()
{
    loadFavourites();
    list.clear();
    for (int i = 0; i < numFactoryPresets(); ++i)
    {
        const auto& fp = factoryPreset(i);
        Entry e; e.name = fp.name; e.category = fp.category; e.factory = true; e.factoryIndex = i;
        e.favourite = favourites.contains(keyFor(e));
        list.add(e);
    }
    auto files = userDirectory().findChildFiles(juce::File::findFiles, false, juce::String("*") + kExt);
    files.sort();
    for (const auto& f : files)
    {
        Entry e; e.factory = false; e.file = f; e.name = f.getFileNameWithoutExtension(); e.category = "User";
        if (auto xml = juce::XmlDocument::parse(f))
            e.category = xml->getStringAttribute("category", "User");
        e.favourite = favourites.contains(keyFor(e));
        list.add(e);
    }
}

juce::StringArray PresetManager::categories() const
{
    juce::StringArray c;
    for (const auto& e : list) c.addIfNotAlreadyThere(e.category);
    return c;
}

juce::Array<int> PresetManager::filtered(const juce::String& search, const juce::String& category, bool favOnly) const
{
    juce::Array<int> out;
    for (int i = 0; i < list.size(); ++i)
    {
        const auto& e = list.getReference(i);
        if (favOnly && ! e.favourite) continue;
        if (category.isNotEmpty() && category != "All" && e.category != category) continue;
        if (search.isNotEmpty() && ! e.name.containsIgnoreCase(search) && ! e.category.containsIgnoreCase(search)) continue;
        out.add(i);
    }
    return out;
}

bool PresetManager::loadFactory(int factoryIndex)
{
    const juce::ScopedValueSetter<bool> svs(suppress, true);
    proc.undoManager.beginNewTransaction("Load preset");
    proc.beginAllPatternEdits();
    proc.resetAllToDefault();

    if (factoryIndex < 0 || factoryIndex >= numFactoryPresets())
    {
        // Init: neutral sound, motion A pre-drawn (no destinations assigned)
        auto& pat = proc.core().motion().pattern(0);
        for (int i = 0; i < kMotionSteps; ++i)
        {
            const float t = static_cast<float>(i % 16) / 16.f;
            pat.value[static_cast<size_t>(i)] = 0.5f + 0.4f * std::sin(t * juce::MathConstants<float>::twoPi * 2.f - 1.2f);
        }
        proc.endAllPatternEdits();
        current = "Init"; currentEntry = -1; dirty = false;
        return true;
    }

    const auto& fp = factoryPreset(factoryIndex);
    if (fp.motionPreset >= 0) proc.applyMotionPreset(fp.motionPreset, 0);

    juce::StringArray pairs; pairs.addTokens(fp.data, ";", {});
    for (const auto& kv : pairs)
    {
        const auto key = kv.upToFirstOccurrenceOf("=", false, false).trim();
        const auto val = kv.fromFirstOccurrenceOf("=", false, false).trim();
        auto* prm = proc.apvts.getParameter(key);
        if (prm == nullptr) { jassertfalse; continue; }
        if (val.startsWithChar('@'))
        {
            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(prm))
            {
                const int index = choice->choices.indexOf(val.substring(1));
                if (index >= 0) prm->setValueNotifyingHost(prm->convertTo0to1(static_cast<float>(index)));
                else jassertfalse;
            }
        }
        else prm->setValueNotifyingHost(prm->convertTo0to1(val.getFloatValue()));
    }
    proc.endAllPatternEdits();
    current = fp.name;
    for (int i = 0; i < list.size(); ++i)
        if (list.getReference(i).factory && list.getReference(i).factoryIndex == factoryIndex) currentEntry = i;
    dirty = false;
    return true;
}

bool PresetManager::load(int entryIndex)
{
    if (! juce::isPositiveAndBelow(entryIndex, list.size())) return false;
    const auto& e = list.getReference(entryIndex);
    if (e.factory) { const bool ok = loadFactory(e.factoryIndex); currentEntry = entryIndex; return ok; }

    auto xml = juce::XmlDocument::parse(e.file);
    if (xml == nullptr) return false;
    const juce::ScopedValueSetter<bool> svs(suppress, true);
    proc.undoManager.beginNewTransaction("Load preset");
    proc.beginAllPatternEdits();
    const float keepScale = proc.guiScale;            // a preset never changes the GUI size
    proc.setStateFromTree(juce::ValueTree::fromXml(*xml));
    proc.guiScale = keepScale;
    proc.endAllPatternEdits();
    current = e.name; currentEntry = entryIndex; dirty = false;
    return true;
}

void PresetManager::loadNext(int delta)
{
    if (list.isEmpty()) return;
    int i = currentEntry < 0 ? (delta > 0 ? -1 : 0) : currentEntry;
    i = (i + delta + list.size()) % list.size();
    load(i);
}

bool PresetManager::saveAs(const juce::String& name, const juce::String& category)
{
    const auto clean = juce::File::createLegalFileName(name.trim());
    if (clean.isEmpty()) return false;
    current = clean;
    auto tree = proc.getStateTree();
    auto xml = tree.createXml();
    if (xml == nullptr) return false;
    xml->setAttribute("category", category.isNotEmpty() ? category : juce::String("User"));
    const auto file = userDirectory().getChildFile(clean + kExt);
    if (! xml->writeTo(file)) return false;
    refresh();
    for (int i = 0; i < list.size(); ++i)
        if (! list.getReference(i).factory && list.getReference(i).file == file) currentEntry = i;
    dirty = false;
    return true;
}

bool PresetManager::save()
{
    if (! juce::isPositiveAndBelow(currentEntry, list.size()) || list.getReference(currentEntry).factory)
        return false;                                       // factory presets are read-only -> use Save As
    const auto& e = list.getReference(currentEntry);
    return saveAs(e.name, e.category);
}

bool PresetManager::rename(int entryIndex, const juce::String& newName)
{
    if (! juce::isPositiveAndBelow(entryIndex, list.size()) || list.getReference(entryIndex).factory) return false;
    const auto clean = juce::File::createLegalFileName(newName.trim());
    if (clean.isEmpty()) return false;
    const auto e = list.getReference(entryIndex);
    const auto target = e.file.getSiblingFile(clean + kExt);
    if (target.exists() || ! e.file.moveFileTo(target)) return false;
    if (favourites.contains(keyFor(e))) { favourites.removeString(keyFor(e)); favourites.add("U:" + clean); saveFavourites(); }
    if (currentEntry == entryIndex) current = clean;
    refresh();
    return true;
}

bool PresetManager::remove(int entryIndex)
{
    if (! juce::isPositiveAndBelow(entryIndex, list.size()) || list.getReference(entryIndex).factory) return false;
    const auto e = list.getReference(entryIndex);
    if (! e.file.moveToTrash() && ! e.file.deleteFile()) return false;   // trash first (recoverable)
    favourites.removeString(keyFor(e)); saveFavourites();
    if (currentEntry == entryIndex) currentEntry = -1;
    refresh();
    return true;
}

void PresetManager::toggleFavourite(int entryIndex)
{
    if (! juce::isPositiveAndBelow(entryIndex, list.size())) return;
    auto& e = list.getReference(entryIndex);
    e.favourite = ! e.favourite;
    if (e.favourite) favourites.addIfNotAlreadyThere(keyFor(e)); else favourites.removeString(keyFor(e));
    saveFavourites();
}

bool PresetManager::importFile(const juce::File& f)
{
    if (! f.existsAsFile()) return false;
    auto xml = juce::XmlDocument::parse(f);
    if (xml == nullptr || ! xml->hasTagName("FRAKTOR")) return false;
    const auto dest = userDirectory().getNonexistentChildFile(f.getFileNameWithoutExtension(), kExt, false);
    if (! f.copyFileTo(dest)) return false;
    refresh();
    return true;
}

bool PresetManager::exportEntry(int entryIndex, const juce::File& destination)
{
    if (! juce::isPositiveAndBelow(entryIndex, list.size())) return false;
    const auto& e = list.getReference(entryIndex);
    if (! e.factory) return e.file.copyFileTo(destination.withFileExtension(kExt));
    // factory: export the current state if that preset is loaded, else load it first
    if (currentEntry != entryIndex) load(entryIndex);
    auto xml = proc.getStateTree().createXml();
    if (xml == nullptr) return false;
    xml->setAttribute("category", e.category);
    return xml->writeTo(destination.withFileExtension(kExt));
}

} // namespace fraktor
