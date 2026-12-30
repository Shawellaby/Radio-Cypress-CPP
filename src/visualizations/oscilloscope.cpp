#include "oscilloscope.h"

namespace viz::oscilloscope {

void View::OnKey(WPARAM key) {
    if (key == 'C') color_ = !color_;
}

void View::Update(AudioStream& audio, double gain, double) {
    std::vector<double> raw;
    const int hz = audio.Snapshot(raw, kSamples, kWarm);
    for (double& v : raw) v *= gain * (kDivY / 2.0);

    std::vector<std::vector<double>> layers;
    if (color_) {
        layers = bands::Split(raw, kWarm, hz);
    } else {
        layers.emplace_back(raw.begin() + kWarm, raw.end());
    }
    history_.push_back(std::move(layers));
    if (history_.size() > kHistory) history_.pop_front();
}

void View::DrawSignal(const Canvas& c) {
    const D2D1_RECT_F& r = c.area;
    const float w = r.right - r.left, h = r.bottom - r.top;
    const float cy = r.top + h / 2, div = h / kDivY;
    c.dc->PushAxisAlignedClip(r, D2D1_ANTIALIAS_MODE_ALIASED);

    const int count = static_cast<int>(history_.size());
    for (int n = 0; n < count; ++n) {  // oldest first
        for (size_t layer = 0; layer < history_[n].size(); ++layer) {
            const auto& samples = history_[n][layer];
            auto point = [&](int i) {
                return D2D1::Point2F(r.left + w * i / (kSamples - 1),
                                     cy - static_cast<float>(samples[i]) * div);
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
            c.Color(D2D1::ColorF(rgb, newest ? 1.0f : 0.35f * (n + 1) / count));
            c.dc->DrawGeometry(path.Get(), c.brush, newest ? 2.2f : 1.2f, c.round);
        }
    }
    c.dc->PopAxisAlignedClip();
}

void View::DrawBackground(const Canvas& c) {
    const D2D1_RECT_F& r = c.area;
    const float w = r.right - r.left, h = r.bottom - r.top;
    const float cx = r.left + w / 2, cy = r.top + h / 2;

    c.Color(D2D1::ColorF(0x1E4630));
    for (int i = 0; i <= kDivX; ++i)
        c.Line(r.left + w * i / kDivX, r.top, r.left + w * i / kDivX, r.bottom);
    for (int i = 0; i <= kDivY; ++i)
        c.Line(r.left, r.top + h * i / kDivY, r.right, r.top + h * i / kDivY);

    c.Color(D2D1::ColorF(0x468260));
    c.Line(cx, r.top, cx, r.bottom);
    c.Line(r.left, cy, r.right, cy);
    for (int i = 0; i <= kDivX * 5; ++i) {
        const float x = r.left + w * i / (kDivX * 5);
        c.Line(x, cy - 3, x, cy + 3);
    }
    for (int i = 0; i <= kDivY * 5; ++i) {
        const float y = r.top + h * i / (kDivY * 5);
        c.Line(cx - 3, y, cx + 3, y);
    }
}

void View::DrawForeground(const Canvas& c) {
    if (color_) bands::DrawKey(c, c.area.left + 8, c.area.bottom - 28, 150, 0);
}

}  // namespace viz::oscilloscope
