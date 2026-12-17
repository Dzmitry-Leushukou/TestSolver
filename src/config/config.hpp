#pragma once

#include "ai/chat_client.hpp"
#include "hotkey/hotkey.hpp"
#include "overlay/overlay.hpp"

#include <filesystem>
#include <optional>
#include <string>

namespace ts {

// Application settings, read from a `.env` file. See `.env.example`.
struct Config {
    ChatSettings chat;     // AI_BASE_URL, AI_API_KEY, AI_MODEL
    std::string prompt;    // AI_PROMPT
    Hotkey hotkey;         // AI_HOTKEY
    bool saveScreenshots;  // SAVE_SCREENSHOTS
    bool hideConsole;      // HIDE_CONSOLE

    // OVERLAY_* settings; empty when OVERLAY=0 (answers go to the console only).
    std::optional<OverlaySettings> overlay;

    // OVERLAY_TOGGLE_HOTKEY: hides and shows the answer on screen. Optional.
    std::optional<Hotkey> overlayToggleHotkey;

    // Loads and validates the file. Throws std::runtime_error naming the
    // missing or invalid setting.
    static Config load(const std::filesystem::path& envFile);
};

}  // namespace ts
