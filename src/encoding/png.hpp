#pragma once

#include "capture/image.hpp"

#include <cstdint>
#include <vector>

namespace th {

// Encodes an RGBA image as a lossless PNG file in memory.
// Throws std::runtime_error on failure.
std::vector<std::uint8_t> encodePng(const Image& image);

}  // namespace th
