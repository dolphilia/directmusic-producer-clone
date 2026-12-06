#include "NativeFixedTable.h"

#include "ChoiceListPaint.h"
#include "NativeAppKitWindow.h"
#include "ProducerText.h"
#include "ViewportWheel.h"

namespace desktop {

namespace {
constexpr int scrollbarThickness = 18;
constexpr int horizontalStep = 20;
using sequence::Point;
using sequence::Rect;

int pixels(float value) { return juce::roundToInt(value); }
Rect local(Rect frame) { return {0, 0, frame.width, frame.height}; }
Rect relativeTo(Rect area, Rect frame) { return area.translated({-frame.x, -frame.y}); }
}

class NativeFixedTable::Header final {
public:
    Header(NativeFixedTable& table, std::optional<HeaderMenu> menu)
        : table_(table), menuOptions_(std::move(menu)),
          surface_([this](auto& painter) { paint(painter); },
                   {"Unavailable", {}, false, table.style_.headerFailure, table.style_.headerSurface}) {}

    void present(void* host, Rect frame, Rect clip) {
        const auto visible = frame.intersect(clip);
        host_ = host && !visible.empty() ? host : nullptr;
        if (!host_) {
            if (input_) input_->detach();
            surface_.detach();
            menu_.close();
            if (beforeResize_) {
                table_.columns_.restore(std::move(*beforeResize_));
                beforeResize_.reset();
            }
            hovered_ = pressed_ = resizing_ = -1;
            return;
        }
        bounds_ = local(frame);
        clip_ = relativeTo(visible, frame);
        surface_.attach(host_, frame);
        surface_.setContentClip(clip_);
        nativeInput().attach(host_, visible);
        std::vector<AppKitTableHeaderInput::Column> captions;
        for (int column = 0; column < static_cast<int>(table_.columns_.size()); ++column) {
            const auto bounds = visibleColumnBounds(column).intersect(clip_);
            if (!bounds.empty())
                captions.push_back({relativeTo(bounds, clip_),
                    table_.columns_[static_cast<std::size_t>(column)].title.toStdString()});
        }
        input_->setColumns(captions);
        surface_.invalidate(bounds_);
    }

private:
    Rect visibleColumnBounds(int column) const {
        return table_.columnBounds(column).translated({-static_cast<float>(table_.offsetX_), 0}).intersect(bounds_);
    }

    int columnAt(int x) const {
        for (int column = 0; column < static_cast<int>(table_.columns_.size()); ++column) {
            const auto box = visibleColumnBounds(column);
            if (x >= box.x && x < box.right()) return column;
        }
        return -1;
    }

    int gripAt(int x) const {
        for (int column = 0; column < static_cast<int>(table_.columns_.size()); ++column) {
            if (table_.columns_[static_cast<std::size_t>(column)].resizable
                && std::abs(x + table_.offsetX_ - table_.columnBounds(column).right()) <= 3)
                return column;
        }
        return -1;
    }

    void paint(sequence::Painter& painter) const {
        const auto& style = table_.style_;
        if (style.paintHeaderBackground) style.paintHeaderBackground(painter, bounds_);
        else paintClassicHeader(painter, bounds_);
        for (int column = 0; column < static_cast<int>(table_.columns_.size()); ++column) {
            const auto bounds = table_.columnBounds(column).translated({-static_cast<float>(table_.offsetX_), 0});
            const auto& title = table_.columns_[static_cast<std::size_t>(column)].title;
            if (style.paintHeaderCell)
                style.paintHeaderCell(painter, bounds, title, hovered_ == column, pressed_ == column);
            else
                paintClassicHeaderColumn(painter, bounds, title.toRawUTF8(), hovered_ == column, pressed_ == column,
                                         producerJapaneseTextHeight(title, 11, 13));
        }
    }

    void move(int x) {
        hovered_ = gripAt(x) < 0 ? columnAt(x) : -1;
        surface_.invalidate(bounds_);
    }

    void press(int x, const AppKitTableHeaderInput::Event& event) {
        const auto grip = gripAt(x);
        resizing_ = event.contextMenu ? -1 : grip;
        pressed_ = grip < 0 ? columnAt(x) : -1;
        if (resizing_ >= 0) {
            beforeResize_ = table_.columns_.state();
            pressWidth_ = table_.columns_.width(resizing_);
        }
        if (event.contextMenu) {
            if (menuOptions_) {
                menu_.openOnScreen(host_, event.screen, menuOptions_->items(pressed_), menuOptions_->surface,
                    menuOptions_->failure, {.standard = true, .escapeClosesMenu = true}, [](int) {});
            }
            pressed_ = -1;
        }
        move(x);
    }

    AppKitTableHeaderInput& nativeInput() {
        if (!input_) {
            input_ = std::make_unique<AppKitTableHeaderInput>(table_.title_ + " columns",
                AppKitTableHeaderInput::Actions{
                    .pointer = [this](const auto& event) {
                        const auto x = pixels(event.local.x + clip_.x);
                        switch (event.phase) {
                            case AppKitTableHeaderInput::Phase::move: move(x); break;
                            case AppKitTableHeaderInput::Phase::exit:
                                hovered_ = -1;
                                surface_.invalidate(bounds_);
                                break;
                            case AppKitTableHeaderInput::Phase::press: press(x, event); break;
                            case AppKitTableHeaderInput::Phase::drag:
                                if (resizing_ >= 0) table_.resizeColumn(resizing_, pressWidth_ + pixels(event.deltaX));
                                break;
                            case AppKitTableHeaderInput::Phase::release:
                                beforeResize_.reset();
                                resizing_ = pressed_ = -1;
                                move(x);
                                break;
                        }
                    },
                    .resizeCursor = [this](float x) { return resizing_ >= 0 || gripAt(pixels(x + clip_.x)) >= 0; },
                    .cancelDrag = [this] {
                        if (!beforeResize_) return false;
                        table_.columns_.restore(std::move(*beforeResize_));
                        beforeResize_.reset();
                        resizing_ = pressed_ = -1;
                        table_.layout(false);
                        table_.place();
                        return true;
                    },
                    .focusOnPress = false
                });
        }
        return *input_;
    }

    NativeFixedTable& table_;
    const std::optional<HeaderMenu> menuOptions_;
    std::unique_ptr<AppKitTableHeaderInput> input_;
    std::optional<TableColumns::State> beforeResize_;
    ClassicContextMenu menu_;
    sequence::View surface_;
    void* host_ = nullptr;
    Rect bounds_, clip_;
    int hovered_ = -1, pressed_ = -1, resizing_ = -1, pressWidth_ = 0;
};

NativeFixedTable::NativeFixedTable(std::vector<Column> columns, Presentation style,
        std::function<juce::String(int, int)> cellTitle, std::optional<HeaderMenu> menu)
    : columns_(std::move(columns)), style_(std::move(style)), cellTitle_(std::move(cellTitle)),
      header_(std::make_unique<Header>(*this, std::move(menu))) {}

NativeFixedTable::~NativeFixedTable() = default;

void NativeFixedTable::setRowInput(RowInput input) {
    jassert(!rows_ && rowTitle);
    input_ = std::move(input);
    rows_ = std::make_unique<ClassicChoiceList>(ClassicChoiceList::Style{
        .label = title_, .rowHeight = style_.rowHeight, .row = {},
        .failureVariable = style_.rowFailure, .surfaceName = style_.rowSurface,
        .unavailableStatus = style_.rowUnavailable, .viewportColour = style_.background,
        .onDoubleClick = [this](int row) {
            if (input_.cellClick) {
                if (clickedColumn_ >= 0) input_.cellClick(row, clickedColumn_, {}, false, true);
            } else if (const auto activate = onActivate) activate(row);
        },
        .paintRow = [this](auto& painter, Rect bounds, int row, bool selected) {
            bounds.x -= offsetX_;
            bounds.width = static_cast<float>(contentWidth_);
            paintRow(painter, bounds, row, selected);
        },
        .accessibleCells = [this](int row, Rect bounds) { return cells(row, bounds); },
        .singleSelectionKeyboard = true,
        .onActivate = [this](int row) { if (const auto activate = onActivate) activate(row); },
        .showScrollbar = false, .frameInset = 0,
        .onShortcut = [this](auto key) {
            if (input_.cellShortcut && input_.cellShortcut(key)) return true;
            if (key.code != 48 || key.command || key.control || key.option) return false;
            NativeAppKitWindow::focusSiblingView(rowsView(), key.shift);
            return true;
        },
        .onContextMenu = [this](int row, Point screen) {
            if (input_.cellClick && row >= 0) {
                const auto column = columnAt(NativeAppKitWindow::viewPointFromScreen(rowsView(), screen).x);
                if (column >= 0) input_.cellClick(row, column, screen, true, false);
            } else if (input_.contextMenu) input_.contextMenu(row, screen);
        },
        .onRowClick = [this](int row, Point point) {
            clickedColumn_ = columnAt(point.x);
            if (input_.cellClick && clickedColumn_ >= 0) input_.cellClick(row, clickedColumn_, {}, false, false);
        },
        .contextMenuOnBackground = true,
        .onScroll = [this](int offset) { scrollTo(offsetX_, offset); },
        .activateOnSingleClick = false,
        .onWheel = [this](float x, float y, bool shift) { return scrollWheel(x, y, shift); }
    }, [this](int row) { selectRow(row); });
    using Arrows = AppKitHorizontalScrollbar::ArrowExtent;
    horizontal_ = std::make_unique<AppKitHorizontalScrollbar>(title_ + " horizontal scroll",
        [this](double offset) { scrollTo(juce::roundToInt(offset), offsetY_); },
        AppKitHorizontalScrollbar::WheelAxis::horizontal, "Fixed table horizontal scrollbar", Arrows::extended, horizontalStep);
    vertical_ = std::make_unique<AppKitVerticalScrollbar>(title_ + " vertical scroll",
        [this](double offset) { scrollTo(offsetX_, juce::roundToInt(offset)); }, "Fixed table vertical scrollbar",
        Arrows::extended, style_.rowHeight);
    updateRows();
}

void NativeFixedTable::present(void* host, Rect frame, Rect clip) {
    host_ = host;
    clip_ = clip;
    if (host && frame != frame_) {
        const bool sizeChanged = frame.width != frame_.width || frame.height != frame_.height;
        frame_ = frame;
        layout(sizeChanged);
    }
    place();
}

void NativeFixedTable::layout(bool fitColumns) {
    auto area = frame_.reduced(static_cast<float>(style_.inset));
    headerBounds_ = area.removeFromTop(static_cast<float>(style_.headerHeight));
    const auto height = count_ * style_.rowHeight;
    const bool canScroll = area.width > scrollbarThickness && area.height > scrollbarThickness;
    const auto available = pixels(area.width) - (canScroll && height > area.height ? scrollbarThickness : 0);
    if (fitColumns)
        columns_.fit(style_.reservedColumnSpace ? pixels(area.width) - *style_.reservedColumnSpace : available);
    contentWidth_ = std::max(columns_.width(), style_.fillRowToViewport ? available : 0);
    showVertical_ = canScroll && height > area.height;
    showHorizontal_ = canScroll && contentWidth_ > area.width;
    showVertical_ |= showHorizontal_ && height > area.height - scrollbarThickness;
    showHorizontal_ |= showVertical_ && contentWidth_ > area.width - scrollbarThickness;
    if (showVertical_) area.removeFromRight(scrollbarThickness);
    if (showHorizontal_) area.removeFromBottom(scrollbarThickness);
    body_ = area;
    offsetX_ = std::clamp(offsetX_, 0, std::max(0, contentWidth_ - pixels(body_.width)));
    offsetY_ = std::clamp(offsetY_, 0, std::max(0, height - pixels(body_.height)));
}

void NativeFixedTable::place() {
    header_->present(host_, headerBounds_, clip_);
    if (!rows_) return;
    const auto visible = body_.intersect(clip_);
    auto* target = host_ && !visible.empty() ? host_ : nullptr;
    if (target != rowsHost_) {
        const bool focused = rows_->hasKeyboardFocus();
        rows_->detach();
        rowsHost_ = target && rows_->attach(target, body_) ? target : nullptr;
        rowsFrame_ = body_;
        if (rowsHost_ && focused) rows_->focus();
    } else if (rowsHost_ && body_ != rowsFrame_) {
        rowsFrame_ = body_;
        rows_->setFrame(body_);
    }
    if (rowsHost_) {
        const auto clip = relativeTo(visible, body_);
        rows_->setContentClip(clip == local(body_) ? std::nullopt : std::optional(clip));
        rows_->setScrollOffset(offsetY_);
        rows_->refreshPresentation();
    }
    const Rect horizontal{body_.x, body_.bottom(), body_.width, scrollbarThickness};
    const Rect vertical{body_.right(), body_.y, scrollbarThickness, body_.height};
    const auto horizontalClip = horizontal.intersect(clip_);
    const auto verticalClip = vertical.intersect(clip_);
    if (host_ && showHorizontal_ && !horizontalClip.empty())
        horizontal_->attachRange(host_, horizontal, {static_cast<double>(contentWidth_), body_.width,
            static_cast<double>(offsetX_), horizontalStep}, horizontalClip);
    else horizontal_->detach();
    if (host_ && showVertical_ && !verticalClip.empty())
        vertical_->attachRange(host_, vertical, {static_cast<double>(count_) * style_.rowHeight, body_.height,
            static_cast<double>(offsetY_), static_cast<double>(style_.rowHeight)}, verticalClip);
    else vertical_->detach();
}

void NativeFixedTable::resizeColumn(int column, int width) {
    if (!columns_.resize(column, width)) return;
    layout(false);
    place();
}

void NativeFixedTable::scrollTo(int x, int y) {
    x = std::clamp(x, 0, std::max(0, contentWidth_ - pixels(body_.width)));
    y = std::clamp(y, 0, std::max(0, count_ * style_.rowHeight - pixels(body_.height)));
    if (x == offsetX_ && y == offsetY_) return;
    offsetX_ = x;
    offsetY_ = y;
    place();
}

bool NativeFixedTable::scrollWheel(float x, float y, bool shift) {
    const auto delta = viewportWheelOffset(x, y, shift, false, showHorizontal_, showVertical_,
                                           horizontalStep, style_.rowHeight);
    scrollTo(offsetX_ + delta[0], offsetY_ + delta[1]);
    return delta[0] != 0 || delta[1] != 0;
}

void NativeFixedTable::setRowCount(int count) {
    count_ = count;
    layout();
    if (selection_ >= count_) selectRow(-1);
    updateRows();
    place();
}

void NativeFixedTable::updateRows() {
    if (!rows_) return;
    std::vector<ClassicPopupItem> items;
    items.reserve(static_cast<std::size_t>(count_));
    for (int row = 0; row < count_; ++row)
        items.push_back({row, rowTitle(row).toStdString(), 12, true});
    rows_->setItems(std::move(items), selection_, false);
}

void NativeFixedTable::repaintCells() { if (rows_) rows_->refreshPresentation(); }

void* NativeFixedTable::rowsView() const { return rows_ ? rows_->nativeView() : nullptr; }

bool NativeFixedTable::focusRows() {
    if (!rowsView()) return false;
    rows_->focus();
    return true;
}

void NativeFixedTable::selectRow(int row) {
    if (row == selection_ || row >= count_) return;
    if (row >= 0) revealRow(row, false);
    selection_ = row;
    if (rows_) rows_->setSelectedRow(row);
    if (const auto change = onSelectionChanged) change(row);
}

void NativeFixedTable::scrollToEnsureRowIsOnscreen(int row) {
    if (row >= 0 && row < count_) revealRow(row, true);
}

void NativeFixedTable::revealRow(int row, bool ensureVisible) {
    const auto rowHeight = style_.rowHeight;
    const auto height = std::min(pixels(body_.height), count_ * rowHeight);
    if (height <= 0) return;
    const auto top = row * rowHeight;
    if (top < offsetY_) scrollTo(offsetX_, top);
    else if (top + rowHeight > offsetY_ + height) {
        const auto whole = std::max(1, (offsetY_ + height - 1) / rowHeight - (offsetY_ + rowHeight - 1) / rowHeight);
        const auto jump = !ensureVisible && whole < count_ - 1 && row >= selection_ + whole;
        scrollTo(offsetX_, jump ? std::min(row, count_ - whole) * rowHeight : top + rowHeight - height);
    }
}

void NativeFixedTable::revealColumn(int column) {
    const auto box = columnBounds(column);
    scrollTo(pixels(std::min(box.x, std::max(static_cast<float>(offsetX_), box.right() - body_.width))), offsetY_);
}

Rect NativeFixedTable::columnBounds(int column) const {
    return {static_cast<float>(columns_.start(column)), 0, static_cast<float>(columns_.width(column)),
            static_cast<float>(style_.headerHeight)};
}

int NativeFixedTable::columnAt(float x) const {
    x += offsetX_;
    for (int column = 0; column < static_cast<int>(columns_.size()); ++column) {
        const auto box = columnBounds(column);
        if (x >= box.x && x < box.right()) return column;
    }
    return -1;
}

void NativeFixedTable::paintRow(sequence::Painter& painter, Rect bounds, int row, bool selected) const {
    if (style_.paintRow) style_.paintRow(painter, bounds, row, selected);
    else painter.fill(bounds, selected ? style_.selection : style_.rowBackground);
    for (int column = 0; column < static_cast<int>(columns_.size()); ++column) {
        const auto cell = columnBounds(column);
        const Rect box{bounds.x + cell.x, bounds.y, cell.width, bounds.height};
        if (box.intersect(painter.dirty()).empty()) continue;
        if (style_.paintCell) style_.paintCell(painter, box, row, column);
        else {
            const auto title = cellTitle_(row, column);
            painter.text({box.x + 5, box.y, box.width - 10, box.height}, title.toRawUTF8(), sequence::Font::caption,
                         style_.textHeight ? style_.textHeight(title) : 12.0f, selected ? 0xffffffff : 0xff000000);
        }
    }
}

std::vector<ClassicChoiceList::AccessibleCell> NativeFixedTable::cells(int row, Rect bounds) const {
    std::vector<ClassicChoiceList::AccessibleCell> result;
    result.reserve(columns_.size());
    for (int column = 0; column < static_cast<int>(columns_.size()); ++column) {
        const auto box = columnBounds(column);
        result.push_back({{bounds.x + box.x - offsetX_, bounds.y, box.width, bounds.height},
                          cellTitle_(row, column).toStdString()});
        if (input_.cellAccessibility) input_.cellAccessibility(row, column, result.back());
    }
    return result;
}

} // namespace desktop
