// FRAKTOR — (c) fiftONE3 — ParameterLayout.h
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "../Parameters/ParamTable.h"

namespace fraktor
{

/** Builds the host parameter layout from ParamTable (stable IDs, version hint 1). */
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

inline juce::String paramId(PID p) { return juce::String(spec(p).id); }

/** Font helper that compiles on JUCE 7 and JUCE 8. */
inline juce::Font uiFont(float height, bool bold = false)
{
#if JUCE_MAJOR_VERSION >= 8
    return juce::Font(juce::FontOptions(height, bold ? juce::Font::bold : juce::Font::plain));
#else
    return juce::Font(height, bold ? juce::Font::bold : juce::Font::plain);
#endif
}

} // namespace fraktor
