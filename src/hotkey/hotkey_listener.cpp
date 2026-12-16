#include "hotkey/hotkey_listener.hpp"

#include "common/console.hpp"

#include <uiohook.h>

#include <cstdarg>
#include <cstdio>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

namespace ts {
namespace {

// libuiohook takes plain C callbacks without a user-data pointer,
// so the running listener's state lives here.
struct ListenerState {
    const Hotkey* hotkey = nullptr;
    const HotkeyListener::Callback* onPressed = nullptr;
    bool comboHeld = false;  // suppresses auto-repeat while the keys stay down
};

ListenerState state;

// Checks one left/right modifier pair of the event mask against the hotkey.
bool sideMatches(std::uint16_t mask, std::uint16_t leftFlag, std::uint16_t rightFlag,
                 ModifierSide wanted) {
    const bool left = (mask & leftFlag) != 0;
    const bool right = (mask & rightFlag) != 0;
    switch (wanted) {
        case ModifierSide::None:  return !left && !right;
        case ModifierSide::Any:   return left || right;
        case ModifierSide::Left:  return left && !right;
        case ModifierSide::Right: return right && !left;
        case ModifierSide::Both:  return left && right;
    }
    return false;
}

// libuiohook updates the mask before dispatching, so on a modifier's own
// press event the mask already includes that modifier.
bool modifiersMatch(std::uint16_t mask, const Hotkey& hotkey) {
    return sideMatches(mask, MASK_CTRL_L, MASK_CTRL_R, hotkey.ctrl) &&
           sideMatches(mask, MASK_SHIFT_L, MASK_SHIFT_R, hotkey.shift) &&
           sideMatches(mask, MASK_ALT_L, MASK_ALT_R, hotkey.alt) &&
           sideMatches(mask, MASK_META_L, MASK_META_R, hotkey.meta);
}

bool isModifierKey(std::uint16_t keyCode) {
    switch (keyCode) {
        case VC_SHIFT_L:   case VC_SHIFT_R:
        case VC_CONTROL_L: case VC_CONTROL_R:
        case VC_ALT_L:     case VC_ALT_R:
        case VC_META_L:    case VC_META_R:
            return true;
        default:
            return false;
    }
}

// A key or mouse button press/release, extracted from a libuiohook event.
struct ButtonEvent {
    Trigger input;
    bool pressed = false;
};

std::optional<ButtonEvent> toButtonEvent(const uiohook_event& event) {
    switch (event.type) {
        case EVENT_KEY_PRESSED:
        case EVENT_KEY_RELEASED:
            return ButtonEvent{{InputDevice::Keyboard, event.data.keyboard.keycode},
                               event.type == EVENT_KEY_PRESSED};
        case EVENT_MOUSE_PRESSED:
        case EVENT_MOUSE_RELEASED:
            return ButtonEvent{{InputDevice::Mouse, event.data.mouse.button},
                               event.type == EVENT_MOUSE_PRESSED};
        default:
            return std::nullopt;  // mouse moves, wheel, typed characters...
    }
}

// The input whose press can complete the hotkey: its key or mouse button, or
// for a modifiers-only hotkey such as "LShift+RShift", any modifier key.
bool isTriggerInput(const Trigger& input, const Hotkey& hotkey) {
    if (hotkey.trigger) {
        return input == *hotkey.trigger;
    }
    return input.device == InputDevice::Keyboard && isModifierKey(input.code);
}

void dispatchEvent(uiohook_event* const event) {
    if (state.hotkey == nullptr) {
        return;
    }
    const std::optional<ButtonEvent> button = toButtonEvent(*event);
    if (!button || !isTriggerInput(button->input, *state.hotkey)) {
        return;
    }

    if (!button->pressed) {
        state.comboHeld = false;
    } else if (!state.comboHeld && modifiersMatch(event->mask, *state.hotkey)) {
        state.comboHeld = true;
        (*state.onPressed)();
    }
}

// libuiohook is chatty at debug/info/warn level; only real errors are shown.
bool logLibraryMessage(unsigned int level, const char* format, ...) {
    if (level < LOG_LEVEL_ERROR) {
        return false;
    }
    char buffer[512];
    va_list args;
    va_start(args, format);
    std::vsnprintf(buffer, sizeof buffer, format, args);
    va_end(args);

    std::string message = buffer;
    while (!message.empty() && (message.back() == '\n' || message.back() == '\r')) {
        message.pop_back();
    }
    console::error("uiohook: {}", message);
    return true;
}

std::string describeHookError(int status) {
    switch (status) {
        case UIOHOOK_ERROR_AXAPI_DISABLED:
            return "accessibility access is disabled. Allow this app in System Settings > "
                   "Privacy & Security > Accessibility, then restart it";
        case UIOHOOK_ERROR_X_OPEN_DISPLAY:
            return "cannot open the X display (is DISPLAY set?)";
        case UIOHOOK_ERROR_X_RECORD_NOT_FOUND:
            return "the X server lacks the RECORD extension";
        case UIOHOOK_ERROR_SET_WINDOWS_HOOK_EX:
            return "SetWindowsHookEx failed";
        case UIOHOOK_ERROR_OUT_OF_MEMORY:
            return "out of memory";
        default:
            return "libuiohook error code " + std::to_string(status);
    }
}

}  // namespace

HotkeyListener::HotkeyListener(Hotkey hotkey, Callback onPressed)
    : hotkey_(std::move(hotkey)), onPressed_(std::move(onPressed)) {}

void HotkeyListener::run() {
    if (state.hotkey != nullptr) {
        throw std::logic_error("another HotkeyListener is already running");
    }
    state = {.hotkey = &hotkey_, .onPressed = &onPressed_, .comboHeld = false};

    hook_set_logger_proc(&logLibraryMessage);
    hook_set_dispatch_proc(&dispatchEvent);

    const int status = hook_run();
    state = {};

    if (status != UIOHOOK_SUCCESS) {
        throw std::runtime_error("cannot install keyboard hook: " + describeHookError(status));
    }
}

}  // namespace ts
