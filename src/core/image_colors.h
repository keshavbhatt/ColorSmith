#pragma once

#include <QColor>
#include <QImage>
#include <QList>

namespace colorsmith::core {

/// The colors that stand for an image, the most common first: `count` of them, or fewer when the
/// image has no more. See-through parts do not count. It takes a moment for a large image: call it
/// away from the window's thread.
[[nodiscard]] QList<QColor> colorsOf(const QImage& image, int count);

} // namespace colorsmith::core
