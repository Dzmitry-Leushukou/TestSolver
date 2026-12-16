#pragma once

#include "hotkey/hotkey.hpp"

#include <functional>

namespace ts {

// Listens for one global hotkey system-wide using libuiohook.
//
// libuiohook supports a single hook per process, so only one listener may run
// at a time. The callback runs on the hook thread and must return quickly:
// slow work there delays every key press on the whole system.
class HotkeyListener {
public:
    using Callback = std::function<void()>;

    HotkeyListener(Hotkey hotkey, Callback onPressed);

    HotkeyListener(const HotkeyListener&) = delete;
    HotkeyListener& operator=(const HotkeyListener&) = delete;

    // Installs the hook and blocks the calling thread for the rest of the
    // program's life. Throws std::runtime_error if the hook cannot be installed.
    void run();

private:
    Hotkey hotkey_;
    Callback onPressed_;
};

}  // namespace ts
