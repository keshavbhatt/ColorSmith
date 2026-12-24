#include "core/color_codes.h"
#include "core/palette_store.h"
#include "core/settings.h"
#include "platform/screen_picker.h"
#include "ui/app_sheets.h"
#include "ui/contrast_page.h"
#include "ui/gradient_page.h"
#include "ui/inputs.h"
#include "ui/main_window.h"
#include "ui/mixer.h"
#include "ui/palette_card.h"
#include "ui/palette_view.h"
#include "ui/sheets.h"
#include "ui/still_picker.h"

#include "AppCatalog.h"

#include <tk/ui/testing.h>
#include <tk/ui/ui.h>

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDesktopServices>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

#include <algorithm>
#include <memory>

using namespace Qt::StringLiterals;
using namespace colorsmith;
using namespace colorsmith::ui;

namespace {

const QColor kPink(0xE0, 0x40, 0x7B);
const QColor kNight(0x1F, 0x2A, 0x52);

/// A window over a data folder and settings of its own. Two of them on one folder are a restart.
struct Rig
{
    explicit Rig(const QString& folder, const QSize& size = {1024, 820})
        : store(folder)
        , settings(folder + u"/settings.conf"_s)
        , window(&store, &settings)
    {
        window.resize(size);
        window.show();
        if (!QTest::qWaitForWindowExposed(&window)) {
            qWarning("the window did not show");
        }
        QApplication::setActiveWindow(&window);
        QTest::qWait(10);
    }

    [[nodiscard]] tk::ui::Sheet* sheet() const
    {
        const auto sheets = window.findChildren<tk::ui::Sheet*>();
        for (tk::ui::Sheet* one : sheets) {
            if (one->isOpen()) {
                return one;
            }
        }
        return nullptr;
    }
    template<typename T = QPushButton>
    [[nodiscard]] T* button(const QString& text) const
    {
        const auto buttons = window.findChildren<T*>();
        for (T* one : buttons) {
            if (one->isVisible() && one->text() == text) {
                return one;
            }
        }
        return nullptr;
    }
    void key(Qt::Key key, Qt::KeyboardModifiers held = Qt::NoModifier)
    {
        QWidget* focus = window.focusWidget();
        QTest::keyClick(focus != nullptr ? focus : &window, key, held);
    }
    /// The bar of the page around the sliders and the palette, 0 when all of it is in sight.
    [[nodiscard]] int pageScroll() const
    {
        const auto areas = window.findChildren<QScrollArea*>();
        for (const QScrollArea* area : areas) {
            if (area->isAncestorOf(window.mixer())) {
                return area->verticalScrollBar()->maximum();
            }
        }
        return -1;
    }

    core::PaletteStore store;
    core::Settings settings;
    MainWindow window;
};

QString faults(const QWidget* window)
{
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QTest::qWait(30);
    return tk::ui::testing::allFaults(window).join(u'\n');
}

QString clipboard()
{
    return QApplication::clipboard()->text();
}

} // namespace

class UrlCatcher : public QObject
{
    Q_OBJECT

public:
    QList<QUrl> urls;

public Q_SLOTS:
    void open(const QUrl& url) { urls.append(url); }
};

class WindowTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY2(QGuiApplication::platformName() == u"offscreen", "run it through tests/run.sh: it opens windows and uses the clipboard");
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(u"Ktechpit"_s);
        QCoreApplication::setApplicationName(u"ColorSmith"_s);
        tk::ui::Config look;
        look.appName = u"ColorSmith"_s;
        look.brand.brand = QColor(0x4B, 0x4F, 0xD9);
        tk::ui::init(*qApp, look);
        tk::ui::setAnimationsOff(true);
        ktechpit::CatalogConfig apps;
        apps.hostAppId = u"colorsmith"_s;
        ktechpit::AppCatalog::init(apps);
        ktechpit::AppCatalog::instance()->setEnabled(false);
    }

    void init()
    {
        m_data = std::make_unique<QTemporaryDir>();
        QVERIFY(m_data->isValid());
        tk::ui::setTheme(tk::ui::Theme::Light);
        tk::ui::setTextSize(1.0);
        QApplication::clipboard()->clear();
    }

    // ---- every screen, in every shape ----

    void nothingIsWrongOnAnyPage_data()
    {
        QTest::addColumn<QSize>("size");
        QTest::addColumn<double>("text");
        QTest::addColumn<bool>("dark");
        QTest::newRow("first window") << QSize(1024, 820) << 1.0 << false;
        QTest::newRow("low") << QSize(1024, 640) << 1.0 << true;
        QTest::newRow("tools folded") << QSize(790, 640) << 1.0 << false;
        QTest::newRow("small") << QSize(560, 700) << 1.0 << false;
        QTest::newRow("smallest") << QSize(460, 420) << 1.0 << false;
        QTest::newRow("large text") << QSize(1280, 800) << 1.5 << true;
        QTest::newRow("large text, small") << QSize(700, 640) << 1.5 << false;
        QTest::newRow("full HD at 110") << QSize(1920, 1040) << 1.1 << true;
    }

    void nothingIsWrongOnAnyPage()
    {
        QFETCH(const QSize, size);
        QFETCH(const double, text);
        QFETCH(const bool, dark);
        tk::ui::setTheme(dark ? tk::ui::Theme::Dark : tk::ui::Theme::Light);
        tk::ui::setTextSize(text);
        Rig rig(m_data->path(), size);
        fill(rig);
        for (const bool list : {true, false}) {
            rig.window.palette()->setList(list);
            for (const bool folded : {true, false}) {
                rig.window.setFolded(folded);
                QCOMPARE(faults(&rig.window), QString());
            }
        }
        rig.store.setCurrent(QLatin1StringView(core::PaletteStore::kStandardId));
        QCOMPARE(faults(&rig.window), QString());
        rig.window.open(MainWindow::Page::Gradient);
        QCOMPARE(faults(&rig.window), QString());
        rig.window.open(MainWindow::Page::Contrast);
        QCOMPARE(faults(&rig.window), QString());
    }

    void nothingIsWrongInAnySheet_data()
    {
        QTest::addColumn<QSize>("size");
        QTest::addColumn<double>("text");
        QTest::newRow("first window") << QSize(1024, 820) << 1.0;
        QTest::newRow("small") << QSize(560, 700) << 1.0;
        QTest::newRow("large text") << QSize(1024, 640) << 1.5;
    }

    void nothingIsWrongInAnySheet()
    {
        QFETCH(const QSize, size);
        QFETCH(const double, text);
        tk::ui::setTextSize(text);
        Rig rig(m_data->path(), size);
        fill(rig);
        QWidget* window = &rig.window;
        const QList<std::function<void()>> all{
            [&] { showSettings(window); }, [&] { showAbout(window); },    [&] { showCredits(window); }, [&] { showWhatsNew(window); },
            [&] { showReport(window); },   [&] { showShortcuts(window); }, [&] { showMoreApps(window); },
            [&] { rig.window.gradientPage()->saveImage(); },
            [&] { QMetaObject::invokeMethod(rig.window.palette()->findChild<tk::ui::StatusLine*>(), "actionTriggered"); },
        };
        for (const auto& open : all) {
            open();
            QVERIFY(rig.sheet() != nullptr);
            const QString name = rig.sheet()->objectName();
            const auto notes = rig.sheet()->findChildren<tk::ui::StatusLine*>();
            for (const tk::ui::StatusLine* note : notes) {
                if (note->isVisible()) {
                    QVERIFY2(note->height() < 2 * QFontMetrics(note->findChild<QLabel*>()->font()).height(), "a note beside the buttons fits on one line");
                }
            }
            QVERIFY2(faults(window).isEmpty(), qPrintable(name + u": "_s + faults(window)));
            rig.key(Qt::Key_Escape);
            QTRY_VERIFY(rig.sheet() == nullptr);
        }
    }

    void thePageScrollsOnlyWhenItMust()
    {
        Rig rig(m_data->path(), {1024, 640});
        fill(rig);
        QCOMPARE(rig.pageScroll(), 0);
        rig.window.resize(1024, 820);
        rig.store.setCurrent(QLatin1StringView(core::PaletteStore::kStandardId));
        QTest::qWait(30);
        QCOMPARE(rig.pageScroll(), 0);
        QTest::mouseClick(rig.window.mixer()->codeEdit(), Qt::LeftButton);
        rig.window.mixer()->codeEdit()->setText({});
        QTest::keyClicks(rig.window.mixer()->codeEdit(), u"#e0407"_s);
        QTest::keyClick(rig.window.mixer()->codeEdit(), Qt::Key_Return);
        QTRY_VERIFY(rig.window.mixer()->hasWrongCode());
        QTest::qWait(30);
        QCOMPARE(rig.pageScroll(), 0);
    }

    // ---- journeys ----

    void copyingCopiesWhatThePageIsAbout()
    {
        Rig rig(m_data->path());
        rig.window.mixer()->setColor(kPink);
        rig.key(Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(clipboard(), u"#e0407b"_s);

        // In the code field: with nothing selected the code, else what is selected.
        QApplication::clipboard()->clear();
        QLineEdit* code = rig.window.mixer()->codeEdit();
        code->setFocus();
        code->deselect();
        QTest::keyClick(code, Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(clipboard(), u"#e0407b"_s);
        code->setSelection(1, 2);
        QTest::keyClick(code, Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(clipboard(), u"e0"_s);

        rig.key(Qt::Key_G, Qt::ControlModifier);
        QCOMPARE(rig.window.page(), MainWindow::Page::Gradient);
        rig.key(Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(clipboard(), rig.window.gradientPage()->gradient().css());

        QApplication::clipboard()->clear();
        rig.key(Qt::Key_C, Qt::ControlModifier | Qt::ShiftModifier);
        QCOMPARE(rig.window.page(), MainWindow::Page::Contrast);
        rig.key(Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(clipboard(), QString());
    }

    void escapeClosesOnlyWhatIsOnTop()
    {
        Rig rig(m_data->path());
        rig.window.open(MainWindow::Page::Gradient);
        rig.key(Qt::Key_K, Qt::ControlModifier);
        QTRY_VERIFY(rig.sheet() != nullptr);
        // With a sheet open the shortcuts of the page rest.
        const core::Gradient before = rig.window.gradientPage()->gradient();
        rig.key(Qt::Key_R, Qt::ControlModifier);
        QCOMPARE(rig.window.gradientPage()->gradient().css(), before.css());
        rig.key(Qt::Key_Escape);
        QTRY_VERIFY(rig.sheet() == nullptr);
        QCOMPARE(rig.window.page(), MainWindow::Page::Gradient);
        rig.key(Qt::Key_Escape);
        QCOMPARE(rig.window.page(), MainWindow::Page::Home);
    }

    void aThirdStopMovesNothing()
    {
        Rig rig(m_data->path());
        rig.window.open(MainWindow::Page::Gradient);
        GradientPage* page = rig.window.gradientPage();
        page->setGradient(core::Gradient({{Qt::red, 0}, {Qt::blue, 100}}, false, 90));
        QTest::qWait(20);
        auto* kind = page->findChild<tk::ui::SegmentBox*>();
        QVERIFY(kind != nullptr);
        const QPoint before = kind->mapTo(page, QPoint());
        page->setGradient(core::Gradient({{Qt::red, 0}, {Qt::green, 50}, {Qt::blue, 100}}, false, 90));
        QTest::qWait(20);
        QCOMPARE(kind->mapTo(page, QPoint()), before);
    }

    void fullScreenGoesBackToTheGradient()
    {
        Rig rig(m_data->path());
        rig.window.open(MainWindow::Page::Gradient);
        rig.key(Qt::Key_F11);
        QCOMPARE(rig.window.page(), MainWindow::Page::FullScreen);
        QVERIFY(rig.window.isFullScreen());
        QVERIFY(rig.button(u"Exit full screen"_s) != nullptr);
        QCOMPARE(faults(&rig.window), QString());
        rig.key(Qt::Key_Escape);
        QCOMPARE(rig.window.page(), MainWindow::Page::Gradient);
        QVERIFY(!rig.window.isFullScreen());
    }

    void contrastStartsFromTheColorAndKeepsWhatWasLeft()
    {
        Rig rig(m_data->path());
        rig.window.mixer()->setColor(kPink);
        rig.window.open(MainWindow::Page::Contrast);
        QCOMPARE(rig.window.contrastPage()->textColor(), kPink);
        rig.window.contrastPage()->setBackgroundColor(kNight);
        rig.window.contrastPage()->swap();
        rig.window.back();
        rig.window.open(MainWindow::Page::Contrast);
        QCOMPARE(rig.window.contrastPage()->textColor(), kNight);
        QCOMPARE(rig.window.contrastPage()->backgroundColor(), kPink);
        rig.window.back();
        rig.window.mixer()->setColor(Qt::white);
        rig.window.open(MainWindow::Page::Contrast);
        QCOMPARE(rig.window.contrastPage()->textColor(), QColor(Qt::white));
        QCOMPARE(rig.window.contrastPage()->backgroundColor(), kPink);
    }

    void addingAndRemovingInAPalette()
    {
        Rig rig(m_data->path());
        fill(rig);
        const auto count = [&] { return static_cast<int>(rig.store.current().colors.size()); };
        const int before = count();
        rig.window.mixer()->setColor(QColor(1, 2, 3));
        QTest::mouseClick(rig.button(u"Add color"_s), Qt::LeftButton);
        QCOMPARE(count(), before + 1);
        QCOMPARE(rig.window.palette()->view()->chosen(), before);
        QTest::mouseClick(rig.button(u"Add color"_s), Qt::LeftButton);
        QCOMPARE(count(), before + 1);

        rig.window.palette()->view()->setFocus();
        QTest::keyClick(rig.window.palette()->view(), Qt::Key_Delete);
        QCOMPARE(count(), before);
        QCOMPARE(rig.window.palette()->view()->chosen(), -1);
        QTRY_VERIFY(rig.button(u"Undo"_s) != nullptr);
        QTest::mouseClick(rig.button(u"Undo"_s), Qt::LeftButton);
        QCOMPARE(count(), before + 1);
    }

    void theChosenMarkIsTheCurrentColor()
    {
        Rig rig(m_data->path());
        fill(rig);
        rig.window.mixer()->setColor(kPink);
        rig.store.setCurrent(QLatin1StringView(core::PaletteStore::kRecentId));
        rig.window.randomColor();
        PaletteView* view = rig.window.palette()->view();
        QCOMPARE(view->chosen(), 0);
        QCOMPARE(rig.store.current().colors.constFirst().color, rig.window.mixer()->color());
        rig.window.mixer()->setColor(kNight);
        QCOMPARE(view->chosen(), -1);
        rig.store.setCurrent(m_own);
        QCOMPARE(view->chosen(), 0);
    }

    void aDesktopThatCannotPickIsToldAndTheButtonComesBack()
    {
        Rig rig(m_data->path());
        rig.window.setPicksItself(false);
        const QColor before = rig.window.mixer()->color();
        auto* pick = rig.window.findChild<QPushButton*>(u"pick"_s);
        QVERIFY(pick != nullptr);
        QTest::mouseClick(pick, Qt::LeftButton);
        QTRY_VERIFY(!rig.window.findChildren<tk::ui::Toast*>().isEmpty());
        QTRY_COMPARE(pick->text(), u"Pick color"_s);
        QVERIFY(pick->isEnabled());
        QCOMPARE(rig.window.mixer()->color(), before);
    }

    void theTracksShowWhatEachPlaceGives()
    {
        Rig rig(m_data->path());
        rig.window.mixer()->setColor(QColor(224, 64, 123, 140));
        const auto rows = rig.window.mixer()->findChildren<ChannelRow*>();
        QCOMPARE(rows.size(), 4);
        QCOMPARE(rows.at(1)->slider()->paintStops().constFirst().second, QColor(224, 0, 123));
        QCOMPARE(rows.at(1)->slider()->paintStops().constLast().second, QColor(224, 255, 123));
        QCOMPARE(rows.at(3)->slider()->paintStops().constFirst().second, QColor(224, 64, 123, 0));
        QCOMPARE(rows.at(3)->slider()->paintStops().constLast().second, QColor(224, 64, 123));
    }

    void pickingFromAStillScreen()
    {
        Rig rig(m_data->path());
        rig.window.setPicksItself(true);
        const auto start = [&rig]() -> StillScreen* {
            rig.window.pickColor();
            const auto screens = rig.window.stillPicker()->screens();
            return screens.isEmpty() ? nullptr : screens.constFirst();
        };
        const QColor before = rig.window.mixer()->color();
        auto* pick = rig.window.findChild<QPushButton*>(u"pick"_s);
        QPointer<StillScreen> still = start();
        QVERIFY(still != nullptr);
        QCOMPARE(pick->text(), u"Picking..."_s);
        QTest::keyClick(still, Qt::Key_Escape);
        QVERIFY(rig.window.stillPicker()->screens().isEmpty());
        QCOMPARE(pick->text(), u"Pick color"_s);
        QCOMPARE(rig.window.mixer()->color(), before);
        QTRY_VERIFY(still == nullptr);

        still = start();
        QVERIFY(still != nullptr);
        QTest::mouseClick(still, Qt::RightButton, {}, QPoint(50, 300));
        QVERIFY(rig.window.stillPicker()->screens().isEmpty());

        still = start();
        QVERIFY(still != nullptr);
        QTest::mouseClick(still->cancelButton(), Qt::LeftButton);
        QVERIFY(rig.window.stillPicker()->screens().isEmpty());
        QCOMPARE(rig.window.mixer()->color(), before);

        still = start();
        QVERIFY(still != nullptr);
        still->aimAt({40, 300});
        const QColor expected = still->color();
        QTest::keyClick(still, Qt::Key_Return);
        QVERIFY(rig.window.stillPicker()->screens().isEmpty());
        QCOMPARE(rig.window.mixer()->color(), expected);
        QCOMPARE(pick->text(), u"Pick color"_s);
    }

    void theStillScreenOnAScaledDisplay()
    {
        QImage picture(1200, 900, QImage::Format_RGB32);
        for (int y = 0; y < picture.height(); ++y) {
            for (int x = 0; x < picture.width(); ++x) {
                picture.setPixelColor(x, y, QColor(x % 256, y % 256, 7));
            }
        }
        StillScreen still(picture, QRect(0, 0, 800, 560), u"cmyk"_s, nullptr);
        still.resize(800, 600);
        still.show();
        QVERIFY(QTest::qWaitForWindowExposed(&still));
        QSignalSpy picked(&still, &StillScreen::picked);

        QTest::mouseClick(&still, Qt::LeftButton, {}, QPoint(100, 300));
        QCOMPARE(picked.size(), 1);
        QCOMPARE(picked.at(0).at(0).value<QColor>(), QColor(150, 450 % 256, 7));
        still.aimAt({150, 450});
        QTest::keyClick(&still, Qt::Key_Right);
        QCOMPARE(still.aim(), QPoint(151, 450));
        QTest::keyClick(&still, Qt::Key_Down, Qt::ShiftModifier);
        QCOMPARE(still.aim(), QPoint(151, 460));

        const QList<QPoint> corners{{0, 0}, {1199, 0}, {0, 899}, {1199, 899}, {600, 450}};
        for (const QPoint& corner : corners) {
            still.aimAt(corner);
            QVERIFY(still.rect().contains(still.loupeBox()));
            const QString found = faults(&still);
            QVERIFY2(found.isEmpty(), qPrintable(found));
        }
        still.aimAt({600, 450});
        const QPoint loupe = still.loupeBox().topLeft();
        const QImage shown = still.grab().toImage();
        bool seen = false;
        for (int y = 0; y < 150 && !seen; ++y) {
            seen = shown.pixelColor(loupe + QPoint(still.loupeBox().width() / 2, y)) == still.color();
        }
        QVERIFY2(seen, "the magnifier hides the pixel it picks");
        still.aimAt({-5, 5000});
        QCOMPARE(still.aim(), QPoint(0, 899));

        still.aimAt({600, 450});
        const bool wasHigh = still.bar()->y() < 300;
        const QRect bar = still.bar()->geometry();
        still.aimAt(bar.center() * 3 / 2);
        QCOMPARE(still.bar()->geometry(), bar);
        still.aimAt({5, bar.center().y() * 3 / 2});
        QVERIFY((still.bar()->y() < 300) != wasHigh);
        QVERIFY(still.bar()->geometry().bottom() < 560);
    }

    void pickedColorsGoWhereTheyWereAskedFor()
    {
        Rig rig(m_data->path());
        fill(rig);
        const QColor before = rig.window.mixer()->color();
        rig.window.open(MainWindow::Page::Contrast);
        Q_EMIT rig.window.picker()->colorPicked(Qt::red);
        QCOMPARE(rig.window.mixer()->color(), before);
        rig.window.back();
        QCOMPARE(rig.window.mixer()->color(), before);
    }

    void theWindowComesBackAsItWas()
    {
        {
            Rig rig(m_data->path());
            fill(rig);
            QVERIFY(rig.window.palette()->isList());
            QVERIFY(!rig.window.mixer()->isFolded());
            rig.window.mixer()->setColor(kPink);
            rig.key(Qt::Key_M, Qt::ControlModifier);
            QVERIFY(rig.window.mixer()->isFolded());
            auto* views = rig.window.palette()->findChild<tk::ui::SegmentBox*>();
            QVERIFY(views != nullptr);
            QTest::mouseClick(views->segment(0), Qt::LeftButton);
            QVERIFY(!rig.window.palette()->isList());
            QVERIFY2(!rig.window.mixer()->isFolded(), "each view keeps its own room");
            rig.window.close();
        }
        Rig rig(m_data->path());
        QCOMPARE(rig.window.mixer()->color(), kPink);
        QCOMPARE(rig.store.current().id, m_own);
        QVERIFY(!rig.window.palette()->isList());
        QVERIFY(!rig.window.mixer()->isFolded());
        auto* views = rig.window.palette()->findChild<tk::ui::SegmentBox*>();
        QTest::mouseClick(views->segment(1), Qt::LeftButton);
        QVERIFY(rig.window.mixer()->isFolded());
    }

    void theDividerGivesRoomAndFolds()
    {
        Rig rig(m_data->path());
        fill(rig);
        auto* divider = rig.window.findChild<Divider*>();
        QVERIFY(divider != nullptr);
        const int before = rig.window.mixer()->height();
        const QPoint at = divider->rect().center();
        QTest::mousePress(divider, Qt::LeftButton, {}, at);
        Q_EMIT divider->dragged(60);
        QTest::qWait(20);
        QCOMPARE(rig.window.mixer()->height(), before + 60);
        Q_EMIT divider->dragged(-100);
        QVERIFY(rig.window.mixer()->isFolded());
        QVERIFY2(divider->isVisible(), "it stays while it is held");
        Q_EMIT divider->dragged(20);
        QVERIFY(!rig.window.mixer()->isFolded());
        Q_EMIT divider->dragged(-100);
        Q_EMIT divider->ended();
        QVERIFY2(divider->isVisible(), "it is the way back");
        const auto drag = [divider](int by) {
            const QPoint from = divider->rect().center();
            const QPoint to = divider->mapToGlobal(from) + QPoint(0, by);
            QTest::mousePress(divider, Qt::LeftButton, {}, from);
            QTest::mouseMove(divider, divider->mapFromGlobal(to));
            QTest::mouseRelease(divider, Qt::LeftButton, {}, divider->mapFromGlobal(to));
        };
        drag(10);
        QVERIFY2(rig.window.mixer()->isFolded(), "a slip of the hand");
        drag(100);
        QVERIFY(!rig.window.mixer()->isFolded());
        QTRY_COMPARE(rig.window.mixer()->height(), before);
        divider->setFocus();
        QTest::keyClick(divider, Qt::Key_Up);
        QVERIFY(rig.window.mixer()->isFolded());
        QTest::keyClick(divider, Qt::Key_Down);
        QVERIFY(!rig.window.mixer()->isFolded());
        auto* fold = rig.window.mixer()->findChild<QToolButton*>(u"fold"_s);
        QVERIFY(fold != nullptr);
        QTest::mouseClick(fold, Qt::LeftButton);
        QVERIFY(rig.window.mixer()->isFolded());
        QVERIFY(divider->isVisible());
        QTest::mouseClick(fold, Qt::LeftButton);
        QVERIFY(!rig.window.mixer()->isFolded());
    }

    void donateOpensTheDonationPage()
    {
        Rig rig(m_data->path());
        const auto items = rig.window.mainMenu()->actions();
        const auto donate = std::find_if(items.begin(), items.end(), [](const QAction* item) { return item->text().startsWith(u"Donate"); });
        QVERIFY(donate != items.end());
        QVERIFY(!(*donate)->icon().isNull());
        UrlCatcher browser;
        QDesktopServices::setUrlHandler(u"https"_s, &browser, "open");
        (*donate)->trigger();
        const bool opened = QTest::qWaitFor([&browser] { return !browser.urls.isEmpty(); }, 1000);
        QDesktopServices::unsetUrlHandler(u"https"_s);
        QVERIFY(opened);
        QCOMPARE(browser.urls.size(), 1);
        QVERIFY(browser.urls.constFirst().toString().contains(u"paypal.com"));
    }

    void whatIsNewIsShownOnceAfterAnUpdate()
    {
        {
            Rig rig(m_data->path());
            rig.window.showNewsOnce();
            QVERIFY2(rig.sheet() == nullptr, "nothing is new on the first start");
            rig.window.close();
        }
        core::Settings(m_data->path() + u"/settings.conf"_s).setWhatsNewSeen(u"1.0"_s);
        {
            Rig rig(m_data->path());
            rig.window.showNewsOnce();
            QTRY_VERIFY(rig.sheet() != nullptr);
            QCOMPARE(rig.sheet()->objectName(), u"whatsNewSheet"_s);
        }
        Rig rig(m_data->path());
        rig.window.showNewsOnce();
        QVERIFY(rig.sheet() == nullptr);
    }

    void theChangelogReadsAsReleases()
    {
        QFile file(u":/CHANGELOG.md"_s);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto releases = changelogReleases(QString::fromUtf8(file.readAll()));
        QVERIFY(!releases.isEmpty());
        for (const tk::ui::Release& release : releases) {
            QVERIFY(!release.version.isEmpty());
            QVERIFY2(!release.groups.isEmpty() || !release.items.isEmpty() || !release.intro.isEmpty(), qPrintable(release.version));
        }
    }

private:
    void fill(Rig& rig)
    {
        m_own = rig.store.create(u"Sunset over the bay"_s, {});
        QList<core::PaletteColor> colors;
        for (const char* code : {"#1f2a52", "#3b1c71", "#6a2c91", "#e0407b", "#ff9e2c", "#fff3b0", "#2a9d8f"}) {
            colors.append({QColor(QLatin1StringView(code)), {}});
        }
        colors[0].name = u"A name that is a good deal longer than the column it stands in"_s;
        rig.store.setColors(m_own, colors);
        rig.store.setCurrent(m_own);
    }

    std::unique_ptr<QTemporaryDir> m_data;
    QString m_own;
};

QTEST_MAIN(WindowTest)
#include "tst_window.moc"
