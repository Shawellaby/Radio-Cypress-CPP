#include "vu_meter.h"

namespace viz::vu_meter {

View::View() {
    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
            reinterpret_cast<IUnknown**>(dwrite_.GetAddressOf())))) return;
    title_ = Font(19, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    label_ = Font(19, DWRITE_FONT_WEIGHT_BOLD);
    scale_ = Font(11, DWRITE_FONT_WEIGHT_NORMAL);
}

void View::Update(AudioStream& audio, double, double dt) {
    std::vector<double> l, r;
    audio.LatestStereo(l, r, 2048);
    const double frames = dt * 60.0;  // the C# constants are per frame
    Step(left_, Level(l), frames);
    Step(right_, Level(r), frames);
}

void View::DrawBackground(const Canvas& c) {
    const auto size = c.dc->GetSize();
    const D2D1_GRADIENT_STOP sky[] = {{0.0f, D2D1::ColorF(0x020406)},
        {0.45f, D2D1::ColorF(0x080E10)}, {1.0f, D2D1::ColorF(0x000000)}};
    Gradient(c, sky, 3, {0, 0}, {size.width, size.height},
             {D2D1::RectF(0, 0, size.width, size.height), 0, 0});
    c.Color(D2D1::ColorF(0xFFFFFF, 0.02f));  // scanlines
    for (float y = 0.5f; y < size.height; y += 4) c.Line(0, y, size.width, y);

    const Layout m = Fit(c.area);
    for (int ch = 0; ch < 2; ++ch) {
        const float y = m.y + ch * (m.height + m.gap);
        const D2D1_ROUNDED_RECT panel{
            D2D1::RectF(m.x, y, m.x + m.width, y + m.height), 10, 10};
        const D2D1_GRADIENT_STOP face[] = {{0.0f, D2D1::ColorF(0x121818)},
                                           {1.0f, D2D1::ColorF(0x050707)}};
        Gradient(c, face, 2, {0, y}, {0, y + m.height}, panel);
        c.Color(D2D1::ColorF(0x2D4B4B));
        c.dc->DrawRoundedRectangle(panel, c.brush, 1.0f);

        for (int i = 0; i < kSegments; ++i) {
            c.Color(D2D1::ColorF(Zone(i, 0x07300C, 0x372B03, 0x370402), 0.6f));
            c.dc->FillRoundedRectangle(Segment(m, y, i), c.brush);
        }
        for (int i = 0; i < 7; ++i) {
            const float x = m.barX + m.barWidth * static_cast<float>(kPos[i]);
            c.Color(D2D1::ColorF(0xBEFFEB, 0.55f));
            c.Line(x, y + m.height * 0.16f, x, y + m.height * 0.24f);
            Text(c, kMarks[i], scale_.Get(),
                 D2D1::RectF(x - 17, y + 2, x + 17, y + 18));
        }
    }
}

void View::DrawSignal(const Canvas& c) {  // everything here glows
    const Layout m = Fit(c.area);
    c.Color(D2D1::ColorF(0x7DFFE1, 0.7f));
    Text(c, L"STEREO VU METER", title_.Get(),
         D2D1::RectF(m.x, m.y - 30, m.x + m.width, m.y - 2));

    for (int ch = 0; ch < 2; ++ch) {
        const Channel& v = ch == 0 ? left_ : right_;
        const float y = m.y + ch * (m.height + m.gap);
        c.Color(D2D1::ColorF(0x5AFFDC, 0.3f));
        c.dc->DrawRoundedRectangle({D2D1::RectF(m.x, y, m.x + m.width, y + m.height),
                                    10, 10}, c.brush, 1.4f);
        c.Color(D2D1::ColorF(0x76FFDC, 0.85f));
        Text(c, ch == 0 ? L"LEFT" : L"RIGHT", label_.Get(),
             D2D1::RectF(m.x + 4, y, m.barX, y + m.height));

        const int lit = static_cast<int>(std::lround(v.needle * kSegments));
        for (int i = 0; i < lit; ++i) {
            c.Color(D2D1::ColorF(Zone(i, 0x32FF46, 0xFFDA26, 0xFF301C), 0.85f));
            c.dc->FillRoundedRectangle(Segment(m, y, i), c.brush);
        }

        const int peak = std::clamp(
            static_cast<int>(std::lround(v.peak * kSegments)), 0, kSegments - 1);
        const D2D1_RECT_F s = Segment(m, y, peak).rect;
        c.Color(D2D1::ColorF(0xFFFFFF, 0.88f));
        c.dc->FillRectangle(D2D1::RectF(s.left, s.top - 5,
            s.left + std::max(2.0f, (s.right - s.left) * 0.55f), s.bottom + 5), c.brush);
    }
}

double View::Level(const std::vector<double>& v) {
    double sum = 0;
    for (double s : v) sum += s * s;
    const double db = 10 * std::log10(sum / v.size() + 1e-12) + 12;
    if (db <= kDb[0]) return 0;
    for (int i = 1; i < 7; ++i)
        if (db <= kDb[i])
            return kPos[i - 1] + (kPos[i] - kPos[i - 1]) *
                   (db - kDb[i - 1]) / (kDb[i] - kDb[i - 1]);
    return 1;
}

void View::Step(Channel& c, double level, double frames) {
    c.peak = std::max(level, c.peak * std::pow(0.93, frames));
    c.needle += (level - c.needle) * (1 - std::pow(1 - 0.32, frames));
}

View::Layout View::Fit(const D2D1_RECT_F& a) {
    const float w = a.right - a.left, h = a.bottom - a.top;
    Layout m{};
    const float margin = std::max(18.0f, w * 0.025f);
    m.x = a.left + margin;
    m.width = w - margin * 2;
    m.height = std::max(42.0f, h * 0.25f);
    m.gap = std::max(16.0f, h * 0.08f);
    m.y = std::max(a.top + 30, (a.top + a.bottom) / 2 - (m.height * 2 + m.gap) / 2);
    const float labelWidth = std::clamp(m.width * 0.14f, 52.0f, 92.0f);
    m.barX = m.x + labelWidth;
    m.barWidth = m.width - labelWidth - 18;
    return m;
}

D2D1_ROUNDED_RECT View::Segment(const Layout& m, float y, int i) {
    const float width = std::max(2.0f, (m.barWidth - 3.0f * (kSegments - 1)) / kSegments);
    const float x = m.barX + i * (width + 3), top = y + m.height * 0.27f;
    return {D2D1::RectF(x, top, x + width, top + m.height * 0.46f), 2, 2};
}

UINT32 View::Zone(int i, UINT32 low, UINT32 mid, UINT32 high) {
    const double r = i / double(kSegments - 1);
    return r < 0.68 ? low : r < 0.86 ? mid : high;
}

void View::Gradient(const Canvas& c, const D2D1_GRADIENT_STOP* s, UINT32 n,
                     D2D1_POINT_2F from, D2D1_POINT_2F to, const D2D1_ROUNDED_RECT& r) {
    Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> stops;
    Microsoft::WRL::ComPtr<ID2D1LinearGradientBrush> brush;
    if (SUCCEEDED(c.dc->CreateGradientStopCollection(s, n, &stops)) &&
        SUCCEEDED(c.dc->CreateLinearGradientBrush(
            D2D1::LinearGradientBrushProperties(from, to), stops.Get(), &brush)))
        c.dc->FillRoundedRectangle(r, brush.Get());
}

Microsoft::WRL::ComPtr<IDWriteTextFormat> View::Font(float size, DWRITE_FONT_WEIGHT weight) {
    Microsoft::WRL::ComPtr<IDWriteTextFormat> f;
    if (SUCCEEDED(dwrite_->CreateTextFormat(L"Segoe UI", nullptr, weight,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, size, L"en-us", &f))) {
        f->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }
    return f;
}

void View::Text(const Canvas& c, const wchar_t* s, IDWriteTextFormat* f,
                 const D2D1_RECT_F& r) {
    if (f) c.Text(s, r, f);
}

}  // namespace viz::vu_meter
