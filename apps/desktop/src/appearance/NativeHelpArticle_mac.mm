#include "NativeHelpArticle.h"

#include "ClassicDialogControls_mac.h"
#include "ClassicVerticalScrollArea.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>

namespace {
using ArticleRect = desktop::sequence::Rect;
constexpr int margin = 20, reservedScrollWidth = 8;
constexpr std::uint32_t articleInk = 0xff202733, hyperlinkInk = 0xff1459a0;

ArticleRect rasterRect(NSRect area) {
    return {static_cast<float>(area.origin.x), static_cast<float>(area.origin.y),
            static_cast<float>(area.size.width), static_cast<float>(area.size.height)};
}

NSRect cocoa(ArticleRect area) { return NSMakeRect(area.x, area.y, area.width, area.height); }
NSString* native(const std::string& value) { return [NSString stringWithUTF8String:value.c_str()]; }
}

@interface ProducerHelpReadingView : ProducerClassicDialogView
@end

@implementation ProducerHelpReadingView
- (BOOL)acceptsFirstResponder { return YES; }
@end

@interface ProducerHelpParagraph : NSView {
@public
    std::function<void()> redraw, activate, reveal;
    NSTrackingArea* tracking;
    BOOL hovered, pressed;
}
@end

@implementation ProducerHelpParagraph
- (BOOL)isFlipped { return YES; }
- (BOOL)isAccessibilityElement { return YES; }
- (BOOL)isAccessibilityEnabled { return YES; }
- (NSString*)accessibilityRole { return activate ? NSAccessibilityLinkRole : NSAccessibilityStaticTextRole; }
- (NSString*)accessibilityTitle { return self.accessibilityLabel; }
- (id)accessibilityValue { return @""; }
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)becomeFirstResponder {
    if (reveal) reveal();
    if (redraw) redraw();
    return YES;
}
- (BOOL)resignFirstResponder { if (redraw) redraw(); return YES; }
- (BOOL)accessibilityPerformPress {
    if (auto operation = activate) { operation(); return YES; }
    return NO;
}
- (void)updateTrackingAreas {
    [super updateTrackingAreas];
    if (tracking) [self removeTrackingArea:tracking];
    if (!activate) return;
    tracking = [[[NSTrackingArea alloc] initWithRect:NSZeroRect
        options:NSTrackingInVisibleRect | NSTrackingActiveInKeyWindow | NSTrackingMouseEnteredAndExited
        owner:self userInfo:nil] autorelease];
    [self addTrackingArea:tracking];
}
- (void)mouseEntered:(NSEvent*)event { (void)event; hovered = YES; if (redraw) redraw(); }
- (void)mouseExited:(NSEvent*)event { (void)event; hovered = NO; if (redraw) redraw(); }
- (void)mouseDown:(NSEvent*)event {
    (void)event;
    [self.window makeFirstResponder:self];
    pressed = static_cast<bool>(activate);
    if (redraw) redraw();
}
- (void)mouseUp:(NSEvent*)event {
    pressed = NO;
    if (redraw) redraw();
    if (NSPointInRect([self convertPoint:event.locationInWindow fromView:nil], self.bounds))
        if (auto operation = activate) operation();
}
@end

namespace desktop {
using sequence::Font;
using sequence::Painter;
using sequence::ParagraphLayout;
using sequence::TextDecoration;

struct NativeHelpArticle::Impl {
    struct Paragraph {
        ProducerHelpParagraph* input = nil;
        ParagraphLayout text;
        bool cell = false;
        bool bold = false;
        bool link = false;
        int width = 0;
        float scale = 0;
    };
    struct Block {
        Row row;
        Paragraph left, right;
    };

    Impl(bool japanese, Actions actions)
        : actions_(std::move(actions)),
          scrolling_([this] { refresh(); }, japanese ? "本文のスクロール位置" : "Article position",
                     japanese ? "ヘルプ本文のスクロール領域" : "Help article scroll area", 0, reservedScrollWidth),
          surface_([this](Painter& painter) { paint(painter); },
              {.unavailableMessage = japanese ? "ヘルプ本文を表示できません" : "Help article unavailable",
               .failureVariable = "PRODUCER_HELP_ARTICLE_SURFACE_FAILURE", .surfaceName = "Help article",
               .stackBelowSubviews = true}) {
        root_ = [ProducerHelpReadingView new];
        scrolling_.attach(root_);
        document_ = static_cast<NSView*>(scrolling_.documentView());
    }

    ~Impl() {
        detach();
        clear();
        scrolling_.attach(nullptr);
        [root_ release];
    }

    void attach(NSView* parent, ArticleRect frame, float scale) {
        if (!parent || frame.empty()) return detach();
        const auto placed = parent.isFlipped ? cocoa(frame)
            : NSMakeRect(frame.x, parent.bounds.size.height - frame.bottom(), frame.width, frame.height);
        const auto parentChanged = root_.superview != parent;
        const auto update = parentChanged || !NSEqualRects(root_.frame, placed) || scale_ != scale;
        if (parentChanged) {
            detach();
            [parent addSubview:root_];
            keyMonitor_ = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
                handler:^NSEvent*(NSEvent* event) { return key(event); }];
        }
        if (update) {
            root_.frame = placed;
            scale_ = scale;
            reflow();
        }
    }

    void detach() {
        if (keyMonitor_) {
            [NSEvent removeMonitor:keyMonitor_];
            keyMonitor_ = nil;
        }
        surface_.detach();
        [root_ removeFromSuperview];
    }

    void setTopic(std::string title, std::vector<Row> rows) {
        const auto hadFocus = hasFocus();
        if (hadFocus) focus();
        clear();
        document_.accessibilityLabel = native(title);
        rows_.reserve(rows.size());
        for (auto& spec : rows) {
            auto row = std::make_unique<Block>();
            row->row = std::move(spec);
            const auto& value = row->row;
            initialise(row->left, value.text, value.target, value.bold, value.table);
            if (value.table) initialise(row->right, value.rightColumn, {}, value.bold, true);
            rows_.push_back(std::move(row));
        }
        reflow();
    }

    void scrollTo(double offset) { scrolling_.scrollTo(offset); }
    double scrollOffset() const { return scrolling_.offset(); }

    double anchorOffset(const std::string& anchor) const {
        if (anchor.empty()) return 0;
        const auto row = std::ranges::find_if(rows_, [&](const auto& value) { return value->row.anchor == anchor; });
        return row == rows_.end() ? 0 : (*row)->left.input.frame.origin.y;
    }

    bool hasFocus() const {
        if (!root_.window.isKeyWindow) return false;
        auto* responder = root_.window.firstResponder;
        return [responder isKindOfClass:NSView.class] && [static_cast<NSView*>(responder) isDescendantOf:root_];
    }

    void focus() { [root_.window makeFirstResponder:root_]; }

private:
    void clear() {
        for (const auto& row : rows_) {
            [row->left.input removeFromSuperview];
            [row->right.input removeFromSuperview];
        }
        rows_.clear();
    }

    void initialise(Paragraph& paragraph, const std::string& title, const std::string& target, bool bold, bool table) {
        auto* input = [ProducerHelpParagraph new];
        input.accessibilityLabel = native(title);
        input->redraw = [this, input] {
            surface_.invalidate(rasterRect([root_ convertRect:input.bounds fromView:input]));
        };
        input->reveal = [this, input] {
            const auto y = input.frame.origin.y;
            const auto height = input.frame.size.height;
            const auto visible = scrolling_.viewport().height;
            if (y < scrollOffset() || height >= visible) scrollTo(y);
            else if (y + height > scrollOffset() + visible) scrollTo(y + height - visible);
        };
        if (!target.empty())
            input->activate = [this, target] { if (auto open = actions_.open) open(target); };
        [document_ addSubview:input];
        paragraph.input = input;
        paragraph.cell = table;
        paragraph.bold = bold;
        paragraph.link = !target.empty();
        [input release];
    }

    int layout(Paragraph& paragraph, const std::string& text, float size, int width) const {
        if (width != paragraph.width || scale_ != paragraph.scale) {
            paragraph.width = width;
            paragraph.scale = scale_;
            const auto inset = paragraph.link ? 4 : paragraph.cell ? 12 : 0;
            paragraph.text.setText(text, paragraph.bold ? Font::captionBold : Font::caption, size * scale_,
                static_cast<float>(std::max(1, width - inset)), paragraph.link ? hyperlinkInk : articleInk,
                paragraph.link ? TextDecoration::underline : TextDecoration::none);
        }
        return static_cast<int>(std::ceil(paragraph.text.height())) + (paragraph.link ? 8 : paragraph.cell ? 12 : 3);
    }

    void reflow() {
        const auto area = rasterRect(root_.bounds);
        if (area.empty()) return;
        const auto width = std::max(1, static_cast<int>(area.width) - reservedScrollWidth - 2 * margin);
        int y = margin;
        for (const auto& row : rows_) {
            const auto& spec = row->row;
            const auto firstWidth = spec.table ? std::max(1, width * 2 / 5) : width;
            const auto secondWidth = std::max(1, width - firstWidth - 1);
            auto height = layout(row->left, spec.text, spec.textSize, firstWidth);
            if (spec.table)
                height = std::max(height, layout(row->right, spec.rightColumn, spec.textSize, secondWidth));
            row->left.input.frame = NSMakeRect(margin, y, firstWidth, height);
            if (spec.table)
                row->right.input.frame = NSMakeRect(margin + firstWidth + 1, y, secondWidth, height);
            y += height + spec.gap;
        }
        scrolling_.setFrame(area, static_cast<float>(y + margin));
        surface_.attach(root_, area);
        refresh();
    }

    void refresh() { surface_.invalidate(rasterRect(root_.bounds)); }

    void paint(Painter& painter) const {
        using Clock = std::chrono::steady_clock;
        static const bool profile = [] {
            const auto* value = std::getenv("PRODUCER_HELP_PAINT_PROFILE");
            return value && std::string_view(value) == "1";
        }();
        const auto start = profile ? Clock::now() : Clock::time_point{};
        painter.fill(painter.dirty(), 0xffffffff);
        const auto visible = scrolling_.viewport();
        painter.clip(visible, [&] {
            for (const auto& row : rows_) {
                const auto frame = rasterRect([root_ convertRect:row->left.input.bounds fromView:row->left.input]);
                if (frame.y >= painter.dirty().bottom()) break;
                paintParagraph(painter, row->left, frame);
                if (row->right.input)
                    paintParagraph(painter, row->right,
                        rasterRect([root_ convertRect:row->right.input.bounds fromView:row->right.input]));
            }
        });
        scrolling_.paintBar(painter);
        if (profile) {
            const auto elapsed = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
            const auto clip = painter.dirty();
            std::fprintf(stderr, "Help article: reskia y=%.0f clip=%.0fx%.0f ms=%.3f\n",
                         scrollOffset(), clip.width, clip.height, elapsed);
        }
    }

    void paintParagraph(Painter& painter, const Paragraph& paragraph, ArticleRect area) const {
        if (area.intersect(painter.dirty()).empty()) return;
        const auto focused = root_.window.isKeyWindow && root_.window.firstResponder == paragraph.input;
        if (paragraph.link) {
            if (paragraph.input->hovered || paragraph.input->pressed) painter.fill(area, 0xffeef4fb);
            if (focused) painter.outline(area, hyperlinkInk);
            painter.paragraph({area.x + 2, area.y + 4, area.width - 4, area.height - 8}, paragraph.text);
        } else {
            if (paragraph.cell) painter.fill(area, paragraph.bold ? 0xffe5ecf5 : 0xfff3f6fa);
            const auto inset = paragraph.cell ? 6.0f : 0.0f;
            painter.paragraph({area.x + inset, area.y + inset, std::max(1.0f, area.width - 2 * inset),
                               std::ceil(paragraph.text.height())}, paragraph.text);
            if (focused) painter.outline(area, hyperlinkInk);
        }
    }

    void moveFocus(bool backwards) {
        std::vector<NSView*> order;
        for (const auto& row : rows_) {
            order.push_back(row->left.input);
            if (row->right.input) order.push_back(row->right.input);
        }
        const auto current = std::ranges::find(order, root_.window.firstResponder);
        if (!order.empty() && current == order.end() && !backwards) {
            [root_.window makeFirstResponder:order.front()];
        } else if (current != order.end() && !backwards && std::next(current) != order.end()) {
            [root_.window makeFirstResponder:*std::next(current)];
        } else if (current != order.end() && backwards && current != order.begin()) {
            [root_.window makeFirstResponder:*std::prev(current)];
        } else if (auto action = actions_.focusBeyondArticle) {
            action(backwards);
        }
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root_.window || !hasFocus() || event.type != NSEventTypeKeyDown) return event;
        const auto mods = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        if (mods == NSEventModifierFlagCommand) {
            if (event.keyCode == 13 && actions_.close) { auto action = actions_.close; action(); return nil; }
            if (event.keyCode == 35 && actions_.print) { auto action = actions_.print; action(); return nil; }
        }
        if (event.keyCode == 48 && (mods == 0 || mods == NSEventModifierFlagShift)) {
            moveFocus(mods == NSEventModifierFlagShift);
            return nil;
        }
        if (mods) return event;
        switch (event.keyCode) {
            case 36:
            case 49:
                if ([root_.window.firstResponder isKindOfClass:ProducerHelpParagraph.class]
                    && [static_cast<ProducerHelpParagraph*>(root_.window.firstResponder) accessibilityPerformPress]) return nil;
                if (event.keyCode == 49) { scrollTo(scrollOffset() + scrolling_.viewport().height); return nil; }
                break;
            case 115: scrollTo(0); return nil;
            case 119: scrollTo(scrolling_.maximumOffset()); return nil;
            case 116: scrollTo(scrollOffset() - scrolling_.viewport().height); return nil;
            case 121: scrollTo(scrollOffset() + scrolling_.viewport().height); return nil;
            case 125: scrollTo(scrollOffset() + 16); return nil;
            case 126: scrollTo(scrollOffset() - 16); return nil;
            default: break;
        }
        return event;
    }

    Actions actions_;
    float scale_ = 1;
    ProducerHelpReadingView* root_ = nil;
    NSView* document_ = nil;
    id keyMonitor_ = nil;
    std::vector<std::unique_ptr<Block>> rows_;
    ClassicVerticalScrollArea scrolling_;
    sequence::View surface_;
};

NativeHelpArticle::NativeHelpArticle(bool japanese, Actions actions)
    : impl_(std::make_unique<Impl>(japanese, std::move(actions))) {}
NativeHelpArticle::~NativeHelpArticle() = default;
void NativeHelpArticle::attach(void* parent, ArticleRect frame, float textScale) {
    impl_->attach(static_cast<NSView*>(parent), frame, textScale);
}
void NativeHelpArticle::detach() { impl_->detach(); }
void NativeHelpArticle::setTopic(std::string title, std::vector<Row> rows) { impl_->setTopic(std::move(title), std::move(rows)); }
void NativeHelpArticle::scrollTo(double offset) { impl_->scrollTo(offset); }
double NativeHelpArticle::scrollOffset() const { return impl_->scrollOffset(); }
double NativeHelpArticle::anchorOffset(const std::string& anchor) const { return impl_->anchorOffset(anchor); }
bool NativeHelpArticle::hasFocus() const { return impl_->hasFocus(); }
void NativeHelpArticle::focus() { impl_->focus(); }

}
