// FRAKTOR — (c) fiftONE3 — ParameterLayout.cpp
#include "ParameterLayout.h"

namespace fraktor
{

static juce::String unitFor(const ParamSpec& s)
{
    const juce::String id(s.id);
    const bool motion = id.startsWith("motion_");
    if (id == "temp_slicems" || id.endsWith("_attack") || id.endsWith("_release")
        || id == "fb_delay" || id == "gran_size") return "ms";
    if (id.endsWith("_input") || id.endsWith("_output") || (id.startsWith("mb_") && id.endsWith("_drive"))
        || id.endsWith("emph") || id == "global_ceiling" || id.startsWith("route_level") || id == "dyn_threshold") return "dB";
    if (id == "spec_shift") return "st";
    if (id.endsWith("_frequency") || id.endsWith("_shift") || (id.endsWith("_rate") && ! motion && id != "digi_rate")
        || id.endsWith("cut") || id.startsWith("mb_x") || id.endsWith("_speed") || id.endsWith("_hz") || id == "digi_rate") return "Hz";
    if (motion && (id.endsWith("_rise") || id.endsWith("_fall") || id.endsWith("_hold"))) return "bars";
    if (id == "digi_bits") return "bit";
    if (id.endsWith("_steps") || id.endsWith("_seed")) return {};
    return "%";
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const ParamSpec* specs = allSpecs();
    for (int i = 0; i < kNumParams; ++i)
    {
        const ParamSpec& s = specs[i];
        const juce::ParameterID pid { s.id, 1 };
        switch (s.kind)
        {
            case ParamKind::F:
            {
                juce::NormalisableRange<float> range(s.min, s.max);
                if (s.hasSkew()) range.setSkewForCentre(s.centre);
                const juce::String unit = unitFor(s);
                layout.add(std::make_unique<juce::AudioParameterFloat>(
                    pid, s.name, range, s.def,
                    juce::AudioParameterFloatAttributes().withLabel(unit)
                        .withStringFromValueFunction([unit](float v, int) {
                            const int dec = std::abs(v) < 10.f && unit != "%" ? 2 : (std::abs(v) < 100.f ? 1 : 0);
                            return juce::String(v, dec);
                        })));
                break;
            }
            case ParamKind::I:
                layout.add(std::make_unique<juce::AudioParameterInt>(pid, s.name, static_cast<int>(s.min),
                                                                     static_cast<int>(s.max), static_cast<int>(s.def)));
                break;
            case ParamKind::B:
                layout.add(std::make_unique<juce::AudioParameterBool>(pid, s.name, s.def >= 0.5f));
                break;
            case ParamKind::C:
            {
                juce::StringArray choices;
                for (const auto& c : choiceList(s)) choices.add(juce::String(c));
                layout.add(std::make_unique<juce::AudioParameterChoice>(pid, s.name, choices,
                                                                        juce::jlimit(0, choices.size() - 1, static_cast<int>(s.def))));
                break;
            }
        }
    }
    return layout;
}

} // namespace fraktor
