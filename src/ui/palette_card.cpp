#include "ui/palette_card.h"

#include "core/color_codes.h"
#include "core/palette_store.h"
#include "ui/inputs.h"
#include "ui/palette_view.h"
#include "ui/sheets.h"

#include <tk/ui/ui.h>

#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QImageReader>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;
using namespace tk::ui;

namespace colorsmith::ui {

namespace {

constexpr int kSmallUnder = 760;
constexpr int kNarrowUnder = 1000;
constexpr qint64 kMostPaletteBytes = 4 * 1024 * 1024;
constexpr int kMostPaletteColors = 2000;

QString firstFolder(QStandardPaths::StandardLocation place)
{
    const QString folder = QStandardPaths::writableLocation(place);
    return folder.isEmpty() ? QDir::homePath() : folder;
}

} // namespace

PaletteCard::PaletteCard(core::PaletteStore* store, QWidget* parent)
    : Card(parent)
    , m_store(store)
    , m_format(u"hex"_s)
    , m_palettes(new QComboBox(this))
    , m_count(new NumberLabel({}, Role::Small, this))
    , m_search(searchField(tr("Name or code"), {}, this))
    , m_searchButton(iconButton(u"search"_s, tr("Find a color by name or code"), {}, Kind::Flat, Size::Default, this))
    , m_views(new SegmentBox({tr("Grid"), tr("List")}, 1, nullptr, this, SegmentFit::Content, {u"layout-grid"_s, u"list"_s}))
    , m_remove(iconButton(u"trash"_s, tr("Remove the chosen color from the palette"), {}, Kind::Flat, Size::Default, this))
    , m_add(new FoldingButton(u"plus"_s, tr("Add color"), tr("Add the current color to this palette"), {}, false, this))
    , m_more(iconButton(u"ellipsis"_s, tr("More for this palette"), {}, Kind::Flat, Size::Default, this))
    , m_fold(iconButton(u"chevron-up"_s, tr("More room for the palette"), {}, Kind::Flat, Size::Default, this))
    , m_first(new QHBoxLayout)
    , m_second(new QHBoxLayout)
    , m_room(new QVBoxLayout)
    , m_fixed(statusLine(State::Note, tr("These colors come with ColorSmith and stay as they are. Make a palette of your own to add colors."),
                         tr("New palette..."), this))
    , m_view(new PaletteView)
    , m_header(new PaletteHeader(m_view, this))
    , m_scroll(new QScrollArea(this))
    , m_empty(new QWidget(this))
    , m_emptyTitle(label({}, Role::Heading, Tone::Text, m_empty))
    , m_emptyText(new Paragraph({}, m_empty))
    , m_clear(button(tr("Clear the search"), Kind::Default, Size::Default, {}, m_empty))
{
    m_palettes->setObjectName(u"palettes"_s);
    m_palettes->setAccessibleName(tr("Palette"));
    styleComboPopup(m_palettes);
    fitToPanel(m_palettes);
    m_search->setToolTip(tipWithKey(tr("Find a color by name or code"), QKeySequence::Find));
    setTone(m_count, Tone::Muted);
    m_searchButton->setToolTip(tipWithKey(tr("Find a color by name or code"), QKeySequence::Find));
    m_remove->setToolTip(tipWithKey(tr("Remove the chosen color from the palette"), Qt::Key_Delete));
    m_views->segment(0)->setToolTip(tr("Grid"));
    m_views->segment(1)->setToolTip(tr("List"));

    body()->setSpacing(gap::items());
    for (QHBoxLayout* row : {m_first, m_second}) {
        row->setSpacing(gap::related());
        // The grid needs room around its colors for the ring of the chosen one, so everything else
        // stands in by as much and shares their edges.
        row->setContentsMargins(gap::small(), 0, gap::small(), 0);
        body()->addLayout(row);
    }
    auto* fixed = new QVBoxLayout;
    fixed->setContentsMargins(gap::small(), 0, gap::small(), 0);
    fixed->addWidget(m_fixed);
    body()->addLayout(fixed);

    auto* listing = new QVBoxLayout;
    listing->setSpacing(gap::small());
    auto* head = new QVBoxLayout;
    head->setContentsMargins(gap::small(), 0, gap::small(), 0);
    head->addWidget(m_header);
    listing->addLayout(head);
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setFocusPolicy(Qt::NoFocus);
    m_scroll->setWidget(m_view);
    m_room->addWidget(m_scroll);
    listing->addLayout(m_room, 1);
    body()->addLayout(listing, 1);

    auto* nothing = new QVBoxLayout(m_empty);
    nothing->setContentsMargins(0, gap::items(), 0, gap::items());
    nothing->setSpacing(gap::small());
    m_emptyTitle->setAlignment(Qt::AlignCenter);
    m_emptyTitle->setWordWrap(true);
    m_emptyText->setAlignment(Qt::AlignHCenter);
    setTone(m_emptyText, Tone::Muted);
    nothing->addStretch();
    nothing->addWidget(m_emptyTitle);
    nothing->addWidget(m_emptyText);
    nothing->addSpacing(gap::small());
    nothing->addWidget(m_clear, 0, Qt::AlignHCenter);
    nothing->addStretch();
    body()->addWidget(m_empty, 1);

    connect(m_palettes, &QComboBox::activated, this, [this](int index) { m_store->setCurrent(m_palettes->itemData(index).toString()); });
    connect(m_search, &QLineEdit::textChanged, this, [this] { refresh(); });
    connect(m_search, &QLineEdit::editingFinished, this, [this] {
        if (m_searching && m_search->text().isEmpty()) {
            m_searching = false;
            QTimer::singleShot(0, this, [this] { arrange(); });
        }
    });
    connect(m_searchButton, &QToolButton::clicked, this, &PaletteCard::find);
    connect(m_views, &SegmentBox::currentChanged, this, [this](int index) {
        m_view->setList(index == 1);
        m_header->setVisible(m_view->isList() && !m_scroll->isHidden());
        arrange();
        Q_EMIT listChanged(index == 1);
    });
    connect(m_remove, &QToolButton::clicked, this, [this] { removeColor(m_view->chosen()); });
    connect(m_add, &FoldingButton::clicked, this, &PaletteCard::addCurrent);
    connect(m_more, &QToolButton::clicked, this, [this] { openMenu(paletteMenu(), m_more, m_more->rect(), true); });
    connect(m_fold, &QToolButton::clicked, this, &PaletteCard::foldAsked);
    connect(m_fixed, &StatusLine::actionTriggered, this, &PaletteCard::newPalette);
    connect(static_cast<QPushButton*>(m_clear), &QPushButton::clicked, this, [this] {
        m_search->clear();
        m_searching = false;
        arrange();
        m_view->setFocus(focusReasonNow());
    });

    connect(m_view, &PaletteView::chosenByUser, this, [this](int place) {
        arrange();
        Q_EMIT colorChosen(m_store->current().colors.at(place).color);
    });
    connect(m_view, &PaletteView::copyAsked, this, [this](const QString& code) { copy(code, tr("%1 copied").arg(code)); });
    connect(m_view, &PaletteView::copyInFormatAsked, this, [this](int place) {
        const QString code = core::codeOf(m_store->current().colors.at(place).color, m_format);
        copy(code, tr("%1 copied").arg(code));
    });
    connect(m_view, &PaletteView::menuAsked, this,
            [this](int place, const QRect& under) { openMenu(colorMenu(place), m_view, under, under.width() > 1 && m_view->isList()); });
    connect(m_view, &PaletteView::renameAsked, this, &PaletteCard::askColorName);
    connect(m_view, &PaletteView::renamed, this, &PaletteCard::nameColor);
    connect(m_view, &PaletteView::removeAsked, this, &PaletteCard::removeColor);
    connect(m_view, &PaletteView::moveAsked, this, &PaletteCard::moveColor);
    connect(m_view, &PaletteView::showAsked, m_scroll, [this](const QRect& box) {
        // After a change of layout the view has its new height only once the event loop has run.
        QTimer::singleShot(0, m_scroll, [this, box] { m_scroll->ensureVisible(box.center().x(), box.center().y(), 0, (box.height() / 2) + gap::small()); });
    });

    connect(m_store, &core::PaletteStore::listChanged, this, &PaletteCard::fillPalettes);
    connect(m_store, &core::PaletteStore::currentChanged, this, [this] {
        fillPalettes();
        m_view->setChosen(-1);
        {
            const QSignalBlocker quiet(m_search);
            m_search->clear();
        }
        m_searching = false;
        m_order = core::Order::Own;
        refresh();
        m_scroll->verticalScrollBar()->setValue(0);
        markCurrent();
    });
    connect(m_store, &core::PaletteStore::colorsChanged, this, [this](const QString& id) {
        if (id == m_store->current().id) {
            refresh();
        }
    });
    connect(m_store, &core::PaletteStore::saveFailed, this,
            [this] { say(tr("Your palettes could not be saved. Is the disk full?"), {}, {}, State::Error); });
    connect(notifier(), &StyleNotifier::scaleChanged, this, &PaletteCard::arrange);
    fillPalettes();
    refresh();
}

PaletteCard::~PaletteCard() = default;

QSize PaletteCard::sizeHint() const
{
    return {Card::sizeHint().width(), std::max(minimumHeight(), minimumSizeHint().height())};
}

void PaletteCard::setCurrentColor(const QColor& color)
{
    const bool first = !m_current.isValid();
    m_current = color;
    if (first) {
        markCurrent();
        return;
    }
    // The mark says "this is the color above": once that changes, it is no longer true.
    const int chosen = m_view->chosen();
    if (chosen >= 0 && m_store->current().colors.at(chosen).color.rgba() != color.rgba()) {
        m_view->setChosen(-1);
        arrange();
    }
}

void PaletteCard::markCurrent()
{
    const QList<core::PaletteColor>& colors = m_store->current().colors;
    const auto there = std::ranges::find_if(colors, [this](const core::PaletteColor& one) { return one.color.rgba() == m_current.rgba(); });
    m_view->setChosen(there == colors.end() ? -1 : static_cast<int>(std::distance(colors.begin(), there)), false);
    arrange();
}

void PaletteCard::setList(bool list)
{
    const QSignalBlocker quiet(m_views);
    m_views->setCurrent(list ? 1 : 0);
    m_view->setList(list);
    refresh();
}

bool PaletteCard::isList() const
{
    return m_view->isList();
}

void PaletteCard::setFolded(bool folded)
{
    const QString tip = folded ? tr("Show the sliders again") : tr("More room for the palette");
    setButtonIcon(m_fold, folded ? u"chevron-down"_s : u"chevron-up"_s);
    m_fold->setToolTip(tipWithKey(tip, Qt::CTRL | Qt::Key_M));
    m_fold->setAccessibleName(tip);
}

void PaletteCard::setRoom(int width)
{
    const bool small = width < kSmallUnder;
    const bool narrow = width < kNarrowUnder;
    if (small != m_small || narrow != m_narrow || m_first->isEmpty()) {
        m_small = small;
        m_narrow = narrow;
        arrange();
    }
}

void PaletteCard::arrange()
{
    const core::Palette& palette = m_store->current();
    const bool some = !palette.colors.isEmpty();
    const bool own = palette.kind == core::PaletteKind::Own;
    for (QHBoxLayout* row : {m_first, m_second}) {
        while (QLayoutItem* item = row->takeAt(0)) {
            delete item;
        }
    }
    m_palettes->setFixedWidth(scaled(200));
    m_search->setFixedWidth(scaled(160));
    m_first->addWidget(m_palettes);
    m_first->addWidget(m_count);
    m_first->addStretch();
    if (m_small) {
        m_first->addWidget(m_fold);
        m_second->addWidget(m_views);
        m_second->addWidget(m_search);
        m_second->addWidget(m_searchButton);
        m_second->addStretch();
        m_second->addWidget(m_remove);
        m_second->addWidget(m_add);
        m_second->addWidget(m_more);
    } else {
        for (QWidget* part : std::initializer_list<QWidget*>{m_search, m_searchButton, m_views, m_remove, m_add, m_more, m_fold}) {
            m_first->addWidget(part);
        }
    }
    const bool open = !m_narrow || m_searching || !m_search->text().isEmpty();
    m_search->setVisible(some && open);
    m_searchButton->setVisible(some && !open);
    m_views->setVisible(some);
    m_remove->setVisible(own && m_view->chosen() >= 0);
    m_add->setFolded(m_narrow);
    m_add->setEnabled(palette.kind != core::PaletteKind::Standard);
    m_count->setVisible(some);
    const int edge = m_small ? gap::groups() : pad::card();
    body()->setContentsMargins(edge - gap::small(), edge, edge - gap::small(), edge);
    const int side = m_view->isList() ? gap::small() : 0;
    m_room->setContentsMargins(side, 0, side, 0);
}

void PaletteCard::fillPalettes()
{
    const QSignalBlocker quiet(m_palettes);
    m_palettes->clear();
    for (const core::Palette& palette : m_store->all()) {
        if (palette.kind == core::PaletteKind::Own && m_palettes->count() == 2) {
            m_palettes->insertSeparator(2);
        }
        m_palettes->addItem(palette.name, palette.id);
        m_palettes->setItemData(m_palettes->count() - 1, plainTip(palette.name), Qt::ToolTipRole);
    }
    m_palettes->setCurrentIndex(m_palettes->findData(m_store->current().id));
}

void PaletteCard::refresh()
{
    const core::Palette& palette = m_store->current();
    const bool own = palette.kind == core::PaletteKind::Own;
    const auto count = static_cast<int>(palette.colors.size());
    const QString needle = m_search->text().trimmed();
    const QList<int> places = core::placesShown(palette.colors, needle, m_order);
    PaletteView::Rights rights;
    rights.names = own;
    rights.remove = own;
    rights.order = own && needle.isEmpty() && m_order == core::Order::Own;
    m_view->setColors(palette.colors, places, rights);
    // Colors come first in Recently picked, so what was chosen has moved on.
    if (const int chosen = m_view->chosen(); palette.kind == core::PaletteKind::Recent) {
        m_view->setChosen(count > 0 && palette.colors.first().color.rgba() == m_current.rgba() ? 0 : -1);
    } else if (chosen >= 0 && (chosen >= count || palette.colors.at(chosen).color.rgba() != m_current.rgba())) {
        m_view->setChosen(-1);
    }

    m_count->setText(!needle.isEmpty() ? tr("%1 of %2").arg(places.size()).arg(count)
                     : count == 1      ? tr("1 color")
                                       : tr("%1 colors").arg(count));
    const Shown shown = count == 0 ? Shown::Empty : places.isEmpty() ? Shown::NoneFound : Shown::Colors;
    m_scroll->setVisible(shown == Shown::Colors);
    m_header->setVisible(shown == Shown::Colors && m_view->isList());
    m_empty->setVisible(shown != Shown::Colors);
    m_clear->setVisible(shown == Shown::NoneFound);
    m_emptyText->setVisible(shown == Shown::Empty);
    if (shown == Shown::NoneFound) {
        m_emptyTitle->setText(tr("No color matches \u201c%1\u201d").arg(needle));
    } else if (palette.kind == core::PaletteKind::Recent) {
        m_emptyTitle->setText(tr("No colors picked yet"));
        m_emptyText->setParagraph(tr("Colors you pick from the screen or make with Random are kept here, the newest first."));
    } else {
        m_emptyTitle->setText(tr("No colors in this palette yet"));
        m_emptyText->setParagraph(tr("Add color puts the current color here."));
    }
    m_fixed->setVisible(palette.kind == core::PaletteKind::Standard);
    arrange();
}

void PaletteCard::find()
{
    if (m_store->current().colors.isEmpty()) {
        return;
    }
    m_searching = true;
    arrange();
    m_search->setFocus(Qt::ShortcutFocusReason);
    m_search->selectAll();
}

// ---- what is said ----

void PaletteCard::say(const QString& text, const QString& action, std::function<void()> onAction, State state)
{
    showToast(window(), text, action, std::move(onAction), state);
}

void PaletteCard::copy(const QString& text, const QString& said)
{
    QApplication::clipboard()->setText(text);
    say(said);
}

void PaletteCard::openMenu(QMenu* menu, const QWidget* under, const QRect& box, bool atEnd)
{
    menu->setAttribute(Qt::WA_DeleteOnClose);
    popUnderBox(menu, under, box, atEnd);
}

// ---- one color ----

void PaletteCard::addCurrent()
{
    const core::Palette& palette = m_store->current();
    if (palette.kind == core::PaletteKind::Recent) {
        m_store->addRecent(m_current);
        m_view->setChosen(0);
        arrange();
        say(tr("Color added"));
        return;
    }
    if (palette.kind != core::PaletteKind::Own) {
        return;
    }
    const auto there = std::ranges::find_if(palette.colors, [this](const core::PaletteColor& one) { return one.color.rgba() == m_current.rgba(); });
    if (there != palette.colors.end()) {
        m_view->setChosen(static_cast<int>(std::distance(palette.colors.begin(), there)));
        arrange();
        say(tr("%1 is already in this palette.").arg(core::codeOf(m_current, u"hex"_s)), {}, {}, State::Note);
        return;
    }
    QList<core::PaletteColor> colors = palette.colors;
    colors.append({m_current});
    m_store->setColors(palette.id, colors);
    m_view->setChosen(static_cast<int>(colors.size()) - 1);
    arrange();
    say(tr("Color added"));
}

void PaletteCard::removeColor(int place)
{
    const core::Palette before = m_store->current();
    if (before.kind != core::PaletteKind::Own || place < 0 || place >= before.colors.size()) {
        return;
    }
    QList<core::PaletteColor> colors = before.colors;
    colors.removeAt(place);
    m_view->setChosen(-1);
    m_store->setColors(before.id, colors);
    say(tr("Color removed"), tr("Undo"), [this, before] { m_store->setColors(before.id, before.colors); });
}

void PaletteCard::moveColor(int from, int to)
{
    const core::Palette& palette = m_store->current();
    QList<core::PaletteColor> colors = palette.colors;
    if (palette.kind != core::PaletteKind::Own || from < 0 || to < 0 || from >= colors.size() || to >= colors.size()) {
        return;
    }
    colors.move(from, to);
    m_store->setColors(palette.id, colors);
    m_view->setChosen(to);
    arrange();
}

void PaletteCard::nameColor(int place, const QString& name)
{
    const core::Palette& palette = m_store->current();
    QList<core::PaletteColor> colors = palette.colors;
    if (palette.kind != core::PaletteKind::Own || place < 0 || place >= colors.size()) {
        return;
    }
    colors[place].name = name;
    m_store->setColors(palette.id, colors);
}

void PaletteCard::askColorName(int place)
{
    const core::PaletteColor one = m_store->current().colors.at(place);
    const QString id = m_store->current().id;
    askName(window(),
            {.title = tr("Rename color"),
             .value = one.name,
             .example = core::shownName({one.color}),
             .action = tr("Rename"),
             .help = tr("Without a name it is called after the nearest standard color.")},
            [this, id, place](const QString& name) {
                if (m_store->current().id == id) {
                    nameColor(place, name);
                }
            });
}

void PaletteCard::addToAnother(int place)
{
    const core::Palette& from = m_store->current();
    const core::PaletteColor one = from.colors.at(place);
    const bool any = std::ranges::any_of(m_store->all(), [&from](const core::Palette& palette) {
        return palette.kind == core::PaletteKind::Own && palette.id != from.id;
    });
    if (!any) {
        askName(window(),
                {.title = tr("New palette"), .example = tr("Shop window"), .action = tr("Create palette"), .missing = tr("Type a name to create the palette.")},
                [this, one, back = from.id](const QString& name) {
                    m_store->create(name, {one});
                    m_store->setCurrent(back);
                    say(tr("Color added to %1").arg(name));
                });
        return;
    }
    askPaletteFor(window(), *m_store, from.id, one.color, core::shownName(one), [this, one](const QString& id) {
        const core::Palette* to = m_store->find(id);
        if (to == nullptr) {
            return;
        }
        QList<core::PaletteColor> colors = to->colors;
        const QString name = to->name;
        if (std::ranges::any_of(colors, [&one](const core::PaletteColor& other) { return other.color.rgba() == one.color.rgba(); })) {
            say(tr("%1 is already in %2.").arg(core::codeOf(one.color, u"hex"_s), name), {}, {}, State::Note);
            return;
        }
        colors.append(one);
        m_store->setColors(id, colors);
        say(tr("Color added to %1").arg(name));
    });
}

QMenu* PaletteCard::colorMenu(int place)
{
    const core::Palette& palette = m_store->current();
    const bool own = palette.kind == core::PaletteKind::Own;
    const QColor color = palette.colors.at(place).color;
    const bool ordered = own && m_order == core::Order::Own && m_search->text().trimmed().isEmpty();
    auto* menu = new QMenu(this);
    menu->setObjectName(u"colorMenu"_s);
    for (const auto& [id, words] : {std::pair{u"hex"_s, tr("Copy HEX")}, std::pair{u"rgb"_s, tr("Copy RGB")}, std::pair{u"hsl"_s, tr("Copy HSL")}}) {
        const QString code = core::codeOf(color, id);
        connect(addMenuItem(menu, u"copy"_s, words), &QAction::triggered, this, [this, code] { copy(code, tr("%1 copied").arg(code)); });
    }
    menu->addSeparator();
    if (own) {
        connect(addMenuItem(menu, u"pencil"_s, tr("Rename..."), Qt::Key_F2), &QAction::triggered, this, [this, place] {
            QTimer::singleShot(0, m_view, [this, place] { m_view->rename(place); });
        });
        QAction* earlier = addMenuItem(menu, u"arrow-up"_s, tr("Move earlier"), Qt::ALT | Qt::Key_Up);
        QAction* later = addMenuItem(menu, u"arrow-down"_s, tr("Move later"), Qt::ALT | Qt::Key_Down);
        earlier->setEnabled(ordered && place > 0);
        later->setEnabled(ordered && place + 1 < palette.colors.size());
        connect(earlier, &QAction::triggered, this, [this, place] { moveColor(place, place - 1); });
        connect(later, &QAction::triggered, this, [this, place] { moveColor(place, place + 1); });
    }
    connect(addMenuItem(menu, u"palette"_s, tr("Add to another palette...")), &QAction::triggered, this, [this, place] { addToAnother(place); });
    if (own) {
        menu->addSeparator();
        connect(addDangerItem(menu, u"trash"_s, tr("Remove"), Qt::Key_Delete), &QAction::triggered, this, [this, place] { removeColor(place); });
    }
    return menu;
}

// ---- the palette ----

QMenu* PaletteCard::paletteMenu()
{
    const core::Palette& palette = m_store->current();
    const bool own = palette.kind == core::PaletteKind::Own;
    const bool some = !palette.colors.isEmpty();
    auto* menu = new QMenu(this);
    menu->setObjectName(u"paletteMenu"_s);
    connect(addMenuItem(menu, u"plus"_s, tr("New palette...")), &QAction::triggered, this, &PaletteCard::newPalette);
    connect(addMenuItem(menu, u"image"_s, tr("New from image...")), &QAction::triggered, this, [this] {
        if (const QString path = askImageFile(); !path.isEmpty()) {
            openImage(path);
        }
    });
    connect(addMenuItem(menu, u"file-text"_s, tr("New from file...")), &QAction::triggered, this, [this] {
        const QString path = QFileDialog::getOpenFileName(this, tr("New palette from a file"), firstFolder(QStandardPaths::DocumentsLocation),
                                                          tr("Text files (*.txt *.css *.gpl *.hex);;All files (*)"));
        if (!path.isEmpty()) {
            openPaletteFile(path);
        }
    });
    menu->addSeparator();
    QAction* rename = addMenuItem(menu, u"pencil"_s, tr("Rename..."));
    rename->setEnabled(own);
    connect(rename, &QAction::triggered, this, &PaletteCard::renamePalette);
    QAction* save = addMenuItem(menu, u"download"_s, tr("Save to a file..."));
    save->setEnabled(some);
    connect(save, &QAction::triggered, this, &PaletteCard::saveToFile);
    menu->addSeparator();
    const auto count = static_cast<int>(palette.colors.size());
    QAction* codes = addMenuItem(menu, u"copy"_s, tr("Copy all as codes"));
    codes->setEnabled(some);
    connect(codes, &QAction::triggered, this, [this, count] {
        copy(core::codeLines(m_store->current().colors), count == 1 ? tr("1 color copied") : tr("%1 colors copied").arg(count));
    });
    QAction* css = addMenuItem(menu, u"file-code"_s, tr("Copy all as CSS variables"));
    css->setEnabled(some);
    connect(css, &QAction::triggered, this, [this, count] {
        copy(core::cssVariables(m_store->current().colors),
             count == 1 ? tr("1 color copied as a CSS variable") : tr("%1 colors copied as CSS variables").arg(count));
    });
    auto* orders = new QMenu(tr("Order"), menu);
    orders->setIcon(icons::themed(u"arrow-up-down"_s));
    orders->setEnabled(some);
    auto* group = new QActionGroup(orders);
    for (const auto& [order, name] : {std::pair{core::Order::Own, tr("My order")}, std::pair{core::Order::Hue, tr("Hue")},
                                      std::pair{core::Order::Lightness, tr("Lightness")}, std::pair{core::Order::Name, tr("Name")}}) {
        QAction* one = orders->addAction(name);
        one->setCheckable(true);
        one->setChecked(order == m_order);
        group->addAction(one);
        connect(one, &QAction::triggered, this, [this, order] {
            m_order = order;
            refresh();
        });
    }
    menu->addMenu(orders);
    menu->addSeparator();
    QAction* clear = addMenuItem(menu, u"eraser"_s, tr("Clear all colors"));
    clear->setEnabled(palette.kind != core::PaletteKind::Standard && some);
    connect(clear, &QAction::triggered, this, &PaletteCard::clearColors);
    QAction* gone = own ? addDangerItem(menu, u"trash"_s, tr("Delete palette")) : addMenuItem(menu, u"trash"_s, tr("Delete palette"));
    gone->setEnabled(own);
    connect(gone, &QAction::triggered, this, &PaletteCard::deletePalette);
    return menu;
}

void PaletteCard::newPalette()
{
    askName(window(),
            {.title = tr("New palette"), .example = tr("Shop window"), .action = tr("Create palette"), .missing = tr("Type a name to create the palette.")},
            [this](const QString& name) { m_store->create(name); });
}

void PaletteCard::renamePalette()
{
    const core::Palette& palette = m_store->current();
    if (palette.kind != core::PaletteKind::Own) {
        return;
    }
    askName(window(), {.title = tr("Rename palette"), .value = palette.name, .action = tr("Rename"), .missing = tr("Type a name.")},
            [this, id = palette.id](const QString& name) { m_store->rename(id, name); });
}

QString PaletteCard::askImageFile()
{
    QStringList kinds;
    const QList<QByteArray> formats = QImageReader::supportedImageFormats();
    for (const QByteArray& format : formats) {
        kinds.append(u"*."_s + QString::fromLatin1(format));
    }
    return QFileDialog::getOpenFileName(this, tr("New palette from an image"), firstFolder(QStandardPaths::PicturesLocation),
                                        tr("Images (%1);;All files (*)").arg(kinds.join(u' ')));
}

void PaletteCard::openImage(const QString& path)
{
    QString error;
    const QImage image = readImage(path, &error);
    if (image.isNull()) {
        say(error, {}, {}, State::Error);
        return;
    }
    askImagePalette(window(), path, image, [this] { return askImageFile(); }, [this](const QString& name, const QList<QColor>& colors) {
        QList<core::PaletteColor> all;
        for (const QColor& color : colors) {
            all.append({color});
        }
        m_store->create(name, all);
    });
}

void PaletteCard::openPaletteFile(const QString& path)
{
    const QFileInfo info(path);
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        say(tr("%1 could not be opened.").arg(info.fileName()), {}, {}, State::Error);
        return;
    }
    const core::ReadPalette read = core::readPalette(QString::fromUtf8(file.read(kMostPaletteBytes)));
    if (read.colors.isEmpty()) {
        say(tr("%1 has no color codes. ColorSmith reads one code on each line.").arg(info.fileName()), {}, {}, State::Error);
        return;
    }
    const QList<core::PaletteColor> colors = read.colors.first(std::min<qsizetype>(read.colors.size(), kMostPaletteColors));
    m_store->create(info.completeBaseName(), colors);
    QString words = colors.size() == 1 ? tr("1 color added from %1.").arg(info.fileName())
                                       : tr("%1 colors added from %2.").arg(colors.size()).arg(info.fileName());
    if (colors.size() < read.colors.size()) {
        words += u' ' + tr("The rest were left out: a palette holds up to %1.").arg(kMostPaletteColors);
    } else if (read.skipped == 1) {
        words += u' ' + tr("1 line was not a color code.");
    } else if (read.skipped > 1) {
        words += u' ' + tr("%1 lines were not color codes.").arg(read.skipped);
    }
    say(words);
}

void PaletteCard::saveToFile()
{
    const core::Palette palette = m_store->current();
    const QString start = firstFolder(QStandardPaths::DocumentsLocation) + u'/' + fileNameFrom(palette.name) + u".txt"_s;
    QString path = QFileDialog::getSaveFileName(this, tr("Save palette"), start, tr("Text files (*.txt)"));
    if (path.isEmpty()) {
        return;
    }
    if (QFileInfo(path).suffix().isEmpty()) {
        path += u".txt"_s;
    }
    QSaveFile file(path);
    const QByteArray text = core::codeLines(palette.colors).toUtf8();
    if (!file.open(QIODevice::WriteOnly) || file.write(text) != text.size() || !file.commit()) {
        say(tr("Could not save: %1").arg(file.errorString()), tr("Choose another folder"), [this] { saveToFile(); }, State::Error);
        return;
    }
    say(tr("%1 saved").arg(QFileInfo(path).fileName()));
}

void PaletteCard::clearColors()
{
    const core::Palette before = m_store->current();
    m_view->setChosen(-1);
    m_store->setColors(before.id, {});
    say(tr("Colors cleared"), tr("Undo"), [this, before] { m_store->setColors(before.id, before.colors); });
}

void PaletteCard::deletePalette()
{
    const core::Palette before = m_store->current();
    const int place = m_store->remove(before.id);
    if (place >= 0) {
        say(tr("Palette deleted"), tr("Undo"), [this, before, place] { m_store->restore(before, place); });
    }
}

} // namespace colorsmith::ui
