#include "platform/platform.hpp"

#include <windows.h>

#include <stdexcept>
#include <string>

namespace ts::platform {

void initializeProcess() {
    SetConsoleOutputCP(CP_UTF8);

    // Without this, on a monitor scaled to 125%/150% Windows reports a
    // virtualized (smaller) resolution and screenshots come out cropped.
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
}

bool detachConsole() {
    // FreeConsole rather than hiding the window: when started from cmd, the
    // console belongs to cmd and must stay visible.
    return FreeConsole() != 0;
}

std::filesystem::path executableDirectory() {
    std::wstring buffer(MAX_PATH, L'\0');
    while (true) {
        const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), DWORD(buffer.size()));
        if (length == 0) {
            throw std::runtime_error("GetModuleFileNameW failed");
        }
        if (length < buffer.size()) {
            buffer.resize(length);
            return std::filesystem::path(buffer).parent_path();
        }
        buffer.resize(buffer.size() * 2);  // path longer than MAX_PATH
    }
}

}  // namespace ts::platform
