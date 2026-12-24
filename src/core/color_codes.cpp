#include "core/color_codes.h"

#include <QRandomGenerator>
#include <QRegularExpression>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

namespace colorsmith::core {

namespace {

int percent(float share)
{
    return qRound(share * 100.0F);
}

/// QColor's own whole-number hue drops the fraction: 41.96 would read 41.
int degrees(float hue)
{
    return hue < 0 ? 0 : qRound(hue * 360.0F) % 360;
}

QString hslNumbers(const QColor& c)
{
    return u"%1, %2%, %3%"_s.arg(degrees(c.hslHueF())).arg(percent(c.hslSaturationF())).arg(percent(c.lightnessF()));
}

QString rgbNumbers(const QColor& c)
{
    return u"%1, %2, %3"_s.arg(c.red()).arg(c.green()).arg(c.blue());
}

QString alphaNumber(const QColor& c)
{
    return QString::number(static_cast<double>(c.alphaF()), 'f', 2);
}

struct Number
{
    double value;
    bool isPercent;
};

std::optional<QList<Number>> numbersIn(const QString& text)
{
    static const QRegularExpression separator(u"[\\s,/]+"_s);
    static const QRegularExpression number(u"^(\\d*\\.?\\d+)(%|deg)?$"_s);
    QList<Number> numbers;
    const QStringList parts = text.split(separator, Qt::SkipEmptyParts);
    for (const QString& part : parts) {
        const QRegularExpressionMatch match = number.match(part);
        if (!match.hasMatch()) {
            return std::nullopt;
        }
        numbers.append({match.captured(1).toDouble(), match.captured(2) == u"%"});
    }
    return numbers;
}

QColor fromNumbers(const QString& kind, const QList<Number>& n)
{
    const auto share = [&n](qsizetype i) { return static_cast<float>(n.at(i).value / 100.0); };
    const auto within = [&n](qsizetype i, double most) { return n.at(i).value <= most; };
    if (kind == u"rgb") {
        for (qsizetype i = 0; i < 3; ++i) {
            if (!within(i, n.at(i).isPercent ? 100.0 : 255.0)) {
                return {};
            }
        }
        const auto channel = [&n](qsizetype i) { return qRound(n.at(i).isPercent ? n.at(i).value * 2.55 : n.at(i).value); };
        return {channel(0), channel(1), channel(2)};
    }
    if (kind == u"cmyk") {
        for (qsizetype i = 0; i < 4; ++i) {
            if (!within(i, 100.0)) {
                return {};
            }
        }
        return QColor::fromCmykF(share(0), share(1), share(2), share(3)).toRgb();
    }
    if (!within(0, 360.0) || !within(1, 100.0) || !within(2, 100.0)) {
        return {};
    }
    const auto hue = static_cast<float>(std::fmod(n.at(0).value, 360.0) / 360.0);
    return (kind == u"hsl" ? QColor::fromHslF(hue, share(1), share(2)) : QColor::fromHsvF(hue, share(1), share(2))).toRgb();
}

std::optional<ReadCode> readFunction(const QString& text)
{
    static const QRegularExpression call(u"\\b(rgba?|hsla?|hs[vb]|cmyk)\\(([^)]*)\\)"_s, QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch match = call.match(text);
    if (!match.hasMatch()) {
        return std::nullopt;
    }
    QString kind = match.captured(1).toLower();
    if (kind == u"hsb") {
        kind = u"hsv"_s;
    }
    if (kind.size() == 4 && kind != u"cmyk") {
        kind.chop(1);
    }
    const std::optional<QList<Number>> numbers = numbersIn(match.captured(2));
    const qsizetype needed = kind == u"cmyk" ? 4 : 3;
    const bool mayFade = kind == u"rgb" || kind == u"hsl";
    if (!numbers || numbers->size() < needed || numbers->size() > needed + (mayFade ? 1 : 0)) {
        return std::nullopt;
    }
    QColor color = fromNumbers(kind, *numbers);
    if (!color.isValid()) {
        return std::nullopt;
    }
    if (numbers->size() > needed) {
        const Number& last = numbers->constLast();
        const double alpha = last.isPercent ? last.value / 100.0 : last.value;
        if (alpha > 1.0) {
            return std::nullopt;
        }
        color.setAlpha(qRound(alpha * 255.0));
        kind += u'a';
    }
    return ReadCode{color, kind};
}

double luminance(const QColor& color)
{
    const auto linear = [](float share) {
        const auto v = static_cast<double>(share);
        return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
    };
    return (0.2126 * linear(color.redF())) + (0.7152 * linear(color.greenF())) + (0.0722 * linear(color.blueF()));
}

} // namespace

const QList<Format>& formats()
{
    static const QList<Format> all{{u"hex"_s, u"HEX"_s},   {u"rgb"_s, u"RGB"_s}, {u"rgba"_s, u"RGBA"_s}, {u"hsl"_s, u"HSL"_s},
                                   {u"hsla"_s, u"HSLA"_s}, {u"hsv"_s, u"HSV"_s}, {u"cmyk"_s, u"CMYK"_s}};
    return all;
}

QString codeOf(const QColor& color, const QString& format)
{
    const QColor c = color.toRgb();
    if (format == u"rgb") {
        return u"rgb("_s + rgbNumbers(c) + u')';
    }
    if (format == u"rgba") {
        return u"rgba("_s + rgbNumbers(c) + u", "_s + alphaNumber(c) + u')';
    }
    if (format == u"hsl") {
        return u"hsl("_s + hslNumbers(c) + u')';
    }
    if (format == u"hsla") {
        return u"hsla("_s + hslNumbers(c) + u", "_s + alphaNumber(c) + u')';
    }
    if (format == u"hsv") {
        return u"hsv(%1, %2%, %3%)"_s.arg(degrees(c.hsvHueF())).arg(percent(c.hsvSaturationF())).arg(percent(c.valueF()));
    }
    if (format == u"cmyk") {
        return u"cmyk(%1%, %2%, %3%, %4%)"_s.arg(percent(c.cyanF()))
            .arg(percent(c.magentaF()))
            .arg(percent(c.yellowF()))
            .arg(percent(c.blackF()));
    }
    return c.name(c.alpha() < 255 ? QColor::HexArgb : QColor::HexRgb);
}

std::optional<ReadCode> readCode(const QString& text)
{
    if (std::optional<ReadCode> found = readFunction(text)) {
        return found;
    }
    static const QRegularExpression hex(u"#([0-9a-f]{8}|[0-9a-f]{6}|[0-9a-f]{3})(?![0-9a-z])"_s,
                                        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression bare(u"^([0-9a-f]{8}|[0-9a-f]{6}|[0-9a-f]{3})$"_s, QRegularExpression::CaseInsensitiveOption);
    const QString trimmed = text.trimmed();
    QRegularExpressionMatch match = hex.match(trimmed);
    if (!match.hasMatch()) {
        match = bare.match(trimmed);
    }
    if (match.hasMatch()) {
        return ReadCode{QColor(QString(u'#' + match.captured(1))), u"hex"_s};
    }
    static const QRegularExpression word(u"^[a-z]+$"_s, QRegularExpression::CaseInsensitiveOption);
    if (word.match(trimmed).hasMatch() && trimmed.compare(u"transparent", Qt::CaseInsensitive) != 0) {
        if (const QColor named = QColor::fromString(trimmed); named.isValid()) {
            return ReadCode{named, u"hex"_s};
        }
    }
    return std::nullopt;
}

QString cssOf(const QColor& color)
{
    return color.alpha() == 255 ? color.name() : codeOf(color, u"rgba"_s);
}

QColor randomColor()
{
    return QColor::fromRgb(QRandomGenerator::global()->generate() | 0xFF000000U);
}

double contrastRatio(const QColor& a, const QColor& b)
{
    const double one = luminance(a);
    const double other = luminance(b);
    return (std::max(one, other) + 0.05) / (std::min(one, other) + 0.05);
}

BestInk bestInkOn(const QColor& color)
{
    const double white = contrastRatio(color, Qt::white);
    const double black = contrastRatio(color, Qt::black);
    return white >= black ? BestInk{Qt::white, white, true} : BestInk{Qt::black, black, false};
}

QString ratioText(double ratio, int decimals)
{
    const double steps = std::pow(10.0, decimals);
    return QString::number(std::floor((ratio * steps) + 1e-6) / steps, 'f', decimals) + u":1"_s;
}

} // namespace colorsmith::core
