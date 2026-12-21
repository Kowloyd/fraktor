// Loads the built FRAKTOR.vst3 like a DAW would and checks it.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <cstdio>

static int failures = 0;
#define EXPECT(x) do { if (!(x)) { ++failures; std::printf("  FAIL: %s\n", #x); } else std::printf("  ok:   %s\n", #x); } while (0)

static float runAudio(juce::AudioPluginInstance& p, double sr, int block, int seconds, double freq)
{
    juce::AudioBuffer<float> buf(2, block); juce::MidiBuffer midi; double ph = 0; float peak = 0; bool finite = true;
    for (int b = 0; b < int(seconds * sr / block); ++b)
    {
        for (int i = 0; i < block; ++i) { const float v = 0.5f * (float) std::sin(ph); ph += juce::MathConstants<double>::twoPi * freq / sr; buf.setSample(0, i, v); buf.setSample(1, i, v); }
        p.processBlock(buf, midi);
        for (int c = 0; c < 2; ++c) for (int i = 0; i < block; ++i) { const float v = buf.getSample(c, i); finite &= std::isfinite(v); peak = std::max(peak, std::abs(v)); }
    }
    return finite ? peak : -1.f;
}

static juce::AudioProcessorParameter* byId(juce::AudioPluginInstance& p, const juce::String& id)
{
    for (auto* prm : p.getParameters())
        if (prm->getName(128) == id) return prm;        // hosted VST3 params expose numeric IDs; look up by name
    return nullptr;
}

int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::String path = argv[1], outDir = argv[2];
    juce::AudioPluginFormatManager fm; fm.addDefaultFormats();
    juce::OwnedArray<juce::PluginDescription> types;
    juce::VST3PluginFormat vst3;
    vst3.findAllTypesForFile(types, path);
    std::printf("Plugin scan:\n");
    EXPECT(types.size() == 1);
    if (types.isEmpty()) return 1;
    std::printf("  name=%s vendor=%s category=%s version=%s\n", types[0]->name.toRawUTF8(), types[0]->manufacturerName.toRawUTF8(),
                types[0]->category.toRawUTF8(), types[0]->version.toRawUTF8());
    juce::String err;
    auto plug = fm.createPluginInstance(*types[0], 48000.0, 512, err);
    EXPECT(plug != nullptr);
    if (! plug) { std::printf("  %s\n", err.toRawUTF8()); return 1; }

    std::printf("Parameters:\n");
    const int np = plug->getParameters().size();
    std::printf("  count=%d\n", np);
    EXPECT(np >= 356);
    EXPECT(byId(*plug, "Classic Drive") != nullptr && byId(*plug, "Motion D Dest 8 Depth") != nullptr);

    std::printf("Audio at several sample rates / block sizes:\n");
    for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (int block : { 64, 512, 1024 })
        {
            plug->setPlayConfigDetails(2, 2, sr, block);
            plug->prepareToPlay(sr, block);
            const float pk = runAudio(*plug, sr, block, 1, 220.0);
            std::printf("  sr=%6.0f block=%4d peak=%.3f latency=%d\n", sr, block, pk, plug->getLatencySamples());
            if (! (pk > 0.01f && pk <= 1.0f)) { ++failures; std::printf("  FAIL: output out of range\n"); }
            plug->releaseResources();
        }

    std::printf("Automation + extreme settings:\n");
    plug->prepareToPlay(48000.0, 256);
    for (auto id : { "Wave On", "Granular On", "Spectral On", "Feedback On", "Temporal On", "Chaos On", "Digital On", "Frequency On" })
        if (auto* p = byId(*plug, id)) p->setValueNotifyingHost(1.f);
    for (auto id : { "Classic Drive", "Tube Drive", "Feedback Amount", "Grain Density", "Wave Fold Amount" })
        if (auto* p = byId(*plug, id)) p->setValueNotifyingHost(1.f);
    if (auto* p = byId(*plug, "Oversampling")) p->setValueNotifyingHost(1.f);   // 16x
    float pk = runAudio(*plug, 48000.0, 256, 3, 110.0);
    std::printf("  peak=%.3f latency=%d (spectral 2048 + 16x OS)\n", pk, plug->getLatencySamples());
    EXPECT(pk >= 0.f && pk <= 1.0f);
    EXPECT(plug->getLatencySamples() > 2048);

    std::printf("State save / restore:\n");
    if (auto* p = byId(*plug, "Classic Tone")) p->setValueNotifyingHost(0.123f);
    juce::MemoryBlock state; plug->getStateInformation(state);
    auto plug2 = fm.createPluginInstance(*types[0], 48000.0, 256, err);
    plug2->setStateInformation(state.getData(), (int) state.getSize());
    int mismatches = 0;
    for (int i = 0; i < np; ++i)
        if (std::abs(plug->getParameters()[i]->getValue() - plug2->getParameters()[i]->getValue()) > 1e-4f) ++mismatches;
    std::printf("  state=%zu bytes, mismatching params=%d\n", state.getSize(), mismatches);
    EXPECT(mismatches == 0);

    std::printf("Bypass:\n");
    if (auto* bp = plug->getBypassParameter()) { std::printf("  bypass param: %s\n", bp->getName(64).toRawUTF8()); EXPECT(true); }
    else EXPECT(false);

    std::printf("Editor:\n");
    plug2->prepareToPlay(48000.0, 512);
    runAudio(*plug2, 48000.0, 512, 2, 220.0);
    std::unique_ptr<juce::AudioProcessorEditor> ed(plug2->createEditorIfNeeded());
    EXPECT(ed != nullptr);
    if (ed)
    {
        std::printf("  editor size %dx%d\n", ed->getWidth(), ed->getHeight());
        EXPECT(ed->getWidth() == 1200 && ed->getHeight() == 820);
        ed->setVisible(true);
        for (int i = 0; i < 40; ++i) { juce::MessageManager::getInstance()->runDispatchLoopUntil(25); runAudio(*plug2, 48000.0, 512, 0, 220.0); }
        auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
        juce::File f(outDir + "/FRAKTOR_GUI_screenshot.png"); f.deleteFile();
        juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img, os);
        std::printf("  wrote %s\n", f.getFullPathName().toRawUTF8());
        ed->setSize(1800, 1230);
        juce::MessageManager::getInstance()->runDispatchLoopUntil(100);
        auto img2 = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
        juce::File f2(outDir + "/FRAKTOR_GUI_screenshot_150.png"); f2.deleteFile();
        juce::FileOutputStream os2(f2); juce::PNGImageFormat().writeImageToStream(img2, os2);
        plug2->editorBeingDeleted(ed.get());
        ed.reset();
    }
    plug.reset(); plug2.reset();
    std::printf("\nHOST TEST: %s (%d failures)\n", failures ? "FAILED" : "PASSED", failures);
    return failures ? 1 : 0;
}
