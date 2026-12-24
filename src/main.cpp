#include "../include/MainWindow.h"
#include "../include/version.h"
#ifdef COLORSMITH_DEBUG_HOOKS
#include "../include/DebugHooks.h"
#endif
#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QApplication::setApplicationName(COLORSMITH_APP_NAME);
    QApplication::setOrganizationName(COLORSMITH_ORGANIZATION_NAME);
    QApplication::setOrganizationDomain(COLORSMITH_ORGANIZATION_DOMAIN);
    QApplication::setApplicationVersion(COLORSMITH_VERSION_STRING);

#ifdef COLORSMITH_DEBUG_HOOKS
    DebugHooks::prepare();
#endif

    MainWindow window;
    window.show();
#ifdef COLORSMITH_DEBUG_HOOKS
    DebugHooks::run(&window);
#endif

    return app.exec();
}
