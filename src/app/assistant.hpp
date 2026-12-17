#pragma once

#include "ai/chat_client.hpp"
#include "common/cancellation_token.hpp"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace ts {

struct Config;
class Overlay;

// One full round: screenshot -> PNG -> model -> answer printed to the console
// and, if an overlay is given, shown on top of the screen.
class Assistant {
public:
    // `screenshotDir` is used only when the config enables saving screenshots.
    // `overlay` may be null; it must outlive the Assistant.
    Assistant(const Config& config, std::filesystem::path screenshotDir, Overlay* overlay);

    // Runs one round. Never throws: failures and cancellation are reported
    // to the console, so the caller can keep serving hotkey presses.
    void handleRequest(const CancellationToken& cancel) const;

private:
    void runRound(const CancellationToken& cancel) const;
    void saveScreenshot(const std::vector<std::uint8_t>& png) const;

    ChatClient chat_;
    std::string prompt_;
    std::optional<std::filesystem::path> screenshotDir_;  // empty: do not save
    Overlay* overlay_;                                    // may be null
    std::string busyText_;  // shown while waiting; empty: keep the previous answer
};

}  // namespace ts
