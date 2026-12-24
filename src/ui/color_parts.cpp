#include "ui/color_parts.h"

#include "core/color_codes.h"

#include <tk/ui/ui.h>

#include <QEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QTimerEvent>

#include <algorithm>

using namespace Qt::StringLiterals;
using namespace tk::ui;

namespace colorsmith::ui {

namespace {

constexpr int kRing = 16;
constexpr int kStripWidth = 24;
constexpr int kStripReach = 3; // the knob stands out this much at each side
constexpr int kStripKnob = 8;
constexpr int kLargeSample = 200;
constexpr int kHoverWait = 350;

int stepFor(const QKeyEvent* event)
{
    return (event->modifiers() & Qt::ShiftModifier) != 0 ? 10 : 1;
}

void followScale(QWidget* widget)
{
    QObject::connect(notifier(), &StyleNotifier::scaleChanged, widget, &QWidget::updateGeometry);
}

class LargeSample : public QWidget
{
public:
    LargeSample(const QColor& color, QWidget* window)
        : QWidget(window)
        , m_color(color)
    {
        setObjectName(u"largeSample"_s);
        setProperty("floating", true);
        setAttribute(Qt::WA_TransparentForMouseEvents);
        const int side = scaled(kLargeSample);
        resize(QSize(side, side).grownBy(shadowMargins()));
    }

protected:
    void paintEvent(QPaintEvent* /*event*/) override
    {
        QPainter p(this);
        const QRectF box = QRectF(rect()).marginsRemoved(shadowMargins());
        paintShadow(&p, box, radius::card());
        paintSwatch(&p, box, m_color, radius::card());
    }

private:
    QColor m_color;
};

} // namespace

QColor edgeColor()
{
    QColor edge = tokens().text;
    edge.setAlphaF(0.22F);
    return edge;
}

void paintSwatch(QPainter* painter, const QRectF& box, const QColor& color, qreal corner)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    if (color.alpha() < 255) {
        paintChecks(painter, box, corner);
    }
    painter->setPen(Qt::NoPen);
    painter->setBrush(color);
    painter->drawRoundedRect(box, corner, corner);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(edgeColor(), 1.0));
    painter->drawRoundedRect(box.adjusted(0.5, 0.5, -0.5, -0.5), corner - 0.5, corner - 0.5);
    painter->restore();
}

// ---- Chip ----

Chip::Chip(int side, QWidget* parent)
    : QWidget(parent)
    , m_side(side)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    followScale(this);
}

Chip::~Chip() = default;

void Chip::setColor(const QColor& color)
{
    m_color = color;
    update();
}

void Chip::setStretching(bool stretching)
{
    setSizePolicy(stretching ? QSizePolicy::Expanding : QSizePolicy::Fixed, QSizePolicy::Fixed);
}

QSize Chip::sizeHint() const
{
    return {scaled(m_side), scaled(m_side)};
}

void Chip::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p(this);
    paintSwatch(&p, rect(), m_color, std::min<qreal>(radius::control, height() / 4.0));
}

// ---- ColorPlane ----

ColorPlane::ColorPlane(QWidget* parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setAccessibleName(tr("Hue and saturation"));
    setToolTip(tr("Hue from left to right, saturation from bottom to top"));
}

ColorPlane::~ColorPlane() = default;

void ColorPlane::setColor(const QColor& color)
{
    m_color = color;
    if (color.hsvHue() >= 0) {
        m_hue = color.hsvHue();
    }
    if (color.value() > 0) {
        m_saturation = color.hsvSaturation();
    }
    setAccessibleDescription(tr("Hue %1, saturation %2%").arg(m_hue).arg(qRound(m_saturation / 2.55)));
    update();
}

void ColorPlane::pick(int hue, int saturation)
{
    m_hue = std::clamp(hue, 0, 359);
    m_saturation = std::clamp(saturation, 0, 255);
    Q_EMIT picked(QColor::fromHsv(m_hue, m_saturation, kValue).toRgb());
}

void ColorPlane::pickAt(const QPointF& at)
{
    const double x = std::clamp(at.x() / std::max(1, width() - 1), 0.0, 1.0);
    const double y = std::clamp(at.y() / std::max(1, height() - 1), 0.0, 1.0);
    pick(qRound((1.0 - x) * 359.0), qRound((1.0 - y) * 255.0));
}

void ColorPlane::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        pickAt(event->position());
    }
}

void ColorPlane::mouseMoveEvent(QMouseEvent* event)
{
    if ((event->buttons() & Qt::LeftButton) != 0) {
        pickAt(event->position());
    }
}

void ColorPlane::keyPressEvent(QKeyEvent* event)
{
    const int step = stepFor(event);
    switch (event->key()) {
    case Qt::Key_Left: pick(m_hue + step, m_saturation); break;
    case Qt::Key_Right: pick(m_hue - step, m_saturation); break;
    case Qt::Key_Up: pick(m_hue, m_saturation + step); break;
    case Qt::Key_Down: pick(m_hue, m_saturation - step); break;
    default: QWidget::keyPressEvent(event);
    }
}

void ColorPlane::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QPainterPath shape;
    shape.addRoundedRect(rect(), radius::control, radius::control);
    QLinearGradient hues(0, 0, width(), 0);
    for (int sixth = 0; sixth <= 6; ++sixth) {
        hues.setColorAt(sixth / 6.0, QColor::fromHsv((360 - (sixth * 60)) % 360, 255, kValue));
    }
    p.fillPath(shape, hues);
    QLinearGradient grey(0, 0, 0, height());
    grey.setColorAt(0.0, QColor(kValue, kValue, kValue, 0));
    grey.setColorAt(1.0, QColor(kValue, kValue, kValue));
    p.fillPath(shape, grey);

    const double half = scaled(kRing) / 2.0;
    const QPointF at(std::clamp((359 - m_hue) / 359.0 * width(), half + 1, width() - half - 1),
                     std::clamp((1.0 - (m_saturation / 255.0)) * height(), half + 1, height() - half - 1));
    QColor solid = m_color;
    solid.setAlpha(255);
    p.setPen(QPen(QColor(0, 0, 0, 150), 1.0));
    p.setBrush(solid);
    p.drawEllipse(at, half + 0.5, half + 0.5);
    p.setPen(QPen(Qt::white, 2.0));
    p.drawEllipse(at, half - 1.0, half - 1.0);
}

// ---- BrightnessStrip ----

BrightnessStrip::BrightnessStrip(QWidget* parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    setAccessibleName(tr("Brightness"));
    setToolTip(tr("Brightness"));
    followScale(this);
}

BrightnessStrip::~BrightnessStrip() = default;

void BrightnessStrip::setColor(int hue, int saturation, int value)
{
    m_hue = hue;
    m_saturation = saturation;
    m_value = value;
    setAccessibleDescription(u"%1%"_s.arg(qRound(value / 2.55)));
    update();
}

QSize BrightnessStrip::sizeHint() const
{
    return {scaled(kStripWidth + (2 * kStripReach)), scaled(120)};
}

QSize BrightnessStrip::minimumSizeHint() const
{
    return {sizeHint().width(), scaled(60)};
}

void BrightnessStrip::move(int value)
{
    const int next = std::clamp(value, 0, 255);
    if (next != m_value) {
        m_value = next;
        update();
        Q_EMIT moved(next);
    }
}

void BrightnessStrip::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        move(qRound((1.0 - (event->position().y() / std::max(1, height() - 1))) * 255.0));
    }
}

void BrightnessStrip::mouseMoveEvent(QMouseEvent* event)
{
    if ((event->buttons() & Qt::LeftButton) != 0) {
        move(qRound((1.0 - (event->position().y() / std::max(1, height() - 1))) * 255.0));
    }
}

void BrightnessStrip::keyPressEvent(QKeyEvent* event)
{
    switch (event->key()) {
    case Qt::Key_Up:
    case Qt::Key_Right: move(m_value + stepFor(event)); break;
    case Qt::Key_Down:
    case Qt::Key_Left: move(m_value - stepFor(event)); break;
    case Qt::Key_PageUp: move(m_value + 25); break;
    case Qt::Key_PageDown: move(m_value - 25); break;
    case Qt::Key_Home: move(255); break;
    case Qt::Key_End: move(0); break;
    default: QWidget::keyPressEvent(event);
    }
}

void BrightnessStrip::wheelEvent(QWheelEvent* event)
{
    if (!hasFocus()) {
        event->ignore(); // the page scrolls
        return;
    }
    constexpr int kNotch = 120;
    m_wheel += event->angleDelta().y();
    const int notches = m_wheel / kNotch;
    m_wheel -= notches * kNotch;
    move(m_value + (notches * 5));
    event->accept();
}

void BrightnessStrip::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const int reach = scaled(kStripReach);
    const QRectF strip = QRectF(rect()).adjusted(reach, 0, -reach, 0);
    QLinearGradient shades(strip.topLeft(), strip.bottomLeft());
    shades.setColorAt(0.0, QColor::fromHsv(m_hue, m_saturation, 255));
    shades.setColorAt(1.0, Qt::black);
    p.setPen(QPen(edgeColor(), 1.0));
    p.setBrush(shades);
    p.drawRoundedRect(strip.adjusted(0.5, 0.5, -0.5, -0.5), radius::control, radius::control);
    const double knob = scaled(kStripKnob);
    const double y = std::clamp((1.0 - (m_value / 255.0)) * height(), (knob / 2) + 1, height() - (knob / 2) - 1);
    p.setPen(QPen(QColor(0, 0, 0, 140), 1.0));
    p.setBrush(Qt::white);
    p.drawRoundedRect(QRectF(0.5, y - (knob / 2), width() - 1, knob), knob / 2, knob / 2);
}

// ---- ColorPair ----

ColorPair::ColorPair(QWidget* parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    followScale(this);
}

ColorPair::~ColorPair()
{
    delete m_large;
}

void ColorPair::setColors(const QColor& current, const QColor& original)
{
    if (current == m_current && original == m_original) {
        return;
    }
    m_current = current;
    m_original = original;
    setAccessibleName(m_alone ? tr("Current color %1").arg(core::codeOf(current, u"hex"_s))
                              : tr("Current color %1, original color %2")
                                    .arg(core::codeOf(current, u"hex"_s), core::codeOf(original, u"hex"_s)));
    hideLarge();
    update();
}

void ColorPair::setAlone(bool alone)
{
    m_alone = alone;
    setSizePolicy(alone ? QSizePolicy::Fixed : QSizePolicy::Expanding, QSizePolicy::Fixed);
    updateGeometry();
}

QSize ColorPair::sizeHint() const
{
    return m_alone ? QSize(scaled(56), size::control()) : QSize(scaled(220), scaled(46));
}

QSize ColorPair::minimumSizeHint() const
{
    return m_alone ? sizeHint() : QSize(scaled(140), scaled(46));
}

bool ColorPair::isOverOriginal(int x) const
{
    return !m_alone && (x >= width() / 2) != isRightToLeft();
}

void ColorPair::mouseMoveEvent(QMouseEvent* event)
{
    const bool original = isOverOriginal(qRound(event->position().x()));
    if (m_large != nullptr && original == m_overOriginal) {
        return;
    }
    hideLarge();
    m_overOriginal = original;
    m_wait = startTimer(kHoverWait);
}

void ColorPair::leaveEvent(QEvent* /*event*/)
{
    hideLarge();
}

bool ColorPair::event(QEvent* event)
{
    if (event->type() == QEvent::Hide || event->type() == QEvent::MouseButtonPress) {
        hideLarge();
    }
    return QWidget::event(event);
}

void ColorPair::hideLarge()
{
    if (m_wait != 0) {
        killTimer(m_wait);
        m_wait = 0;
    }
    delete m_large;
}

void ColorPair::timerEvent(QTimerEvent* event)
{
    if (event->timerId() != m_wait) {
        QWidget::timerEvent(event);
        return;
    }
    hideLarge();
    m_large = new LargeSample(m_overOriginal ? m_original : m_current, window());
    const QMargins shadow = shadowMargins();
    const int x = isOverOriginal(width() - 1) == m_overOriginal && !m_alone ? width() / 2 : 0;
    const QPoint under = mapTo(window(), QPoint(x, height() + gap::small()));
    QRect box(under - QPoint(shadow.left(), shadow.top()), m_large->size());
    if (box.bottom() > window()->height()) {
        box.moveBottom(mapTo(window(), QPoint(0, 0)).y() - gap::small() + shadow.bottom());
    }
    box.moveLeft(std::clamp(box.left(), 0, std::max(0, window()->width() - box.width())));
    m_large->setGeometry(box);
    m_large->show();
    m_large->raise();
}

void ColorPair::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF box = rect();
    if (m_alone) {
        paintSwatch(&p, box, m_current, radius::control);
        return;
    }
    QPainterPath shape;
    shape.addRoundedRect(box, radius::control, radius::control);
    if (m_current.alpha() < 255 || m_original.alpha() < 255) {
        paintChecks(&p, box, radius::control);
    }
    p.setFont(tk::ui::font(Role::Small));
    const auto half = [&](const QColor& color, const QString& words, bool atStart) {
        const bool left = atStart != isRightToLeft();
        const QRectF part(left ? 0 : width() / 2, 0, left ? width() / 2 : width() - (width() / 2), height());
        p.setClipRect(part);
        p.fillPath(shape, color);
        p.setPen(color.alpha() < 128 ? QColor(Qt::black) : core::bestInkOn(color).color);
        p.drawText(part.adjusted(pad::row(), 0, -pad::row(), 0), int((isRightToLeft() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter), words);
    };
    half(m_current, tr("Current"), true);
    half(m_original, tr("Original"), false);
    p.setClipping(false);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(edgeColor(), 1.0));
    p.drawRoundedRect(box.adjusted(0.5, 0.5, -0.5, -0.5), radius::control - 0.5, radius::control - 0.5);
}

} // namespace colorsmith::ui
