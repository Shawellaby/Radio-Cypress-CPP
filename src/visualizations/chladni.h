// Chladni sand: grains on a vibrating square plate gather where it stands still.
#pragma once
#include <random>
#include <vector>

#include "bands.h"
#include "spectrum.h"
#include "visualization.h"

namespace viz::chladni {

class View : public Visualization {
public:
    View();

    const wchar_t* Name() const override { return L"Chladni Sand"; }
    void Update(AudioStream& audio, double gain, double dt) override;

    void DrawSignal(const Canvas& c) override;
    void DrawBackground(const Canvas& c) override;
    void DrawForeground(const Canvas& c) override;
    void OnKey(WPARAM key) override;

private:
    static constexpr int kGrains = 16000;
    static constexpr int kGroups = 4;  // one per color band

    struct Grain { float x, y, vx, vy; };  // the plate spans 0..1

    static D2D1_RECT_F Plate(const D2D1_RECT_F& area);

    float Random() { return unit_(random_); }  // 0..1
    int PitchMode(double dt);
    void Shake(float loud, float kick, float dt);

    equalizer::Spectrum spectrum_;
    std::vector<Grain> grains_;
    std::minstd_rand random_{1};
    std::uniform_real_distribution<float> unit_{0.0f, 1.0f};

    double average_[equalizer::Spectrum::kBands]{};  // usual level of each band
    double bass_ = 0;                                // usual bass energy
    double sinceBeat_ = 0, sinceChange_ = 0, held_ = 0;
    int mode_ = 2, candidate_ = 2;
    float energy_[kGroups]{};  // 0..1 loudness of each color band
    bool color_ = false;
};

}  // namespace viz::chladni
