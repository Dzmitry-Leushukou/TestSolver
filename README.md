# TestSolver

Press a key combination: the program takes a screenshot, sends it to an AI model
together with your question, and shows the answer as text on top of the screen
(and in the console).

Works on Windows, macOS 14+ and Linux (X11).

## 1. Build

**Windows:** double-click `build.bat`.

**macOS / Linux:** in a terminal inside the project folder run:

```sh
sh build.sh
```

The first build takes a couple of minutes because it downloads libraries.
The finished program appears in the `bin` folder, next to `HotkeyFinder`, a
helper that shows the text of any key combination (see [Hotkeys](#hotkeys)).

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
| `AI_HOTKEY` | key combination, e.g. `Ctrl+Shift+S`, `LShift+RShift` or `Mouse4`; several separated by commas (see [Hotkeys](#hotkeys)) |
| `AI_RETRY_HOTKEY` | key that sends the last screenshot again without taking a new one, e.g. after an error; same syntax as `AI_HOTKEY` (optional) |
| `EXIT_HOTKEY` | key that closes the program; same syntax as `AI_HOTKEY` (optional) |
| `SAVE_SCREENSHOTS` | `1` to save screenshots into `bin/screenshots` |
| `HIDE_CONSOLE` | `1` to close the console window after start (Windows); the program keeps running in the background, errors show only on screen |

On-screen answer (Windows only for now; on macOS/Linux answers go to the console):

| Setting | What to put there | Default |
|---|---|---|
| `OVERLAY` | `1` to show answers on screen, `0` for console only | `1` |
| `OVERLAY_POSITION` | `top-left`, `top`, `top-right`, `left`, `center`, `right`, `bottom-left`, `bottom`, `bottom-right`, or pixels `x,y` | `top-right` |
| `OVERLAY_COLOR` | text color, hex `#RRGGBB` | `#FFFFFF` |
| `OVERLAY_OUTLINE_COLOR` | outline color around the letters, hex `#RRGGBB` | `#000000` |
| `OVERLAY_OUTLINE_WIDTH` | outline thickness in pixels, `0` = no outline; empty picks it from the font size | empty |
| `OVERLAY_OPACITY` | opacity in percent, `1`-`100` | `100` |
| `OVERLAY_FONT_SIZE` | font size in pixels | `48` |
| `OVERLAY_BUSY_TEXT` | text shown while the screenshot is being processed; empty keeps the previous answer instead | empty |
| `OVERLAY_TOGGLE_HOTKEY` | key that hides the answer and shows it again, same syntax as `AI_HOTKEY` (commas for several) | none |

The answer is plain text with no window frame: clicks go through it and it never
takes focus, so it also works over fullscreen Chrome. Long answers wrap at half
the screen width.

The answer stays on screen until the next one arrives. While the next one is
being prepared, the screen shows `OVERLAY_BUSY_TEXT`, or the previous answer if
that setting is empty. For the moment of the screenshot all text is taken off the
screen, so it never ends up in what the model sees. Errors show up the same way,
as `Error: ...`. `OVERLAY_TOGGLE_HOTKEY` hides it and
shows it again; a new answer always appears, even if the old one was hidden.

It does not show over games in exclusive fullscreen mode.

## Hotkeys

A hotkey is up to one **key or mouse button**, plus any number of **modifiers**,
joined with `+`. Case and spaces don't matter: `ctrl + shift + s` works too.

**Don't want to type it?** Run `bin/HotkeyFinder` (on Windows `bin\HotkeyFinder.exe`)
and press the combination in any window. It prints the text to put into `.env`,
or why that combination can't be used. Where it matters, it also shows the
variant for the exact keys you pressed, e.g. `LCtrl+F8` next to `Ctrl+F8`.
Close its window to quit.

**Modifiers**

| Name | Also accepted | Left / right only |
|---|---|---|
| `Ctrl` | `Control` | `LCtrl`, `RCtrl` |
| `Shift` | | `LShift`, `RShift` |
| `Alt` | `Option` | `LAlt`, `RAlt` |
| `Win` | `Cmd`, `Command`, `Meta`, `Super` | `LWin`, `RWin` |

`Shift` means either Shift key; `LShift` means only the left one. `Left`/`Right`
work as prefixes too: `LeftShift`, `RightAlt`. The modifiers must match exactly:
`Ctrl+S` does not fire while Shift is also held.

**Keys**

| Group | Names |
|---|---|
| Letters | `A` - `Z` |
| Digits | `0` - `9` (top row) |
| Function keys | `F1` - `F24` |
| Basic | `Space`, `Enter`, `Tab`, `Escape` (or `Esc`), `Backspace`, `CapsLock` |
| Punctuation | `Backquote`, `Minus`, `Equals`, `OpenBracket`, `CloseBracket`, `Backslash`, `Semicolon`, `Quote`, `Comma`, `Period`, `Slash` |
| Navigation | `Insert`, `Delete`, `Home`, `End`, `PageUp`, `PageDown`, `Up`, `Down`, `Left`, `Right` |
| System | `PrintScreen`, `ScrollLock`, `Pause`, `Menu` |
| Numpad | `NumLock`, `Num0` - `Num9`, `NumDivide`, `NumMultiply`, `NumSubtract`, `NumAdd`, `NumEnter`, `NumDecimal` |
| Media | `MediaPlay`, `MediaStop`, `MediaPrevious`, `MediaNext`, `VolumeMute`, `VolumeUp`, `VolumeDown` |

Keys are matched by their physical position, so any keyboard layout works.

**Mouse buttons**

| Name | Button |
|---|---|
| `Mouse1` | left |
| `Mouse2` | right |
| `Mouse3` | middle (wheel click) |
| `Mouse4` | side button, usually "back" |
| `Mouse5` | side button, usually "forward" |

Mice with more than 5 buttons: Windows itself only knows these 5. Map the extra
button to a key such as `F13`-`F24` in the mouse's own software, then use that key.

**Rules**

- Any key may be used alone, e.g. `Q`. A bare letter fires whenever you type it,
  and the key still reaches the active window. Only `Mouse1` and `Mouse2` need a
  modifier, as they would fire on every click.
- A hotkey may consist of modifiers only: `LAlt`, `RCtrl`, `LShift+RShift`,
  `Ctrl+Alt`. It fires when the modifiers are pressed, and not if any other
  modifier is held.
- One key or mouse button at most: `Ctrl+S+D` is not allowed.

Examples: `Ctrl+Shift+S`, `LShift+RShift`, `Alt+Q`, `Q`, `F8`, `Mouse4`, `Ctrl+Mouse5`, `RAlt+Space`.

**Several hotkeys for one action**

List them separated by commas; any of them works:

```
AI_HOTKEY=LShift+RShift, Mouse4
OVERLAY_TOGGLE_HOTKEY=Mouse5, F9
```

The same hotkey can't be listed twice, and can't be used for two different actions. Hotkeys that
would fire together count as the same: `Alt` and `LAlt` clash, because pressing the left Alt
matches both.

## 3. Run

Start `bin/TestSolver` (on Windows `bin\TestSolver.exe`). Press your key
combination, and a few seconds later the answer shows up on the screen and in the
program window.

To use another settings file, pass it as an argument: `TestSolver.exe path\to\my.env`.

- Pressed it again while waiting? The old request is cancelled and a new screenshot is sent.
- Got an error (`Error: ...` on screen) or a bad answer? Press `AI_RETRY_HOTKEY`:
  the same screenshot is sent again, even if the screen has changed since.
- Quit with `Ctrl+C` or just close the window. With `HIDE_CONSOLE=1` there is no
  window: set `EXIT_HOTKEY` or end `TestSolver.exe` in Task Manager.
- The `bin` folder can be moved anywhere: everything the program needs is inside.

**macOS:** on first launch the system asks for **Accessibility** (keys) and
**Screen Recording** (screenshots) permissions. Grant both and restart the program.

## Troubleshooting

| Message | Fix |
|---|---|
| `cannot open config file` | `bin/.env` is missing: rebuild, or copy `.env.example` to `bin/.env` |
| `AI_... is missing or empty` | fill in that setting in `.env` |
| `invalid hotkey` | check `AI_HOTKEY`, `EXIT_HOTKEY` or `OVERLAY_TOGGLE_HOTKEY`, example: `Ctrl+Shift+S` |
| `is listed twice` | remove the repeated hotkey from the list |
| `is also in ...` | each hotkey can do only one thing: use different ones for asking, retrying and hiding the answer |
| `empty entry between commas` | remove the extra comma |
| `OVERLAY_...` errors | fix that value, allowed ones are in [Configure](#2-configure) |
| `API error 401` | wrong `AI_API_KEY` |
| `API error 400/404` | wrong `AI_MODEL`, or the model does not understand images |
| `Failed to connect` | wrong `AI_BASE_URL` or no internet |

The hotkey also reaches the active window. Pick one that does nothing there:
in editors, for example, `Ctrl+Shift+S` means "Save As", and in browsers `Mouse4`
means "Back". `LShift+RShift` is a safe choice: almost no program reacts to both
Shift keys.
