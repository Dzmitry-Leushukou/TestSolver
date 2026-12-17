#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <variant>

namespace ts {

// Where the answer appears on the primary monitor.
enum class OverlayAnchor : std::uint8_t {
    TopLeft, Top, TopRight,
    Left, Center, Right,
    BottomLeft, Bottom, BottomRight,
};

// Exact position in physical pixels: the top-left corner of the text.
struct OverlayPoint {
    int x = 0;
    int y = 0;
};

using OverlayPosition = std::variant<OverlayAnchor, OverlayPoint>;

struct Rgb {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
};

struct OverlaySettings {
    OverlayPosition position = OverlayAnchor::TopRight;
    Rgb textColor{255, 255, 255};
    Rgb outlineColor{0, 0, 0};
    int opacityPercent = 100;  // 1..100
    int fontSize = 48;         // pixels
    int seconds = 10;          // 0: stay until the next answer
};

// Parsers for the .env values. Throw std::invalid_argument on bad input.
OverlayPosition parseOverlayPosition(std::string_view text);  // "top-right", "100,200"
Rgb parseColor(std::string_view text);                         // "#FFCC00" or "FFCC00"

// Borderless text drawn on top of all windows: only the glyphs are visible,
// clicks go through, and it never takes focus. Both methods are thread-safe.
class Overlay {
public:
    virtual ~Overlay() = default;

    // Shows UTF-8 text, replacing what is on screen.
    virtual void show(std::string_view text) = 0;

    // Hides the text. Returns once it is gone from the screen, so a
    // screenshot taken right after does not contain it.
    virtual void hide() = 0;
};

// Returns nullptr on platforms without an overlay implementation yet.
std::unique_ptr<Overlay> createOverlay(const OverlaySettings& settings);

}  // namespace ts
