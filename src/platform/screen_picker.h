#pragma once

#include <QObject>
#include <QColor>
#include <QVariantMap>

class QDBusPendingCallWatcher;

namespace colorsmith {

class ScreenPicker : public QObject {
    Q_OBJECT
public:
    explicit ScreenPicker(QObject *parent = nullptr);
    void pickColor();

Q_SIGNALS:
    void colorPicked(const QColor &color);
    void cancelled(); ///< the user put the picker away
    void errorOccurred(const QString &message);

private Q_SLOTS:
    void onPortalRequestFinished(QDBusPendingCallWatcher *watcher);
    void onPortalResponse(uint response, const QVariantMap &results);

private:
    void listenTo(const QString &path);
    static QString unavailableMessage();

    QString m_requestPath;
};

} // namespace colorsmith
