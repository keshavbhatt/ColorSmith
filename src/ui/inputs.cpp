#include "ui/inputs.h"

#include "core/color_codes.h"
#include "core/palette_store.h"
#include "ui/color_parts.h"
#include "ui/palette_view.h"

#include <tk/ui/ui.h>

#include <QComboBox>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QStyle>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidgetAction>

using namespace Qt::StringLiterals;
using namespace tk::ui;

namespace colorsmith::ui {

namespace {

constexpr int kErrorPause = 900;
constexpr int kNameWidth = 74;
constexpr int kBoxWidth = 84;
constexpr int kUnitBoxWidth = 94;

bool isStepKey(int key)
{
    return key == Qt::Key_PageUp || key == Qt::Key_PageDown || key == Qt::Key_Home || key == Qt::Key_End || key == Qt::Key_Up ||
           key == Qt::Key_Down;
}

/// The palettes under a field's sample. It lives as long as it is open.
class PalettePicker : public QMenu
{
public:
    PalettePicker(const ColorSource& source, std::function<void(const QColor&)> use, QWidget* parent)
        : QMenu(parent)
        , m_source(source)
        , m_use(std::move(use))
    {
        setObjectName(u"palettePicker"_s);
        setAttribute(Qt::WA_DeleteOnClose);
        auto* page = new QWidget(this);
        auto* column = new QVBoxLayout(page);
        column->setContentsMargins(gap::related(), gap::related(), gap::related(), gap::related());
        column->setSpacing(gap::items());

        const QColor current = m_source.current();
        auto* now = new ListRow(QObject::tr("The current color"), page);
        now->setNote(core::codeOf(current, u"hex"_s));
        now->setPicture(QIcon(swatchPixmap(current, scaled(36), devicePixelRatioF())));
        now->setClickable(true);
        column->addWidget(now);
        column->addWidget(hairline(page));

        m_palettes = new QComboBox(page);
        m_palettes->setAccessibleName(QObject::tr("Palette"));
        styleComboPopup(m_palettes);
        fitToPanel(m_palettes);
        for (const core::Palette& palette : m_source.store->all()) {
            m_palettes->addItem(palette.name, palette.id);
        }
        m_palettes->setCurrentIndex(m_palettes->findData(m_source.store->current().id));
        column->addWidget(m_palettes);

        m_view = new PaletteView;
        m_view->setCompact(true);
        m_scroll = new QScrollArea(page);
        m_scroll->setWidgetResizable(true);
        m_scroll->setFrameShape(QFrame::NoFrame);
        m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_scroll->setWidget(m_view);
        m_scroll->setFixedHeight(scaled(180));
        m_scroll->setFocusPolicy(Qt::NoFocus);
        column->addWidget(m_scroll);
        m_none = label(QObject::tr("No colors in this palette yet"), Role::Small, Tone::Muted, page);
        column->addWidget(m_none);
        page->setFixedWidth(scaled(300));

        auto* holder = new QWidgetAction(this);
        holder->setDefaultWidget(page);
        addAction(holder);

        connect(now, &ListRow::clicked, this, [this] {
            m_use(m_source.current());
            close();
        });
        connect(m_palettes, &QComboBox::currentIndexChanged, this, [this] { fill(); });
        connect(m_view, &PaletteView::chosenByUser, this, [this](int place) { m_use(m_colors.at(place).color); });
        connect(m_view, &PaletteView::activated, this, &QWidget::close);
        connect(m_view, &PaletteView::showAsked, m_scroll, [this](const QRect& box) {
            m_scroll->ensureVisible(box.center().x(), box.center().y(), 0, box.height());
        });
        fill();
        m_view->setFocusPolicy(Qt::StrongFocus);
        QTimer::singleShot(0, m_view, [this] { m_view->setFocus(focusReasonNow()); });
    }

private:
    void fill()
    {
        const core::Palette* palette = m_source.store->find(m_palettes->currentData().toString());
        m_colors = palette != nullptr ? palette->colors : QList<core::PaletteColor>{};
        m_view->setColors(m_colors, core::placesShown(m_colors, {}, core::Order::Own), {});
        m_scroll->setVisible(!m_colors.isEmpty());
        m_none->setVisible(m_colors.isEmpty());
    }

    ColorSource m_source;
    std::function<void(const QColor&)> m_use;
    QList<core::PaletteColor> m_colors;
    QComboBox* m_palettes;
    PaletteView* m_view;
    QScrollArea* m_scroll;
    QLabel* m_none;
};

} // namespace

void popUnderBox(QMenu* menu, const QWidget* widget, const QRect& box, bool atEnd)
{
    menu->ensurePolished();
    const QMargins shadow = menu->contentsMargins();
    const QRect from(widget->mapToGlobal(box.topLeft()), box.size());
    const int width = menu->sizeHint().width();
    const bool right = atEnd != widget->isRightToLeft();
    const int x = right ? from.right() + 1 - width + shadow.right() : from.left() - shadow.left();
    menu->popup(QPoint(x, from.bottom() + 1 + gap::small() - shadow.top()));
}

QPixmap swatchPixmap(const QColor& color, int side, qreal ratio)
{
    QPixmap picture(QSize(side, side) * ratio);
    picture.setDevicePixelRatio(ratio);
    picture.fill(Qt::transparent);
    QPainter p(&picture);
    paintSwatch(&p, QRectF(0, 0, side, side), color, radius::control);
    return picture;
}

// ---- NumberBox ----

NumberBox::NumberBox(const QString& name, int least, int most, QWidget* parent)
    : QSpinBox(parent)
{
    setRange(least, most);
    setAccessibleName(name);
    setFocusPolicy(Qt::StrongFocus);
    setKeyboardTracking(true);
}

NumberBox::~NumberBox() = default;

bool NumberBox::event(QEvent* event)
{
    if (event->type() == QEvent::ShortcutOverride && isStepKey(static_cast<QKeyEvent*>(event)->key())) {
        event->accept();
        return true;
    }
    return QSpinBox::event(event);
}

void NumberBox::keyPressEvent(QKeyEvent* event)
{
    const Qt::KeyboardModifiers held = event->modifiers();
    const int step = (held & Qt::ShiftModifier) != 0 ? 10 : (held & Qt::AltModifier) != 0 ? 5 : 1;
    switch (event->key()) {
    case Qt::Key_Up: stepBy(step); return;
    case Qt::Key_Down: stepBy(-step); return;
    case Qt::Key_PageUp: stepBy(25); return;
    case Qt::Key_PageDown: stepBy(-25); return;
    case Qt::Key_Home:
        if (held == Qt::NoModifier) {
            setValue(minimum());
            return;
        }
        break;
    case Qt::Key_End:
        if (held == Qt::NoModifier) {
            setValue(maximum());
            return;
        }
        break;
    default: break;
    }
    QSpinBox::keyPressEvent(event);
}

void NumberBox::wheelEvent(QWheelEvent* event)
{
    if (hasFocus()) {
        QSpinBox::wheelEvent(event);
    } else {
        event->ignore();
    }
}

// ---- ChannelRow ----

ChannelRow::ChannelRow(const QString& name, int most, const QString& unit, QWidget* parent)
    : QWidget(parent)
    , m_box(new NumberBox(name, 0, most, this))
    , m_slider(new LineSlider(name, this))
{
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(gap::items());
    QLabel* words = label(name, Role::Body, Tone::Muted, this);
    words->setBuddy(m_box);
    const auto fit = [this, words, unit] {
        words->setMinimumWidth(scaled(kNameWidth));
        m_box->setFixedWidth(scaled(unit.isEmpty() ? kBoxWidth : kUnitBoxWidth));
    };
    fit();
    connect(notifier(), &StyleNotifier::scaleChanged, this, fit);
    m_box->setSuffix(unit);
    m_slider->setRange(0, most);
    row->addWidget(words);
    row->addWidget(m_box);
    row->addWidget(m_slider, 1);
    connect(m_box, &QSpinBox::valueChanged, this, [this](int value) {
        const QSignalBlocker quiet(m_slider);
        m_slider->setValue(value);
        Q_EMIT edited(value);
    });
    connect(m_slider, &QSlider::valueChanged, this, [this](int value) {
        const QSignalBlocker quiet(m_box);
        m_box->setValue(value);
        Q_EMIT edited(value);
    });
}

ChannelRow::~ChannelRow() = default;

int ChannelRow::value() const
{
    return m_box->value();
}

void ChannelRow::setValue(int value)
{
    const QSignalBlocker quietBox(m_box);
    const QSignalBlocker quietSlider(m_slider);
    if (m_box->value() != value) {
        m_box->setValue(value);
    }
    m_slider->setValue(value);
}

void ChannelRow::addWidget(QWidget* widget)
{
    layout()->addWidget(widget);
}

// ---- FoldingButton ----

FoldingButton::FoldingButton(const QString& icon, const QString& text, const QString& tip, const QKeySequence& key, Kind kind, QWidget* parent)
    : QWidget(parent)
    , m_full(button(text, kind, Size::Default, icon, this))
    , m_bare(iconButton(icon, tip, {}, kind, Size::Default, this))
{
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->addWidget(m_full);
    row->addWidget(m_bare);
    m_full->setToolTip(tipWithKey(tip, key));
    m_bare->setToolTip(tipWithKey(tip, key));
    m_bare->hide();
    connect(m_full, &QPushButton::clicked, this, &FoldingButton::clicked);
    connect(m_bare, &QToolButton::clicked, this, &FoldingButton::clicked);
}

FoldingButton::~FoldingButton() = default;

void FoldingButton::joinStart()
{
    m_full->setProperty("join", u"start"_s);
    m_bare->setProperty("join", u"start"_s);
}

void FoldingButton::setFolded(bool folded)
{
    m_full->setVisible(!folded);
    m_bare->setVisible(folded);
}

// ---- ColorField ----

void markWrong(QLineEdit* edit, bool wrong)
{
    const QVariant state = wrong ? QVariant(u"error"_s) : QVariant();
    if (edit->property("state") == state) {
        return;
    }
    edit->setProperty("state", state);
    edit->style()->unpolish(edit);
    edit->style()->polish(edit);
}

ColorField::ColorField(const QString& label, const QString& example, const ColorSource& source, QWidget* parent)
    : QWidget(parent)
    , m_source(source)
    , m_example(example)
    , m_edit(new QLineEdit(this))
    , m_sample(new QToolButton(this))
    , m_error(statusLine(State::Error, {}, {}, this))
    , m_line(new QWidget(this))
    , m_pause(new QTimer(this))
{
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(gap::small());
    QLabel* words = tk::ui::label(label, Role::Small, Tone::Muted, this);
    words->setBuddy(m_edit);
    column->addWidget(words);
    auto* row = new QHBoxLayout(m_line);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(gap::related());
    row->addWidget(m_edit, 1);
    column->addWidget(m_line);
    m_error->hide();
    column->addWidget(m_error);

    m_edit->setAccessibleName(label);
    setRole(m_edit, Role::Mono);
    m_sample->setObjectName(u"colorSample"_s);
    m_sample->setAutoRaise(true);
    m_sample->setToolTip(tr("Choose from your palettes"));
    m_sample->setAccessibleName(tr("Choose from your palettes"));
    m_sample->setProperty("ksize", u"field"_s);
    m_sample->setFocusPolicy(Qt::TabFocus);
    setLeadingWidget(m_edit, m_sample);
    QToolButton* copy = fieldButton(u"copy"_s, tr("Copy this color's code"));
    setTrailingWidget(m_edit, copy);
    m_pause->setSingleShot(true);
    m_pause->setInterval(kErrorPause);

    connect(copy, &QToolButton::clicked, this, [this] { Q_EMIT copied(core::codeOf(m_color, u"hex"_s)); });
    connect(m_sample, &QToolButton::clicked, this, &ColorField::openPalettes);
    connect(m_edit, &QLineEdit::textEdited, this, [this] { check(false); });
    connect(m_edit, &QLineEdit::editingFinished, this, [this] { check(true); });
    connect(m_pause, &QTimer::timeout, this, [this] { check(true); });
    connect(notifier(), &StyleNotifier::changed, this, &ColorField::showSample);
    connect(notifier(), &StyleNotifier::scaleChanged, this, &ColorField::showSample);
}

ColorField::~ColorField() = default;

void ColorField::addWidget(QWidget* widget)
{
    m_line->layout()->addWidget(widget);
}

void ColorField::setColor(const QColor& color)
{
    m_color = color;
    m_pause->stop();
    m_edit->setText(core::codeOf(color, u"hex"_s));
    m_edit->setCursorPosition(0);
    markWrong(m_edit, false);
    m_error->hide();
    m_edit->setAccessibleDescription({});
    showSample();
}

void ColorField::take(const QColor& color)
{
    if (color != m_color) {
        m_color = color;
        showSample();
        Q_EMIT edited(color);
    }
}

void ColorField::check(bool finished)
{
    const auto read = core::readCode(m_edit->text());
    if (!finished) {
        m_pause->start();
    } else {
        m_pause->stop();
    }
    if (read) {
        markWrong(m_edit, false);
        m_error->hide();
        m_edit->setAccessibleDescription({});
        take(read->color);
        if (finished && !m_edit->hasFocus()) {
            setColor(m_color);
        }
        return;
    }
    if (finished) {
        const QString words = tr("This is not a color code. Try %1.").arg(m_example);
        m_error->setText(words);
        m_error->show();
        m_edit->setAccessibleDescription(words);
        markWrong(m_edit, true);
    }
}

void ColorField::showSample()
{
    const int side = scaled(20);
    const int arrow = scaled(12);
    const qreal ratio = devicePixelRatioF();
    const QSize box(side + gap::tight() + arrow, side);
    QPixmap picture(box * ratio);
    picture.setDevicePixelRatio(ratio);
    picture.fill(Qt::transparent);
    {
        QPainter p(&picture);
        p.setRenderHint(QPainter::Antialiasing);
        paintSwatch(&p, QRectF(0, 0, side, side), m_color, radius::xs);
        p.drawPixmap(side + gap::tight(), (side - arrow) / 2, icons::pixmap(u"chevron-down"_s, tokens(this).muted, arrow, ratio));
    }
    m_sample->setIconSize(box);
    m_sample->setIcon(picture);
    m_sample->setFixedSize(box + QSize(scaled(4), scaled(4)));
    setLeadingWidget(m_edit, m_sample);
}

void ColorField::openPalettes()
{
    auto* picker = new PalettePicker(
        m_source,
        [this](const QColor& color) {
            const bool changed = color != m_color;
            setColor(color);
            if (changed) {
                Q_EMIT edited(color);
            }
        },
        this);
    popUnderBox(picker, m_edit, m_edit->rect(), false);
}

} // namespace colorsmith::ui
