#include "lissajous.h"

namespace viz::lissajous {

void View::OnKey(WPARAM key) {
    if (key == 'C') color_ = !color_;
}

void View::Update(AudioStream& audio, double gain, double) {
    std::vector<double> left, right;
    const int hz = audio.LatestStereo(left, right, kWarm + kSamples);
    for (double& v : left) v *= gain;
    for (double& v : right) v *= gain;

    std::vector<Sweep> layers;
    if (color_) {
        auto l = bands::Split(left, kWarm, hz), r = bands::Split(right, kWarm, hz);
        for (int b = 0; b < 4; ++b)
            layers.push_back({std::move(l[b]), std::move(r[b])});
    } else {
        layers.push_back({{left.begin() + kWarm, left.end()},
                          {right.begin() + kWarm, right.end()}});
    }
    history_.push_back(std::move(layers));
    if (history_.size() > kHistory) history_.pop_front();
}

void View::DrawSignal(const Canvas& c) {
    const Square q = Fit(c.area);
    c.dc->PushAxisAlignedClip(
        D2D1::RectF(q.x - q.half, q.y - q.half, q.x + q.half, q.y + q.half),
        D2D1_ANTIALIAS_MODE_ALIASED);

    const int count = static_cast<int>(history_.size());
    for (int n = 0; n < count; ++n) {  // oldest first
        for (size_t layer = 0; layer < history_[n].size(); ++layer) {
        const Sweep& s = history_[n][layer];
        auto point = [&](int i) {
            return D2D1::Point2F(q.x + static_cast<float>(s.left[i]) * q.half,
                                 q.y - static_cast<float>(s.right[i]) * q.half);
        };
        Microsoft::WRL::ComPtr<ID2D1PathGeometry> path;
        Microsoft::WRL::ComPtr<ID2D1GeometrySink> sink;
        if (FAILED(c.factory->CreatePathGeometry(&path)) ||
            FAILED(path->Open(&sink))) continue;
        sink->BeginFigure(point(0), D2D1_FIGURE_BEGIN_HOLLOW);
        for (int i = 1; i < kSamples; ++i) sink->AddLine(point(i));
        sink->EndFigure(D2D1_FIGURE_END_OPEN);
        if (FAILED(sink->Close())) continue;

        const bool newest = n == count - 1;
        const UINT32 rgb = history_[n].size() == 1 ? 0x4CFF80 : bands::kColors[layer];
        c.Color(D2D1::ColorF(rgb, newest ? 0.9f : 0.3f * (n + 1) / count));
        c.dc->DrawGeometry(path.Get(), c.brush, newest ? 1.5f : 1.0f, c.round);
        }
    }
    c.dc->PopAxisAlignedClip();
}

void View::DrawBackground(const Canvas& c) {
    const Square q = Fit(c.area);
    c.Color(D2D1::ColorF(0x1E4630));
    for (int i = -4; i <= 4; ++i) {
        const float d = q.half * i / 4;
        c.Line(q.x + d, q.y - q.half, q.x + d, q.y + q.half);
        c.Line(q.x - q.half, q.y + d, q.x + q.half, q.y + d);
    }
    c.Color(D2D1::ColorF(0x468260));
    c.Line(q.x, q.y - q.half, q.x, q.y + q.half);
    c.Line(q.x - q.half, q.y, q.x + q.half, q.y);
    c.Text(L"X: left   Y: right",
           D2D1::RectF(c.area.left, c.area.top, c.area.left + 220, c.area.top + 24),
           c.text);
}

void View::DrawForeground(const Canvas& c) {
    if (color_) bands::DrawKey(c, c.area.left + 8, c.area.bottom - 28, 150, 0);
}

View::Square View::Fit(const D2D1_RECT_F& r) {
    return {(r.left + r.right) / 2, (r.top + r.bottom) / 2,
            std::min(r.right - r.left, r.bottom - r.top) / 2};
}

}  // namespace viz::lissajous
