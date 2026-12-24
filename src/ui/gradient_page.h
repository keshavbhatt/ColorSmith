#pragma once

#include "core/gradient.h"
#include "ui/tool_host.h"

#include <QWidget>

class QBoxLayout;
class QMenu;
class QPushButton;
class QScrollArea;
class QVBoxLayout;

namespace tk::ui {
class Card;
class Field;
class Pane;
class SegmentBox;
class StatusLine;
} // namespace tk::ui

namespace colorsmith::ui {

/// The gradient's stops on a bar: drag to move, double-click to add, Delete to remove.
class StopsBar : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(StopsBar)

public:
    explicit StopsBar(QWidget* parent = nullptr);
    ~StopsBar() override;

    void setGradient(const core::Gradient& gradient, int chosen);
    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;
    [[nodiscard]] QRect handleBox(int stop) const;

Q_SIGNALS:
    void chosen(int stop);
    void moved(int stop, int at);
    void addAsked(int at);
    void removeAsked();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    bool event(QEvent* event) override;

private:
    [[nodiscard]] QRect bar() const;
    [[nodiscard]] int stopAt(const QPoint& at) const;
    [[nodiscard]] int placeOf(int x) const;
    void describe();

    core::Gradient m_gradient;
    int m_chosen = 0;
    bool m_dragging = false;
    int m_grab = 0;
};

/// The gradient itself, over checks where it is see-through.
class GradientView : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(GradientView)

public:
    explicit GradientView(QWidget* parent = nullptr);
    ~GradientView() override;

    void setGradient(const core::Gradient& gradient);
    void setCorner(int corner);
    /// A button in its upper corner.
    void setOverlay(QPushButton* button);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    bool event(QEvent* event) override;

private:
    void place();

    core::Gradient m_gradient;
    int m_corner;
    QPushButton* m_overlay = nullptr;
};

class GradientPage : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(GradientPage)

public:
    explicit GradientPage(const ToolHost& host, QWidget* parent = nullptr);
    ~GradientPage() override;

    [[nodiscard]] const core::Gradient& gradient() const { return m_gradient; }
    void setGradient(const core::Gradient& gradient);
    [[nodiscard]] int chosenStop() const { return m_chosen; }
    void setSmall(bool small);

    void copyCss();
    void copySvg();
    void saveSvg();
    void saveImage();
    void makeRandom();
    void pickStop();
    [[nodiscard]] QMenu* outMenu();

Q_SIGNALS:
    void fullScreenAsked();

private:
    void show();
    void choose(int stop);
    void removeChosen();
    void addStop(int at);
    void writeImage(const QSize& size);
    void saved(const QString& path);
    void notSaved(const QString& folder, std::function<void()> again);

    ToolHost m_host;
    core::Gradient m_gradient;
    int m_chosen = 0;
    bool m_small = false;

    QScrollArea* m_scroll;
    QVBoxLayout* m_column;
    StopsBar* m_bar;
    GradientView* m_view;
    tk::ui::Card* m_panelCard;
    QWidget* m_panel;
    ColorField* m_color;
    QPushButton* m_pick;
    NumberBox* m_place;
    QPushButton* m_remove;
    tk::ui::StatusLine* m_least;
    tk::ui::SegmentBox* m_kind;
    NumberBox* m_rotation;
    QWidget* m_rotationField;
    tk::ui::Pane* m_side;
    QScrollArea* m_sideScroll;
    QVBoxLayout* m_sideColumn;
    tk::ui::Pane* m_foot;
    QPushButton* m_more;
};

} // namespace colorsmith::ui
