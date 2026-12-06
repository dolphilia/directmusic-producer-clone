#include "NativeHelpTopicList.h"

#include "ClassicChoicePopup.h"
#include "ClassicDialogControls_mac.h"
#include "ClassicTextInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <optional>
#include <utility>

namespace desktop {
namespace {
using ListRect = sequence::Rect;
constexpr std::uint32_t background = 0xfff2f3f5, caption = 0xff202733, selection = 0xff1459a0;

std::string queryTitle(bool japanese, bool search) {
    if (search) return japanese ? "ヘルプを検索" : "Search help";
    return japanese ? "索引を絞り込む" : "Filter help index";
}

std::string listTitle(bool japanese, bool search) {
    if (search) return japanese ? "検索結果" : "Search results";
    return japanese ? "ヘルプの索引" : "Help index";
}

ClassicTextInput::Style queryStyle(const std::string& title) {
    return {.placeholder = title, .size = 14, .ink = caption, .selection = selection, .selectionInk = 0xffffffff,
            .textInset = {3, 4}, .outlineColour = 0xff929c9d};
}
}

struct NativeHelpTopicList::Impl {
    Impl(bool japanese, bool searchBody, Actions actions)
        : actions_(std::move(actions)), noResults_(japanese ? "該当する記事がありません。" : "No matching topics."),
          background_([](auto& painter) { painter.fill(painter.dirty(), background); }, {.stackBelowSubviews = true}),
          list_({.label = listTitle(japanese, searchBody), .rowHeight = 25,
                 .row = {.selection = selection, .inset = 6, .background = background},
                 .failureVariable = "PRODUCER_HELP_RESULTS_SURFACE_FAILURE", .surfaceName = "Help index and search results",
                 .unavailableStatus = {}, .viewportColour = background,
                 .paintRow = [this](auto& painter, ListRect box, int index, bool selected) {
                     const auto& title = matches_[static_cast<std::size_t>(index)].title;
                     if (selected) painter.fill(box, selection);
                     painter.text({box.x + 6, box.y, std::max(0.0f, box.width - 10), box.height},
                                  title, sequence::Font::caption, 13, selected ? 0xffffffff : caption);
                 }, .singleSelectionKeyboard = true, .classicScrollbar = true,
                 .onActivate = [this](int index) { open(index); }}, {}),
          queryField_(queryTitle(japanese, searchBody), {}, inputActions(), queryStyle(queryTitle(japanese, searchBody))),
          emptyFace_([this](auto& painter) {
              painter.text({2, 0, listBounds_.width - 12, 28}, noResults_, sequence::Font::caption, 15, caption);
          }) {
        root_ = [ProducerClassicDialogView new];
        inputAnchor_ = [ProducerClassicDialogView new];
        [root_ addSubview:inputAnchor_];
        [inputAnchor_ release];
        emptyLabel_ = addClassicDialogLabel(root_, {}, noResults_.c_str());
        emptyLabel_.hidden = YES;
        update({});
    }

    ~Impl() {
        detach();
        [root_ release];
    }

    void attach(NSView* parent, ListRect frame) {
        if (!parent || frame.empty()) return detach();
        const auto y = parent.isFlipped ? frame.y : parent.bounds.size.height - frame.bottom();
        const auto placed = NSMakeRect(frame.x, y, frame.width, frame.height);
        const auto parentChanged = root_.superview != parent;
        if (!parentChanged && NSEqualRects(root_.frame, placed)) return;
        if (parentChanged) {
            detach();
            [parent addSubview:root_];
            keyMonitor_ = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown handler:^NSEvent*(NSEvent* event) {
                return key(event);
            }];
        }
        root_.frame = placed;
        const ListRect bounds{0, 0, frame.width, frame.height};
        inputAnchor_.frame = root_.bounds;
        queryField_.attach(inputAnchor_, {6, 6, std::max(1.0f, bounds.width - 12), 25});
        listBounds_ = {6, 36, std::max(1.0f, bounds.width - 12), std::max(1.0f, bounds.height - 42)};
        if (list_.nativeView()) list_.setFrame(listBounds_);
        else list_.attach(root_, listBounds_);
        emptyLabel_.frame = NSMakeRect(listBounds_.x + 4, listBounds_.y, listBounds_.width - 8, 28);
        background_.attach(root_, bounds);
        refresh();
    }

    void detach() {
        if (keyMonitor_) {
            [NSEvent removeMonitor:keyMonitor_];
            keyMonitor_ = nil;
        }
        queryField_.detach(false);
        list_.detach();
        emptyFace_.detach();
        background_.detach();
        [root_ removeFromSuperview];
    }

    void focusQuery() { queryField_.focus(); }

private:
    ClassicTextInput::Actions inputActions() {
        return {
            .submit = [this](std::string value) { update(std::move(value)); open(list_.selectedRow()); },
            .cancel = [this](bool) { focusBeyond(true); },
            .change = [this](std::string value) { update(std::move(value)); },
            .tab = [this](bool backwards) {
                if (backwards) focusBeyond(true);
                else [root_.window makeFirstResponder:static_cast<NSView*>(list_.nativeView())];
            }
        };
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root_.window) return event;
        const auto listFocused = root_.window.firstResponder == list_.nativeView();
        if (!listFocused && !queryField_.focused()) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagShift | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagCommand);
        if (modifiers == NSEventModifierFlagCommand) {
            if (event.keyCode == 13 && actions_.close) { auto action = actions_.close; action(); return nil; }
            if (event.keyCode == 35 && actions_.print) { auto action = actions_.print; action(); return nil; }
        }
        if (!listFocused || event.keyCode != 48) return event;
        if (modifiers == NSEventModifierFlagShift) focusQuery();
        else if (modifiers == 0) focusBeyond(false);
        else return event;
        return nil;
    }

    void focusBeyond(bool backwards) {
        if (auto callback = actions_.focusBeyondList) callback(backwards);
    }

    void open(int index) {
        if (index < 0 || static_cast<std::size_t>(index) >= matches_.size()) return;
        if (auto callback = actions_.open) {
            const auto reference = matches_[static_cast<std::size_t>(index)].reference;
            callback(reference);
        }
    }

    void update(std::string text) {
        if (query_ && *query_ == text) return;
        query_ = std::move(text);
        auto result = actions_.match(*query_);
        matches_ = std::move(result.topics);
        std::vector<ClassicPopupItem> items;
        items.reserve(matches_.size());
        for (const auto& topic : matches_) items.push_back({0, topic.title, 13, true});
        list_.setItems(std::move(items), result.queryActive && !matches_.empty() ? 0 : -1);
        emptyLabel_.hidden = !(result.queryActive && matches_.empty());
        refresh();
    }

    void refresh() {
        if (!root_.window || emptyLabel_.hidden) {
            emptyFace_.detach();
            return;
        }
        emptyFace_.attach(root_, {listBounds_.x + 4, listBounds_.y, listBounds_.width - 8, 28});
        emptyFace_.invalidate({0, 0, listBounds_.width - 8, 28});
    }

    Actions actions_;
    std::string noResults_;
    ProducerClassicDialogView* root_ = nil;
    ProducerClassicDialogView* inputAnchor_ = nil;
    NSTextField* emptyLabel_ = nil;
    id keyMonitor_ = nil;
    ListRect listBounds_{};
    std::vector<Result> matches_;
    std::optional<std::string> query_;
    sequence::View background_;
    ClassicChoiceList list_;
    ClassicTextInput queryField_;
    sequence::View emptyFace_;
};

NativeHelpTopicList::NativeHelpTopicList(bool japanese, bool searchBody, Actions actions)
    : impl_(std::make_unique<Impl>(japanese, searchBody, std::move(actions))) {}
NativeHelpTopicList::~NativeHelpTopicList() = default;
void NativeHelpTopicList::attach(void* parent, ListRect frame) { impl_->attach(static_cast<NSView*>(parent), frame); }
void NativeHelpTopicList::detach() { impl_->detach(); }
void NativeHelpTopicList::focusQuery() { impl_->focusQuery(); }

}
