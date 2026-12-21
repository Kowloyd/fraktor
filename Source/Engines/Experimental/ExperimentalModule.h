// FRAKTOR — (c) fiftONE3 — ExperimentalModule.h
// Common interface for the ten EXPERIMENTAL modules. A module processes its
// WET signal in place; on/off ramps, module mix, module output level and
// latency alignment of the dry path are handled by ModuleSlot.
#pragma once

#include "../../Core/AudioTypes.h"
#include "../../Parameters/ParamSnapshot.h"

namespace fraktor
{

enum class ModuleId : int
{
    Wave = 0, Frequency, Granular, Digital, Spectral, Dynamic, Feedback, Temporal, Stereo, Chaos, Count
};
constexpr int kNumModules = static_cast<int>(ModuleId::Count);
constexpr int kMaxActiveModules = 6;     // initial implementation limit (architecture allows more)

struct ModuleInfo
{
    const char* name;
    PID onParam, mixParam, outParam;
};

const ModuleInfo& moduleInfo(ModuleId id) noexcept;

/** Extra inputs some modules need from the engine. */
struct ModuleIO
{
    const float* crossFeedbackL = nullptr;   // previous output of the whole plugin
    const float* crossFeedbackR = nullptr;
};

class ExperimentalModule
{
public:
    virtual ~ExperimentalModule() = default;
    /** Allocation happens here only. */
    virtual void prepare(double sampleRate, int maxBlock) = 0;
    virtual void reset() noexcept = 0;
    /** Called every chunk before getLatencySamples()/process(): apply structural
        settings (FFT size, internal oversampling). Must not allocate. */
    virtual void configure(const ParamSnapshot&, const ProcessContext&) noexcept {}
    virtual void process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra) noexcept = 0;
    virtual int  getLatencySamples() const noexcept { return 0; }
};

} // namespace fraktor
