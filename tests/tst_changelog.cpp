#include "version.h"

#include <QFile>
#include <QRegularExpression>
#include <QtTest>

namespace {
QString read(const QString &name) {
  QFile file(QStringLiteral(COLORSMITH_SOURCE_DIR "/") + name);
  return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}
const QString kMetainfo = QStringLiteral("dist/linux/com.ktechpit.colorsmith.metainfo.xml");
} // namespace

class TestChangelog : public QObject {
  Q_OBJECT

private slots:
  void everyFileHasTheProjectVersion() {
    const QString version = QStringLiteral(COLORSMITH_PROJECT_VERSION);
    QCOMPARE(QStringLiteral(COLORSMITH_VERSION_STRING), version);
    QVERIFY(read("snap/snapcraft.yaml").contains("\nversion: '" + version + "'\n"));
    const QRegularExpression heading("^## \\[" + QRegularExpression::escape(version) +
                                         "\\] - \\d{4}-\\d{2}-\\d{2}$",
                                     QRegularExpression::MultilineOption);
    QVERIFY(heading.match(read("CHANGELOG.md")).hasMatch());
    const QRegularExpression release("<release version=\"([^\"]+)\"");
    QCOMPARE(release.match(read(kMetainfo)).captured(1), version);
  }

  void textPolicy_data() {
    QTest::addColumn<QString>("name");
    QTest::newRow("changelog") << "CHANGELOG.md";
    QTest::newRow("release notes") << "packaging/release-install.md";
    QTest::newRow("desktop file") << "dist/linux/com.ktechpit.colorsmith.desktop";
  }

  void textPolicy() {
    QFETCH(QString, name);
    const QString text = read(name);
    QVERIFY(!text.isEmpty());
    static const QRegularExpression forbidden(
        "[\\x{2013}\\x{2014}]|\\b(licen[cs]e|activation|checkout|trial|subscription)",
        QRegularExpression::CaseInsensitiveOption);
    const auto match = forbidden.match(text);
    QVERIFY2(!match.hasMatch(), qPrintable(name + " says: " + match.captured(0)));
  }
};

QTEST_GUILESS_MAIN(TestChangelog)
#include "tst_changelog.moc"
