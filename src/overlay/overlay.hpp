#pragma once

#include <cstdint>
#include <memory>
#include <optional>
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

    // Outline thickness in pixels, 0: no outline. Empty: picked from the font size.
    std::optional<int> outlineWidth;

    // Shown while a request is running. Empty: the previous answer stays instead.
    std::string busyText;
};

// Parsers for the .env values. Throw std::invalid_argument on bad input.
OverlayPosition parseOverlayPosition(std::string_view text);  // "top-right", "100,200"
Rgb parseColor(std::string_view text);                         // "#FFCC00" or "FFCC00"

// Borderless text drawn on top of all windows: only the glyphs are visible,
// clicks go through, and it never takes focus. All methods are thread-safe.
//
// The text stays until it is replaced. toggle() hides and shows it again;
// suspend()/resume() take it off the screen for a moment, e.g. for a screenshot.
class Overlay {
public:
    virtual ~Overlay() = default;

    // Shows UTF-8 text, replacing the previous one. New text is always visible,
    // even if the previous one was hidden with toggle().
    virtual void show(std::string_view text) = 0;

    // Hides the text if it is visible, shows it again if it was hidden.
    virtual void toggle() = 0;

    // Takes the text off the screen and returns once it is gone, so a
    // screenshot taken right after does not contain it.
    virtual void suspend() = 0;

    // Undoes suspend(): the text comes back unless it was hidden with toggle().
    virtual void resume() = 0;
};

// Returns nullptr on platforms without an overlay implementation yet.
std::unique_ptr<Overlay> createOverlay(const OverlaySettings& settings);

}  // namespace ts
