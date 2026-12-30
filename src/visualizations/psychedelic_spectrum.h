// Psychedelic Spectrum, ported from the C# PsychedelicSpectrumVisualizer.
#pragma once
#include <wrl/client.h>
#include <algorithm>
#include <cmath>
#include <vector>

#include "spectrum.h"
#include "visualization.h"

namespace viz::psychedelic_spectrum {

class View : public Visualization {
public:
    const wchar_t* Name() const override { return L"Psychedelic Spectrum"; }
    void Update(AudioStream& audio, double gain, double dt) override;

    void DrawSignal(const Canvas&) override {}  // the original has no glow

    void DrawBackground(const Canvas& c) override;

    void DrawForeground(const Canvas& c) override;

private:
    static constexpr int kBuckets = equalizer::Spectrum::kBands;
    static constexpr double kPi = 3.141592653589793;

    // Fully saturated color wheel; hue in degrees, alpha 0..255.
    static D2D1_COLOR_F Psychedelic(double hue, double alpha);

    static D2D1_POINT_2F Polar(D2D1_POINT_2F center, double radius, double angle);

    void Petal(const Canvas& c, ID2D1StrokeStyle* caps, D2D1_POINT_2F center,
               double maxRadius, double angle, double level, int colorIndex) const;

    equalizer::Spectrum spectrum_;
    double phase_ = 0;
};

}  // namespace viz::psychedelic_spectrum
