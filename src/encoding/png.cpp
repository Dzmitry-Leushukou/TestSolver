#include "encoding/png.hpp"

#include <stdexcept>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBI_WRITE_NO_STDIO
#include <stb_image_write.h>

namespace th {
namespace {

void appendBytes(void* context, void* data, int size) {
    auto& output = *static_cast<std::vector<std::uint8_t>*>(context);
    const auto* bytes = static_cast<const std::uint8_t*>(data);
    output.insert(output.end(), bytes, bytes + size);
}

}  // namespace

std::vector<std::uint8_t> encodePng(const Image& image) {
    constexpr int channels = 4;
    std::vector<std::uint8_t> png;

    const int ok = stbi_write_png_to_func(&appendBytes, &png, image.width, image.height, channels,
                                          image.rgba.data(), image.width * channels);
    if (!ok) {
        throw std::runtime_error("PNG encoding failed");
    }
    return png;
}

}  // namespace th
