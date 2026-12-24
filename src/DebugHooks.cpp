#include "../include/DebugHooks.h"
#include "../include/ContrastChecker.h"
#include "../include/GradientMaker.h"
#include "../include/ShortcutsDialog.h"

#include <QApplication>
#include <QComboBox>
#include <QIcon>
#include <QPalette>
#include <QPixmap>
#include <QTimer>

namespace {
void fillGradient(GradientMaker *dialog, const QVector<GradientStop> &stops, int selected) {
  auto *slider = dialog->findChild<GradientSlider *>();
  slider->setStops(stops);
  slider->setSelectedStop(selected);
  QMetaObject::invokeMethod(dialog, "onStopAdded", Q_ARG(int, selected),
                            Q_ARG(double, stops[selected].position));
}

QPalette darkPalette() {
  QPalette p(QColor("#292c30"), QColor("#202326"));
  p.setColor(QPalette::Base, QColor("#141618"));
  p.setColor(QPalette::AlternateBase, QColor("#1d1f22"));
  p.setColor(QPalette::Highlight, QColor("#3daee9"));
  p.setColor(QPalette::Accent, QColor("#3daee9"));
  p.setColor(QPalette::HighlightedText, QColor("#fcfcfc"));
  for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
    p.setColor(QPalette::Disabled, role, QColor("#6e7175"));
  return p;
}
} // namespace

void DebugHooks::prepare() {
  if (qEnvironmentVariableIsSet("COLORSMITH_DEBUG_DARK"))
    QApplication::setPalette(darkPalette());
  if (qEnvironmentVariableIsSet("COLORSMITH_DEBUG_ICONS"))
    QIcon::setThemeName(qEnvironmentVariable("COLORSMITH_DEBUG_ICONS"));
}

void DebugHooks::run(QWidget *mainWindow) {
  const QString open = qEnvironmentVariable("COLORSMITH_DEBUG_OPEN", "main");
  const QString grab = qEnvironmentVariable("COLORSMITH_DEBUG_GRAB");

  QWidget *window = mainWindow;
  if (open == "gradient" || open == "radial") {
    auto *dialog = new GradientMaker(mainWindow);
    if (open == "radial") {
      dialog->findChild<QComboBox *>()->setCurrentIndex(1);
      fillGradient(dialog, {{QColor("#fff3b0"), 0.0}, {QColor("#ff9e2c"), 0.35}, {QColor("#e0407b"), 0.7}, {QColor("#3b1c71"), 1.0}}, 2);
    } else {
      fillGradient(dialog, {{QColor("#5b2be0"), 0.05}, {QColor("#e0407b"), 0.5}, {QColor("#ff9e2c"), 0.95}}, 1);
    }
    window = dialog;
  } else if (open == "contrast") {
    auto *dialog = new ContrastChecker(mainWindow);
    dialog->setTextColor(QColor("#ffd166"));
    dialog->setBackgroundColor(QColor("#1f2a52"));
    window = dialog;
  } else if (open == "shortcuts") {
    window = new ShortcutsDialog(mainWindow);
  }

  const QStringList size = qEnvironmentVariable("COLORSMITH_DEBUG_SIZE").split('x');
  if (size.size() == 2)
    window->resize(size[0].toInt(), size[1].toInt());
  window->show();

  if (!grab.isEmpty()) {
    QTimer::singleShot(700, window, [window, grab]() {
      QCoreApplication::exit(window->grab().save(grab) ? 0 : 1);
    });
  }
}
