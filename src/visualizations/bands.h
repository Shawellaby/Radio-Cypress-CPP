// The four frequency-band colors used by views that support the C key.
#pragma once
#include <cmath>
#include <utility>
#include <vector>

#include "visualization.h"

namespace viz::bands {

constexpr UINT32 kColors[4] = {0xFF4040, 0xFFD030, 0x30E0FF, 0xD060FF};

std::vector<double> LowPass(std::vector<double> v, double cutoff, int hz);

// Splits raw into four bands and drops the first `warm` filter run-up samples.
std::vector<std::vector<double>> Split(const std::vector<double>& raw,
                                              int warm, int hz);

// Color key: starts at (x, y) and advances by (dx, dy) for each entry.
void DrawKey(const Canvas& c, float x, float y, float dx, float dy);

}  // namespace viz::bands
