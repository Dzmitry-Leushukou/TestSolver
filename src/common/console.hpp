#pragma once

#include <format>
#include <string_view>
#include <utility>

// Thread-safe console output. Status lines are prefixed with time and level.
namespace th::console {

void writeLine(std::string_view level, std::string_view message);

// Prints a model answer framed by separator lines.
void printAnswer(std::string_view answer);

template <typename... Args>
void info(std::format_string<Args...> format, Args&&... args) {
    writeLine("INFO", std::format(format, std::forward<Args>(args)...));
}

template <typename... Args>
void warn(std::format_string<Args...> format, Args&&... args) {
    writeLine("WARN", std::format(format, std::forward<Args>(args)...));
}

template <typename... Args>
void error(std::format_string<Args...> format, Args&&... args) {
    writeLine("ERROR", std::format(format, std::forward<Args>(args)...));
}

}  // namespace th::console
