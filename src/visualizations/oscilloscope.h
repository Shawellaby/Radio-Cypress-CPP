// Oscilloscope visualization. C toggles the four frequency-band colors.
#pragma once
#include <wrl/client.h>

#include <cmath>
#include <deque>
#include <vector>

#include "bands.h"
#include "visualization.h"

namespace viz::oscilloscope {

class View : public Visualization {
public:
    const wchar_t* Name() const override { return L"Oscilloscope"; }
    void OnKey(WPARAM key) override;

    void Update(AudioStream& audio, double gain, double) override;

    void DrawSignal(const Canvas& c) override;

    void DrawBackground(const Canvas& c) override;

    void DrawForeground(const Canvas& c) override;

private:
    static constexpr int kSamples = 800, kWarm = 1000, kHistory = 4;
    static constexpr int kDivX = 10, kDivY = 8;

    bool color_ = false;
    std::deque<std::vector<std::vector<double>>> history_;
};

}  // namespace viz::oscilloscope
