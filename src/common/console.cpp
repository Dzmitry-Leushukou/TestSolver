#include "common/console.hpp"

#include "common/local_time.hpp"

#include <iostream>
#include <mutex>
#include <string>

namespace ts::console {
namespace {

std::mutex outputMutex;

std::string currentTime() {
    const std::tm local = localTimeNow();
    return std::format("{:02}:{:02}:{:02}", local.tm_hour, local.tm_min, local.tm_sec);
}

}  // namespace

void writeLine(std::string_view level, std::string_view message) {
    const std::string line = std::format("[{}] {:<5} {}\n", currentTime(), level, message);

    const std::scoped_lock lock(outputMutex);
    std::cout << line << std::flush;
}

void printAnswer(std::string_view answer) {
    constexpr std::string_view separator =
        "------------------------------------------------------------\n";

    const std::scoped_lock lock(outputMutex);
    std::cout << '\n' << separator << answer << '\n' << separator << '\n' << std::flush;
}

}  // namespace ts::console
