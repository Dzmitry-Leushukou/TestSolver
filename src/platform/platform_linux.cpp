#include "platform/platform.hpp"

namespace th::platform {

void initializeProcess() {
    // Linux terminals are UTF-8 and X11 capture already works in pixels.
}

std::filesystem::path executableDirectory() {
    return std::filesystem::read_symlink("/proc/self/exe").parent_path();
}

}  // namespace th::platform
