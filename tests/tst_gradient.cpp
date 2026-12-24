#include "core/gradient.h"

#include <QImage>
#include <QPainter>
#include <QtTest>

using namespace Qt::StringLiterals;
using namespace colorsmith::core;

class TestGradient : public QObject
{
    Q_OBJECT

private slots:
    void stopsStayInOrder()
    {
        Gradient g({{Qt::red, 0}, {Qt::green, 50}, {Qt::blue, 100}}, false, 0);
        QCOMPARE(g.moveStop(0, 75), 1);
        QCOMPARE(g.stops().at(0).color, QColor(Qt::green));
        QCOMPARE(g.stops().at(1).color, QColor(Qt::red));
        QCOMPARE(g.moveStop(1, 500), 1);
        QCOMPARE(g.stops().at(1).at, 100);
        QVERIFY(g.removeStop(1));
        QVERIFY(!g.removeStop(1));
        QCOMPARE(g.stops().size(), 2);
    }

    void aNewStopHasTheColorThatWasThere()
    {
        Gradient g({{Qt::black, 0}, {Qt::white, 100}}, false, 0);
        const int index = g.addStop(50);
        QCOMPARE(index, 1);
        QCOMPARE(g.stops().at(1).color, QColor(128, 128, 128));
        QCOMPARE(g.addStop(), 1);
        QCOMPARE(g.stops().at(1).at, 25);
        QCOMPARE(g.addStop(100), 4);
    }

    void css()
    {
        Gradient g({{QColor(u"#5b2be0"_s), 5}, {QColor(224, 64, 123, 128), 50}, {QColor(u"#ff9e2c"_s), 95}}, false, 45);
        QCOMPARE(g.css(), u"background: linear-gradient(135deg, #5b2be0 5%, rgba(224, 64, 123, 0.50) 50%, #ff9e2c 95%);"_s);
        g.setRotation(300);
        QVERIFY(g.css().contains(u"(30deg,"));
        g.setRadial(true);
        QVERIFY(g.css().startsWith(u"background: radial-gradient(circle closest-side, #5b2be0 5%"));
    }

    // Rotation 0 runs from the left edge to the right one, 90 from the top down, as the CSS does.
    void paintsWhatTheCssSays()
    {
        Gradient g({{Qt::black, 0}, {Qt::white, 100}}, false, 0);
        QImage image = g.image({200, 100}, true);
        QVERIFY(image.pixelColor(0, 50).red() < 4);
        QVERIFY(image.pixelColor(199, 50).red() > 251);
        QVERIFY(std::abs(image.pixelColor(100, 10).red() - 128) < 4);
        g.setRotation(90);
        image = g.image({200, 100}, true);
        QVERIFY(image.pixelColor(100, 0).red() < 4);
        QVERIFY(image.pixelColor(100, 99).red() > 251);
        g.setRotation(45);
        image = g.image({200, 100}, true);
        QVERIFY(image.pixelColor(0, 0).red() < 4);
        QVERIFY(image.pixelColor(199, 99).red() > 251);
    }

    void seeThroughPartsAreCleanInAnImage()
    {
        const Gradient g({{QColor(255, 0, 0, 0), 0}, {QColor(255, 0, 0, 0), 100}}, true, 0);
        QCOMPARE(g.image({40, 40}, true).pixelColor(3, 3).alpha(), 0);
        QCOMPARE(g.image({40, 40}, false).pixelColor(3, 3), QColor(Qt::white));
    }

    void svg()
    {
        Gradient g({{QColor(u"#5b2be0"_s), 0}, {QColor(224, 64, 123, 128), 100}}, false, 0);
        const QString definition = g.svgDefinition();
        QVERIFY(definition.startsWith(u"<linearGradient id=\"grad\" x1=\"0%\" y1=\"50%\" x2=\"100%\" y2=\"50%\">"));
        QVERIFY(definition.contains(u"stop-color=\"#e0407b\" stop-opacity=\"0.5\""));
        const QString file = g.svgFile({800, 400});
        QVERIFY(file.contains(u"x1=\"0\" y1=\"200\" x2=\"800\" y2=\"200\""));
        QCOMPARE(file.count(u"linearGradient"), 2);
        g.setRadial(true);
        QVERIFY(g.svgFile({800, 400}).contains(u"cx=\"400\" cy=\"200\" r=\"200\""));
    }

    void randomOnesAreWhole()
    {
        for (int i = 0; i < 300; ++i) {
            Gradient from;
            from.setRadial(i % 2 == 1);
            const Gradient g = from.randomized();
            QCOMPARE(g.isRadial(), from.isRadial());
            QVERIFY(!g.isRadial() || g.rotation() == from.rotation());
            QVERIFY(g.stops().size() >= 2 && g.stops().size() <= 4);
            QCOMPARE(g.stops().constFirst().at, 0);
            QCOMPARE(g.stops().constLast().at, 100);
            QVERIFY(std::ranges::all_of(g.stops(), [](const Stop& stop) { return stop.color.isValid(); }));
        }
    }
};

QTEST_GUILESS_MAIN(TestGradient)
#include "tst_gradient.moc"
