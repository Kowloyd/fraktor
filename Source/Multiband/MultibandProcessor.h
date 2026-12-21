// FRAKTOR — (c) fiftONE3 — MultibandProcessor.h
// Three-band processing (LOW / MID / HIGH) with Linkwitz-Riley 4th order
// crossovers. The low band receives an LR4 allpass at the upper crossover so
// that all three bands sum flat in magnitude with matched phase.
//
// Each band owns a complete RoutingGraph (independent engine state) and can
// run the full chain, a single engine, or stay clean. Bands are delay-aligned
// to the slowest band. A fourth graph processes the full-band signal when
// multiband is off; toggling multiband crossfades between both paths.
#pragma once

#include "../Routing/RoutingGraph.h"
#include "../Core/Filters.h"

#include <array>

namespace fraktor
{

class MultibandProcessor
{
public:
    void prepare(double sampleRate, int maxBlock);
    void reset() noexcept;
    void setModuleOrder(const std::array<int, kNumModules>& order) noexcept;

    int  configure(const ParamSnapshot& p, const ProcessContext& ctx) noexcept;   // returns latency
    void process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra) noexcept;
    int  getLatency() const noexcept { return latency; }

    RoutingGraph& fullGraph() noexcept { return full; }
    RoutingGraph& bandGraph(int b) noexcept { return bands[static_cast<size_t>(b)]; }

private:
    void updateCrossovers(const ParamSnapshot& p) noexcept;

    double sr = 48000.0;
    RoutingGraph full;
    std::array<RoutingGraph, 3> bands;
    LR4 xLow[2], xHigh[2], apLowAtHigh[2];
    float lastF1 = -1.f, lastF2 = -1.f;
    StereoBuffer bandBuf[3], fullBuf, dryBand[3];
    DelayLine bandAlign[3][2], bandDry[3][2];
    std::array<int, 3> bandLatency {};
    int fullLatency = 0, bandsLatency = 0, latency = 0;
    LinearSmoother mbRamp;
    LinearSmoother bandGain[3], bandMix[3];
    bool runFull = true, runBands = false;
};

} // namespace fraktor
