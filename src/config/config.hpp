#pragma once

#include "ai/chat_client.hpp"
#include "hotkey/hotkey.hpp"

#include <filesystem>
#include <string>

namespace ts {

// Application settings, read from a `.env` file. See `.env.example`.
struct Config {
    ChatSettings chat;     // AI_BASE_URL, AI_API_KEY, AI_MODEL
    std::string prompt;    // AI_PROMPT
    Hotkey hotkey;         // AI_HOTKEY
    bool saveScreenshots;  // SAVE_SCREENSHOTS

    // Loads and validates the file. Throws std::runtime_error naming the
    // missing or invalid setting.
    static Config load(const std::filesystem::path& envFile);
};

}  // namespace ts
