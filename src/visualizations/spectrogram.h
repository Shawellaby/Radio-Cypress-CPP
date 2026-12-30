// Spectrogram waterfall: newest at the top, bass on the left.
#pragma once
#include <algorithm>
#include <array>
#include <deque>
#include <vector>

#include "spectrum.h"
#include "visualization.h"

namespace viz::spectrogram {

class View : public Visualization {
public:
    const wchar_t* Name() const override { return L"Spectrogram Waterfall"; }

    void Update(AudioStream& audio, double gain, double dt) override;

    void DrawSignal(const Canvas&) override {}  // glow would blur the map

    void DrawForeground(const Canvas& c) override;

private:
    static constexpr int kBands = equalizer::Spectrum::kBands, kRows = 150;
    using Row = std::array<double, kBands>;

    static D2D1_COLOR_F Heat(double v);

    equalizer::Spectrum spectrum_;
    std::deque<Row> rows_;
    double wait_ = 0;
};

}  // namespace viz::spectrogram
