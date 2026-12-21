// FRAKTOR — (c) fiftONE3 — DelayLine.h
// Circular delay with power-of-two capacity. Memory is allocated in prepare()
// only; read/write are real-time safe.
#pragma once

#include "DspMath.h"
#include <vector>

namespace fraktor
{

class DelayLine
{
public:
    void prepare(int maxDelaySamples)
    {
        int cap = 1;
        while (cap < maxDelaySamples + 4) cap <<= 1;
        buffer.assign(static_cast<size_t>(cap), 0.f);
        mask = cap - 1;
        writePos = 0;
    }
    void reset() noexcept { std::fill(buffer.begin(), buffer.end(), 0.f); writePos = 0; }

    void push(float x) noexcept { buffer[static_cast<size_t>(writePos)] = x; writePos = (writePos + 1) & mask; }

    /** Delay of 0 returns the most recently pushed sample. */
    float readInt(int delay) const noexcept
    {
        delay = clampv(delay, 0, mask - 2);
        return buffer[static_cast<size_t>((writePos - 1 - delay) & mask)];
    }
    /** Fractional read with 4-point Hermite interpolation. */
    float read(float delay) const noexcept
    {
        delay = clampv(delay, 1.f, static_cast<float>(mask - 3));
        const int   d = static_cast<int>(delay);
        const float f = delay - static_cast<float>(d);
        const float xm1 = readInt(d - 1), x0 = readInt(d), x1 = readInt(d + 1), x2 = readInt(d + 2);
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }
    int capacity() const noexcept { return mask + 1; }

private:
    std::vector<float> buffer { 0.f, 0.f, 0.f, 0.f };
    int mask = 3, writePos = 0;
};

} // namespace fraktor
