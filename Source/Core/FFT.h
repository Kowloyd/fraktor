// FRAKTOR — (c) fiftONE3 — FFT.h
// Iterative radix-2 complex FFT. Tables are built in prepare(); perform() is
// real-time safe. Platform independent (no vendor FFT dependency) so that the
// spectral engine behaves identically on every OS.
#pragma once

#include <complex>
#include <vector>

namespace fraktor
{

class FFT
{
public:
    void prepare(int order);                      // size = 2^order, allocates
    int  size() const noexcept { return n; }
    /** In-place transform. Inverse is NOT scaled (caller divides by size). */
    void perform(std::complex<float>* data, bool inverse) const noexcept;

private:
    int n = 0;
    std::vector<int> bitrev;
    std::vector<std::complex<float>> twiddle;     // n/2 forward twiddles
};

} // namespace fraktor
