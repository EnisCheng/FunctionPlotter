# Function Plotter 1.0.0

[简体中文](README.md) | **English**

A Windows desktop function and implicit-equation plotter built with **C++17 + SFML 3.1**. The light theme uses pale blue and white; the dark theme uses deep blue and charcoal. Either theme can be recolored from a single accent color.

[GitHub repository](https://github.com/EnisCheng/FunctionPlotter) · [Releases](https://github.com/EnisCheng/FunctionPlotter/releases) · [Changelog](CHANGELOG.md) · [MIT License](LICENSE)

![Light theme](docs/screenshots/light.png)

## Download and install

Download from the [v1.0.0 release](https://github.com/EnisCheng/FunctionPlotter/releases/tag/v1.0.0):

| Build | File | Notes |
| --- | --- | --- |
| Installer | [FunctionPlotter-Setup-1.0.0-win64.exe](https://github.com/EnisCheng/FunctionPlotter/releases/download/v1.0.0/FunctionPlotter-Setup-1.0.0-win64.exe) | Per-user install, no administrator rights; creates Start Menu / desktop shortcuts and an uninstall entry |
| Portable | [FunctionPlotter-1.0.0-win64-portable.zip](https://github.com/EnisCheng/FunctionPlotter/releases/download/v1.0.0/FunctionPlotter-1.0.0-win64-portable.zip) | Extract and run `FunctionPlotter.exe`; no registry changes |

Checksums: [SHA256SUMS.txt](https://github.com/EnisCheng/FunctionPlotter/releases/download/v1.0.0/SHA256SUMS.txt)

- Requires Windows 10 1803+ or Windows 11. The installer uses the built-in `tar.exe` to unpack the payload.
- The published binaries are unsigned, so Windows SmartScreen may show an “unrecognized app” warning. Choose **More info → Run anyway** to continue.
- Default install folder: `%LOCALAPPDATA%\Programs\FunctionPlotter` (changeable during setup).
- Uninstall from **Settings → Apps → Function Plotter**, or from the Start Menu shortcut.

## Features

### Plotting

- An automatically adaptive Cartesian plane. Tick density and “nice” step sizes follow the window size and zoom level.
- Axes, numeric tick labels, endpoint arrows, and `x` / `y` axis labels.
- Two input modes:
  - **Function** — the input field shows `f(x) =`
  - **Equation** — implicit equations such as `x^2 + y^2 = 4`
- Functions are sampled per screen column and discontinuities are split automatically. Implicit equations are traced with Marching Squares.
- Hovering near a curve snaps to the nearest point and shows a marker plus `(x, y)` coordinates. The OS cursor is hidden while snapped.
- A left-to-right plot reveal animation is enabled by default; its duration is configurable.
- The “Start plotting” empty-state hint disappears after the first click, wheel, or keyboard interaction.

### View controls

- Mouse-wheel zoom around one of three anchors: **mouse position**, **origin**, or **window center**.
- Pan with `WASD` / arrow keys, or drag with the left mouse button; hold `Shift` for faster panning.
- Zoom in / out / reset buttons. The window is freely resizable down to 860 × 700.
- After the input field loses focus, any ordinary key clears the graph (movement, Enter, Esc, and editing keys are reserved).

### Input and clearing

- Move the caret with `←` / `→` / `Home` / `End`; insert and delete at any position.
- When an empty input field receives focus, the caret is placed at the far left, not after the placeholder text.
- Switching between **Function** and **Equation** clears the input and focuses it again.
- `Esc`: clears the input while editing; when the input is not focused, clears both the input and the graph and returns focus to the field.
- `Backspace`: deletes one character while editing; when not focused, clears the input and graph and focuses the field.
- The `Clear` button clears both the input and the graph and focuses the field.
- Clearing the graph also removes legend and expression chips immediately.

### Settings

The settings panel has two tabs:

**Appearance**

- Light / dark mode.
- Theme color: 8 presets plus custom RGB. The accent color updates the window background, grid, buttons, input field, legend, and the top-left logo.
- Line width.
- Reset to defaults.

**Drawing**

- Auto-clear old plots (turn it off to stack up to 6 curves).
- Left-to-right reveal animation and duration (0.2–4.0 s).
- Zoom mode: mouse / origin / window center.
- Show grid, tick labels, and crosshair.
- Snap hint text.

**Other**

- `中` / `EN` language switch in the settings header. UI strings, the window title, and parser errors update immediately.
- The Settings button is in the top-right corner; clicking outside the panel closes it.

![Appearance settings](docs/screenshots/settings-appearance.png)

![Drawing settings](docs/screenshots/settings-drawing.png)

![Dark mode with curve snapping](docs/screenshots/dark.png)

## Expression syntax

Variables: `x` in function mode; `x` and `y` in equation mode.  
Constants: `pi`, `e`, `tau`.

Operators:

```text
+  -  *  /  ^
```

Implicit multiplication is supported, for example `2x`, `3sin(x)`, `(x+1)(x-1)`, and `2pi`.

Built-in functions:

```text
sin cos tan asin acos atan
sinh cosh tanh
sqrt cbrt abs exp
ln log log10 lg log2
floor ceil round sign
```

Absolute value can also be written as `|x|`. Input accepts common math characters such as `²`, `³`, `×`, `÷`, and `π`; they are normalized before parsing.

Examples:

```text
x^2 - 4
sin(x)
1/x
sqrt(x)
abs(x) + 1
x^2 + y^2 = 4
x^2 / 4 + y^2 / 9 = 1
y = x^2
x = 2
x * y = 1
|x| + |y| = 2
```

> `r` is not treated as a constant in equations. Write the radius explicitly, for example `x^2 + y^2 = 4`.

## Controls

| Action | Description |
| --- | --- |
| Click the input field | Start typing an expression |
| `Enter` | Plot; focuses the input first if it is not focused |
| `←` / `→` | Move the input caret |
| `Home` / `End` | Jump to the start / end of the input |
| `Backspace` | Delete the previous character while editing; otherwise clear input and graph and focus |
| `Delete` | Delete the next character while editing |
| `Esc` | Close settings / dropdown; clear the input while editing; otherwise clear input and graph and focus |
| Mouse wheel | Zoom according to the selected zoom mode |
| `W A S D` / arrow keys | Pan the view |
| `Shift` + movement | Faster panning |
| Left-button drag | Pan the view |
| Hover near a curve | Snap and show `(x, y)` |
| Any other key | Clear the graph when the input is not focused |
| `Clear` button | Clear input and graph, then focus the input |
| Top-right `Settings` | Open the settings panel |

“Press any key to clear” conflicts with panning and text editing, so `WASD`, arrow keys, Enter, Esc, modifiers, and editing keys are reserved. While the input is focused, typing never clears the graph. After a successful plot the input is unfocused so the next ordinary key can clear the graph.

## Build

### Requirements

- Windows 10/11
- CMake ≥ 3.22
- Ninja
- MSYS2 UCRT64 with GCC and SFML 3.1

For MSYS2:

```powershell
pacman -S --needed mingw-w64-ucrt-x86_64-gcc `
  mingw-w64-ucrt-x86_64-cmake `
  mingw-w64-ucrt-x86_64-ninja `
  mingw-w64-ucrt-x86_64-sfml
```

### One-command build

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\build.ps1
```

Build and run the expression tests:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\build.ps1 -Test
```

Run:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\run.ps1
```

### Manual CMake

```powershell
cmake -S . -B build -G Ninja `
  -DCMAKE_PREFIX_PATH=C:/msys64/ucrt64 `
  -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
.\build\bin\FunctionPlotter.exe
```

Or use the presets:

```powershell
cmake --preset windows-msys2
cmake --build --preset windows-msys2
ctest --preset windows-msys2
```

The build copies SFML and its transitive DLLs into `build/bin`, together with the `assets` folder, so `build/bin/FunctionPlotter.exe` runs in place.

### Build installers and portable packages

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\package.ps1
```

The script builds the app and tests, then creates:

```text
dist/
  FunctionPlotter-1.0.0-win64-portable/
  FunctionPlotter-1.0.0-win64-portable.zip
  FunctionPlotter-Setup-1.0.0-win64.exe
```

To reuse an existing build:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\package.ps1 -SkipBuild
```

The installer is a standalone Win32 program with the portable package embedded. It writes per-user Start Menu / desktop shortcuts and an uninstall registry entry, and uses the built-in `tar.exe` to extract the payload. It does not require administrator rights.

## Implementation

```text
src/
  Expression.*   lexer, recursive-descent parser, AST evaluation, localized errors
  Graph.*        transforms, grid, ticks, arrows, functions, implicit equations, animation, snapping
  Ui.*           rounded cards, text, toggles, sliders; shaped-text cache
  Theme.*        light/dark palettes generated from an accent color
  App.*          window, input, settings, language, interaction, and overall UI
  main.cpp       GUI entry point and error dialog
installer/
  installer_main.cpp     Win32 installer
  uninstaller_main.cpp   Win32 uninstaller
tests/
  expression_tests.cpp
scripts/
  build.ps1  run.ps1  package.ps1
```

- **Function rendering**: sample `f(x)` per screen column and split non-finite values / jumps to hide asymptotes.
- **Implicit equations**: evaluate `F(x, y) = lhs - rhs` on a screen grid and trace the zero contour with Marching Squares; grid spacing adapts to the window.
- **Animation**: draw only the part of the curve revealed by the current screen column, with a subtle highlight at the moving edge; implicit contours are clipped per column.
- **Snapping**: function mode searches nearby sampled columns; equation mode runs a local Marching Squares search around the mouse and picks the nearest point.
- **Ticks**: choose “nice” steps of the form `1 / 2 / 5 × 10^n`, targeting roughly 82 px spacing.
- **Text performance**: avoid rebuilding `sf::Text` every frame; shaped text is cached by font, size, style, and content. The UI runs at 60 FPS.
- **Responsive layout**: layout is recalculated on resize; the 860 × 700 minimum still fits the bottom input bar and settings panel.
- **Theme colors**: palettes are generated by mixing an accent color with light/dark bases instead of using a fixed table.

## Fonts

The app looks for fonts in this order:

1. `assets/fonts/NotoSansSC-Regular.ttf`
2. `assets/NotoSansSC-Regular.ttf`
3. Windows system fonts: Microsoft YaHei, SimHei, DengXian, Segoe UI
4. Common Linux Noto CJK / DejaVu fonts

Windows normally uses Microsoft YaHei. For systems without Chinese fonts, place a font at `assets/fonts/NotoSansSC-Regular.ttf`; it will be copied next to the executable by the build.

## Tests

```powershell
.\build\bin\expression_tests.exe
# or
ctest --test-dir build --output-on-failure
```

Coverage includes function and equation parsing, implicit multiplication, absolute value, Unicode normalization, domain errors, malformed input, and localized parser errors.

## Known trade-offs

- The input supports keyboard caret movement but not mouse selection or clipboard paste yet.
- Changing line color or width applies immediately to the most recent curve; new curves use the current settings.
- With auto-clear disabled, at most 6 curves are shown.
- Settings are kept for the current session only and are not persisted.
- The reveal animation is a visual transition; it does not change final sampling precision.
- Published executables are unsigned, so SmartScreen may warn.

## License

Released under the **MIT License**. See [LICENSE](LICENSE). SFML is distributed under the zlib/png license; the app icon is original to this project. If a third-party font such as Noto Sans SC is bundled, follow its OFL license.
