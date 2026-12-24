#include "../include/ScreenPicker.h"
#include <QtDBus/QDBusConnection>
#include <QtDBus/QDBusMessage>
#include <QtDBus/QDBusPendingReply>
#include <QtDBus/QDBusArgument>
#include <QtDBus/QDBusMetaType>
#include <QDebug>

namespace {
const QString PORTAL_SERVICE = QStringLiteral("org.freedesktop.portal.Desktop");
const QString PORTAL_PATH = QStringLiteral("/org/freedesktop/portal/desktop");
const QString REQUEST_INTERFACE = QStringLiteral("org.freedesktop.portal.Request");
}

// Helper to register the custom DBus type for the struct (ddd)
struct ColorStruct {
    double r;
    double g;
    double b;
};
Q_DECLARE_METATYPE(ColorStruct)

QDBusArgument &operator<<(QDBusArgument &argument, const ColorStruct &myStruct)
{
    argument.beginStructure();
    argument << myStruct.r << myStruct.g << myStruct.b;
    argument.endStructure();
    return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument, ColorStruct &myStruct)
{
    argument.beginStructure();
    argument >> myStruct.r >> myStruct.g >> myStruct.b;
    argument.endStructure();
    return argument;
}

ScreenPicker::ScreenPicker(QObject *parent) : QObject(parent)
{
    qRegisterMetaType<ColorStruct>("ColorStruct");
    qDBusRegisterMetaType<ColorStruct>();
}

void ScreenPicker::pickColor()
{
    QDBusConnection bus = QDBusConnection::sessionBus();

    // The portal may answer before the call returns, so listen on the request path the token gives
    // before making it.
    static int count = 0;
    const QString token = QString("colorsmith%1").arg(++count);
    QString sender = bus.baseService().mid(1);
    sender.replace('.', '_');
    listenTo(QString("%1/request/%2/%3").arg(PORTAL_PATH, sender, token));

    QDBusMessage message = QDBusMessage::createMethodCall(
        PORTAL_SERVICE,
        PORTAL_PATH,
        "org.freedesktop.portal.Screenshot",
        "PickColor"
    );
    message << "" << QVariantMap{{"handle_token", token}};

    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(bus.asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, &ScreenPicker::onPortalRequestFinished);
}

void ScreenPicker::listenTo(const QString &path)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!m_requestPath.isEmpty()) {
        bus.disconnect(PORTAL_SERVICE, m_requestPath, REQUEST_INTERFACE, "Response",
                       this, SLOT(onPortalResponse(uint, QVariantMap)));
    }
    m_requestPath = path;
    if (!m_requestPath.isEmpty()) {
        bus.connect(PORTAL_SERVICE, m_requestPath, REQUEST_INTERFACE, "Response",
                    this, SLOT(onPortalResponse(uint, QVariantMap)));
    }
}

void ScreenPicker::onPortalRequestFinished(QDBusPendingCallWatcher *watcher)
{
    const QDBusPendingReply<QDBusObjectPath> reply = *watcher;
    watcher->deleteLater();
    if (reply.isError()) {
        qWarning() << "PickColor call failed:" << reply.error().message();
        listenTo(QString());
        emit errorOccurred(unavailableMessage());
        return;
    }
    // Portals older than 0.9 choose the request path themselves. An empty path here means the
    // answer has already come.
    const QString path = reply.value().path();
    if (!m_requestPath.isEmpty() && path != m_requestPath) {
        listenTo(path);
    }
}

void ScreenPicker::onPortalResponse(uint response, const QVariantMap &results)
{
    listenTo(QString());

    // 1 is the user cancelling; anything else but 0 is the desktop unable to pick.
    if (response == 1) {
        return;
    }
    if (response != 0 || !results.contains("color")) {
        qWarning() << "PickColor gave no color, response" << response;
        emit errorOccurred(unavailableMessage());
        return;
    }

    const QDBusArgument arg = results["color"].value<QDBusArgument>();
    ColorStruct color;
    arg >> color;

    QColor qtColor;
    qtColor.setRgbF(color.r, color.g, color.b);
    emit colorPicked(qtColor);
}

QString ScreenPicker::unavailableMessage()
{
    return tr("Your desktop does not support picking a color from the screen");
}
