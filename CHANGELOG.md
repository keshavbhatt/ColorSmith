# Changelog

All notable changes to ColorSmith are recorded here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow
[Semantic Versioning](https://semver.org/).

## [1.2.0] - 2026-12-24

A new look, light and dark, a list view for palettes, and screen picking that tells you when it
cannot work.

### Added

- **Palettes as a list**: each color with its name, its HEX, RGB and HSL codes, and whether black
  or white text reads best on it. Press a code to copy it. The grid is one press away, now with
  the code on every color.
- **Names for colors**: press F2 to name one. A color without a name shows the nearest standard
  one, such as "near crimson".
- **Find a color** by name or code (Ctrl+F), and show a palette by hue, lightness or name. Your own
  order is kept.
- **Move colors** by dragging them, or with Alt+Up and Alt+Down.
- **Copy a whole palette** as codes or as CSS variables.
- **Add to another palette** from any color's menu.
- **More room for the palette**: hide the sliders with the arrow beside the code or
  Ctrl+M, or drag the divider up. Drag it down to bring them back.
- **Colors from your palettes** in the Gradient maker and the Contrast checker: press the sample in
  a color field.
- **Undo** after a color, all colors or a palette is removed, and after a random gradient.
- **Settings** for the theme and for the size of text and controls.
- **Pick a color on Windows**: the screen stands still, a magnifier shows each pixel with its color
  code, and a click picks it. The arrow keys move one pixel at a time.
- **An AppImage**: one file that runs on most Linux distributions from 2022 on, with nothing to install.
- **What's new**, **Report a problem** and **More apps from Ktechpit** in the new main menu
  (F10), and **Donate** for those who want to support the work.

### Changed

- **Colored sliders** for red, green, blue and opacity: each shows the color you get at every place
  on it.
- **A new look**, made for light and dark, that also fits a small window beside your work.
- **The Gradient maker and the Contrast checker open in the main window**, with Back to return. The
  gradient has more room, and a button to add a stop.
- **A palette from an image takes one step**: the image, the name and the number of colors together,
  with the colors shown as you change the number.
- **Copied CSS is one line** that every current browser reads, without the old browser prefixes.

### Fixed

- **Opening a palette file keeps the palette you have**: it now makes a new palette. Before, it
  erased the open one, even when the file had no colors in it.
- **Pick color says why nothing happens**: on a desktop that cannot pick a color from the
  screen, such as COSMIC today, ColorSmith now tells you so. Before, the button did nothing (#2).
- **Quick picks are kept**: a color the desktop sent back at once could be lost.
- **Color codes are exact**: pasted HSL, HSV and CMYK codes could come out one step off, so
  `hsl(0, 100%, 50%)` gave `#fe0000`, and the hue in a copied HSL or HSV code could be one degree low.
- **A damaged palettes file is kept as a copy**, and ColorSmith tells you.
- **Contrast results stand under the right heading**, AA and AAA.

## [1.1.0] - 2026-02-09

### Added

- **Contrast Checker** with WCAG AA and AAA results.
- **HSL sliders** that show the gradient of what they change.
- **Smart paste**: a pasted color code is recognised whatever its format.
- **Keyboard Shortcuts** window (Ctrl+K).
- **Larger color preview** when you point at it, and the original color beside the current one.
- **Right-click a palette color** to copy or remove it.
- **Pick from the screen** in the Gradient Maker and the Contrast Checker.

### Changed

- The panels can be resized, and their sizes are remembered.

## [1.0.0] - 2026-01-27

The first release of ColorSmith: screen color picker, color formats, palettes, palettes from
images, and a gradient generator with CSS, SVG and PNG export.
