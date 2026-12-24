#pragma once

#include <QColor>
#include <QPointer>
#include <QWidget>

class QPainter;

namespace colorsmith::ui {

/// `color` with a thin edge so it is seen on any background, over checks where it is see-through.
void paintSwatch(QPainter* painter, const QRectF& box, const QColor& color, qreal corner);
[[nodiscard]] QColor edgeColor();

/// A sample of a color, `side` px at the base text size. Not a control.
class Chip : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(Chip)

public:
    explicit Chip(int side, QWidget* parent = nullptr);
    ~Chip() override;

    void setColor(const QColor& color);
    /// As wide as its room instead of square.
    void setStretching(bool stretching);
    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    int m_side;
    QColor m_color;
};

/// Hue from left to right, saturation from bottom to top.
class ColorPlane : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(ColorPlane)

public:
    /// The brightness every color on the plane has, 0 to 255.
    static constexpr int kValue = 200;

    explicit ColorPlane(QWidget* parent = nullptr);
    ~ColorPlane() override;

    /// Puts the ring where `color` is. A grey keeps the hue, and black the saturation too, so the ring
    /// does not jump while a color passes through them.
    void setColor(const QColor& color);
    [[nodiscard]] int hue() const { return m_hue; }
    [[nodiscard]] int saturation() const { return m_saturation; }

Q_SIGNALS:
    void picked(const QColor& color);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void pickAt(const QPointF& at);
    void pick(int hue, int saturation);

    int m_hue = 0;
    int m_saturation = 0;
    QColor m_color;
};

/// The brightness of a color, from full at the top to black.
class BrightnessStrip : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(BrightnessStrip)

public:
    explicit BrightnessStrip(QWidget* parent = nullptr);
    ~BrightnessStrip() override;

    void setColor(int hue, int saturation, int value);
    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

Q_SIGNALS:
    void moved(int value);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    void move(int value);

    int m_hue = 0;
    int m_saturation = 0;
    int m_value = 0;
    int m_wheel = 0;
};

/// The current color beside the one its brightness was changed from. Pointing at either shows it large.
class ColorPair : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(ColorPair)

public:
    explicit ColorPair(QWidget* parent = nullptr);
    ~ColorPair() override;

    void setColors(const QColor& current, const QColor& original);
    /// Only the current color, without words, for the folded sliders.
    void setAlone(bool alone);
    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;
    [[nodiscard]] QWidget* largeSample() const { return m_large; }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    bool event(QEvent* event) override;
    void timerEvent(QTimerEvent* event) override;

private:
    void hideLarge();
    [[nodiscard]] bool isOverOriginal(int x) const;

    QColor m_current;
    QColor m_original;
    bool m_alone = false;
    int m_wait = 0;
    bool m_overOriginal = false;
    QPointer<QWidget> m_large;
};

} // namespace colorsmith::ui
