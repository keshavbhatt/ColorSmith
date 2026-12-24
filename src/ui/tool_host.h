#pragma once

#include "ui/inputs.h"

#include <functional>

class QAbstractButton;

namespace colorsmith::core {
class Settings;
}

namespace colorsmith::ui {

/// What a page of the window asks the window for.
struct ToolHost
{
    ColorSource colors;
    core::Settings* settings = nullptr;
    /// Picks from the screen; `button` waits until the desktop answers.
    std::function<void(QAbstractButton* button, std::function<void(const QColor&)> use)> pick;
};

} // namespace colorsmith::ui
