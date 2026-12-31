#include "renderer.h"

#include <algorithm>
#include <cwchar>

// CLSID of the Gaussian blur effect (MinGW libraries do not export it).
static const GUID kGaussianBlur = {0x1feb6d69, 0x2fe6, 0x4ac9,
    {0x8c, 0x58, 0x1d, 0x7f, 0x93, 0xe7, 0xa6, 0xa5}};

using Microsoft::WRL::ComPtr;

bool Renderer::Create(HWND hwnd) {
    hwnd_ = hwnd;
    const UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
    ComPtr<ID3D11Device> d3d;
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
                                   nullptr, 0, D3D11_SDK_VERSION, &d3d, nullptr, nullptr);
    if (FAILED(hr))  // software fallback
        hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags,
                               nullptr, 0, D3D11_SDK_VERSION, &d3d, nullptr, nullptr);
    if (FAILED(hr)) return false;

    ComPtr<IDXGIDevice> dxgi;
    ComPtr<IDXGIAdapter> adapter;
    ComPtr<IDXGIFactory2> factory;
    if (FAILED(d3d.As(&dxgi)) || FAILED(dxgi->GetAdapter(&adapter)) ||
        FAILED(adapter->GetParent(IID_PPV_ARGS(&factory)))) return false;

    DXGI_SWAP_CHAIN_DESC1 sd{};
    sd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    sd.SampleDesc.Count = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.BufferCount = 2;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    if (FAILED(factory->CreateSwapChainForHwnd(d3d.Get(), hwnd, &sd, nullptr,
                                               nullptr, &swap_))) return false;

    ComPtr<ID2D1Factory1> d2d;
    ComPtr<ID2D1Device> device;
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, d2d.GetAddressOf())) ||
        FAILED(d2d->CreateDevice(dxgi.Get(), &device)) ||
        FAILED(device->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &dc_)))
        return false;

    auto props = D2D1::StrokeStyleProperties();
    props.lineJoin = D2D1_LINE_JOIN_ROUND;
    ComPtr<IDWriteFactory> dw;
    if (FAILED(d2d->CreateStrokeStyle(props, nullptr, 0, &round_)) ||
        FAILED(dc_->CreateSolidColorBrush(D2D1::ColorF(0), &brush_)) ||
        FAILED(dc_->CreateEffect(kGaussianBlur, &blur_)) ||
        FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                   reinterpret_cast<IUnknown**>(dw.GetAddressOf()))) ||
        FAILED(dw->CreateTextFormat(L"Consolas", nullptr, DWRITE_FONT_WEIGHT_NORMAL,
                   DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 18.0f,
                   L"en-us", &text_))) return false;
    if (FAILED(dw->CreateTextFormat(L"Consolas", nullptr, DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 11.0f,
            L"en-us", &small_))) return false;
    small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    if (FAILED(dw->CreateTextFormat(L"Consolas", nullptr, DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 27.5f,
            L"en-us", &gain_))) return false;
    gain_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    d2d_ = d2d;
    blur_->SetValue(D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, 5.0f);
    return CreateTargets();
}

bool Renderer::Resize() {
    dc_->SetTarget(nullptr);
    blur_->SetInput(0, nullptr);
    back_.Reset();
    trace_.Reset();
    return SUCCEEDED(swap_->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, 0)) &&
           CreateTargets();
}

bool Renderer::Draw(viz::Visualization& view, const wchar_t* station,
                    const wchar_t* details, double gain) {
    const D2D1_SIZE_F size = back_->GetSize();
    // The header is laid out 2072 units wide and 75 high, and scales with the window.
    const float scale = size.width / 2072.0f;
    const viz::Canvas canvas{dc_.Get(), d2d_.Get(), brush_.Get(), round_.Get(),
                             text_.Get(), small_.Get(),
                             // The bottom margin keeps views clear of the gain label.
                             {20, 75 * scale + 8, size.width - 20, size.height - 44}};
    const bool room = canvas.area.right - canvas.area.left > 50 &&
                      canvas.area.bottom - canvas.area.top > 50;
    dc_->BeginDraw();

    dc_->SetTarget(trace_.Get());
    dc_->Clear(D2D1::ColorF(0, 0.0f));
    if (room) view.DrawSignal(canvas);

    dc_->SetTarget(back_.Get());
    dc_->Clear(D2D1::ColorF(0x020805));
    if (room) {
        view.DrawBackground(canvas);
        blur_->SetInput(0, trace_.Get());
        dc_->DrawImage(blur_.Get(), D2D1_INTERPOLATION_MODE_LINEAR,
                       D2D1_COMPOSITE_MODE_PLUS);
        dc_->DrawImage(trace_.Get());
        view.DrawForeground(canvas);
    }
    dc_->SetTransform(D2D1::Matrix3x2F::Scale(scale, scale));
    const double seconds =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start_).count();
    details_.Draw(dc_.Get(), brush_.Get(), {18, 14, 440, 64}, details, seconds);
    station_.Draw(dc_.Get(), brush_.Get(), {454, 14, 1618, 64}, station, seconds);
    viewName_.Draw(dc_.Get(), brush_.Get(), {1632, 14, 2054, 64}, view.Name(), seconds);
    dc_->SetTransform(D2D1::Matrix3x2F::Identity());

    wchar_t gainText[32];
    swprintf(gainText, 32, L"gain x%.2f", gain);
    canvas.Color(D2D1::ColorF(0x78FFA0, 0.45f));
    canvas.Text(gainText, D2D1::RectF(size.width - 208, size.height - 40,
                                      size.width - 8, size.height - 2), gain_.Get());

    const HRESULT hr = dc_->EndDraw();
    const HRESULT present = swap_->Present(1, 0);  // vsync
    return SUCCEEDED(hr) && present != DXGI_ERROR_DEVICE_REMOVED &&
           present != DXGI_ERROR_DEVICE_RESET;
}

bool Renderer::CreateTargets() {
    ComPtr<IDXGISurface> surface;
    if (FAILED(swap_->GetBuffer(0, IID_PPV_ARGS(&surface)))) return false;
    const auto format = DXGI_FORMAT_B8G8R8A8_UNORM;
    auto backProps = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
        D2D1::PixelFormat(format, D2D1_ALPHA_MODE_IGNORE));
    if (FAILED(dc_->CreateBitmapFromDxgiSurface(surface.Get(), &backProps, &back_)))
        return false;
    auto traceProps = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_TARGET,
        D2D1::PixelFormat(format, D2D1_ALPHA_MODE_PREMULTIPLIED));
    return SUCCEEDED(dc_->CreateBitmap(back_->GetPixelSize(), nullptr, 0,
                                       &traceProps, &trace_));
}
