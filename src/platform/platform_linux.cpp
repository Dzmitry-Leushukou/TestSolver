#include "platform/platform.hpp"

namespace ts::platform {

void initializeProcess() {
    // Linux terminals are UTF-8 and X11 capture already works in pixels.
}

std::filesystem::path executableDirectory() {
    return std::filesystem::read_symlink("/proc/self/exe").parent_path();
}

bool detachConsole() {
    return false;  // the terminal belongs to the user's shell
}

}  // namespace ts::platform
