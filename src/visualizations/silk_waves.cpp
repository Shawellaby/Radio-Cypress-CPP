#include "silk_waves.h"

#include <wrl/client.h>

#include <algorithm>
#include <cmath>

using Microsoft::WRL::ComPtr;

namespace viz::silk_waves {

void View::Update(AudioStream& audio, double gain, double dt) {
    std::vector<double> recent;
    const int hz = audio.Latest(recent, equalizer::Spectrum::kSize);
    spectrum_.Update(recent, hz, gain, dt);
    time_ += dt;

    // Record 30 times a second, so the waves travel at the same speed on any screen.
    for (pending_ += dt; pending_ >= 1.0 / 30; pending_ -= 1.0 / 30) {
        Levels now;
        for (int b = 0; b < equalizer::Spectrum::kBands; ++b)
            now[b] = static_cast<float>(spectrum_.level[b]);
        history_.pop_back();
        history_.push_front(now);
    }
}

float View::Height(float x, float z) const {
    const float t = static_cast<float>(time_);

    // Bass at both sides, treble in the middle. New sound starts at the back.
    const float band = std::clamp(1.0f - std::fabs(x), 0.0f, 1.0f) * 27;
    const float age = std::clamp(1.0f - z, 0.0f, 1.0f) * (kHistory - 2);
    const int b = static_cast<int>(band), a = static_cast<int>(age);
    const float fb = band - b, fa = age - a;
    auto level = [this, b, fb](int when) {
        const Levels& l = history_[when];
        return l[b] + (l[b + 1] - l[b]) * fb;
    };
    const float e = level(a) + (level(a + 1) - level(a)) * fa;

    const float folds = 0.65f + 0.35f * std::sin(11 * x + 5 * z + 1.3f * t) *
                                    std::sin(7 * x - 9 * z - 0.7f * t);
    const float swell = std::sin(4.2f * x + 9 * z + 0.9f * t) +
                        0.6f * std::sin(9.5f * x - 13 * z + 1.4f * t) +
                        0.4f * std::sin(17 * x + 21 * z - 1.1f * t);
    // Standing ridges give the far mountains their shape.
    const float ridge = 0.6f + 0.8f * std::fabs(std::sin(5.3f * x + 3 * z + 0.25f * t) *
                                               std::sin(2.1f * x - 0.17f * t + 1));
    return (0.15f + 0.85f * z) * e * e * 0.8f * folds * ridge + 0.03f * swell;
}

// Deep blue in the hollows, then teal, yellow and orange toward the crests.
D2D1_COLOR_F View::Shade(float t, float alpha) {
    static const float stops[][4] = {
        {0.00f, 0.06f, 0.20f, 0.42f}, {0.28f, 0.10f, 0.55f, 0.68f},
        {0.45f, 0.30f, 0.80f, 0.70f}, {0.62f, 1.00f, 0.82f, 0.25f},
        {0.80f, 1.00f, 0.48f, 0.08f}, {1.00f, 0.90f, 0.22f, 0.08f}};
    t = std::clamp(t, 0.0f, 1.0f);
    int i = 1;
    while (i < 5 && t > stops[i][0]) ++i;
    const float f = (t - stops[i - 1][0]) / (stops[i][0] - stops[i - 1][0]);
    auto mix = [&](int k) { return stops[i - 1][k] + (stops[i][k] - stops[i - 1][k]) * f; };
    return D2D1::ColorF(mix(1), mix(2), mix(3), alpha);
}

void View::DrawSignal(const Canvas& c) {
    const float width = c.area.right - c.area.left, tall = c.area.bottom - c.area.top;
    const float center = (c.area.left + c.area.right) / 2;
    const float unit = std::max(1.0f, width / 1500);

    c.dc->PushAxisAlignedClip(c.area, D2D1_ANTIALIAS_MODE_ALIASED);
    std::vector<D2D1_POINT_2F> points(kColumns);
    std::vector<float> shade(kColumns);
    std::vector<D2D1_TRIANGLE> triangles(2 * (kColumns - 1));

    for (int row = kRows - 1; row >= 0; --row) {  // from the back to the front
        const float z = static_cast<float>(row) / (kRows - 1);
        const float base = c.area.top + tall * (0.36f + 0.70f * std::pow(1 - z, 1.4f));
        const float half = width * (0.68f - 0.16f * z);
        const float rise = tall * (1.15f - 0.4f * z);
        for (int i = 0; i < kColumns; ++i) {
            const float x = 2.0f * i / (kColumns - 1) - 1;
            const float h = Height(x, z);
            points[i] = {center + half * x, base - rise * h};
            shade[i] = 0.18f + 2.7f * h + 0.22f * z * z;
        }

        // A thin dark veil under each row dims what lies behind it. It is a mesh
        // of triangles because filling a path this long every frame is too slow.
        const float depth = tall * 0.09f;
        for (int i = 0; i + 1 < kColumns; ++i) {
            const D2D1_POINT_2F a = points[i], b = points[i + 1];
            const D2D1_POINT_2F below = {a.x, a.y + depth}, next = {b.x, b.y + depth};
            triangles[2 * i] = {a, b, below};
            triangles[2 * i + 1] = {b, next, below};
        }
        ComPtr<ID2D1Mesh> veil;
        ComPtr<ID2D1TessellationSink> sink;
        if (SUCCEEDED(c.dc->CreateMesh(&veil)) && SUCCEEDED(veil->Open(&sink))) {
            sink->AddTriangles(triangles.data(), static_cast<UINT32>(triangles.size()));
            if (SUCCEEDED(sink->Close())) {
                c.Color(D2D1::ColorF(0.01f, 0.04f, 0.09f, 0.2f));
                c.dc->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);  // meshes require it
                c.dc->FillMesh(veil.Get(), c.brush);
                c.dc->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
            }
        }

        // Translucent sheets hanging from the crests give the silky glow.
        const float sheet = tall * 0.028f * (1 - 0.3f * z);
        for (int i = 0; i + 4 < kColumns; i += 4) {
            const float s = shade[i + 2];
            c.Color(Shade(s, 0.03f + 0.13f * std::clamp(s - 0.25f, 0.0f, 0.75f)));
            c.dc->DrawLine({points[i].x, points[i].y + sheet / 2},
                           {points[i + 4].x, points[i + 4].y + sheet / 2}, c.brush, sheet);
        }

        for (int i = 0; i + 2 < kColumns; i += 2) {
            const float s = shade[i + 1];
            c.Color(Shade(s, 0.2f + 0.6f * std::clamp(s, 0.0f, 1.0f)));
            c.dc->DrawLine(points[i], points[i + 2], c.brush, unit);
        }
    }
    c.dc->PopAxisAlignedClip();
}

}  // namespace viz::silk_waves
