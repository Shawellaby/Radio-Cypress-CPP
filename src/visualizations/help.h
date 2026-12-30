// Help screen listing the keyboard shortcuts. Add new keys to the tables below.
#pragma once
#include <algorithm>

#include "visualization.h"

namespace viz::help {

class View : public Visualization {
public:
    const wchar_t* Name() const override { return L"Help"; }
    void Update(AudioStream&, double, double) override {}
    void DrawSignal(const Canvas&) override {}

    void DrawForeground(const Canvas& c) override;

private:
    static constexpr float kWidth = 920.0f, kHeight = 440.0f;

    struct Entry { const wchar_t* key; const wchar_t* text; };  // no text = heading

    static void Column(const Canvas& c, const Entry* e, int count, float x);
};

}  // namespace viz::help
