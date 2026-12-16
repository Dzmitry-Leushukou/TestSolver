#pragma once

#include <cstdint>
#include <span>
#include <string>

namespace th {

// Standard Base64 (RFC 4648) with '=' padding.
std::string encodeBase64(std::span<const std::uint8_t> data);

}  // namespace th
