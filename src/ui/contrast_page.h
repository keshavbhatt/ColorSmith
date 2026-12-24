#pragma once

#include "ui/tool_host.h"

#include <QWidget>

class QGridLayout;
class QLabel;
class QPushButton;
class QScrollArea;

namespace tk::ui {
class Badge;
class Card;
} // namespace tk::ui

namespace colorsmith::ui {

/// How well a text reads on a background, by the WCAG 2 levels.
class ContrastPage : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(ContrastPage)

public:
    explicit ContrastPage(const ToolHost& host, QWidget* parent = nullptr);
    ~ContrastPage() override;

    void setTextColor(const QColor& color);
    void setBackgroundColor(const QColor& color);
    [[nodiscard]] QColor textColor() const { return m_text.color; }
    [[nodiscard]] QColor backgroundColor() const { return m_background.color; }
    void setSmall(bool small);
    void swap();

private:
    struct Side
    {
        QColor color;
        int hue = 0;
        int saturation = 0;
        tk::ui::Card* card = nullptr;
        ColorField* field = nullptr;
        QPushButton* pick = nullptr;
        ChannelRow* hueRow = nullptr;
        ChannelRow* saturationRow = nullptr;
        ChannelRow* lightnessRow = nullptr;
    };
    void build(Side& side, const QString& title, const QString& example, const QString& pickTip);
    void set(Side& side, const QColor& color, bool fromSliders, bool fromField);
    void showResult();

    class Sample;

    ToolHost m_host;
    Side m_text;
    Side m_background;
    QScrollArea* m_scroll;
    QGridLayout* m_grid;
    QWidget* m_sides;
    tk::ui::Card* m_result;
    QLabel* m_ratio;
    QLabel* m_words;
    Sample* m_sample;
    QList<tk::ui::Badge*> m_levels;
};

} // namespace colorsmith::ui
