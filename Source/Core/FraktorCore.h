// FRAKTOR — (c) fiftONE3 — FraktorCore.h
// Complete, framework-independent FRAKTOR signal path. The JUCE processor
// only converts host parameters into a ParamSnapshot and host transport into
// a ProcessContext. The host block is processed in chunks of 64 samples:
//
//   for each chunk:
//     Motion Designer -> Modulation Matrix -> modulated snapshot
//     Global input -> Multiband / Routing / Engines -> Global output
//
// Everything here is real-time safe after prepare().
#pragma once

#include "AudioTypes.h"
#include "../Global/GlobalProcessor.h"
#include "../Modulation/ModulationMatrix.h"
#include "../Motion/MotionDesigner.h"
#include "../Multiband/MultibandProcessor.h"

namespace fraktor
{

class FraktorCore
{
public:
    static constexpr int kChunk = 64;

    void prepare(double sampleRate, int maxBlock);
    void reset() noexcept;
    void setModuleOrder(const std::array<int, kNumModules>& order) noexcept { multiband.setModuleOrder(order); }

    /** Processes n samples in place (stereo). Returns the current latency. */
    int process(float* left, float* right, int n, const ParamSnapshot& base, const ProcessContext& ctx) noexcept;

    /** Latency the current parameters imply (call on the audio thread). */
    int getLatency() const noexcept { return latency; }
    double getSampleRate() const noexcept { return sr; }

    MotionDesigner& motion() noexcept { return motionDesigner; }
    ModulationMatrix& matrix() noexcept { return modMatrix; }
    MultibandProcessor& bands() noexcept { return multiband; }
    GlobalProcessor& global() noexcept { return globalProc; }

private:
    double sr = 48000.0;
    MotionDesigner motionDesigner;
    ModulationMatrix modMatrix;
    MultibandProcessor multiband;
    GlobalProcessor globalProc;
    ParamSnapshot modulated;
    StereoBuffer lastOut;
    int latency = 0;
};

} // namespace fraktor
