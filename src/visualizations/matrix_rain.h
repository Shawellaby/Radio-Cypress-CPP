// Matrix Rain Spectrum: falling glyphs, bass columns on the left, treble on the right.
#pragma once
#include <algorithm>
#include <random>
#include <vector>

#include "spectrum.h"
#include "visualization.h"

namespace viz::matrix_rain {

class View : public Visualization {
public:
    const wchar_t* Name() const override { return L"Matrix Rain"; }
    void Update(AudioStream& audio, double gain, double dt) override;

    void DrawSignal(const Canvas& c) override;

private:
    static constexpr float kScale = 3.0f, kCellW = 16.0f * kScale, kCellH = 20.0f * kScale;
    static constexpr int kGroups = 8;  // broad frequency ranges, bass to treble

    struct Drop {
        int col;
        double head, speed;  // rows, and rows per second
        int length;
    };

    double Level(int col) const;
    double Random() { return std::uniform_real_distribution<double>(0.0, 1.0)(rng_); }
    wchar_t Glyph();

    equalizer::Spectrum spectrum_;
    std::vector<Drop> drops_;
    std::vector<wchar_t> glyphs_;
    std::mt19937 rng_{std::random_device{}()};
    int cols_ = 0, rows_ = 0;
};

}  // namespace viz::matrix_rain
