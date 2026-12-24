# Installing ColorSmith

Ready-made packages are in the [README](../README.md#install). This page is for building it yourself.

## What it needs

- CMake 3.21 or later and a C++20 compiler
- Qt 6.11 or later: Base (Core, Gui, Widgets, DBus, Network), SVG, and the private headers of Gui
- To pick colors from the screen: a desktop with an XDG desktop portal that offers it, such as GNOME
  or KDE Plasma

On Arch Linux: `sudo pacman -S --needed base-devel cmake qt6-base qt6-svg`.
On Fedora: `sudo dnf install gcc-c++ cmake qt6-qtbase-devel qt6-qtbase-private-devel qt6-qtsvg-devel libxkbcommon-devel`.
On Debian and Ubuntu:
`sudo apt install build-essential cmake qt6-base-dev qt6-base-private-dev qt6-svg-dev libxkbcommon-dev`.

Many distributions still have an older Qt. There, `scripts/dev-build.sh` builds with the Qt of the
KDE snaps; it says which snaps it needs.

## Build and install

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
sudo cmake --install build
```

Add `-DCMAKE_INSTALL_PREFIX=$HOME/.local` to the first line to install without `sudo`.
`sudo cmake --build build --target uninstall` takes it off again.

## When something does not work

- **Qt is not found**: point CMake at it with `-DCMAKE_PREFIX_PATH=/path/to/Qt/6.11.x/gcc_64`.
- **Pick color says the desktop does not support it**: check that `xdg-desktop-portal` and the portal
  of your desktop are installed and running (`systemctl --user status xdg-desktop-portal`).
- **Start afresh**: the settings are in `~/.config/Ktechpit/ColorSmith.conf`, the palettes in
  `~/.local/share/Ktechpit/ColorSmith`. Move them away rather than deleting them.

Anything else: [open an issue](https://github.com/keshavbhatt/ColorSmith/issues).
