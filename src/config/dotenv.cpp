#include "config/dotenv.hpp"

#include <format>
#include <fstream>
#include <stdexcept>
#include <string_view>

namespace th {
namespace {

std::string_view trim(std::string_view text) {
    constexpr std::string_view whitespace = " \t\r\n";
    const auto first = text.find_first_not_of(whitespace);
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(whitespace);
    return text.substr(first, last - first + 1);
}

std::string unescapeDoubleQuoted(std::string_view text) {
    std::string result;
    result.reserve(text.size());

    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] != '\\' || i + 1 == text.size()) {
            result += text[i];
            continue;
        }
        switch (const char next = text[++i]) {
            case 'n':  result += '\n'; break;
            case 't':  result += '\t'; break;
            case '"':  result += '"';  break;
            case '\\': result += '\\'; break;
            default:   result += '\\'; result += next; break;
        }
    }
    return result;
}

bool isQuotedWith(std::string_view text, char quote) {
    return text.size() >= 2 && text.front() == quote && text.back() == quote;
}

std::string parseValue(std::string_view raw) {
    const std::string_view value = trim(raw);
    if (isQuotedWith(value, '"')) {
        return unescapeDoubleQuoted(value.substr(1, value.size() - 2));
    }
    if (isQuotedWith(value, '\'')) {
        return std::string(value.substr(1, value.size() - 2));
    }
    return std::string(value);
}

}  // namespace

std::map<std::string, std::string> parseDotEnvFile(const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error(std::format("cannot open config file '{}'", path.string()));
    }

    std::map<std::string, std::string> values;
    std::string line;
    int lineNumber = 0;

    while (std::getline(file, line)) {
        ++lineNumber;
        std::string_view content = trim(line);

        // Editors like Notepad may prepend a UTF-8 byte order mark.
        if (lineNumber == 1 && content.starts_with("\xEF\xBB\xBF")) {
            content.remove_prefix(3);
        }

        if (content.empty() || content.front() == '#') {
            continue;
        }
        if (content.starts_with("export ")) {
            content = trim(content.substr(7));
        }

        const auto equals = content.find('=');
        const std::string_view key = trim(content.substr(0, equals));
        if (equals == std::string_view::npos || key.empty()) {
            throw std::runtime_error(
                std::format("{}:{}: expected KEY=VALUE", path.string(), lineNumber));
        }

        values[std::string(key)] = parseValue(content.substr(equals + 1));
    }

    return values;
}

}  // namespace th
