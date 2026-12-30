// Particle fireworks: bass beats launch bursts colored by the loudest band.
#pragma once
#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

#include "spectrum.h"
#include "visualization.h"

namespace viz::fireworks {

class View : public Visualization {
public:
    const wchar_t* Name() const override { return L"Particle Fireworks"; }

    void Update(AudioStream& audio, double gain, double dt) override;

    void DrawSignal(const Canvas& c) override;

private:
    struct Particle {
        float x, y, vx, vy, life;  // position and speed as fractions of the area
        D2D1_COLOR_F color;
    };

    float Random(float lo, float hi);

    void Burst(double power);

    equalizer::Spectrum spectrum_;
    std::vector<Particle> particles_;
    std::mt19937 rng_{std::random_device{}()};
    double since_ = 0, average_ = 0;
};

}  // namespace viz::fireworks
