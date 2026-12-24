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

The app requires these permissions:
- **X11/Wayland**: For GUI display
- **Session Bus**: For DBus communication
- **Portal Access**: For screen color picking via xdg-desktop-portal
- **Documents Access**: For saving/loading color palettes

## Troubleshooting

### Build fails
- Ensure KDE runtime 6.11 is installed
- Verify all source files are accessible

### App doesn't run
- Check permissions in `finish-args`
- Test with `flatpak run --verbose com.ktechpit.colorsmith`

### Color picker doesn't work
- Ensure portal permissions are granted
- Check if xdg-desktop-portal is running on your system

## Resources

- [Flathub Documentation](https://docs.flathub.org/)
- [Flatpak Documentation](https://docs.flatpak.org/)
