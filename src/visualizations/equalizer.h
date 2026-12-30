// 31-band equalizer visualization (analysis is in spectrum.h).
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

#include "spectrum.h"
#include "visualization.h"

namespace viz::equalizer {

class View : public Visualization {
public:
    const wchar_t* Name() const override { return L"Equalizer"; }
    void Update(AudioStream& audio, double gain, double dt) override;

    void DrawSignal(const Canvas&) override {}

    void DrawForeground(const Canvas& c) override;

private:
    static constexpr int kSegments = 60;  // LEDs per band, 1 dB each

    static D2D1_COLOR_F SegmentColor(int segment, bool lit);

    Spectrum spectrum_;
    // Peak markers: height (0..1), velocity and seconds left before falling.
    double peak_[Spectrum::kBands]{}, speed_[Spectrum::kBands]{}, hold_[Spectrum::kBands]{};
};

}  // namespace viz::equalizer
