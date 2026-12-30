// Synthwave Terrain: the spectrum becomes mountains that scroll toward you.
// C switches between neon pink/cyan and frequency-band colors.
#pragma once
#include <wrl/client.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <deque>
#include <vector>

#include "bands.h"
#include "spectrum.h"
#include "visualization.h"

namespace viz::synthwave {

class View : public Visualization {
public:
    const wchar_t* Name() const override { return L"Synthwave Terrain"; }
    void OnKey(WPARAM key) override;

    void Update(AudioStream& audio, double gain, double dt) override;

    void DrawBackground(const Canvas& c) override;

    void DrawSignal(const Canvas& c) override;

    void DrawForeground(const Canvas& c) override;

private:
    static constexpr int kBands = equalizer::Spectrum::kBands;
    static constexpr int kPoints = 2 * kBands - 1, kRows = 28;
    static constexpr double kRowsPerSecond = 14.0;
    static constexpr float kHorizon = 0.45f;  // fraction of the window height
    using Row = std::array<double, kBands>;

    static int Band(int point);

    static UINT32 BandColor(int band);

    static void FillBelow(const Canvas& c, const std::array<D2D1_POINT_2F, kPoints>& ridge,
                          float base);

    equalizer::Spectrum spectrum_;
    std::deque<Row> rows_;
    double scroll_ = 0;
    bool color_ = false;
};

}  // namespace viz::synthwave
