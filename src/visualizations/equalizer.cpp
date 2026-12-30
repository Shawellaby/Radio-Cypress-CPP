#include "equalizer.h"

namespace viz::equalizer {

void View::Update(AudioStream& audio, double gain, double dt) {
    std::vector<double> recent;
    const int hz = audio.Latest(recent, Spectrum::kSize);
    spectrum_.Update(recent, hz, gain, dt);

    // A marker stays at the peak, then drops and bounces on top of the bar.
    constexpr double kHold = 2.0, kGravity = 2.0, kBounce = 0.5;
    for (int b = 0; b < Spectrum::kBands; ++b) {
        const double level = spectrum_.level[b];
        if (level > peak_[b]) {
            peak_[b] = level;
            speed_[b] = 0;
            hold_[b] = kHold;
        } else if (hold_[b] > 0) {
            hold_[b] -= dt;
        } else {
            speed_[b] -= kGravity * dt;
            peak_[b] += speed_[b] * dt;
            if (peak_[b] <= level) {
                peak_[b] = level;
                speed_[b] *= -kBounce;
                if (speed_[b] < 0.15) speed_[b] = 0;  // too slow to bounce again
            }
        }
    }
}

// Drawn in the foreground, not as the signal, to keep the LEDs crisp (no glow).
void View::DrawForeground(const Canvas& c) {
    c.Color(D2D1::ColorF(0x101010));
    c.dc->FillRectangle(c.area, c.brush);

    // Labels grow with the window, so they stay readable full screen.
    const float width = c.area.right - c.area.left;
    const float scale = std::max(1.0f, width / 1500.0f);
    const float w = width / Spectrum::kBands;
    const float bottom = c.area.bottom - 18 * scale;
    const float pitch = (bottom - c.area.top) / kSegments;

    for (int b = 0; b < Spectrum::kBands; ++b) {
        const float left = std::round(c.area.left + w * b + w * 0.05f);
        const float right = std::round(c.area.left + w * (b + 1) - w * 0.05f);
        const long lit = std::lround(spectrum_.level[b] * kSegments);
        const long marker = std::lround(peak_[b] * kSegments) - 1;
        for (int s = 0; s < kSegments; ++s) {  // from the bottom up
            const float y = bottom - pitch * s;
            c.Color(SegmentColor(s, s < lit || s == marker));
            c.dc->FillRectangle(D2D1::RectF(left, std::round(y - pitch * 0.7f),
                                            right, std::round(y)), c.brush);
        }
    }

    c.Color(D2D1::ColorF(0x1E8062));
    for (int b = 0; b < Spectrum::kBands; ++b) {
        const double f = Spectrum::Frequency(b);
        wchar_t text[16];
        swprintf(text, 16, L"%g%ls", f >= 1000 ? f / 1000 : f, f >= 1000 ? L"k" : L"");
        const float x = c.area.left + w * (b + 0.5f);
        c.dc->SetTransform(D2D1::Matrix3x2F::Scale(scale, scale) *
                           D2D1::Matrix3x2F::Translation(x, bottom));
        c.Text(text, D2D1::RectF(-w, 3, w, 17), c.smallText);
    }
    c.dc->SetTransform(D2D1::Matrix3x2F::Identity());
}

D2D1_COLOR_F View::SegmentColor(int segment, bool lit) {
    if (segment < 8) return D2D1::ColorF(lit ? 0x3CC424 : 0x102A08);    // green
    if (segment < 40) return D2D1::ColorF(lit ? 0xECC400 : 0x332B02);   // yellow
    if (segment < 52) return D2D1::ColorF(lit ? 0xE48200 : 0x321D02);   // orange
    return D2D1::ColorF(lit ? 0xD40000 : 0x300202);                     // red
}

}  // namespace viz::equalizer
