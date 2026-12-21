// FRAKTOR — (c) fiftONE3 — ParamTable.cpp
#include "ParamTable.h"

#include <algorithm>

namespace fraktor
{

#define FRAKTOR_SPEC_X(e, id, name, kind, mn, mx, def, centre, choices, mod) \
    ParamSpec { id, name, ParamKind::kind, mn, mx, def, centre, choices, (mod) != 0 },

static const ParamSpec kSpecs[] = { FRAKTOR_PARAM_LIST(FRAKTOR_SPEC_X) };
#undef FRAKTOR_SPEC_X

static_assert(sizeof(kSpecs) / sizeof(kSpecs[0]) == static_cast<size_t>(kNumParams),
              "spec table and PID enum out of sync");

const ParamSpec& spec(PID p) noexcept { return kSpecs[idx(p)]; }
const ParamSpec* allSpecs() noexcept  { return kSpecs; }

static float skewFor(const ParamSpec& s) noexcept
{
    // Same formula as juce::NormalisableRange::setSkewForCentre
    return std::log(0.5f) / std::log((s.centre - s.min) / (s.max - s.min));
}

float normalise(const ParamSpec& s, float plain) noexcept
{
    const float range = s.max - s.min;
    if (range <= 0.f) return 0.f;
    float p = std::clamp((plain - s.min) / range, 0.f, 1.f);
    if (s.hasSkew() && p > 0.f)
        p = std::pow(p, skewFor(s));
    return p;
}

float denormalise(const ParamSpec& s, float norm) noexcept
{
    float n = std::clamp(norm, 0.f, 1.f);
    if (s.hasSkew() && n > 0.f)
        n = std::exp(std::log(n) / skewFor(s));
    float v = s.min + (s.max - s.min) * n;
    if (s.kind != ParamKind::F) v = std::round(v);
    return v;
}

std::vector<std::string> choiceList(const ParamSpec& s)
{
    std::vector<std::string> out;
    if (s.choices == nullptr || *s.choices == 0) return out;
    if (std::string(s.choices) == FRAKTOR_MODTARGETS) return modTargetNames();
    std::string cur;
    for (const char* c = s.choices; *c; ++c)
    {
        if (*c == '|') { out.push_back(cur); cur.clear(); }
        else cur.push_back(*c);
    }
    out.push_back(cur);
    return out;
}

const std::vector<PID>& modTargets()
{
    static const std::vector<PID> targets = []
    {
        std::vector<PID> t;
        t.push_back(PID::Count);                 // index 0 = None
        for (int i = 0; i < kNumParams; ++i)
            if (kSpecs[i].modulatable && kSpecs[i].kind == ParamKind::F)
                t.push_back(static_cast<PID>(i));
        return t;
    }();
    return targets;
}

std::vector<std::string> modTargetNames()
{
    std::vector<std::string> n;
    n.emplace_back("None");
    const auto& t = modTargets();
    for (size_t i = 1; i < t.size(); ++i)
        n.emplace_back(spec(t[i]).name);
    return n;
}

int numModTargets() noexcept { return static_cast<int>(modTargets().size()); }

} // namespace fraktor
