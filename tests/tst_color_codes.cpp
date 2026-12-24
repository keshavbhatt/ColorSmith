#include "core/color_codes.h"
#include "core/color_names.h"

#include <QtTest>

using namespace Qt::StringLiterals;
using namespace colorsmith::core;

class TestColorCodes : public QObject
{
    Q_OBJECT

private slots:
    void writes()
    {
        const QColor c(255, 128, 0);
        QCOMPARE(codeOf(c, u"hex"_s), u"#ff8000"_s);
        QCOMPARE(codeOf(c, u"rgb"_s), u"rgb(255, 128, 0)"_s);
        QCOMPARE(codeOf(c, u"rgba"_s), u"rgba(255, 128, 0, 1.00)"_s);
        QCOMPARE(codeOf(c, u"hsl"_s), u"hsl(30, 100%, 50%)"_s);
        QCOMPARE(codeOf(c, u"hsv"_s), u"hsv(30, 100%, 100%)"_s);
        QCOMPARE(codeOf(c, u"cmyk"_s), u"cmyk(0%, 50%, 100%, 0%)"_s);
        QCOMPARE(codeOf(QColor(255, 0, 0, 128), u"hex"_s), u"#80ff0000"_s);
        QCOMPARE(codeOf(QColor(0xFF, 0xD1, 0x66), u"hsl"_s), u"hsl(42, 100%, 70%)"_s);
        QCOMPARE(codeOf(QColor(0x3B, 0x1C, 0x71), u"hsl"_s), u"hsl(262, 60%, 28%)"_s);
        QCOMPARE(codeOf(QColor(255, 0, 1), u"hsv"_s), u"hsv(0, 100%, 100%)"_s);
        QCOMPARE(codeOf(QColor(128, 128, 128), u"hsl"_s).left(6), u"hsl(0,"_s);
        QCOMPARE(cssOf(QColor(255, 0, 0, 128)), u"rgba(255, 0, 0, 0.50)"_s);
        QCOMPARE(cssOf(Qt::red), u"#ff0000"_s);
    }

    void reads_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("argb");
        QTest::addColumn<QString>("format");
        const auto row = [](const char* text, const char* argb, const char* format) {
            QTest::newRow(text) << QString::fromLatin1(text) << QString::fromLatin1(argb) << QString::fromLatin1(format);
        };
        row("#ff8000", "#ffff8000", "hex");
        row("ff8000", "#ffff8000", "hex");
        row("#f80", "#ffff8800", "hex");
        row("#80FF0000", "#80ff0000", "hex");
        row("  color: #e0407b;  ", "#ffe0407b", "hex");
        row("rgb(255,128,0)", "#ffff8000", "rgb");
        row("rgb(255 128 0)", "#ffff8000", "rgb");
        row("rgb(255 0 0 / 50%)", "#80ff0000", "rgba");
        row("rgb(100%, 0%, 0%)", "#ffff0000", "rgb");
        row("rgba(255, 128, 0, 1.0)", "#ffff8000", "rgba");
        row("rgba(255, 128, 0, .5)", "#80ff8000", "rgba");
        row("RGB(1, 2, 3)", "#ff010203", "rgb");
        row("hsl(0, 100%, 50%)", "#ffff0000", "hsl");
        row("hsl(120deg 100% 50%)", "#ff00ff00", "hsl");
        row("hsl(360, 100%, 50%)", "#ffff0000", "hsl");
        row("hsla(0, 100%, 50%, 0.5)", "#80ff0000", "hsla");
        row("hsv(120, 100%, 100%)", "#ff00ff00", "hsv");
        row("hsb(120, 100%, 100%)", "#ff00ff00", "hsv");
        row("cmyk(100%, 0%, 0%, 0%)", "#ff00ffff", "cmyk");
        row("Crimson", "#ffdc143c", "hex");
    }

    void reads()
    {
        QFETCH(QString, text);
        QFETCH(QString, argb);
        QFETCH(QString, format);
        const auto read = readCode(text);
        QVERIFY(read.has_value());
        QCOMPARE(read->color.name(QColor::HexArgb), argb);
        QCOMPARE(read->format, format);
    }

    void refuses_data()
    {
        QTest::addColumn<QString>("text");
        for (const char* text : {"", "#e0407", "#ffd16", "#1234567", "nonsense", "rgb(300, 0, 0)", "rgb(1, 2)", "rgb(1, 2, 3, 4, 5)",
                                 "rgba(1, 2, 3, 5)", "rgb(-1, 2, 3)", "hsl(400, 10%, 10%)", "hsla(10, 200%, 10%, 0.5)",
                                 "cmyk(101%, 0%, 0%, 0%)", "rgb(a, b, c)", "transparent", "see #123456789", "the red one"}) {
            QTest::newRow(text) << QString::fromLatin1(text);
        }
    }

    void refuses()
    {
        QFETCH(QString, text);
        QVERIFY(!readCode(text).has_value());
    }

    // What the app shows for a color must, as far as whole percents can say it, give it back when pasted.
    void roundTrip()
    {
        for (const char* name : {"#ff0000", "#00ff00", "#0000ff", "#ffffff", "#000000", "#e0407b"}) {
            const QColor c(QString::fromLatin1(name));
            for (const Format& format : formats()) {
                const auto back = readCode(codeOf(c, format.id));
                QVERIFY(back.has_value());
                QCOMPARE(back->format, format.id);
                QVERIFY(std::abs(back->color.red() - c.red()) <= 3 && std::abs(back->color.green() - c.green()) <= 3 &&
                        std::abs(back->color.blue() - c.blue()) <= 3);
            }
        }
    }

    void names()
    {
        QVERIFY(standardColors().size() >= 140);
        QCOMPARE(nearestName(QColor(u"#dc143c"_s)), u"crimson"_s);
        QCOMPARE(nearestName(QColor(u"#3b1c71"_s)), u"midnight blue"_s);
        QCOMPARE(nearestName(QColor(u"#ff6b5e"_s)), u"tomato"_s);
    }

    void contrast()
    {
        QCOMPARE(contrastRatio(Qt::white, Qt::black), 21.0);
        QCOMPARE(contrastRatio(Qt::red, Qt::red), 1.0);
        QVERIFY(bestInkOn(QColor(u"#1f2a52"_s)).white);
        QVERIFY(!bestInkOn(QColor(u"#ffd166"_s)).white);
        // A pair just under a level must not read as if it reached it.
        QCOMPARE(ratioText(4.499, 2), u"4.49:1"_s);
        QCOMPARE(ratioText(4.5, 1), u"4.5:1"_s);
        QCOMPARE(ratioText(21.0, 1), u"21.0:1"_s);
    }
};

QTEST_GUILESS_MAIN(TestColorCodes)
#include "tst_color_codes.moc"
