// The common interface for every visualization.
#pragma once
#include <windows.h>
#include <d2d1_1.h>
#include <dwrite.h>

#include <cwchar>

#include "audio.h"

namespace viz {

// Drawing tools that the renderer lends to a visualization for one frame.
struct Canvas {
    ID2D1DeviceContext* dc;
    ID2D1Factory1* factory;
    ID2D1SolidColorBrush* brush;
    ID2D1StrokeStyle* round;
    IDWriteTextFormat* text;
    IDWriteTextFormat* smallText;
    D2D1_RECT_F area;  // below the status line

    void Color(const D2D1_COLOR_F& c) const { brush->SetColor(c); }
    void Line(float x1, float y1, float x2, float y2) const {
        dc->DrawLine({x1, y1}, {x2, y2}, brush, 1.0f);
    }
    void Text(const wchar_t* s, const D2D1_RECT_F& r, IDWriteTextFormat* format) const {
        dc->DrawText(s, static_cast<UINT32>(wcslen(s)), format, r, brush);
    }
};

class Visualization {
public:
    virtual ~Visualization() = default;
    virtual const wchar_t* Name() const = 0;    // shown on screen
    virtual void Update(AudioStream& audio, double gain, double dt) = 0;
    virtual void DrawSignal(const Canvas& c) = 0;      // drawn with glow
    virtual void DrawBackground(const Canvas&) {}      // behind the signal
    virtual void DrawForeground(const Canvas&) {}      // on top of the signal
    virtual void OnKey(WPARAM) {}                      // view-specific keys
};

}  // namespace viz
