#include "core/palette_store.h"

#include "core/color_names.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QUuid>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace colorsmith::core {

namespace {

constexpr qsizetype kMostRecent = 24;
const QString kPalettesFile = u"/palettes.json"_s;
const QString kRecentFile = u"/recent-colors.json"_s;

QJsonArray codesOf(const QList<PaletteColor>& colors)
{
    QJsonArray codes;
    for (const PaletteColor& one : colors) {
        codes.append(one.color.name(QColor::HexArgb));
    }
    return codes;
}

QList<PaletteColor> colorsFrom(const QJsonArray& codes, const QJsonArray& names = {})
{
    QList<PaletteColor> colors;
    for (qsizetype i = 0; i < codes.size(); ++i) {
        if (const QColor color(codes.at(i).toString()); color.isValid()) {
            colors.append({color, names.at(i).toString()});
        }
    }
    return colors;
}

QByteArray contentOf(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

} // namespace

PaletteStore::PaletteStore(const QString& folder, QObject* parent)
    : QObject(parent)
    , m_folder(folder)
{
    load();
}

PaletteStore::~PaletteStore() = default;

void PaletteStore::load()
{
    const QString recentId = QLatin1StringView(kRecentId);
    const QString standardId = QLatin1StringView(kStandardId);
    Palette recent{recentId, QCoreApplication::translate("Palette", "Recently picked"), PaletteKind::Recent};
    recent.colors = colorsFrom(QJsonDocument::fromJson(contentOf(m_folder + kRecentFile)).array());
    Palette standard{standardId, QCoreApplication::translate("Palette", "Standard HTML colors"), PaletteKind::Standard};
    for (const NamedColor& one : standardColors()) {
        standard.colors.append({one.color, one.name});
    }
    m_palettes = {recent, standard};
    m_current = recentId;

    const QString path = m_folder + kPalettesFile;
    if (!QFile::exists(path)) {
        return;
    }
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(contentOf(path), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        // The next save would write over what may still be saved by hand.
        const QString copy = path + u'.' + QDateTime::currentDateTime().toString(u"yyyyMMdd-HHmmss"_s) + u".damaged"_s;
        if (QFile::copy(path, copy)) {
            m_damagedCopy = copy;
        }
        return;
    }
    const QJsonObject root = document.object();
    const QJsonArray saved = root[u"palettes"_s].toArray();
    for (const QJsonValue& value : saved) {
        Palette palette{value[u"id"_s].toString(), value[u"name"_s].toString()};
        if (palette.id.isEmpty() || find(palette.id) != nullptr) {
            palette.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        }
        palette.colors = colorsFrom(value[u"colors"_s].toArray(), value[u"names"_s].toArray());
        m_palettes.append(palette);
    }
    if (const QString id = root[u"currentPaletteId"_s].toString(); find(id) != nullptr) {
        m_current = id;
    }
}

void PaletteStore::write(const QString& name, const QByteArray& data)
{
    QDir().mkpath(m_folder);
    QSaveFile file(m_folder + name);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit()) {
        qWarning("Could not write %s: %s", qUtf8Printable(file.fileName()), qUtf8Printable(file.errorString()));
        Q_EMIT saveFailed();
    }
}

void PaletteStore::save()
{
    QJsonArray palettes;
    for (const Palette& palette : std::as_const(m_palettes)) {
        if (palette.kind != PaletteKind::Own) {
            continue;
        }
        QJsonObject entry{{u"id"_s, palette.id}, {u"name"_s, palette.name}, {u"colors"_s, codesOf(palette.colors)}};
        if (std::ranges::any_of(palette.colors, [](const PaletteColor& one) { return !one.name.isEmpty(); })) {
            QJsonArray names;
            for (const PaletteColor& one : palette.colors) {
                names.append(one.name);
            }
            entry[u"names"_s] = names;
        }
        palettes.append(entry);
    }
    write(kPalettesFile, QJsonDocument(QJsonObject{{u"currentPaletteId"_s, m_current}, {u"palettes"_s, palettes}}).toJson());
}

void PaletteStore::saveRecent()
{
    write(kRecentFile, QJsonDocument(codesOf(m_palettes.constFirst().colors)).toJson());
}

qsizetype PaletteStore::placeOf(const QString& id) const
{
    const auto it = std::ranges::find(m_palettes, id, &Palette::id);
    return it == m_palettes.end() ? -1 : std::distance(m_palettes.begin(), it);
}

const Palette* PaletteStore::find(const QString& id) const
{
    const qsizetype place = placeOf(id);
    return place < 0 ? nullptr : &m_palettes.at(place);
}

const Palette& PaletteStore::current() const
{
    return m_palettes.at(std::max<qsizetype>(0, placeOf(m_current)));
}

void PaletteStore::setCurrent(const QString& id)
{
    if (id == m_current || find(id) == nullptr) {
        return;
    }
    m_current = id;
    save();
    Q_EMIT currentChanged();
}

QString PaletteStore::create(const QString& name, const QList<PaletteColor>& colors)
{
    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_palettes.append({id, name, PaletteKind::Own, colors});
    m_current = id;
    save();
    Q_EMIT listChanged();
    Q_EMIT currentChanged();
    return id;
}

void PaletteStore::rename(const QString& id, const QString& name)
{
    const qsizetype place = placeOf(id);
    if (place < 0 || m_palettes.at(place).kind != PaletteKind::Own || name.isEmpty()) {
        return;
    }
    m_palettes[place].name = name;
    save();
    Q_EMIT listChanged();
}

int PaletteStore::remove(const QString& id)
{
    const qsizetype place = placeOf(id);
    if (place < 0 || m_palettes.at(place).kind != PaletteKind::Own) {
        return -1;
    }
    m_palettes.removeAt(place);
    const bool wasCurrent = id == m_current;
    if (wasCurrent) {
        // The next of the user's own, else the one before it, else Recently picked.
        const Palette& next = m_palettes.at(std::min(place, m_palettes.size() - 1));
        m_current = next.kind == PaletteKind::Own ? next.id : QString(QLatin1StringView(kRecentId));
    }
    save();
    Q_EMIT listChanged();
    if (wasCurrent) {
        Q_EMIT currentChanged();
    }
    return static_cast<int>(place);
}

void PaletteStore::restore(const Palette& palette, int place)
{
    if (find(palette.id) != nullptr) {
        return;
    }
    m_palettes.insert(std::clamp<qsizetype>(place, 2, m_palettes.size()), palette);
    m_current = palette.id;
    save();
    Q_EMIT listChanged();
    Q_EMIT currentChanged();
}

void PaletteStore::setColors(const QString& id, const QList<PaletteColor>& colors)
{
    const qsizetype place = placeOf(id);
    if (place < 0 || m_palettes.at(place).kind == PaletteKind::Standard || m_palettes.at(place).colors == colors) {
        return;
    }
    m_palettes[place].colors = colors;
    if (m_palettes.at(place).kind == PaletteKind::Recent) {
        saveRecent();
    } else {
        save();
    }
    Q_EMIT colorsChanged(id);
}

void PaletteStore::addRecent(const QColor& color)
{
    if (!color.isValid()) {
        return;
    }
    QList<PaletteColor> colors = m_palettes.constFirst().colors;
    colors.removeIf([&color](const PaletteColor& one) { return one.color.rgba() == color.rgba(); });
    colors.prepend({color});
    colors.resize(std::min(colors.size(), kMostRecent));
    setColors(QLatin1StringView(kRecentId), colors);
}

} // namespace colorsmith::core
