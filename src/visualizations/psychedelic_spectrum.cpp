#include "psychedelic_spectrum.h"

namespace viz::psychedelic_spectrum {

void View::Update(AudioStream& audio, double gain, double dt) {
    std::vector<double> recent;
    const int hz = audio.Latest(recent, equalizer::Spectrum::kSize);
    spectrum_.Update(recent, hz, gain, dt);
    phase_ += 0.055 * dt * 60.0;  // the C# step is per frame
}

void View::DrawBackground(const Canvas& c) {
    const auto size = c.dc->GetSize();
    const D2D1_GRADIENT_STOP s[] = {{0.0f, D2D1::ColorF(0x1F0030)},
                                    {1.0f, D2D1::ColorF(0x04000C)}};
    Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> stops;
    Microsoft::WRL::ComPtr<ID2D1RadialGradientBrush> brush;
    if (SUCCEEDED(c.dc->CreateGradientStopCollection(s, 2, &stops)) &&
        SUCCEEDED(c.dc->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(
            {size.width / 2, size.height / 2}, {0, 0}, size.width / 2, size.height / 2),
            stops.Get(), &brush)))
        c.dc->FillRectangle(D2D1::RectF(0, 0, size.width, size.height), brush.Get());
}

void View::DrawForeground(const Canvas& c) {
    const D2D1_RECT_F& a = c.area;
    const D2D1_POINT_2F center{(a.left + a.right) / 2, (a.top + a.bottom) / 2};
    const double maxRadius = std::min(a.right - a.left, a.bottom - a.top) * 0.48;

    for (int ring = 0; ring < 9; ++ring) {
        const double level = spectrum_.level[(ring * 3) % kBuckets];
        const float radius = static_cast<float>(
            maxRadius * (ring + 1) / 9.0 * (0.76 + level * 0.28));
        c.Color(Psychedelic(ring * 38 + phase_ * 90,
                            std::clamp(45 + level * 115, 45.0, 160.0)));
        c.dc->DrawEllipse(D2D1::Ellipse(center, radius, radius), c.brush,
                          static_cast<float>(5 + level * 10));
    }

    auto props = D2D1::StrokeStyleProperties();
    props.startCap = props.endCap = D2D1_CAP_STYLE_ROUND;
    Microsoft::WRL::ComPtr<ID2D1StrokeStyle> caps;
    if (FAILED(c.factory->CreateStrokeStyle(props, nullptr, 0, &caps))) return;

    const double step = 360.0 / kBuckets;
    for (int i = 0; i < kBuckets; ++i) {
        const double level = spectrum_.level[i];
        const double angle = (i * step + phase_ * 72) * kPi / 180.0;
        Petal(c, caps.Get(), center, maxRadius, angle, level, i);
        Petal(c, caps.Get(), center, maxRadius, angle + kPi, level * 0.85, i + kBuckets);
    }

    for (int i = 0; i < kBuckets; i += 2) {
        const double level = spectrum_.level[i];
        const double swirl = (i * step * 1.7 - phase_ * 110) * kPi / 180.0;
        const float radius = static_cast<float>(8 + level * 34) / 2;
        c.Color(Psychedelic(i * 21 - phase_ * 140, 210));
        c.dc->FillEllipse(D2D1::Ellipse(
            Polar(center, maxRadius * (0.18 + level * 0.68), swirl), radius, radius),
            c.brush);
    }
}

D2D1_COLOR_F View::Psychedelic(double hue, double alpha) {
    double h = std::fmod(hue, 360.0);
    if (h < 0) h += 360.0;
    auto part = [h](double n) {
        const double k = std::fmod(n + h / 60.0, 6.0);
        return static_cast<float>(1.0 - std::max(0.0, std::min({k, 4.0 - k, 1.0})));
    };
    return D2D1::ColorF(part(5), part(3), part(1), static_cast<float>(alpha / 255.0));
}

D2D1_POINT_2F View::Polar(D2D1_POINT_2F center, double radius, double angle) {
    return {center.x + static_cast<float>(std::cos(angle) * radius),
            center.y + static_cast<float>(std::sin(angle) * radius)};
}

void View::Petal(const Canvas& c, ID2D1StrokeStyle* caps, D2D1_POINT_2F center,
           double maxRadius, double angle, double level, int colorIndex) const {
    const double wobble = std::sin(phase_ * 2.4 + colorIndex * 0.65) * 0.28;
    const auto from = Polar(center, maxRadius * 0.12, angle + wobble);
    const auto to = Polar(center, maxRadius * (0.26 + level * 0.78),
                          angle - wobble * 0.4);

    c.Color(Psychedelic(colorIndex * 17 + level * 180 + phase_ * 120, 225));
    c.dc->DrawLine(from, to, c.brush, static_cast<float>(10 + level * 42), caps);

    const float radius = static_cast<float>(18 + level * 70) / 2;
    const auto flower = D2D1::Ellipse(to, radius, radius);
    c.Color(Psychedelic(colorIndex * 29 - phase_ * 160, 185));
    c.dc->FillEllipse(flower, c.brush);
    c.Color(D2D1::ColorF(0xFFFFFF, 180 / 255.0f));
    c.dc->DrawEllipse(flower, c.brush, 1.5f);
}

}  // namespace viz::psychedelic_spectrum
