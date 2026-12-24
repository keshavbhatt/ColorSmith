#include "core/image_colors.h"
#include "core/palette.h"
#include "core/palette_store.h"

#include <QImage>
#include <QPainter>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

using namespace Qt::StringLiterals;
using namespace colorsmith::core;

namespace {

const QColor kPink(u"#e0407b"_s);
const QColor kTeal(u"#2a9d8f"_s);
const QColor kNight(u"#1f2a52"_s);

void put(const QString& path, const QByteArray& text)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(text);
}

} // namespace

class TestPalettes : public QObject
{
    Q_OBJECT

private slots:
    void firstStart()
    {
        QTemporaryDir dir;
        const PaletteStore store(dir.path());
        QCOMPARE(store.all().size(), 2);
        QCOMPARE(store.current().kind, PaletteKind::Recent);
        QVERIFY(store.current().colors.isEmpty());
        QCOMPARE(store.all().at(1).colors.constFirst().name, u"Alice Blue"_s);
    }

    void readsWhatOlderVersionsWrote()
    {
        QTemporaryDir dir;
        put(dir.filePath(u"palettes.json"_s),
            R"({"currentPaletteId": "b", "palettes": [{"id": "a", "name": "One", "colors": ["#ffe0407b", "junk", "#802a9d8f"]},
                {"id": "b", "name": "Two", "colors": []}]})");
        put(dir.filePath(u"recent-colors.json"_s), R"(["#ff1f2a52"])");
        const PaletteStore store(dir.path());
        QCOMPARE(store.current().name, u"Two"_s);
        QCOMPARE(store.find(u"a"_s)->colors.size(), 2);
        QCOMPARE(store.find(u"a"_s)->colors.at(1).color.alpha(), 128);
        QCOMPARE(store.all().constFirst().colors.constFirst().color, kNight);
    }

    void keepsNamesOrderAndChoice()
    {
        QTemporaryDir dir;
        QString id;
        {
            PaletteStore store(dir.path());
            store.create(u"Other"_s);
            id = store.create(u"Bay"_s, {{kPink, u"Sunset pink"_s}, {kTeal}});
            store.addRecent(kPink);
            store.addRecent(kTeal);
            store.addRecent(kPink);
        }
        PaletteStore store(dir.path());
        QCOMPARE(store.current().id, id);
        const QList<PaletteColor> expected{{kPink, u"Sunset pink"_s}, {kTeal}};
        QCOMPARE(store.current().colors, expected);
        const QList<PaletteColor> recent{{kPink}, {kTeal}};
        QCOMPARE(store.all().constFirst().colors, recent);
        for (int i = 0; i < 40; ++i) {
            store.addRecent(QColor(i, i, i));
        }
        QCOMPARE(store.all().constFirst().colors.size(), 24);
        QCOMPARE(store.all().constFirst().colors.constFirst().color, QColor(39, 39, 39));
    }

    void theStandardColorsStay()
    {
        QTemporaryDir dir;
        PaletteStore store(dir.path());
        const QString id = QLatin1StringView(PaletteStore::kStandardId);
        const Palette before = *store.find(id);
        store.setColors(id, {});
        store.rename(id, u"Mine"_s);
        QCOMPARE(store.remove(id), -1);
        QCOMPARE(*store.find(id), before);
    }

    void aDeletedPaletteComesBack()
    {
        QTemporaryDir dir;
        PaletteStore store(dir.path());
        const QString first = store.create(u"First"_s, {{kPink}});
        const QString second = store.create(u"Second"_s);
        store.setCurrent(first);
        const Palette gone = store.current();
        const int place = store.remove(first);
        QCOMPARE(store.current().id, second);
        store.restore(gone, place);
        QCOMPARE(store.current(), gone);
        QCOMPARE(store.all().at(2).id, first);
        store.remove(first);
        store.remove(second);
        QCOMPARE(store.current().kind, PaletteKind::Recent);
    }

    void aDamagedFileIsKept()
    {
        QTemporaryDir dir;
        put(dir.filePath(u"palettes.json"_s), R"({"palettes": [{"id": "a", "na)");
        PaletteStore store(dir.path());
        QVERIFY(!store.damagedCopy().isEmpty());
        store.create(u"New"_s);
        QFile copy(store.damagedCopy());
        QVERIFY(copy.open(QIODevice::ReadOnly));
        QVERIFY(copy.readAll().endsWith("\"na"));
    }

    void aFailedWriteIsTold()
    {
        QTemporaryDir dir;
        put(dir.filePath(u"file"_s), "x");
        PaletteStore store(dir.filePath(u"file/below"_s));
        const QSignalSpy failed(&store, &PaletteStore::saveFailed);
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"Could not write"_s));
        store.create(u"New"_s);
        QCOMPARE(failed.count(), 1);
    }

    void aPaletteFile()
    {
        const ReadPalette read = readPalette(u"#e0407b\r\n\n// from the shop\n  rgb(42, 157, 143)  \n#ffe0407b\nhello\n"_s);
        QCOMPARE(read.skipped, 2);
        const QList<PaletteColor> expected{{kPink}, {kTeal}, {kPink}};
        QCOMPARE(read.colors, expected);
        QCOMPARE(codeLines({{kPink}, {kTeal}}), u"#e0407b\n#2a9d8f\n"_s);
        QCOMPARE(readPalette(codeLines(expected)).colors, expected);
    }

    void cssNames()
    {
        const QString css = cssVariables({{kPink, u"Sunset pink"_s}, {kTeal}, {kNight, u"Sunset  Pink!"_s}, {kTeal, u"\u00c9t\u00e9"_s},
                                          {QColor(0, 0, 0, 128), u"\u6d77"_s}});
        QCOMPARE(css, u":root {\n  --sunset-pink: #e0407b;\n  --color-2: #2a9d8f;\n  --sunset-pink-2: #1f2a52;\n  --ete: #2a9d8f;\n"
                      "  --color-5: rgba(0, 0, 0, 0.50);\n}\n"_s);
    }

    void findingAndOrder()
    {
        const QList<PaletteColor> colors{{kTeal}, {kPink, u"Sunset pink"_s}, {Qt::gray}, {kNight, u"Bay at night"_s}};
        QCOMPARE(placesShown(colors, u"sunset"_s, Order::Own), QList<int>{1});
        QCOMPARE(placesShown(colors, u"2A9D"_s, Order::Own), QList<int>{0});
        QCOMPARE(placesShown(colors, u"rgb(31"_s, Order::Own), QList<int>{3});
        QCOMPARE(placesShown(colors, u"olive green"_s, Order::Own), QList<int>{});
        QCOMPARE(placesShown(colors, {}, Order::Own), QList<int>({0, 1, 2, 3}));
        QCOMPARE(placesShown(colors, {}, Order::Hue), QList<int>({0, 3, 1, 2}));
        QCOMPARE(placesShown(colors, {}, Order::Lightness).constFirst(), 3);
        QCOMPARE(placesShown(colors, {}, Order::Name).first(2), QList<int>({3, 1}));
    }

    void colorsOfAnImage()
    {
        QImage flag(300, 200, QImage::Format_RGB32);
        QPainter painter(&flag);
        painter.fillRect(0, 0, 150, 200, kPink);
        painter.fillRect(150, 0, 100, 200, kTeal);
        painter.fillRect(250, 0, 50, 200, kNight);
        painter.end();
        const QList<QColor> all{kPink, kTeal, kNight};
        QCOMPARE(colorsOf(flag, 8), all);
        QCOMPARE(colorsOf(flag, 3), all);
        QCOMPARE(colorsOf(flag, 2).size(), 2);

        QImage tiny(1, 1, QImage::Format_RGB32);
        tiny.fill(kPink);
        QCOMPARE(colorsOf(tiny, 20), QList<QColor>{kPink});

        QImage clear(50, 50, QImage::Format_ARGB32);
        clear.fill(Qt::transparent);
        QVERIFY(colorsOf(clear, 5).isEmpty());
        QVERIFY(colorsOf({}, 5).isEmpty());

        QImage photo(640, 480, QImage::Format_RGB32);
        for (int y = 0; y < photo.height(); ++y) {
            for (int x = 0; x < photo.width(); ++x) {
                photo.setPixel(x, y, qRgb(x * 255 / 640, y * 255 / 480, (x ^ y) & 255));
            }
        }
        const QList<QColor> found = colorsOf(photo, 12);
        QCOMPARE(found.size(), 12);
        QCOMPARE(colorsOf(photo, 12), found);
    }
};

QTEST_GUILESS_MAIN(TestPalettes)
#include "tst_palettes.moc"
