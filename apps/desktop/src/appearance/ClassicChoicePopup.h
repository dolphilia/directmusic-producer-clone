#pragma once

#include "BeatDivisionPaint.h"
#include "ChoiceListPaint.h"
#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace desktop {

struct ClassicPopupItem {
    int id;
    std::string caption;
    float textHeight;
    bool enabled;
    std::optional<BeatDivision> beatDivision = std::nullopt;
    bool ellipsize = false;
    std::optional<float> faceTextHeight = std::nullopt;
    bool separator = false;
    std::string shortcut{};
    bool heading = false;
    bool checked = false;
    std::vector<ClassicPopupItem> submenu{};
    int submenuWidth = 0;
    std::string icon{};
};

enum class ClassicPopupStyle { combo, compactMenu, standardMenu, list, compactList, compactListInsetFocus };

struct ClassicMenuBarNavigation {
    std::function<bool(sequence::Point, bool pressed)> pointer;
    std::function<void(int direction)> next;
};

struct ClassicPopupOptions {
    sequence::Rect anchor;
    int rowHeight;
    int minimumWidth;
    int selectedId;
    std::uint32_t selectionColour;
    const char* failureVariable = nullptr;
    ClassicPopupStyle style = ClassicPopupStyle::combo;
    int maximumVisibleRows = 0;
    std::function<bool()> canActivate{};
    bool alignSelectedAtTop = false;
    bool showScrollbarArrows = true;
    bool embedWhenFits = false;
    bool commitOnSelectionChange = false;
    int emptyListHeight = 0;
    bool keepSelectionOnEscape = false;
    int sideBorder = 0;
    std::string accessibilityLabel{};
    bool alignSelectionWithAnchor = false;
    bool preferOwnerPlacement = false;
    bool clipAlignedMenuAtScreenBottom = false;
    std::function<void(int)> onHome{};
    int trailingInset = 0;
    bool compactScrollbar = false;
    std::function<void(int)> onSelectionChange{};
    bool openedOnMouseDown = false;
    const char* surfaceName = "Classic combo menu";
    std::string checkedTitle = "On";
    bool submenuChevron = false;
    float shortcutTextHeight = 12;
    int menuPadding = 2;
    int submenuPadding = 2;
    bool muteParentHighlight = false;
    bool escapeClosesMenu = false;
    ClassicMenuBarNavigation menuBarNavigation{};
    bool retainedMenu = false;
    bool bridgeMenuAccessibility = false;
};

class ClassicChoicePopup {
public:
    ClassicChoicePopup();
    ~ClassicChoicePopup();
    ClassicChoicePopup(const ClassicChoicePopup&) = delete;
    ClassicChoicePopup& operator=(const ClassicChoicePopup&) = delete;

    bool open(void* parentView, ClassicPopupOptions, std::vector<ClassicPopupItem>, std::function<void(int)> onClose);
    bool visible() const;
    bool embedded() const;
    bool writePNG(const char* path) const;
    void* accessibilityFocusedItem() const;
    void close();
    static void dismissOpenMenus();

private:
    friend class ClassicChoiceList;
    struct Window;
    std::unique_ptr<Window> window;
};

class ClassicChoiceList {
public:
    struct Shortcut {
        unsigned code;
        bool shift, control, option, command;
    };

    struct AccessibleCell {
        sequence::Rect bounds;
        std::string text;
        std::optional<bool> checked{};
        std::function<void()> activate{};
    };

    struct RowDrag {
        enum class Phase { begin, move, end };
        Phase phase;
        int row;
        sequence::Point pointer;
        sequence::Rect rowBounds;
        sequence::Point origin;
    };

    struct Style {
        std::string label;
        int rowHeight;
        ChoiceListStyle row;
        const char* failureVariable;
        const char* surfaceName;
        const char* unavailableStatus;
        std::string unavailableTooltip{};
        std::optional<std::uint32_t> viewportColour{};
        bool tooltipsForRows = false;
        bool multipleSelection = false;
        bool framed = false;
        bool compactScrollbar = false;
        const char* scrollbarLabel = nullptr;
        bool reversibleKeyboardRange = false;
        std::function<void(int)> onDoubleClick{};
        std::function<void(sequence::Painter&, sequence::Rect, int, bool)> paintRow{};
        std::function<std::vector<AccessibleCell>(int, sequence::Rect)> accessibleCells{};
        bool singleSelectionKeyboard = false;
        bool classicScrollbar = false;
        std::optional<std::uint32_t> frameColour{};
        std::function<void(int)> onActivate{};
        bool showScrollbar = true;
        int frameInset = 1;
        bool documentKeyLoop = false;
        std::function<bool(Shortcut)> onShortcut{};
        std::function<void(int, sequence::Point)> onContextMenu{};
        std::function<void(int, sequence::Point)> onRowClick{};
        bool contextMenuOnBackground = false;
        std::function<void(int)> onScroll{};
        bool activateOnSingleClick = true;
        std::function<void(const RowDrag&)> onRowDrag{};
        std::string availableTooltip{};
        std::function<bool(float x, float y, bool shift)> onWheel{};
        bool retainedRows = false;
    };

    ClassicChoiceList(Style, std::function<void(int)> onSelection);
    ~ClassicChoiceList();
    bool attach(void* parentView, sequence::Rect frame);
    void setFrame(sequence::Rect frame);
    void setContentClip(std::optional<sequence::Rect>);
    void detach();
    void setItems(std::vector<ClassicPopupItem>, int selectedRow, bool revealSelection = true);
    void setSelectedRow(int, bool revealSelection = false);
    void setSelectedRows(const std::vector<int>&, bool revealSelection = true);
    void refreshPresentation();
    void setScrollOffset(int);
    void scrollToEnd();
    void focus();
    bool hasKeyboardFocus() const;
    bool handleKey(unsigned keyCode);
    int selectedRow() const;
    std::vector<int> selectedRows() const;
    void* nativeView() const;

private:
    std::unique_ptr<ClassicChoicePopup::Window> window;
};

}
