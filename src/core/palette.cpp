#include "core/palette.h"

#include "core/color_codes.h"
#include "core/color_names.h"

#include <QCoreApplication>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>
#include <tuple>

using namespace Qt::StringLiterals;

namespace colorsmith::core {

namespace {

// Lower case letters, digits and hyphens, as a CSS name may have them.
QString cssName(const QString& name)
{
    static const QRegularExpression other(u"[^a-z0-9]+"_s);
    QString plain;
    const QString split = name.normalized(QString::NormalizationForm_D).toLower();
    for (const QChar c : split) {
        if (c.category() != QChar::Mark_NonSpacing) {
            plain += c;
        }
    }
    plain.replace(other, u"-"_s);
    while (plain.startsWith(u'-')) {
        plain.remove(0, 1);
    }
    while (plain.endsWith(u'-')) {
        plain.chop(1);
    }
    return plain;
}

} // namespace

QString shownName(const PaletteColor& color)
{
    if (!color.name.isEmpty()) {
        return color.name;
    }
    const QString nearest = nearestName(color.color);
    return isStandard(color.color) ? nearest : QCoreApplication::translate("Palette", "near %1").arg(nearest);
}

QList<int> placesShown(const QList<PaletteColor>& colors, const QString& needle, Order order)
{
    QList<int> places;
    const QString wanted = needle.trimmed();
    for (int i = 0; i < colors.size(); ++i) {
        const PaletteColor& one = colors.at(i);
        const bool found = wanted.isEmpty() || shownName(one).contains(wanted, Qt::CaseInsensitive) ||
                           codeOf(one.color, u"hex"_s).contains(wanted, Qt::CaseInsensitive) ||
                           codeOf(one.color, u"rgb"_s).contains(wanted, Qt::CaseInsensitive) ||
                           codeOf(one.color, u"hsl"_s).contains(wanted, Qt::CaseInsensitive);
        if (found) {
            places.append(i);
        }
    }
    if (order == Order::Name) {
        std::ranges::stable_sort(places, [&](int a, int b) {
            const auto key = [&](int i) { return std::pair(colors.at(i).name.isEmpty(), shownName(colors.at(i))); };
            const auto [plainA, nameA] = key(a);
            const auto [plainB, nameB] = key(b);
            return plainA != plainB ? plainB : QString::localeAwareCompare(nameA, nameB) < 0;
        });
    } else if (order != Order::Own) {
        const auto key = [&](int i) {
            const QColor& c = colors.at(i).color;
            const bool grey = c.hslSaturation() < 13;
            return order == Order::Hue ? std::tuple(grey, grey ? 0 : c.hslHue(), c.lightness()) : std::tuple(false, c.lightness(), c.hslHue());
        };
        std::ranges::stable_sort(places, [&](int a, int b) { return key(a) < key(b); });
    }
    return places;
}

QString codeLines(const QList<PaletteColor>& colors)
{
    QString text;
    for (const PaletteColor& one : colors) {
        text += codeOf(one.color, u"hex"_s) + u'\n';
    }
    return text;
}

QString cssVariables(const QList<PaletteColor>& colors)
{
    QString text = u":root {\n"_s;
    QSet<QString> used;
    for (qsizetype i = 0; i < colors.size(); ++i) {
        const PaletteColor& one = colors.at(i);
        QString name = cssName(one.name);
        if (name.isEmpty()) {
            name = u"color-%1"_s.arg(i + 1);
        }
        const QString first = name;
        for (int copy = 2; used.contains(name); ++copy) {
            name = first + u'-' + QString::number(copy);
        }
        used.insert(name);
        text += u"  --"_s + name + u": "_s + cssOf(one.color) + u";\n"_s;
    }
    return text + u"}\n"_s;
}

ReadPalette readPalette(const QString& text)
{
    ReadPalette read;
    const QStringList lines = text.split(u'\n');
    for (const QString& line : lines) {
        const QString trimmed = line.trimmed();
        if (trimmed.isEmpty()) {
            continue;
        }
        if (const std::optional<ReadCode> code = readCode(trimmed)) {
            read.colors.append({code->color});
        } else {
            ++read.skipped;
        }
    }
    return read;
}

} // namespace colorsmith::core
