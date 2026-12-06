#include "ContainerFilesWindow.h"

#include "../appearance/AppKitModalWindow.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ContainerFilesPaint.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <utility>

namespace desktop {
namespace {
using sequence::Rect;

constexpr Rect bounds{0, 0, ContainerFilesWindow::width, ContainerFilesWindow::height};
constexpr Rect titleBounds{10, 9, 860, 17}, noticeBounds{95, 325, 462, 24}, sortBounds{680, 324, 106, 26};
constexpr std::array listFrames{Rect{92, 82, 182, 240}, Rect{348, 82, 182, 240}, Rect{604, 82, 184, 240}};
constexpr std::array buttonFrames{Rect{277, 164, 68, 26}, Rect{277, 190, 68, 28}, Rect{533, 164, 68, 26},
    Rect{533, 190, 68, 28}, Rect{562, 324, 62, 26}, Rect{380, 365, 43, 28}, Rect{439, 365, 61, 28}};
constexpr std::array listTitles{"Available Files in Project", "Embed Runtime", "Reference Runtime"};
constexpr std::array buttonTitles{"Add >", "< Remove", "Add >", "< Remove", "Reset", "OK", "Cancel"};
constexpr std::array spokenButtons{"Add to Embed Runtime", "Remove from Embed Runtime", "Add to Reference Runtime",
    "Remove from Reference Runtime", "Reset", "OK", "Cancel"};
constexpr std::array sortTitles{"Name", "Type", "Size"};

NSRect cocoa(Rect area) { return NSMakeRect(area.x, area.y, area.width, area.height); }

constexpr Rect captionBounds(std::size_t index) {
    const auto frame = listFrames[index];
    return {frame.x, frame.y - 22, frame.width, 22};
}
}

struct ContainerFilesWindow::Impl {
    Impl(std::string title, bool allowReferences, std::function<void()> selectionChanged,
         std::function<void(Action)> act, std::function<void(int)> sort)
        : title_(std::move(title)), allowReferences_(allowReferences), action_(std::move(act)), sortChanged_(std::move(sort)),
          surface_([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "Container Files display unavailable",
               .failureVariable = "PRODUCER_CONTAINER_FILES_SURFACE_FAILURE",
               .surfaceName = "Container Files form", .stackBelowSubviews = true}) {
        addClassicDialogLabel(root_, titleBounds, title_.c_str());
        for (std::size_t i = 0; i < lists_.size(); ++i) {
            auto* caption = addClassicDialogLabel(root_, captionBounds(i), listTitles[i]);
            caption.enabled = i != referenced || allowReferences_;
            auto style = ClassicChoiceList::Style{.label = listTitles[i], .rowHeight = 22,
                .row = {.selection = 0xff000080, .inset = 5, .highlightDisabled = true,
                        .selectedDisabledText = 0xff808080, .background = 0xfffafafa},
                .failureVariable = "PRODUCER_CONTAINER_LIST_SURFACE_FAILURE", .surfaceName = "Container file list",
                .unavailableStatus = "File list unavailable", .viewportColour = 0xffffffff,
                .multipleSelection = true, .framed = true, .classicScrollbar = true, .frameColour = 0xff808080};
            lists_[i] = std::make_unique<ClassicChoiceList>(std::move(style), [selectionChanged](int) {
                if (selectionChanged) selectionChanged();
            });
        }
        addClassicDialogLabel(root_, {626, 322, 52, 30}, "Sort By");
        noticeLabel_ = addClassicDialogLabel(root_, noticeBounds, "");
        for (std::size_t i = 0; i < buttons_.size(); ++i) {
            buttons_[i] = [ProducerClassicExactButton new];
            configure(buttons_[i], buttonFrames[i], buttonTitles[i], [this, i] {
                if (i >= accept) window_.finish(i == accept ? 1 : 0);
                else if (action_) action_(static_cast<Action>(i));
            });
            buttons_[i].accessibilityTitle = [NSString stringWithUTF8String:spokenButtons[i]];
        }
        sort_ = [ProducerClassicDialogChoice new];
        configure(sort_, sortBounds, "Sort By", [this] { openSort(false); });
        sort_->openOnMouseDown = [this] { openSort(true); };
        sort_->selectedCaption = [this] { return std::string(sortTitles[static_cast<std::size_t>(sortIndex_)]); };
    }

    ~Impl() {
        window_.close();
        [root_ release];
    }

    void configure(ProducerClassicDialogButton* button, Rect frame, const char* title, std::function<void()> action) {
        button.frame = cocoa(frame);
        button.title = [NSString stringWithUTF8String:title];
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->redraw = [this, frame] { surface_.invalidate(frame); };
        button->activate = std::move(action);
        [root_ addSubview:button];
        [button release];
    }

    bool show(void* owner, Rect placement, std::function<void(bool)> complete) {
        return window_.show(owner, title_.c_str(), width, height,
            [this](void* anchor) { return attach(static_cast<NSView*>(anchor)); },
            [this] { detach(); }, [complete = std::move(complete)](int result) {
                if (complete) complete(result == 1);
            }, AppKitModalCaption::custom, placement);
    }

    bool attach(NSView* anchor) {
        root_.frame = anchor.bounds;
        [anchor addSubview:root_];
        surface_.attach(root_, bounds);
        for (std::size_t i = 0; i < lists_.size(); ++i)
            if (!lists_[i]->attach(root_, listFrames[i])) return false;
        [static_cast<NSView*>(lists_[referenced]->nativeView()) setAccessibilityEnabled:allowReferences_];
        [root_.window makeFirstResponder:static_cast<NSView*>(lists_[available]->nativeView())];
        active_ = this;
        monitor_ = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        return true;
    }

    void detach() {
        if (active_ == this) active_ = nullptr;
        if (monitor_) [NSEvent removeMonitor:std::exchange(monitor_, nil)];
        popup_.close();
        [sort_ setChoiceExpanded:NO];
        for (auto& list : lists_) list->detach();
        surface_.detach();
        [root_ removeFromSuperview];
    }

    void setRows(Rows newRows, const Selection& selected) {
        rows_ = std::move(newRows);
        for (std::size_t i = 0; i < lists_.size(); ++i) {
            std::vector<ClassicPopupItem> items;
            std::vector<int> positions;
            for (const auto& row : rows_[i]) {
                if (std::ranges::find(selected[i], row.id) != selected[i].end())
                    positions.push_back(static_cast<int>(items.size()));
                items.push_back({0, row.label, 12, true});
            }
            lists_[i]->setItems(std::move(items), -1, false);
            lists_[i]->setSelectedRows(positions);
        }
    }

    Selection selection() const {
        Selection selected;
        for (std::size_t i = 0; i < lists_.size(); ++i)
            for (const auto row : lists_[i]->selectedRows())
                selected[i].push_back(rows_[i][static_cast<std::size_t>(row)].id);
        return selected;
    }

    void setAvailableActions(std::array<bool, 4> enabled) {
        for (std::size_t i = 0; i < enabled.size(); ++i)
            buttons_[i].enabled = enabled[i];
        surface_.invalidate(bounds);
    }

    void setNotice(std::string text) {
        notice_ = std::move(text);
        noticeLabel_.stringValue = [NSString stringWithUTF8String:notice_.c_str()];
        surface_.invalidate(noticeBounds);
    }

    void openSort(bool mouseDown) {
        if (popup_.visible()) return;
        std::vector<ClassicPopupItem> items;
        for (std::size_t i = 0; i < sortTitles.size(); ++i)
            items.push_back({static_cast<int>(i + 1), sortTitles[i], 12, true});
        ClassicPopupOptions options{sortBounds, 24, static_cast<int>(sortBounds.width), sortIndex_ + 1,
            0xff2d91e8, "PRODUCER_COMBO_POPUP_SURFACE_FAILURE", ClassicPopupStyle::compactMenu};
        options.embedWhenFits = true;
        options.accessibilityLabel = "Sort By";
        options.alignSelectionWithAnchor = true;
        options.openedOnMouseDown = mouseDown;
        [sort_ setChoiceExpanded:popup_.open(root_, options, std::move(items), [this](int result) {
            [sort_ setChoiceExpanded:NO];
            if (result > 0) setSort(result - 1);
            surface_.invalidate(sortBounds);
        })];
        surface_.invalidate(sortBounds);
    }

    void setSort(int index) {
        if (index < 0 || index >= static_cast<int>(sortTitles.size()) || sortIndex_ == index) return;
        sortIndex_ = index;
        if (sortChanged_) sortChanged_(sortIndex_);
        NSAccessibilityPostNotification(sort_, NSAccessibilityValueChangedNotification);
        surface_.invalidate(sortBounds);
    }

    void moveFocus(bool backwards) {
        auto* availableView = static_cast<NSView*>(lists_[available]->nativeView());
        auto* embeddedView = static_cast<NSView*>(lists_[embedded]->nativeView());
        auto* referenceView = static_cast<NSView*>(lists_[referenced]->nativeView());
        std::vector<NSView*> order{availableView, buttons_[addEmbed], buttons_[removeEmbed], embeddedView};
        if (allowReferences_) order.insert(order.end(), {buttons_[addReference], buttons_[removeReference], referenceView});
        order.insert(order.end(), {buttons_[reset], sort_, buttons_[accept], buttons_[cancel]});
        const auto count = static_cast<int>(order.size());
        const auto current = std::ranges::find(order, root_.window.firstResponder);
        const auto index = current == order.end() ? (backwards ? 0 : count - 1) : static_cast<int>(current - order.begin());
        for (int step = 1; step <= count; ++step) {
            auto* control = order[static_cast<std::size_t>((index + count + (backwards ? -step : step)) % count)];
            if ([root_.window makeFirstResponder:control]) return;
        }
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root_.window || popup_.visible()) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        const auto focus = root_.window.firstResponder;
        if (event.keyCode == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
            moveFocus(modifiers == NSEventModifierFlagShift);
        } else if (event.keyCode == 13 && modifiers == NSEventModifierFlagCommand) {
            window_.finish(0);
        } else if (modifiers != 0) {
            return event;
        } else if (event.keyCode == 53) {
            window_.finish(0);
        } else if (focus == sort_ && (event.keyCode == 36 || event.keyCode == 49 || event.keyCode == 76 || event.keyCode == 118)) {
            openSort(false);
        } else if (focus == sort_ && (event.keyCode >= 123 && event.keyCode <= 126)) {
            setSort(sortIndex_ + (event.keyCode == 124 || event.keyCode == 125 ? 1 : -1));
        } else if (event.keyCode == 36 || event.keyCode == 76) {
            window_.finish(focus == buttons_[cancel] ? 0 : 1);
        } else {
            return event;
        }
        return nil;
    }

    void paint(sequence::Painter& painter) const {
        constexpr std::array background{Rect{1, 1, width - 2, height - 2}};
        ContainerFilesFace face{bounds, background, {titleBounds, title_}, {}, {noticeBounds, notice_, 0xff821111}, {}};
        for (std::size_t i = 0; i < listTitles.size(); ++i) {
            const auto area = captionBounds(i);
            face.labels[i] = {{area.x + 5, area.y, area.width - 10, area.height}, listTitles[i],
                i == referenced && !allowReferences_ ? 0xff808080u : 0xff000000u};
        }
        face.labels.back() = {{631, 322, 42, 30}, "Sort By"};
        for (std::size_t i = 0; i < buttons_.size(); ++i) {
            const auto* control = buttons_[i];
            face.buttons[i] = {buttonFrames[i], {buttonTitles[i], 12, control.enabled == YES,
                i < accept && control->hovered, control->pressed == YES, false, root_.window.firstResponder == control}};
        }
        paintContainerFilesFace(painter, face);
        const ClassicComboState sortState{.caption = sortTitles[static_cast<std::size_t>(sortIndex_)],
            .textHeight = 15, .focused = root_.window.firstResponder == sort_, .popupOpen = popup_.visible(),
            .highlightFocusedValue = false, .textInset = 4};
        paintClassicCombo(painter, sortBounds, sortState);
    }

    static Impl* active_;
    std::string title_, notice_;
    bool allowReferences_;
    std::function<void(Action)> action_;
    std::function<void(int)> sortChanged_;
    ProducerClassicDialogView* root_ = [ProducerClassicDialogView new];
    NSTextField* noticeLabel_ = nil;
    ProducerClassicDialogChoice* sort_ = nil;
    std::array<ProducerClassicDialogButton*, actionCount> buttons_{};
    std::array<std::unique_ptr<ClassicChoiceList>, listCount> lists_;
    Rows rows_;
    int sortIndex_ = 0;
    id monitor_ = nil;
    ClassicChoicePopup popup_;
    sequence::View surface_;
    AppKitModalWindow window_;
};

ContainerFilesWindow::Impl* ContainerFilesWindow::Impl::active_ = nullptr;

ContainerFilesWindow::ContainerFilesWindow(std::string title, bool allowReferences,
        std::function<void()> selectionChanged, std::function<void(Action)> action, std::function<void(int)> changeSort)
    : impl_(std::make_unique<Impl>(std::move(title), allowReferences, std::move(selectionChanged), std::move(action), std::move(changeSort))) {}

ContainerFilesWindow::~ContainerFilesWindow() = default;
bool ContainerFilesWindow::show(void* owner, sequence::Rect placement, std::function<void(bool)> complete) {
    return impl_->show(owner, placement, std::move(complete));
}
void ContainerFilesWindow::setRows(Rows rows, const Selection& selection) { impl_->setRows(std::move(rows), selection); }
ContainerFilesWindow::Selection ContainerFilesWindow::selection() const { return impl_->selection(); }
void ContainerFilesWindow::setAvailableActions(std::array<bool, 4> enabled) { impl_->setAvailableActions(enabled); }
void ContainerFilesWindow::setNotice(std::string value) { impl_->setNotice(std::move(value)); }
bool ContainerFilesWindow::snapshotActive(const char* path, bool sortPopup) {
    const auto* active = Impl::active_;
    return active && active->window_.visible() && (sortPopup ? active->popup_.writePNG(path)
        : snapshotClassicDialogView(active->root_, path));
}

}
