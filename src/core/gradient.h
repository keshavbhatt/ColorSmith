#pragma once

#include <QColor>
#include <QImage>
#include <QList>
#include <QString>

class QPainter;
class QRectF;

namespace colorsmith::core {

struct Stop
{
    QColor color;
    int at = 0; ///< in percent of the way

    bool operator==(const Stop&) const = default;
};

/// A gradient as CSS has it: what is painted, copied and saved all agree.
class Gradient
{
public:
    static constexpr int kLeastStops = 2;

    Gradient();
    Gradient(const QList<Stop>& stops, bool radial, int rotation);

    [[nodiscard]] const QList<Stop>& stops() const { return m_stops; } ///< by their place
    [[nodiscard]] bool isRadial() const { return m_radial; }
    [[nodiscard]] int rotation() const { return m_rotation; } ///< clockwise from left to right
    void setRadial(bool radial) { m_radial = radial; }
    void setRotation(int degrees) { m_rotation = degrees; }

    void setColor(int stop, const QColor& color);
    /// Moves a stop and returns its index, which changes when it passes another.
    int moveStop(int stop, int at);
    /// Adds a stop in the color the gradient has there, and returns its index.
    int addStop(int at);
    /// The same in the middle of the widest gap.
    int addStop();
    bool removeStop(int stop);

    [[nodiscard]] QColor colorAt(double at) const;
    void paint(QPainter* painter, const QRectF& box) const;
    /// Without an alpha channel the see-through parts are on white, as a JPEG needs.
    [[nodiscard]] QImage image(const QSize& size, bool withAlpha) const;
    [[nodiscard]] QString css() const;
    /// The definition alone, to put in a drawing's <defs>.
    [[nodiscard]] QString svgDefinition() const;
    [[nodiscard]] QString svgFile(const QSize& size) const;

    /// New colors, stops and rotation in the same type. A radial one keeps the rotation, which
    /// would otherwise change unseen.
    [[nodiscard]] Gradient randomized() const;

    bool operator==(const Gradient&) const = default;

private:
    [[nodiscard]] QString svgStops(const QString& indent) const;

    QList<Stop> m_stops;
    bool m_radial = false;
    int m_rotation = 45;
};

} // namespace colorsmith::core
