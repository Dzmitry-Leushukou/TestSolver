#pragma once

#include "ai/chat_client.hpp"
#include "hotkey/hotkey.hpp"
#include "overlay/overlay.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace ts {

// Application settings, read from a `.env` file. See `.env.example`.
struct Config {
    ChatSettings chat;     // AI_BASE_URL, AI_API_KEY, AI_MODEL
    std::string prompt;    // AI_PROMPT
    std::vector<Hotkey> hotkeys;       // AI_HOTKEY, at least one
    std::vector<Hotkey> retryHotkeys;  // AI_RETRY_HOTKEY, may be empty
    std::vector<Hotkey> exitHotkeys;   // EXIT_HOTKEY, may be empty
    bool saveScreenshots;  // SAVE_SCREENSHOTS
    bool hideConsole;      // HIDE_CONSOLE

    // OVERLAY_* settings; empty when OVERLAY=0 (answers go to the console only).
    std::optional<OverlaySettings> overlay;

    // OVERLAY_TOGGLE_HOTKEY: hide and show the answer on screen. May be empty.
    std::vector<Hotkey> overlayToggleHotkeys;

    // Loads and validates the file. Throws std::runtime_error naming the
    // missing or invalid setting.
    static Config load(const std::filesystem::path& envFile);
};

}  // namespace ts
