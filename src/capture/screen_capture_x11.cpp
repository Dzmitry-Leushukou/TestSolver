#include "capture/screen_capture.hpp"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/Xrandr.h>

#include <bit>
#include <memory>
#include <optional>
#include <stdexcept>
#include <vector>

namespace th::capture {
namespace {

struct DisplayCloser {
    void operator()(Display* display) const { XCloseDisplay(display); }
};
struct ImageDestroyer {
    void operator()(XImage* image) const { XDestroyImage(image); }
};
struct ResourcesFreer {
    void operator()(XRRScreenResources* resources) const { XRRFreeScreenResources(resources); }
};
struct OutputInfoFreer {
    void operator()(XRROutputInfo* info) const { XRRFreeOutputInfo(info); }
};
struct CrtcInfoFreer {
    void operator()(XRRCrtcInfo* info) const { XRRFreeCrtcInfo(info); }
};

using DisplayPtr = std::unique_ptr<Display, DisplayCloser>;
using XImagePtr = std::unique_ptr<XImage, ImageDestroyer>;
using ResourcesPtr = std::unique_ptr<XRRScreenResources, ResourcesFreer>;
using OutputInfoPtr = std::unique_ptr<XRROutputInfo, OutputInfoFreer>;
using CrtcInfoPtr = std::unique_ptr<XRRCrtcInfo, CrtcInfoFreer>;

struct Rect {
    int x = 0;
    int y = 0;
    unsigned width = 0;
    unsigned height = 0;
};

std::optional<Rect> crtcRect(Display* display, XRRScreenResources* resources, RRCrtc crtc) {
    const CrtcInfoPtr info(XRRGetCrtcInfo(display, resources, crtc));
    if (!info || info->width == 0 || info->height == 0) {
        return std::nullopt;
    }
    return Rect{info->x, info->y, info->width, info->height};
}

// The primary monitor's area inside the root window. Falls back to the first
// active monitor when no primary is set, and to the whole root otherwise.
Rect primaryMonitorRect(Display* display, Window root) {
    const Rect wholeRoot{0, 0, static_cast<unsigned>(DisplayWidth(display, DefaultScreen(display))),
                         static_cast<unsigned>(DisplayHeight(display, DefaultScreen(display)))};

    int eventBase = 0;
    int errorBase = 0;
    if (!XRRQueryExtension(display, &eventBase, &errorBase)) {
        return wholeRoot;
    }

    const ResourcesPtr resources(XRRGetScreenResourcesCurrent(display, root));
    if (!resources) {
        return wholeRoot;
    }

    if (const RROutput primary = XRRGetOutputPrimary(display, root); primary != None) {
        const OutputInfoPtr output(XRRGetOutputInfo(display, resources.get(), primary));
        if (output && output->crtc != None) {
            if (auto rect = crtcRect(display, resources.get(), output->crtc)) {
                return *rect;
            }
        }
    }

    for (int i = 0; i < resources->ncrtc; ++i) {
        if (auto rect = crtcRect(display, resources.get(), resources->crtcs[i])) {
            return *rect;
        }
    }
    return wholeRoot;
}

// Extracts one colour channel described by `mask` and scales it to 0..255.
std::uint8_t channel(unsigned long pixel, unsigned long mask) {
    if (mask == 0) {
        return 0;
    }
    const int shift = std::countr_zero(mask);
    const unsigned long maxValue = mask >> shift;
    return static_cast<std::uint8_t>(((pixel & mask) >> shift) * 255 / maxValue);
}

}  // namespace

Image capturePrimaryScreen() {
    const DisplayPtr display(XOpenDisplay(nullptr));
    if (!display) {
        throw std::runtime_error("screen capture failed: cannot open X display");
    }

    const Window root = DefaultRootWindow(display.get());
    const Rect area = primaryMonitorRect(display.get(), root);

    const XImagePtr shot(
        XGetImage(display.get(), root, area.x, area.y, area.width, area.height, AllPlanes, ZPixmap));
    if (!shot) {
        throw std::runtime_error("screen capture failed: XGetImage");
    }

    Image image{static_cast<int>(area.width), static_cast<int>(area.height),
                std::vector<std::uint8_t>(std::size_t(area.width) * area.height * 4)};

    std::uint8_t* out = image.rgba.data();
    for (int y = 0; y < image.height; ++y) {
        for (int x = 0; x < image.width; ++x) {
            const unsigned long pixel = XGetPixel(shot.get(), x, y);
            *out++ = channel(pixel, shot->red_mask);
            *out++ = channel(pixel, shot->green_mask);
            *out++ = channel(pixel, shot->blue_mask);
            *out++ = 0xFF;
        }
    }
    return image;
}

}  // namespace th::capture
