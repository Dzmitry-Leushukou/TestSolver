#pragma once

#include <filesystem>

// OS-specific helpers. One implementation file per OS:
//   platform_windows.cpp, platform_macos.cpp, platform_linux.cpp
namespace ts::platform {

// Call once at startup, before any other work:
//   * switches the console to UTF-8 so model answers print correctly;
//   * makes the process DPI-aware so screenshots use physical pixels.
void initializeProcess();

// Directory containing the running executable.
std::filesystem::path executableDirectory();

// Detaches from the console. A console window opened just for this program
// (e.g. on double-click) closes; console output is lost from then on.
// Returns false where not supported.
bool detachConsole();

}  // namespace ts::platform
