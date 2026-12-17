#include "app/assistant.hpp"

#include "capture/screen_capture.hpp"
#include "common/console.hpp"
#include "common/local_time.hpp"
#include "config/config.hpp"
#include "encoding/base64.hpp"
#include "encoding/png.hpp"
#include "overlay/overlay.hpp"

#include <chrono>
#include <format>
#include <fstream>
#include <system_error>
#include <utility>

namespace ts {
namespace {

std::string makeScreenshotFileName() {
    const std::tm t = localTimeNow();
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::system_clock::now().time_since_epoch())
                        .count() %
                    1000;
    return std::format("screenshot_{:04}{:02}{:02}_{:02}{:02}{:02}_{:03}.png", t.tm_year + 1900,
                       t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec, ms);
}

// Keeps the on-screen text off the screen while it is alive, so it does not
// end up in the screenshot. The text comes back right after.
class OverlaySuspension {
public:
    explicit OverlaySuspension(Overlay* overlay) : overlay_(overlay) {
        if (overlay_ != nullptr) {
            overlay_->suspend();
        }
    }
    ~OverlaySuspension() {
        if (overlay_ != nullptr) {
            overlay_->resume();
        }
    }

    OverlaySuspension(const OverlaySuspension&) = delete;
    OverlaySuspension& operator=(const OverlaySuspension&) = delete;

private:
    Overlay* overlay_;
};

// Takes the screenshot without the on-screen text. If `busyText` is set, it
// replaces the previous answer while the screen is still clear, so the old
// answer does not flash up in between.
Image captureScreen(Overlay* overlay, const std::string& busyText) {
    const OverlaySuspension suspension(overlay);
    Image screenshot = capture::capturePrimaryScreen();
    if (overlay != nullptr && !busyText.empty()) {
        overlay->show(busyText);
    }
    return screenshot;
}

}  // namespace

Assistant::Assistant(const Config& config, std::filesystem::path screenshotDir,
                     Overlay* overlay)
    : chat_(config.chat),
      prompt_(config.prompt),
      overlay_(overlay),
      busyText_(config.overlay ? config.overlay->busyText : std::string()) {
    if (config.saveScreenshots) {
        screenshotDir_ = std::move(screenshotDir);
    }
}

void Assistant::handleRequest(const CancellationToken& cancel) const {
    try {
        runRound(cancel);
    } catch (const OperationCancelled&) {
        console::warn("Request cancelled: a newer one replaced it.");
    } catch (const std::exception& e) {
        console::error("{}", e.what());
        if (overlay_ != nullptr) {
            overlay_->show(std::string("Error: ") + e.what());
        }
    }
}

void Assistant::runRound(const CancellationToken& cancel) const {
    // Until the answer arrives the screen shows the busy text, or the previous
    // answer if there is none; neither ends up in the screenshot.
    console::info("Capturing screen...");
    const Image screenshot = captureScreen(overlay_, busyText_);
    const std::vector<std::uint8_t> png = encodePng(screenshot);

    if (screenshotDir_) {
        saveScreenshot(png);
    }
    cancel.throwIfCancelled();

    console::info("Sending {}x{} screenshot ({} KB), waiting for the answer...",
                  screenshot.width, screenshot.height, png.size() / 1024);
    const std::string answer = chat_.askAboutImage(prompt_, encodeBase64(png), cancel);

    console::printAnswer(answer);
    if (overlay_ != nullptr) {
        overlay_->show(answer);
    }
}

// A failed save is only a warning: the request itself can still go ahead.
void Assistant::saveScreenshot(const std::vector<std::uint8_t>& png) const {
    std::error_code error;
    std::filesystem::create_directories(*screenshotDir_, error);
    const std::filesystem::path path = *screenshotDir_ / makeScreenshotFileName();

    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(png.data()), std::streamsize(png.size()));
    if (!file) {
        console::warn("Cannot save screenshot to {}", path.string());
        return;
    }
    console::info("Saved {}", path.string());
}

}  // namespace ts
