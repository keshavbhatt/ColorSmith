#pragma once

#include <QColor>
#include <QImage>
#include <QObject>
#include <QWidget>

class QPushButton;

namespace colorsmith::ui {

class PickBar;

/// One screen, standing still, with a magnifier at the pointer. All places are pixels of the picture,
/// which has more of them than the widget on a screen that is scaled up.
class StillScreen : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(StillScreen)

public:
    /// `free` is the part of the screen no taskbar covers, in the widget.
    StillScreen(const QImage& picture, const QRect& free, const QString& format, QWidget* parent);
    ~StillScreen() override;

    void aimAtPlace(const QPointF& place) { aimAt(pixelAt(place)); }
    /// Moves the aim there and shows the magnifier.
    void aimAt(const QPoint& pixel);
    [[nodiscard]] QPoint aim() const { return m_aim; }
    [[nodiscard]] QColor color() const;
    [[nodiscard]] QRect loupeBox() const;
    [[nodiscard]] QWidget* bar() const;
    [[nodiscard]] QPushButton* cancelButton() const;
    void rest();

Q_SIGNALS:
    void entered();
    void picked(const QColor& color);
    void cancelled();

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    [[nodiscard]] QPoint pixelAt(const QPointF& place) const;
    [[nodiscard]] QPointF placeOf(const QPoint& pixel) const;
    [[nodiscard]] QString code() const;
    void moveBy(int x, int y);
    void placeBar();
    void makeWay();

    QImage m_picture;
    QRect m_free;
    QString m_format;
    PickBar* m_bar;
    QPoint m_aim;
    QPoint m_sentTo{-1, -1};
    int m_textWidth = 0;
    bool m_aiming = false;
    bool m_barLow = false;
};

/// Picks a color from a still picture of every screen, where the desktop has no picking to ask for.
class StillPicker : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(StillPicker)

public:
    explicit StillPicker(QWidget* window);
    ~StillPicker() override;

    /// `format` is how the magnifier writes the color.
    void pickColor(const QString& format);
    [[nodiscard]] QList<StillScreen*> screens() const { return m_screens; }

Q_SIGNALS:
    void colorPicked(const QColor& color);
    void cancelled();
    void errorOccurred(const QString& message);

private:
    void close();

    QWidget* m_window;
    QList<StillScreen*> m_screens;
};

} // namespace colorsmith::ui
