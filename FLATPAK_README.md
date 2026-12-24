# Flatpak Manifest Files

This directory contains Flatpak manifest files for publishing ColorSmith on Flathub.

## Files

- **packaging/flatpak/com.ktechpit.colorsmith.yml** - builds this checkout
- **flatpak-build.sh** - helper script to build and test the Flatpak locally

The published manifest is in https://github.com/flathub/com.ktechpit.colorsmith.

## Quick Start

```bash
./flatpak-build.sh test
```

## Configuration

The manifest uses:
- **Runtime**: org.kde.Platform 6.11
- **SDK**: org.kde.Sdk 6.11
- **Build System**: cmake-ninja

### Permissions (finish-args)

Only what a window needs: X11 or Wayland, and the graphics card. Files are opened and saved, and
colors picked from the screen, through the desktop portals. There is no network access, so the list
under More apps is the one that came with the version.

## Troubleshooting

### Build fails
- Ensure KDE runtime 6.11 is installed
- Verify all source files are accessible

### App doesn't run
- Check permissions in `finish-args`
- Test with `flatpak run --verbose com.ktechpit.colorsmith`

### Color picker doesn't work
- Check if xdg-desktop-portal is running on your system

## Resources

- [Flathub Documentation](https://docs.flathub.org/)
- [Flatpak Documentation](https://docs.flatpak.org/)
