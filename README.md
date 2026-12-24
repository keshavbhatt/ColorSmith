<p align="center"><img src="dist/screenshots/banner.png" alt="ColorSmith, a color picker and palette maker"></p>

# ColorSmith: color picker and palette maker for Linux

ColorSmith picks colors, converts color codes, keeps palettes, makes CSS gradients and checks the
contrast of text. It is built with Qt 6.

<p align="center">
  <a href="https://snapcraft.io/colorsmith"><img src="dist/screenshots/badges/snap-store.png" alt="Get it from the Snap Store" height="56"></a>
  <a href="https://flathub.org/apps/com.ktechpit.colorsmith"><img src="dist/screenshots/badges/flathub.png" alt="Get it on Flathub" height="56"></a>
  <a href="https://aur.archlinux.org/packages/colorsmith"><img src="dist/screenshots/badges/aur.png" alt="Get it from the AUR" height="56"></a>
</p>

<!-- screenshots:lead:begin -->
![Pick any color, in any format](dist/screenshots/store/01-color-picker.png)

<p align="center">The color picker for Linux: RGB sliders, a color plane, the hex color code and a palette in one window.</p>
<!-- screenshots:lead:end -->

## Install

| Where | Command |
|-------|---------|
| [Snap Store](https://snapcraft.io/colorsmith) | `sudo snap install colorsmith` |
| [Flathub](https://flathub.org/apps/com.ktechpit.colorsmith) | `flatpak install flathub com.ktechpit.colorsmith` |
| [AUR](https://aur.archlinux.org/packages/colorsmith) | `yay -S colorsmith` |

For Windows 10 and 11, the [latest release](https://github.com/keshavbhatt/ColorSmith/releases/latest)
has an installer and a portable zip.

## Features

- **Color picker**: a color plane, a brightness slider, RGB and alpha sliders, and picking from the
  screen on Linux desktops that offer it, such as GNOME and KDE Plasma.
- **Color codes**: HEX, RGB, RGBA, HSL, HSLA, HSV and CMYK. Paste a code in any of them and it is
  recognised.
- **Palettes**: as many as you like, from an image too, with import and export as text files. The
  last 24 picked colors and the standard HTML colors are there from the start.
- **Gradient Maker**: linear and radial gradients with any number of stops, copied as CSS or SVG or
  saved as an SVG or PNG file.
- **Contrast Checker**: the WCAG contrast ratio with AA and AAA results for normal and large text.

## Screenshots

<!-- screenshots:begin -->
| | |
|---|---|
| ![Is that text easy to read?](dist/screenshots/store/02-contrast-checker.png)<br>The contrast checker: the WCAG contrast ratio of a text and a background color, with AA and AAA results. | ![Gradients, ready for your website](dist/screenshots/store/03-gradient-maker.png)<br>The CSS gradient generator: color stops, angle and a live preview, to copy as CSS or SVG or save as an image. |
| ![A palette for every project](dist/screenshots/store/04-palettes.png)<br>A color palette for a website, with the current color as an HSL code. | ![Linear or radial, with any number of colors](dist/screenshots/store/05-radial-gradient.png)<br>A radial gradient with four color stops in the Gradient Maker. |
<!-- screenshots:end -->

## Keyboard shortcuts

#### General Actions
- `Ctrl+C`: Copy current color to clipboard
- `Ctrl+P`: Pick color from screen
- `Ctrl+R`: Random color
- `Ctrl+G`: Open the Gradient Maker
- `Ctrl+Shift+C`: Open Color Contrast Checker
- `Ctrl+K`: Show Keyboard Shortcuts dialog

#### RGB(A) Spinbox Inputs
When the cursor is inside any R / G / B / A field:

| Shortcut | Behavior |
|----------|----------|
| `↑` / `↓` | ±1 |
| `Shift` + `↑` / `↓` | ±10 |
| `Alt` + `↑` / `↓` | ±5 |
| `PageUp` / `PageDown` | ±25 |
| `Home` / `End` | Min (0) / Max (255) |

## Building from Source

### Prerequisites

- CMake 3.16 or later
- Qt 6.x (Core, Gui, Widgets, DBus)
- C++17 compatible compiler (GCC, Clang)

### Build Instructions

```bash
# Clone the repository
git clone https://github.com/keshavbhatt/ColorSmith.git
cd ColorSmith

# Create build directory
mkdir build && cd build

# Configure with CMake
cmake ..

# Build
make

# Install (optional)
sudo make install
```

### Build Options

```bash
# Build with custom install prefix
cmake -DCMAKE_INSTALL_PREFIX=/usr ..

# Build in Debug mode
cmake -DCMAKE_BUILD_TYPE=Debug ..

# Build with tests
cmake -DBUILD_TESTING=ON ..
```

### Tests

`scripts/dev-build.sh --tests` builds against the Qt of the KDE snaps, as the released snap is, and
runs the tests. With the Qt of your distribution: `cmake -DBUILD_TESTING=ON ..`, `make` and `ctest`.

## Help

- Report a problem or ask for a feature: [issues](https://github.com/keshavbhatt/ColorSmith/issues)
- Support the work: [donate with PayPal](https://www.paypal.com/paypalme/keshavnrj/11)

Pull requests are welcome. For a larger change, please open an issue first.

## License

GPL-3.0-or-later. See [LICENSE](LICENSE).
