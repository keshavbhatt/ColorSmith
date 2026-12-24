# What is where

```
src/core/       colors, codes, palettes, gradients and settings; no windows (colorsmith_core)
src/platform/   picking a color from the screen, through the desktop portal
src/ui/         the main window, its pages and its sheets (colorsmith_ui)
src/main.cpp    starts the app
libs/           shared modules, kept as git subtrees: change them in their own repositories
resources/      the icon and the standard HTML colors
tests/          one program for each part; run.sh keeps them away from the desktop
scripts/        dev-build.sh, dev-run.sh and the store screenshots
dist/linux/     desktop file, AppStream metainfo and icons
packaging/      Flatpak manifest, Microsoft Store package, the install part of the release notes
snap/           the snap
```

A color is changed in one place, the `Mixer`; the palette, the Gradient maker and the Contrast checker
listen to it. `PaletteStore` owns the palettes and saves them as they change.

## Tests

```bash
scripts/dev-build.sh --tests      # build, then run them all
scripts/dev-run.sh --ctest        # run them again
```

`tst_window` opens every page and sheet in several sizes and themes, off the screen, and looks for
clipped text, overlaps and buttons that do nothing.

## Versions

`tst_changelog` fails unless `CMakeLists.txt`, `snap/snapcraft.yaml`, `CHANGELOG.md` and the metainfo
name the same one. [RELEASE.md](../.github/RELEASE.md) has the steps of a release.
