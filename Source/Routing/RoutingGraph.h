// FRAKTOR — (c) fiftONE3 — RoutingGraph.h
// Connects the three engines in one of four topologies:
//   SERIAL    in -> s1 -> s2 -> s3 -> out
//   PARALLEL  in -> {s1, s2, s3} -> average
//   HYBRID    in -> s1 -> {s2, s3} -> average
//   CUSTOM    s2 fed from s1 or the input, s3 fed from s2, s1 or the input;
//             every node whose output is not consumed is a terminal and is
//             mixed into the output.
// s1..s3 = engine order (route_order). Each node has a branch level.
// Terminals are latency-aligned before summing (phase-coherent parallel mix).
// Topology changes (mode / order / links) are click-free: the graph output
// dips to silence over 8 ms, the new topology is applied, then it fades in.
// A RoutingGraph can also run a single engine (used by multiband bands).
#pragma once

#include "EngineNode.h"
#include "../Engines/Classic/ClassicEngine.h"
#include "../Engines/Tube/TubeEngine.h"
#include "../Engines/Experimental/ExperimentalEngine.h"
#include "../Core/DelayLine.h"

#include <array>

namespace fraktor
{

enum class EngineSelect { FullChain = 0, Classic, Tube, Experimental, Clean };
enum class RouteMode    { Serial = 0, Parallel, Hybrid, Custom };

/** Resolved topology (pure function of the routing parameters; used by the GUI too). */
struct RouteTopology
{
    std::array<int, 3> engineOfSlot {};   // 0 classic, 1 tube, 2 experimental
    std::array<int, 3> sourceOfSlot {};   // -1 = graph input, else slot index
    std::array<bool, 3> terminal {};
    static RouteTopology resolve(const ParamSnapshot& p) noexcept;
    bool sameAs(const RouteTopology& o) const noexcept { return engineOfSlot == o.engineOfSlot && sourceOfSlot == o.sourceOfSlot; }
};

class RoutingGraph
{
public:
    void prepare(double sampleRate, int maxBlock);
    void reset() noexcept;
    void setModuleOrder(const std::array<int, kNumModules>& order) noexcept { exp.setOrder(order); }

    /** Apply structural settings; returns the latency this graph will have. */
    int  configure(const ParamSnapshot& p, const ProcessContext& ctx, EngineSelect sel) noexcept;
    void process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra, EngineSelect sel) noexcept;
    int  getLatency() const noexcept { return latency; }

    const ClassicEngine& classic() const noexcept { return classicNode.get(); }
    const TubeEngine& tube() const noexcept       { return tubeNode.get(); }
    ExperimentalEngine& experimental() noexcept   { return exp; }

private:
    void runEngine(int engine, StereoView v, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra) noexcept;
    int  engineLatency(int engine) const noexcept;
    int  latencyOf(const RouteTopology& t, std::array<int, 3>* paths) const noexcept;

    EngineNode<ClassicEngine> classicNode;
    EngineNode<TubeEngine>    tubeNode;
    ExperimentalEngine        exp;
    LinearSmoother expRamp;
    DelayLine expBypass[2];
    std::vector<float> expDry[2];

    StereoBuffer input, nodeOut[3];
    DelayLine align[3][2];
    int expLatency = 0, latency = 0;
    std::array<int, 3> pathLatency {};
    RouteTopology topo;                 // topology currently processed
    RouteTopology pending;              // requested topology (applied at the dip)
    bool  switching = false, hasTopology = false;
    float switchGain = 1.f, switchStep = 1.f / 384.f;
    int   holdSamples = 0;              // silence after a switch until the new path latency has passed
};

} // namespace fraktor
