#pragma once

#include <cstdint>
#include <vector>

namespace ts {

// An 8-bit RGBA bitmap, rows top to bottom, no padding between rows.
struct Image {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> rgba;  // width * height * 4 bytes
};

}  // namespace ts
