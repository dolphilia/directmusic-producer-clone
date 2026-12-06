#include "NativeHelpContents.h"

#include "ClassicDialogControls_mac.h"
#include "ClassicVerticalScrollArea.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <map>
#include <optional>
#include <utility>

namespace {
using OutlineRect = desktop::sequence::Rect;
constexpr int rowHeight = 20, indent = 20, scrollbarWidth = 8;
constexpr std::uint32_t selectionInk = 0xff1459a0, textInk = 0xff202733, background = 0xfff2f3f5;

OutlineRect rasterRect(NSRect area) {
    return {static_cast<float>(area.origin.x), static_cast<float>(area.origin.y),
            static_cast<float>(area.size.width), static_cast<float>(area.size.height)};
}

NSString* native(const std::string& value) { return [NSString stringWithUTF8String:value.c_str()]; }
}

@interface ProducerHelpContentsOutline : ProducerClassicDialogView {
@public
    std::function<NSArray*()> visibleRows;
}
@end

@implementation ProducerHelpContentsOutline
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)isAccessibilityElement { return YES; }
- (NSString*)accessibilityRole { return NSAccessibilityOutlineRole; }
- (NSString*)accessibilityTitle { return self.accessibilityLabel; }
- (NSArray*)accessibilityRows { return visibleRows ? visibleRows() : @[]; }
@end

@interface ProducerHelpContentsRow : NSView {
@public
    ProducerHelpContentsOutline* outline;
    std::function<void()> choose, toggle, reveal;
    std::function<void(bool)> hoverBranch;
    std::function<NSArray*()> children;
    NSInteger level;
    BOOL selected, opened, branch;
    NSTrackingArea* tracking;
}
@end

@implementation ProducerHelpContentsRow
- (BOOL)isAccessibilityElement { return !self.hidden; }
- (BOOL)isAccessibilityEnabled { return YES; }
- (NSString*)accessibilityRole { return NSAccessibilityRowRole; }
- (NSString*)accessibilityTitle { return self.accessibilityLabel; }
- (NSInteger)accessibilityDisclosureLevel { return level; }
- (BOOL)isAccessibilitySelected { return selected; }
- (BOOL)isAccessibilityExpanded { return opened; }
- (NSArray*)accessibilityDisclosedRows { return opened && children ? children() : @[]; }
- (void)setAccessibilityExpanded:(BOOL)value { if (auto action = toggle; branch && value != opened && action) action(); }
- (void)setAccessibilityFocused:(BOOL)value {
    if (!value) return;
    [self.window makeFirstResponder:outline];
    if (reveal) reveal();
}
- (BOOL)accessibilityPerformPress {
    auto action = choose;
    if (!action) return NO;
    [self.window makeFirstResponder:outline];
    action();
    return YES;
}
- (void)updateTrackingAreas {
    [super updateTrackingAreas];
    if (tracking) [self removeTrackingArea:tracking];
    tracking = [[[NSTrackingArea alloc] initWithRect:NSZeroRect
        options:NSTrackingInVisibleRect | NSTrackingActiveInKeyWindow | NSTrackingMouseEnteredAndExited | NSTrackingMouseMoved
        owner:self userInfo:nil] autorelease];
    [self addTrackingArea:tracking];
}
- (CGFloat)pointerX:(NSEvent*)event { return [self convertPoint:event.locationInWindow fromView:nil].x; }
- (void)mouseEntered:(NSEvent*)event { [self mouseMoved:event]; }
- (void)mouseMoved:(NSEvent*)event {
    if (!hoverBranch) return;
    const auto x = [self pointerX:event];
    hoverBranch(branch && x >= level * indent && x < (level + 1) * indent);
}
- (void)mouseExited:(NSEvent*)event { (void)event; if (hoverBranch) hoverBranch(false); }
- (void)mouseDown:(NSEvent*)event {
    [self.window makeFirstResponder:outline];
    const auto x = [self pointerX:event];
    if (x < level * indent) return;
    if (x < (level + 1) * indent) {
        if (auto action = toggle; branch && action) action();
    } else {
        if (auto action = choose) action();
        if (auto action = toggle; branch && event.clickCount == 2 && action) action();
    }
}
@end

namespace desktop {

struct NativeHelpContents::Impl {
    struct Item {
        Topic topic;
        ProducerHelpContentsRow* view = nil;
        std::optional<std::size_t> parent;
        std::vector<std::size_t> children;
        bool open = false;
        int depth = 0;
        int position = -1;
    };

    Impl(bool japanese, std::vector<Topic> topics, Actions actions)
        : actions_(std::move(actions)),
          scrolling_([this] { presentationChanged(); }, japanese ? "目次のスクロール位置" : "Contents position",
                     {}, 0, scrollbarWidth),
          surface_([this](auto& painter) { paint(painter); },
              {.failureVariable = "PRODUCER_HELP_CONTENTS_SURFACE_FAILURE", .surfaceName = "Help contents",
               .stackBelowSubviews = true}) {
        root_ = [ProducerHelpContentsOutline new];
        root_.accessibilityLabel = japanese ? @"ヘルプの目次" : @"Help contents";
        root_->visibleRows = [this] {
            auto* result = [NSMutableArray array];
            for (const auto index : visible_)
                if (!items_[index].view.hidden) [result addObject:items_[index].view];
            return result;
        };
        scrolling_.attach(root_);
        document_ = static_cast<NSView*>(scrolling_.documentView());
        items_.reserve(topics.size());
        for (auto& topic : topics) {
            byId_.emplace(topic.id, items_.size());
            items_.push_back({std::move(topic), nil, std::nullopt, {}});
        }
        for (std::size_t i = 0; i < items_.size(); ++i) {
            const auto parent = byId_.find(items_[i].topic.parent);
            if (parent != byId_.end()) {
                items_[i].parent = parent->second;
                items_[parent->second].children.push_back(i);
            }
        }
        if (const auto home = byId_.find("home"); home != byId_.end()) {
            first_ = selected_ = home->second;
            addRow(*first_, 0);
        }
        layout();
    }

    ~Impl() {
        detach();
        scrolling_.attach(nullptr);
        [root_ release];
        root_ = nil;
    }

    void attach(NSView* parent, OutlineRect frame) {
        if (!parent || frame.empty()) return detach();
        const auto y = parent.isFlipped ? frame.y : parent.bounds.size.height - frame.bottom();
        const auto placed = NSMakeRect(frame.x, y, frame.width, frame.height);
        const auto moved = root_.superview != parent;
        if (!moved && NSEqualRects(root_.frame, placed)) return;
        if (moved) {
            detach();
            [parent addSubview:root_];
            keyMonitor_ = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown handler:^NSEvent*(NSEvent* event) {
                return key(event);
            }];
        }
        root_.frame = placed;
        layout();
    }

    void detach() {
        if (keyMonitor_) {
            [NSEvent removeMonitor:keyMonitor_];
            keyMonitor_ = nil;
        }
        scrolling_.stopTracking();
        surface_.detach();
        [root_ removeFromSuperview];
    }

    void select(const std::string& id) {
        const auto item = byId_.find(id);
        if (item == byId_.end()) return;
        selected_ = item->second;
        for (auto parent = items_[*selected_].parent; parent; parent = items_[*parent].parent)
            items_[*parent].open = true;
        layout();
        reveal(*selected_);
    }

    void focus() { [root_.window makeFirstResponder:root_]; }

private:
    void addRow(std::size_t index, int depth) {
        auto& item = items_[index];
        item.depth = depth;
        auto* row = [ProducerHelpContentsRow new];
        row->outline = root_;
        row.accessibilityLabel = native(item.topic.title);
        row->level = depth;
        row->branch = !item.children.empty();
        row->choose = [this, index] { choose(index); };
        row->toggle = [this, index] { toggle(index); };
        row->reveal = [this, index] { reveal(index); };
        row->hoverBranch = [this, index](bool entered) {
            if (entered) hovered_ = index;
            else if (hovered_ == index) hovered_.reset();
            refresh();
        };
        row->children = [this, index] {
            auto* rows = [NSMutableArray array];
            for (const auto child : items_[index].children)
                if (!items_[child].view.hidden) [rows addObject:items_[child].view];
            return rows;
        };
        [document_ addSubview:row];
        item.view = row;
        [row release];
        for (const auto child : item.children) addRow(child, depth + 1);
    }

    void layout() {
        const auto area = rasterRect(root_.bounds);
        if (area.empty()) return;
        for (const auto index : visible_) items_[index].position = -1;
        visible_.clear();
        if (first_) collect(*first_);
        scrolling_.setFrame(area, static_cast<float>(visible_.size() * rowHeight));
        const auto width = scrolling_.viewport().width;
        for (const auto index : visible_) {
            const auto& item = items_[index];
            item.view.frame = NSMakeRect(0, item.position * rowHeight, width, rowHeight);
        }
        presentationChanged();
        surface_.attach(root_, area);
        refresh();
    }

    void collect(std::size_t index) {
        auto& item = items_[index];
        item.position = static_cast<int>(visible_.size());
        visible_.push_back(index);
        if (item.open)
            for (const auto child : item.children) collect(child);
    }

    void presentationChanged() {
        const auto head = scrolling_.offset() - 2 * rowHeight;
        const auto tail = scrolling_.offset() + scrolling_.viewport().height + 2 * rowHeight;
        for (std::size_t index = 0; index < items_.size(); ++index) {
            const auto& item = items_[index];
            if (!item.view) continue;
            const auto y = item.position * rowHeight;
            item.view.hidden = item.position < 0 || y + rowHeight < head || y > tail;
            item.view->selected = selected_ == index;
            item.view->opened = item.open;
        }
        refresh();
    }

    void reveal(std::size_t index) {
        for (auto parent = items_[index].parent; items_[index].position < 0 && parent; parent = items_[index].parent)
            index = *parent;
        const auto y = items_[index].position * rowHeight;
        if (y < 0) return;
        const auto offset = scrolling_.offset();
        const auto next = y < offset ? y : std::max(offset, y + rowHeight - double(scrolling_.viewport().height));
        if (next != offset) scrolling_.scrollTo(next);
    }

    void choose(std::size_t index) {
        if (selected_ == index) { reveal(index); return; }
        selected_ = index;
        reveal(index);
        presentationChanged();
        NSAccessibilityPostNotification(root_, NSAccessibilitySelectedRowsChangedNotification);
        if (auto action = actions_.open) {
            const auto id = items_[index].topic.id;
            action(id);
        }
    }

    void toggle(std::size_t index) {
        auto& item = items_[index];
        if (item.children.empty()) return;
        item.open = !item.open;
        layout();
        NSAccessibilityPostNotification(root_, NSAccessibilityLayoutChangedNotification);
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root_.window || event.window.firstResponder != root_) return event;
        const auto mods = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        if (mods == NSEventModifierFlagCommand) {
            if (event.keyCode == 13 && actions_.close) { auto action = actions_.close; action(); return nil; }
            if (event.keyCode == 35 && actions_.print) { auto action = actions_.print; action(); return nil; }
        }
        if (event.keyCode == 48 && (mods == 0 || mods == NSEventModifierFlagShift) && actions_.focusBeyond) {
            auto action = actions_.focusBeyond;
            action(mods == NSEventModifierFlagShift);
            return nil;
        }
        return !mods && navigate(event.keyCode) ? nil : event;
    }

    bool navigate(unsigned key) {
        if (!selected_ || visible_.empty()) return false;
        const auto index = *selected_;
        const auto& current = items_[index];
        if (key == 123) {
            if (current.open) toggle(index);
            else if (current.parent) choose(*current.parent);
            return true;
        }
        if (key == 36 || key == 124) {
            if (!current.children.empty() && (key == 36 || !current.open)) {
                toggle(index);
                return true;
            }
            if (key == 36) return false;
        }

        const auto last = static_cast<int>(visible_.size()) - 1;
        auto target = current.position;
        switch (key) {
            case 126: --target; break;
            case 124: case 125: ++target; break;
            case 115: target = 0; break;
            case 119: target = last; break;
            case 116: case 121: {
                int subtree = 1;
                if (current.position >= 0)
                    for (auto i = current.position + 1; i <= last && items_[visible_[static_cast<std::size_t>(i)]].depth > current.depth; ++i)
                        ++subtree;
                const auto page = std::max(1, (static_cast<int>(scrolling_.viewport().height) - subtree * rowHeight + rowHeight - 1) / rowHeight);
                const auto step = key == 116 ? -1 : 1;
                target = std::clamp(current.position + step * page, 0, last);
                for (int next = std::clamp(current.position + step, 0, last); next != target; next += step)
                    choose(visible_[static_cast<std::size_t>(next)]);
                break;
            }
            default: return false;
        }
        choose(visible_[static_cast<std::size_t>(std::clamp(target, 0, last))]);
        return true;
    }

    void refresh() { if (root_) surface_.invalidate(rasterRect(root_.bounds)); }

    void paint(sequence::Painter& painter) const {
        painter.fill(painter.dirty(), background);
        const auto viewport = scrolling_.viewport();
        painter.clip(viewport, [&] {
            for (const auto index : visible_) {
                const auto& item = items_[index];
                if (item.view.hidden) continue;
                const auto y = item.position * rowHeight - static_cast<float>(scrolling_.offset());
                if (y >= painter.dirty().bottom()) break;
                if (y + rowHeight <= painter.dirty().y) continue;
                const auto x = static_cast<float>((item.depth + 1) * indent);
                const OutlineRect row{x, y, std::max(0.0f, viewport.width - x), rowHeight};
                const auto selected = selected_ == index;
                if (selected) painter.fill(row, selectionInk);
                painter.text({row.x + 4, row.y, std::max(0.0f, row.width - 8), row.height}, item.topic.title,
                             sequence::Font::caption, 13, selected ? 0xffffffff : textInk);
                if (!item.children.empty()) paintBranch(painter, row, item.open, hovered_ == index);
            }
        });
        scrolling_.paintBar(painter);
    }

    static void paintBranch(sequence::Painter& painter, OutlineRect row, bool expanded, bool hovered) {
        const auto centreX = row.x - 0.5f * indent;
        const auto centreY = row.y + 0.5f * row.height;
        const auto half = row.height / 4;
        const sequence::Point arrow[]{
            {centreX - half, centreY - half},
            {centreX + half, expanded ? centreY - half : centreY},
            {expanded ? centreX : centreX - half, centreY + half}};
        painter.fillPolygon(arrow, hovered ? 0x80000000u : 0x4c000000u);
    }

    Actions actions_;
    ProducerHelpContentsOutline* root_ = nil;
    NSView* document_ = nil;
    id keyMonitor_ = nil;
    std::vector<Item> items_;
    std::map<std::string, std::size_t> byId_;
    std::vector<std::size_t> visible_;
    std::optional<std::size_t> first_, selected_, hovered_;
    ClassicVerticalScrollArea scrolling_;
    sequence::View surface_;
};

NativeHelpContents::NativeHelpContents(bool japanese, std::vector<Topic> topics, Actions actions)
    : impl_(std::make_unique<Impl>(japanese, std::move(topics), std::move(actions))) {}
NativeHelpContents::~NativeHelpContents() = default;
void NativeHelpContents::attach(void* parent, OutlineRect frame) { impl_->attach(static_cast<NSView*>(parent), frame); }
void NativeHelpContents::detach() { impl_->detach(); }
void NativeHelpContents::select(const std::string& id) { impl_->select(id); }
void NativeHelpContents::focus() { impl_->focus(); }

}
