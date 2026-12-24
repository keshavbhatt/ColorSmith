#pragma once

#include <tk/ui/surfaces.h>

#include <QColor>

class QBoxLayout;
class QComboBox;
class QLineEdit;
class QTimer;
class QToolButton;

namespace tk::ui {
class Field;
class StatusLine;
} // namespace tk::ui

namespace colorsmith::ui {

class BrightnessStrip;
class ChannelRow;
class ColorPair;
class ColorPlane;
class FoldingButton;

/// The current color and every way to change it: by its parts, by eye, or as a code.
class Mixer : public tk::ui::Card
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(Mixer)

public:
    explicit Mixer(QWidget* parent = nullptr);
    ~Mixer() override;

    [[nodiscard]] QColor color() const { return m_color; }
    [[nodiscard]] QColor original() const { return m_original; }
    void setColor(const QColor& color);
    [[nodiscard]] QString format() const;
    void setFormat(const QString& id);
    /// The code as the field shows it.
    [[nodiscard]] QString code() const;
    [[nodiscard]] bool hasWrongCode() const { return m_wrong; }

    /// One line: the color, its format and its code.
    void setFolded(bool folded);
    [[nodiscard]] bool isFolded() const { return m_folded; }
    /// How much lower the card stands folded, in px at the base text size and without the extra room.
    [[nodiscard]] int foldedAway() const;
    void setSmall(bool small);
    /// Room above what the parts need, given to the area, in px at the base text size.
    void setExtra(int px);
    [[nodiscard]] int extra() const { return m_extra; }
    [[nodiscard]] QLineEdit* codeEdit() const { return m_code; }

Q_SIGNALS:
    void colorChanged(const QColor& color);
    void formatChanged(const QString& id);
    void copyAsked();
    void foldAsked();

private:
    enum class From
    {
        Outside,
        Parts,
        Plane,
        Brightness,
        Code,
    };
    void change(const QColor& color, From from, bool tell = true);
    /// Each track shows the color every place on it gives.
    void paintTracks();
    void showCode();
    void readTyped(bool finished);
    void setWrong(bool wrong);
    void arrange();

    QColor m_color;
    QColor m_original;
    bool m_folded = false;
    bool m_small = false;
    bool m_wrong = false;
    int m_extra = 0;

    QWidget* m_mix;
    QBoxLayout* m_mixRow;
    QList<ChannelRow*> m_parts;
    QToolButton* m_solid;
    ColorPair* m_pair;
    ColorPlane* m_plane;
    QWidget* m_byEye;
    BrightnessStrip* m_strip;
    QToolButton* m_brightnessReset;
    ColorPair* m_alone;
    tk::ui::Field* m_formatField;
    QComboBox* m_format;
    tk::ui::Field* m_codeField;
    QLineEdit* m_code;
    FoldingButton* m_copy;
    QToolButton* m_fold;
    tk::ui::StatusLine* m_error;
    QTimer* m_pause;
};

} // namespace colorsmith::ui
