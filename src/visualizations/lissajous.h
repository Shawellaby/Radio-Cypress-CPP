// LissajousScope visualization: left channel moves X, right channel moves Y.
// C toggles the four frequency-band colors.
#pragma once
#include <wrl/client.h>

#include <algorithm>
#include <deque>
#include <vector>

#include "bands.h"
#include "visualization.h"

namespace viz::lissajous {

class View : public Visualization {
public:
    const wchar_t* Name() const override { return L"Lissajous Scope"; }
    void OnKey(WPARAM key) override;

    void Update(AudioStream& audio, double gain, double) override;

    void DrawSignal(const Canvas& c) override;

    void DrawBackground(const Canvas& c) override;

    void DrawForeground(const Canvas& c) override;

private:
    static constexpr int kSamples = 1500, kHistory = 4, kWarm = 1000;

    struct Sweep { std::vector<double> left, right; };
    struct Square { float x, y, half; };  // center and half the side length

    static Square Fit(const D2D1_RECT_F& r);

    bool color_ = false;
    std::deque<std::vector<Sweep>> history_;  // sweeps of layers
};

}  // namespace viz::lissajous
