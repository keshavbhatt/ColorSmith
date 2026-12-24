#include "platform/screen_picker.h"
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QDBusArgument>
#include <QDBusMetaType>
#include <QDebug>

using namespace Qt::StringLiterals;

namespace {
const QString kService = u"org.freedesktop.portal.Desktop"_s;
const QString kPath = u"/org/freedesktop/portal/desktop"_s;
const QString kRequest = u"org.freedesktop.portal.Request"_s;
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

namespace colorsmith {

ScreenPicker::ScreenPicker(QObject *parent) : QObject(parent)
{
    qRegisterMetaType<ColorStruct>("ColorStruct");
    qDBusRegisterMetaType<ColorStruct>();
}

void ScreenPicker::pickColor()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        // Without a session bus the call below would never report back.
        QMetaObject::invokeMethod(this, [this] { Q_EMIT errorOccurred(unavailableMessage()); }, Qt::QueuedConnection);
        return;
    }

    // The portal may answer before the call returns, so listen on the request path the token gives
    // before making it.
    static int count = 0;
    const QString token = u"colorsmith%1"_s.arg(++count);
    QString sender = bus.baseService().mid(1);
    sender.replace(u'.', u'_');
    listenTo(u"%1/request/%2/%3"_s.arg(kPath, sender, token));

    QDBusMessage message = QDBusMessage::createMethodCall(
        kService,
        kPath,
        u"org.freedesktop.portal.Screenshot"_s,
        u"PickColor"_s
    );
    message << QString() << QVariantMap{{u"handle_token"_s, token}};

    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(bus.asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, &ScreenPicker::onPortalRequestFinished);
}

void ScreenPicker::listenTo(const QString &path)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!m_requestPath.isEmpty()) {
        bus.disconnect(kService, m_requestPath, kRequest, u"Response"_s,
                       this, SLOT(onPortalResponse(uint, QVariantMap)));
    }
    m_requestPath = path;
    if (!m_requestPath.isEmpty()) {
        bus.connect(kService, m_requestPath, kRequest, u"Response"_s,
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
        Q_EMIT errorOccurred(unavailableMessage());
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
        Q_EMIT cancelled();
        return;
    }
    if (response != 0 || !results.contains(u"color"_s)) {
        qWarning() << "PickColor gave no color, response" << response;
        Q_EMIT errorOccurred(unavailableMessage());
        return;
    }

    const QDBusArgument arg = results[u"color"_s].value<QDBusArgument>();
    ColorStruct color;
    arg >> color;

    QColor qtColor;
    qtColor.setRgbF(static_cast<float>(color.r), static_cast<float>(color.g), static_cast<float>(color.b));
    Q_EMIT colorPicked(qtColor);
}

QString ScreenPicker::unavailableMessage()
{
    return tr("Your desktop does not support picking a color from the screen.");
}

} // namespace colorsmith
