#pragma once

#include "core/palette.h"

#include <QObject>

namespace colorsmith::core {

/// Every palette, kept in two files in `folder`: palettes.json and recent-colors.json. A change is on
/// disk before the call returns, and a write that fails leaves the old file as it was.
class PaletteStore : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(PaletteStore)

public:
    static constexpr auto kRecentId = "recently-picked-colors";
    static constexpr auto kStandardId = "standard-html-colors";

    explicit PaletteStore(const QString& folder, QObject* parent = nullptr);
    ~PaletteStore() override;

    /// The copy a palettes.json that could not be read was moved to; empty when all was well.
    [[nodiscard]] QString damagedCopy() const { return m_damagedCopy; }

    /// Recently picked, the standard colors, then the user's own.
    [[nodiscard]] const QList<Palette>& all() const { return m_palettes; }
    [[nodiscard]] const Palette* find(const QString& id) const;
    [[nodiscard]] const Palette& current() const;
    void setCurrent(const QString& id);

    /// Makes a palette, chooses it and returns its id.
    QString create(const QString& name, const QList<PaletteColor>& colors = {});
    void rename(const QString& id, const QString& name);
    /// Deletes one of the user's palettes and returns where it was, for restore(); -1 if there is none.
    int remove(const QString& id);
    void restore(const Palette& palette, int place);
    /// The colors of a palette that may change (not the standard one).
    void setColors(const QString& id, const QList<PaletteColor>& colors);
    /// Puts `color` first in Recently picked, once.
    void addRecent(const QColor& color);

Q_SIGNALS:
    void listChanged();
    void currentChanged();
    void colorsChanged(const QString& id);
    void saveFailed();

private:
    void load();
    void save();
    void saveRecent();
    void write(const QString& name, const QByteArray& data);
    [[nodiscard]] qsizetype placeOf(const QString& id) const;

    QString m_folder;
    QString m_damagedCopy;
    QList<Palette> m_palettes;
    QString m_current;
};

} // namespace colorsmith::core
