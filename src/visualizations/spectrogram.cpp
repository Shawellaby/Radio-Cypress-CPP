#include "spectrogram.h"

namespace viz::spectrogram {

void View::Update(AudioStream& audio, double gain, double dt) {
    std::vector<double> recent;
    const int hz = audio.Latest(recent, equalizer::Spectrum::kSize);
    spectrum_.Update(recent, hz, gain, dt);
    wait_ += dt;
    if (wait_ < 1.0 / 30.0) return;
    wait_ = 0;
    Row row;
    std::copy(spectrum_.level, spectrum_.level + kBands, row.begin());
    rows_.push_front(row);
    if (rows_.size() > kRows) rows_.pop_back();
}

void View::DrawForeground(const Canvas& c) {
    const float w = (c.area.right - c.area.left) / kBands;
    const float h = (c.area.bottom - 18 - c.area.top) / kRows;
    c.dc->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);  // no seams
    for (size_t n = 0; n < rows_.size(); ++n)
        for (int b = 0; b < kBands; ++b) {
            const float x = c.area.left + w * b, y = c.area.top + h * n;
            c.Color(Heat(rows_[n][b]));
            c.dc->FillRectangle(D2D1::RectF(x, y, x + w, y + h), c.brush);
        }
    c.dc->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);

    c.Color(D2D1::ColorF(0x78FFA0));
    for (int b = 0; b < kBands; b += 3) {
        const double f = equalizer::Spectrum::Frequency(b);
        wchar_t text[16];
        swprintf(text, 16, L"%g%ls", f >= 1000 ? f / 1000 : f, f >= 1000 ? L"k" : L"");
        const float x = c.area.left + w * b;
        c.Text(text, D2D1::RectF(x - w, c.area.bottom - 14, x + w * 2, c.area.bottom),
               c.smallText);
    }
}

D2D1_COLOR_F View::Heat(double v) {  // black, blue, purple, red, yellow, white
    static const UINT32 stops[] = {0x000008, 0x10207A, 0x8B1E9B, 0xE8302A,
                                   0xFFD21E, 0xFFFFFF};
    const double p = std::clamp(v, 0.0, 0.999) * 5;
    const int i = static_cast<int>(p);
    const float t = static_cast<float>(p - i);
    const auto a = D2D1::ColorF(stops[i]), b = D2D1::ColorF(stops[i + 1]);
    return D2D1::ColorF(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t,
                        a.b + (b.b - a.b) * t);
}

}  // namespace viz::spectrogram
