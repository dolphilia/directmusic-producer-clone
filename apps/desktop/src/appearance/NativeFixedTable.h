#pragma once

#include "AppKitHorizontalScrollbar.h"
#include "AppKitTableHeaderInput.h"
#include "ClassicContextMenu.h"
#include "TableColumns.h"
#include "../sequence/SequenceView.h"

namespace desktop {

class NativeFixedTable final {
public:
    using Column = TableColumns::Column;

    struct Presentation {
        int rowHeight;
        int headerHeight;
        int inset = 0;
        std::optional<int> reservedColumnSpace;
        bool fillRowToViewport = false;
        std::uint32_t background = 0xffffffff;
        std::uint32_t rowBackground = 0xffffffff;
        std::uint32_t selection = 0xff0066b8;
        const char* rowSurface;
        const char* rowFailure;
        const char* rowUnavailable = "Unavailable";
        const char* headerSurface;
        const char* headerFailure;
        float (*textHeight)(const juce::String&) = nullptr;
        std::function<void(sequence::Painter&, sequence::Rect)> paintHeaderBackground;
        std::function<void(sequence::Painter&, sequence::Rect, const juce::String&, bool hovered, bool pressed)> paintHeaderCell;
        std::function<void(sequence::Painter&, sequence::Rect, int, bool)> paintRow;
        std::function<void(sequence::Painter&, sequence::Rect, int, int)> paintCell;
    };

    struct HeaderMenu {
        const char* surface;
        const char* failure;
        std::function<std::vector<ClassicContextMenu::Item>(int)> items;
    };

    struct RowInput {
        std::function<void(int, sequence::Point)> contextMenu;
        std::function<void(int row, int column, sequence::Point screen, bool context, bool doubleClick)> cellClick{};
        std::function<void(int row, int column, ClassicChoiceList::AccessibleCell&)> cellAccessibility{};
        std::function<bool(ClassicChoiceList::Shortcut)> cellShortcut{};
    };

    NativeFixedTable(std::vector<Column>, Presentation, std::function<juce::String(int, int)> cellTitle,
                     std::optional<HeaderMenu> = {});
    ~NativeFixedTable();

    void setTableTitle(const juce::String& title) { title_ = title.toStdString(); }
    void setRowInput(RowInput);
    void present(void* host, sequence::Rect frame = {}, sequence::Rect clip = {});
    void repaintCells();
    void setRowCount(int);
    void updateRows();
    void* rowsView() const;
    bool focusRows();
    int getSelectedRow() const { return selection_; }
    bool isRowSelected(int row) const { return row == selection_; }
    void deselectAllRows() { selectRow(-1); }
    void selectRow(int row);
    void scrollToEnsureRowIsOnscreen(int row);
    void revealColumn(int column);
    int horizontalOffset() const { return offsetX_; }
    sequence::Rect bodyBounds() const { return body_; }
    sequence::Rect columnBounds(int) const;

    std::function<juce::String(int)> rowTitle;
    std::function<void(int)> onActivate;
    std::function<void(int)> onSelectionChanged;

private:
    class Header;
    void layout(bool fitColumns = true);
    void place();
    void resizeColumn(int, int);
    void scrollTo(int x, int y);
    bool scrollWheel(float x, float y, bool shift);
    void revealRow(int, bool ensureVisible);
    int columnAt(float) const;
    void paintRow(sequence::Painter&, sequence::Rect, int, bool) const;
    std::vector<ClassicChoiceList::AccessibleCell> cells(int row, sequence::Rect) const;

    TableColumns columns_;
    const Presentation style_;
    const std::function<juce::String(int, int)> cellTitle_;
    std::string title_;
    std::unique_ptr<Header> header_;
    std::unique_ptr<ClassicChoiceList> rows_;
    std::unique_ptr<AppKitHorizontalScrollbar> horizontal_;
    std::unique_ptr<AppKitVerticalScrollbar> vertical_;
    RowInput input_;
    void* host_ = nullptr;
    void* rowsHost_ = nullptr;
    sequence::Rect frame_, clip_, body_, headerBounds_, rowsFrame_;
    int contentWidth_ = 0, count_ = 0, selection_ = -1;
    int offsetX_ = 0, offsetY_ = 0, clickedColumn_ = -1;
    bool showHorizontal_ = false, showVertical_ = false;
};

} // namespace desktop
