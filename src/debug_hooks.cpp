#include "debug_hooks.h"

#include "ui/app_sheets.h"
#include "ui/color_parts.h"
#include "ui/contrast_page.h"
#include "ui/gradient_page.h"
#include "ui/main_window.h"
#include "ui/mixer.h"
#include "ui/palette_card.h"
#include "ui/palette_view.h"
#include "ui/sheets.h"
#include "ui/still_picker.h"

#include "AppCatalog.h"

#include <QApplication>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QTimer>
#include <QToolButton>

#include <map>

using namespace Qt::StringLiterals;

namespace colorsmith::DebugHooks {

namespace {

using ui::MainWindow;

core::Gradient sunset()
{
    return {{{QColor(0x5B, 0x2B, 0xE0), 5}, {QColor(0xE0, 0x40, 0x7B), 50}, {QColor(0xFF, 0x9E, 0x2C), 95}}, false, 45};
}

core::Gradient sun()
{
    return {{{QColor(0xFF, 0xF3, 0xB0), 0}, {QColor(0xFF, 0x9E, 0x2C), 35}, {QColor(0xE0, 0x40, 0x7B), 70}, {QColor(0x3B, 0x1C, 0x71), 100}}, true, 45};
}

void openGradient(MainWindow* w, const core::Gradient& gradient)
{
    w->open(MainWindow::Page::Gradient);
    w->gradientPage()->setGradient(gradient);
}

void type(QLineEdit* edit, const QString& text)
{
    edit->setText(text);
    Q_EMIT edit->textEdited(text);
    Q_EMIT edit->editingFinished();
}

const std::map<QString, std::function<void(MainWindow*)>>& places()
{
    static const std::map<QString, std::function<void(MainWindow*)>> all{
        {u"main"_s, [](MainWindow*) {}},
        {u"grid"_s, [](MainWindow* w) { w->palette()->setList(false); }},
        {u"folded"_s, [](MainWindow* w) { w->setFolded(true); }},
        {u"folded-grid"_s,
         [](MainWindow* w) {
             w->palette()->setList(false);
             w->setFolded(true);
         }},
        {u"chosen"_s, [](MainWindow* w) { Q_EMIT w->palette()->view()->chosenByUser(4); }},
        {u"search"_s,
         [](MainWindow* w) {
             w->palette()->find();
             w->palette()->searchEdit()->setText(u"sea"_s);
         }},
        {u"none-found"_s,
         [](MainWindow* w) {
             w->palette()->find();
             w->palette()->searchEdit()->setText(u"olive green"_s);
         }},
        {u"rename"_s, [](MainWindow* w) { w->palette()->view()->rename(4); }},
        {u"brightness"_s,
         [](MainWindow* w) { QMetaObject::invokeMethod(w->findChild<ui::BrightnessStrip*>(), "moved", Q_ARG(int, 143)); }},
        {u"glass"_s, [](MainWindow* w) { w->mixer()->setColor(QColor(224, 64, 123, 140)); }},
        {u"wrong-code"_s, [](MainWindow* w) { type(w->mixer()->codeEdit(), u"#e0407"_s); }},
        {u"menu"_s, [](MainWindow* w) { w->openMainMenu(); }},
        {u"palette-menu"_s, [](MainWindow* w) { w->palette()->moreButton()->click(); }},
        {u"color-menu"_s, [](MainWindow* w) { Q_EMIT w->palette()->view()->menuAsked(4, w->palette()->view()->boxOf(4)); }},
        {u"gradient"_s, [](MainWindow* w) { openGradient(w, sunset()); }},
        {u"radial"_s, [](MainWindow* w) { openGradient(w, sun()); }},
        {u"two-stops"_s, [](MainWindow* w) { w->open(MainWindow::Page::Gradient); }},
        {u"gradient-wrong"_s,
         [](MainWindow* w) {
             openGradient(w, sunset());
             type(w->gradientPage()->findChild<ui::ColorField*>()->edit(), u"#e0407"_s);
         }},
        {u"still"_s,
         [](MainWindow* w) {
             w->setPicksItself(true);
             w->pickColor();
             const QStringList at = qEnvironmentVariable("COLORSMITH_DEBUG_AIM", u"60x200"_s).split(u'x');
             const auto screens = w->stillPicker()->screens();
             if (!screens.isEmpty() && at.size() == 2) {
                 QTimer::singleShot(400, screens.constFirst(), [still = screens.constFirst(), at] { still->aimAt({at.at(0).toInt(), at.at(1).toInt()}); });
             }
         }},
        {u"picker"_s,
         [](MainWindow* w) {
             openGradient(w, sunset());
             w->gradientPage()->findChild<ui::ColorField*>()->openPalettes();
         }},
        {u"export"_s,
         [](MainWindow* w) {
             openGradient(w, sunset());
             w->gradientPage()->saveImage();
         }},
        {u"full-screen"_s,
         [](MainWindow* w) {
             openGradient(w, sunset());
             Q_EMIT w->gradientPage()->fullScreenAsked();
         }},
        {u"contrast"_s,
         [](MainWindow* w) {
             w->open(MainWindow::Page::Contrast);
             w->contrastPage()->setTextColor(QColor(0xFF, 0xD1, 0x66));
             w->contrastPage()->setBackgroundColor(QColor(0x1F, 0x2A, 0x52));
         }},
        {u"contrast-fails"_s,
         [](MainWindow* w) {
             w->open(MainWindow::Page::Contrast);
             w->contrastPage()->setTextColor(QColor(0x6C, 0x8F, 0xA3));
             w->contrastPage()->setBackgroundColor(QColor(0xF4, 0xED, 0xE4));
         }},
        {u"name"_s,
         [](MainWindow* w) {
             ui::askName(w, {.title = u"New palette"_s, .example = u"Shop window"_s, .action = u"Create palette"_s, .missing = u"Type a name."_s},
                         [](const QString&) {});
         }},
        {u"image"_s, [](MainWindow* w) { w->palette()->openImage(qEnvironmentVariable("COLORSMITH_DEBUG_FILE")); }},
        {u"file"_s, [](MainWindow* w) { w->palette()->openPaletteFile(qEnvironmentVariable("COLORSMITH_DEBUG_FILE")); }},
        {u"settings"_s, [](MainWindow* w) { ui::showSettings(w); }},
        {u"about"_s, [](MainWindow* w) { ui::showAbout(w); }},
        {u"credits"_s, [](MainWindow* w) { ui::showCredits(w); }},
        {u"news"_s, [](MainWindow* w) { ui::showWhatsNew(w); }},
        {u"report"_s, [](MainWindow* w) { ui::showReport(w); }},
        {u"shortcuts"_s, [](MainWindow* w) { ui::showShortcuts(w); }},
        {u"more-apps"_s, [](MainWindow* w) { ui::showMoreApps(w); }},
    };
    return all;
}

/// The window with the menus and popups that are open over it.
QPixmap picture(QWidget* window)
{
    if (const auto screens = static_cast<ui::MainWindow*>(window)->stillPicker()->screens(); !screens.isEmpty()) {
        return screens.constFirst()->grab();
    }
    QPixmap grab = window->grab();
    QPainter p(&grab);
    const QWidgetList tops = QApplication::topLevelWidgets();
    for (QWidget* top : tops) {
        if (top != window && top->isVisible() && (top->windowFlags() & Qt::Popup) == Qt::Popup) {
            p.drawPixmap(window->mapFromGlobal(top->pos()), top->grab());
        }
    }
    return grab;
}

} // namespace

bool isActive()
{
    return qEnvironmentVariableIsSet("COLORSMITH_DEBUG_OPEN") || qEnvironmentVariableIsSet("COLORSMITH_DEBUG_GRAB");
}

void run(ui::MainWindow* window)
{
    ktechpit::AppCatalog::instance()->setEnabled(false);
    tk::ui::setAnimationsOff(true);
    tk::ui::setTheme(qEnvironmentVariableIsSet("COLORSMITH_DEBUG_DARK") ? tk::ui::Theme::Dark : tk::ui::Theme::Light);
    if (const double text = qEnvironmentVariable("COLORSMITH_DEBUG_TEXT").toDouble(); text > 0) {
        tk::ui::setTextSize(text);
    }
    if (const QStringList size = qEnvironmentVariable("COLORSMITH_DEBUG_SIZE").split(u'x'); size.size() == 2) {
        window->resize(size.at(0).toInt(), size.at(1).toInt());
    }
    window->show();
    QTimer::singleShot(100, window, [window] {
        const auto place = places().find(qEnvironmentVariable("COLORSMITH_DEBUG_OPEN", u"main"_s));
        if (place != places().end()) {
            place->second(window);
        } else {
            qWarning("COLORSMITH_DEBUG_OPEN: no such place");
        }
    });
    if (const QString grab = qEnvironmentVariable("COLORSMITH_DEBUG_GRAB"); !grab.isEmpty()) {
        QTimer::singleShot(900, window, [window, grab] { QCoreApplication::exit(picture(window).save(grab) ? 0 : 1); });
    }
}

} // namespace colorsmith::DebugHooks
