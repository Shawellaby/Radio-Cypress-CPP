// Stereo VU meter, ported from the C# VuMeterVisualizer.
#pragma once
#include <wrl/client.h>
#include <algorithm>
#include <cmath>
#include <vector>

#include "visualization.h"

namespace viz::vu_meter {

class View : public Visualization {
public:
    const wchar_t* Name() const override { return L"VU Meter"; }
    View();

    // A meter reports the real signal level, so the trace gain is not applied.
    void Update(AudioStream& audio, double, double dt) override;

    void DrawBackground(const Canvas& c) override;

    void DrawSignal(const Canvas& c) override;

private:
    static constexpr int kSegments = 36;
    static constexpr double kDb[7] = {-40, -30, -20, -10, -3, 0, 3};
    static constexpr double kPos[7] = {0.00, 0.18, 0.36, 0.56, 0.74, 0.86, 1.00};
    static constexpr const wchar_t* kMarks[7] =
        {L"-40", L"-30", L"-20", L"-10", L"-3", L"0", L"+3"};

    struct Channel { double needle = 0, peak = 0; };
    struct Layout { float x, y, width, height, gap, barX, barWidth; };

    // RMS level placed on the meter's scale. 0 VU is taken as -12 dBFS.
    static double Level(const std::vector<double>& v);

    static void Step(Channel& c, double level, double frames);

    static Layout Fit(const D2D1_RECT_F& a);

    static D2D1_ROUNDED_RECT Segment(const Layout& m, float y, int i);

    static UINT32 Zone(int i, UINT32 low, UINT32 mid, UINT32 high);

    static void Gradient(const Canvas& c, const D2D1_GRADIENT_STOP* s, UINT32 n,
                         D2D1_POINT_2F from, D2D1_POINT_2F to, const D2D1_ROUNDED_RECT& r);

    Microsoft::WRL::ComPtr<IDWriteTextFormat> Font(float size, DWRITE_FONT_WEIGHT weight);

    static void Text(const Canvas& c, const wchar_t* s, IDWriteTextFormat* f,
                     const D2D1_RECT_F& r);

    Microsoft::WRL::ComPtr<IDWriteFactory> dwrite_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> title_, label_, scale_;
    Channel left_, right_;
};

}  // namespace viz::vu_meter
