#pragma once

#include <tk/ui/shared.h>

#include <QKeySequence>

// The sheets every Ktechpit app has, with ColorSmith's content.
namespace colorsmith::ui {

[[nodiscard]] QString appVersion();
/// Opens the donation page, the one the About sheet leads to, in the browser.
void openDonatePage();
/// The changes the bundled changelog tells of, newest first.
[[nodiscard]] QList<tk::ui::Release> changelogReleases(const QString& markdown);
[[nodiscard]] QList<tk::ui::ShortcutGroup> shortcutGroups();

tk::ui::Sheet* showSettings(QWidget* window);
tk::ui::Sheet* showAbout(QWidget* window);
tk::ui::Sheet* showWhatsNew(QWidget* window, tk::ui::Sheet* under = nullptr);
tk::ui::ReportSheet* showReport(QWidget* window, tk::ui::Sheet* under = nullptr);
/// `first` is the group of the page it was opened from.
tk::ui::ShortcutSheet* showShortcuts(QWidget* window, const QString& first = {}, tk::ui::Sheet* under = nullptr);
tk::ui::MoreAppsSheet* showMoreApps(QWidget* window, tk::ui::Sheet* under = nullptr);
tk::ui::Sheet* showCredits(QWidget* window, tk::ui::Sheet* under = nullptr);

} // namespace colorsmith::ui
