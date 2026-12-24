#pragma once

#include <QColor>
#include <QList>
#include <QString>

namespace colorsmith::core {

struct NamedColor
{
    QString name; ///< "Dark slate blue" is kept as "Dark Slate Blue"
    QColor color;
};

/// The standard HTML colors, by name.
[[nodiscard]] const QList<NamedColor>& standardColors();
/// The standard color that looks most like `color`, in lower case: "midnight blue".
[[nodiscard]] QString nearestName(const QColor& color);
/// Whether `color` is one of the standard colors itself.
[[nodiscard]] bool isStandard(const QColor& color);

} // namespace colorsmith::core
