#include "capture/screen_capture.hpp"

#include <windows.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace ts::capture {
namespace {

// RAII owners for the GDI handles used below.
struct ScreenDcDeleter {
    void operator()(HDC dc) const { ReleaseDC(nullptr, dc); }
};
struct MemoryDcDeleter {
    void operator()(HDC dc) const { DeleteDC(dc); }
};
struct GdiObjectDeleter {
    void operator()(HGDIOBJ object) const { DeleteObject(object); }
};

using ScreenDc = std::unique_ptr<std::remove_pointer_t<HDC>, ScreenDcDeleter>;
using MemoryDc = std::unique_ptr<std::remove_pointer_t<HDC>, MemoryDcDeleter>;
using Bitmap = std::unique_ptr<std::remove_pointer_t<HBITMAP>, GdiObjectDeleter>;

void check(bool ok, const char* what) {
    if (!ok) {
        throw std::runtime_error(std::string("screen capture failed: ") + what);
    }
}

}  // namespace

Image capturePrimaryScreen() {
    // The primary monitor always starts at (0, 0) of the virtual screen.
    // The process is DPI-aware (see platform), so these are physical pixels.
    const int width = GetSystemMetrics(SM_CXSCREEN);
    const int height = GetSystemMetrics(SM_CYSCREEN);
    check(width > 0 && height > 0, "GetSystemMetrics");

    const ScreenDc screen(GetDC(nullptr));
    check(screen != nullptr, "GetDC");

    const MemoryDc memory(CreateCompatibleDC(screen.get()));
    check(memory != nullptr, "CreateCompatibleDC");

    const Bitmap bitmap(CreateCompatibleBitmap(screen.get(), width, height));
    check(bitmap != nullptr, "CreateCompatibleBitmap");

    const HGDIOBJ previous = SelectObject(memory.get(), bitmap.get());
    // CAPTUREBLT also grabs layered (semi-transparent) windows.
    const bool copied =
        BitBlt(memory.get(), 0, 0, width, height, screen.get(), 0, 0, SRCCOPY | CAPTUREBLT);
    SelectObject(memory.get(), previous);
    check(copied, "BitBlt");

    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;  // negative: rows top to bottom
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;

    Image image{width, height, std::vector<std::uint8_t>(std::size_t(width) * height * 4)};
    const int rows = GetDIBits(memory.get(), bitmap.get(), 0, height, image.rgba.data(), &info,
                               DIB_RGB_COLORS);
    check(rows == height, "GetDIBits");

    // GDI gives BGRA with an undefined alpha byte; convert to opaque RGBA.
    for (std::size_t i = 0; i < image.rgba.size(); i += 4) {
        std::swap(image.rgba[i], image.rgba[i + 2]);
        image.rgba[i + 3] = 0xFF;
    }
    return image;
}

}  // namespace ts::capture
