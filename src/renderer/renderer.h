// Direct3D, Direct2D and swap chain handling.
#pragma once
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <d2d1_1.h>
#include <d2d1effects.h>
#include <dwrite.h>
#include <wrl/client.h>

#include <chrono>

#include "segment_display.h"
#include "visualization.h"

// ---------------- Direct2D rendering ----------------
class Renderer {
public:
    bool Create(HWND hwnd);

    bool Resize();

    // Returns false if the device was lost and must be recreated.
    bool Draw(viz::Visualization& view, const wchar_t* station, const wchar_t* details,
              double gain);

private:
    bool CreateTargets();

    HWND hwnd_ = nullptr;
    Microsoft::WRL::ComPtr<IDXGISwapChain1> swap_;
    Microsoft::WRL::ComPtr<ID2D1Factory1> d2d_;
    Microsoft::WRL::ComPtr<ID2D1DeviceContext> dc_;
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> back_, trace_;
    Microsoft::WRL::ComPtr<ID2D1Effect> blur_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brush_;
    Microsoft::WRL::ComPtr<ID2D1StrokeStyle> round_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> text_, small_, gain_;
    SegmentDisplay details_{35, {0.25f, 0.55f, 1.0f, 1.0f}};
    SegmentDisplay station_{110, {0.2f, 1.0f, 0.45f, 1.0f}};
    SegmentDisplay viewName_{35, {1.0f, 0.22f, 0.16f, 1.0f}};
    // Clock for the scrolling text; it keeps running while paused.
    std::chrono::steady_clock::time_point start_ = std::chrono::steady_clock::now();
};
