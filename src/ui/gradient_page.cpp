#include "ui/gradient_page.h"

#include "core/color_codes.h"
#include "ui/color_parts.h"
#include "ui/sheets.h"

#include <tk/ui/ui.h>

#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHelpEvent>
#include <QImageWriter>
#include <QKeyEvent>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QToolTip>
#include <QUrl>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;
using namespace tk::ui;

namespace colorsmith::ui {

namespace {

constexpr int kBarHeight = 24;
constexpr int kHandleWidth = 18;
constexpr int kHandleTop = 18;
constexpr int kHandleHeight = 24;
constexpr int kSideWidth = 300;

QString lastFolder(QStandardPaths::StandardLocation place)
{
    const QString folder = QStandardPaths::writableLocation(place);
    return folder.isEmpty() ? QDir::homePath() : folder;
}

} // namespace

// ---- StopsBar ----

StopsBar::StopsBar(QWidget* parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setProperty("noFocusRing", true); // the ring goes around the chosen stop
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setMouseTracking(true);
    setAccessibleName(tr("Color stops"));
    connect(notifier(), &StyleNotifier::scaleChanged, this, &QWidget::updateGeometry);
}

StopsBar::~StopsBar() = default;

QSize StopsBar::sizeHint() const
{
    return {scaled(300), scaled(kHandleTop + kHandleHeight) + 5};
}

QSize StopsBar::minimumSizeHint() const
{
    return {scaled(160), sizeHint().height()};
}

QRect StopsBar::bar() const
{
    const int side = (scaled(kHandleWidth) / 2) + 5;
    return {side, 0, width() - (2 * side), scaled(kBarHeight)};
}

QRect StopsBar::handleBox(int stop) const
{
    const QRect box = bar();
    const int middle = box.left() + qRound(box.width() * m_gradient.stops().at(stop).at / 100.0);
    return {middle - (scaled(kHandleWidth) / 2), scaled(kHandleTop), scaled(kHandleWidth), scaled(kHandleHeight)};
}

int StopsBar::placeOf(int x) const
{
    return std::clamp(qRound((x - bar().left()) * 100.0 / std::max(1, bar().width())), 0, 100);
}

int StopsBar::stopAt(const QPoint& at) const
{
    // The chosen one lies over the others.
    if (handleBox(m_chosen).adjusted(-3, -3, 3, 3).contains(at)) {
        return m_chosen;
    }
    for (int i = 0; i < m_gradient.stops().size(); ++i) {
        if (handleBox(i).adjusted(-3, -3, 3, 3).contains(at)) {
            return i;
        }
    }
    return -1;
}

void StopsBar::setGradient(const core::Gradient& gradient, int chosen)
{
    m_gradient = gradient;
    m_chosen = chosen;
    describe();
    update();
}

void StopsBar::describe()
{
    const core::Stop& stop = m_gradient.stops().at(m_chosen);
    setAccessibleDescription(tr("Stop %1 of %2, %3 at %4%")
                                 .arg(m_chosen + 1)
                                 .arg(m_gradient.stops().size())
                                 .arg(core::codeOf(stop.color, u"hex"_s))
                                 .arg(stop.at));
}

void StopsBar::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF box = bar();
    QPainterPath shape;
    shape.addRoundedRect(box, radius::xs, radius::xs);
    paintChecks(&p, box, radius::xs);
    p.save();
    p.setClipPath(shape);
    core::Gradient(m_gradient.stops(), false, 0).paint(&p, box);
    p.restore();
    p.setPen(QPen(edgeColor(), 1.0));
    p.drawRoundedRect(box.adjusted(0.5, 0.5, -0.5, -0.5), radius::xs, radius::xs);

    const auto handle = [&](int i) {
        const QRectF at = handleBox(i);
        const QColor color = m_gradient.stops().at(i).color;
        if (i == m_chosen) {
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(tokens(this).focus, 2.0));
            p.drawRoundedRect(at.adjusted(-3, -3, 3, 3), radius::xs + 3, radius::xs + 3);
        }
        p.setPen(QPen(QColor(0, 0, 0, 128), 1.0));
        p.setBrush(Qt::white);
        p.drawRoundedRect(at.adjusted(-0.5, -0.5, 0.5, 0.5), radius::xs, radius::xs);
        const QRectF inside = at.adjusted(2, 2, -2, -2);
        if (color.alpha() < 255) {
            paintChecks(&p, inside, 2);
        }
        p.setPen(Qt::NoPen);
        p.setBrush(color);
        p.drawRoundedRect(inside, 2, 2);
    };
    for (int i = 0; i < m_gradient.stops().size(); ++i) {
        if (i != m_chosen) {
            handle(i);
        }
    }
    handle(m_chosen);
}

void StopsBar::mousePressEvent(QMouseEvent* event)
{
    const int stop = event->button() == Qt::LeftButton ? stopAt(event->pos()) : -1;
    if (stop < 0) {
        return;
    }
    m_dragging = true;
    m_grab = event->pos().x() - handleBox(stop).center().x();
    Q_EMIT chosen(stop);
}

void StopsBar::mouseMoveEvent(QMouseEvent* event)
{
    if (m_dragging && (event->buttons() & Qt::LeftButton) != 0) {
        const int at = placeOf(event->pos().x() - m_grab);
        if (at != m_gradient.stops().at(m_chosen).at) {
            Q_EMIT moved(m_chosen, at);
        }
    }
}

void StopsBar::mouseReleaseEvent(QMouseEvent* /*event*/)
{
    m_dragging = false;
}

void StopsBar::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && stopAt(event->pos()) < 0) {
        Q_EMIT addAsked(placeOf(event->pos().x()));
    }
}

void StopsBar::keyPressEvent(QKeyEvent* event)
{
    const int at = m_gradient.stops().at(m_chosen).at;
    const int step = (event->modifiers() & Qt::ShiftModifier) != 0 ? 10 : 1;
    const auto last = static_cast<int>(m_gradient.stops().size()) - 1;
    switch (event->key()) {
    case Qt::Key_Left: Q_EMIT moved(m_chosen, at - step); break;
    case Qt::Key_Right: Q_EMIT moved(m_chosen, at + step); break;
    case Qt::Key_Up:
    case Qt::Key_PageUp: Q_EMIT chosen(std::max(0, m_chosen - 1)); break;
    case Qt::Key_Down:
    case Qt::Key_PageDown: Q_EMIT chosen(std::min(last, m_chosen + 1)); break;
    case Qt::Key_Home: Q_EMIT chosen(0); break;
    case Qt::Key_End: Q_EMIT chosen(last); break;
    case Qt::Key_Delete: Q_EMIT removeAsked(); break;
    default: QWidget::keyPressEvent(event);
    }
}

bool StopsBar::event(QEvent* event)
{
    if (event->type() == QEvent::ToolTip) {
        const auto* help = static_cast<QHelpEvent*>(event);
        const int stop = stopAt(help->pos());
        const QString tip = stop < 0 ? tr("Double-click to add a stop")
                                     : tr("%1 at %2%. Drag to move").arg(core::codeOf(m_gradient.stops().at(stop).color, u"hex"_s)).arg(m_gradient.stops().at(stop).at);
        QToolTip::showText(help->globalPos(), plainTip(tip), this);
        return true;
    }
    return QWidget::event(event);
}

// ---- GradientView ----

GradientView::GradientView(QWidget* parent)
    : QWidget(parent)
    , m_corner(radius::card())
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

GradientView::~GradientView() = default;

void GradientView::setGradient(const core::Gradient& gradient)
{
    m_gradient = gradient;
    update();
}

void GradientView::setCorner(int corner)
{
    m_corner = corner;
    update();
}

void GradientView::setOverlay(QPushButton* button)
{
    m_overlay = button;
    button->setParent(this);
    place();
}

void GradientView::place()
{
    if (m_overlay == nullptr) {
        return;
    }
    const QSize size = m_overlay->sizeHint();
    const int x = isRightToLeft() ? gap::items() : width() - gap::items() - size.width();
    m_overlay->setGeometry(QRect(QPoint(x, gap::items()), size));
}

void GradientView::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    place();
}

bool GradientView::event(QEvent* event)
{
    if (event->type() == QEvent::LayoutRequest) {
        place();
    }
    return QWidget::event(event);
}

void GradientView::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF box = rect();
    QPainterPath shape;
    shape.addRoundedRect(box, m_corner, m_corner);
    paintChecks(&p, box, m_corner);
    p.save();
    p.setClipPath(shape);
    m_gradient.paint(&p, box);
    p.restore();
    if (m_corner > 0) {
        p.setPen(QPen(edgeColor(), 1.0));
        p.drawRoundedRect(box.adjusted(0.5, 0.5, -0.5, -0.5), m_corner, m_corner);
    }
    if (m_overlay != nullptr && m_overlay->isVisible()) {
        // The button is drawn on the gradient, so it gets a surface of its own.
        const QRectF under = m_overlay->geometry();
        const qreal corner = radius::button(m_overlay->height());
        p.setPen(QPen(tokens(this).borderRaised, 1.0));
        p.setBrush(tokens(this).elevated);
        p.drawRoundedRect(under.adjusted(-0.5, -0.5, 0.5, 0.5), corner, corner);
    }
}

// ---- GradientPage ----

GradientPage::GradientPage(const ToolHost& host, QWidget* parent)
    : QWidget(parent)
    , m_host(host)
    , m_scroll(new QScrollArea(this))
    , m_bar(new StopsBar)
    , m_view(new GradientView)
    , m_panelCard(new Card)
    , m_panel(new QWidget)
    , m_side(new Pane(this, isRightToLeft() ? Qt::RightEdge : Qt::LeftEdge))
    , m_sideScroll(new QScrollArea(m_side))
    , m_foot(new Pane(this, Qt::TopEdge))
{
    auto* across = new QHBoxLayout;
    across->setSpacing(0);
    across->addWidget(m_scroll, 1);
    across->addWidget(m_side);
    auto* whole = new QVBoxLayout(this);
    whole->setContentsMargins(0, 0, 0, 0);
    whole->setSpacing(0);
    whole->addLayout(across, 1);
    whole->addWidget(m_foot);

    // ---- the stops and the gradient ----
    auto* page = new QWidget;
    m_column = new QVBoxLayout(page);
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setFocusPolicy(Qt::NoFocus);
    m_scroll->setWidget(page);
    auto* stops = new Card(page);
    stops->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    auto* head = new QHBoxLayout;
    head->setSpacing(gap::related());
    head->addWidget(sectionLabel(tr("Color stops"), stops));
    head->addStretch();
    QPushButton* add = button(tr("Add stop"), Kind::Default, Size::Default, u"plus"_s, stops);
    add->setToolTip(tr("Add a stop (or double-click the bar)"));
    QPushButton* random = button(tr("Random gradient"), Kind::Default, Size::Default, u"shuffle"_s, stops);
    random->setToolTip(tipWithKey(tr("Make a random gradient"), Qt::CTRL | Qt::Key_R));
    head->addWidget(add);
    head->addWidget(random);
    stops->body()->addLayout(head);
    stops->body()->addWidget(m_bar);
    m_column->addWidget(stops);
    m_view->setParent(page);
    m_view->setMinimumHeight(scaled(180));
    QPushButton* full = button(tr("Full screen"), Kind::Flat, Size::Default, u"maximize"_s);
    full->setToolTip(tipWithKey(tr("See the gradient full screen"), Qt::Key_F11));
    m_view->setOverlay(full);
    m_column->addWidget(m_view, 1);
    m_column->addWidget(m_panelCard);
    m_panelCard->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    // ---- the chosen stop and the gradient's shape ----
    auto* panel = new QVBoxLayout(m_panel);
    panel->setContentsMargins(0, 0, 0, 0);
    panel->setSpacing(gap::sections());
    auto* one = new QVBoxLayout;
    one->setSpacing(gap::items());
    one->addWidget(sectionLabel(tr("Chosen stop"), m_panel));
    m_color = new ColorField(tr("Color"), u"#e0407b"_s, host.colors, m_panel);
    m_color->setObjectName(u"stopColor"_s);
    m_pick = button(tr("Pick"), Kind::Default, Size::Default, u"pipette"_s, m_panel);
    m_pick->setToolTip(tipWithKey(tr("Pick this stop's color from the screen"), Qt::CTRL | Qt::Key_P));
    m_color->addWidget(m_pick);
    one->addWidget(m_color);
    m_place = new NumberBox(tr("Position"), 0, 100, m_panel);
    m_place->setSuffix(u"%"_s);
    one->addWidget(new Field(tr("Position"), m_place, m_panel));
    m_remove = button(tr("Remove stop"), Kind::Default, Size::Default, u"trash"_s, m_panel);
    one->addWidget(m_remove);
    panel->addLayout(one);
    auto* shape = new QVBoxLayout;
    shape->setSpacing(gap::items());
    shape->addWidget(sectionLabel(tr("Gradient"), m_panel));
    m_kind = new SegmentBox({tr("Linear"), tr("Radial")}, 0, nullptr, m_panel, SegmentFit::Equal);
    shape->addWidget(m_kind);
    m_rotation = new NumberBox(tr("Rotation"), 0, 359, m_panel);
    m_rotation->setSuffix(u"\u00b0"_s);
    m_rotation->setWrapping(true);
    m_rotationField = new Field(tr("Rotation"), m_rotation, m_panel);
    shape->addWidget(m_rotationField);
    panel->addLayout(shape);

    // ---- the ways out ----
    m_side->setObjectName(u"gradientSide"_s);
    auto* side = new QVBoxLayout(m_side);
    side->setContentsMargins(0, 0, 0, 0);
    side->setSpacing(0);
    auto* sidePage = new QWidget;
    m_sideColumn = new QVBoxLayout(sidePage);
    m_sideColumn->setContentsMargins(pad::panel(), pad::panel(), pad::panel(), pad::panel());
    m_sideScroll->setWidgetResizable(true);
    m_sideScroll->setFrameShape(QFrame::NoFrame);
    m_sideScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_sideScroll->setFocusPolicy(Qt::NoFocus);
    m_sideScroll->setWidget(sidePage);
    side->addWidget(m_sideScroll, 1);
    side->addWidget(hairline(m_side));
    auto* outs = new QVBoxLayout;
    outs->setContentsMargins(pad::panel(), gap::groups(), pad::panel(), gap::groups());
    outs->setSpacing(gap::related());
    QPushButton* svg = button(tr("Copy SVG"), Kind::Default, Size::Default, u"file-code"_s, m_side);
    svg->setToolTip(tr("Copy the gradient as SVG code"));
    QPushButton* svgFile = button(tr("Save SVG..."), Kind::Default, Size::Default, u"download"_s, m_side);
    svgFile->setToolTip(tr("Save the gradient as an SVG file"));
    QPushButton* picture = button(tr("Save image..."), Kind::Default, Size::Default, u"image-down"_s, m_side);
    picture->setToolTip(tr("Save the gradient as a PNG or JPEG picture"));
    const auto cssButton = [this](QWidget* in) {
        QPushButton* css = button(tr("Copy CSS"), Kind::Primary, Size::Large, u"copy"_s, in);
        css->setToolTip(tipWithKey(tr("Copy the gradient as CSS"), QKeySequence::Copy));
        connect(css, &QPushButton::clicked, this, &GradientPage::copyCss);
        return css;
    };
    auto* pair = new QHBoxLayout;
    pair->setSpacing(gap::related());
    pair->addWidget(svg, 1);
    pair->addWidget(svgFile, 1);
    outs->addLayout(pair);
    outs->addWidget(picture);
    outs->addWidget(cssButton(m_side));
    side->addLayout(outs);
    auto* foot = new QHBoxLayout(m_foot);
    foot->setContentsMargins(gap::groups(), gap::items(), gap::groups(), gap::items());
    foot->setSpacing(gap::related());
    foot->addWidget(cssButton(m_foot), 1);
    m_more = button(tr("More"), Kind::Default, Size::Large, {}, m_foot);
    m_more->setToolTip(tr("Copy SVG, save an SVG file or an image"));
    setOpensMenu(m_more);
    foot->addWidget(m_more);
    keepToastsAbove(m_foot);

    connect(m_bar, &StopsBar::chosen, this, &GradientPage::choose);
    connect(m_bar, &StopsBar::moved, this, [this](int stop, int at) {
        m_chosen = m_gradient.moveStop(stop, at);
        show();
    });
    connect(m_bar, &StopsBar::addAsked, this, &GradientPage::addStop);
    connect(m_bar, &StopsBar::removeAsked, this, &GradientPage::removeChosen);
    connect(add, &QPushButton::clicked, this, [this] { addStop(-1); });
    connect(random, &QPushButton::clicked, this, &GradientPage::makeRandom);
    connect(full, &QPushButton::clicked, this, &GradientPage::fullScreenAsked);
    connect(m_color, &ColorField::edited, this, [this](const QColor& color) {
        m_gradient.setColor(m_chosen, color);
        m_bar->setGradient(m_gradient, m_chosen);
        m_view->setGradient(m_gradient);
    });
    connect(m_color, &ColorField::copied, this, [this](const QString& code) {
        QApplication::clipboard()->setText(code);
        showToast(window(), tr("%1 copied").arg(code));
    });
    connect(m_pick, &QPushButton::clicked, this, &GradientPage::pickStop);
    connect(m_place, &QSpinBox::valueChanged, this, [this](int at) {
        m_chosen = m_gradient.moveStop(m_chosen, at);
        show();
    });
    connect(m_remove, &QPushButton::clicked, this, &GradientPage::removeChosen);
    connect(m_kind, &SegmentBox::currentChanged, this, [this](int kind) {
        m_gradient.setRadial(kind == 1);
        show();
    });
    connect(m_rotation, &QSpinBox::valueChanged, this, [this](int degrees) {
        m_gradient.setRotation(degrees);
        m_view->setGradient(m_gradient);
    });
    connect(svg, &QPushButton::clicked, this, &GradientPage::copySvg);
    connect(svgFile, &QPushButton::clicked, this, &GradientPage::saveSvg);
    connect(picture, &QPushButton::clicked, this, &GradientPage::saveImage);
    connect(m_more, &QPushButton::clicked, this, [this] { popOver(outMenu(), m_more); });
    connect(notifier(), &StyleNotifier::scaleChanged, this, [this] { setSmall(m_small); });
    setSmall(false);
    show();
}

GradientPage::~GradientPage() = default;

void GradientPage::setSmall(bool small)
{
    m_small = small;
    if (small) {
        m_panelCard->body()->addWidget(m_panel);
    } else {
        while (QLayoutItem* item = m_sideColumn->takeAt(0)) {
            delete item;
        }
        m_sideColumn->addWidget(m_panel);
        m_sideColumn->addStretch();
    }
    m_side->setFixedWidth(scaled(kSideWidth));
    m_side->setVisible(!small);
    m_foot->setVisible(small);
    m_panelCard->setVisible(small);
    const int edge = small ? gap::groups() : pad::panel();
    m_column->setContentsMargins(edge, edge, edge, edge);
    m_column->setSpacing(small ? gap::items() : gap::groups());
    m_view->setMinimumHeight(scaled(180));
    m_view->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void GradientPage::show()
{
    const core::Stop& stop = m_gradient.stops().at(m_chosen);
    m_bar->setGradient(m_gradient, m_chosen);
    m_view->setGradient(m_gradient);
    if (stop.color != m_color->color()) {
        m_color->setColor(stop.color);
    }
    const QSignalBlocker quietPlace(m_place);
    const QSignalBlocker quietKind(m_kind);
    const QSignalBlocker quietRotation(m_rotation);
    m_place->setValue(stop.at);
    m_kind->setCurrent(m_gradient.isRadial() ? 1 : 0);
    m_rotation->setValue(m_gradient.rotation());
    m_rotationField->setVisible(!m_gradient.isRadial());
    const bool least = m_gradient.stops().size() <= core::Gradient::kLeastStops;
    m_remove->setEnabled(!least);
    // In the tooltip: a line that comes and goes would move everything under it.
    m_remove->setToolTip(least ? tr("A gradient needs at least two stops") : tipWithKey(tr("Remove the chosen stop"), Qt::Key_Delete));
    m_remove->setAccessibleDescription(least ? tr("A gradient needs at least two stops") : QString());
}

void GradientPage::setGradient(const core::Gradient& gradient)
{
    m_gradient = gradient;
    m_chosen = std::clamp(m_chosen, 0, static_cast<int>(gradient.stops().size()) - 1);
    m_color->setColor(m_gradient.stops().at(m_chosen).color);
    show();
}

void GradientPage::choose(int stop)
{
    m_chosen = stop;
    m_color->setColor(m_gradient.stops().at(stop).color);
    show();
}

void GradientPage::addStop(int at)
{
    choose(at < 0 ? m_gradient.addStop() : m_gradient.addStop(at));
}

void GradientPage::removeChosen()
{
    const core::Gradient before = m_gradient;
    const int chosen = m_chosen;
    if (!m_gradient.removeStop(m_chosen)) {
        showToast(window(), tr("A gradient needs at least two stops"));
        return;
    }
    choose(std::min(m_chosen, static_cast<int>(m_gradient.stops().size()) - 1));
    showToast(window(), tr("Stop removed"), tr("Undo"), [this, before, chosen] {
        m_chosen = chosen;
        setGradient(before);
    });
}

void GradientPage::makeRandom()
{
    const core::Gradient before = m_gradient;
    m_chosen = 0;
    setGradient(m_gradient.randomized());
    showToast(window(), tr("Random gradient made"), tr("Undo"), [this, before] { setGradient(before); });
}

void GradientPage::pickStop()
{
    m_host.pick(m_pick, [this](const QColor& color) {
        m_gradient.setColor(m_chosen, color);
        show();
    });
}

// ---- out ----

void GradientPage::copyCss()
{
    QApplication::clipboard()->setText(m_gradient.css());
    showToast(window(), tr("CSS copied"));
}

void GradientPage::copySvg()
{
    QApplication::clipboard()->setText(m_gradient.svgFile({800, 400}));
    showToast(window(), tr("SVG copied"));
}

QMenu* GradientPage::outMenu()
{
    auto* menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    connect(addMenuItem(menu, u"file-code"_s, tr("Copy SVG")), &QAction::triggered, this, &GradientPage::copySvg);
    connect(addMenuItem(menu, u"download"_s, tr("Save SVG...")), &QAction::triggered, this, &GradientPage::saveSvg);
    connect(addMenuItem(menu, u"image-down"_s, tr("Save image...")), &QAction::triggered, this, &GradientPage::saveImage);
    return menu;
}

void GradientPage::saved(const QString& path)
{
    const QFileInfo info(path);
    showToast(window(), tr("%1 saved to %2").arg(info.fileName(), info.dir().dirName()), tr("Show in folder"),
              [folder = info.absolutePath()] { QDesktopServices::openUrl(QUrl::fromLocalFile(folder)); });
}

void GradientPage::notSaved(const QString& path, std::function<void()> again)
{
    const QFileInfo folder(QFileInfo(path).absolutePath());
    const QString why = folder.isWritable() ? tr("Could not save %1. Is the disk full?").arg(QFileInfo(path).fileName())
                                            : tr("Could not save: the folder %1 is read-only.").arg(folder.fileName());
    showToast(window(), why, tr("Choose another folder"), std::move(again), State::Error);
}

void GradientPage::saveSvg()
{
    QString path = QFileDialog::getSaveFileName(this, tr("Save gradient as SVG"),
                                                lastFolder(QStandardPaths::PicturesLocation) + u'/' + tr("Gradient") + u".svg"_s,
                                                tr("SVG files (*.svg)"));
    if (path.isEmpty()) {
        return;
    }
    if (QFileInfo(path).suffix().isEmpty()) {
        path += u".svg"_s;
    }
    QSaveFile file(path);
    const QByteArray text = m_gradient.svgFile({800, 400}).toUtf8();
    if (file.open(QIODevice::WriteOnly) && file.write(text) == text.size() && file.commit()) {
        saved(path);
    } else {
        notSaved(path, [this] { saveSvg(); });
    }
}

void GradientPage::saveImage()
{
    askImageSize(window(), [this](const QSize& size) { writeImage(size); });
}

void GradientPage::writeImage(const QSize& size)
{
    QString kind;
    QString path = QFileDialog::getSaveFileName(this, tr("Save gradient as an image"),
                                                lastFolder(QStandardPaths::PicturesLocation) + u'/' + tr("Gradient") + u".png"_s,
                                                tr("PNG picture (*.png);;JPEG picture (*.jpg *.jpeg)"), &kind);
    if (path.isEmpty()) {
        return;
    }
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix != u"png" && suffix != u"jpg" && suffix != u"jpeg") {
        path += kind.contains(u"jpg") ? u".jpg"_s : u".png"_s;
    }
    const bool jpeg = !path.endsWith(u".png", Qt::CaseInsensitive);
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const QImage image = m_gradient.image(size, !jpeg);
    QSaveFile file(path);
    bool written = !image.isNull() && file.open(QIODevice::WriteOnly);
    if (written) {
        QImageWriter writer(&file, jpeg ? "jpg" : "png");
        writer.setQuality(jpeg ? 95 : -1);
        written = writer.write(image) && file.commit();
    }
    QApplication::restoreOverrideCursor();
    if (written) {
        saved(path);
    } else {
        notSaved(path, [this, size] { writeImage(size); });
    }
}

} // namespace colorsmith::ui
