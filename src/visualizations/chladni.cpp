#include "chladni.h"

namespace viz::chladni {

namespace {

constexpr float kPi = 3.14159265f;

// Figures from simple to intricate: the (n, m) of the plate's vibration.
constexpr int kModes[][2] = {
    {1, 2}, {1, 3}, {2, 3}, {1, 4}, {3, 4}, {1, 5}, {2, 5}, {3, 5}, {1, 6}, {4, 5},
    {3, 6}, {2, 7}, {5, 6}, {3, 8}, {4, 7}, {5, 8}, {6, 7}, {7, 8}, {5, 10}, {7, 10}};
constexpr int kModeCount = static_cast<int>(sizeof(kModes) / sizeof(kModes[0]));

}  // namespace

View::View() : grains_(kGrains) {
    for (Grain& g : grains_) g = {Random(), Random(), 0, 0};
}

void View::OnKey(WPARAM key) {
    if (key == 'C') color_ = !color_;
}

void View::Update(AudioStream& audio, double gain, double dt) {
    std::vector<double> recent;
    const int hz = audio.Latest(recent, equalizer::Spectrum::kSize);
    spectrum_.Update(recent, hz, gain, dt);

    // Loudness and bass come from the newest samples, so they react quickly.
    const std::vector<double> tail(recent.end() - 4096, recent.end());
    const std::vector<double> low = bands::LowPass(tail, 150, hz);
    double power = 0, bass = 0;
    for (size_t i = tail.size() - 2048; i < tail.size(); ++i) {
        power += tail[i] * tail[i] / 2048;
        bass += low[i] * low[i] / 2048;
    }
    const double db = 10 * std::log10(power + 1e-12) + 20 * std::log10(gain);
    const float loud = static_cast<float>(std::clamp(1.0 + db / 40.0, 0.0, 1.0));

    // A beat is a jump of the bass above its usual energy.
    sinceBeat_ += dt;
    const bool beat = sinceBeat_ > 0.25 && bass > 1.6 * bass_ && bass > 1e-4;
    bass_ += (bass - bass_) * std::min(1.0, dt / 0.5);
    if (beat) sinceBeat_ = 0;

    // Change figure on a beat, or once a new pitch holds, but let the sand settle.
    const int target = PitchMode(dt);
    held_ = target == candidate_ ? held_ + dt : 0;
    candidate_ = target;
    sinceChange_ += dt;
    float kick = beat ? 0.15f * loud : 0.0f;
    if (target != mode_ && sinceChange_ > 2.5 && (beat || held_ > 0.7)) {
        mode_ = target;
        sinceChange_ = 0;
        if (beat) kick = 0.9f * loud;  // throw the sand into a cloud
    }

    // The color bands split at 250 Hz, 1 kHz and 4 kHz.
    const int edges[kGroups + 1] = {0, 12, 18, 24, equalizer::Spectrum::kBands};
    for (int i = 0; i < kGroups; ++i) {
        double highest = 0;
        for (int b = edges[i]; b < edges[i + 1]; ++b)
            highest = std::max(highest, spectrum_.level[b]);
        energy_[i] = static_cast<float>(highest);
    }

    Shake(loud, kick, static_cast<float>(dt));
}

// The figure for the band that stands out most from its usual level.
int View::PitchMode(double dt) {
    constexpr int kLow = 3, kHigh = 27;  // 40 Hz to 10 kHz
    int best = -1;
    double score = 0;
    for (int b = kLow; b <= kHigh; ++b) {
        const double level = spectrum_.level[b];
        const double s = level - 0.7 * average_[b];
        if (level > 0.1 && (best < 0 || s > score)) { best = b; score = s; }
        average_[b] += (level - average_[b]) * std::min(1.0, dt / 4.0);
    }
    return best < 0 ? mode_ : (best - kLow) * (kModeCount - 1) / (kHigh - kLow);
}

void View::Shake(float loud, float kick, float dt) {
    const float n = kModes[mode_][0] * kPi, m = kModes[mode_][1] * kPi;
    const float soften = 0.05f * (n * n + m * m);
    const float pull = 1.0f - std::exp(-2.5f * dt), drag = std::exp(-6.0f * dt);
    const float jitter = std::sqrt(dt) * loud;

    for (Grain& g : grains_) {
        const float cnx = std::cos(n * g.x), cmx = std::cos(m * g.x);
        const float cny = std::cos(n * g.y), cmy = std::cos(m * g.y);
        const float u = cnx * cmy - cmx * cny;  // how much the plate moves here
        const float ux = -n * std::sin(n * g.x) * cmy + m * std::sin(m * g.x) * cny;
        const float uy = -m * std::sin(m * g.y) * cnx + n * std::sin(n * g.y) * cmx;

        // Drift toward the nearest still line, and hop harder where the plate moves more.
        const float step = pull * u / (ux * ux + uy * uy + soften);
        const float hop = jitter * (0.008f + 0.12f * std::fabs(u));
        if (kick > 0) {
            const float angle = 2 * kPi * Random(), speed = kick * Random();
            g.vx += speed * std::cos(angle);
            g.vy += speed * std::sin(angle);
        }
        g.x += -std::clamp(step * ux, -0.02f, 0.02f) + hop * (Random() - 0.5f) + g.vx * dt;
        g.y += -std::clamp(step * uy, -0.02f, 0.02f) + hop * (Random() - 0.5f) + g.vy * dt;
        g.vx *= drag;
        g.vy *= drag;

        // Bounce off the rim.
        if (g.x < 0 || g.x > 1) { g.x = std::clamp(g.x < 0 ? -g.x : 2 - g.x, 0.0f, 1.0f); g.vx = -g.vx; }
        if (g.y < 0 || g.y > 1) { g.y = std::clamp(g.y < 0 ? -g.y : 2 - g.y, 0.0f, 1.0f); g.vy = -g.vy; }
    }
}

D2D1_RECT_F View::Plate(const D2D1_RECT_F& area) {
    const float side = std::min(area.right - area.left, area.bottom - area.top) - 12;
    const float left = (area.left + area.right - side) / 2;
    const float top = (area.top + area.bottom - side) / 2;
    return D2D1::RectF(left, top, left + side, top + side);
}

void View::DrawSignal(const Canvas& c) {
    const D2D1_RECT_F plate = Plate(c.area);
    const float side = plate.right - plate.left;
    const float half = std::max(1.5f, side / 600) / 2;
    c.dc->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);  // much faster
    for (int group = 0; group < kGroups; ++group) {
        c.Color(color_ ? D2D1::ColorF(bands::kColors[group], 0.25f + 0.75f * energy_[group])
                       : D2D1::ColorF(0xFFD28A, 0.8f));
        for (int i = group; i < kGrains; i += kGroups) {
            const float x = plate.left + side * grains_[i].x;
            const float y = plate.top + side * grains_[i].y;
            c.dc->FillRectangle(D2D1::RectF(x - half, y - half, x + half, y + half), c.brush);
        }
    }
    c.dc->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
}

void View::DrawBackground(const Canvas& c) {
    const D2D1_RECT_F plate = Plate(c.area);
    c.Color(D2D1::ColorF(0x07100E));
    c.dc->FillRectangle(plate, c.brush);
    c.Color(D2D1::ColorF(0x1E4630));
    c.dc->DrawRectangle(plate, c.brush, 2.0f);
}

void View::DrawForeground(const Canvas& c) {
    if (color_) bands::DrawKey(c, c.area.left + 8, c.area.bottom - 120, 0, 28);
}

}  // namespace viz::chladni
