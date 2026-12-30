#include "matrix_rain.h"

namespace viz::matrix_rain {

void View::Update(AudioStream& audio, double gain, double dt) {
    std::vector<double> recent;
    const int hz = audio.Latest(recent, equalizer::Spectrum::kSize);
    spectrum_.Update(recent, hz, gain, dt);
    if (cols_ == 0) return;  // grid size is known after the first draw

    for (int col = 0; col < cols_; ++col) {
        const double level = Level(col);
        // Louder bands start more drops, and those fall faster and longer.
        if (Random() < level * level * 5.0 * dt)
            drops_.push_back({col, 0.0, 2.0 + 10.0 * level + 2.0 * Random(),
                              static_cast<int>(3 + 7 * level)});
    }
    for (Drop& d : drops_) d.head += d.speed * dt;
    drops_.erase(std::remove_if(drops_.begin(), drops_.end(),
                     [this](const Drop& d) { return d.head - d.length > rows_; }),
                 drops_.end());

    for (size_t i = 0; i < glyphs_.size() / 60; ++i)  // shimmer
        glyphs_[static_cast<size_t>(Random() * glyphs_.size())] = Glyph();
}

void View::DrawSignal(const Canvas& c) {
    const int cols = static_cast<int>((c.area.right - c.area.left) / kCellW);
    const int rows = static_cast<int>((c.area.bottom - c.area.top) / kCellH);
    if (cols != cols_ || rows != rows_) {  // first frame or window resized
        cols_ = cols;
        rows_ = rows;
        drops_.clear();
        glyphs_.resize(static_cast<size_t>(cols) * rows);
        for (wchar_t& g : glyphs_) g = Glyph();
    }

    // Scaling the drawing by 3 triples the glyph size and keeps it sharp.
    c.dc->SetTransform(D2D1::Matrix3x2F::Scale(kScale, kScale));
    for (const Drop& d : drops_) {
        const int head = static_cast<int>(d.head);
        for (int i = 0; i < d.length; ++i) {
            const int row = head - i;
            if (row < 0 || row >= rows_) continue;
            const float fade = 1.0f - static_cast<float>(i) / d.length;
            c.Color(i == 0 ? D2D1::ColorF(0xD8FFE0)
                           : D2D1::ColorF(0.1f, 1.0f, 0.35f, fade * 0.85f));
            const wchar_t text[2] = {glyphs_[static_cast<size_t>(row) * cols_ + d.col], 0};
            const float x = c.area.left + d.col * kCellW;
            const float y = c.area.top + row * kCellH;
            c.Text(text, D2D1::RectF(x / kScale, y / kScale,
                                     (x + kCellW) / kScale, (y + kCellH) / kScale), c.text);
        }
    }
    c.dc->SetTransform(D2D1::Matrix3x2F::Identity());
}

double View::Level(int col) const {
    // The loudest of the bands that fall in this column's range.
    const int group = col * kGroups / cols_;
    const int first = group * equalizer::Spectrum::kBands / kGroups;
    const int end = (group + 1) * equalizer::Spectrum::kBands / kGroups;
    return *std::max_element(spectrum_.level + first, spectrum_.level + end);
}

wchar_t View::Glyph() {  // half-width katakana and digits
    const int n = static_cast<int>(Random() * 66);
    return static_cast<wchar_t>(n < 56 ? 0xFF66 + n : L'0' + (n - 56));
}

}  // namespace viz::matrix_rain
