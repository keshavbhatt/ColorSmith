#include "ui/still_picker.h"

#include "core/color_codes.h"
#include "ui/color_parts.h"

#include <tk/ui/ui.h>

#include <QCursor>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QScreen>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;
using namespace tk::ui;

namespace colorsmith::ui {

namespace {

constexpr int kReach = 5; // pixels shown at each side of the aim
constexpr int kAcross = (2 * kReach) + 1;
constexpr int kCell = 12;
constexpr int kSample = 20;
constexpr int kAway = 24;
constexpr int kAimArm = 8;
constexpr int kBarZone = 120;

void paintPanel(QPainter* p, const QRectF& box)
{
    p->setPen(QPen(tokens().borderRaised, 1.0));
    p->setBrush(tokens().elevated);
    p->drawRoundedRect(box.adjusted(0.5, 0.5, -0.5, -0.5), radius::card(), radius::card());
}

} // namespace

/// What to do, and the way out.
class PickBar : public QWidget
{
public:
    explicit PickBar(QWidget* parent)
        : QWidget(parent)
        , m_cancel(button(StillScreen::tr("Cancel"), Kind::Default, Size::Default, {}, this))
    {
        setCursor(Qt::ArrowCursor);
        auto* row = new QHBoxLayout(this);
        row->setContentsMargins(gap::groups(), gap::related(), gap::related(), gap::related());
        row->setSpacing(gap::groups());
        row->addWidget(label(StillScreen::tr("Click to pick a color. Arrow keys move one pixel."), Role::Body, Tone::Text, this));
        row->addWidget(m_cancel);
        m_cancel->setToolTip(tipWithKey(StillScreen::tr("Stop picking"), Qt::Key_Escape));
        m_cancel->setFocusPolicy(Qt::NoFocus);
    }

    [[nodiscard]] QPushButton* cancel() const { return m_cancel; }

protected:
    void paintEvent(QPaintEvent* /*event*/) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        paintPanel(&p, rect());
    }
    void mousePressEvent(QMouseEvent* event) override { event->accept(); }

private:
    QPushButton* m_cancel;
};

// ---- StillScreen ----

StillScreen::StillScreen(const QImage& picture, const QRect& free, const QString& format, QWidget* parent)
    : QWidget(parent, Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint)
    , m_picture(picture.convertToFormat(QImage::Format_RGB32))
    , m_free(free)
    , m_format(format)
    , m_bar(new PickBar(this))
{
    m_picture.setDevicePixelRatio(1.0);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setWindowTitle(tr("Pick color"));
    setAccessibleName(tr("Pick a color from the screen"));
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setCursor(Qt::BlankCursor);
    m_bar->hide();
    connect(m_bar->cancel(), &QPushButton::clicked, this, &StillScreen::cancelled);
}

StillScreen::~StillScreen() = default;

QWidget* StillScreen::bar() const
{
    return m_bar;
}

QPushButton* StillScreen::cancelButton() const
{
    return m_bar->cancel();
}

QPoint StillScreen::pixelAt(const QPointF& place) const
{
    return {std::clamp(int(place.x() * m_picture.width() / std::max(1, width())), 0, m_picture.width() - 1),
            std::clamp(int(place.y() * m_picture.height() / std::max(1, height())), 0, m_picture.height() - 1)};
}

QPointF StillScreen::placeOf(const QPoint& pixel) const
{
    return {(pixel.x() + 0.5) * width() / m_picture.width(), (pixel.y() + 0.5) * height() / m_picture.height()};
}

QColor StillScreen::color() const
{
    return m_picture.pixelColor(m_aim);
}

QString StillScreen::code() const
{
    return core::codeOf(color(), m_format);
}

void StillScreen::aimAt(const QPoint& pixel)
{
    m_aim = {std::clamp(pixel.x(), 0, m_picture.width() - 1), std::clamp(pixel.y(), 0, m_picture.height() - 1)};
    m_aiming = true;
    m_textWidth = std::max(m_textWidth, QFontMetrics(tk::ui::font(Role::Mono)).horizontalAdvance(code()));
    setAccessibleDescription(code());
    m_bar->show();
    makeWay();
    update();
}

void StillScreen::rest()
{
    m_aiming = false;
    m_bar->hide();
    update();
}

void StillScreen::makeWay()
{
    // It leaves only when the aim comes from beside it: whoever goes straight for Cancel finds it there.
    const QPoint at = placeOf(m_aim).toPoint();
    const QRect bar = m_bar->geometry();
    const bool beside = at.x() < bar.left() || at.x() > bar.right();
    const int zone = scaled(kBarZone);
    if (beside && (m_barLow ? at.y() > m_free.bottom() - zone : at.y() < m_free.top() + zone)) {
        m_barLow = !m_barLow;
        placeBar();
    }
}

void StillScreen::placeBar()
{
    m_bar->adjustSize();
    m_bar->move(m_free.center().x() - (m_bar->width() / 2),
                m_barLow ? m_free.bottom() - gap::groups() - m_bar->height() : m_free.top() + gap::groups());
}

void StillScreen::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    placeBar();
}

void StillScreen::enterEvent(QEnterEvent* event)
{
    Q_EMIT entered();
    aimAt(pixelAt(event->position()));
}

void StillScreen::mouseMoveEvent(QMouseEvent* event)
{
    // The pointer follows the arrow keys, but it cannot stand on every pixel of a scaled screen.
    if (event->globalPosition().toPoint() == m_sentTo) {
        return;
    }
    m_sentTo = {-1, -1};
    aimAt(pixelAt(event->position()));
}

void StillScreen::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::RightButton) {
        Q_EMIT cancelled();
    } else if (event->button() == Qt::LeftButton) {
        if (event->globalPosition().toPoint() != m_sentTo) {
            aimAt(pixelAt(event->position()));
        }
        Q_EMIT picked(color());
    }
}

void StillScreen::moveBy(int x, int y)
{
    aimAt(m_aim + QPoint(x, y));
    m_sentTo = mapToGlobal(QPoint(int(placeOf(m_aim).x()), int(placeOf(m_aim).y())));
    QCursor::setPos(screen(), m_sentTo);
}

bool StillScreen::event(QEvent* event)
{
    if (event->type() == QEvent::ShortcutOverride) {
        event->accept(); // the main window's shortcuts, Esc among them, rest while picking
        return true;
    }
    return QWidget::event(event);
}

void StillScreen::keyPressEvent(QKeyEvent* event)
{
    const int step = (event->modifiers() & Qt::ShiftModifier) != 0 ? 10 : 1;
    switch (event->key()) {
    case Qt::Key_Escape: Q_EMIT cancelled(); break;
    case Qt::Key_Return:
    case Qt::Key_Enter:
    case Qt::Key_Space:
        if (m_aiming) {
            Q_EMIT picked(color());
        }
        break;
    case Qt::Key_Left: moveBy(-step, 0); break;
    case Qt::Key_Right: moveBy(step, 0); break;
    case Qt::Key_Up: moveBy(0, -step); break;
    case Qt::Key_Down: moveBy(0, step); break;
    default: QWidget::keyPressEvent(event);
    }
}

QRect StillScreen::loupeBox() const
{
    const int inner = std::max(scaled(kCell) * kAcross, scaled(kSample) + gap::related() + m_textWidth);
    const QSize box(inner + (2 * gap::related()), (scaled(kCell) * kAcross) + scaled(kSample) + (3 * gap::related()));
    const QPoint at = placeOf(m_aim).toPoint();
    const int away = scaled(kAway);
    const int x = at.x() + away + box.width() > width() ? at.x() - away - box.width() : at.x() + away;
    const int y = at.y() + away + box.height() > height() ? at.y() - away - box.height() : at.y() + away;
    return {QPoint(std::max(0, x), std::max(0, y)), box};
}

void StillScreen::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p(this);
    p.drawImage(rect(), m_picture);
    if (!m_aiming) {
        return;
    }
    const QPointF at = placeOf(m_aim);
    for (const auto& [ink, thick] : {std::pair(QColor(0, 0, 0, 160), 3.0), std::pair(QColor(Qt::white), 1.0)}) {
        p.setPen(QPen(ink, thick, Qt::SolidLine, Qt::FlatCap));
        p.drawLine(at - QPointF(kAimArm, 0), at + QPointF(kAimArm, 0));
        p.drawLine(at - QPointF(0, kAimArm), at + QPointF(0, kAimArm));
    }

    const QRect box = loupeBox();
    p.setRenderHint(QPainter::Antialiasing);
    paintPanel(&p, box);
    p.setRenderHint(QPainter::Antialiasing, false);
    const int cell = scaled(kCell);
    const QRect grid(box.left() + ((box.width() - (cell * kAcross)) / 2), box.top() + gap::related(), cell * kAcross, cell * kAcross);
    p.fillRect(grid, Qt::black); // past the edge of the screen
    for (int row = 0; row < kAcross; ++row) {
        for (int column = 0; column < kAcross; ++column) {
            const QPoint pixel = m_aim + QPoint(column - kReach, row - kReach);
            if (m_picture.rect().contains(pixel)) {
                p.fillRect(QRect(grid.left() + (column * cell), grid.top() + (row * cell), cell, cell), m_picture.pixelColor(pixel));
            }
        }
    }
    p.setPen(QColor(127, 127, 127, 90));
    for (int line = 1; line < kAcross; ++line) {
        p.drawLine(grid.left() + (line * cell), grid.top(), grid.left() + (line * cell), grid.bottom());
        p.drawLine(grid.left(), grid.top() + (line * cell), grid.right(), grid.top() + (line * cell));
    }
    const QRect middle(grid.left() + (kReach * cell), grid.top() + (kReach * cell), cell, cell);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(Qt::black, 1.0));
    p.drawRect(middle.adjusted(-2, -2, 2, 2));
    p.setPen(QPen(Qt::white, 2.0));
    p.drawRect(middle);

    const QRect sample(box.left() + gap::related(), grid.bottom() + 1 + gap::related(), scaled(kSample), scaled(kSample));
    paintSwatch(&p, sample, color(), std::min<qreal>(radius::control, sample.height() / 4.0));
    p.setFont(tk::ui::font(Role::Mono));
    p.setPen(tokens().text);
    p.drawText(QRect(sample.right() + 1 + gap::related(), sample.top(), box.right() - sample.right() - gap::related(), sample.height()),
               int(Qt::AlignLeft | Qt::AlignVCenter), code());
}

// ---- StillPicker ----

StillPicker::StillPicker(QWidget* window)
    : QObject(window)
    , m_window(window)
{
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, [this] {
        if (!m_screens.isEmpty()) {
            close();
            Q_EMIT cancelled();
        }
    });
    // Behind another program's window the pictures would cover the screen with no key to end them.
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state != Qt::ApplicationActive && !m_screens.isEmpty()) {
            close();
            Q_EMIT cancelled();
        }
    });
}

StillPicker::~StillPicker() = default;

void StillPicker::pickColor(const QString& format)
{
    if (!m_screens.isEmpty()) {
        return;
    }
    // Every picture is taken before the first one covers anything.
    QList<std::pair<QScreen*, QImage>> pictures;
    const QList<QScreen*> all = QGuiApplication::screens();
    for (QScreen* screen : all) {
        const QImage picture = screen->grabWindow(0).toImage();
        if (picture.isNull()) {
            Q_EMIT errorOccurred(tr("The screen could not be read. Try again."));
            return;
        }
        pictures.append({screen, picture});
    }
    for (const auto& [screen, picture] : std::as_const(pictures)) {
        const QRect whole = screen->geometry();
        auto* still = new StillScreen(picture, screen->availableGeometry().translated(-whole.topLeft()), format, m_window);
        m_screens.append(still);
        connect(still, &StillScreen::entered, this, [this, still] {
            for (StillScreen* other : std::as_const(m_screens)) {
                if (other != still) {
                    other->rest();
                }
            }
            still->activateWindow();
            still->setFocus();
        });
        connect(still, &StillScreen::picked, this, [this](const QColor& color) {
            close();
            Q_EMIT colorPicked(color);
        });
        connect(still, &StillScreen::cancelled, this, [this] {
            close();
            Q_EMIT cancelled();
        });
        still->setScreen(screen);
        still->setGeometry(whole);
        still->show();
    }
    const QPoint pointer = QCursor::pos();
    for (StillScreen* still : std::as_const(m_screens)) {
        if (still->geometry().contains(pointer) || m_screens.size() == 1) {
            still->activateWindow();
            still->setFocus();
            still->aimAtPlace(still->mapFromGlobal(pointer));
        }
    }
}

void StillPicker::close()
{
    const auto screens = std::exchange(m_screens, {});
    for (StillScreen* still : screens) {
        still->disconnect(this);
        still->hide();
        still->deleteLater();
    }
    m_window->activateWindow();
}

} // namespace colorsmith::ui
