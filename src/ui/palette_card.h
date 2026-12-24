#pragma once

#include "core/palette.h"

#include <tk/ui/surfaces.h>
#include <tk/ui/text.h>

#include <QColor>

#include <functional>

class QComboBox;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QMenu;
class QScrollArea;
class QToolButton;
class QVBoxLayout;

namespace tk::ui {
class SegmentBox;
}

namespace colorsmith::core {
class PaletteStore;
}

namespace colorsmith::ui {

class FoldingButton;
class PaletteHeader;
class PaletteView;

/// The palettes: choosing one, its colors as a list or a grid, and everything done to them.
class PaletteCard : public tk::ui::Card
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(PaletteCard)

public:
    explicit PaletteCard(core::PaletteStore* store, QWidget* parent = nullptr);
    ~PaletteCard() override;

    // The colors scroll inside, so the card asks only for the least it needs. By its layout's own
    // wish the page around it would scroll as well.
    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] bool hasHeightForWidth() const override { return false; }

    /// What Add color adds, and the format Copy copies in.
    void setCurrentColor(const QColor& color);
    void setFormat(const QString& id) { m_format = id; }

    void setList(bool list);
    [[nodiscard]] bool isList() const;
    /// Shows whether the sliders above are folded away.
    void setFolded(bool folded);
    /// `width` is the window's, in px at the base text size.
    void setRoom(int width);

    void find();
    [[nodiscard]] PaletteView* view() const { return m_view; }
    [[nodiscard]] QMenu* paletteMenu();
    [[nodiscard]] QMenu* colorMenu(int place);
    [[nodiscard]] QToolButton* moreButton() const { return m_more; }
    [[nodiscard]] QLineEdit* searchEdit() const { return m_search; }

    /// The same as after a file was chosen in New from file and New from image.
    void openPaletteFile(const QString& path);
    void openImage(const QString& path);

Q_SIGNALS:
    void colorChosen(const QColor& color);
    void listChanged(bool list);
    void foldAsked();

private:
    enum class Shown
    {
        Colors,
        Empty,
        NoneFound,
    };
    void fillPalettes();
    void refresh();
    /// Marks the first color that is the current one.
    void markCurrent();
    void arrange();
    void say(const QString& text, const QString& action = {}, std::function<void()> onAction = {},
             tk::ui::State state = tk::ui::State::Success);
    void copy(const QString& text, const QString& said);

    void addCurrent();
    void removeColor(int place);
    void moveColor(int from, int to);
    void nameColor(int place, const QString& name);
    void askColorName(int place);
    void addToAnother(int place);
    void newPalette();
    void renamePalette();
    void saveToFile();
    void clearColors();
    void deletePalette();
    void openMenu(QMenu* menu, const QWidget* under, const QRect& box, bool atEnd);
    [[nodiscard]] QString askImageFile();

    core::PaletteStore* m_store;
    QColor m_current;
    QString m_format;
    QString m_shownId;
    core::Order m_order = core::Order::Own;
    bool m_small = false;
    bool m_narrow = false;
    bool m_searching = false;

    QComboBox* m_palettes;
    QLabel* m_count;
    QLineEdit* m_search;
    QToolButton* m_searchButton;
    tk::ui::SegmentBox* m_views;
    QToolButton* m_remove;
    FoldingButton* m_add;
    QToolButton* m_more;
    QToolButton* m_fold;
    QHBoxLayout* m_first;
    QHBoxLayout* m_second;
    QVBoxLayout* m_room;
    tk::ui::StatusLine* m_fixed;
    PaletteView* m_view;
    PaletteHeader* m_header;
    QScrollArea* m_scroll;
    QWidget* m_empty;
    QLabel* m_emptyTitle;
    tk::ui::Paragraph* m_emptyText;
    QWidget* m_clear;
};

} // namespace colorsmith::ui
