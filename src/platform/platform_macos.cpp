#include "platform/platform.hpp"

#include <mach-o/dyld.h>

#include <cstdint>
#include <stdexcept>
#include <string>

namespace ts::platform {

void initializeProcess() {
    // macOS terminals are UTF-8 and ScreenCaptureKit is given pixel sizes explicitly.
}

std::filesystem::path executableDirectory() {
    std::uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);  // reports the required buffer size

    std::string buffer(size, '\0');
    if (_NSGetExecutablePath(buffer.data(), &size) != 0) {
        throw std::runtime_error("_NSGetExecutablePath failed");
    }
    buffer.resize(buffer.find('\0'));
    return std::filesystem::canonical(buffer).parent_path();
}

bool detachConsole() {
    return false;  // the terminal belongs to the user's shell
}

}  // namespace ts::platform
