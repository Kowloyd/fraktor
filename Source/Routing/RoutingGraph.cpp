// FRAKTOR — (c) fiftONE3 — RoutingGraph.cpp
#include "RoutingGraph.h"

namespace fraktor
{

static constexpr int kOrders[6][3] = { {0,1,2}, {0,2,1}, {1,0,2}, {1,2,0}, {2,0,1}, {2,1,0} };
static constexpr PID kLevelParams[3] = { PID::RouteLevelClassic, PID::RouteLevelTube, PID::RouteLevelExp };

RouteTopology RouteTopology::resolve(const ParamSnapshot& p) noexcept
{
    RouteTopology t;
    const int o = clampv(p.i(PID::RouteOrder), 0, 5);
    for (int s = 0; s < 3; ++s) t.engineOfSlot[static_cast<size_t>(s)] = kOrders[o][s];

    switch (static_cast<RouteMode>(clampv(p.i(PID::RouteMode), 0, 3)))
    {
        case RouteMode::Serial:   t.sourceOfSlot = { -1, 0, 1 }; break;
        case RouteMode::Parallel: t.sourceOfSlot = { -1, -1, -1 }; break;
        case RouteMode::Hybrid:   t.sourceOfSlot = { -1, 0, 0 }; break;
        case RouteMode::Custom:
        {
            const int l2 = p.i(PID::RouteLink2), l3 = p.i(PID::RouteLink3);
            t.sourceOfSlot[0] = -1;
            t.sourceOfSlot[1] = l2 == 0 ? 0 : -1;
            t.sourceOfSlot[2] = l3 == 0 ? 1 : (l3 == 1 ? 0 : -1);
            break;
        }
    }
    for (int s = 0; s < 3; ++s)
    {
        bool used = false;
        for (int k = 0; k < 3; ++k) used |= t.sourceOfSlot[static_cast<size_t>(k)] == s;
        t.terminal[static_cast<size_t>(s)] = ! used;
    }
    return t;
}

void RoutingGraph::prepare(double sampleRate, int maxBlock)
{
    classicNode.prepare(sampleRate, maxBlock);
    tubeNode.prepare(sampleRate, maxBlock);
    exp.prepare(sampleRate, maxBlock);
    expRamp.prepare(sampleRate, 0.02);
    expRamp.setImmediate(0.f);
    for (int c = 0; c < 2; ++c) expDry[c].assign(static_cast<size_t>(maxBlock), 0.f);
    input.allocate(maxBlock);
    for (auto& b : nodeOut) b.allocate(maxBlock);
    for (auto& a : align) for (auto& d : a) d.prepare(32768);
    latency = 0;
    switchStep = static_cast<float>(1.0 / std::max(1.0, 0.008 * sampleRate));   // 8 ms dip
    switchGain = 1.f; switching = false; hasTopology = false;
}

void RoutingGraph::reset() noexcept
{
    classicNode.reset(); tubeNode.reset(); exp.reset();
    for (auto& a : align) for (auto& d : a) d.reset();
}

int RoutingGraph::engineLatency(int e) const noexcept
{
    switch (e)
    {
        case 0: return classicNode.getLatency();
        case 1: return tubeNode.getLatency();
        default: return expLatency;
    }
}

int RoutingGraph::configure(const ParamSnapshot& p, const ProcessContext& ctx, EngineSelect sel) noexcept
{
    const int osLog2 = ctx.ecoMode ? std::min(ctx.oversamplingLog2, 2) : ctx.oversamplingLog2;
    classicNode.configure(osLog2);
    tubeNode.configure(osLog2);
    const int el = exp.configure(p, ctx);
    expLatency = p.b(PID::ExpOn) ? el : 0;
    const RouteTopology wanted = RouteTopology::resolve(p);
    if (! hasTopology) { topo = wanted; hasTopology = true; }
    // a structural change is applied at the bottom of a short output dip
    switching = ! wanted.sameAs(topo);
    if (switching) pending = wanted;

    switch (sel)
    {
        case EngineSelect::Clean:        latency = 0; break;
        case EngineSelect::Classic:      latency = engineLatency(0); break;
        case EngineSelect::Tube:         latency = engineLatency(1); break;
        case EngineSelect::Experimental: latency = engineLatency(2); break;
        case EngineSelect::FullChain:    latency = latencyOf(topo, &pathLatency); break;
    }
    return latency;
}

int RoutingGraph::latencyOf(const RouteTopology& t, std::array<int, 3>* paths) const noexcept
{
    std::array<int, 3> pl {};
    int lat = 0;
    for (int s = 0; s < 3; ++s)
    {
        const int src = t.sourceOfSlot[static_cast<size_t>(s)];
        pl[static_cast<size_t>(s)] = (src < 0 ? 0 : pl[static_cast<size_t>(src)]) + engineLatency(t.engineOfSlot[static_cast<size_t>(s)]);
        if (t.terminal[static_cast<size_t>(s)]) lat = std::max(lat, pl[static_cast<size_t>(s)]);
    }
    if (paths != nullptr) *paths = pl;
    return lat;
}

void RoutingGraph::runEngine(int e, StereoView v, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra) noexcept
{
    if (e == 0) { classicNode.process(v, p, PID::ClassicOn); return; }
    if (e == 1) { tubeNode.process(v, p, PID::TubeOn); return; }

    // Experimental node: latency is variable (modules), so on/off is a
    // crossfade from the undelayed input into the (delayed) engine output.
    expRamp.setTarget(p.b(PID::ExpOn) ? 1.f : 0.f);
    if (! expRamp.isSmoothing() && expRamp.getCurrent() <= 0.f) return;
    const int n = std::min(v.n, static_cast<int>(expDry[0].size()));
    std::copy(v.l, v.l + n, expDry[0].begin());
    std::copy(v.r, v.r + n, expDry[1].begin());
    exp.process(v, p, ctx, extra);
    for (int i = 0; i < n; ++i)
    {
        const float r = expRamp.next();
        v.l[i] = expDry[0][static_cast<size_t>(i)] + (v.l[i] - expDry[0][static_cast<size_t>(i)]) * r;
        v.r[i] = expDry[1][static_cast<size_t>(i)] + (v.r[i] - expDry[1][static_cast<size_t>(i)]) * r;
    }
}

void RoutingGraph::process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra, EngineSelect sel) noexcept
{
    const int n = std::min(io.n, input.size());
    switch (sel)
    {
        case EngineSelect::Clean: return;
        case EngineSelect::Classic:      runEngine(0, io, p, ctx, extra); return;
        case EngineSelect::Tube:         runEngine(1, io, p, ctx, extra); return;
        case EngineSelect::Experimental: runEngine(2, io, p, ctx, extra); return;
        case EngineSelect::FullChain: break;
    }

    input.copyFrom({ io.l, io.r, n });
    for (int s = 0; s < 3; ++s)
    {
        const int src = topo.sourceOfSlot[static_cast<size_t>(s)];
        StereoBuffer& from = src < 0 ? input : nodeOut[static_cast<size_t>(src)];
        StereoBuffer& to = nodeOut[static_cast<size_t>(s)];
        std::copy(from.left(), from.left() + n, to.left());
        std::copy(from.right(), from.right() + n, to.right());
        const int e = topo.engineOfSlot[static_cast<size_t>(s)];
        runEngine(e, to.view(n), p, ctx, extra);
        const float g = dbToGain(p[kLevelParams[e]]);
        if (g != 1.f)
            for (int i = 0; i < n; ++i) { to.left()[i] *= g; to.right()[i] *= g; }
    }

    int terminals = 0;
    std::fill(io.l, io.l + n, 0.f);
    std::fill(io.r, io.r + n, 0.f);
    for (int s = 0; s < 3; ++s)
    {
        StereoBuffer& b = nodeOut[static_cast<size_t>(s)];
        const int d = latency - pathLatency[static_cast<size_t>(s)];
        for (int i = 0; i < n; ++i)
        {
            align[s][0].push(b.left()[i]);
            align[s][1].push(b.right()[i]);
        }
        if (! topo.terminal[static_cast<size_t>(s)]) continue;
        ++terminals;
        for (int i = 0; i < n; ++i)
        {
            io.l[i] += align[s][0].readInt(d + (n - 1 - i));
            io.r[i] += align[s][1].readInt(d + (n - 1 - i));
        }
    }
    const float norm = 1.f / static_cast<float>(std::max(1, terminals));
    for (int i = 0; i < n; ++i) { io.l[i] *= norm; io.r[i] *= norm; }

    // click-free topology switch: fade out -> swap -> fade in (next chunks)
    if (switching || switchGain < 1.f)
    {
        bool reachedZero = false;
        for (int i = 0; i < n; ++i)
        {
            if (switching) { switchGain -= switchStep; if (switchGain <= 0.f) { switchGain = 0.f; reachedZero = true; } }
            else if (holdSamples > 0) { --holdSamples; switchGain = 0.f; }
            else switchGain = std::min(1.f, switchGain + switchStep);
            io.l[i] *= switchGain; io.r[i] *= switchGain;
        }
        if (reachedZero)
        {
            topo = pending;              // latency is recomputed by the next configure()
            switching = false;
            for (auto& a : align) for (auto& d : a) d.reset();
            // the new path delivers its (abruptly re-routed) signal after its latency:
            // stay silent until then so the fade-in starts on settled audio
            holdSamples = latencyOf(topo, nullptr) + 32;
        }
    }
}

} // namespace fraktor
