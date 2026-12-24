#pragma once

#include <QColor>
#include <QList>
#include <QString>

namespace colorsmith::core {

struct PaletteColor
{
    QColor color;
    QString name{}; ///< the user's own, or the standard one; empty when it has none

    bool operator==(const PaletteColor&) const = default;
};

enum class PaletteKind
{
    Own,
    Recent,   ///< filled by picking and Random
    Standard, ///< comes with the app and stays as it is
};

struct Palette
{
    QString id;
    QString name;
    PaletteKind kind = PaletteKind::Own;
    QList<PaletteColor> colors{};

    bool operator==(const Palette&) const = default;
};

/// "Sunset pink" for a color with a name, else "near crimson", or "crimson" when it is
/// just that.
[[nodiscard]] QString shownName(const PaletteColor& color);

enum class Order
{
    Own,
    Hue,
    Lightness,
    Name,
};

/// The places in `colors` to show, those `needle` finds by name or code, in an order that leaves the
/// palette's own alone. Greys come after the colors when sorted by hue.
[[nodiscard]] QList<int> placesShown(const QList<PaletteColor>& colors, const QString& needle, Order order);

/// One code on each line, as "Save to a file" writes them and "New from file" reads them.
[[nodiscard]] QString codeLines(const QList<PaletteColor>& colors);
/// `:root { --sunset-pink: #e0407b; ... }`. Colors without a name of their own get their number.
[[nodiscard]] QString cssVariables(const QList<PaletteColor>& colors);

struct ReadPalette
{
    QList<PaletteColor> colors;
    int skipped = 0; ///< lines with something on them that is no color
};
[[nodiscard]] ReadPalette readPalette(const QString& text);

} // namespace colorsmith::core
