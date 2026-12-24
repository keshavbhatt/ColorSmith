#include "ui/main_window.h"

#include "core/color_codes.h"
#include "core/palette_store.h"
#include "core/settings.h"
#include "platform/screen_picker.h"
#include "ui/app_sheets.h"
#include "ui/contrast_page.h"
#include "ui/gradient_page.h"
#include "ui/mixer.h"
#include "ui/palette_card.h"
#include "ui/palette_view.h"
#include "ui/still_picker.h"

#include <tk/ui/ui.h>

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QStackedWidget>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;
using namespace tk::ui;

namespace colorsmith::ui {

namespace {

constexpr int kSmallUnder = 760;
constexpr int kToolsFoldUnder = 820;
constexpr int kFirstWidth = 1024;
constexpr int kFirstHeight = 820;
constexpr int kLeastWidth = 460;
constexpr int kLeastHeight = 420;
constexpr int kPaletteHeight = 200;
constexpr int kMostExtra = 260;
constexpr int kFoldPast = 48;
constexpr int kPickLimit = 90'000;

const QKeySequence kPickKey(Qt::CTRL | Qt::Key_P);
const QKeySequence kRandomKey(Qt::CTRL | Qt::Key_R);
const QKeySequence kGradientKey(Qt::CTRL | Qt::Key_G);
const QKeySequence kContrastKey(Qt::CTRL | Qt::SHIFT | Qt::Key_C);
const QKeySequence kBackKey(Qt::ALT | Qt::Key_Left);
const QKeySequence kSettingsKey(Qt::CTRL | Qt::Key_Comma);
const QKeySequence kShortcutsKey(Qt::CTRL | Qt::Key_K);
const QKeySequence kQuitKey(Qt::CTRL | Qt::Key_Q);

QIcon appIcon()
{
    return QIcon(u":/icons/colorsmith.svg"_s);
}

} // namespace

// ---- Divider ----

Divider::Divider(QWidget* parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setCursor(Qt::SizeVerCursor);
    setFocusPolicy(Qt::TabFocus);
    setAccessibleName(tr("Room for the sliders"));
    setToolTip(tr("Drag to share the room between the sliders and the palette"));
    connect(notifier(), &StyleNotifier::scaleChanged, this, &QWidget::updateGeometry);
}

Divider::~Divider() = default;

QSize Divider::sizeHint() const
{
    return {scaled(120), scaled(16)};
}

void Divider::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(m_hover || m_held ? tokens(this).outline : tokens(this).track);
    const QSizeF size(scaled(40), scaled(4));
    p.drawRoundedRect(QRectF(QPointF((width() - size.width()) / 2, (height() - size.height()) / 2), size), size.height() / 2, size.height() / 2);
}

void Divider::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        m_held = true;
        m_from = qRound(event->globalPosition().y());
        Q_EMIT started();
        update();
    }
}

void Divider::mouseMoveEvent(QMouseEvent* event)
{
    if (m_held) {
        Q_EMIT dragged(qRound(event->globalPosition().y()) - m_from);
    }
}

void Divider::mouseReleaseEvent(QMouseEvent* /*event*/)
{
    if (m_held) {
        m_held = false;
        update();
        Q_EMIT ended();
    }
}

void Divider::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Up || event->key() == Qt::Key_Down) {
        Q_EMIT nudged(event->key() == Qt::Key_Down ? 20 : -20);
        return;
    }
    QWidget::keyPressEvent(event);
}

void Divider::enterEvent(QEnterEvent* /*event*/)
{
    m_hover = true;
    update();
}

void Divider::leaveEvent(QEvent* /*event*/)
{
    m_hover = false;
    update();
}

// ---- MainWindow ----

MainWindow::MainWindow(core::PaletteStore* store, core::Settings* settings, QWidget* parent)
    : QMainWindow(parent)
    , m_store(store)
    , m_settings(settings)
    , m_picker(new ScreenPicker(this))
    , m_stillPicker(new StillPicker(this))
    , m_pickLimit(new QTimer(this))
    , m_pages(new QStackedWidget(this))
{
    setObjectName(u"mainWindow"_s);
    setWindowTitle(u"ColorSmith"_s);
    setWindowIcon(appIcon());
    m_host.colors = {store, [this] { return m_mixer->color(); }};
    m_host.settings = settings;
    m_host.pick = [this](QAbstractButton* button, std::function<void(const QColor&)> use) { pick(button, std::move(use)); };

    auto* centre = new Pane(this, {}, false);
    auto* column = new QVBoxLayout(centre);
    column->setContentsMargins(0, 0, 0, 0);
    column->addWidget(m_pages);
    setCentralWidget(centre);

    QWidget* home = buildHome();
    m_pages->addWidget(home);
    m_gradient = new GradientPage(m_host);
    m_gradientTool = buildTool(tr("Gradient maker"), m_gradient);
    m_contrast = new ContrastPage(m_host);
    m_contrastTool = buildTool(tr("Contrast checker"), m_contrast);
    m_full = new GradientView;
    m_full->setCorner(0);
    QPushButton* exit = button(tr("Exit full screen"), Kind::Flat, Size::Default, u"minimize"_s);
    exit->setToolTip(tipWithKey(tr("Exit full screen"), Qt::Key_Escape));
    connect(exit, &QPushButton::clicked, this, &MainWindow::back);
    m_full->setOverlay(exit);
    m_pages->addWidget(m_gradientTool.page);
    m_pages->addWidget(m_contrastTool.page);
    m_pages->addWidget(m_full);

    connect(m_gradient, &GradientPage::fullScreenAsked, this, &MainWindow::enterFullScreen);
    m_pickLimit->setSingleShot(true);
    m_pickLimit->setInterval(kPickLimit);
    connect(m_pickLimit, &QTimer::timeout, this, &MainWindow::endPick);
    const auto fail = [this](const QString& message) {
        endPick();
        showToast(this, message, {}, {}, State::Error);
    };
    const auto take = [this](const QColor& color) {
        const auto use = m_pickUse;
        endPick();
        if (use) {
            use(color);
            m_store->addRecent(color);
        }
    };
    connect(m_picker, &ScreenPicker::cancelled, this, &MainWindow::endPick);
    connect(m_picker, &ScreenPicker::errorOccurred, this, fail);
    connect(m_picker, &ScreenPicker::colorPicked, this, take);
    connect(m_stillPicker, &StillPicker::cancelled, this, &MainWindow::endPick);
    connect(m_stillPicker, &StillPicker::errorOccurred, this, fail);
    connect(m_stillPicker, &StillPicker::colorPicked, this, take);

    buildActions();
    qApp->installEventFilter(this);

    // ---- as it was left ----
    const QColor last = settings->lastColor();
    m_mixer->setColor(last.isValid() ? last : core::randomColor());
    m_mixer->setFormat(settings->format());
    m_palette->setFormat(m_mixer->format());
    m_palette->setCurrentColor(m_mixer->color());
    m_palette->setList(settings->showsList());
    m_mixer->setExtra(std::clamp(settings->slidersExtra(), 0, kMostExtra));
    setFolded(settings->isFolded(settings->showsList()));
    setMinimumSize(scaled(kLeastWidth), scaled(kLeastHeight));
    connect(notifier(), &StyleNotifier::scaleChanged, this, [this] {
        setMinimumSize(scaled(kLeastWidth), scaled(kLeastHeight));
        arrange();
    });
    if (const QByteArray geometry = settings->windowGeometry(); geometry.isEmpty() || !restoreGeometry(geometry)) {
        const QScreen* on = screen();
        const QSize room = on != nullptr ? on->availableGeometry().size() * 0.92 : QSize(4096, 4096);
        resize(QSize(scaled(kFirstWidth), scaled(kFirstHeight)).boundedTo(room));
    }
    arrange();
}

MainWindow::~MainWindow()
{
    qApp->removeEventFilter(this);
}

QWidget* MainWindow::buildHome()
{
    auto* home = new QWidget;
    auto* column = new QVBoxLayout(home);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);

    auto* bar = new ToolBar(home);
    auto* start = new QWidget(bar);
    auto* startRow = new QHBoxLayout(start);
    startRow->setContentsMargins(0, 0, 0, 0);
    m_brand = brandMark(u"ColorSmith"_s, appIcon(), start);
    m_mark = new IconTile(u"droplet"_s, 28, true, start);
    m_mark->setPicture(appIcon());
    startRow->addWidget(m_brand);
    startRow->addWidget(m_mark);
    bar->addWidget(start);
    bar->addStretch();
    // These two change the color here; the ones after them open a page.
    auto* color = new QWidget(bar);
    auto* colorRow = new QHBoxLayout(color);
    colorRow->setContentsMargins(0, 0, 0, 0);
    colorRow->setSpacing(1);
    m_pick = button(tr("Pick color"), Kind::Primary, Size::Default, u"pipette"_s, color);
    m_pick->setProperty("join", u"end"_s);
    m_pick->setObjectName(u"pick"_s);
    m_pick->setToolTip(tipWithKey(tr("Pick a color from the screen"), kPickKey));
    setBusyWords(m_pick, tr("Picking..."));
    connect(m_pick, &QPushButton::clicked, this, &MainWindow::pickColor);
    auto* random = new FoldingButton(u"shuffle"_s, tr("Random"), tr("Random color"), kRandomKey, Kind::Primary, color);
    random->joinStart();
    colorRow->addWidget(m_pick);
    colorRow->addWidget(random);
    bar->addWidget(color);
    bar->addSeparator();
    auto* gradient = new FoldingButton(u"blend"_s, tr("Gradient"), tr("Gradient maker"), kGradientKey, Kind::Default, bar);
    auto* contrast = new FoldingButton(u"contrast"_s, tr("Contrast"), tr("Contrast checker"), kContrastKey, Kind::Default, bar);
    connect(random, &FoldingButton::clicked, this, &MainWindow::randomColor);
    connect(gradient, &FoldingButton::clicked, this, [this] { open(Page::Gradient); });
    connect(contrast, &FoldingButton::clicked, this, [this] { open(Page::Contrast); });
    m_tools = {random, gradient, contrast};
    bar->addWidget(gradient);
    bar->addWidget(contrast);
    bar->addStretch();
    m_menuSide = new QWidget(bar);
    auto* menuRow = new QHBoxLayout(m_menuSide);
    menuRow->setContentsMargins(0, 0, 0, 0);
    menuRow->addStretch();
    m_homeMenu = iconButton(u"menu"_s, tr("Main menu"), {}, Kind::Flat, Size::Default, m_menuSide);
    m_homeMenu->setToolTip(tipWithKey(tr("Main menu"), Qt::Key_F10));
    connect(m_homeMenu, &QToolButton::clicked, this, &MainWindow::openMainMenu);
    menuRow->addWidget(m_homeMenu);
    bar->addWidget(m_menuSide);
    column->addWidget(bar);

    m_homeScroll = new QScrollArea(home);
    m_homeScroll->setWidgetResizable(true);
    m_homeScroll->setFrameShape(QFrame::NoFrame);
    m_homeScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_homeScroll->setFocusPolicy(Qt::NoFocus);
    auto* content = new QWidget;
    m_homeColumn = new QVBoxLayout(content);
    m_homeColumn->setSpacing(0);
    m_mixer = new Mixer(content);
    m_divider = new Divider(content);
    m_palette = new PaletteCard(m_store, content);
    m_homeColumn->addWidget(m_mixer);
    m_homeColumn->addWidget(m_divider);
    m_homeColumn->addWidget(m_palette, 1);
    m_homeScroll->setWidget(content);
    column->addWidget(m_homeScroll, 1);

    connect(m_mixer, &Mixer::colorChanged, m_palette, &PaletteCard::setCurrentColor);
    connect(m_mixer, &Mixer::formatChanged, m_palette, &PaletteCard::setFormat);
    connect(m_mixer, &Mixer::copyAsked, this, &MainWindow::copy);
    connect(m_palette, &PaletteCard::colorChosen, m_mixer, &Mixer::setColor);
    connect(m_mixer, &Mixer::foldAsked, this, [this] {
        setFolded(!m_mixer->isFolded());
        storeFolded();
    });
    connect(m_palette, &PaletteCard::listChanged, this, [this](bool list) {
        m_settings->setShowsList(list);
        setFolded(m_settings->isFolded(list));
    });
    connect(m_divider, &Divider::started, this, [this] {
        m_foldedBefore = m_mixer->isFolded();
        m_extraBefore = m_foldedBefore ? -m_mixer->foldedAway() : m_mixer->extra();
    });
    connect(m_divider, &Divider::dragged, this, [this](int by) {
        const int moved = qRound(by / textScale());
        const int wanted = m_extraBefore + moved;
        const bool fold = m_foldedBefore ? moved < kFoldPast : wanted < -kFoldPast;
        if (fold != m_mixer->isFolded()) {
            m_mixer->setFolded(fold);
        }
        if (!fold) {
            m_mixer->setExtra(std::clamp(wanted, 0, kMostExtra));
        }
    });
    connect(m_divider, &Divider::ended, this, [this] {
        storeFolded();
        m_settings->setSlidersExtra(m_mixer->extra());
    });
    connect(m_divider, &Divider::nudged, this, [this](int by) {
        const bool opens = m_mixer->isFolded() && by > 0;
        const bool folds = !m_mixer->isFolded() && by < 0 && m_mixer->extra() == 0;
        if (opens || folds) {
            setFolded(folds);
            storeFolded();
        } else if (!m_mixer->isFolded()) {
            m_mixer->setExtra(std::clamp(m_mixer->extra() + by, 0, kMostExtra));
            m_settings->setSlidersExtra(m_mixer->extra());
        }
    });
    return home;
}

MainWindow::Tool MainWindow::buildTool(const QString& title, QWidget* content)
{
    Tool tool;
    tool.page = new QWidget;
    auto* column = new QVBoxLayout(tool.page);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    auto* bar = new ToolBar(tool.page);
    tool.back = new FoldingButton(u"arrow-left"_s, tr("Back"), tr("Back to the color"), kBackKey, Kind::Flat, bar);
    connect(tool.back, &FoldingButton::clicked, this, &MainWindow::back);
    bar->addWidget(tool.back);
    bar->addWidget(label(title, Role::Heading, Tone::Text, bar));
    bar->addStretch();
    tool.menu = iconButton(u"menu"_s, tr("Main menu"), {}, Kind::Flat, Size::Default, bar);
    tool.menu->setToolTip(tipWithKey(tr("Main menu"), Qt::Key_F10));
    connect(tool.menu, &QToolButton::clicked, this, &MainWindow::openMainMenu);
    bar->addWidget(tool.menu);
    column->addWidget(bar);
    column->addWidget(content, 1);
    return tool;
}

QAction* MainWindow::shortcut(const QKeySequence& key, std::function<void()> run)
{
    auto* action = new QAction(this);
    action->setShortcut(key);
    action->setShortcutContext(Qt::WindowShortcut);
    connect(action, &QAction::triggered, this, [this, run = std::move(run)] {
        if (!hasSheet()) {
            run();
        }
    });
    addAction(action);
    return action;
}

void MainWindow::buildActions()
{
    shortcut(kPickKey, [this] {
        if (page() == Page::Home) {
            pickColor();
        } else if (page() == Page::Gradient) {
            m_gradient->pickStop();
        }
    });
    shortcut(kRandomKey, [this] {
        if (page() == Page::Home) {
            randomColor();
        } else if (page() == Page::Gradient) {
            m_gradient->makeRandom();
        }
    });
    shortcut(QKeySequence(QKeySequence::Copy), [this] {
        if (page() == Page::Home) {
            copy();
        } else if (page() == Page::Gradient) {
            m_gradient->copyCss();
        }
    });
    shortcut(kGradientKey, [this] { open(Page::Gradient); });
    shortcut(kContrastKey, [this] { open(Page::Contrast); });
    shortcut(kBackKey, [this] { back(); });
    shortcut(Qt::Key_Escape, [this] { back(); });
    shortcut(kSettingsKey, [this] { showSettings(this); });
    shortcut(Qt::Key_F10, [this] { openMainMenu(); });
    shortcut(kShortcutsKey, [this] { showShortcuts(this, page() == Page::Gradient ? u"gradient"_s : QString()); });
    shortcut(QKeySequence::Find, [this] {
        if (page() == Page::Home) {
            m_palette->find();
        }
    });
    shortcut(Qt::CTRL | Qt::Key_M, [this] {
        if (page() == Page::Home) {
            setFolded(!m_mixer->isFolded());
            storeFolded();
        }
    });
    shortcut(Qt::Key_F11, [this] {
        if (page() == Page::Gradient) {
            enterFullScreen();
        } else if (page() == Page::FullScreen) {
            back();
        }
    });
    // Quit works with a sheet open too: every change is saved as it is made.
    auto* quit = new QAction(this);
    quit->setShortcut(kQuitKey);
    connect(quit, &QAction::triggered, this, &QWidget::close);
    addAction(quit);
}

bool MainWindow::hasSheet() const
{
    const QList<Sheet*> sheets = findChildren<Sheet*>();
    return std::ranges::any_of(sheets, [](const Sheet* sheet) { return sheet->isOpen(); });
}

QMenu* MainWindow::mainMenu()
{
    auto* menu = new QMenu(this);
    menu->setObjectName(u"mainMenu"_s);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    // A sheet opened while the menu still closes would give its focus back to the menu.
    const auto item = [this, menu](const QString& icon, const QString& text, const QKeySequence& key, auto run) {
        connect(addMenuItem(menu, icon, text, key), &QAction::triggered, this, [this, run] { QTimer::singleShot(0, this, run); });
    };
    item(u"settings"_s, tr("Settings"), kSettingsKey, [this] { showSettings(this); });
    item(u"keyboard"_s, tr("Keyboard shortcuts"), kShortcutsKey, [this] { showShortcuts(this); });
    menu->addSeparator();
    item(u"sparkles"_s, tr("What's new"), {}, [this] { showWhatsNew(this); });
    item(u"bug"_s, tr("Report a problem"), {}, [this] { showReport(this); });
    item(u"heart"_s, tr("Donate"), {}, [] { openDonatePage(); });
    item(u"info"_s, tr("About ColorSmith"), {}, [this] { showAbout(this); });
    item(u"layout-grid"_s, tr("More apps from Ktechpit"), {}, [this] { showMoreApps(this); });
    menu->addSeparator();
    item(u"x"_s, tr("Quit"), kQuitKey, [this] { close(); });
    return menu;
}

void MainWindow::openMainMenu()
{
    if (page() == Page::FullScreen) {
        return;
    }
    popUnder(mainMenu(), page() == Page::Home       ? m_homeMenu
                         : page() == Page::Gradient ? m_gradientTool.menu
                                                    : m_contrastTool.menu);
}

// ---- pages ----

MainWindow::Page MainWindow::page() const
{
    return static_cast<Page>(m_pages->currentIndex());
}

void MainWindow::open(Page page)
{
    if (page == this->page()) {
        return;
    }
    if (this->page() == Page::FullScreen) {
        leaveFullScreen();
    }
    if (page == Page::Contrast) {
        // With the same color as before, both are as they were left.
        const bool first = !m_contrastFrom.isValid();
        if (m_contrastFrom != m_mixer->color()) {
            m_contrastFrom = m_mixer->color();
            m_contrast->setTextColor(m_contrastFrom);
        }
        if (const QColor background = m_settings->contrastBackground(); first && background.isValid()) {
            m_contrast->setBackgroundColor(background);
        }
    }
    m_pages->setCurrentIndex(static_cast<int>(page));
    setWindowTitle(page == Page::Gradient   ? titleWithApp(tr("Gradient maker"))
                   : page == Page::Contrast ? titleWithApp(tr("Contrast checker"))
                                            : u"ColorSmith"_s);
    if (page == Page::Home) {
        m_mixer->setFocus(Qt::OtherFocusReason);
    } else if (page != Page::FullScreen) {
        const Tool& tool = page == Page::Gradient ? m_gradientTool : m_contrastTool;
        QWidget* back = tool.back->full()->isVisible() ? static_cast<QWidget*>(tool.back->full()) : tool.back->bare();
        back->setFocus(focusReasonNow());
    }
}

void MainWindow::back()
{
    if (page() == Page::FullScreen) {
        leaveFullScreen();
    } else if (page() != Page::Home) {
        open(Page::Home);
    }
}

void MainWindow::enterFullScreen()
{
    m_full->setGradient(m_gradient->gradient());
    m_before = windowState();
    m_pages->setCurrentIndex(static_cast<int>(Page::FullScreen));
    setWindowState(m_before | Qt::WindowFullScreen);
}

void MainWindow::leaveFullScreen()
{
    m_pages->setCurrentIndex(static_cast<int>(Page::Gradient));
    setWindowState(m_before & ~Qt::WindowFullScreen);
}

void MainWindow::changeEvent(QEvent* event)
{
    QMainWindow::changeEvent(event);
    // The desktop can end full screen by itself.
    if (event->type() == QEvent::WindowStateChange && page() == Page::FullScreen && isVisible() && !isFullScreen() &&
        (static_cast<QWindowStateChangeEvent*>(event)->oldState() & Qt::WindowFullScreen) != 0) {
        m_pages->setCurrentIndex(static_cast<int>(Page::Gradient));
    }
}

void MainWindow::setFolded(bool folded)
{
    m_mixer->setFolded(folded);
}

void MainWindow::storeFolded()
{
    m_settings->setFolded(m_palette->isList(), m_mixer->isFolded());
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);
    arrange();
}

void MainWindow::arrange()
{
    const int room = qRound(width() / textScale());
    const bool small = room < kSmallUnder;
    const bool folded = room < kToolsFoldUnder;
    m_brand->setVisible(!folded);
    m_mark->setVisible(folded);
    // As wide as the name at the other end, so what is between them stands in the middle.
    m_menuSide->setMinimumWidth(folded ? scaled(28) : m_brand->sizeHint().width());
    for (FoldingButton* tool : std::as_const(m_tools)) {
        tool->setFolded(folded);
    }
    m_gradientTool.back->setFolded(small);
    m_contrastTool.back->setFolded(small);
    m_mixer->setSmall(small);
    m_palette->setRoom(room);
    m_palette->setMinimumHeight(scaled(kPaletteHeight));
    m_gradient->setSmall(small);
    m_contrast->setSmall(small);
    const int edge = small ? gap::groups() : pad::panel();
    m_homeColumn->setContentsMargins(edge, edge, edge, edge);
}

// ---- the color ----

void MainWindow::pickColor()
{
    pick(m_pick, [this](const QColor& color) { m_mixer->setColor(color); });
}

void MainWindow::pick(QAbstractButton* button, std::function<void(const QColor&)> use)
{
    if (m_pickButton != nullptr) {
        return;
    }
    m_pickButton = button;
    m_pickUse = std::move(use);
    setBusy(button, tr("Picking..."));
    if (m_picksItself) {
        m_stillPicker->pickColor(m_mixer->format());
        return;
    }
    m_pickLimit->start();
    m_picker->pickColor();
}

void MainWindow::endPick()
{
    m_pickLimit->stop();
    if (m_pickButton != nullptr) {
        setBusy(m_pickButton, {});
    }
    m_pickButton = nullptr;
    m_pickUse = {};
}

void MainWindow::randomColor()
{
    m_mixer->setColor(core::randomColor());
    m_store->addRecent(m_mixer->color());
}

void MainWindow::copy()
{
    if (m_mixer->hasWrongCode()) {
        return;
    }
    QApplication::clipboard()->setText(m_mixer->code());
    showToast(this, tr("%1 copied").arg(m_mixer->code()));
}

void MainWindow::showNewsOnce()
{
    const QString seen = m_settings->whatsNewSeen();
    const bool updated = m_settings->hasOlderData() && seen != appVersion();
    m_settings->setWhatsNewSeen(appVersion());
    if (updated) {
        showWhatsNew(this);
    }
}

void MainWindow::saveState()
{
    m_settings->setLastColor(m_mixer->color());
    m_settings->setFormat(m_mixer->format());
    if (page() != Page::FullScreen) {
        m_settings->setWindowGeometry(saveGeometry());
    }
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (page() == Page::FullScreen) {
        leaveFullScreen();
    }
    saveState();
    QMainWindow::closeEvent(event);
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event)
{
    // Copy in a field with nothing selected would do nothing: there it copies the color.
    if (event->type() == QEvent::ShortcutOverride && static_cast<QKeyEvent*>(event)->matches(QKeySequence::Copy)) {
        const auto* edit = qobject_cast<const QLineEdit*>(watched);
        if (edit != nullptr && edit->window() == this && !edit->hasSelectedText() && !hasSheet()) {
            event->ignore();
            return true;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

} // namespace colorsmith::ui
