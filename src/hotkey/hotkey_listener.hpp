#pragma once

#include "hotkey/hotkey.hpp"

#include <functional>
#include <vector>

namespace ts {

struct HotkeyBinding {
    Hotkey hotkey;
    std::function<void()> onPressed;
};

// Listens for global hotkeys system-wide using libuiohook.
//
// libuiohook supports a single hook per process, so only one listener may run
// at a time. Callbacks run on the hook thread and must return quickly:
// slow work there delays every key press on the whole system.
class HotkeyListener {
public:
    explicit HotkeyListener(std::vector<HotkeyBinding> bindings);

    HotkeyListener(const HotkeyListener&) = delete;
    HotkeyListener& operator=(const HotkeyListener&) = delete;

    // Installs the hook and blocks the calling thread for the rest of the
    // program's life. Throws std::runtime_error if the hook cannot be installed.
    void run();

private:
    std::vector<HotkeyBinding> bindings_;
};

}  // namespace ts
