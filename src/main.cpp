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

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <memory>
#include <utility>
#include <vector>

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

    ts::Assistant assistant(config, appDir / "screenshots", overlay.get());

    // Work happens off the hook thread so key presses are never delayed.
    // A new press, ask or retry, cancels the request still running.
    ts::RequestWorker worker;
    const auto ask = [&] {
        worker.submit([&](const ts::CancellationToken& cancel) { assistant.ask(cancel); });
    };
    const auto retry = [&] {
        worker.submit([&](const ts::CancellationToken& cancel) { assistant.retry(cancel); });
    };

    std::vector<ts::HotkeyBinding> bindings;
    for (const ts::Hotkey& hotkey : config.hotkeys) {
        bindings.push_back({hotkey, ask});
    }
    for (const ts::Hotkey& hotkey : config.retryHotkeys) {
        bindings.push_back({hotkey, retry});
    }
    for (const ts::Hotkey& hotkey : config.exitHotkeys) {
        bindings.push_back({hotkey, [] { std::_Exit(0); }});
    }
    if (overlay) {
        for (const ts::Hotkey& hotkey : config.overlayToggleHotkeys) {
            bindings.push_back({hotkey, [&overlay] { overlay->toggle(); }});
        }
    }
    ts::HotkeyListener listener(std::move(bindings));

    ts::console::info("Model: {} at {}", config.chat.model, config.chat.baseUrl);
    ts::console::info("Ready. Press {} to ask, Ctrl+C to quit.",
                      ts::describeHotkeys(config.hotkeys));
    if (!config.retryHotkeys.empty()) {
        ts::console::info("Press {} to send the last screenshot again.",
                          ts::describeHotkeys(config.retryHotkeys));
    }
    if (!config.exitHotkeys.empty()) {
        ts::console::info("Press {} to quit.", ts::describeHotkeys(config.exitHotkeys));
    }
    if (overlay && !config.overlayToggleHotkeys.empty()) {
        ts::console::info("Press {} to hide or show the answer.",
                          ts::describeHotkeys(config.overlayToggleHotkeys));
    }

    if (config.hideConsole && !ts::platform::detachConsole()) {
        ts::console::warn("HIDE_CONSOLE is not supported on this OS, the console stays.");
    }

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
