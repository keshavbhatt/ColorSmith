#include "core/palette_store.h"
#include "core/settings.h"
#include "ui/main_window.h"

#ifdef COLORSMITH_DEBUG_HOOKS
#include "debug_hooks.h"
#endif

#include "AppCatalog.h"

#include <tk/ui/ui.h>

#include <QApplication>
#include <QCommandLineParser>
#include <QFileInfo>
#include <QStandardPaths>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

ktechpit::Package packageOfThisCopy()
{
    if (qEnvironmentVariableIsSet("SNAP")) {
        return ktechpit::Package::Snap;
    }
    if (qEnvironmentVariableIsSet("FLATPAK_ID")) {
        return ktechpit::Package::Flatpak;
    }
    if (qEnvironmentVariableIsSet("APPIMAGE")) {
        return ktechpit::Package::AppImage;
    }
#ifdef Q_OS_WIN
    return ktechpit::Package::Windows;
#else
    return ktechpit::Package::Native;
#endif
}

} // namespace

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(u"Ktechpit"_s);
    QApplication::setOrganizationDomain(u"ktechpit.com"_s);
    QApplication::setApplicationName(u"ColorSmith"_s);
    QApplication::setApplicationVersion(QStringLiteral(COLORSMITH_VERSION));
    QGuiApplication::setDesktopFileName(u"com.ktechpit.colorsmith"_s);

    QCommandLineParser arguments;
    arguments.setApplicationDescription(QCoreApplication::translate("main", "Color picker and palette maker"));
    arguments.addHelpOption();
    arguments.addVersionOption();
    arguments.process(app);

    colorsmith::core::Settings settings;
    tk::ui::Config look;
    look.brand.brand = QColor(0x4B, 0x4F, 0xD9);
    look.brand.brandOnDark = QColor(0x8E, 0x9B, 0xFF);
    look.appName = u"ColorSmith"_s;
    look.storeTheme = [&settings](tk::ui::Theme theme) { settings.setTheme(static_cast<int>(theme)); };
    look.storeTextSize = [&settings](qreal size) { settings.setTextSize(size); };
    tk::ui::init(app, look);
    tk::ui::setTheme(static_cast<tk::ui::Theme>(std::clamp(settings.theme(), 0, 2)));
    tk::ui::setTextSize(settings.textSize());

    ktechpit::CatalogConfig apps;
    apps.hostAppId = u"colorsmith"_s;
    apps.package = packageOfThisCopy();
    apps.source = u"colorsmith"_s;
    ktechpit::AppCatalog::init(apps);

    colorsmith::core::PaletteStore store(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    colorsmith::ui::MainWindow window(&store, &settings);
#ifdef COLORSMITH_DEBUG_HOOKS
    if (colorsmith::DebugHooks::isActive()) {
        colorsmith::DebugHooks::run(&window);
        return QApplication::exec();
    }
#endif
    window.show();
    if (!store.damagedCopy().isEmpty()) {
        tk::ui::showToast(&window, QCoreApplication::translate("main", "Your palettes file was damaged. A copy is kept as %1.").arg(QFileInfo(store.damagedCopy()).fileName()),
                          {}, {}, tk::ui::State::Error);
    }
    window.showNewsOnce();
    return QApplication::exec();
}
