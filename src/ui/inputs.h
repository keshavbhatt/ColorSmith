#pragma once

#include <tk/ui/buttons.h>

#include <QColor>
#include <QKeySequence>
#include <QSpinBox>
#include <QWidget>

#include <functional>

class QLineEdit;
class QMenu;
class QPushButton;
class QTimer;
class QToolButton;

namespace tk::ui {
class LineSlider;
class StatusLine;
} // namespace tk::ui

namespace colorsmith::core {
class PaletteStore;
}

namespace colorsmith::ui {

/// A number box where Shift steps by 10, Alt by 5, Page Up and Down by 25, and Home and End go to
/// the ends.
class NumberBox : public QSpinBox
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(NumberBox)

public:
    NumberBox(const QString& name, int least, int most, QWidget* parent = nullptr);
    ~NumberBox() override;

protected:
    bool event(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
};

/// One part of a color: its name, its number and a slider, all showing the same value.
class ChannelRow : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(ChannelRow)

public:
    ChannelRow(const QString& name, int most, const QString& unit = {}, QWidget* parent = nullptr);
    ~ChannelRow() override;

    [[nodiscard]] int value() const;
    /// Without telling: only the user's changes are told.
    void setValue(int value);
    [[nodiscard]] tk::ui::LineSlider* slider() const { return m_slider; }
    [[nodiscard]] NumberBox* box() const { return m_box; }
    void addWidget(QWidget* widget);

Q_SIGNALS:
    void edited(int value);

private:
    NumberBox* m_box;
    tk::ui::LineSlider* m_slider;
};

/// A button that keeps only its icon where the window is narrow.
class FoldingButton : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(FoldingButton)

public:
    FoldingButton(const QString& icon, const QString& text, const QString& tip, const QKeySequence& key = {}, tk::ui::Kind kind = tk::ui::Kind::Default,
                  QWidget* parent = nullptr);
    ~FoldingButton() override;

    void setFolded(bool folded);
    /// Square at its start, to stand against the button before it.
    void joinStart();
    [[nodiscard]] QPushButton* full() const { return m_full; }
    [[nodiscard]] QToolButton* bare() const { return m_bare; }

Q_SIGNALS:
    void clicked();

private:
    QPushButton* m_full;
    QToolButton* m_bare;
};

/// Opens `menu` under `box` of `widget`, their leading edges in line, or their trailing ones.
void popUnderBox(QMenu* menu, const QWidget* widget, const QRect& box, bool atEnd);
[[nodiscard]] QPixmap swatchPixmap(const QColor& color, int side, qreal ratio);

/// Shows a field as wrong, or right again.
void markWrong(QLineEdit* edit, bool wrong);

/// Where a color can be taken from: the palettes, and the color of the main window.
struct ColorSource
{
    core::PaletteStore* store = nullptr;
    std::function<QColor()> current;
};

/// A color typed as a code. The sample in it opens the palettes, the button at its end copies.
class ColorField : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(ColorField)

public:
    /// `example` is the code its error line gives.
    ColorField(const QString& label, const QString& example, const ColorSource& source, QWidget* parent = nullptr);
    ~ColorField() override;

    [[nodiscard]] QColor color() const { return m_color; }
    void setColor(const QColor& color);
    [[nodiscard]] QLineEdit* edit() const { return m_edit; }
    [[nodiscard]] tk::ui::StatusLine* error() const { return m_error; }
    [[nodiscard]] QToolButton* sample() const { return m_sample; }
    /// A button beside the field, on its line.
    void addWidget(QWidget* widget);
    void openPalettes();

Q_SIGNALS:
    void edited(const QColor& color);
    void copied(const QString& code);

private:
    void take(const QColor& color);
    void showSample();
    void check(bool finished);

    ColorSource m_source;
    QString m_example;
    QColor m_color;
    QLineEdit* m_edit;
    QToolButton* m_sample;
    tk::ui::StatusLine* m_error;
    QWidget* m_line;
    QTimer* m_pause;
};

} // namespace colorsmith::ui
