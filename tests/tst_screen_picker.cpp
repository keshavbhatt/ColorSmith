#include "platform/screen_picker.h"

#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QSignalSpy>
#include <QtTest>

struct Rgb {
  double r = 0, g = 0, b = 0;
};
Q_DECLARE_METATYPE(Rgb)

QDBusArgument &operator<<(QDBusArgument &arg, const Rgb &c) {
  arg.beginStructure();
  arg << c.r << c.g << c.b;
  arg.endStructure();
  return arg;
}

const QDBusArgument &operator>>(const QDBusArgument &arg, Rgb &c) {
  arg.beginStructure();
  arg >> c.r >> c.g >> c.b;
  arg.endStructure();
  return arg;
}

// Stands in for xdg-desktop-portal on the private bus the test runs on.
class FakePortal : public QObject, protected QDBusContext {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.freedesktop.portal.Screenshot")

public:
  enum Mode { Answer, AnswerOnOldPath, Refuse };

  Mode mode = Answer;
  uint response = 0;
  QVariantMap results;

public slots:
  QDBusObjectPath PickColor(const QString &, const QVariantMap &options) {
    if (mode == Refuse) {
      sendErrorReply("org.freedesktop.DBus.Error.UnknownMethod", "no such method");
      return QDBusObjectPath("/");
    }
    QString sender = message().service().mid(1);
    sender.replace('.', '_');
    const QString token = mode == Answer ? options.value("handle_token", "t").toString() : "t";
    const QString path = "/org/freedesktop/portal/desktop/request/" + sender + "/" + token;
    if (mode == Answer) {
      // Before the method returns, which the portal is allowed to do.
      respond(path);
    } else {
      QTimer::singleShot(200, this, [this, path]() { respond(path); });
    }
    return QDBusObjectPath(path);
  }

private:
  void respond(const QString &path) {
    QDBusMessage signal =
        QDBusMessage::createSignal(path, "org.freedesktop.portal.Request", "Response");
    signal << response << results;
    QDBusConnection("portal").send(signal);
  }
};

class TestScreenPicker : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    if (qEnvironmentVariable("COLORSMITH_PRIVATE_BUS") != "1")
      QSKIP("runs on a private bus: start it through ctest");
    qDBusRegisterMetaType<Rgb>();
    QDBusConnection bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "portal");
    QVERIFY(bus.isConnected());
    QVERIFY(bus.registerObject("/org/freedesktop/portal/desktop", &m_portal,
                               QDBusConnection::ExportAllSlots));
    QVERIFY(bus.registerService("org.freedesktop.portal.Desktop"));
  }

  void init() {
    m_portal.mode = FakePortal::Answer;
    m_portal.response = 0;
    m_portal.results = {{"color", QVariant::fromValue(Rgb{1.0, 0.0, 0.0})}};
  }

  void answerSentBeforeTheCallReturns() { expectRed(); }

  void answerOnAnotherRequestPath() {
    m_portal.mode = FakePortal::AnswerOnOldPath;
    expectRed();
  }

  void pickingTwice() {
    colorsmith::ScreenPicker picker;
    QSignalSpy picked(&picker, &colorsmith::ScreenPicker::colorPicked);
    picker.pickColor();
    QTRY_COMPARE(picked.count(), 1);
    picker.pickColor();
    QTRY_COMPARE(picked.count(), 2);
    QTest::qWait(100);
    QCOMPARE(picked.count(), 2);
  }

  void cancellingSaysNothing() {
    m_portal.response = 1;
    m_portal.results.clear();
    colorsmith::ScreenPicker picker;
    QSignalSpy picked(&picker, &colorsmith::ScreenPicker::colorPicked);
    QSignalSpy failed(&picker, &colorsmith::ScreenPicker::errorOccurred);
    picker.pickColor();
    QTest::qWait(300);
    QCOMPARE(picked.count(), 0);
    QCOMPARE(failed.count(), 0);
  }

  void desktopThatCannotPick() {
    m_portal.response = 2;
    m_portal.results.clear();
    expectFailure();
  }

  void answerWithoutAColour() {
    m_portal.results.clear();
    expectFailure();
  }

  void portalWithoutTheMethod() {
    m_portal.mode = FakePortal::Refuse;
    expectFailure();
  }

private:
  static void expectRed() {
    colorsmith::ScreenPicker picker;
    QSignalSpy picked(&picker, &colorsmith::ScreenPicker::colorPicked);
    QSignalSpy failed(&picker, &colorsmith::ScreenPicker::errorOccurred);
    picker.pickColor();
    QTRY_COMPARE(picked.count(), 1);
    QCOMPARE(picked.at(0).at(0).value<QColor>().name(), QString("#ff0000"));
    QCOMPARE(failed.count(), 0);
  }

  static void expectFailure() {
    colorsmith::ScreenPicker picker;
    QSignalSpy picked(&picker, &colorsmith::ScreenPicker::colorPicked);
    QSignalSpy failed(&picker, &colorsmith::ScreenPicker::errorOccurred);
    picker.pickColor();
    QTRY_COMPARE(failed.count(), 1);
    QVERIFY(!failed.at(0).at(0).toString().isEmpty());
    QCOMPARE(picked.count(), 0);
  }

  FakePortal m_portal;
};

QTEST_GUILESS_MAIN(TestScreenPicker)
#include "tst_screen_picker.moc"
