#include "spectrum.h"

namespace viz::equalizer {

double Spectrum::Frequency(int band) {
    static const double f[kBands] = {
        20, 25, 31.5, 40, 50, 63, 80, 100, 125, 150, 200, 250, 315, 400, 500, 630,
        800, 1000, 1250, 1600, 2000, 2500, 3150, 4000, 5000, 6300, 8000, 10000,
        12500, 16000, 20000};
    return f[band];
}

void Spectrum::Update(const std::vector<double>& samples, int hz, double gain, double dt) {
    constexpr double pi = 3.141592653589793;
    std::vector<std::complex<double>> x(kSize);
    for (int i = 0; i < kSize; ++i)  // Hann window
        x[i] = samples[i] * (0.5 - 0.5 * std::cos(2 * pi * i / (kSize - 1)));
    Fft(x);

    const double step = static_cast<double>(hz) / kSize;
    const double full = 3.0 * kSize * kSize / 32.0;  // power of a full-scale sine
    for (int b = 0; b < kBands; ++b) {
        const double f = Frequency(b), edge = std::pow(2.0, 1.0 / 6.0);
        int lo = static_cast<int>(std::ceil(f / edge / step));
        int hi = static_cast<int>(f * edge / step);
        if (hi < lo) lo = hi = static_cast<int>(f / step + 0.5);
        double power = 0;
        for (int k = lo; k <= hi && k < kSize / 2; ++k) power += std::norm(x[k]);

        // Show a 60 dB range. Bars rise at once and fall smoothly.
        const double db = 10 * std::log10(power / full + 1e-12) + 20 * std::log10(gain);
        const double v = std::clamp(1.0 + db / 60.0, 0.0, 1.0);
        level[b] = std::max(v, level[b] - 1.5 * dt);
        if (level[b] >= peak[b]) { peak[b] = level[b]; hold_[b] = 1.0; }
        else if ((hold_[b] -= dt) < 0) peak[b] = std::max(level[b], peak[b] - 0.5 * dt);
    }
}

void Spectrum::Fft(std::vector<std::complex<double>>& a) {
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) {  // bit-reversal order
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1) {
        const auto root = std::polar(1.0, -6.283185307179586 / len);
        for (size_t i = 0; i < n; i += len) {
            std::complex<double> w = 1;
            for (size_t k = 0; k < len / 2; ++k, w *= root) {
                const auto u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v;
                a[i + k + len / 2] = u - v;
            }
        }
    }
}

}  // namespace viz::equalizer
