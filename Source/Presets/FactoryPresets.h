// FRAKTOR — (c) fiftONE3 — FactoryPresets.h
// Factory preset table. Data format: "param_id=value;param_id=@Choice Text;..."
// Unlisted parameters take their default value. motionPreset >= 0 applies
// that motion preset to channel A after the parameters.
#pragma once

namespace fraktor
{

struct FactoryPreset
{
    const char* name;
    const char* category;
    const char* data;
    int motionPreset;
};

int numFactoryPresets() noexcept;
const FactoryPreset& factoryPreset(int index) noexcept;

} // namespace fraktor
