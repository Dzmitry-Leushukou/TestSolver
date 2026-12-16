// test-helper: press a global hotkey -> the primary screen is captured and sent
// with a prompt to an OpenAI-compatible vision model -> the answer is printed.
//
// Usage: test_helper [path/to/.env]
//        Without an argument, `.env` next to the executable is used.

#include "app/assistant.hpp"
#include "app/request_worker.hpp"
#include "common/console.hpp"
#include "config/config.hpp"
#include "hotkey/hotkey_listener.hpp"
#include "platform/platform.hpp"

#include <exception>
#include <filesystem>

namespace {

int run(int argc, char* argv[]) {
    th::platform::initializeProcess();

    const std::filesystem::path appDir = th::platform::executableDirectory();
    const std::filesystem::path envFile =
        argc > 1 ? std::filesystem::path(argv[1]) : appDir / ".env";

    const th::Config config = th::Config::load(envFile);
    const th::Assistant assistant(config, appDir / "screenshots");

    // Work happens off the hook thread so key presses are never delayed.
    th::RequestWorker worker([&assistant](const th::CancellationToken& cancel) {
        assistant.handleRequest(cancel);
    });
    th::HotkeyListener listener(config.hotkey, [&worker] { worker.trigger(); });

    th::console::info("Model: {} at {}", config.chat.model, config.chat.baseUrl);
    th::console::info("Ready. Press {} to ask, Ctrl+C to quit.", config.hotkey.text);

    listener.run();  // blocks until the process is terminated
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        return run(argc, argv);
    } catch (const std::exception& e) {
        th::console::error("{}", e.what());
        return 1;
    }
}
