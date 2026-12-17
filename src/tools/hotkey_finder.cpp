// HotkeyFinder: press any key combination and get the text to put into .env
// (AI_HOTKEY, OVERLAY_TOGGLE_HOTKEY). Uses the same parser as TestSolver, so
// whatever it prints is accepted there.

#include "hotkey/hotkey.hpp"
#include "platform/platform.hpp"

#include <uiohook.h>

#include <array>
#include <cstdarg>
#include <csignal>
#include <iostream>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

using ts::InputDevice;
using ts::Trigger;

// One left/right modifier pair, in the order hotkey text lists them.
struct ModifierPair {
    std::string_view name;
    std::uint16_t left;
    std::uint16_t right;
};

constexpr std::array modifierPairs{
    ModifierPair{"Ctrl", VC_CONTROL_L, VC_CONTROL_R},
    ModifierPair{"Shift", VC_SHIFT_L, VC_SHIFT_R},
    ModifierPair{"Alt", VC_ALT_L, VC_ALT_R},
    ModifierPair{"Win", VC_META_L, VC_META_R},
};

bool isModifierKey(std::uint16_t code) {
    for (const ModifierPair& pair : modifierPairs) {
        if (code == pair.left || code == pair.right) {
            return true;
        }
    }
    return false;
}

// Modifier part of the hotkey text for the given held modifier keys.
// exactSides = false: "Shift" for either Shift key ("LShift+RShift" when both
// are down, since that cannot be said otherwise). true: always "LShift"/"RShift".
std::string modifierText(const std::set<std::uint16_t>& held, bool exactSides) {
    std::string text;
    const auto add = [&text](std::string_view part) {
        text += text.empty() ? "" : "+";
        text += part;
    };
    for (const ModifierPair& pair : modifierPairs) {
        const bool left = held.contains(pair.left);
        const bool right = held.contains(pair.right);
        const std::string name(pair.name);
        if (left && right) {
            add("L" + name);
            add("R" + name);
        } else if (left || right) {
            add(exactSides ? (left ? "L" : "R") + name : name);
        }
    }
    return text;
}

std::string join(const std::string& modifiers, const std::string& key) {
    if (modifiers.empty()) {
        return key;
    }
    return key.empty() ? modifiers : modifiers + "+" + key;
}

// Prints the hotkey text, or why TestSolver would not accept it.
void report(const std::set<std::uint16_t>& modifiers, const std::string& key) {
    const std::string anySide = join(modifierText(modifiers, false), key);
    const std::string exactSide = join(modifierText(modifiers, true), key);
    try {
        const std::string text = ts::parseHotkey(anySide).text;
        std::cout << "  " << text;
        if (exactSide != anySide) {
            std::cout << "        (only these sides: " << ts::parseHotkey(exactSide).text << ")";
        }
        std::cout << std::endl;
    } catch (const std::invalid_argument& e) {
        std::cout << "  " << anySide << "  -- can't be used: " << e.what() << std::endl;
    }
}

// Hook state; touched only on the hook thread.
struct FinderState {
    std::set<std::uint16_t> heldModifiers;
    std::set<std::uint16_t> modifiersInCombo;  // every modifier held since all were up
    std::set<std::pair<InputDevice, std::uint16_t>> heldButtons;
    bool keyUsedInCombo = false;
};

FinderState state;

void onModifier(std::uint16_t code, bool pressed) {
    if (pressed) {
        state.heldModifiers.insert(code);
        state.modifiersInCombo.insert(code);
        return;
    }
    state.heldModifiers.erase(code);
    if (!state.heldModifiers.empty()) {
        return;
    }
    // All modifiers are up: a combo of modifiers only (e.g. LShift+RShift) is
    // complete if no other key was pressed with it.
    if (!state.keyUsedInCombo && state.modifiersInCombo.size() >= 2) {
        report(state.modifiersInCombo, "");
    }
    state.modifiersInCombo.clear();
    state.keyUsedInCombo = false;
}

void onButton(const Trigger& input, bool pressed) {
    const auto id = std::pair{input.device, input.code};
    if (!pressed) {
        state.heldButtons.erase(id);
        return;
    }
    if (!state.heldButtons.insert(id).second) {
        return;  // auto-repeat while the key stays down
    }
    state.keyUsedInCombo = true;

    // Plain left/right clicks happen all the time (e.g. on this window): skip them.
    const bool plainClick = input.device == InputDevice::Mouse && input.code <= MOUSE_BUTTON2 &&
                            state.heldModifiers.empty();
    if (plainClick) {
        return;
    }

    const std::optional<std::string> name = ts::triggerName(input);
    if (!name) {
        std::cout << "  (this key can't be used in a hotkey, see the key list in README.md)"
                  << std::endl;
        return;
    }
    report(state.heldModifiers, *name);
}

void dispatchEvent(uiohook_event* const event) {
    switch (event->type) {
        case EVENT_KEY_PRESSED:
        case EVENT_KEY_RELEASED: {
            const std::uint16_t code = event->data.keyboard.keycode;
            const bool pressed = event->type == EVENT_KEY_PRESSED;
            if (isModifierKey(code)) {
                onModifier(code, pressed);
            } else {
                onButton({InputDevice::Keyboard, code}, pressed);
            }
            break;
        }
        case EVENT_MOUSE_PRESSED:
        case EVENT_MOUSE_RELEASED:
            onButton({InputDevice::Mouse, event->data.mouse.button},
                     event->type == EVENT_MOUSE_PRESSED);
            break;
        default:
            break;
    }
}

bool ignoreLibraryLog(unsigned /*level*/, const char* /*format*/, ...) {
    return true;
}

}  // namespace

int main() {
    ts::platform::initializeProcess();
    std::signal(SIGINT, SIG_IGN);  // so Ctrl+C can be tried as a hotkey too

    std::cout << "Press any key combination: its text for .env (AI_HOTKEY,\n"
                 "OVERLAY_TOGGLE_HOTKEY) appears below. Works in any window.\n"
                 "Close this window to quit.\n"
              << std::endl;

    hook_set_logger_proc(&ignoreLibraryLog);
    hook_set_dispatch_proc(&dispatchEvent);
    const int status = hook_run();  // blocks until the process is terminated
    if (status != UIOHOOK_SUCCESS) {
        std::cerr << "Cannot install keyboard hook (libuiohook error " << status << ")."
                  << std::endl;
        return 1;
    }
    return 0;
}
