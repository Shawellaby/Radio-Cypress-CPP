#include "needle_vu.h"

namespace viz::needle_vu {

void View::Update(AudioStream& audio, double, double dt) {
    std::vector<double> samples[2];
    audio.LatestStereo(samples[0], samples[1], 2048);
    for (int ch = 0; ch < 2; ++ch) {
        double sum = 0;
        for (double s : samples[ch]) sum += s * s;
        const double db = 10 * std::log10(sum / 2048 + 1e-12) + 12;
        needle_[ch] += (std::min(Position(db), 1.05) - needle_[ch]) *
                       (1 - std::exp(-dt / 0.065));
        hold_[ch] = db > 0 ? 0.3 : hold_[ch] - dt;
    }
}

void View::DrawBackground(const Canvas& c) {
    static const int marks[] = {-20, -10, -7, -5, -3, 0, 3};
    for (int ch = 0; ch < 2; ++ch) {
        const Dial d = Fit(c.area, ch);
        const D2D1_ROUNDED_RECT face{d.face, 14, 14};
        c.Color(D2D1::ColorF(0xF1E4BE));
        c.dc->FillRoundedRectangle(face, c.brush);
        c.Color(D2D1::ColorF(0x6B4A2B));
        c.dc->DrawRoundedRectangle(face, c.brush, 8);

        for (double p = 0; p < 1.0; p += 0.02) {  // arc, red above 0 VU
            c.Color(D2D1::ColorF(p >= Position(0) ? 0xC0221C : 0x222222));
            c.dc->DrawLine(Point(d, p, 1), Point(d, p + 0.02, 1), c.brush,
                           p >= Position(0) ? 6.0f : 2.0f);
        }
        for (int db : marks) {
            const double p = Position(db);
            c.Color(D2D1::ColorF(db > 0 ? 0xC0221C : 0x222222));
            c.dc->DrawLine(Point(d, p, 1), Point(d, p, 1.1f), c.brush, 2);
            wchar_t text[8];
            swprintf(text, 8, L"%d", db);
            Label(c, text, Point(d, p, 1.21f), d.radius / 150);
        }
        c.Color(D2D1::ColorF(0x222222));
        Label(c, ch == 0 ? L"VU  LEFT" : L"VU  RIGHT",
              {d.pivot.x, d.pivot.y - d.radius * 0.45f}, d.radius / 90);
    }
}

void View::DrawSignal(const Canvas& c) {  // peak lamps glow
    for (int ch = 0; ch < 2; ++ch) {
        const Dial d = Fit(c.area, ch);
        c.Color(D2D1::ColorF(hold_[ch] > 0 ? 0xFF2A1A : 0x5A1410));
        const float r = d.radius * 0.05f;
        c.dc->FillEllipse(D2D1::Ellipse(
            {d.face.right - r * 3, d.face.bottom - r * 3}, r, r), c.brush);
    }
}

void View::DrawForeground(const Canvas& c) {
    for (int ch = 0; ch < 2; ++ch) {
        const Dial d = Fit(c.area, ch);
        c.Color(D2D1::ColorF(0x111111));
        c.dc->DrawLine(d.pivot, Point(d, needle_[ch], 1.08f), c.brush, 3, c.round);
        const float r = d.radius * 0.08f;
        c.dc->FillEllipse(D2D1::Ellipse(d.pivot, r, r), c.brush);
    }
}

View::Dial View::Fit(const D2D1_RECT_F& a, int ch) {
    const float slot = (a.right - a.left) / 2;
    const float h = std::min((slot - 24) * 0.62f, a.bottom - a.top - 16);
    const float w = h / 0.62f;
    const float x = a.left + slot * (ch + 0.5f), y = (a.top + a.bottom - h) / 2;
    return {D2D1::RectF(x - w / 2, y, x + w / 2, y + h), {x, y + h * 0.9f}, h * 0.66f};
}

D2D1_POINT_2F View::Point(const Dial& d, double position, float scale) {
    const double angle = (position - 0.5) * 1.745;  // 100 degrees of travel
    return {d.pivot.x + static_cast<float>(std::sin(angle)) * d.radius * scale,
            d.pivot.y - static_cast<float>(std::cos(angle)) * d.radius * scale};
}

void View::Label(const Canvas& c, const wchar_t* s, D2D1_POINT_2F at, float scale) {
    c.dc->SetTransform(D2D1::Matrix3x2F::Scale(scale, scale, at));
    c.Text(s, D2D1::RectF(at.x - 40, at.y - 7, at.x + 40, at.y + 7), c.smallText);
    c.dc->SetTransform(D2D1::Matrix3x2F::Identity());
}

}  // namespace viz::needle_vu
