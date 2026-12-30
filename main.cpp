// Oscilloscope demo: native C++17, Win32, Direct2D 1.1 and DirectWrite.
// 1/2/3 = station, E = equalizer, O = oscilloscope, L = Lissajous, M = Matrix rain, T = Ethereal Spectrum, V = VU meter, C = color bands, UP/DOWN = trace gain, P = Psychedelic Spectrum, S = Synthwave Terrain, H = help, SPACE = pause, ESC = quit.
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <d2d1_1.h>
#include <d2d1effects.h>
#include <dwrite.h>
#include <wrl/client.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cwchar>
#include <deque>
#include <memory>
#include <random>
#include <vector>

#include "audio.h"
#include "renderer.h"
#include "equalizer.h"
#include "lissajous.h"
#include "matrix_rain.h"
#include "ethereal_spectrum.h"
#include "vu_meter.h"
#include "psychedelic_spectrum.h"
#include "synthwave.h"
#include "help.h"
#include "oscilloscope.h"

using Microsoft::WRL::ComPtr;

namespace {

// ---------------- Application and window ----------------
struct App {
    HWND hwnd = nullptr;
    AudioStream audio;
    viz::oscilloscope::View oscilloscope;
    viz::equalizer::View equalizer;
    viz::lissajous::View lissajous;
    viz::matrix_rain::View matrixRain;
    viz::ethereal_spectrum::View etherealSpectrum;
    viz::vu_meter::View vuMeter;
    viz::psychedelic_spectrum::View psychedelicSpectrum;
    viz::synthwave::View synthwave;
    viz::help::View help;
    viz::Visualization* beforeHelp = nullptr;
    viz::Visualization* view = &oscilloscope;  // the one on screen
    double gain = 0.5;
    std::unique_ptr<Renderer> renderer;
    bool paused = false, resized = false;
    std::chrono::steady_clock::time_point last = std::chrono::steady_clock::now();

    void Frame() {
        const auto now = std::chrono::steady_clock::now();
        const double dt = std::min(std::chrono::duration<double>(now - last).count(), 0.1);
        last = now;
        if (IsIconic(hwnd)) return;
        if (!paused) view->Update(audio, gain, dt);

        if (renderer && resized && !renderer->Resize()) renderer.reset();
        resized = false;
        if (!renderer) {
            renderer = std::make_unique<Renderer>();
            if (!renderer->Create(hwnd)) {
                renderer.reset();
                Sleep(100);  // retry on a later frame
                return;
            }
        }
        wchar_t status[200];
        swprintf(status, 200, L"%ls   gain x%.2f", audio.Status().c_str(), gain);
        if (!renderer->Draw(*view, status)) renderer.reset();
    }
};

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto* app = reinterpret_cast<App*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                          reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }
    switch (msg) {
        case WM_SIZE:
            if (app && wp != SIZE_MINIMIZED) app->resized = true;
            return 0;
        case WM_KEYDOWN:
            if (wp == '1' || wp == VK_NUMPAD1) app->audio.SelectStation(0);
            else if (wp == '2' || wp == VK_NUMPAD2) app->audio.SelectStation(1);
            else if (wp == '3' || wp == VK_NUMPAD3) app->audio.SelectStation(2);
            else if (wp == 'O') app->view = &app->oscilloscope;
            else if (wp == 'E') app->view = &app->equalizer;
            else if (wp == 'L') app->view = &app->lissajous;
            else if (wp == 'M') app->view = &app->matrixRain;
            else if (wp == 'T') app->view = &app->etherealSpectrum;
            else if (wp == 'V') app->view = &app->vuMeter;
            else if (wp == VK_UP) app->gain = std::min(app->gain * 1.25, 8.0);
            else if (wp == VK_DOWN) app->gain = std::max(app->gain / 1.25, 0.25);
            else if (wp == 'P') app->view = &app->psychedelicSpectrum;
            else if (wp == 'S') app->view = &app->synthwave;
            else if (wp == 'H') {
                if (app->view == &app->help) app->view = app->beforeHelp;
                else { app->beforeHelp = app->view; app->view = &app->help; }
            }
            else if (wp == VK_SPACE) app->paused = !app->paused;
            else if (wp == VK_ESCAPE) DestroyWindow(hwnd);
            else app->view->OnKey(wp);
            return 0;
        // Keep animating while Windows runs its modal move/resize loop.
        case WM_ENTERSIZEMOVE: SetTimer(hwnd, 1, 16, nullptr); return 0;
        case WM_EXITSIZEMOVE:  KillTimer(hwnd, 1); return 0;
        case WM_TIMER:         app->Frame(); return 0;
        case WM_ERASEBKGND:    return 1;
        case WM_PAINT:
            ValidateRect(hwnd, nullptr);
            if (app && app->hwnd) app->Frame();
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    SetProcessDPIAware();

    WNDCLASSEXW wc{sizeof(wc)};
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"OscilloscopeD2D";
    if (!RegisterClassExW(&wc)) return 1;

    App app;
    app.hwnd = CreateWindowExW(
        0, wc.lpszClassName, L"Regitz Radio",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1000, 700,
        nullptr, nullptr, instance, &app);
    if (!app.hwnd) return 1;
    ShowWindow(app.hwnd, show);

    MSG msg{};
    while (msg.message != WM_QUIT) {
        if (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        } else if (IsIconic(app.hwnd)) {
            WaitMessage();
        } else {
            app.Frame();
        }
    }
    return static_cast<int>(msg.wParam);
}
