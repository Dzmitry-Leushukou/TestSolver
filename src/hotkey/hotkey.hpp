#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ts {

// Which key(s) of a left/right modifier pair must be held.
enum class ModifierSide : std::uint8_t {
    None,   // neither key may be held
    Any,    // either key, e.g. "Shift"
    Left,   // only the left key, e.g. "LShift"
    Right,  // only the right key, e.g. "RShift"
    Both,   // both keys at once, e.g. "LShift+RShift"
};

enum class InputDevice : std::uint8_t { Keyboard, Mouse };

// The non-modifier part of a hotkey: one keyboard key or one mouse button.
struct Trigger {
    InputDevice device = InputDevice::Keyboard;

    // Keyboard: libuiohook key code (VC_*). These codes describe the physical
    // key position, so the hotkey works with any keyboard layout.
    // Mouse: libuiohook button number, MOUSE_BUTTON1 (left) to MOUSE_BUTTON5.
    std::uint16_t code = 0;

    bool operator==(const Trigger&) const = default;
};

// A global shortcut such as "Ctrl+Shift+S", "LShift+RShift" or "Ctrl+Mouse4".
struct Hotkey {
    ModifierSide ctrl = ModifierSide::None;
    ModifierSide shift = ModifierSide::None;
    ModifierSide alt = ModifierSide::None;
    ModifierSide meta = ModifierSide::None;  // Win on Windows, Cmd on macOS, Super on Linux

    // Empty for a modifiers-only hotkey: it fires once all modifiers are down.
    std::optional<Trigger> trigger;

    std::string text;  // normalized, e.g. "Ctrl+Shift+S"
};

// Parses "Ctrl+Shift+S"-style text (case-insensitive).
// Throws std::invalid_argument with a readable message on bad input.
Hotkey parseHotkey(std::string_view text);

// Parses a comma-separated list of hotkeys, e.g. "Ctrl+Shift+S, Mouse4".
// Throws std::invalid_argument on a bad entry or one listed twice.
std::vector<Hotkey> parseHotkeyList(std::string_view text);

bool hotkeysOverlap(const Hotkey& a, const Hotkey& b);

// The name a key or mouse button has in hotkey text ("S", "Space", "Mouse4"),
// or nothing if it cannot be used in a hotkey.
std::optional<std::string> triggerName(const Trigger& trigger);

// Joins the hotkeys' text for messages: "Ctrl+Shift+S or Mouse4".
std::string describeHotkeys(const std::vector<Hotkey>& hotkeys);

}  // namespace ts
