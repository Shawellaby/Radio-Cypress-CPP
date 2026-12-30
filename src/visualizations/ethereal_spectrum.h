// Ethereal Spectrum, ported from the C# EtherealSpectrumVisualizer.
#pragma once
#include <wrl/client.h>
#include <algorithm>
#include <cmath>
#include <deque>
#include <numeric>
#include <vector>

#include "spectrum.h"
#include "visualization.h"

namespace viz::ethereal_spectrum {

class View : public Visualization {
public:
    const wchar_t* Name() const override { return L"Ethereal Spectrum"; }
    void Update(AudioStream& audio, double gain, double dt) override;

    void DrawBackground(const Canvas& c) override;

    void DrawSignal(const Canvas& c) override;

    void DrawForeground(const Canvas& c) override;

private:
    static constexpr int kBuckets = equalizer::Spectrum::kBands;
    static constexpr int kLayers = 9, kPoints = 150, kHistory = 12;
    static constexpr double kPi = 3.141592653589793;

    struct Frame {
        std::vector<std::vector<D2D1_POINT_2F>> layers;  // in 0..1 coordinates
        double energy, bass, mid, treble;
    };

    double Average(int from, int to) const;
    double Level(double ratio) const;
    static float Alpha(double a);
    static double Fraction(double v) { return v - std::floor(v); }

    static D2D1_COLOR_F Blend(UINT32 from, UINT32 to, double amount);
    static D2D1_COLOR_F Ethereal(double ratio, double bass, double mid, double treble);

    // Radial gradient over an ellipse, or over `fill` when one is given.
    static void Radial(const Canvas& c, D2D1_POINT_2F center, float rx, float ry,
                       D2D1_COLOR_F inner, D2D1_COLOR_F outer, D2D1_RECT_F fill = {});

    void AddWaves();

    void DrawColumns(const Canvas& c, float w, float h);

    void DrawWaves(const Canvas& c, float w, float h);

    void DrawParticles(const Canvas& c, float w, float h);

    equalizer::Spectrum spectrum_;
    std::deque<Frame> history_;
    double phase_ = 0, wait_ = 0, energy_ = 0, bass_ = 0, mid_ = 0, treble_ = 0;
};

}  // namespace viz::ethereal_spectrum
