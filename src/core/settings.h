#pragma once

#include <QColor>
#include <QSettings>
#include <QString>

namespace colorsmith::core {

/// What the app remembers between runs. The names of the first three groups are those 1.0 and 1.1
/// wrote, so an update keeps them.
class Settings
{
public:
    Settings();
    explicit Settings(const QString& file);

    [[nodiscard]] QColor lastColor() const;
    void setLastColor(const QColor& color);
    [[nodiscard]] QString format() const;
    void setFormat(const QString& id);
    [[nodiscard]] QByteArray windowGeometry() const;
    void setWindowGeometry(const QByteArray& geometry);

    [[nodiscard]] QColor contrastBackground() const;
    void setContrastBackground(const QColor& color);

    [[nodiscard]] bool showsList() const; ///< the palette as a list (the default) or a grid
    void setShowsList(bool list);
    [[nodiscard]] bool isFolded(bool list) const; ///< the sliders, for each view of the palette
    void setFolded(bool list, bool folded);
    /// What the user added to the height of the sliders, in px at the base text size.
    [[nodiscard]] int slidersExtra() const;
    void setSlidersExtra(int px);

    [[nodiscard]] int theme() const;
    void setTheme(int theme);
    [[nodiscard]] double textSize() const;
    void setTextSize(double size);

    [[nodiscard]] QString whatsNewSeen() const;
    void setWhatsNewSeen(const QString& version);
    /// Whether 1.0 or 1.1 has run here.
    [[nodiscard]] bool hasOlderData() const;

private:
    QSettings m_settings;
};

} // namespace colorsmith::core
