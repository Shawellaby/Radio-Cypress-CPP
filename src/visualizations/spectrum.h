// 31-band (1/3 octave) spectrum: FFT, band levels and falling peak markers.
#pragma once
#include <algorithm>
#include <cmath>
#include <complex>
#include <utility>
#include <vector>

namespace viz::equalizer {

class Spectrum {
public:
    static constexpr int kBands = 31;
    static constexpr int kSize = 16384;  // fine enough to separate the bass bands

    static double Frequency(int band);

    double level[kBands]{};  // 0..1, where 1 is full scale
    double peak[kBands]{};

    // samples must hold kSize values in -1..1.
    void Update(const std::vector<double>& samples, int hz, double gain, double dt);

private:
    static void Fft(std::vector<std::complex<double>>& a);

    double hold_[kBands]{};
};

}  // namespace viz::equalizer
