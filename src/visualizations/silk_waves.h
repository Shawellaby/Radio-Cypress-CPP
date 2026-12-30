// Silk waves: a translucent landscape where the music rolls in as crests.
#pragma once
#include <array>
#include <deque>
#include <vector>

#include "spectrum.h"
#include "visualization.h"

namespace viz::silk_waves {

class View : public Visualization {
public:
    const wchar_t* Name() const override { return L"Silk Waves"; }
    void Update(AudioStream& audio, double gain, double dt) override;

    void DrawSignal(const Canvas& c) override;

private:
    static constexpr int kRows = 54, kColumns = 221;
    static constexpr int kHistory = 90;  // 3 seconds from the back to the front

    using Levels = std::array<float, equalizer::Spectrum::kBands>;

    // Height of the surface at x (-1..1) and depth z (0 = near, 1 = far).
    float Height(float x, float z) const;
    static D2D1_COLOR_F Shade(float t, float alpha);

    equalizer::Spectrum spectrum_;
    std::deque<Levels> history_{kHistory, Levels{}};  // newest first
    double time_ = 0, pending_ = 0;
};

}  // namespace viz::silk_waves
