#pragma once

#include <QColor>
#include <QImage>
#include <QList>
#include <QSize>
#include <QString>

#include <functional>

class QWidget;

namespace tk::ui {
class Sheet;
}

namespace colorsmith::core {
class PaletteStore;
}

namespace colorsmith::ui {

struct NameQuestion
{
    QString title;
    QString value{};
    QString example{};
    QString action;
    /// Said while the name is empty; without it an empty name is fine, and `help` says what it means.
    QString missing{};
    QString help{};
};
tk::ui::Sheet* askName(QWidget* window, const NameQuestion& question, std::function<void(const QString&)> done);

/// A palette from the colors of an image: how many, under which name, and what was found.
/// `another` asks for a file and gives its path, or an empty one.
tk::ui::Sheet* askImagePalette(QWidget* window, const QString& path, const QImage& image, std::function<QString()> another,
                               std::function<void(const QString& name, const QList<QColor>& colors)> done);
/// Reads an image for that sheet; a null one with the reason in `error` when it cannot.
[[nodiscard]] QImage readImage(const QString& path, QString* error);

/// Which of the user's palettes to add `color` to; `skip` is the one it is in.
tk::ui::Sheet* askPaletteFor(QWidget* window, const core::PaletteStore& store, const QString& skip, const QColor& color, const QString& name,
                             std::function<void(const QString& id)> done);

/// How large a saved picture of a gradient is.
tk::ui::Sheet* askImageSize(QWidget* window, std::function<void(const QSize&)> done);

/// A name for a file from what a palette is called.
[[nodiscard]] QString fileNameFrom(const QString& name);

} // namespace colorsmith::ui
