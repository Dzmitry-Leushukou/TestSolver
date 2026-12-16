#pragma once

#include "ai/chat_client.hpp"
#include "common/cancellation_token.hpp"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace th {

struct Config;

// One full round: screenshot -> PNG -> model -> answer printed to the console.
class Assistant {
public:
    // `screenshotDir` is used only when the config enables saving screenshots.
    Assistant(const Config& config, std::filesystem::path screenshotDir);

    // Runs one round. Never throws: failures and cancellation are reported
    // to the console, so the caller can keep serving hotkey presses.
    void handleRequest(const CancellationToken& cancel) const;

private:
    void runRound(const CancellationToken& cancel) const;
    void saveScreenshot(const std::vector<std::uint8_t>& png) const;

    ChatClient chat_;
    std::string prompt_;
    std::optional<std::filesystem::path> screenshotDir_;  // empty: do not save
};

}  // namespace th
