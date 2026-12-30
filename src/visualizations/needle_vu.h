// Two analog VU meters with swinging needles. 0 VU is -12 dBFS.
#pragma once
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <vector>

#include "visualization.h"

namespace viz::needle_vu {

class View : public Visualization {
public:
    const wchar_t* Name() const override { return L"Analog VU Meters"; }

    // Like the LED meter, this ignores the trace gain.
    void Update(AudioStream& audio, double, double dt) override;

    void DrawBackground(const Canvas& c) override;

    void DrawSignal(const Canvas& c) override;

    void DrawForeground(const Canvas& c) override;

private:
    struct Dial { D2D1_RECT_F face; D2D1_POINT_2F pivot; float radius; };

    // Needle travel is linear in voltage, as on a real VU meter; +3 is full scale.
    static double Position(double db) { return std::pow(10.0, (db - 3) / 20); }

    static Dial Fit(const D2D1_RECT_F& a, int ch);

    static D2D1_POINT_2F Point(const Dial& d, double position, float scale);

    static void Label(const Canvas& c, const wchar_t* s, D2D1_POINT_2F at, float scale);

    double needle_[2]{}, hold_[2]{};
};

}  // namespace viz::needle_vu
