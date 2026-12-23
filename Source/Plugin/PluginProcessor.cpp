// FRAKTOR — (c) fiftONE3 — PluginProcessor.cpp
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ParameterLayout.h"
#include "../Motion/MotionPresets.h"

using namespace fraktor;

namespace
{
    const juce::Identifier kMotionTree { "MOTION" };
    const juce::Identifier kOrderProp  { "moduleOrder" };
    const juce::Identifier kLocksProp  { "locks" };
    const juce::Identifier kPresetProp { "presetName" };
    const juce::Identifier kVersionProp{ "fraktorVersion" };
    const juce::Identifier kScaleProp  { "guiScale" };

    juce::String floatsToString(const float* v, int n)
    {
        juce::StringArray s;
        for (int i = 0; i < n; ++i) s.add(juce::String(v[i], 4));
        return s.joinIntoString(",");
    }
    void stringToFloats(const juce::String& str, float* out, int n, float def)
    {
        juce::StringArray s; s.addTokens(str, ",", {});
        for (int i = 0; i < n; ++i) out[i] = i < s.size() ? s[i].getFloatValue() : def;
    }

    /** Undo step for an edit of one channel's step pattern / curves. */
    struct PatternEditAction final : juce::UndoableAction
    {
        PatternEditAction(FraktorProcessor& p, int c, const PatternSnapshot& b, const PatternSnapshot& a)
            : proc(p), channel(c), before(b), after(a) {}
        bool perform() override { after.applyTo(proc.core().motion().pattern(channel)); proc.presets.markDirty(); return true; }
        bool undo() override    { before.applyTo(proc.core().motion().pattern(channel)); proc.presets.markDirty(); return true; }
        int getSizeInUnits() override { return static_cast<int>(sizeof(PatternSnapshot) * 2 / 64); }
        FraktorProcessor& proc;
        int channel;
        PatternSnapshot before, after;
    };

    /** Undo step for a change of the experimental module order. */
    struct ModuleOrderAction final : juce::UndoableAction
    {
        ModuleOrderAction(FraktorProcessor& p, const std::array<int, kNumModules>& b, const std::array<int, kNumModules>& a)
            : proc(p), before(b), after(a) {}
        bool perform() override { proc.applyModuleOrder(after); proc.presets.markDirty(); return true; }
        bool undo() override    { proc.applyModuleOrder(before); proc.presets.markDirty(); return true; }
        FraktorProcessor& proc;
        std::array<int, kNumModules> before, after;
    };
}

FraktorProcessor::FraktorProcessor()
    : juce::AudioProcessor(BusesProperties()
                               .withInput("Input", juce::AudioChannelSet::stereo(), true)
                               .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, &undoManager, "FRAKTOR", createParameterLayout()),
      presets(*this)
{
    for (int i = 0; i < kNumParams; ++i)
    {
        const juce::String id(allSpecs()[i].id);
        params[static_cast<size_t>(i)] = apvts.getParameter(id);
        raw[static_cast<size_t>(i)] = apvts.getRawParameterValue(id);
        jassert(params[static_cast<size_t>(i)] != nullptr && raw[static_cast<size_t>(i)] != nullptr);
    }
    for (int i = 0; i < kNumModules; ++i) moduleOrder[static_cast<size_t>(i)] = i;
    base.setDefaults();
    presets.attachListeners();
    presets.refresh();
    presets.loadFactory(-1);   // Init state
    undoManager.clearUndoHistory();   // a fresh instance starts with nothing to undo
}

FraktorProcessor::~FraktorProcessor() = default;

// ============================================================================ audio
bool FraktorProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return layouts.getMainInputChannelSet() == out;
}

void FraktorProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    dsp.prepare(sampleRate, samplesPerBlock);
    monoScratch.assign(static_cast<size_t>(std::max(samplesPerBlock, 1) * 2), 0.f);
    for (int i = 0; i < kNumParams; ++i) base.v[static_cast<size_t>(i)] = raw[static_cast<size_t>(i)]->load();
    ProcessContext ctx;
    ctx.sampleRate = sampleRate;
    ctx.oversamplingLog2 = base.i(PID::GlobalOversampling);
    ctx.ecoMode = base.b(PID::GlobalEco);
    reportedLatency = dsp.bands().configure(base, ctx);
    setLatencySamples(reportedLatency);
    samplePosition = 0;
    wasPlaying = false;
}

void FraktorProcessor::releaseResources() {}

void FraktorProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels();
    for (int c = numIn; c < buffer.getNumChannels(); ++c) buffer.clear(c, 0, n);
    if (n == 0 || buffer.getNumChannels() == 0) return;

    for (int i = 0; i < kNumParams; ++i)
        base.v[static_cast<size_t>(i)] = raw[static_cast<size_t>(i)]->load(std::memory_order_relaxed);

    ProcessContext ctx;
    ctx.sampleRate = getSampleRate();
    if (auto* ph = getPlayHead())
    {
        if (const auto pos = ph->getPosition())
        {
            if (const auto bpm = pos->getBpm()) { ctx.bpm = *bpm; ctx.hasTempo = true; }
            if (const auto ppq = pos->getPpqPosition()) ctx.ppq = *ppq;
            if (const auto ts = pos->getTimeSignature()) { ctx.timeSigNum = ts->numerator; ctx.timeSigDen = ts->denominator; }
            ctx.isPlaying = pos->getIsPlaying();
        }
    }
    ctx.transportJustStarted = ctx.isPlaying && ! wasPlaying;
    wasPlaying = ctx.isPlaying;
    ctx.samplePos = samplePosition;
    ctx.oversamplingLog2 = base.i(PID::GlobalOversampling);
    ctx.ecoMode = base.b(PID::GlobalEco);
    hostBpm.store(ctx.bpm, std::memory_order_relaxed);
    hostPlaying.store(ctx.isPlaying, std::memory_order_relaxed);

    std::array<int, kNumModules> order {};
    for (int i = 0; i < kNumModules; ++i) order[static_cast<size_t>(i)] = moduleOrder[static_cast<size_t>(i)].load(std::memory_order_relaxed);
    dsp.setModuleOrder(order);

    float* left = buffer.getWritePointer(0);
    const bool mono = buffer.getNumChannels() < 2 || numIn < 2;
    int latency = 0;
    if (mono)
    {
        // dual-mono processing through the stereo core, in slices that fit the
        // pre-allocated scratch buffer (robust if the host exceeds the announced size)
        const int slice = std::max(1, static_cast<int>(monoScratch.size()));
        for (int off = 0; off < n; off += slice)
        {
            const int len = std::min(slice, n - off);
            float* l = left + off;
            float* r = monoScratch.data();
            std::copy(l, l + len, r);
            ProcessContext c = ctx;
            c.ppq = ctx.ppq + off * ctx.bpm / 60.0 / ctx.sampleRate;
            c.samplePos = ctx.samplePos + off;
            c.transportJustStarted = ctx.transportJustStarted && off == 0;
            latency = dsp.process(l, r, len, base, c);
            for (int i = 0; i < len; ++i) l[i] = 0.5f * (l[i] + r[i]);
        }
    }
    else
    {
        latency = dsp.process(left, buffer.getWritePointer(1), n, base, ctx);
    }

    if (latency != reportedLatency)
    {
        reportedLatency = latency;
        setLatencySamples(latency);
    }
    samplePosition += n;
}

juce::AudioProcessorParameter* FraktorProcessor::getBypassParameter() const
{
    return param(PID::GlobalBypass);
}

juce::AudioProcessorEditor* FraktorProcessor::createEditor() { return new FraktorEditor(*this); }

// ============================================================================ params
void FraktorProcessor::setParamPlain(PID p, float plain)
{
    if (auto* prm = param(p))
        prm->setValueNotifyingHost(prm->convertTo0to1(plain));
}

float FraktorProcessor::getParamPlain(PID p) const noexcept
{
    return raw[static_cast<size_t>(idx(p))]->load();
}

void FraktorProcessor::resetAllToDefault()
{
    for (auto* p : params)
        if (p != nullptr) p->setValueNotifyingHost(p->getDefaultValue());
    for (int c = 0; c < kNumMotionChannels; ++c) dsp.motion().pattern(c).clear();
    for (int i = 0; i < kNumModules; ++i) moduleOrder[static_cast<size_t>(i)] = i;
}

// ============================================================================ module order
std::array<int, kNumModules> FraktorProcessor::getModuleOrder() const noexcept
{
    std::array<int, kNumModules> o {};
    for (int i = 0; i < kNumModules; ++i) o[static_cast<size_t>(i)] = moduleOrder[static_cast<size_t>(i)].load();
    return o;
}

int FraktorProcessor::positionOfModule(int m) const noexcept
{
    for (int i = 0; i < kNumModules; ++i) if (moduleOrder[static_cast<size_t>(i)].load() == m) return i;
    return -1;
}

void FraktorProcessor::moveModule(int m, int delta)
{
    const auto before = getModuleOrder();
    auto o = before;
    const int pos = positionOfModule(m);
    const int to = pos + delta;
    if (pos < 0 || to < 0 || to >= kNumModules) return;
    std::swap(o[static_cast<size_t>(pos)], o[static_cast<size_t>(to)]);
    undoManager.beginNewTransaction("Move module");
    undoManager.perform(new ModuleOrderAction(*this, before, o));   // perform() applies the new order
}

void FraktorProcessor::applyModuleOrder(const std::array<int, kNumModules>& o)
{
    // publish element-wise; the engine validates the permutation and keeps the
    // previous order for the (at most one) chunk that could observe a half-written swap
    for (int i = 0; i < kNumModules; ++i) moduleOrder[static_cast<size_t>(i)].store(o[static_cast<size_t>(i)]);
}

void FraktorProcessor::beginPatternEdit(int channel)
{
    if (channel < 0 || channel >= kNumMotionChannels) return;
    editBefore[static_cast<size_t>(channel)] = PatternSnapshot::capture(dsp.motion().pattern(channel));
    editOpen[static_cast<size_t>(channel)] = true;
}

void FraktorProcessor::endPatternEdit(int channel, const juce::String& actionName, bool newTransaction)
{
    if (channel < 0 || channel >= kNumMotionChannels || ! editOpen[static_cast<size_t>(channel)]) return;
    editOpen[static_cast<size_t>(channel)] = false;
    const auto after = PatternSnapshot::capture(dsp.motion().pattern(channel));
    if (after == editBefore[static_cast<size_t>(channel)]) return;             // nothing changed
    if (newTransaction) undoManager.beginNewTransaction(actionName);
    undoManager.perform(new PatternEditAction(*this, channel, editBefore[static_cast<size_t>(channel)], after));
}

// ============================================================================ motion
void FraktorProcessor::applyMotionPreset(int presetIndex, int channel)
{
    auto& pat = dsp.motion().pattern(channel);
    const auto res = fraktor::applyMotionPreset(presetIndex, pat);
    for (const auto& [field, value] : res.params)
        setParamPlain(motionParam(channel, field), value);
    pat.resetRequest = true;
}

void FraktorProcessor::randomizeMotionPattern(int channel)
{
    auto& pat = dsp.motion().pattern(channel);
    const float depth = getParamPlain(motionParam(channel, PID::MotionARandDepth)) * 0.01f;
    juce::Random rng(static_cast<int64_t>(getParamPlain(motionParam(channel, PID::MotionASeed))) * 7919 + juce::Time::currentTimeMillis());
    for (int i = 0; i < kMotionSteps; ++i)
    {
        const auto k = static_cast<size_t>(i);
        const float old = pat.value[k].load();
        pat.value[k] = juce::jlimit(0.f, 1.f, old + (rng.nextFloat() - old) * depth);
    }
}

// ============================================================================ randomizer
bool FraktorProcessor::isLocked(PID p) const { return locked.contains(paramId(p)); }

void FraktorProcessor::setLocked(PID p, bool l)
{
    if (l) locked.addIfNotAlreadyThere(paramId(p));
    else locked.removeString(paramId(p));
}

void FraktorProcessor::randomize()
{
    static const PID never[] = { PID::GlobalInput, PID::GlobalOutput, PID::GlobalMix, PID::GlobalCeiling, PID::GlobalLimiter,
                                 PID::GlobalBypass, PID::GlobalAutoGain, PID::GlobalDelta, PID::GlobalOversampling,
                                 PID::GlobalEco, PID::GlobalLowCut, PID::GlobalHighCut };
    undoManager.beginNewTransaction("Randomize");
    juce::Random rng;
    // experimental modules: enable a random 0..3 of the unlocked ones
    const PID moduleOn[kNumModules] = { PID::WaveOn, PID::FreqOn, PID::GranOn, PID::DigiOn, PID::SpecOn,
                                        PID::DynOn, PID::FbOn, PID::TempOn, PID::StOn, PID::ChaosOn };
    const int enable = rng.nextInt(4);
    juce::Array<int> pool;
    for (int m = 0; m < kNumModules; ++m) if (! isLocked(moduleOn[m])) pool.add(m);
    for (int m : pool) setParamPlain(moduleOn[m], 0.f);
    for (int k = 0; k < enable && pool.size() > 0; ++k)
    {
        const int pick = rng.nextInt(pool.size());
        setParamPlain(moduleOn[pool[pick]], 1.f);
        pool.remove(pick);
    }
    for (int i = 0; i < kNumParams; ++i)
    {
        const auto p = static_cast<PID>(i);
        if (isLocked(p) || std::find(std::begin(never), std::end(never), p) != std::end(never)) continue;
        if (std::find(std::begin(moduleOn), std::end(moduleOn), p) != std::end(moduleOn)) continue;
        const juce::String id(spec(p).id);
        if (id.startsWith("motion_") || id.startsWith("mb_")) continue;   // keep rhythm + band layout
        if (id.endsWith("_output") || id.endsWith("_on")) continue;       // keep gain staging + engine switches
        params[static_cast<size_t>(i)]->setValueNotifyingHost(rng.nextFloat());
    }
}

// ============================================================================ A/B
void FraktorProcessor::selectAB(int slot)
{
    slot = juce::jlimit(0, 1, slot);
    if (slot == abSlot) return;
    abStates[abSlot] = getStateTree();
    abSlot = slot;
    if (abStates[slot].isValid()) setStateFromTree(abStates[slot]);
}

void FraktorProcessor::copyCurrentToOtherSlot()
{
    abStates[1 - abSlot] = getStateTree();
}

// ============================================================================ state
void FraktorProcessor::writeMotion(juce::ValueTree& tree) const
{
    juce::ValueTree m(kMotionTree);
    for (int c = 0; c < kNumMotionChannels; ++c)
    {
        auto& pat = const_cast<FraktorCore&>(dsp).motion().pattern(c);
        float v[kMotionSteps], pr[kMotionSteps], ve[kMotionSteps], le[kMotionSteps], re[kMotionSteps], sk[kMotionSteps], ac[kMotionSteps];
        for (int i = 0; i < kMotionSteps; ++i)
        {
            const auto k = static_cast<size_t>(i);
            v[i] = pat.value[k]; pr[i] = pat.prob[k]; ve[i] = pat.velocity[k]; le[i] = pat.length[k];
            re[i] = static_cast<float>(pat.repeat[k].load()); sk[i] = pat.skip[k] ? 1.f : 0.f; ac[i] = pat.accent[k] ? 1.f : 0.f;
        }
        float cu[kCurvePoints], ec[kCurvePoints];
        for (int i = 0; i < kCurvePoints; ++i) { cu[i] = pat.curve[static_cast<size_t>(i)]; ec[i] = pat.envCurve[static_cast<size_t>(i)]; }
        const juce::String pre = "c" + juce::String(c) + "_";
        m.setProperty(pre + "value", floatsToString(v, kMotionSteps), nullptr);
        m.setProperty(pre + "prob", floatsToString(pr, kMotionSteps), nullptr);
        m.setProperty(pre + "velocity", floatsToString(ve, kMotionSteps), nullptr);
        m.setProperty(pre + "length", floatsToString(le, kMotionSteps), nullptr);
        m.setProperty(pre + "repeat", floatsToString(re, kMotionSteps), nullptr);
        m.setProperty(pre + "skip", floatsToString(sk, kMotionSteps), nullptr);
        m.setProperty(pre + "accent", floatsToString(ac, kMotionSteps), nullptr);
        m.setProperty(pre + "curve", floatsToString(cu, kCurvePoints), nullptr);
        m.setProperty(pre + "envcurve", floatsToString(ec, kCurvePoints), nullptr);
    }
    tree.appendChild(m, nullptr);
}

void FraktorProcessor::readMotion(const juce::ValueTree& tree)
{
    const auto m = tree.getChildWithName(kMotionTree);
    if (! m.isValid()) return;
    for (int c = 0; c < kNumMotionChannels; ++c)
    {
        auto& pat = dsp.motion().pattern(c);
        const juce::String pre = "c" + juce::String(c) + "_";
        float v[kMotionSteps], pr[kMotionSteps], ve[kMotionSteps], le[kMotionSteps], re[kMotionSteps], sk[kMotionSteps], ac[kMotionSteps];
        stringToFloats(m.getProperty(pre + "value"), v, kMotionSteps, 0.f);
        stringToFloats(m.getProperty(pre + "prob"), pr, kMotionSteps, 1.f);
        stringToFloats(m.getProperty(pre + "velocity"), ve, kMotionSteps, 1.f);
        stringToFloats(m.getProperty(pre + "length"), le, kMotionSteps, 1.f);
        stringToFloats(m.getProperty(pre + "repeat"), re, kMotionSteps, 1.f);
        stringToFloats(m.getProperty(pre + "skip"), sk, kMotionSteps, 0.f);
        stringToFloats(m.getProperty(pre + "accent"), ac, kMotionSteps, 0.f);
        for (int i = 0; i < kMotionSteps; ++i)
        {
            const auto k = static_cast<size_t>(i);
            pat.value[k] = juce::jlimit(0.f, 1.f, v[i]); pat.prob[k] = juce::jlimit(0.f, 1.f, pr[i]);
            pat.velocity[k] = juce::jlimit(0.f, 1.f, ve[i]); pat.length[k] = juce::jlimit(0.05f, 1.f, le[i]);
            pat.repeat[k] = juce::jlimit(1, 4, juce::roundToInt(re[i])); pat.skip[k] = sk[i] > 0.5f; pat.accent[k] = ac[i] > 0.5f;
        }
        float cu[kCurvePoints];
        stringToFloats(m.getProperty(pre + "curve"), cu, kCurvePoints, 0.5f);
        for (int i = 0; i < kCurvePoints; ++i) pat.curve[static_cast<size_t>(i)] = juce::jlimit(0.f, 1.f, cu[i]);
        if (m.hasProperty(pre + "envcurve"))                   // older states (v0.1) have only one curve
        {
            float ec[kCurvePoints];
            stringToFloats(m.getProperty(pre + "envcurve"), ec, kCurvePoints, 0.5f);
            for (int i = 0; i < kCurvePoints; ++i) pat.envCurve[static_cast<size_t>(i)] = juce::jlimit(0.f, 1.f, ec[i]);
        }
        else
            for (int i = 0; i < kCurvePoints; ++i) pat.envCurve[static_cast<size_t>(i)] = pat.curve[static_cast<size_t>(i)].load();
        pat.resetRequest = true;
    }
}

juce::ValueTree FraktorProcessor::getStateTree()
{
    auto state = apvts.copyState();
    for (auto name : { kMotionTree })
        if (auto old = state.getChildWithName(name); old.isValid()) state.removeChild(old, nullptr);
    writeMotion(state);
    juce::StringArray o;
    for (int v : getModuleOrder()) o.add(juce::String(v));
    state.setProperty(kOrderProp, o.joinIntoString(","), nullptr);
    state.setProperty(kLocksProp, locked.joinIntoString(","), nullptr);
    state.setProperty(kPresetProp, presets.currentName(), nullptr);
    state.setProperty(kVersionProp, JucePlugin_VersionString, nullptr);
    state.setProperty(kScaleProp, guiScale, nullptr);
    return state;
}

void FraktorProcessor::setStateFromTree(const juce::ValueTree& tree)
{
    if (! tree.hasType(apvts.state.getType())) return;
    auto clean = tree.createCopy();
    if (auto m = clean.getChildWithName(kMotionTree); m.isValid()) clean.removeChild(m, nullptr);
    apvts.replaceState(clean);
    readMotion(tree);

    juce::StringArray o; o.addTokens(tree.getProperty(kOrderProp).toString(), ",", {});
    if (o.size() == kNumModules)
    {
        bool seen[kNumModules] {}; bool ok = true;
        for (const auto& s : o) { const int v = s.getIntValue(); ok &= v >= 0 && v < kNumModules && ! seen[v]; if (ok) seen[v] = true; }
        if (ok) for (int i = 0; i < kNumModules; ++i) moduleOrder[static_cast<size_t>(i)] = o[i].getIntValue();
    }
    locked.clear();
    locked.addTokens(tree.getProperty(kLocksProp).toString(), ",", {});
    locked.removeEmptyStrings();
    presets.setCurrentName(tree.getProperty(kPresetProp, "Init").toString());
    if (tree.hasProperty(kScaleProp))
        guiScale = juce::jlimit(0.75f, 1.5f, static_cast<float>(tree.getProperty(kScaleProp)));
}

void FraktorProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto xml = getStateTree().createXml())
        copyXmlToBinary(*xml, destData);
}

void FraktorProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        setStateFromTree(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FraktorProcessor(); }
