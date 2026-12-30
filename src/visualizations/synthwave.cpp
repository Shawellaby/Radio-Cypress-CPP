#include "synthwave.h"

namespace viz::synthwave {

void View::OnKey(WPARAM key) {
    if (key == 'C') color_ = !color_;
}

void View::Update(AudioStream& audio, double gain, double dt) {
    std::vector<double> recent;
    const int hz = audio.Latest(recent, equalizer::Spectrum::kSize);
    spectrum_.Update(recent, hz, gain, dt);

    scroll_ += dt * kRowsPerSecond;
    if (scroll_ < 1.0 && !rows_.empty()) return;
    scroll_ = std::fmod(scroll_, 1.0);
    Row row;
    std::copy(spectrum_.level, spectrum_.level + kBands, row.begin());
    rows_.push_front(row);  // newest is at the horizon
    if (rows_.size() > kRows) rows_.pop_back();
}

void View::DrawBackground(const Canvas& c) {
    const auto size = c.dc->GetSize();
    const float w = size.width, h = size.height, horizon = h * kHorizon;
    c.Color(D2D1::ColorF(0x0B0220));
    c.dc->FillRectangle(D2D1::RectF(0, 0, w, h), c.brush);

    c.Color(D2D1::ColorF(0xFFFFFF, 0.45f));  // fixed pseudo-random stars
    for (int i = 0; i < 90; ++i)
        c.dc->FillEllipse(D2D1::Ellipse(
            {std::fmod(i * 137.51f, w), std::fmod(i * 71.77f, horizon)}, 1.2f, 1.2f),
            c.brush);

    const float bass = static_cast<float>((spectrum_.level[4] + spectrum_.level[6]) / 2);
    const float radius = h * 0.2f * (1.0f + bass * 0.2f);
    const D2D1_GRADIENT_STOP s[] = {{0.0f, D2D1::ColorF(0xFFE45C)},
                                    {1.0f, D2D1::ColorF(0xFF2D95)}};
    Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> stops;
    Microsoft::WRL::ComPtr<ID2D1LinearGradientBrush> sun;
    if (FAILED(c.dc->CreateGradientStopCollection(s, 2, &stops)) ||
        FAILED(c.dc->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(
            {0, horizon - radius}, {0, horizon}), stops.Get(), &sun))) return;
    c.dc->PushAxisAlignedClip(D2D1::RectF(0, 0, w, horizon), D2D1_ANTIALIAS_MODE_ALIASED);
    c.dc->FillEllipse(D2D1::Ellipse({w / 2, horizon}, radius, radius), sun.Get());
    c.Color(D2D1::ColorF(0x0B0220));
    for (int i = 0; i < 5; ++i) {  // stripes get thicker toward the horizon
        const float y = horizon - radius * (0.48f - 0.1f * i);
        c.dc->FillRectangle(D2D1::RectF(w / 2 - radius, y, w / 2 + radius,
                                        y + 2.0f + i * 1.5f), c.brush);
    }
    c.dc->PopAxisAlignedClip();
}

void View::DrawSignal(const Canvas& c) {
    const auto size = c.dc->GetSize();
    std::array<D2D1_POINT_2F, kPoints> previous{};
    const int count = static_cast<int>(rows_.size());

    for (int n = 0; n < count; ++n) {  // far to near, so near rows hide far ones
        const float t = static_cast<float>((n + scroll_) / kRows);
        const float z = 8.0f - 7.0f * std::min(t, 1.0f);
        const float base = size.height * (kHorizon + (1 - kHorizon) / z);
        const float half = size.width * (0.1f + 0.75f / z);

        std::array<D2D1_POINT_2F, kPoints> ridge;
        for (int i = 0; i < kPoints; ++i) {
            const int j = i - (kBands - 1);  // bass at the edges, flat road in the middle
            const double level = rows_[n][Band(i)];
            const double road = std::clamp((std::abs(j) - 3) / 10.0, 0.0, 1.0);
            ridge[i] = {size.width / 2 + half * j / (kBands - 1),
                        base - static_cast<float>(std::pow(level, 1.6) * road *
                                                  size.height * 0.45 / z)};
        }
        const float alpha = 0.25f + 0.75f * std::min(t, 1.0f);
        FillBelow(c, ridge, base);

        if (n > 0) {  // lines running toward the viewer
            c.Color(D2D1::ColorF(0x8A2BE2, alpha * 0.8f));
            for (int i = 0; i < kPoints; i += 5)
                c.dc->DrawLine(previous[i], ridge[i], c.brush, 1.0f);
        }
        for (int i = 0; i + 1 < kPoints; ++i) {
            const UINT32 rgb = color_ ? BandColor(Band(i)) : (n % 4 ? 0xFF2D95 : 0x2DE2E6);
            c.Color(D2D1::ColorF(rgb, alpha));
            c.dc->DrawLine(ridge[i], ridge[i + 1], c.brush, 0.8f + 1.6f * alpha, c.round);
        }
        previous = ridge;
    }
}

void View::DrawForeground(const Canvas& c) {
    if (color_) bands::DrawKey(c, c.area.left + 8, c.area.bottom - 28, 150, 0);
}

int View::Band(int point) {  // lowest band at both edges, highest in the middle
    return kBands - 1 - std::abs(point - (kBands - 1));
}

UINT32 View::BandColor(int band) {
    const double f = equalizer::Spectrum::Frequency(band);
    return bands::kColors[f < 250 ? 0 : f < 1000 ? 1 : f < 4000 ? 2 : 3];
}

void View::FillBelow(const Canvas& c, const std::array<D2D1_POINT_2F, kPoints>& ridge,
                      float base) {
    Microsoft::WRL::ComPtr<ID2D1PathGeometry> path;
    Microsoft::WRL::ComPtr<ID2D1GeometrySink> sink;
    if (FAILED(c.factory->CreatePathGeometry(&path)) || FAILED(path->Open(&sink))) return;
    sink->BeginFigure({ridge[0].x, base + 2}, D2D1_FIGURE_BEGIN_FILLED);
    sink->AddLines(ridge.data(), kPoints);
    sink->AddLine({ridge[kPoints - 1].x, base + 2});
    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    if (FAILED(sink->Close())) return;
    c.Color(D2D1::ColorF(0x0B0220, 0.92f));
    c.dc->FillGeometry(path.Get(), c.brush);
}

}  // namespace viz::synthwave
