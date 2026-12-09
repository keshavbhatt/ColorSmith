# ColorSmith

![Latest Release](https://img.shields.io/github/v/release/keshavbhatt/colorsmith)

A professional color management suite for designers, developers, and digital artists. Built with Qt for Linux.

## Features

### Color Picking & Selection
- 🎨 **Screen Color Picker**: Pick colors from anywhere on your screen using native portal integration
- 🎨 **HSV Color Plane**: Interactive 2D color plane for precise color selection
- 🔆 **Brightness Slider**: Adjust color brightness with dedicated slider control
- 🎲 **Random Color Generator**: Generate random colors for inspiration
- 📐 **RGBA Support**: Full support for alpha channel transparency

### Color Formats & Conversion
- 🔄 **Format Conversion**: Convert between HEX, RGB, and RGBA color formats
- 📋 **Clipboard Support**: Copy color values with one click
- 🎨 **Smart Paste Detection**: Automatically detects and converts pasted color codes between formats
- 👁️ **Color Preview**: Hover over the color preview to see an enlarged view of the selected color
- 🔄 **Original Color Comparison**: Compare current color with the original picked color to track changes

### Accessibility Tools
- ♿ **Color Contrast Checker**: Evaluate color combinations for text readability
- 📊 **WCAG Compliance Testing**: Check contrast ratios against WCAG AA and AAA standards

### Gradient Maker
- 🌈 **Linear & Radial Gradients**: Create beautiful linear and radial gradients
- 🎨 **Multi-Stop Gradients**: Add, remove, and adjust unlimited gradient stops
- 🔄 **Gradient Rotation**: Control gradient angle (0-360°)
- 🎲 **Random Gradients**: Generate random gradient combinations
- 📤 **CSS Export**: Copy gradient as CSS code for web development
- 📄 **SVG Export**: Copy or export gradients as SVG files
- 🖼️ **Image Export**: Export gradients as PNG images with custom dimensions
- 👁️ **Fullscreen Preview**: View gradients in fullscreen mode

### Palette Management
- 🎨 **Color Palettes**: Create and manage multiple color palettes
- ➕ **Quick Add**: Add current color to palette with one click
- 🖼️ **Image Color Extraction**: Generate palettes from images using K-means clustering
- 💾 **Import/Export**: Import and export palettes in JSON format
- ✏️ **Palette Operations**: Create, rename, delete, and clear palettes
- 🔖 **Named Colors**: Add optional names to palette colors
- 📚 **Multiple Palettes**: Switch between different palettes easily
- 📋 **Context Menu Actions**: Right-click swatches to copy color codes or remove colors

### User Interface
- 🎚️ **Precision Controls**: Adjust RGB values using sliders and spin boxes
- ⌨️ **Keyboard Shortcuts**: Comprehensive keyboard navigation and shortcuts
- 📖 **Shortcuts Dialog**: View all available keyboard shortcuts in a dedicated dialog (Help → Keyboard Shortcuts)
- 🔧 **Resizable Panels**: Adjustable splitter for customizing layout between color picker and palettes
- 💾 **Settings Persistence**: Remembers your last used color, window geometry, and panel sizes
- 🎨 **Intuitive Design**: Clean, modern Qt-based interface with streamlined toolbar
- 🔗 **Quick Access**: Easy access to source code and project information from About dialog

## Screenshots

| Main Window | Gradient Generator |
|-------------|-------------------|
| ![ColorSmith Main Window](https://github.com/keshavbhatt/colorsmith/blob/main/images/1.png?raw=true) | ![Gradient generator](https://github.com/keshavbhatt/colorsmith/blob/main/images/2.png?raw=true) |

| Radial Gradient | About Dialog |
|-----------------|--------------|
| ![Gradient generator radial](https://github.com/keshavbhatt/colorsmith/blob/main/images/3.png?raw=true) | ![About Dialog](https://github.com/keshavbhatt/colorsmith/blob/main/images/4.png?raw=true) |

## Building from Source

### Prerequisites

- CMake 3.16 or later
- Qt 6.x (Core, Gui, Widgets, DBus)
- C++17 compatible compiler (GCC, Clang)

### Build Instructions

```bash
# Clone the repository
git clone https://github.com/keshavbhatt/colorsmith.git
cd colorsmith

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

## Installation

### Package Managers

| Platform | Installation |
|----------|-------------|
| **Snap Store** | <a href="https://snapcraft.io/colorsmith"><img src="screenshots/badges/snap-store.png" alt="Get it from the Snap Store" height="56"></a><br>`sudo snap install colorsmith` |
| **Flathub** | <a href="https://flathub.org/apps/com.ktechpit.colorsmith"><img src="screenshots/badges/flathub.png" alt="Get it on Flathub" height="56"></a><br>`flatpak install flathub com.ktechpit.colorsmith` |
| **AUR** | <a href="https://aur.archlinux.org/packages/colorsmith"><img src="screenshots/badges/aur.png" alt="Get it from the AUR" height="56"></a><br>`yay -S colorsmith` |

### Windows Installation

[![Download for Windows](https://img.shields.io/badge/Download-Windows%20Installer-0078D6?style=for-the-badge&logo=windows&logoColor=white)](https://github.com/keshavbhatt/ColorSmith/releases/download/v1.1.0/ColorSmith-Setup-v1.1.0-Win64.exe)

Download the Windows installer (v1.1.0) or check the [Latest Release Page](https://github.com/keshavbhatt/colorsmith/releases/latest) for newer versions.


### From Source

After building, install with:

```bash
cd build
sudo make install
```
## Usage

Launch the application from your application menu or run:

```bash
colorsmith
```

### Keyboard Shortcuts

#### General Actions
- `Ctrl+C`: Copy current color to clipboard
- `Ctrl+P`: Pick color from screen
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

## Development

### Code Style

This project follows standard Qt/C++ coding conventions:
- Use camelCase for methods and variables
- Use PascalCase for class names
- Use `m_` prefix for member variables
- Keep headers in `include/` directory
- Keep implementations in `src/` directory

### Contributing

Contributions are welcome! Please:

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/amazing-feature`)
3. Commit your changes (`git commit -m 'Add amazing feature'`)
4. Push to the branch (`git push origin feature/amazing-feature`)
5. Open a Pull Request

## License

This project is licensed under the GNU General Public License v3.0 or later. See the LICENSE file for details.

## Support

- Report bugs: https://github.com/keshavbhatt/colorsmith/issues

## Donation

If you find ColorSmith useful, consider supporting its development!

| Donate via PayPal | Or scan the QR code |
|-------------------|---------------------|
| [![Donate with PayPal](https://www.paypalobjects.com/en_US/i/btn/btn_donate_LG.gif)](https://www.paypal.com/ncp/payment/KS3TNDR4XLUE2) | <img src="https://github.com/keshavbhatt/colorsmith/blob/main/images/ColorSmith%20Don-qrcode.png?raw=true" alt="Donation QR Code" width="250"/> |

Your support helps maintain and improve ColorSmith. Thank you! 💙

