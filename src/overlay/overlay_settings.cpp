#include "overlay/overlay.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <format>
#include <stdexcept>
#include <utility>

namespace ts {
namespace {

std::string normalized(std::string_view text) {
    std::string result;
    for (const char c : text) {
        if (c != ' ' && c != '\t') {
            result += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
    }
    return result;
}

bool parseInt(std::string_view text, int& value) {
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    return error == std::errc{} && end == text.data() + text.size();
}

int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

}  // namespace

OverlayPosition parseOverlayPosition(std::string_view text) {
    constexpr std::array<std::pair<std::string_view, OverlayAnchor>, 9> anchors{{
        {"top-left", OverlayAnchor::TopLeft},
        {"top", OverlayAnchor::Top},
        {"top-right", OverlayAnchor::TopRight},
        {"left", OverlayAnchor::Left},
        {"center", OverlayAnchor::Center},
        {"right", OverlayAnchor::Right},
        {"bottom-left", OverlayAnchor::BottomLeft},
        {"bottom", OverlayAnchor::Bottom},
        {"bottom-right", OverlayAnchor::BottomRight},
    }};

    const std::string value = normalized(text);
    for (const auto& [name, anchor] : anchors) {
        if (value == name) {
            return anchor;
        }
    }

    // "x,y" in pixels.
    const auto comma = value.find(',');
    OverlayPoint point;
    if (comma != std::string::npos &&
        parseInt(std::string_view(value).substr(0, comma), point.x) &&
        parseInt(std::string_view(value).substr(comma + 1), point.y)) {
        return point;
    }

    throw std::invalid_argument(std::format(
        "'{}' is not a position: use top-left, top, top-right, left, center, right, "
        "bottom-left, bottom, bottom-right, or pixels like 100,200",
        text));
}

Rgb parseColor(std::string_view text) {
    std::string value = normalized(text);
    if (value.starts_with('#')) {
        value.erase(0, 1);
    }

    const bool valid = value.size() == 6 && std::ranges::all_of(value, [](char c) {
        return hexDigit(c) >= 0;
    });
    if (!valid) {
        throw std::invalid_argument(
            std::format("'{}' is not a color: use hex RRGGBB, e.g. #FFFFFF", text));
    }

    const auto channel = [&](std::size_t i) {
        return static_cast<std::uint8_t>(hexDigit(value[i]) * 16 + hexDigit(value[i + 1]));
    };
    return Rgb{channel(0), channel(2), channel(4)};
}

}  // namespace ts
