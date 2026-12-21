// FRAKTOR — (c) fiftONE3 — MotionPresets.h
// The ten initial MOTION presets. A motion preset fills one channel's step
// pattern and returns the channel-A parameter values to apply (the caller
// maps them to the selected channel with motionParam()).
#pragma once

#include "MotionPattern.h"
#include "../Parameters/ParamTable.h"

#include <utility>
#include <vector>

namespace fraktor
{

struct MotionPresetResult
{
    std::vector<std::pair<PID, float>> params;   // channel-A field -> plain value
};

int numMotionPresets() noexcept;
const char* motionPresetName(int index) noexcept;
/** Fills `pattern` and returns the parameter values. Message thread only (allocates). */
MotionPresetResult applyMotionPreset(int index, MotionPattern& pattern);

} // namespace fraktor
