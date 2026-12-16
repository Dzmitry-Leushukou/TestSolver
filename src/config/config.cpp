#include "config/config.hpp"

#include "config/dotenv.hpp"

#include <format>
#include <map>
#include <stdexcept>

namespace th {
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

    std::runtime_error error(const std::string& key, const std::string& problem) const {
        return std::runtime_error(std::format("{}: {} {}", source_.string(), key, problem));
    }

private:
    const Values& values_;
    const std::filesystem::path& source_;
};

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
    };

    try {
        config.hotkey = parseHotkey(settings.required("AI_HOTKEY"));
    } catch (const std::invalid_argument& e) {
        throw settings.error("AI_HOTKEY", e.what());
    }

    return config;
}

}  // namespace th
