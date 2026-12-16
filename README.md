# test-helper

Press a key combination: the program takes a screenshot, sends it to an AI model
together with your question, and prints the answer in the console.

Works on Windows, macOS 14+ and Linux (X11).

## 1. Build

**Windows:** double-click `build.bat`.

**macOS / Linux:** in a terminal inside the project folder run:

```sh
sh build.sh
```

The first build takes a couple of minutes because it downloads libraries.
The finished program appears in the `bin` folder.

> You need **CMake** and a C++ compiler. If they are missing, the script tells you what to install.
>
> - Windows: [CMake](https://cmake.org/download/) + [Visual Studio Build Tools](https://visualstudio.microsoft.com/visual-cpp-build-tools/) ("Desktop development with C++"), or MSYS2.
> - macOS: `xcode-select --install` and `brew install cmake`.
> - Ubuntu/Debian:
>   ```sh
>   sudo apt install cmake g++ libcurl4-openssl-dev libx11-dev libxrandr-dev libxtst-dev libxt-dev libxinerama-dev libx11-xcb-dev libxkbcommon-x11-dev libxkbfile-dev
>   ```

## 2. Configure

Open `bin/.env` in any text editor and fill it in:

| Setting | What to put there |
|---|---|
| `AI_BASE_URL` | API address, e.g. `https://api.openai.com/v1` |
| `AI_API_KEY` | your API key |
| `AI_MODEL` | a model that understands images, e.g. `gpt-4o-mini` |
| `AI_PROMPT` | what to ask about the screenshot |
| `AI_HOTKEY` | key combination, e.g. `Ctrl+Shift+S`, or `LShift+RShift` for both Shift keys |
| `SAVE_SCREENSHOTS` | `1` to save screenshots into `bin/screenshots` |

## 3. Run

Start `bin/test_helper` (on Windows `bin\test_helper.exe`). Press your key
combination, and a few seconds later the answer shows up in the program window.

- Pressed it again while waiting? The old request is cancelled and a new screenshot is sent.
- Quit with `Ctrl+C` or just close the window.
- The `bin` folder can be moved anywhere: everything the program needs is inside.

**macOS:** on first launch the system asks for **Accessibility** (keys) and
**Screen Recording** (screenshots) permissions. Grant both and restart the program.

## Troubleshooting

| Message | Fix |
|---|---|
| `cannot open config file` | `bin/.env` is missing: rebuild, or copy `.env.example` to `bin/.env` |
| `AI_... is missing or empty` | fill in that setting in `.env` |
| `invalid hotkey` | check `AI_HOTKEY`, example: `Ctrl+Shift+S` |
| `API error 401` | wrong `AI_API_KEY` |
| `API error 400/404` | wrong `AI_MODEL`, or the model does not understand images |
| `Failed to connect` | wrong `AI_BASE_URL` or no internet |

The key combination also reaches the active window. Pick one that does nothing
there: in editors, for example, `Ctrl+Shift+S` means "Save As". `LShift+RShift`
is a safe choice: almost no program reacts to both Shift keys.
