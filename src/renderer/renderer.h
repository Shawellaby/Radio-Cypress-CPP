// Direct3D, Direct2D and swap chain handling.
#pragma once
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <d2d1_1.h>
#include <d2d1effects.h>
#include <dwrite.h>
#include <wrl/client.h>

#include "visualization.h"

// ---------------- Direct2D rendering ----------------
class Renderer {
public:
    bool Create(HWND hwnd);

    bool Resize();

    // Returns false if the device was lost and must be recreated.
    bool Draw(viz::Visualization& view, const wchar_t* status);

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
    Microsoft::WRL::ComPtr<IDWriteTextFormat> text_, small_, title_;
};
