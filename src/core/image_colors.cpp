#include "core/image_colors.h"

#include <QHash>

#include <algorithm>
#include <limits>

namespace colorsmith::core {

namespace {

constexpr int kSide = 200; // no more pixels are looked at than this square holds
constexpr int kRounds = 12;

struct Shade
{
    QRgb rgb;
    qint64 pixels;
};

int distance(QRgb a, QRgb b)
{
    const int r = qRed(a) - qRed(b);
    const int g = qGreen(a) - qGreen(b);
    const int bl = qBlue(a) - qBlue(b);
    return (r * r) + (g * g) + (bl * bl);
}

qsizetype nearest(QRgb rgb, const QList<QRgb>& centres)
{
    qsizetype best = 0;
    int least = std::numeric_limits<int>::max();
    for (qsizetype i = 0; i < centres.size(); ++i) {
        if (const int d = distance(rgb, centres.at(i)); d < least) {
            least = d;
            best = i;
        }
    }
    return best;
}

QList<Shade> shadesOf(const QImage& image)
{
    QImage small = image;
    if (image.width() > kSide || image.height() > kSide) {
        small = image.scaled(kSide, kSide, Qt::KeepAspectRatio, Qt::FastTransformation);
    }
    small = small.convertToFormat(QImage::Format_ARGB32);
    QHash<QRgb, qint64> counts;
    for (int y = 0; y < small.height(); ++y) {
        const auto* line = reinterpret_cast<const QRgb*>(small.constScanLine(y));
        for (int x = 0; x < small.width(); ++x) {
            if (qAlpha(line[x]) >= 128) {
                ++counts[line[x] | 0xFF000000U];
            }
        }
    }
    QList<Shade> shades;
    shades.reserve(counts.size());
    for (auto it = counts.cbegin(); it != counts.cend(); ++it) {
        shades.append({it.key(), it.value()});
    }
    // The hash's order changes from run to run; the same image must give the same colors.
    std::ranges::sort(shades, [](const Shade& a, const Shade& b) { return a.pixels != b.pixels ? a.pixels > b.pixels : a.rgb < b.rgb; });
    return shades;
}

// The most common shade, then each time the one that is both common and far from those chosen.
QList<QRgb> firstCentres(const QList<Shade>& shades, int count)
{
    QList<QRgb> centres{shades.constFirst().rgb};
    QList<int> away(shades.size(), std::numeric_limits<int>::max());
    while (centres.size() < count) {
        double most = 0.0;
        qsizetype best = 0;
        for (qsizetype i = 0; i < shades.size(); ++i) {
            away[i] = std::min(away.at(i), distance(shades.at(i).rgb, centres.constLast()));
            if (const double weight = static_cast<double>(away.at(i)) * static_cast<double>(shades.at(i).pixels); weight > most) {
                most = weight;
                best = i;
            }
        }
        centres.append(shades.at(best).rgb);
    }
    return centres;
}

} // namespace

QList<QColor> colorsOf(const QImage& image, int count)
{
    const QList<Shade> shades = shadesOf(image);
    QList<QColor> colors;
    if (shades.isEmpty() || count <= 0) {
        return colors;
    }
    if (shades.size() <= count) {
        for (const Shade& shade : shades) {
            colors.append(QColor(shade.rgb));
        }
        return colors;
    }
    QList<QRgb> centres = firstCentres(shades, count);
    QList<Shade> found;
    for (int round = 0; round < kRounds; ++round) {
        struct Sum
        {
            qint64 r = 0;
            qint64 g = 0;
            qint64 b = 0;
            qint64 pixels = 0;
        };
        QList<Sum> sums(centres.size());
        for (const Shade& shade : shades) {
            Sum& sum = sums[nearest(shade.rgb, centres)];
            sum.r += qRed(shade.rgb) * shade.pixels;
            sum.g += qGreen(shade.rgb) * shade.pixels;
            sum.b += qBlue(shade.rgb) * shade.pixels;
            sum.pixels += shade.pixels;
        }
        bool moved = false;
        found.clear();
        for (qsizetype i = 0; i < centres.size(); ++i) {
            const Sum& sum = sums.at(i);
            if (sum.pixels == 0) {
                continue;
            }
            const QRgb centre = qRgb(static_cast<int>(sum.r / sum.pixels), static_cast<int>(sum.g / sum.pixels),
                                     static_cast<int>(sum.b / sum.pixels));
            moved = moved || centre != centres.at(i);
            centres[i] = centre;
            found.append({centre, sum.pixels});
        }
        if (!moved) {
            break;
        }
    }
    std::ranges::stable_sort(found, std::ranges::greater{}, &Shade::pixels);
    for (const Shade& shade : std::as_const(found)) {
        if (!colors.contains(QColor(shade.rgb))) {
            colors.append(QColor(shade.rgb));
        }
    }
    return colors;
}

} // namespace colorsmith::core
