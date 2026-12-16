#include "capture/screen_capture.hpp"

#import <CoreGraphics/CoreGraphics.h>
#import <Foundation/Foundation.h>
#import <ScreenCaptureKit/ScreenCaptureKit.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

// Requires macOS 14+ (SCScreenshotManager) and the Screen Recording permission:
// System Settings > Privacy & Security > Screen Recording.

namespace th::capture {
namespace {

[[noreturn]] void fail(const std::string& what, NSError* error) {
    std::string message = "screen capture failed: " + what;
    if (error != nil) {
        message += ": ";
        message += error.localizedDescription.UTF8String;
    }
    throw std::runtime_error(message);
}

// ScreenCaptureKit is callback-based; these helpers wait for the answer.
// They must not run on the main thread, which delivers nothing while blocked.

SCDisplay* findMainDisplay() {
    __block SCShareableContent* content = nil;
    __block NSError* error = nil;
    dispatch_semaphore_t done = dispatch_semaphore_create(0);

    [SCShareableContent getShareableContentWithCompletionHandler:^(SCShareableContent* result,
                                                                   NSError* failure) {
      content = result;
      error = failure;
      dispatch_semaphore_signal(done);
    }];
    dispatch_semaphore_wait(done, DISPATCH_TIME_FOREVER);

    if (content == nil) {
        fail("no access to the screen (grant Screen Recording permission)", error);
    }

    const CGDirectDisplayID mainId = CGMainDisplayID();
    for (SCDisplay* display in content.displays) {
        if (display.displayID == mainId) {
            return display;
        }
    }
    fail("main display not found", nil);
}

CGImageRef captureDisplay(SCDisplay* display) {
    SCContentFilter* filter = [[SCContentFilter alloc] initWithDisplay:display
                                                      excludingWindows:@[]];

    // Ask for physical pixels, not points, so Retina screens keep full detail.
    SCStreamConfiguration* config = [[SCStreamConfiguration alloc] init];
    CGDisplayModeRef mode = CGDisplayCopyDisplayMode(display.displayID);
    config.width = CGDisplayModeGetPixelWidth(mode);
    config.height = CGDisplayModeGetPixelHeight(mode);
    CGDisplayModeRelease(mode);
    config.showsCursor = NO;

    __block CGImageRef image = nullptr;
    __block NSError* error = nil;
    dispatch_semaphore_t done = dispatch_semaphore_create(0);

    [SCScreenshotManager captureImageWithFilter:filter
                                  configuration:config
                              completionHandler:^(CGImageRef result, NSError* failure) {
                                if (result != nullptr) {
                                    image = CGImageRetain(result);
                                }
                                error = failure;
                                dispatch_semaphore_signal(done);
                              }];
    dispatch_semaphore_wait(done, DISPATCH_TIME_FOREVER);

    if (image == nullptr) {
        fail("SCScreenshotManager", error);
    }
    return image;
}

Image toRgba(CGImageRef source) {
    const auto width = static_cast<int>(CGImageGetWidth(source));
    const auto height = static_cast<int>(CGImageGetHeight(source));
    Image image{width, height, std::vector<std::uint8_t>(std::size_t(width) * height * 4)};

    // Draw into a bitmap with the exact byte layout we want: R, G, B, A.
    CGColorSpaceRef colorSpace = CGColorSpaceCreateDeviceRGB();
    CGContextRef context =
        CGBitmapContextCreate(image.rgba.data(), width, height, 8, std::size_t(width) * 4,
                              colorSpace, kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big);
    CGColorSpaceRelease(colorSpace);
    if (context == nullptr) {
        fail("CGBitmapContextCreate", nil);
    }

    CGContextDrawImage(context, CGRectMake(0, 0, width, height), source);
    CGContextRelease(context);
    return image;
}

}  // namespace

Image capturePrimaryScreen() {
    @autoreleasepool {
        // Released even if the conversion below throws.
        const std::unique_ptr<CGImage, decltype(&CGImageRelease)> shot(
            captureDisplay(findMainDisplay()), &CGImageRelease);
        return toRgba(shot.get());
    }
}

}  // namespace th::capture
