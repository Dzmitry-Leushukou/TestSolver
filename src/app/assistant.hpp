#pragma once

#include "ai/chat_client.hpp"
#include "common/cancellation_token.hpp"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace ts {

struct Config;
class Overlay;

// One round: screenshot -> PNG -> model -> answer printed to the console
// and, if an overlay is given, shown on top of the screen.
//
// Not thread-safe: call ask() and retry() from one thread (the RequestWorker).
class Assistant {
public:
    // `screenshotDir` is used only when the config enables saving screenshots.
    // `overlay` may be null; it must outlive the Assistant.
    Assistant(const Config& config, std::filesystem::path screenshotDir, Overlay* overlay);

    // Takes a new screenshot and asks the model about it.
    void ask(const CancellationToken& cancel);

    // Sends the last screenshot again, e.g. after an error.
    void retry(const CancellationToken& cancel);

    // Neither method throws: failures and cancellation are reported to the
    // console and the overlay, so the caller can keep serving hotkey presses.

private:
    struct Screenshot {
        std::vector<std::uint8_t> png;
        int width = 0;
        int height = 0;
    };

    void reportFailures(const std::function<void()>& round) const;
    void send(const Screenshot& screenshot, const CancellationToken& cancel) const;
    void saveScreenshot(const std::vector<std::uint8_t>& png) const;

    ChatClient chat_;
    std::string prompt_;
    std::optional<std::filesystem::path> screenshotDir_;  // empty: do not save
    Overlay* overlay_;                                    // may be null
    std::string busyText_;  // shown while waiting; empty: keep the previous answer
    std::optional<Screenshot> lastScreenshot_;  // for retry()
};

}  // namespace ts
