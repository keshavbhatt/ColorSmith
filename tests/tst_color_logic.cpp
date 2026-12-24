#include "ColorLogic.h"

#include <QtTest>

class TestColorLogic : public QObject {
  Q_OBJECT

private slots:
  void formats() {
    const QColor c(255, 128, 0);
    QCOMPARE(ColorLogic::colorToHex(c), QString("#ff8000"));
    QCOMPARE(ColorLogic::colorToRgbString(c), QString("rgb(255, 128, 0)"));
    QCOMPARE(ColorLogic::colorToHslString(c), QString("hsl(30, 100%, 50%)"));
    QCOMPARE(ColorLogic::colorToHsvString(c), QString("hsv(30, 100%, 100%)"));
    QCOMPARE(ColorLogic::colorToCmykString(c), QString("cmyk(0%, 50%, 100%, 0%)"));
    QCOMPARE(ColorLogic::colorToHex(QColor(255, 0, 0, 128)), QString("#80ff0000"));
  }

  void parses_data() {
    QTest::addColumn<QString>("text");
    QTest::addColumn<QColor>("parsed");
    QTest::newRow("hex") << "#ff8000" << ColorLogic::hexToColor("#ff8000");
    QTest::newRow("hex without #") << "#ff8000" << ColorLogic::hexToColor("ff8000");
    QTest::newRow("rgb") << "#ff8000" << ColorLogic::rgbStringToColor("rgb(255,128,0)");
    QTest::newRow("rgba") << "#ff8000" << ColorLogic::rgbaStringToColor("rgba(255, 128, 0, 1.0)");
    QTest::newRow("hsl") << "#ff0000" << ColorLogic::hslStringToColor("hsl(0, 100%, 50%)");
    QTest::newRow("hsv") << "#00ff00" << ColorLogic::hsvStringToColor("hsv(120, 100%, 100%)");
    QTest::newRow("cmyk") << "#00ffff" << ColorLogic::cmykStringToColor("cmyk(100%, 0%, 0%, 0%)");
  }

  void parses() {
    QFETCH(QString, text);
    QFETCH(QColor, parsed);
    QVERIFY(parsed.isValid());
    QCOMPARE(parsed.name(), text);
  }

  // What the app shows for a color must, as far as whole percents can say it, give that color back when pasted.
  void roundTrip() {
    for (const char *name : {"#ff0000", "#00ff00", "#0000ff", "#ffffff", "#000000"}) {
      const QColor c(name);
      QCOMPARE(ColorLogic::hslStringToColor(ColorLogic::colorToHslString(c)).name(), QString(name));
      QCOMPARE(ColorLogic::hsvStringToColor(ColorLogic::colorToHsvString(c)).name(), QString(name));
      QCOMPARE(ColorLogic::cmykStringToColor(ColorLogic::colorToCmykString(c)).name(), QString(name));
    }
  }

  void rejects() {
    QVERIFY(!ColorLogic::hslStringToColor("hsl(400, 10%, 10%)").isValid());
    QVERIFY(!ColorLogic::hslaStringToColor("hsla(10, 200%, 10%, 0.5)").isValid());
    QVERIFY(!ColorLogic::cmykStringToColor("cmyk(101%, 0%, 0%, 0%)").isValid());
    QVERIFY(!ColorLogic::hexToColor("nonsense").isValid());
    QVERIFY(!ColorLogic::rgbStringToColor("rgb(300, 0, 0)").isValid());
    QVERIFY(!ColorLogic::hslStringToColor("hsv(0, 0%, 0%)").isValid());
  }
};

QTEST_GUILESS_MAIN(TestColorLogic)
#include "tst_color_logic.moc"
