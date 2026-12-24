#include "ui/palette_view.h"

#include "core/color_codes.h"
#include "ui/color_parts.h"

#include <tk/ui/ui.h>

#include <QAccessible>
#include <QAccessibleEvent>
#include <QApplication>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>

#include <algorithm>
#include <numeric>

using namespace Qt::StringLiterals;
using namespace tk::ui;

namespace colorsmith::ui {

namespace {

constexpr int kChip = 28;
constexpr int kTileWidth = 80;
constexpr int kTileHeight = 52;
constexpr int kCompactWidth = 36;
constexpr int kCompactHeight = 34;
constexpr int kLeastName = 230;
constexpr int kInkSample = 34;
constexpr qreal kChipCorner = 6.0;
constexpr qreal kTilePt = 8.5;

const QList<QString>& codeColumns()
{
    static const QList<QString> ids{u"hex"_s, u"rgb"_s, u"hsl"_s};
    return ids;
}

QFont codeFont()
{
    QFont f = tk::ui::font(Role::Mono);
    f.setPointSizeF(tk::ui::font(Role::Small).pointSizeF());
    return f;
}

void drawIcon(QPainter* painter, const QRect& box, const QString& icon, const QColor& color)
{
    const int side = size::icon();
    painter->drawPixmap(box.center().x() - ((side - 1) / 2), box.center().y() - ((side - 1) / 2),
                        icons::pixmap(icon, color, side, painter->device()->devicePixelRatioF()));
}

} // namespace

PaletteView::PaletteView(QWidget* parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setProperty("noFocusRing", true); // the ring goes around the chosen color, not the whole palette
    QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::MinimumExpanding);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
    connect(notifier(), &StyleNotifier::scaleChanged, this, &PaletteView::layoutAgain);
    describe();
}

PaletteView::~PaletteView()
{
    endDrag();
}

void PaletteView::setColors(const QList<core::PaletteColor>& colors, const QList<int>& places, Rights rights)
{
    endDrag();
    endRename(false);
    if (colors != m_colors) {
        m_names.clear();
        m_names.reserve(colors.size());
        for (const core::PaletteColor& one : colors) {
            m_names.append(core::shownName(one));
        }
    }
    m_colors = colors;
    m_places = places;
    m_rights = rights;
    m_hover = {};
    m_pressed = {};
    if (!m_places.contains(m_chosen)) {
        m_chosen = -1;
    }
    layoutAgain();
}

void PaletteView::setList(bool list)
{
    if (list == m_list) {
        return;
    }
    endRename(false);
    m_list = list;
    m_hover = {};
    layoutAgain();
}

void PaletteView::setChosen(int place, bool show)
{
    const int next = m_places.contains(place) ? place : -1;
    if (next == m_chosen) {
        return;
    }
    m_chosen = next;
    describe();
    update();
    if (show && next >= 0) {
        Q_EMIT showAsked(boxOf(next));
    }
}

void PaletteView::layoutAgain()
{
    updateGeometry();
    describe();
    update();
    Q_EMIT columnsChanged();
}

void PaletteView::describe()
{
    setAccessibleName(tr("Colors of the palette"));
    const auto index = m_places.indexOf(m_chosen);
    QString words;
    if (index >= 0) {
        words = tr("%1, %2, %3 of %4")
                    .arg(m_names.at(m_chosen), core::codeOf(m_colors.at(m_chosen).color, u"hex"_s))
                    .arg(index + 1)
                    .arg(m_places.size());
    } else {
        words = tr("No color is chosen");
    }
    if (words != accessibleDescription()) {
        setAccessibleDescription(words);
        QAccessibleEvent changed(this, QAccessible::DescriptionChanged);
        QAccessible::updateAccessibility(&changed);
    }
}

// ---- where things are ----

QList<int> PaletteView::columnNeeds() const
{
    const QFontMetrics code(codeFont());
    const int sides = 2 * pad::row();
    const int words = QFontMetrics(tk::ui::font(Role::Small)).horizontalAdvance(tr("%1, %2").arg(tr("White"), core::ratioText(20.0, 1)));
    return {code.horizontalAdvance(u"#dddddd"_s) + sides, code.horizontalAdvance(u"rgb(255, 255, 255)"_s) + sides,
            code.horizontalAdvance(u"hsl(300, 100%, 50%)"_s) + sides, pad::row() + scaled(kInkSample) + gap::related() + words + gap::related()};
}

int PaletteView::buttonsWidth() const
{
    return (2 * size::controlSmall()) + gap::small() + pad::row();
}

PaletteView::Room PaletteView::room() const
{
    const QList<int> needs = columnNeeds();
    const int left = width() - buttonsWidth() - scaled(kLeastName);
    if (left >= std::accumulate(needs.begin(), needs.end(), 0)) {
        return Room::Wide;
    }
    return left >= needs.at(0) + needs.at(1) ? Room::Middle : Room::Small;
}

int PaletteView::rowHeight() const
{
    return size::row();
}

void PaletteView::setCompact(bool compact)
{
    m_compact = compact;
    m_list = false;
    layoutAgain();
}

int PaletteView::tileHeight() const
{
    return scaled(m_compact ? kCompactHeight : kTileHeight);
}

int PaletteView::perRow(int width) const
{
    return std::max(1, (width + gap::related()) / (scaled(m_compact ? kCompactWidth : kTileWidth) + gap::related()));
}

int PaletteView::heightForWidth(int width) const
{
    const int count = static_cast<int>(m_places.size());
    if (count == 0) {
        return 0;
    }
    if (m_list) {
        return (count * (rowHeight() + gap::tight())) - gap::tight();
    }
    const int inside = width - (2 * gap::small());
    const int rows = (count + perRow(inside) - 1) / perRow(inside);
    return (rows * (tileHeight() + gap::related())) - gap::related() + (2 * gap::small());
}

QSize PaletteView::sizeHint() const
{
    return {scaled(400), heightForWidth(std::max(width(), scaled(200)))};
}

QSize PaletteView::minimumSizeHint() const
{
    return {scaled(200), 0};
}

QRect PaletteView::boxAt(int index) const
{
    if (m_list) {
        return {0, index * (rowHeight() + gap::tight()), width(), rowHeight()};
    }
    const int inside = width() - (2 * gap::small());
    const int across = perRow(inside);
    const int column = index % across;
    // The room left over is shared, so the last tile ends where the row does.
    const int step = inside + gap::related();
    const int left = column * step / across;
    const int right = ((column + 1) * step / across) - gap::related();
    const int x = isRightToLeft() ? inside - right : left;
    return {gap::small() + x, gap::small() + (index / across * (tileHeight() + gap::related())), right - left, tileHeight()};
}

QRect PaletteView::boxOf(int place) const
{
    const auto index = m_places.indexOf(place);
    return index < 0 ? QRect() : boxAt(static_cast<int>(index));
}

int PaletteView::placeAt(const QPoint& at) const
{
    const Hit hit = hitAt(at);
    return hit.index < 0 ? -1 : m_places.at(hit.index);
}

QList<PaletteView::Column> PaletteView::columns() const
{
    const Room now = room();
    const int buttons = buttonsWidth();
    QList<Column> list;
    if (now == Room::Small) {
        list = {{tr("Name"), 0, width() - buttons}, {{}, width() - buttons, buttons}};
    } else {
        QList<int> needs = columnNeeds();
        needs.resize(now == Room::Wide ? 4 : 2);
        // The name takes what the codes leave, up to a point; in a wide window they all spread out.
        const int spare = width() - buttons - std::accumulate(needs.begin(), needs.end(), 0);
        const int name = scaled(kLeastName) + ((spare - scaled(kLeastName)) * 6 / 10);
        const int each = (spare - name) / static_cast<int>(needs.size());
        const QStringList titles{u"HEX"_s, u"RGB"_s, u"HSL"_s, tr("Best text on it")};
        list.append({tr("Name"), 0, name});
        int x = name;
        for (qsizetype i = 0; i < needs.size(); ++i) {
            list.append({titles.at(i), x, needs.at(i) + each});
            x += needs.at(i) + each;
        }
        list.append({{}, width() - buttons, buttons});
    }
    if (isRightToLeft()) {
        for (Column& one : list) {
            one.x = width() - one.x - one.width;
        }
    }
    return list;
}

QRect PaletteView::nameBox(int index) const
{
    const QRect row = boxAt(index);
    const Column name = columns().constFirst();
    const int grip = m_rights.names ? size::icon() + gap::small() : 0;
    const int before = pad::row() + grip + scaled(kChip) + gap::items();
    const QRect cell(name.x, row.y(), name.width, row.height());
    return isRightToLeft() ? cell.adjusted(gap::small(), 0, -before, 0) : cell.adjusted(before, 0, -gap::small(), 0);
}

QRect PaletteView::buttonBox(int index, bool more) const
{
    const QRect row = boxAt(index);
    const int side = size::controlSmall();
    const int fromEnd = gap::small() + (more ? 0 : side + gap::small());
    const int x = isRightToLeft() ? row.left() + fromEnd : row.right() + 1 - fromEnd - side;
    return {x, row.y() + ((row.height() - side) / 2), side, side};
}

QString PaletteView::codeIn(int index, int column) const
{
    return core::codeOf(m_colors.at(m_places.at(index)).color, codeColumns().at(column));
}

PaletteView::Hit PaletteView::hitAt(const QPoint& at) const
{
    if (!m_list) {
        for (int i = 0; i < m_places.size(); ++i) {
            if (const QRect box = boxAt(i); box.contains(at)) {
                return {i, Part::Color, 0, box};
            }
        }
        return {};
    }
    const int step = rowHeight() + gap::tight();
    const int index = at.y() < 0 ? -1 : at.y() / step;
    if (index < 0 || index >= m_places.size() || !boxAt(index).contains(at)) {
        return {};
    }
    if (const QRect box = buttonBox(index, false); box.contains(at)) {
        return {index, Part::Copy, 0, box};
    }
    if (const QRect box = buttonBox(index, true); box.contains(at)) {
        return {index, Part::More, 0, box};
    }
    const QRect row = boxAt(index);
    if (m_rights.names && m_rights.order && m_places.size() > 1) {
        const int side = pad::row() + size::icon();
        const QRect grip(isRightToLeft() ? row.right() + 1 - side : row.left(), row.y(), side, row.height());
        if (grip.contains(at)) {
            return {index, Part::Grip, 0, grip};
        }
    }
    const QList<Column> all = columns();
    const QFontMetrics metrics(codeFont());
    for (int i = 0; i < codeColumns().size() && i + 2 < all.size(); ++i) {
        const Column& column = all.at(i + 1);
        const int words = metrics.horizontalAdvance(codeIn(index, i)) + (2 * gap::related());
        const int height = metrics.height() + gap::related();
        const int x = isRightToLeft() ? column.x + column.width - pad::row() + gap::related() - words : column.x + pad::row() - gap::related();
        const QRect box(x, row.y() + ((row.height() - height) / 2), std::min(words, column.width), height);
        if (box.contains(at)) {
            return {index, Part::Code, i, box};
        }
    }
    return {index, Part::Color, 0, row};
}

// ---- painting ----

void PaletteView::paintEvent(QPaintEvent* event)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    for (int i = 0; i < m_places.size(); ++i) {
        const QRect box = boxAt(i).adjusted(-4, -4, 4, 4);
        if (box.top() > event->rect().bottom()) {
            break;
        }
        if (box.intersects(event->rect())) {
            if (m_list) {
                paintRow(&p, i);
            } else {
                paintTile(&p, i);
            }
        }
    }
    if (m_dragged >= 0 && m_drop >= 0) {
        paintDrop(&p);
    }
}

void PaletteView::paintRow(QPainter* painter, int index) const
{
    const Tokens& t = tokens(this);
    const int place = m_places.at(index);
    const core::PaletteColor& one = m_colors.at(place);
    const QRect row = boxAt(index);
    const bool chosen = place == m_chosen;
    if (chosen || m_hover.index == index) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(chosen ? t.accentSoft : t.hover);
        painter->drawRoundedRect(row, radius::control, radius::control);
    }
    if (chosen && showsFocusRing(this)) {
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(t.focus, 2.0));
        painter->drawRoundedRect(row.adjusted(1, 1, -1, -1), radius::control - 1, radius::control - 1);
    }
    const bool rtl = isRightToLeft();
    const auto align = static_cast<int>((rtl ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter);
    const QRect name = nameBox(index);
    const int chip = scaled(kChip);
    const QRect swatch(rtl ? name.right() + 1 + gap::items() : name.left() - gap::items() - chip, row.y() + ((row.height() - chip) / 2), chip, chip);
    paintSwatch(painter, swatch, one.color, kChipCorner);
    if (m_rights.names && m_rights.order && m_places.size() > 1) {
        const int side = size::icon();
        const int x = rtl ? row.right() + 1 - pad::row() - side : row.left() + pad::row() - gap::small();
        drawIcon(painter, QRect(x, row.y(), side, row.height()), u"grip-vertical"_s,
                 m_hover.index == index && m_hover.part == Part::Grip ? t.text : t.faint);
    }

    const bool small = room() == Room::Small;
    if (m_editing != place) {
        const QFont body = tk::ui::font(Role::Body);
        const QFontMetrics metrics(body);
        const QString words = metrics.elidedText(m_names.at(place), Qt::ElideRight, name.width());
        painter->setFont(body);
        painter->setPen(one.name.isEmpty() ? t.muted : t.text);
        if (small) {
            const QFont mono = codeFont();
            const QFontMetrics second(mono);
            const int height = metrics.height() + second.height();
            const int top = name.y() + ((name.height() - height) / 2);
            painter->drawText(QRect(name.x(), top, name.width(), metrics.height()), align, words);
            painter->setFont(mono);
            painter->setPen(t.muted);
            painter->drawText(QRect(name.x(), top + metrics.height(), name.width(), second.height()), align, codeIn(index, 0));
        } else {
            painter->drawText(name, align, words);
        }
    }

    const QList<Column> all = columns();
    painter->setFont(codeFont());
    for (int i = 0; !small && i < codeColumns().size() && i + 2 < all.size(); ++i) {
        const Column& column = all.at(i + 1);
        const bool under = m_hover.index == index && m_hover.part == Part::Code && m_hover.column == i;
        if (under) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(t.hover);
            painter->drawRoundedRect(m_hover.box, radius::xs, radius::xs);
        }
        painter->setPen(t.text);
        painter->drawText(QRect(column.x + pad::row(), row.y(), column.width - (2 * pad::row()), row.height()), align, codeIn(index, i));
    }
    if (room() == Room::Wide) {
        const Column& column = all.at(all.size() - 2);
        const core::BestInk ink = core::bestInkOn(one.color);
        const QSize sample(scaled(kInkSample), scaled(22));
        const int x = rtl ? column.x + column.width - pad::row() - sample.width() : column.x + pad::row();
        const QRect box(QPoint(x, row.y() + ((row.height() - sample.height()) / 2)), sample);
        QColor solid = one.color;
        solid.setAlpha(255);
        paintSwatch(painter, box, solid, radius::xs);
        QFont strong = tk::ui::font(Role::Small);
        strong.setWeight(QFont::DemiBold);
        painter->setFont(strong);
        painter->setPen(ink.color);
        painter->drawText(box, Qt::AlignCenter, u"Aa"_s);
        painter->setFont(tk::ui::font(Role::Small));
        painter->setPen(t.muted);
        const QString words = tr("%1, %2").arg(ink.white ? tr("White") : tr("Black"), core::ratioText(ink.ratio, 1));
        const int used = pad::row() + sample.width() + gap::related();
        painter->drawText(QRect(rtl ? column.x : column.x + used, row.y(), column.width - used, row.height()), align, words);
    }
    for (const bool more : {false, true}) {
        const QRect box = buttonBox(index, more);
        const Part part = more ? Part::More : Part::Copy;
        const bool under = m_hover.index == index && m_hover.part == part;
        if (under) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(m_pressed.index == index && m_pressed.part == part ? t.pressed : t.hover);
            painter->drawRoundedRect(box, radius::xs + 2, radius::xs + 2);
        }
        drawIcon(painter, box, more ? u"ellipsis"_s : u"copy"_s, t.text);
    }
}

void PaletteView::paintTile(QPainter* painter, int index) const
{
    const Tokens& t = tokens(this);
    const int place = m_places.at(index);
    const QColor color = m_colors.at(place).color;
    const QRectF box = boxAt(index);
    paintSwatch(painter, box, color, radius::control);
    if (!m_compact) {
        QFont mono = tk::ui::font(Role::Mono);
        mono.setPointSizeF(kTilePt * textScale());
        painter->setFont(mono);
        painter->setPen(color.alpha() < 128 ? QColor(Qt::black) : core::bestInkOn(color).color);
        painter->drawText(box.adjusted(scaled(7), 0, -scaled(3), -scaled(5)),
                          static_cast<int>((isRightToLeft() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignBottom), codeIn(index, 0));
    }
    painter->setBrush(Qt::NoBrush);
    if (place == m_chosen) {
        painter->setPen(QPen(t.focus, 2.0));
        painter->drawRoundedRect(box.adjusted(-3, -3, 3, 3), radius::control + 3, radius::control + 3);
    } else if (m_hover.index == index) {
        painter->setPen(QPen(t.outline, 1.0));
        painter->drawRoundedRect(box.adjusted(-2.5, -2.5, 2.5, 2.5), radius::control + 2, radius::control + 2);
    }
}

void PaletteView::paintDrop(QPainter* painter) const
{
    const auto last = static_cast<int>(m_places.size());
    const bool atEnd = m_drop >= last;
    const QRect box = boxAt(atEnd ? last - 1 : m_drop);
    painter->setPen(Qt::NoPen);
    painter->setBrush(tokens(this).focus);
    if (m_list) {
        const int y = atEnd ? height() - 2 : std::max(0, box.top() - 2);
        painter->drawRoundedRect(QRect(0, y, width(), 2), 1, 1);
        return;
    }
    const bool rightEdge = atEnd != isRightToLeft();
    const int middle = gap::related() / 2;
    const int x = rightEdge ? box.right() + 1 + middle - 1 : box.left() - middle - 1;
    painter->drawRoundedRect(QRect(std::clamp(x, 0, width() - 2), box.top(), 2, box.height()), 1, 1);
}

// ---- pointer ----

void PaletteView::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    if (m_editor != nullptr) {
        endRename(true);
    }
    describe();
    Q_EMIT columnsChanged();
}

void PaletteView::chooseIndex(int index)
{
    if (index < 0 || index >= m_places.size()) {
        return;
    }
    const int place = m_places.at(index);
    setChosen(place);
    Q_EMIT chosenByUser(place);
}

void PaletteView::mousePressEvent(QMouseEvent* event)
{
    endRename(true);
    const Hit hit = hitAt(event->pos());
    if (event->button() != Qt::LeftButton || hit.index < 0) {
        QWidget::mousePressEvent(event);
        return;
    }
    m_pressed = hit;
    m_pressedAt = event->pos();
    update();
}

void PaletteView::mouseMoveEvent(QMouseEvent* event)
{
    if ((event->buttons() & Qt::LeftButton) != 0) {
        const bool mayDrag = m_rights.names && m_rights.order && m_places.size() > 1 &&
                             (m_pressed.part == Part::Grip || m_pressed.part == Part::Color);
        if (m_dragged < 0 && mayDrag && m_pressed.index >= 0 &&
            (event->pos() - m_pressedAt).manhattanLength() >= QApplication::startDragDistance()) {
            m_dragged = m_pressed.index;
            QApplication::setOverrideCursor(Qt::ClosedHandCursor);
            m_hand = true;
        }
        if (m_dragged >= 0) {
            m_drop = dropIndexAt(event->pos());
            Q_EMIT showAsked(QRect(event->pos(), QSize(1, 1)).adjusted(0, -scaled(20), 0, scaled(20)));
            update();
        }
        return;
    }
    const Hit hit = hitAt(event->pos());
    if (hit == m_hover) {
        return;
    }
    m_hover = hit;
    if (hit.part == Part::Grip) {
        setCursor(Qt::OpenHandCursor);
    } else {
        unsetCursor();
    }
    update();
}

int PaletteView::dropIndexAt(const QPoint& at) const
{
    const auto count = static_cast<int>(m_places.size());
    if (m_list) {
        const int step = rowHeight() + gap::tight();
        return std::clamp((at.y() + (step / 2)) / step, 0, count);
    }
    for (int i = 0; i < count; ++i) {
        const QRect box = boxAt(i);
        const bool sameRow = at.y() < box.bottom() + (gap::related() / 2);
        const bool before = isRightToLeft() ? at.x() > box.center().x() : at.x() < box.center().x();
        if (sameRow && before) {
            return i;
        }
    }
    return count;
}

void PaletteView::endDrag()
{
    if (m_hand) {
        QApplication::restoreOverrideCursor();
        m_hand = false;
    }
    m_dragged = -1;
    m_drop = -1;
}

void PaletteView::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        return;
    }
    const Hit pressed = m_pressed;
    m_pressed = {};
    if (m_dragged >= 0) {
        const int from = m_dragged;
        const int drop = m_drop;
        const bool inside = rect().adjusted(-width(), -scaled(40), width(), scaled(40)).contains(event->pos());
        endDrag();
        update();
        // The place it takes once it has left its old one.
        const int to = drop > from ? drop - 1 : drop;
        if (inside && drop >= 0 && to != from) {
            Q_EMIT moveAsked(m_places.at(from), m_places.at(to));
        }
        return;
    }
    update();
    const Hit hit = hitAt(event->pos());
    if (hit.index < 0 || hit.index != pressed.index || hit.part != pressed.part || hit.column != pressed.column) {
        return;
    }
    switch (hit.part) {
    case Part::Code: Q_EMIT copyAsked(codeIn(hit.index, hit.column)); break;
    case Part::Copy: Q_EMIT copyInFormatAsked(m_places.at(hit.index)); break;
    case Part::More: Q_EMIT menuAsked(m_places.at(hit.index), hit.box); break;
    case Part::Grip:
    case Part::Color:
        chooseIndex(hit.index);
        Q_EMIT activated(m_chosen);
        break;
    case Part::None: break;
    }
}

void PaletteView::mouseDoubleClickEvent(QMouseEvent* event)
{
    const Hit hit = hitAt(event->pos());
    if (m_list && m_rights.names && hit.part == Part::Color && nameBox(hit.index).contains(event->pos())) {
        m_pressed = {};
        rename(m_places.at(hit.index));
        return;
    }
    mousePressEvent(event);
}

void PaletteView::leaveEvent(QEvent* /*event*/)
{
    m_hover = {};
    unsetCursor();
    update();
}

void PaletteView::contextMenuEvent(QContextMenuEvent* event)
{
    if (event->reason() == QContextMenuEvent::Mouse) {
        const Hit hit = hitAt(event->pos());
        if (hit.index >= 0) {
            chooseIndex(hit.index);
            Q_EMIT menuAsked(m_places.at(hit.index), QRect(event->pos(), QSize(1, 1)));
        }
    } else if (m_chosen >= 0) {
        const auto index = static_cast<int>(m_places.indexOf(m_chosen));
        Q_EMIT menuAsked(m_chosen, m_list ? buttonBox(index, true) : boxAt(index));
    }
}

QString PaletteView::tipFor(const Hit& hit) const
{
    if (hit.index < 0) {
        return {};
    }
    const int place = m_places.at(hit.index);
    switch (hit.part) {
    case Part::Grip: return tr("Drag to change the order");
    case Part::Code: return tr("Copy %1").arg(codeIn(hit.index, hit.column));
    case Part::Copy: return tr("Copy in the chosen format");
    case Part::More: return tr("More for this color");
    case Part::Color: return u"%1, %2"_s.arg(m_names.at(place), core::codeOf(m_colors.at(place).color, u"hex"_s));
    case Part::None: break;
    }
    return {};
}

bool PaletteView::event(QEvent* event)
{
    if (event->type() == QEvent::ToolTip) {
        const auto* help = static_cast<QHelpEvent*>(event);
        const Hit hit = hitAt(help->pos());
        if (const QString tip = tipFor(hit); !tip.isEmpty()) {
            QToolTip::showText(help->globalPos(), plainTip(tip), this, hit.box);
        } else {
            QToolTip::hideText();
        }
        return true;
    }
    return QWidget::event(event);
}

void PaletteView::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LayoutDirectionChange || event->type() == QEvent::FontChange) {
        layoutAgain();
    }
}

// ---- keyboard ----

void PaletteView::focusInEvent(QFocusEvent* event)
{
    QWidget::focusInEvent(event);
    const bool byKey = event->reason() == Qt::TabFocusReason || event->reason() == Qt::BacktabFocusReason;
    if (byKey && m_chosen < 0 && !m_places.isEmpty()) {
        setChosen(m_places.constFirst());
    }
}

void PaletteView::keyPressEvent(QKeyEvent* event)
{
    const auto count = static_cast<int>(m_places.size());
    const auto index = static_cast<int>(m_places.indexOf(m_chosen));
    if (event->key() == Qt::Key_Escape && m_dragged >= 0) {
        endDrag();
        m_pressed = {};
        update();
        return;
    }
    if (count == 0) {
        QWidget::keyPressEvent(event);
        return;
    }
    const int across = m_list ? 1 : perRow(width() - (2 * gap::small()));
    const int page = m_list ? 8 : across * 3;
    const int ahead = isRightToLeft() ? -1 : 1;
    const Qt::KeyboardModifiers held = event->modifiers() & ~Qt::KeypadModifier;
    const bool plain = held == Qt::NoModifier;
    if (held == Qt::AltModifier && (event->key() == Qt::Key_Up || event->key() == Qt::Key_Down)) {
        const int to = index + (event->key() == Qt::Key_Up ? -1 : 1);
        if (m_rights.names && m_rights.order && index >= 0 && to >= 0 && to < count) {
            Q_EMIT moveAsked(m_places.at(index), m_places.at(to));
        }
        return;
    }
    int next = -1;
    switch (event->key()) {
    case Qt::Key_Up: next = index - across; break;
    case Qt::Key_Down: next = index < 0 ? 0 : index + across; break;
    case Qt::Key_Left: next = m_list ? -1 : index - ahead; break;
    case Qt::Key_Right: next = m_list ? -1 : index + ahead; break;
    case Qt::Key_Home: next = 0; break;
    case Qt::Key_End: next = count - 1; break;
    case Qt::Key_PageUp: next = std::max(0, index - page); break;
    case Qt::Key_PageDown: next = std::min(count - 1, index + page); break;
    case Qt::Key_Return:
    case Qt::Key_Enter:
    case Qt::Key_Space:
        if (index >= 0) {
            chooseIndex(index);
            Q_EMIT activated(m_chosen);
        }
        return;
    case Qt::Key_F2:
        if (plain) {
            rename(m_chosen);
        }
        return;
    case Qt::Key_Delete:
        if (plain && m_rights.remove && index >= 0) {
            Q_EMIT removeAsked(m_chosen);
        }
        return;
    default: QWidget::keyPressEvent(event); return;
    }
    if (!plain) {
        QWidget::keyPressEvent(event);
        return;
    }
    if (next >= 0 && next < count) {
        chooseIndex(next);
    }
}

// ---- names ----

void PaletteView::rename(int place)
{
    if (!m_rights.names || !m_places.contains(place)) {
        return;
    }
    setChosen(place);
    if (!m_list) {
        Q_EMIT renameAsked(place);
        return;
    }
    endRename(true);
    m_editing = place;
    m_editor = new QLineEdit(this);
    m_editor->setObjectName(u"colorName"_s);
    m_editor->setAccessibleName(tr("Name of the color"));
    m_editor->setPlaceholderText(core::shownName({m_colors.at(place).color}));
    m_editor->setMaxLength(60);
    m_editor->setText(m_colors.at(place).name);
    const QRect box = nameBox(static_cast<int>(m_places.indexOf(place)));
    const int height = std::min(size::control(), box.height());
    m_editor->setGeometry(box.x() - gap::related(), box.y() + ((box.height() - height) / 2), std::min(box.width(), scaled(220)), height);
    m_editor->installEventFilter(this);
    m_editor->show();
    m_editor->selectAll();
    m_editor->setFocus(Qt::OtherFocusReason);
    Q_EMIT showAsked(boxOf(place));
    update();
}

void PaletteView::endRename(bool keep)
{
    if (m_editor == nullptr) {
        return;
    }
    QLineEdit* editor = m_editor;
    const int place = m_editing;
    const QString name = editor->text().simplified();
    const bool hadFocus = editor->hasFocus();
    m_editor = nullptr;
    m_editing = -1;
    editor->removeEventFilter(this);
    editor->hide();
    editor->deleteLater();
    if (hadFocus) {
        setFocus(Qt::OtherFocusReason);
    }
    update();
    if (keep && place >= 0 && place < m_colors.size() && name != m_colors.at(place).name) {
        Q_EMIT renamed(place, name);
    }
}

bool PaletteView::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_editor) {
        if (event->type() == QEvent::ShortcutOverride && static_cast<QKeyEvent*>(event)->key() == Qt::Key_Escape) {
            event->accept();
            return true;
        }
        if (event->type() == QEvent::KeyPress) {
            const int key = static_cast<QKeyEvent*>(event)->key();
            if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Escape) {
                endRename(key != Qt::Key_Escape);
                return true;
            }
        }
        if (event->type() == QEvent::FocusOut && static_cast<QFocusEvent*>(event)->reason() != Qt::PopupFocusReason &&
            static_cast<QFocusEvent*>(event)->reason() != Qt::ActiveWindowFocusReason) {
            endRename(true);
        }
    }
    return QWidget::eventFilter(watched, event);
}

// ---- PaletteHeader ----

PaletteHeader::PaletteHeader(PaletteView* view, QWidget* parent)
    : QWidget(parent)
    , m_view(view)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(view, &PaletteView::columnsChanged, this, qOverload<>(&QWidget::update));
    connect(notifier(), &StyleNotifier::scaleChanged, this, &QWidget::updateGeometry);
}

PaletteHeader::~PaletteHeader() = default;

QSize PaletteHeader::sizeHint() const
{
    return {scaled(200), QFontMetrics(tk::ui::font(Role::Small)).height() + scaled(10) + 1};
}

void PaletteHeader::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p(this);
    p.setFont(tk::ui::font(Role::Small));
    p.setPen(tokens(this).muted);
    const int line = height() - 1;
    const int offset = m_view->mapTo(window(), QPoint(0, 0)).x() - mapTo(window(), QPoint(0, 0)).x();
    const QList<PaletteView::Column> columns = m_view->columns();
    for (const PaletteView::Column& column : columns) {
        p.drawText(QRect(offset + column.x + pad::row(), 0, column.width - (2 * pad::row()), line - scaled(5)),
                   static_cast<int>((isRightToLeft() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter), column.title);
    }
    p.fillRect(QRect(0, line, width(), 1), hairlineColor(this));
}

} // namespace colorsmith::ui
