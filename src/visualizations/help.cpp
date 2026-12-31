#include "help.h"

namespace viz::help {

void View::DrawForeground(const Canvas& c) {
    static const Entry views[] = {
        {L"VISUALIZATIONS", nullptr},
        {L"O", L"Oscilloscope"}, {L"E", L"Equalizer (31 bands)"},
        {L"L", L"Lissajous scope"}, {L"M", L"Matrix rain"},
        {L"T", L"Ethereal Spectrum"}, {L"V", L"VU meter"},
        {L"P", L"Psychedelic Spectrum"}, {L"S", L"Synthwave Terrain"}, {L"W", L"Spectrogram waterfall"},
        {L"F", L"Particle fireworks"}, {L"A", L"Analog VU meters"},
        {L"K", L"Chladni sand"}, {L"N", L"Silk waves"}};
    static const Entry controls[] = {
        {L"STATIONS", nullptr},
        {L"1", L"80's Music"}, {L"2", L"Cypress Radio"}, {L"3", L"70's Music"},
        {L"4", L"The Music - Dance, House and Techno. Live DJs"},
        {L"5", L"Ethereal Radio"}, {L"6", L"Move Da House"}, {L"7", L"Pure Country"},
        {L"CONTROLS", nullptr},
        {L"C", L"Band colors (O, L, S, K)"}, {L"Up/Down", L"Gain"},
        {L"Space", L"Pause visuals"}, {L"H", L"Show / hide help"},
        {L"F11", L"Full screen / windowed"}, {L"Esc", L"Quit"}};

    // Shrink to fit small windows.
    const float scale = std::min({1.0f, (c.area.right - c.area.left) / kWidth,
                                  (c.area.bottom - c.area.top) / kHeight});
    const float x = (c.area.left + c.area.right - kWidth * scale) / 2;
    const float y = (c.area.top + c.area.bottom - kHeight * scale) / 2;
    c.dc->SetTransform(D2D1::Matrix3x2F::Scale(scale, scale) *
                       D2D1::Matrix3x2F::Translation(x, y));
    Column(c, views, static_cast<int>(std::size(views)), 20);
    Column(c, controls, static_cast<int>(std::size(controls)), 370);
    c.dc->SetTransform(D2D1::Matrix3x2F::Identity());
}

void View::Column(const Canvas& c, const Entry* e, int count, float x) {
    for (int i = 0; i < count; ++i) {
        const float y = 10.0f + 28.0f * i;
        const bool heading = e[i].text == nullptr;
        c.Color(D2D1::ColorF(heading ? 0xFFD030 : 0x78FFA0));
        c.Text(e[i].key, D2D1::RectF(x, y, x + 200, y + 26), c.text);
        if (heading) continue;
        c.Color(D2D1::ColorF(0xE0E8E4));
        c.Text(e[i].text, D2D1::RectF(x + 90, y, x + 540, y + 26), c.text);
    }
}

}  // namespace viz::help
