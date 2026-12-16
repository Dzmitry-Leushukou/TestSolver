#include "encoding/base64.hpp"

#include <string_view>

namespace ts {

std::string encodeBase64(std::span<const std::uint8_t> data) {
    constexpr std::string_view alphabet =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    std::string result;
    result.reserve((data.size() + 2) / 3 * 4);

    // Every 3 input bytes (24 bits) become 4 output characters (6 bits each).
    std::size_t i = 0;
    for (; i + 3 <= data.size(); i += 3) {
        const std::uint32_t chunk = (data[i] << 16) | (data[i + 1] << 8) | data[i + 2];
        result += alphabet[(chunk >> 18) & 0x3F];
        result += alphabet[(chunk >> 12) & 0x3F];
        result += alphabet[(chunk >> 6) & 0x3F];
        result += alphabet[chunk & 0x3F];
    }

    // 1 or 2 leftover bytes are padded with '='.
    const std::size_t rest = data.size() - i;
    if (rest > 0) {
        std::uint32_t chunk = data[i] << 16;
        if (rest == 2) {
            chunk |= data[i + 1] << 8;
        }
        result += alphabet[(chunk >> 18) & 0x3F];
        result += alphabet[(chunk >> 12) & 0x3F];
        result += rest == 2 ? alphabet[(chunk >> 6) & 0x3F] : '=';
        result += '=';
    }
    return result;
}

}  // namespace ts
