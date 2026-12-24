#pragma once

#include "ui/tool_host.h"

#include <QMainWindow>
#include <QPointer>

class QAction;
class QMenu;
class QScrollArea;
class QStackedWidget;
class QTimer;
class QVBoxLayout;

namespace tk::ui {
class IconTile;
class ToolBar;
} // namespace tk::ui

namespace colorsmith {
class ScreenPicker;
}

namespace colorsmith::ui {

class ContrastPage;
class GradientPage;
class GradientView;
class Mixer;
class PaletteCard;
class StillPicker;

/// The bar between the sliders and the palette. Dragged down it gives the sliders room, dragged up
/// past what they need it folds them, and down again it brings them back.
class Divider : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(Divider)

public:
    explicit Divider(QWidget* parent = nullptr);
    ~Divider() override;
    [[nodiscard]] QSize sizeHint() const override;

Q_SIGNALS:
    void started();
    /// How far from where it was taken, in px.
    void dragged(int by);
    void ended();
    void nudged(int by);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    int m_from = 0;
    bool m_held = false;
    bool m_hover = false;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(MainWindow)

public:
    enum class Page
    {
        Home,
        Gradient,
        Contrast,
        FullScreen,
    };

    MainWindow(core::PaletteStore* store, core::Settings* settings, QWidget* parent = nullptr);
    ~MainWindow() override;

    [[nodiscard]] Page page() const;
    void open(Page page);
    void back();
    void setFolded(bool folded);

    [[nodiscard]] Mixer* mixer() const { return m_mixer; }
    [[nodiscard]] PaletteCard* palette() const { return m_palette; }
    [[nodiscard]] GradientPage* gradientPage() const { return m_gradient; }
    [[nodiscard]] ContrastPage* contrastPage() const { return m_contrast; }
    [[nodiscard]] ScreenPicker* picker() const { return m_picker; }
    [[nodiscard]] StillPicker* stillPicker() const { return m_stillPicker; }
    /// Whether to pick from a still picture of the screens instead of asking the desktop, as on Windows.
    void setPicksItself(bool itself) { m_picksItself = itself; }
    [[nodiscard]] QMenu* mainMenu();
    void openMainMenu();

    void pickColor();
    void randomColor();
    void copy();
    /// Once after an update: what it brought.
    void showNewsOnce();
    void saveState();

protected:
    void resizeEvent(QResizeEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    void changeEvent(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    struct Tool
    {
        QWidget* page = nullptr;
        FoldingButton* back = nullptr;
        QToolButton* menu = nullptr;
    };
    [[nodiscard]] QWidget* buildHome();
    [[nodiscard]] Tool buildTool(const QString& title, QWidget* content);
    void buildActions();
    QAction* shortcut(const QKeySequence& key, std::function<void()> run);
    void arrange();
    [[nodiscard]] bool hasSheet() const;
    void pick(QAbstractButton* button, std::function<void(const QColor&)> use);
    void endPick();
    void enterFullScreen();
    void leaveFullScreen();
    void storeFolded();

    core::PaletteStore* m_store;
    core::Settings* m_settings;
    ScreenPicker* m_picker;
    StillPicker* m_stillPicker;
#ifdef Q_OS_WIN
    bool m_picksItself = true;
#else
    bool m_picksItself = false;
#endif
    ToolHost m_host;
    QTimer* m_pickLimit;
    QPointer<QAbstractButton> m_pickButton;
    std::function<void(const QColor&)> m_pickUse;

    QStackedWidget* m_pages;
    QScrollArea* m_homeScroll = nullptr;
    QVBoxLayout* m_homeColumn = nullptr;
    QWidget* m_brand = nullptr;
    tk::ui::IconTile* m_mark = nullptr;
    QWidget* m_menuSide = nullptr;
    QToolButton* m_homeMenu = nullptr;
    QPushButton* m_pick = nullptr;
    QList<FoldingButton*> m_tools;
    Mixer* m_mixer = nullptr;
    Divider* m_divider = nullptr;
    PaletteCard* m_palette = nullptr;
    GradientPage* m_gradient = nullptr;
    ContrastPage* m_contrast = nullptr;
    GradientView* m_full = nullptr;
    Tool m_gradientTool;
    Tool m_contrastTool;
    Qt::WindowStates m_before;
    int m_extraBefore = 0;
    bool m_foldedBefore = false;
    QColor m_contrastFrom;
};

} // namespace colorsmith::ui
