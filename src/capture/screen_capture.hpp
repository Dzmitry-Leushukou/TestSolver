#pragma once

#include "capture/image.hpp"

// One implementation per OS:
//   screen_capture_windows.cpp  GDI BitBlt
//   screen_capture_macos.mm     ScreenCaptureKit (macOS 14+)
//   screen_capture_x11.cpp      Xlib + XRandR
namespace th::capture {

// Captures the primary monitor at its native resolution.
// Throws std::runtime_error on failure.
Image capturePrimaryScreen();

}  // namespace th::capture
