// FRAKTOR — (c) fiftONE3 — PluginProcessor.h
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "../Core/FraktorCore.h"
#include "../Presets/PresetManager.h"

#include <array>
#include <atomic>

class FraktorProcessor final : public juce::AudioProcessor
{
public:
    FraktorProcessor();
    ~FraktorProcessor() override;

    // ---- AudioProcessor
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }   // feedback / granular / spectral tails

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;
    juce::AudioProcessorParameter* getBypassParameter() const override;

    // ---- FRAKTOR API (message thread unless noted)
    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;
    fraktor::PresetManager presets;

    fraktor::FraktorCore& core() noexcept { return dsp; }
    juce::RangedAudioParameter* param(fraktor::PID p) const noexcept { return params[static_cast<size_t>(fraktor::idx(p))]; }
    void setParamPlain(fraktor::PID p, float plain);
    float getParamPlain(fraktor::PID p) const noexcept;

    juce::ValueTree getStateTree();
    void setStateFromTree(const juce::ValueTree& tree);
    void resetAllToDefault();

    // experimental module order
    std::array<int, fraktor::kNumModules> getModuleOrder() const noexcept;
    void moveModule(int moduleIndex, int delta);
    int  positionOfModule(int moduleIndex) const noexcept;

    void applyModuleOrder(const std::array<int, fraktor::kNumModules>& order);

    // motion helpers
    void applyMotionPreset(int presetIndex, int channel);
    void randomizeMotionPattern(int channel);

    // undo / redo for step patterns and drawn curves (message thread):
    // call begin before an edit and end after it; end records one undo step
    void beginPatternEdit(int channel);
    void endPatternEdit(int channel, const juce::String& actionName = "Edit motion pattern", bool newTransaction = true);
    void beginAllPatternEdits() { for (int c = 0; c < fraktor::kNumMotionChannels; ++c) beginPatternEdit(c); }
    void endAllPatternEdits()   { for (int c = 0; c < fraktor::kNumMotionChannels; ++c) endPatternEdit(c, {}, false); }

    // randomizer with parameter locks
    void randomize();
    bool isLocked(fraktor::PID p) const;
    void setLocked(fraktor::PID p, bool locked);

    // A/B comparison
    void selectAB(int slot);
    int  getABSlot() const noexcept { return abSlot; }
    void copyCurrentToOtherSlot();

    // GUI scale (75..150 %), stored with the plugin state
    float guiScale = 1.f;

    // host info for the GUI
    std::atomic<double> hostBpm { 120.0 };
    std::atomic<bool>   hostPlaying { false };

private:
    void writeMotion(juce::ValueTree& tree) const;
    void readMotion(const juce::ValueTree& tree);

    fraktor::FraktorCore dsp;
    std::array<juce::RangedAudioParameter*, fraktor::kNumParams> params {};
    std::array<std::atomic<float>*, fraktor::kNumParams> raw {};
    fraktor::ParamSnapshot base;
    std::array<std::atomic<int>, fraktor::kNumModules> moduleOrder;
    std::vector<float> monoScratch;
    juce::StringArray locked;
    std::array<fraktor::PatternSnapshot, fraktor::kNumMotionChannels> editBefore {};
    std::array<bool, fraktor::kNumMotionChannels> editOpen {};
    juce::ValueTree abStates[2];
    int abSlot = 0;
    bool wasPlaying = false;
    int64_t samplePosition = 0;
    int reportedLatency = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FraktorProcessor)
};
