# Changelog

All notable changes to ColorSmith are recorded here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow
[Semantic Versioning](https://semver.org/).

## [1.1.1] - 2026-12-24

Picking a color from the screen is more reliable, and pasted color codes come out exact.

### Fixed

- **Pick Color says why nothing happens**: on a desktop that cannot pick a color from the
  screen, such as COSMIC today, ColorSmith now tells you so, in the main window, the Gradient
  Maker and the Contrast Checker. Before, the button did nothing (#2).
- **Quick picks are kept**: a color the desktop sent back at once could be lost.
- **Pasted color codes are exact**: HSL, HSV and CMYK codes could come out one step off, so
  `hsl(0, 100%, 50%)` gave `#fe0000`. It is now `#ff0000`.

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
