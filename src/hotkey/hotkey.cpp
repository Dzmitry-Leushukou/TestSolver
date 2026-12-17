#include "hotkey/hotkey.hpp"

#include <uiohook.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <format>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ts {
namespace {

struct TriggerName {
    std::string_view name;  // upper case, as matched against the config
    Trigger trigger;
};

constexpr TriggerName key(std::string_view name, std::uint16_t code) {
    return {name, {InputDevice::Keyboard, code}};
}
constexpr TriggerName mouse(std::string_view name, std::uint16_t button) {
    return {name, {InputDevice::Mouse, button}};
}

#define TS_KEY(name) key(#name, VC_##name)

constexpr std::array triggerNames{
    TS_KEY(A), TS_KEY(B), TS_KEY(C), TS_KEY(D), TS_KEY(E), TS_KEY(F), TS_KEY(G),
    TS_KEY(H), TS_KEY(I), TS_KEY(J), TS_KEY(K), TS_KEY(L), TS_KEY(M), TS_KEY(N),
    TS_KEY(O), TS_KEY(P), TS_KEY(Q), TS_KEY(R), TS_KEY(S), TS_KEY(T), TS_KEY(U),
    TS_KEY(V), TS_KEY(W), TS_KEY(X), TS_KEY(Y), TS_KEY(Z),

    key("0", VC_0), key("1", VC_1), key("2", VC_2), key("3", VC_3), key("4", VC_4),
    key("5", VC_5), key("6", VC_6), key("7", VC_7), key("8", VC_8), key("9", VC_9),

    TS_KEY(F1),  TS_KEY(F2),  TS_KEY(F3),  TS_KEY(F4),  TS_KEY(F5),  TS_KEY(F6),
    TS_KEY(F7),  TS_KEY(F8),  TS_KEY(F9),  TS_KEY(F10), TS_KEY(F11), TS_KEY(F12),
    TS_KEY(F13), TS_KEY(F14), TS_KEY(F15), TS_KEY(F16), TS_KEY(F17), TS_KEY(F18),
    TS_KEY(F19), TS_KEY(F20), TS_KEY(F21), TS_KEY(F22), TS_KEY(F23), TS_KEY(F24),

    key("SPACE", VC_SPACE),
    key("ENTER", VC_ENTER),
    key("TAB", VC_TAB),
    key("ESCAPE", VC_ESCAPE),
    key("ESC", VC_ESCAPE),
    key("BACKSPACE", VC_BACKSPACE),
    key("CAPSLOCK", VC_CAPS_LOCK),

    key("BACKQUOTE", VC_BACKQUOTE),
    key("MINUS", VC_MINUS),
    key("EQUALS", VC_EQUALS),
    key("OPENBRACKET", VC_OPEN_BRACKET),
    key("CLOSEBRACKET", VC_CLOSE_BRACKET),
    key("BACKSLASH", VC_BACK_SLASH),
    key("SEMICOLON", VC_SEMICOLON),
    key("QUOTE", VC_QUOTE),
    key("COMMA", VC_COMMA),
    key("PERIOD", VC_PERIOD),
    key("SLASH", VC_SLASH),

    key("PRINTSCREEN", VC_PRINTSCREEN),
    key("SCROLLLOCK", VC_SCROLL_LOCK),
    key("PAUSE", VC_PAUSE),
    key("INSERT", VC_INSERT),
    key("DELETE", VC_DELETE),
    key("HOME", VC_HOME),
    key("END", VC_END),
    key("PAGEUP", VC_PAGE_UP),
    key("PAGEDOWN", VC_PAGE_DOWN),
    key("UP", VC_UP),
    key("DOWN", VC_DOWN),
    key("LEFT", VC_LEFT),
    key("RIGHT", VC_RIGHT),
    key("MENU", VC_CONTEXT_MENU),

    key("NUMLOCK", VC_NUM_LOCK),
    key("NUM0", VC_KP_0), key("NUM1", VC_KP_1), key("NUM2", VC_KP_2), key("NUM3", VC_KP_3),
    key("NUM4", VC_KP_4), key("NUM5", VC_KP_5), key("NUM6", VC_KP_6), key("NUM7", VC_KP_7),
    key("NUM8", VC_KP_8), key("NUM9", VC_KP_9),
    key("NUMDIVIDE", VC_KP_DIVIDE),
    key("NUMMULTIPLY", VC_KP_MULTIPLY),
    key("NUMSUBTRACT", VC_KP_SUBTRACT),
    key("NUMADD", VC_KP_ADD),
    key("NUMENTER", VC_KP_ENTER),
    key("NUMDECIMAL", VC_KP_SEPARATOR),

    key("MEDIAPLAY", VC_MEDIA_PLAY),
    key("MEDIASTOP", VC_MEDIA_STOP),
    key("MEDIAPREVIOUS", VC_MEDIA_PREVIOUS),
    key("MEDIANEXT", VC_MEDIA_NEXT),
    key("VOLUMEMUTE", VC_VOLUME_MUTE),
    key("VOLUMEUP", VC_VOLUME_UP),
    key("VOLUMEDOWN", VC_VOLUME_DOWN),

    mouse("MOUSE1", MOUSE_BUTTON1),  // left
    mouse("MOUSE2", MOUSE_BUTTON2),  // right
    mouse("MOUSE3", MOUSE_BUTTON3),  // middle (wheel click)
    mouse("MOUSE4", MOUSE_BUTTON4),  // side button, usually "back"
    mouse("MOUSE5", MOUSE_BUTTON5),  // side button, usually "forward"
};

#undef TS_KEY

std::string toUpper(std::string_view text) {
    std::string result(text);
    std::ranges::transform(result, result.begin(),
                           [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return result;
}

std::string trimmed(std::string_view text) {
    const auto first = text.find_first_not_of(" \t");
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(" \t");
    return std::string(text.substr(first, last - first + 1));
}

std::vector<std::string> split(std::string_view text, char separator) {
    std::vector<std::string> parts;
    std::size_t start = 0;
    while (true) {
        const auto end = text.find(separator, start);
        parts.push_back(trimmed(text.substr(start, end - start)));
        if (end == std::string_view::npos) {
            return parts;
        }
        start = end + 1;
    }
}

using ModifierField = ModifierSide Hotkey::*;

// Maps a plain modifier name to the Hotkey field it sets, or nullptr.
ModifierField modifierField(std::string_view name) {
    if (name == "CTRL" || name == "CONTROL") {
        return &Hotkey::ctrl;
    }
    if (name == "SHIFT") {
        return &Hotkey::shift;
    }
    if (name == "ALT" || name == "OPTION") {
        return &Hotkey::alt;
    }
    if (name == "WIN" || name == "META" || name == "SUPER" || name == "CMD" || name == "COMMAND") {
        return &Hotkey::meta;
    }
    return nullptr;
}

struct ModifierToken {
    ModifierField field;
    ModifierSide side;
};

// "SHIFT" -> any shift, "LSHIFT" / "LEFTSHIFT" -> left, "RSHIFT" / "RIGHTSHIFT" -> right.
std::optional<ModifierToken> parseModifier(std::string_view token) {
    if (const ModifierField field = modifierField(token)) {
        return ModifierToken{field, ModifierSide::Any};
    }

    constexpr std::array<std::pair<std::string_view, ModifierSide>, 4> sidePrefixes{{
        {"LEFT", ModifierSide::Left},
        {"RIGHT", ModifierSide::Right},
        {"L", ModifierSide::Left},
        {"R", ModifierSide::Right},
    }};
    for (const auto& [prefix, side] : sidePrefixes) {
        if (!token.starts_with(prefix)) {
            continue;
        }
        if (const ModifierField field = modifierField(token.substr(prefix.size()))) {
            return ModifierToken{field, side};
        }
    }
    return std::nullopt;
}

// Adds one more mention of a modifier. Only "left + right" may be combined
// (into Both); listing the same modifier twice in any other way is an error.
bool combineSides(ModifierSide& current, ModifierSide added) {
    if (current == ModifierSide::None) {
        current = added;
        return true;
    }
    const bool leftAndRight = (current == ModifierSide::Left && added == ModifierSide::Right) ||
                              (current == ModifierSide::Right && added == ModifierSide::Left);
    if (leftAndRight) {
        current = ModifierSide::Both;
        return true;
    }
    return false;
}

int physicalKeyCount(ModifierSide side) {
    switch (side) {
        case ModifierSide::None: return 0;
        case ModifierSide::Both: return 2;
        default:                 return 1;
    }
}

int modifierKeyCount(const Hotkey& hotkey) {
    return physicalKeyCount(hotkey.ctrl) + physicalKeyCount(hotkey.shift) +
           physicalKeyCount(hotkey.alt) + physicalKeyCount(hotkey.meta);
}

const TriggerName* findTrigger(const std::string& token) {
    const auto it = std::ranges::find(triggerNames, token, &TriggerName::name);
    return it == triggerNames.end() ? nullptr : &*it;
}

// Whether the trigger may be used without modifiers. The left and right
// mouse buttons would fire on every click.
bool mayStandAlone(const TriggerName& named) {
    return named.trigger.device == InputDevice::Keyboard || named.trigger.code >= MOUSE_BUTTON3;
}

void appendModifier(std::vector<std::string>& parts, ModifierSide side, std::string_view name) {
    switch (side) {
        case ModifierSide::None:  break;
        case ModifierSide::Any:   parts.emplace_back(name); break;
        case ModifierSide::Left:  parts.push_back(std::format("L{}", name)); break;
        case ModifierSide::Right: parts.push_back(std::format("R{}", name)); break;
        case ModifierSide::Both:
            parts.push_back(std::format("L{}", name));
            parts.push_back(std::format("R{}", name));
            break;
    }
}

// "SPACE" -> "Space", "MOUSE4" -> "Mouse4", "F5" stays "F5".
std::string displayName(const TriggerName& trigger) {
    std::string name(trigger.name);
    std::transform(name.begin() + 1, name.end(), name.begin() + 1,
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return name;
}

// Canonical text, e.g. "Ctrl+Shift+S", "LShift+RShift", "RAlt+Mouse4".
std::string describe(const Hotkey& hotkey, const TriggerName* trigger) {
    std::vector<std::string> parts;
    appendModifier(parts, hotkey.ctrl, "Ctrl");
    appendModifier(parts, hotkey.shift, "Shift");
    appendModifier(parts, hotkey.alt, "Alt");
    appendModifier(parts, hotkey.meta, "Win");

    if (trigger != nullptr) {
        parts.push_back(displayName(*trigger));
    }

    std::string text;
    for (const std::string& part : parts) {
        text += text.empty() ? "" : "+";
        text += part;
    }
    return text;
}

}  // namespace

Hotkey parseHotkey(std::string_view text) {
    const auto fail = [&](std::string_view reason) {
        return std::invalid_argument(std::format("invalid hotkey '{}': {}", text, reason));
    };

    Hotkey hotkey;
    const TriggerName* trigger = nullptr;

    for (const std::string& part : split(text, '+')) {
        if (part.empty()) {
            throw fail("empty part between '+' signs");
        }

        const std::string token = toUpper(part);
        if (const auto modifier = parseModifier(token)) {
            if (!combineSides(hotkey.*(modifier->field), modifier->side)) {
                throw fail(std::format("'{}' clashes with another key of the same kind", part));
            }
            continue;
        }
        if (trigger != nullptr) {
            throw fail("only one key or mouse button besides modifiers is allowed");
        }
        trigger = findTrigger(token);
        if (trigger == nullptr) {
            throw fail(std::format("unknown key '{}'", part));
        }
    }

    if (trigger != nullptr) {
        if (modifierKeyCount(hotkey) == 0 && !mayStandAlone(*trigger)) {
            throw fail("add a modifier (Ctrl, Shift, Alt, Win); Mouse1 and Mouse2 "
                       "cannot be used alone");
        }
        hotkey.trigger = trigger->trigger;
    }

    hotkey.text = describe(hotkey, trigger);
    return hotkey;
}

bool hotkeysOverlap(const Hotkey& a, const Hotkey& b) {
    if (a.trigger != b.trigger) {
        return false;
    }
    const auto sidesOverlap = [](ModifierSide x, ModifierSide y) {
        const auto allows = [](ModifierSide side, bool left, bool right) {
            switch (side) {
                case ModifierSide::None:  return !left && !right;
                case ModifierSide::Any:   return left || right;
                case ModifierSide::Left:  return left && !right;
                case ModifierSide::Right: return right && !left;
                case ModifierSide::Both:  return left && right;
            }
            return false;
        };
        for (const bool left : {false, true}) {
            for (const bool right : {false, true}) {
                if (allows(x, left, right) && allows(y, left, right)) {
                    return true;
                }
            }
        }
        return false;
    };
    return sidesOverlap(a.ctrl, b.ctrl) && sidesOverlap(a.shift, b.shift) &&
           sidesOverlap(a.alt, b.alt) && sidesOverlap(a.meta, b.meta);
}

std::vector<Hotkey> parseHotkeyList(std::string_view text) {
    std::vector<Hotkey> hotkeys;
    for (const std::string& entry : split(text, ',')) {
        if (entry.empty()) {
            throw std::invalid_argument("empty entry between commas");
        }
        Hotkey hotkey = parseHotkey(entry);
        // Compare normalized text, so "shift+ctrl+s" and "Ctrl+Shift+S" are one hotkey.
        const bool repeated = std::ranges::any_of(
            hotkeys, [&](const Hotkey& other) { return other.text == hotkey.text; });
        if (repeated) {
            throw std::invalid_argument(std::format("'{}' is listed twice", hotkey.text));
        }
        hotkeys.push_back(std::move(hotkey));
    }
    return hotkeys;
}

std::optional<std::string> triggerName(const Trigger& trigger) {
    // The first entry wins where a key has several names ("Escape", not "Esc").
    const auto it = std::ranges::find(triggerNames, trigger, &TriggerName::trigger);
    if (it == triggerNames.end()) {
        return std::nullopt;
    }
    return displayName(*it);
}

std::string describeHotkeys(const std::vector<Hotkey>& hotkeys) {
    std::string result;
    for (const Hotkey& hotkey : hotkeys) {
        if (!result.empty()) {
            result += " or ";
        }
        result += hotkey.text;
    }
    return result;
}

}  // namespace ts
