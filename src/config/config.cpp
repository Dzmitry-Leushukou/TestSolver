#include "config/config.hpp"

#include "config/dotenv.hpp"

#include <charconv>
#include <format>
#include <initializer_list>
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
        .outlineWidth = settings.optional("OVERLAY_OUTLINE_WIDTH").empty()
                            ? defaults.outlineWidth
                            : settings.integer("OVERLAY_OUTLINE_WIDTH", 0, 0, 50),
        .busyText = settings.optional("OVERLAY_BUSY_TEXT"),
    };
}

struct HotkeySetting {
    const char* key;
    const std::vector<Hotkey>* hotkeys;
};

// One hotkey, one action: the same hotkey in two settings is an error.
void checkNoSharedHotkeys(const SettingsReader& settings,
                          std::initializer_list<HotkeySetting> list) {
    for (auto first = list.begin(); first != list.end(); ++first) {
        for (auto second = first + 1; second != list.end(); ++second) {
            for (const Hotkey& a : *first->hotkeys) {
                for (const Hotkey& b : *second->hotkeys) {
                    if (hotkeysOverlap(a, b)) {
                        throw settings.error(
                            second->key,
                            std::format("'{}' overlaps '{}' in {}; one key, one action", b.text,
                                        a.text, first->key));
                    }
                }
            }
        }
    }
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
        .hotkeys = {},
        .retryHotkeys = {},
        .exitHotkeys = {},
        .saveScreenshots = settings.flag("SAVE_SCREENSHOTS", false),
        .hideConsole = settings.flag("HIDE_CONSOLE", false),
        .overlay = std::nullopt,
        .overlayToggleHotkeys = {},
    };

    config.hotkeys = settings.parsed("AI_HOTKEY", std::vector<Hotkey>{}, parseHotkeyList);
    if (config.hotkeys.empty()) {
        throw settings.error("AI_HOTKEY", "is missing or empty");
    }
    config.retryHotkeys =
        settings.parsed("AI_RETRY_HOTKEY", std::vector<Hotkey>{}, parseHotkeyList);
    config.exitHotkeys = settings.parsed("EXIT_HOTKEY", std::vector<Hotkey>{}, parseHotkeyList);

    if (settings.flag("OVERLAY", true)) {
        config.overlay = loadOverlaySettings(settings);
        config.overlayToggleHotkeys =
            settings.parsed("OVERLAY_TOGGLE_HOTKEY", std::vector<Hotkey>{}, parseHotkeyList);
    }

    checkNoSharedHotkeys(settings, {{"AI_HOTKEY", &config.hotkeys},
                                    {"AI_RETRY_HOTKEY", &config.retryHotkeys},
                                    {"EXIT_HOTKEY", &config.exitHotkeys},
                                    {"OVERLAY_TOGGLE_HOTKEY", &config.overlayToggleHotkeys}});

    return config;
}

}  // namespace ts
