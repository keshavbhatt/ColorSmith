#include "core/color_names.h"

#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

#include <algorithm>
#include <cmath>
#include <limits>

using namespace Qt::StringLiterals;

namespace colorsmith::core {

namespace {

struct Lab
{
    double l;
    double a;
    double b;
};

// CIE L*a*b*, D65: distances in it follow what the eye sees, which RGB's do not.
Lab labOf(const QColor& color)
{
    const auto linear = [](float share) {
        const auto v = static_cast<double>(share);
        return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
    };
    const double r = linear(color.redF());
    const double g = linear(color.greenF());
    const double b = linear(color.blueF());
    const auto f = [](double t) { return t > 0.008856 ? std::cbrt(t) : (7.787 * t) + (16.0 / 116.0); };
    const double x = f(((0.4124 * r) + (0.3576 * g) + (0.1805 * b)) / 0.95047);
    const double y = f((0.2126 * r) + (0.7152 * g) + (0.0722 * b));
    const double z = f(((0.0193 * r) + (0.1192 * g) + (0.9505 * b)) / 1.08883);
    return {(116.0 * y) - 16.0, 500.0 * (x - y), 200.0 * (y - z)};
}

QList<NamedColor> loadStandard()
{
    QFile file(u":/standard-html-colors.json"_s);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    static const QRegularExpression wordStart(u"([a-z])([A-Z])"_s);
    QList<NamedColor> colors;
    const QJsonArray entries = QJsonDocument::fromJson(file.readAll()).array();
    for (const QJsonValue& entry : entries) {
        const QColor color(entry[u"hex"_s].toString());
        if (color.isValid()) {
            colors.append({entry[u"name"_s].toString().replace(wordStart, u"\\1 \\2"_s), color});
        }
    }
    return colors;
}

} // namespace

const QList<NamedColor>& standardColors()
{
    static const QList<NamedColor> colors = loadStandard();
    return colors;
}

bool isStandard(const QColor& color)
{
    return std::ranges::any_of(standardColors(), [&color](const NamedColor& one) { return one.color.rgba() == color.rgba(); });
}

QString nearestName(const QColor& color)
{
    static const QList<Lab> places = [] {
        QList<Lab> all;
        for (const NamedColor& one : standardColors()) {
            all.append(labOf(one.color));
        }
        return all;
    }();
    static QHash<QRgb, QString> known;
    const QRgb key = color.rgb();
    if (const auto it = known.constFind(key); it != known.constEnd()) {
        return *it;
    }
    const Lab at = labOf(color);
    double least = std::numeric_limits<double>::max();
    qsizetype best = 0;
    for (qsizetype i = 0; i < places.size(); ++i) {
        const Lab& p = places.at(i);
        const double distance = ((at.l - p.l) * (at.l - p.l)) + ((at.a - p.a) * (at.a - p.a)) + ((at.b - p.b) * (at.b - p.b));
        if (distance < least) {
            least = distance;
            best = i;
        }
    }
    const QString name = standardColors().value(best).name.toLower();
    if (known.size() > 4000) {
        known.clear();
    }
    known.insert(key, name);
    return name;
}

} // namespace colorsmith::core
