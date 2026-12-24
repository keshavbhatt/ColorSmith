#include "core/settings.h"

using namespace Qt::StringLiterals;

namespace colorsmith::core {

namespace {

const QString kLastColor = u"last-color"_s;
const QString kFormat = u"output-mode"_s;
const QString kGeometry = u"window-geometry"_s;
const QString kContrastBackground = u"ContrastChecker/BackgroundColor"_s;
const QString kView = u"palette-view"_s;
const QString kFoldedList = u"sliders-folded-in-list"_s;
const QString kFoldedGrid = u"sliders-folded-in-grid"_s;
const QString kSlidersExtra = u"sliders-extra-height"_s;
const QString kTheme = u"theme"_s;
const QString kTextSize = u"text-size"_s;
const QString kWhatsNewSeen = u"whats-new-seen"_s;

} // namespace

Settings::Settings()
    : m_settings(u"Ktechpit"_s, u"ColorSmith"_s)
{}

Settings::Settings(const QString& file)
    : m_settings(file, QSettings::IniFormat)
{}

QColor Settings::lastColor() const
{
    return QColor::fromString(m_settings.value(kLastColor).toString());
}

void Settings::setLastColor(const QColor& color)
{
    m_settings.setValue(kLastColor, color.name(QColor::HexArgb));
}

QString Settings::format() const
{
    return m_settings.value(kFormat, u"hex"_s).toString();
}

void Settings::setFormat(const QString& id)
{
    m_settings.setValue(kFormat, id);
}

QByteArray Settings::windowGeometry() const
{
    return m_settings.value(kGeometry).toByteArray();
}

void Settings::setWindowGeometry(const QByteArray& geometry)
{
    m_settings.setValue(kGeometry, geometry);
}

QColor Settings::contrastBackground() const
{
    const QVariant saved = m_settings.value(kContrastBackground);
    const QColor color = saved.value<QColor>();
    return color.isValid() ? color : QColor::fromString(saved.toString());
}

void Settings::setContrastBackground(const QColor& color)
{
    m_settings.setValue(kContrastBackground, color.name());
}

bool Settings::showsList() const
{
    return m_settings.value(kView, u"list"_s).toString() != u"grid";
}

void Settings::setShowsList(bool list)
{
    m_settings.setValue(kView, list ? u"list"_s : u"grid"_s);
}

bool Settings::isFolded(bool list) const
{
    return m_settings.value(list ? kFoldedList : kFoldedGrid, false).toBool();
}

void Settings::setFolded(bool list, bool folded)
{
    m_settings.setValue(list ? kFoldedList : kFoldedGrid, folded);
}

int Settings::slidersExtra() const
{
    return m_settings.value(kSlidersExtra, 0).toInt();
}

void Settings::setSlidersExtra(int px)
{
    m_settings.setValue(kSlidersExtra, px);
}

int Settings::theme() const
{
    return m_settings.value(kTheme, 0).toInt();
}

void Settings::setTheme(int theme)
{
    m_settings.setValue(kTheme, theme);
}

double Settings::textSize() const
{
    return m_settings.value(kTextSize, 1.0).toDouble();
}

void Settings::setTextSize(double size)
{
    m_settings.setValue(kTextSize, size);
}

QString Settings::whatsNewSeen() const
{
    return m_settings.value(kWhatsNewSeen).toString();
}

void Settings::setWhatsNewSeen(const QString& version)
{
    m_settings.setValue(kWhatsNewSeen, version);
}

bool Settings::hasOlderData() const
{
    return m_settings.contains(kLastColor);
}

} // namespace colorsmith::core
