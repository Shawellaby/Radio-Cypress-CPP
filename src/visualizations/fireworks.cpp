#include "fireworks.h"

namespace viz::fireworks {

void View::Update(AudioStream& audio, double gain, double dt) {
    std::vector<double> recent;
    const int hz = audio.Latest(recent, equalizer::Spectrum::kSize);
    spectrum_.Update(recent, hz, gain, dt);

    double bass = 0;
    for (int b = 2; b < 8; ++b) bass += spectrum_.level[b] / 6;
    since_ += dt;
    const bool beat = bass > average_ + 0.04 && since_ > 0.18;
    if (beat || (since_ > 0.8 && bass > 0.05)) Burst(beat ? bass : bass * 0.5);
    average_ += (bass - average_) * std::min(1.0, dt * 4);

    const float t = static_cast<float>(dt);
    for (Particle& p : particles_) {
        p.vx *= 1 - 0.9f * t;
        p.vy = p.vy * (1 - 0.9f * t) + 0.25f * t;  // drag and gravity
        p.x += p.vx * t;
        p.y += p.vy * t;
        p.life -= t;
    }
    particles_.erase(std::remove_if(particles_.begin(), particles_.end(),
        [](const Particle& p) { return p.life <= 0; }), particles_.end());
}

void View::DrawSignal(const Canvas& c) {
    const float w = c.area.right - c.area.left, h = c.area.bottom - c.area.top;
    c.dc->PushAxisAlignedClip(c.area, D2D1_ANTIALIAS_MODE_ALIASED);
    for (const Particle& p : particles_) {
        const D2D1_POINT_2F head{c.area.left + p.x * w, c.area.top + p.y * h};
        const D2D1_POINT_2F tail{head.x - p.vx * w * 0.05f, head.y - p.vy * h * 0.05f};
        D2D1_COLOR_F color = p.color;
        color.a = std::min(1.0f, p.life);
        c.Color(color);
        c.dc->DrawLine(tail, head, c.brush, 2.5f);
    }
    c.dc->PopAxisAlignedClip();
}

float View::Random(float lo, float hi) {
    return std::uniform_real_distribution<float>(lo, hi)(rng_);
}

void View::Burst(double power) {
    since_ = 0;
    if (particles_.size() > 1500) return;
    const int loudest = static_cast<int>(std::max_element(spectrum_.level,
        spectrum_.level + equalizer::Spectrum::kBands) - spectrum_.level);
    const float hue = loudest * 0.19f + Random(-0.4f, 0.4f);
    const D2D1_COLOR_F color = D2D1::ColorF(0.6f + 0.4f * std::cos(hue),
        0.6f + 0.4f * std::cos(hue - 2.1f), 0.6f + 0.4f * std::cos(hue - 4.2f));
    const float x = Random(0.15f, 0.85f), y = Random(0.15f, 0.6f);
    const int count = static_cast<int>(60 + 200 * power);
    for (int i = 0; i < count; ++i) {
        const float angle = Random(0, 6.2832f);
        const float speed = Random(0.05f, 0.2f + 0.4f * static_cast<float>(power));
        particles_.push_back({x, y, std::cos(angle) * speed * 0.7f,
                              std::sin(angle) * speed, Random(0.7f, 1.8f), color});
    }
}

}  // namespace viz::fireworks
