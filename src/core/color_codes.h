#pragma once

#include <QColor>
#include <QList>
#include <QString>

#include <optional>

namespace colorsmith::core {

struct Format
{
    QString id;   ///< as the settings keep it
    QString name; ///< as the list shows it
};

/// HEX, RGB, RGBA, HSL, HSLA, HSV and CMYK, in the order they are offered.
[[nodiscard]] const QList<Format>& formats();
/// `color` in a format; an unknown one gives HEX.
[[nodiscard]] QString codeOf(const QColor& color, const QString& format);

struct ReadCode
{
    QColor color;
    QString format;
};

/// The first color code in `text`, in any of the formats, with commas or spaces between its numbers,
/// or a CSS color name that stands alone. Nothing when there is none.
[[nodiscard]] std::optional<ReadCode> readCode(const QString& text);

/// The color as CSS writes it: #rrggbb, or rgba() when it is see-through.
[[nodiscard]] QString cssOf(const QColor& color);
[[nodiscard]] QColor randomColor();

/// The WCAG 2 contrast ratio, 1 to 21, of a color on a background, both taken as solid.
[[nodiscard]] double contrastRatio(const QColor& a, const QColor& b);

/// White or black, whichever reads better on a color.
struct BestInk
{
    QColor color;
    double ratio;
    bool white;
};
[[nodiscard]] BestInk bestInkOn(const QColor& color);
/// "13.9:1", never rounded up past a level it does not reach.
[[nodiscard]] QString ratioText(double ratio, int decimals);

} // namespace colorsmith::core
