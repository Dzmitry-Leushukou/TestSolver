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

namespace th {
namespace {

struct KeyName {
    std::string_view name;
    std::uint16_t code;
};

#define TH_KEY(name) KeyName{#name, VC_##name}

constexpr std::array keyNames{
    TH_KEY(A), TH_KEY(B), TH_KEY(C), TH_KEY(D), TH_KEY(E), TH_KEY(F), TH_KEY(G),
    TH_KEY(H), TH_KEY(I), TH_KEY(J), TH_KEY(K), TH_KEY(L), TH_KEY(M), TH_KEY(N),
    TH_KEY(O), TH_KEY(P), TH_KEY(Q), TH_KEY(R), TH_KEY(S), TH_KEY(T), TH_KEY(U),
    TH_KEY(V), TH_KEY(W), TH_KEY(X), TH_KEY(Y), TH_KEY(Z),

    KeyName{"0", VC_0}, KeyName{"1", VC_1}, KeyName{"2", VC_2}, KeyName{"3", VC_3},
    KeyName{"4", VC_4}, KeyName{"5", VC_5}, KeyName{"6", VC_6}, KeyName{"7", VC_7},
    KeyName{"8", VC_8}, KeyName{"9", VC_9},

    TH_KEY(F1),  TH_KEY(F2),  TH_KEY(F3),  TH_KEY(F4),  TH_KEY(F5),  TH_KEY(F6),
    TH_KEY(F7),  TH_KEY(F8),  TH_KEY(F9),  TH_KEY(F10), TH_KEY(F11), TH_KEY(F12),
    TH_KEY(F13), TH_KEY(F14), TH_KEY(F15), TH_KEY(F16), TH_KEY(F17), TH_KEY(F18),
    TH_KEY(F19), TH_KEY(F20), TH_KEY(F21), TH_KEY(F22), TH_KEY(F23), TH_KEY(F24),

    KeyName{"SPACE", VC_SPACE},
    KeyName{"ENTER", VC_ENTER},
    KeyName{"TAB", VC_TAB},
    KeyName{"ESCAPE", VC_ESCAPE},
    KeyName{"ESC", VC_ESCAPE},
    KeyName{"BACKSPACE", VC_BACKSPACE},
};

#undef TH_KEY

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

std::vector<std::string> splitByPlus(std::string_view text) {
    std::vector<std::string> parts;
    std::size_t start = 0;
    while (true) {
        const auto plus = text.find('+', start);
        parts.push_back(trimmed(text.substr(start, plus - start)));
        if (plus == std::string_view::npos) {
            return parts;
        }
        start = plus + 1;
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

const KeyName* findKey(const std::string& token) {
    const auto it = std::ranges::find(keyNames, token, &KeyName::name);
    return it == keyNames.end() ? nullptr : &*it;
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

// Canonical text, e.g. "Ctrl+Shift+S", "LShift+RShift", "RAlt+Space".
std::string describe(const Hotkey& hotkey, const KeyName* key) {
    std::vector<std::string> parts;
    appendModifier(parts, hotkey.ctrl, "Ctrl");
    appendModifier(parts, hotkey.shift, "Shift");
    appendModifier(parts, hotkey.alt, "Alt");
    appendModifier(parts, hotkey.meta, "Win");

    if (key != nullptr) {
        // "SPACE" -> "Space", "F5" stays "F5".
        std::string name(key->name);
        std::transform(name.begin() + 1, name.end(), name.begin() + 1,
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        parts.push_back(std::move(name));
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
    const KeyName* key = nullptr;

    for (const std::string& part : splitByPlus(text)) {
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
        if (key != nullptr) {
            throw fail("only one non-modifier key is allowed");
        }
        key = findKey(token);
        if (key == nullptr) {
            throw fail(std::format("unknown key '{}'", part));
        }
    }

    const int modifiers = modifierKeyCount(hotkey);
    if (key == nullptr) {
        // A single modifier alone would fire on normal typing (e.g. every capital letter).
        if (modifiers < 2) {
            throw fail("use a main key (e.g. Ctrl+Shift+S) or at least two modifiers "
                       "(e.g. LShift+RShift)");
        }
    } else {
        // A bare letter or digit would fire on normal typing; only F-keys may stand alone.
        const bool isFunctionKey = key->name.size() > 1 && key->name.front() == 'F';
        if (modifiers == 0 && !isFunctionKey) {
            throw fail("add a modifier (Ctrl, Shift, Alt, Win); only F1-F24 may be used alone");
        }
        hotkey.keyCode = key->code;
    }

    hotkey.text = describe(hotkey, key);
    return hotkey;
}

}  // namespace th
