<p align="center"><img src="dist/screenshots/banner.png" alt="ColorSmith, a color picker and palette maker"></p>

# ColorSmith: color picker and palette maker for Linux and Windows

ColorSmith picks colors, converts color codes, keeps palettes, makes CSS gradients and checks the
contrast of text. It is built with Qt 6.

<p align="center">
  <a href="https://snapcraft.io/colorsmith"><img src="dist/screenshots/badges/snap-store.png" alt="Get it from the Snap Store" height="56"></a>
  <a href="https://flathub.org/apps/com.ktechpit.colorsmith"><img src="dist/screenshots/badges/flathub.png" alt="Get it on Flathub" height="56"></a>
  <a href="https://aur.archlinux.org/packages/colorsmith"><img src="dist/screenshots/badges/aur.png" alt="Get it from the AUR" height="56"></a>
  <a href="https://apps.microsoft.com/detail/9NKDXVM2KFBN"><img src="dist/screenshots/badges/microsoft-store.png" alt="Get it from the Microsoft Store" height="56"></a>
  <a href="https://github.com/keshavbhatt/ColorSmith/releases/latest"><img src="dist/screenshots/badges/appimage.png" alt="Download the AppImage" height="56"></a>
</p>

<!-- screenshots:lead:begin -->
![Pick any color, in any format](dist/screenshots/store/01-color-picker.png)

<p align="center">The color picker: sliders, a color plane, the hex color code and a palette with names and codes in one window.</p>
<!-- screenshots:lead:end -->

## Install

| Where | How |
|-------|-----|
| [Snap Store](https://snapcraft.io/colorsmith) | `sudo snap install colorsmith` |
| [Flathub](https://flathub.org/apps/com.ktechpit.colorsmith) | `flatpak install flathub com.ktechpit.colorsmith` |
| [AUR](https://aur.archlinux.org/packages/colorsmith) | `yay -S colorsmith` |
| [Microsoft Store](https://apps.microsoft.com/detail/9NKDXVM2KFBN) | Windows 10 and 11: press Get on the store page |
| [AppImage](https://github.com/keshavbhatt/ColorSmith/releases/latest) | One file for any recent Linux distribution, see below |
| [Windows installer and portable zip](https://github.com/keshavbhatt/ColorSmith/releases/latest) | From the latest release |

### AppImage

One file with nothing to install, for x86_64 distributions from 2022 on. Download
`colorsmith-<version>-x86_64.AppImage` from the
[latest release](https://github.com/keshavbhatt/ColorSmith/releases/latest), then:

```sh
chmod +x colorsmith-*-x86_64.AppImage
./colorsmith-*-x86_64.AppImage
```

To update, download the file of the new release and delete the old one: your palettes and settings
stay. The `.sha256` file beside it checks the download.

### Windows

For Windows 10 and 11, get ColorSmith from the [Microsoft Store](https://apps.microsoft.com/detail/9NKDXVM2KFBN), which
keeps it up to date. The [latest release](https://github.com/keshavbhatt/ColorSmith/releases/latest)
also has an installer and a portable zip.

## Features

- **Color picker**: a color plane, a brightness slider, red, green, blue and opacity sliders, and
  picking from the screen on Windows and on Linux desktops that offer it, such as GNOME and KDE
  Plasma.
- **Color codes**: HEX, RGB, RGBA, HSL, HSLA, HSV and CMYK. Paste a code in any of them and it is
  recognised.
- **Palettes**: as many as you like, as a list or a grid, with names, search and order. Make one from
  an image or a text file, copy it as codes or CSS variables. The last 24 picked colors and the
  standard HTML colors are there from the start.
- **Gradient maker**: linear and radial gradients with any number of stops, copied as CSS or SVG or
  saved as an SVG or PNG file.
- **Contrast checker**: the WCAG contrast ratio with AA and AAA results for normal and large text.
- **Light and dark**, and a size of text and controls of its own.

## Screenshots

<!-- screenshots:begin -->
| | |
|---|---|
| ![Is that text easy to read?](dist/screenshots/store/02-contrast-checker.png)<br>The contrast checker: the WCAG contrast ratio of a text and a background color, with AA and AAA results. | ![Gradients, ready for your website](dist/screenshots/store/03-gradient-maker.png)<br>The CSS gradient generator: color stops, angle and a live preview, to copy as CSS or SVG or save as an image. |
| ![A palette for every project](dist/screenshots/store/04-palettes.png)<br>A color palette for a website as a grid, with the current color as an HSL code. | ![Linear or radial, with any number of colors](dist/screenshots/store/05-radial-gradient.png)<br>A radial gradient with four color stops in the Gradient maker. |
<!-- screenshots:end -->

## Keyboard shortcuts

Ctrl+K lists them all. The main ones:

| Shortcut | What it does |
|----------|--------------|
| `Ctrl+P` | Pick a color from the screen |
| `Ctrl+C` | Copy the color code, or the CSS in the Gradient maker |
| `Ctrl+R` | Random color, or a random gradient |
| `Ctrl+G` / `Ctrl+Shift+C` | Gradient maker / Contrast checker |
| `Esc` or `Alt+Left` | Back to the color |
| `Ctrl+F` | Find a color in the palette |
| `F2` / `Alt+Up`, `Alt+Down` / `Delete` | Name, move or remove the chosen color |
| `Ctrl+M` | Hide or show the sliders |

In a number field, the up and down keys change it by 1, with `Alt` by 5, with `Shift` by 10, and
`PageUp` and `PageDown` by 25.

## Build it yourself

You need CMake 3.21 or later, a C++20 compiler and Qt 6.11 or later with its SVG module and private
headers. [docs/INSTALL.md](docs/INSTALL.md) has the packages.

```bash
git clone https://github.com/keshavbhatt/ColorSmith.git
cd ColorSmith
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
sudo cmake --install build
```

On a system with an older Qt, `scripts/dev-build.sh --tests` builds with the Qt of the KDE snaps, the
one the released snap runs with, and runs the tests. [docs/PROJECT_STRUCTURE.md](docs/PROJECT_STRUCTURE.md)
says what is where.

## Help

- Report a problem or ask for a feature: [issues](https://github.com/keshavbhatt/ColorSmith/issues)
- Support the work: [donate with PayPal](https://www.paypal.com/paypalme/keshavnrj/11)

Pull requests are welcome. For a larger change, please open an issue first.

## License

GPL-3.0-or-later. See [LICENSE](LICENSE).
