#include "ui/app_sheets.h"

#include "AppCatalog.h"
#include "AppLinks.h"

#include <tk/ui/ui.h>

#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QFile>
#include <QPlainTextEdit>
#include <QRegularExpression>
#include <QUrlQuery>
#include <QVBoxLayout>
#include <QVersionNumber>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace colorsmith::ui {

namespace {

const QString kProductPage = u"https://ktechpit.com/USS/public/product.php?slug=colorsmith"_s;
const QString kSourcePage = u"https://github.com/keshavbhatt/ColorSmith"_s;
const QString kDonatePage = u"https://www.paypal.com/paypalme/keshavnrj/11"_s;
const QString kReportPage = u"https://github.com/keshavbhatt/ColorSmith/issues/new"_s;
const QString kAppIcon = u":/icons/colorsmith.svg"_s;
// A link to a report page carries the report in its address, which browsers and servers cut.
constexpr int kMostInLink = 6000;
/// Tells the site which list of the app a visit came from.
const QString kPlace = u"about"_s;

QString tr(const char* text)
{
    return QCoreApplication::translate("colorsmith::ui::AppSheets", text);
}

void openSheet(tk::ui::Sheet* sheet, QWidget* window, tk::ui::Sheet* under)
{
    if (under != nullptr && under->isOpen()) {
        sheet->openOver(under);
    } else {
        sheet->open(window);
    }
}

/// The words of a changelog line without its marks: **bold**, `code` and [links](address).
QString plain(QString line)
{
    static const QRegularExpression link(u"\\[([^\\]]*)\\]\\([^)]*\\)"_s);
    line.replace(link, u"\\1"_s);
    line.remove(u"**"_s);
    line.remove(u'`');
    return line.trimmed();
}

/// The report page with the report in its address: the first line said as the title.
QUrl reportUrl(const QString& said, const QString& details)
{
    QString body = said.trimmed();
    body = body.isEmpty() ? details : body + u"\n\n"_s + details;
    if (body.size() > kMostInLink) {
        body = body.left(kMostInLink - details.size() - 8) + u"...\n\n"_s + details;
    }
    QString title = said.trimmed().section(u'\n', 0, 0).left(80);
    // Encoded by hand: QUrlQuery leaves "+" as it is, which a form reads as a space.
    const auto encoded = [](const QString& text) { return QString::fromLatin1(QUrl::toPercentEncoding(text)); };
    QUrlQuery query;
    if (!title.isEmpty()) {
        query.addQueryItem(u"title"_s, encoded(title));
    }
    query.addQueryItem(u"body"_s, encoded(body));
    QUrl url(kReportPage);
    url.setQuery(query);
    return url;
}

tk::ui::OtherApp otherApp(const ktechpit::AppInfo& app, const QString& place)
{
    const ktechpit::AppCatalog* catalog = ktechpit::AppCatalog::instance();
    tk::ui::OtherApp other;
    other.icon = u"app-window"_s;
    other.name = app.name;
    other.line = app.summary;
    other.url = ktechpit::AppLinks::pageUrl(app, catalog->config().source, place);
    other.picture = QIcon(catalog->icon(app, 64));
    other.id = app.id;
    return other;
}

QString appCount(const ktechpit::AppCatalog* catalog)
{
    const auto count = catalog->allApps().size();
    return count == 1 ? tr("1 app.") : tr("%1 apps.").arg(count);
}

QList<tk::ui::OtherApp> someApps()
{
    QList<tk::ui::OtherApp> apps;
    const QList<ktechpit::AppInfo> some = ktechpit::AppCatalog::instance()->randomApps(2);
    for (const ktechpit::AppInfo& app : some) {
        apps << otherApp(app, kPlace);
    }
    return apps;
}

} // namespace

QList<tk::ui::Release> changelogReleases(const QString& markdown)
{
    static const QRegularExpression heading(u"^##\\s+\\[([^\\]]+)\\]"_s);
    QList<tk::ui::Release> releases;
    tk::ui::Release* current = nullptr;
    tk::ui::NewsGroup* group = nullptr;
    QStringList intro;
    const auto close = [&] {
        if (current != nullptr && current->intro.isEmpty()) {
            current->intro = plain(intro.join(u' '));
        }
        intro.clear();
    };
    const QStringList lines = markdown.split(u'\n');
    for (const QString& raw : lines) {
        const QString line = raw.trimmed();
        if (line.startsWith(u"## ")) {
            close();
            group = nullptr;
            current = nullptr;
            const QRegularExpressionMatch match = heading.match(line);
            if (!match.hasMatch()) {
                continue;
            }
            const QString version = match.captured(1).trimmed();
            if (QVersionNumber::fromString(version).isNull()) {
                continue; // [Unreleased]
            }
            releases.append(tk::ui::Release{});
            current = &releases.last();
            current->version = version;
            continue;
        }
        if (current == nullptr || line.isEmpty()) {
            continue;
        }
        if (line.startsWith(u"### ")) {
            close();
            current->groups.append(tk::ui::NewsGroup{plain(line.mid(4)), {}});
            group = &current->groups.last();
            continue;
        }
        if (line.startsWith(u"- ") || line.startsWith(u"* ")) {
            if (group == nullptr) {
                current->groups.append(tk::ui::NewsGroup{tr("Changed"), {}});
                group = &current->groups.last();
            }
            group->items.append(plain(line.mid(2)));
            continue;
        }
        if (group != nullptr && !group->items.isEmpty() && raw.startsWith(u' ')) {
            group->items.last() += u' ' + plain(line); // an item that goes on over a second line
            continue;
        }
        if (group == nullptr) {
            intro << line;
        }
    }
    close();
    // Only a version that says something.
    releases.removeIf([](const tk::ui::Release& r) { return r.intro.isEmpty() && r.groups.isEmpty(); });
    return releases;
}


QString appVersion()
{
    return QStringLiteral(COLORSMITH_VERSION);
}

tk::ui::Sheet* showSettings(QWidget* window)
{
    auto* sheet = new tk::ui::SettingsSheet(window);
    sheet->setObjectName(u"settingsSheet"_s);
    sheet->addAppearancePage();
    sheet->open(window);
    return sheet;
}

void openDonatePage()
{
    QDesktopServices::openUrl(QUrl(kDonatePage));
}

tk::ui::Sheet* showAbout(QWidget* window)
{
    tk::ui::AboutInfo info;
    info.appName = u"ColorSmith"_s;
    info.version = appVersion();
    info.mark = u"droplet"_s;
    info.picture = QIcon(kAppIcon);
    info.versionDetails = tk::ui::reportDetails(u"ColorSmith "_s + appVersion()).join(u'\n');
    info.shortcutsKey = Qt::CTRL | Qt::Key_K;
    info.line = tr("Pick, mix and keep colors. Free software, GPL 3 or later.");
    info.links = {{u"external-link"_s, tr("Product page"), QUrl(kProductPage)},
                  {u"external-link"_s, tr("Source code"), QUrl(kSourcePage)},
                  {u"heart"_s, tr("Donate"), QUrl(kDonatePage)}};
    info.moreApps = someApps();
    info.allApps = true;
    info.legalNotices = true;

    auto* sheet = new tk::ui::AboutSheet(info, window);
    sheet->setObjectName(u"aboutSheet"_s);
    sheet->setWidthPx(460);
    using About = tk::ui::AboutSheet;
    QObject::connect(sheet, &About::whatsNewRequested, sheet, [sheet, window] { showWhatsNew(window, sheet); });
    QObject::connect(sheet, &About::reportRequested, sheet, [sheet, window] { showReport(window, sheet); });
    QObject::connect(sheet, &About::shortcutsRequested, sheet, [sheet, window] { showShortcuts(window, {}, sheet); });
    QObject::connect(sheet, &About::legalNoticesRequested, sheet, [sheet, window] { showCredits(window, sheet); });
    QObject::connect(sheet, &About::allAppsRequested, sheet, [sheet, window] { showMoreApps(window, sheet); });
    QObject::connect(sheet, &About::linkActivated, sheet, [](const QUrl& url) { QDesktopServices::openUrl(url); });
    sheet->open(window);
    return sheet;
}

tk::ui::Sheet* showCredits(QWidget* window, tk::ui::Sheet* under)
{
    auto* sheet = new tk::ui::Sheet(tr("Credits"), window);
    sheet->setObjectName(u"creditsSheet"_s);
    sheet->setWidthPx(460);
    sheet->body()->addWidget(new tk::ui::Paragraph(tr("ColorSmith is free software, under the GNU General Public License, version 3 or later."), sheet));
    struct Part
    {
        QString name;
        QString line;
        QString address;
    };
    const QList<Part> parts{
        {u"Qt"_s, tr("The toolkit it is built with. GNU LGPL, version 3."), u"https://www.qt.io/licensing/open-source-lgpl-obligations"_s},
        {u"Lucide"_s, tr("The icons. ISC licence."), u"https://lucide.dev/license"_s},
    };
    auto* rows = new QWidget(sheet);
    QVBoxLayout* column = tk::ui::listColumn(rows);
    for (const Part& part : parts) {
        auto* row = new tk::ui::ListRow(part.name, rows);
        row->setTile(part.name.left(1));
        row->setNote(part.line, tk::ui::State::Note, true);
        row->addAction(new tk::ui::Icon(u"external-link"_s, tk::ui::Tone::Muted, tk::ui::size::icon(), row));
        row->setClickable(true);
        row->setToolTip(tk::ui::plainTip(part.address));
        QObject::connect(row, &tk::ui::ListRow::clicked, row, [address = part.address] { QDesktopServices::openUrl(QUrl(address)); });
        column->addWidget(row);
    }
    sheet->body()->addWidget(rows);
    sheet->setCloseFoot();
    openSheet(sheet, window, under);
    return sheet;
}

tk::ui::Sheet* showWhatsNew(QWidget* window, tk::ui::Sheet* under)
{
    QFile file(u":/CHANGELOG.md"_s);
    const QString markdown = file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    auto* sheet = new tk::ui::WhatsNewSheet(changelogReleases(markdown), window);
    sheet->setObjectName(u"whatsNewSheet"_s);
    sheet->setWidthPx(500);
    openSheet(sheet, window, under);
    return sheet;
}

tk::ui::ReportSheet* showReport(QWidget* window, tk::ui::Sheet* under)
{
    tk::ui::ReportInfo info;
    info.details = tk::ui::reportDetails(u"ColorSmith "_s + appVersion());
    info.leftOut = tr("nothing from your palettes");
    auto* sheet = new tk::ui::ReportSheet(info, window);
    sheet->setObjectName(u"reportSheet"_s);
    const QString sent = info.details.join(u'\n');
    QObject::connect(sheet, &tk::ui::ReportSheet::openPageRequested, sheet, [sheet, sent](const QString& report) {
        QApplication::clipboard()->setText(report);
        const QUrl page = reportUrl(sheet->textArea()->toPlainText(), sent);
        QWidget* to = sheet->window();
        sheet->finish(true);
        if (QDesktopServices::openUrl(page)) {
            tk::ui::showToast(to, tr("The report page opened, with the report in it. It is on the clipboard too."));
        } else {
            tk::ui::showToast(to, tr("The report page did not open. The report is on the clipboard."), {}, {}, tk::ui::State::Error);
        }
    });
    openSheet(sheet, window, under);
    sheet->textArea()->setFocus();
    return sheet;
}

QList<tk::ui::ShortcutGroup> shortcutGroups()
{
    return {
        {u"general"_s,
         tr("General"),
         {{u"pick"_s, tr("Pick a color from the screen"), u"Ctrl+P"_s},
          {u"copy"_s, tr("Copy the color code"), u"Ctrl+C"_s},
          {u"random"_s, tr("Random color"), u"Ctrl+R"_s},
          {u"gradient"_s, tr("Gradient maker"), u"Ctrl+G"_s},
          {u"contrast"_s, tr("Contrast checker"), u"Ctrl+Shift+C"_s},
          {u"back"_s, tr("Back to the color"), u"Alt+Left|Esc"_s},
          {u"settings"_s, tr("Settings"), u"Ctrl+,"_s},
          {u"menu"_s, tr("Main menu"), u"F10"_s},
          {u"shortcuts"_s, tr("Keyboard shortcuts"), u"Ctrl+K"_s},
          {u"quit"_s, tr("Quit"), u"Ctrl+Q"_s}}},
        {u"numbers"_s,
         tr("Red, green, blue and opacity"),
         {{u"one"_s, tr("Up or down by 1"), u"Up;Down"_s},
          {u"five"_s, tr("Up or down by 5"), u"Alt+Up;Alt+Down"_s},
          {u"ten"_s, tr("Up or down by 10"), u"Shift+Up;Shift+Down"_s},
          {u"more"_s, tr("Up or down by 25"), u"PgUp;PgDown"_s},
          {u"ends"_s, tr("Lowest or highest"), u"Home;End"_s}}},
        {u"palette"_s,
         tr("Palette"),
         {{u"find"_s, tr("Find a color"), u"Ctrl+F"_s},
          {u"name"_s, tr("Name the chosen color"), u"F2"_s},
          {u"move"_s, tr("Move the chosen color"), u"Alt+Up;Alt+Down"_s},
          {u"remove"_s, tr("Remove the chosen color"), u"Del"_s},
          {u"room"_s, tr("Hide or show the sliders"), u"Ctrl+M"_s}}},
        {u"gradient"_s,
         tr("Gradient maker"),
         {{u"css"_s, tr("Copy the CSS"), u"Ctrl+C"_s},
          {u"randomGradient"_s, tr("Random gradient"), u"Ctrl+R"_s},
          {u"pickStop"_s, tr("Pick the chosen stop's color"), u"Ctrl+P"_s},
          {u"removeStop"_s, tr("Remove the chosen stop"), u"Del"_s},
          {u"fullScreen"_s, tr("Full screen"), u"F11"_s}}},
    };
}

tk::ui::ShortcutSheet* showShortcuts(QWidget* window, const QString& first, tk::ui::Sheet* under)
{
    auto* sheet = new tk::ui::ShortcutSheet(shortcutGroups(), first, window);
    sheet->setObjectName(u"shortcutSheet"_s);
    openSheet(sheet, window, under);
    return sheet;
}

// ---- More apps ----

tk::ui::MoreAppsSheet* showMoreApps(QWidget* window, tk::ui::Sheet* under)
{
    auto* sheet = new tk::ui::MoreAppsSheet(window);
    sheet->setObjectName(u"moreAppsSheet"_s);
    ktechpit::AppCatalog* catalog = ktechpit::AppCatalog::instance();
    const auto fill = [sheet, catalog] {
        QList<tk::ui::OtherApp> apps;
        const QList<ktechpit::AppInfo> all = catalog->allApps();
        for (const ktechpit::AppInfo& app : all) {
            tk::ui::OtherApp other = otherApp(app, kPlace);
            other.installed = ktechpit::AppLinks::isInstalled(app);
            apps << other;
        }
        sheet->setApps(apps);
    };
    const auto waitForList = [sheet] {
        sheet->setRefreshing(true);
        sheet->setStatus(tr("Getting the latest list..."));
    };
    fill();
    sheet->setStatus(appCount(catalog));
    if (catalog->isRefreshing()) {
        waitForList();
    }
    QObject::connect(catalog, &ktechpit::AppCatalog::changed, sheet, fill);
    QObject::connect(catalog, &ktechpit::AppCatalog::iconReady, sheet, fill);
    QObject::connect(sheet, &tk::ui::MoreAppsSheet::refreshRequested, sheet, [catalog, waitForList] {
        waitForList();
        catalog->refresh();
    });
    QObject::connect(catalog, &ktechpit::AppCatalog::refreshFinished, sheet, [sheet, catalog](bool reached) {
        sheet->setRefreshing(false);
        sheet->setStatus(reached ? tr("Up to date: %1").arg(appCount(catalog))
                                 : tr("Could not reach ktechpit.com; showing the saved list."));
    });
    QObject::connect(sheet, &tk::ui::MoreAppsSheet::getRequested, sheet, [catalog](const QString& id) {
        const QList<ktechpit::AppInfo> all = catalog->allApps();
        const auto app = std::ranges::find(all, id, &ktechpit::AppInfo::id);
        if (app != all.end()) {
            ktechpit::AppLinks::openGet(*app, kPlace);
        }
    });
    QObject::connect(sheet, &tk::ui::MoreAppsSheet::linkActivated, sheet,
                     [](const QUrl& url) { QDesktopServices::openUrl(url); });
    openSheet(sheet, window, under);
    return sheet;
}

} // namespace colorsmith::ui
