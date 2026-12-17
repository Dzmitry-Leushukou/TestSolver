// TestSolver: press a global hotkey -> the primary screen is captured and sent
// with a prompt to an OpenAI-compatible vision model -> the answer is printed.
//
// Usage: TestSolver [path/to/.env]
//        Without an argument, `.env` next to the executable is used.

#include "app/assistant.hpp"
#include "app/request_worker.hpp"
#include "common/console.hpp"
#include "config/config.hpp"
#include "hotkey/hotkey_listener.hpp"
#include "overlay/overlay.hpp"
#include "platform/platform.hpp"

#include <exception>
#include <filesystem>
#include <memory>

namespace {

int run(int argc, char* argv[]) {
    ts::platform::initializeProcess();

    const std::filesystem::path appDir = ts::platform::executableDirectory();
    const std::filesystem::path envFile =
        argc > 1 ? std::filesystem::path(argv[1]) : appDir / ".env";

    const ts::Config config = ts::Config::load(envFile);

    std::unique_ptr<ts::Overlay> overlay;
    if (config.overlay) {
        overlay = ts::createOverlay(*config.overlay);
        if (!overlay) {
            ts::console::warn("On-screen answers are not supported on this OS yet: "
                              "answers go to the console only.");
        }
    }

    const ts::Assistant assistant(config, appDir / "screenshots", overlay.get());

    // Work happens off the hook thread so key presses are never delayed.
    ts::RequestWorker worker([&assistant](const ts::CancellationToken& cancel) {
        assistant.handleRequest(cancel);
    });
    ts::HotkeyListener listener(config.hotkey, [&worker] { worker.trigger(); });

    ts::console::info("Model: {} at {}", config.chat.model, config.chat.baseUrl);
    ts::console::info("Ready. Press {} to ask, Ctrl+C to quit.", config.hotkey.text);

    listener.run();  // blocks until the process is terminated
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        return run(argc, argv);
    } catch (const std::exception& e) {
        ts::console::error("{}", e.what());
        return 1;
    }
}
