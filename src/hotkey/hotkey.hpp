#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace th {

// Which key(s) of a left/right modifier pair must be held.
enum class ModifierSide : std::uint8_t {
    None,   // neither key may be held
    Any,    // either key, e.g. "Shift"
    Left,   // only the left key, e.g. "LShift"
    Right,  // only the right key, e.g. "RShift"
    Both,   // both keys at once, e.g. "LShift+RShift"
};

// A global keyboard shortcut such as "Ctrl+Shift+S" or "LShift+RShift".
//
// `keyCode` is a libuiohook virtual key code (VC_*). These codes describe the
// physical key position, so the shortcut works with any keyboard layout.
struct Hotkey {
    ModifierSide ctrl = ModifierSide::None;
    ModifierSide shift = ModifierSide::None;
    ModifierSide alt = ModifierSide::None;
    ModifierSide meta = ModifierSide::None;  // Win on Windows, Cmd on macOS, Super on Linux

    // Empty for a modifiers-only hotkey: it fires once all modifiers are down.
    std::optional<std::uint16_t> keyCode;

    std::string text;  // normalized, e.g. "Ctrl+Shift+S"
};

// Parses "Ctrl+Shift+S"-style text (case-insensitive).
// Throws std::invalid_argument with a readable message on bad input.
Hotkey parseHotkey(std::string_view text);

}  // namespace th
