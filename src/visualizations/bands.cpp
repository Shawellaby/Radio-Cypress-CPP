#include "bands.h"

namespace viz::bands {

std::vector<double> LowPass(std::vector<double> v, double cutoff, int hz) {
    const double k = 1.0 - std::exp(-6.283185307179586 * cutoff / hz);
    for (int pass = 0; pass < 2; ++pass) {
        double y = 0;
        for (double& x : v) { y += k * (x - y); x = y; }
    }
    return v;
}

std::vector<std::vector<double>> Split(const std::vector<double>& raw,
                                              int warm, int hz) {
    std::vector<std::vector<double>> out;
    std::vector<double> below(raw.size(), 0.0);
    for (double cutoff : {250.0, 1000.0, 4000.0, 0.0}) {
        std::vector<double> low = cutoff > 0 ? LowPass(raw, cutoff, hz) : raw;
        std::vector<double> band(raw.size() - warm);
        for (size_t i = 0; i < band.size(); ++i)
            band[i] = low[warm + i] - below[warm + i];
        out.push_back(std::move(band));
        below = std::move(low);
    }
    return out;
}

void DrawKey(const Canvas& c, float x, float y, float dx, float dy) {
    const wchar_t* labels[] = {L"< 250 Hz", L"250 Hz-1 kHz", L"1-4 kHz", L"> 4 kHz"};
    for (int i = 0; i < 4; ++i, x += dx, y += dy) {
        c.Color(D2D1::ColorF(kColors[i]));
        c.Text(labels[i], D2D1::RectF(x, y, x + 150, y + 24), c.text);
    }
}

}  // namespace viz::bands
