#include "config/config.hpp"

#include "config/dotenv.hpp"

#include <charconv>
#include <format>
#include <map>
#include <stdexcept>
#include <system_error>

namespace ts {
namespace {

using Values = std::map<std::string, std::string>;

class SettingsReader {
public:
    SettingsReader(const Values& values, const std::filesystem::path& source)
        : values_(values), source_(source) {}

    std::string required(const std::string& key) const {
        const auto it = values_.find(key);
        if (it == values_.end() || it->second.empty()) {
            throw error(key, "is missing or empty");
        }
        return it->second;
    }

    std::string optional(const std::string& key, const std::string& fallback = {}) const {
        const auto it = values_.find(key);
        return it == values_.end() ? fallback : it->second;
    }

    bool flag(const std::string& key, bool fallback) const {
        const std::string value = optional(key);
        if (value.empty()) {
            return fallback;
        }
        if (value == "1" || value == "true" || value == "yes" || value == "on") {
            return true;
        }
        if (value == "0" || value == "false" || value == "no" || value == "off") {
            return false;
        }
        throw error(key, std::format("must be 0 or 1, got '{}'", value));
    }

    int integer(const std::string& key, int fallback, int min, int max) const {
        const std::string value = optional(key);
        if (value.empty()) {
            return fallback;
        }
        int number = 0;
        const auto [end, failure] =
            std::from_chars(value.data(), value.data() + value.size(), number);
        if (failure != std::errc{} || end != value.data() + value.size() || number < min ||
            number > max) {
            throw error(key, std::format("must be a whole number {}-{}, got '{}'", min, max, value));
        }
        return number;
    }

    // Reads a value with `parse`, which throws std::invalid_argument on bad input.
    template <typename T, typename Parser>
    T parsed(const std::string& key, T fallback, Parser parse) const {
        const std::string value = optional(key);
        if (value.empty()) {
            return fallback;
        }
        try {
            return parse(value);
        } catch (const std::invalid_argument& e) {
            throw error(key, e.what());
        }
    }

    std::runtime_error error(const std::string& key, const std::string& problem) const {
        return std::runtime_error(std::format("{}: {} {}", source_.string(), key, problem));
    }

private:
    const Values& values_;
    const std::filesystem::path& source_;
};

OverlaySettings loadOverlaySettings(const SettingsReader& settings) {
    const OverlaySettings defaults;
    return OverlaySettings{
        .position = settings.parsed("OVERLAY_POSITION", defaults.position, parseOverlayPosition),
        .textColor = settings.parsed("OVERLAY_COLOR", defaults.textColor, parseColor),
        .outlineColor = settings.parsed("OVERLAY_OUTLINE_COLOR", defaults.outlineColor, parseColor),
        .opacityPercent = settings.integer("OVERLAY_OPACITY", defaults.opacityPercent, 1, 100),
        .fontSize = settings.integer("OVERLAY_FONT_SIZE", defaults.fontSize, 8, 400),
    };
}

}  // namespace

Config Config::load(const std::filesystem::path& envFile) {
    const Values values = parseDotEnvFile(envFile);
    const SettingsReader settings(values, envFile);

    Config config{
        .chat =
            {
                .baseUrl = settings.required("AI_BASE_URL"),
                .apiKey = settings.optional("AI_API_KEY"),
                .model = settings.required("AI_MODEL"),
            },
        .prompt = settings.required("AI_PROMPT"),
        .hotkey = {},
        .saveScreenshots = settings.flag("SAVE_SCREENSHOTS", false),
        .hideConsole = settings.flag("HIDE_CONSOLE", false),
        .overlay = std::nullopt,
        .overlayToggleHotkey = std::nullopt,
    };

    config.hotkey = settings.parsed("AI_HOTKEY", Hotkey{}, parseHotkey);
    if (config.hotkey.text.empty()) {
        throw settings.error("AI_HOTKEY", "is missing or empty");
    }

    if (settings.flag("OVERLAY", true)) {
        config.overlay = loadOverlaySettings(settings);

        const std::string toggle = settings.optional("OVERLAY_TOGGLE_HOTKEY");
        if (!toggle.empty()) {
            config.overlayToggleHotkey =
                settings.parsed("OVERLAY_TOGGLE_HOTKEY", Hotkey{}, parseHotkey);
            if (config.overlayToggleHotkey->text == config.hotkey.text) {
                throw settings.error("OVERLAY_TOGGLE_HOTKEY", "must differ from AI_HOTKEY");
            }
        }
    }

    return config;
}

}  // namespace ts
