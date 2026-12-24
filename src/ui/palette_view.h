#pragma once

#include "core/palette.h"

#include <QLineEdit>
#include <QPointer>
#include <QWidget>


namespace colorsmith::ui {

/// The colors of a palette, as a list with their names and codes or as a grid of tiles. One Tab stop:
/// the arrows choose. It paints its rows, so a palette of any length costs what is seen of it. It
/// changes nothing itself: it tells what the user asked for.
class PaletteView : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(PaletteView)

public:
    struct Rights
    {
        bool names = false;  ///< its colors can be named, moved and removed
        bool order = false;  ///< dragging makes sense: all are shown, in their own order
        bool remove = false; ///< a color can be taken out
    };

    explicit PaletteView(QWidget* parent = nullptr);
    ~PaletteView() override;

    void setColors(const QList<core::PaletteColor>& colors, const QList<int>& places, Rights rights);
    void setList(bool list);
    [[nodiscard]] bool isList() const { return m_list; }
    /// A grid of small tiles without codes, for choosing a color elsewhere.
    void setCompact(bool compact);
    /// The place in the palette, or -1.
    [[nodiscard]] int chosen() const { return m_chosen; }
    /// `show` brings it into sight.
    void setChosen(int place, bool show = true);
    /// Edits the name in its row; the grid has no room for that and asks with renameAsked().
    void rename(int place);
    [[nodiscard]] QLineEdit* nameEditor() const { return m_editor; }

    /// Where a color is drawn, in this widget.
    [[nodiscard]] QRect boxOf(int place) const;
    [[nodiscard]] int placeAt(const QPoint& at) const;

    struct Column
    {
        QString title;
        int x = 0;
        int width = 0;
    };
    /// The columns of the list at the width it has now; the last one, of the buttons, has no title.
    [[nodiscard]] QList<Column> columns() const;

    [[nodiscard]] int heightForWidth(int width) const override;
    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

Q_SIGNALS:
    void chosenByUser(int place);
    /// A click, Enter or Space: the choice is made, not only passed over with the arrows.
    void activated(int place);
    void copyAsked(const QString& code);
    void copyInFormatAsked(int place);
    void menuAsked(int place, const QRect& under);
    void renameAsked(int place);
    void renamed(int place, const QString& name);
    void removeAsked(int place);
    void moveAsked(int from, int to);
    void columnsChanged();
    void showAsked(const QRect& box);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void changeEvent(QEvent* event) override;
    bool event(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    enum class Part
    {
        None,
        Grip,
        Color,
        Code,
        Copy,
        More,
    };
    struct Hit
    {
        int index = -1; ///< among those shown
        Part part = Part::None;
        int column = 0;
        QRect box;
        bool operator==(const Hit&) const = default;
    };
    enum class Room
    {
        Small,
        Middle,
        Wide,
    };

    [[nodiscard]] Room room() const;
    /// The width each column of codes needs for its longest one.
    [[nodiscard]] QList<int> columnNeeds() const;
    [[nodiscard]] int buttonsWidth() const;
    [[nodiscard]] int rowHeight() const;
    [[nodiscard]] int tileHeight() const;
    [[nodiscard]] int perRow(int width) const;
    [[nodiscard]] QRect boxAt(int index) const;
    [[nodiscard]] QRect nameBox(int index) const;
    [[nodiscard]] QRect buttonBox(int index, bool more) const;
    [[nodiscard]] QString codeIn(int index, int column) const;
    [[nodiscard]] Hit hitAt(const QPoint& at) const;
    [[nodiscard]] QString tipFor(const Hit& hit) const;
    [[nodiscard]] int dropIndexAt(const QPoint& at) const;
    void paintRow(QPainter* painter, int index) const;
    void paintTile(QPainter* painter, int index) const;
    void paintDrop(QPainter* painter) const;
    void chooseIndex(int index);
    void endDrag();
    void endRename(bool keep);
    void describe();
    void layoutAgain();

    QList<core::PaletteColor> m_colors;
    QList<QString> m_names;
    QList<int> m_places;
    Rights m_rights;
    bool m_list = true;
    bool m_compact = false;
    int m_chosen = -1;
    Hit m_hover;
    Hit m_pressed;
    QPoint m_pressedAt;
    int m_dragged = -1;
    int m_drop = -1;
    bool m_hand = false;
    QPointer<QLineEdit> m_editor;
    int m_editing = -1;
};

/// The headings over the list, which stay while it scrolls.
class PaletteHeader : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(PaletteHeader)

public:
    explicit PaletteHeader(PaletteView* view, QWidget* parent = nullptr);
    ~PaletteHeader() override;
    [[nodiscard]] QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    PaletteView* m_view;
};

} // namespace colorsmith::ui
