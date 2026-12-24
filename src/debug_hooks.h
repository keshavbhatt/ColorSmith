#pragma once

namespace colorsmith::ui {
class MainWindow;
}

/// Opens a page, a sheet or a menu and grabs it, for development and the store pictures:
///   COLORSMITH_DEBUG_OPEN   what to open; see debug_hooks.cpp
///   COLORSMITH_DEBUG_SIZE   the window, 1024x640
///   COLORSMITH_DEBUG_DARK   the dark theme
///   COLORSMITH_DEBUG_TEXT   the size of text and controls, 1.25
///   COLORSMITH_DEBUG_GRAB   writes the window there and ends
namespace colorsmith::DebugHooks {

[[nodiscard]] bool isActive();
void run(ui::MainWindow* window);

} // namespace colorsmith::DebugHooks
