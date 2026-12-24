#include "core/gradient.h"

#include "core/color_codes.h"

#include <QLineF>
#include <QLinearGradient>
#include <QPainter>
#include <QRadialGradient>
#include <QRandomGenerator>
#include <QtMath>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace colorsmith::core {

namespace {

// CSS makes the line just long enough for the first and last color to reach the corners.
QLineF lineAcross(const QRectF& box, int rotation)
{
    const double turn = qDegreesToRadians(static_cast<double>(rotation));
    const QPointF way(qCos(turn), qSin(turn));
    const double half = ((box.width() * qAbs(way.x())) + (box.height() * qAbs(way.y()))) / 2.0;
    return {box.center() - (way * half), box.center() + (way * half)};
}

QString number(double value)
{
    QString text = QString::number(value, 'f', 2);
    while (text.endsWith(u'0')) {
        text.chop(1);
    }
    if (text.endsWith(u'.')) {
        text.chop(1);
    }
    return text == u"-0" ? u"0"_s : text;
}

} // namespace

Gradient::Gradient()
    : Gradient({{QColor(0x07, 0xC8, 0xF9), 0}, {QColor(0x0D, 0x41, 0xE1), 100}}, false, 45)
{}

Gradient::Gradient(const QList<Stop>& stops, bool radial, int rotation)
    : m_stops(stops)
    , m_radial(radial)
    , m_rotation(rotation)
{
    std::ranges::stable_sort(m_stops, {}, &Stop::at);
}

void Gradient::setColor(int stop, const QColor& color)
{
    if (stop >= 0 && stop < m_stops.size()) {
        m_stops[stop].color = color;
    }
}

int Gradient::moveStop(int stop, int at)
{
    if (stop < 0 || stop >= m_stops.size()) {
        return stop;
    }
    m_stops[stop].at = std::clamp(at, 0, 100);
    while (stop > 0 && m_stops.at(stop - 1).at > m_stops.at(stop).at) {
        m_stops.swapItemsAt(stop - 1, stop);
        --stop;
    }
    while (stop + 1 < m_stops.size() && m_stops.at(stop + 1).at < m_stops.at(stop).at) {
        m_stops.swapItemsAt(stop + 1, stop);
        ++stop;
    }
    return stop;
}

int Gradient::addStop(int at)
{
    const int place = std::clamp(at, 0, 100);
    const Stop stop{colorAt(place), place};
    const auto after = std::ranges::upper_bound(m_stops, place, {}, &Stop::at);
    const auto index = std::distance(m_stops.begin(), after);
    m_stops.insert(after, stop);
    return static_cast<int>(index);
}

int Gradient::addStop()
{
    int widest = 0;
    int middle = 50;
    for (qsizetype i = 0; i + 1 < m_stops.size(); ++i) {
        const int gap = m_stops.at(i + 1).at - m_stops.at(i).at;
        if (gap > widest) {
            widest = gap;
            middle = m_stops.at(i).at + (gap / 2);
        }
    }
    return addStop(middle);
}

bool Gradient::removeStop(int stop)
{
    if (m_stops.size() <= kLeastStops || stop < 0 || stop >= m_stops.size()) {
        return false;
    }
    m_stops.removeAt(stop);
    return true;
}

QColor Gradient::colorAt(double at) const
{
    if (at <= m_stops.constFirst().at) {
        return m_stops.constFirst().color;
    }
    for (qsizetype i = 0; i + 1 < m_stops.size(); ++i) {
        const Stop& from = m_stops.at(i);
        const Stop& to = m_stops.at(i + 1);
        if (at <= to.at && to.at > from.at) {
            const double share = (at - from.at) / (to.at - from.at);
            const auto between = [share](int a, int b) { return qRound(a + (share * (b - a))); };
            return {between(from.color.red(), to.color.red()), between(from.color.green(), to.color.green()),
                    between(from.color.blue(), to.color.blue()), between(from.color.alpha(), to.color.alpha())};
        }
    }
    return m_stops.constLast().color;
}

void Gradient::paint(QPainter* painter, const QRectF& box) const
{
    // Two stops in one place are a sharp edge; QGradient would keep only the second.
    const auto fill = [this](QGradient& gradient) {
        double last = -1.0;
        for (const Stop& stop : m_stops) {
            double at = stop.at / 100.0;
            if (at <= last) {
                at = std::min(1.0, last + 0.0001);
                if (last >= 1.0) {
                    continue;
                }
            }
            gradient.setColorAt(at, stop.color);
            last = at;
        }
    };
    if (m_radial) {
        QRadialGradient gradient(box.center(), std::min(box.width(), box.height()) / 2.0);
        fill(gradient);
        painter->fillRect(box, gradient);
        return;
    }
    const QLineF line = lineAcross(box, m_rotation);
    QLinearGradient gradient(line.p1(), line.p2());
    fill(gradient);
    painter->fillRect(box, gradient);
}

QImage Gradient::image(const QSize& size, bool withAlpha) const
{
    QImage image(size, withAlpha ? QImage::Format_ARGB32_Premultiplied : QImage::Format_RGB32);
    if (image.isNull()) {
        return image;
    }
    image.fill(withAlpha ? Qt::transparent : Qt::white);
    QPainter painter(&image);
    paint(&painter, QRectF(QPointF(0, 0), QSizeF(size)));
    return image;
}

QString Gradient::css() const
{
    QStringList stops;
    for (const Stop& stop : m_stops) {
        stops.append(cssOf(stop.color) + u' ' + QString::number(stop.at) + u'%');
    }
    const QString way = m_radial ? u"radial-gradient(circle closest-side"_s
                                 : u"linear-gradient(%1deg"_s.arg((m_rotation + 90) % 360);
    return u"background: "_s + way + u", "_s + stops.join(u", "_s) + u");"_s;
}

QString Gradient::svgStops(const QString& indent) const
{
    QString text;
    for (const Stop& stop : m_stops) {
        const QString seeThrough =
            stop.color.alpha() < 255 ? u" stop-opacity=\"%1\""_s.arg(number(static_cast<double>(stop.color.alphaF()))) : QString();
        text += indent + u"<stop offset=\"%1%\" stop-color=\"%2\"%3 />\n"_s.arg(QString::number(stop.at), stop.color.name(), seeThrough);
    }
    return text;
}

QString Gradient::svgDefinition() const
{
    if (m_radial) {
        return u"<radialGradient id=\"grad\" cx=\"50%\" cy=\"50%\" r=\"50%\">\n"_s + svgStops(u"  "_s) + u"</radialGradient>"_s;
    }
    const QLineF line = lineAcross(QRectF(0, 0, 100, 100), m_rotation);
    return u"<linearGradient id=\"grad\" x1=\"%1%\" y1=\"%2%\" x2=\"%3%\" y2=\"%4%\">\n"_s.arg(number(line.x1()), number(line.y1()),
                                                                                                 number(line.x2()), number(line.y2())) +
           svgStops(u"  "_s) + u"</linearGradient>"_s;
}

QString Gradient::svgFile(const QSize& size) const
{
    const QRectF box(QPointF(0, 0), QSizeF(size));
    QString head;
    if (m_radial) {
        head = u"radialGradient id=\"grad\" gradientUnits=\"userSpaceOnUse\" cx=\"%1\" cy=\"%2\" r=\"%3\""_s.arg(
            number(box.center().x()), number(box.center().y()), number(std::min(box.width(), box.height()) / 2.0));
    } else {
        const QLineF line = lineAcross(box, m_rotation);
        head = u"linearGradient id=\"grad\" gradientUnits=\"userSpaceOnUse\" x1=\"%1\" y1=\"%2\" x2=\"%3\" y2=\"%4\""_s.arg(
            number(line.x1()), number(line.y1()), number(line.x2()), number(line.y2()));
    }
    const QString w = QString::number(size.width());
    const QString h = QString::number(size.height());
    return u"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%1\" height=\"%2\" viewBox=\"0 0 %1 %2\">\n  <defs>\n    <"_s
               .arg(w, h) +
           head + u">\n"_s + svgStops(u"      "_s) + u"    </"_s + head.section(u' ', 0, 0) +
           u">\n  </defs>\n  <rect width=\"%1\" height=\"%2\" fill=\"url(#grad)\" />\n</svg>\n"_s.arg(w, h);
}

Gradient Gradient::randomized() const
{
    QRandomGenerator* chance = QRandomGenerator::global();
    const int count = chance->bounded(2, 5);
    const int hue = chance->bounded(360);
    const int step = chance->bounded(25, 65) * (chance->bounded(2) == 0 ? 1 : -1);
    QList<Stop> stops;
    for (int i = 0; i < count; ++i) {
        const QColor color = QColor::fromHsl(((hue + (i * step)) % 360 + 360) % 360, chance->bounded(150, 245), chance->bounded(90, 185));
        stops.append({color.toRgb(), i * 100 / (count - 1)});
    }
    return {stops, m_radial, m_radial ? m_rotation : chance->bounded(24) * 15};
}

} // namespace colorsmith::core
