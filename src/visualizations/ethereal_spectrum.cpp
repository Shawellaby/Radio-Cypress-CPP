#include "ethereal_spectrum.h"

namespace viz::ethereal_spectrum {

void View::Update(AudioStream& audio, double gain, double dt) {
    std::vector<double> recent;
    const int hz = audio.Latest(recent, equalizer::Spectrum::kSize);
    spectrum_.Update(recent, hz, gain, dt);

    energy_ = Average(0, kBuckets);
    bass_ = Average(0, 8);
    mid_ = Average(8, 20);
    treble_ = Average(kBuckets / 2, kBuckets);

    // Step at 60 Hz so motion and trails match on any display.
    wait_ += dt;
    if (wait_ < 1.0 / 62.0) return;
    wait_ = 0;
    phase_ += 0.075 + energy_ * 0.08;
    AddWaves();
}

void View::DrawBackground(const Canvas& c) {
    const auto size = c.dc->GetSize();
    const float w = size.width, h = size.height;

    const D2D1_GRADIENT_STOP sky[] = {{0.0f, D2D1::ColorF(0x010104)},
        {0.42f, D2D1::ColorF(0x040710)}, {1.0f, D2D1::ColorF(0x0C050A)}};
    Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> stops;
    Microsoft::WRL::ComPtr<ID2D1LinearGradientBrush> linear;
    if (SUCCEEDED(c.dc->CreateGradientStopCollection(sky, 3, &stops)) &&
        SUCCEEDED(c.dc->CreateLinearGradientBrush(
            D2D1::LinearGradientBrushProperties({0, 0}, {w, h}), stops.Get(), &linear)))
        c.dc->FillRectangle(D2D1::RectF(0, 0, w, h), linear.Get());

    const float aura = std::max(w, h) * static_cast<float>(0.78 + energy_ * 0.18);
    Radial(c, {w * 0.12f, h * 0.42f}, aura * 0.5f, aura * 0.34f,
           D2D1::ColorF(0x48D7FF, Alpha(36 + bass_ * 70) * 0.72f),
           D2D1::ColorF(0x48D7FF, 0.0f));
    Radial(c, {w * 0.88f, h * 0.56f}, aura * 0.41f, aura * 0.28f,
           D2D1::ColorF(0xFFA05C, Alpha(32 + energy_ * 80) * 0.68f),
           D2D1::ColorF(0xFFA05C, 0.0f));
}

void View::DrawSignal(const Canvas& c) {
    const auto size = c.dc->GetSize();
    DrawColumns(c, size.width, size.height);
    DrawWaves(c, size.width, size.height);
    DrawParticles(c, size.width, size.height);
}

void View::DrawForeground(const Canvas& c) {  // vignette
    const auto size = c.dc->GetSize();
    const float w = size.width, h = size.height;
    Radial(c, {w / 2, h / 2}, w * 0.78f, h * 0.95f, D2D1::ColorF(0, 0.0f),
           D2D1::ColorF(0, 190 / 255.0f), D2D1::RectF(0, 0, w, h));
}

double View::Average(int from, int to) const {
    return std::accumulate(spectrum_.level + from, spectrum_.level + to, 0.0) / (to - from);
}

double View::Level(double ratio) const {
    return spectrum_.level[std::clamp(static_cast<int>(std::lround(
        ratio * (kBuckets - 1))), 0, kBuckets - 1)];
}

float View::Alpha(double a) {  // 0..255 as in the original
    return static_cast<float>(std::clamp(a, 0.0, 255.0) / 255.0);
}

D2D1_COLOR_F View::Blend(UINT32 from, UINT32 to, double amount) {
    const auto a = D2D1::ColorF(from), b = D2D1::ColorF(to);
    const float t = static_cast<float>(std::clamp(amount, 0.0, 1.0));
    return D2D1::ColorF(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t,
                        a.b + (b.b - a.b) * t);
}

D2D1_COLOR_F View::Ethereal(double ratio, double bass, double mid, double treble) {
    const double s = std::clamp(ratio + treble * 0.16 - bass * 0.08, 0.0, 1.0);
    if (s < 0.42) return Blend(0x96F5FF, 0xFFFCDC, s / 0.42);
    if (s < 0.74) return Blend(0xFFFCDC, 0xFFD368, (s - 0.42) / 0.32);
    return Blend(0xFFD368, 0xFF765C, (s - 0.74) / 0.26 + mid * 0.15);
}

void View::Radial(const Canvas& c, D2D1_POINT_2F center, float rx, float ry,
                   D2D1_COLOR_F inner, D2D1_COLOR_F outer, D2D1_RECT_F fill) {
    const D2D1_GRADIENT_STOP s[] = {{0.0f, inner}, {1.0f, outer}};
    Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> stops;
    Microsoft::WRL::ComPtr<ID2D1RadialGradientBrush> brush;
    if (FAILED(c.dc->CreateGradientStopCollection(s, 2, &stops)) ||
        FAILED(c.dc->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(
            center, {0, 0}, rx, ry), stops.Get(), &brush))) return;
    if (fill.right > fill.left) c.dc->FillRectangle(fill, brush.Get());
    else c.dc->FillEllipse(D2D1::Ellipse(center, rx, ry), brush.Get());
}

void View::AddWaves() {
    Frame f{{}, energy_, bass_, mid_, treble_};
    for (int layer = 0; layer < kLayers; ++layer) {
        const double lr = layer / double(kLayers - 1);
        const double centerY = 0.53 + std::sin(layer * 0.78 + phase_ * 0.58) * 0.055;
        const double amplitude = 0.12 + bass_ * 0.16 + lr * 0.035;
        const double frequency = 2.25 + lr * 1.85;
        const double drift = phase_ * (0.9 + lr * 0.75) + layer * 0.72;

        std::vector<D2D1_POINT_2F> points;
        for (int i = 0; i < kPoints; ++i) {
            const double r = i / double(kPoints - 1), level = Level(r);
            const double wave = std::sin(r * kPi * frequency + drift)
                + std::sin(r * kPi * frequency * 2.9 - drift * 1.35) * 0.28
                + std::sin(r * kPi * 23.0 + phase_ * 3.6 + layer) * level * 0.16;
            points.push_back({static_cast<float>(r), static_cast<float>(
                centerY + wave * amplitude * (0.44 + level * 0.9))});
        }
        f.layers.push_back(std::move(points));
    }
    history_.push_front(std::move(f));
    if (history_.size() > kHistory) history_.pop_back();
}

void View::DrawColumns(const Canvas& c, float w, float h) {
    const int count = std::max(80, kBuckets * 4);
    const float thick = std::max(1.0f, w / count * 0.34f);
    const float baseY = h * 0.76f;
    const double maxHeight = h * (0.48 + treble_ * 0.22);

    for (int i = 0; i < count; ++i) {
        const double r = i / double(count - 1), level = Level(r);
        const double skyline = std::clamp(0.32 + level * 0.82
            + std::sin(r * kPi * 8.0 + phase_ * 1.8) * 0.12
            + std::sin(r * kPi * 21.0 - phase_ * 2.2) * 0.08, 0.04, 1.0);
        const double cluster = std::exp(-std::pow((r - 0.68) / 0.36, 2.0));
        const float x = static_cast<float>(r) * w;
        const float y = baseY - static_cast<float>(
            maxHeight * skyline * (0.32 + cluster * 0.88));

        auto color = Blend(0x69E8FF, 0xFFBA7E, r * 1.25 - 0.18 + energy_ * 0.22);
        const float alpha = Alpha(std::clamp(34 + level * 130 + cluster * 42, 24.0, 205.0));
        color.a = alpha * 0.2f;  // halo
        c.Color(color);
        c.dc->DrawLine({x, baseY}, {x, y}, c.brush, thick * 3.2f, c.round);
        color.a = alpha;
        c.Color(color);
        c.dc->DrawLine({x, baseY}, {x, y}, c.brush, thick, c.round);
    }
}

void View::DrawWaves(const Canvas& c, float w, float h) {
    for (int n = static_cast<int>(history_.size()) - 1; n >= 0; --n) {  // oldest first
        const Frame& f = history_[n];
        const double fade = std::pow(1.0 - n / double(kHistory - 1), 1.85);
        if (fade <= 0) continue;
        for (int layer = 0; layer < kLayers; ++layer) {
            const double lr = layer / double(kLayers - 1);
            auto point = [&](int i) {
                return D2D1::Point2F(f.layers[layer][i].x * w, f.layers[layer][i].y * h);
            };
            Microsoft::WRL::ComPtr<ID2D1PathGeometry> path;
            Microsoft::WRL::ComPtr<ID2D1GeometrySink> sink;
            if (FAILED(c.factory->CreatePathGeometry(&path)) ||
                FAILED(path->Open(&sink))) continue;
            sink->BeginFigure(point(0), D2D1_FIGURE_BEGIN_HOLLOW);
            for (int i = 1; i < kPoints; ++i) sink->AddLine(point(i));
            sink->EndFigure(D2D1_FIGURE_END_OPEN);
            if (FAILED(sink->Close())) continue;

            auto color = Ethereal(lr, f.bass, f.mid, f.treble);
            color.a = Alpha(std::min((20 + f.energy * 92) * fade, 132.0)) * 0.35f;
            c.Color(color);
            c.dc->DrawGeometry(path.Get(), c.brush, static_cast<float>(
                (9.0 + f.energy * 14.0 + lr * 5.0) * fade), c.round);
            color.a = Alpha(std::min((56 + f.energy * 142) * fade, 230.0)) * 0.7f;
            c.Color(color);
            c.dc->DrawGeometry(path.Get(), c.brush, static_cast<float>(
                (0.85 + f.energy * 2.4 + lr * 1.2) * fade), c.round);
        }
    }
}

void View::DrawParticles(const Canvas& c, float w, float h) {
    const int count = std::clamp(static_cast<int>(24 + energy_ * 84), 24, 108);
    for (int i = 0; i < count; ++i) {
        const double seed = i * 12.9898, level = spectrum_.level[i % kBuckets];
        const double drift = phase_ * (0.42 + (i % 7) * 0.045);
        const double band = i % 3 == 0 ? 0.69 : i % 3 == 1 ? 0.78 : 0.88;
        const D2D1_POINT_2F p{
            w * static_cast<float>(Fraction(std::sin(seed + 9.3) * 43758.5453
                                            + std::sin(drift + i) * 0.045)),
            h * static_cast<float>(band + std::sin(seed * 0.37 + drift * 2.2) * 0.17
                                   - level * 0.34)};
        const float s = static_cast<float>(
            1.6 + level * 8.0 + (i % 5 == 0 ? bass_ * 7.0 : treble_ * 4.0));

        auto color = Ethereal(Fraction(i * 0.137 + phase_ * 0.03), bass_, energy_, treble_);
        color.a = 0.18f;  // soft glow
        c.Color(color);
        c.dc->FillEllipse(D2D1::Ellipse(p, s * 1.7f, s * 1.7f), c.brush);
        color.a = 0.67f;
        c.Color(color);
        c.dc->FillEllipse(D2D1::Ellipse(p, s / 2, s / 2), c.brush);
    }
}

}  // namespace viz::ethereal_spectrum
