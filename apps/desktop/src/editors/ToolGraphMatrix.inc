class ToolGraphEditor::Matrix final {
    using Point = desktop::sequence::Point;
    using Rect = desktop::sequence::Rect;

    static juce::String assignmentTitle(const ToolGraphEditor& owner, int row, int column, Assignment state) {
        return owner.names_[column] + " / " + owner.groupName(row)
            + (state == Assignment::on ? " / On" : state == Assignment::partial ? " / Partial" : " / Off");
    }

    static void paintAssignmentCell(desktop::sequence::Painter& painter, Rect bounds, Assignment state, bool highlighted) {
        painter.fill(bounds, 0xffffffff);
        painter.outline(bounds, 0xff8d8d8d);
        if (state != Assignment::off)
            painter.fill(bounds.reduced(2), state == Assignment::on ? cellColour : 0xff8eabe9);
        if (highlighted) painter.outline(bounds.reduced(1), selectionColour);
    }

    class GraphHeader final {
    public:
        GraphHeader(ToolGraphEditor& owner, std::function<void()> changed)
            : owner_(owner), onLayoutChanged_(std::move(changed)) {}

        int count() const { return static_cast<int>(columns_.size()); }
        int totalWidth() const { return static_cast<int>(columnBounds(count()).x); }
        int idAt(int index) const { return columns_[static_cast<std::size_t>(index)].id; }
        bool attached() const { return surface_.attached(); }
        bool focused() const { return attached() && input_.focused(); }
        bool focus() { return attached() && input_.focus(); }

        Rect columnBounds(int index) const {
            int left = 0;
            for (int preceding = 0; preceding < index; ++preceding)
                left += columns_[static_cast<std::size_t>(preceding)].width;
            const int width = index < count() ? columns_[static_cast<std::size_t>(index)].width : 0;
            return {float(left), 0, float(width), frame_.height};
        }

        int columnAt(float x) const {
            const auto position = x + scroll_;
            int left = 0;
            for (int index = 0; index < count(); ++index) {
                const auto right = left + columns_[static_cast<std::size_t>(index)].width;
                if (position >= left && position < right) return index;
                left = right;
            }
            return -1;
        }

        void refresh() {
            cancelDrag();
            std::vector<Column> next;
            next.reserve(static_cast<std::size_t>(owner_.names_.size()));
            for (int index = 0; index < owner_.names_.size(); ++index) {
                const auto id = index + 1;
                const auto previous = indexOf(id);
                next.push_back({id, previous < 0 ? 118 : columns_[static_cast<std::size_t>(previous)].width,
                    owner_.names_[index]});
            }
            columns_ = std::move(next);
        }

        void place(void* host, Rect bounds, int offset) {
            frame_ = bounds;
            scroll_ = offset;
            if (!host || bounds.empty()) {
                input_.detach();
                surface_.detach();
                cancelDrag();
                return;
            }
            surface_.attach(host, bounds);
            input_.attach(host, bounds);
            std::vector<desktop::AppKitTableHeaderInput::Column> cells;
            for (int column = 0; column < count(); ++column) {
                auto cell = columnBounds(column);
                cell.x -= scroll_;
                const auto visible = cell.intersect({0, 0, frame_.width, frame_.height});
                if (!visible.empty()) cells.push_back({visible, columns_[static_cast<std::size_t>(column)].name.toStdString()});
            }
            input_.setColumns(cells);
            repaint();
        }

    private:
        struct Column { int id, width; juce::String name; };
        struct Drag { int id, originalIndex; float pointerInset, left; std::uint64_t revision; bool moving = false; };

        int indexOf(int id) const {
            const auto column = std::ranges::find(columns_, id, &Column::id);
            return column != columns_.end() ? static_cast<int>(column - columns_.begin()) : -1;
        }

        int gripAt(float x) const {
            for (int column = 0; column < count(); ++column)
                if (std::abs(x + scroll_ - columnBounds(column).right()) <= 3) return column;
            return -1;
        }

        void moveColumn(int id, int target) {
            const auto from = indexOf(id);
            if (from < 0 || from == target) return;
            if (from < target)
                std::rotate(columns_.begin() + from, columns_.begin() + from + 1, columns_.begin() + target + 1);
            else
                std::rotate(columns_.begin() + target, columns_.begin() + from, columns_.begin() + from + 1);
            onLayoutChanged_();
        }

        void repaint() { if (attached()) surface_.invalidate({0, 0, frame_.width, frame_.height}); }

        void paint(desktop::sequence::Painter& painter) const {
            const Rect area{0, 0, frame_.width, frame_.height};
            desktop::paintClassicHeader(painter, area);
            if (owner_.valid_ && columns_.empty())
                painter.text({7, -1, area.width - 14, area.height}, emptyGraphHint, desktop::sequence::Font::caption, 12, 0xff000000);
            const auto* drag = drag_ && drag_->moving ? &*drag_ : nullptr;
            const auto draw = [&](const Column& column, Rect bounds, bool hovered, bool pressed) {
                desktop::paintClassicHeaderColumn(painter, bounds, column.name.toRawUTF8(), hovered, pressed,
                    producerJapaneseTextHeight(column.name, 11, 13));
            };
            for (int i = 0; i < count(); ++i) {
                const auto& column = columns_[static_cast<std::size_t>(i)];
                if (drag && column.id == drag->id) continue;
                auto bounds = columnBounds(i);
                bounds.x -= scroll_;
                if (!bounds.intersect(painter.dirty()).empty())
                    draw(column, bounds, hovered_ == column.id, pressed_ == column.id);
            }
            if (drag) {
                const auto index = indexOf(drag->id);
                if (index < 0) return;
                const auto& column = columns_[static_cast<std::size_t>(index)];
                const Rect bounds{drag->left - scroll_, 0, float(column.width), frame_.height};
                painter.withOpacity(bounds, 0.8f, [&] {
                    desktop::paintClassicHeader(painter, bounds);
                    draw(column, bounds, false, true);
                });
            }
        }

        void movePointer(Point position) {
            const auto inside = position.x >= 0 && position.x < frame_.width && position.y >= 0 && position.y < frame_.height;
            const auto i = inside && gripAt(position.x) < 0 ? columnAt(position.x) : -1;
            hovered_ = i >= 0 ? idAt(i) : 0;
            repaint();
        }

        void pressPointer(Point position, std::optional<Point> contextMenu) {
            const auto index = columnAt(position.x);
            const auto column = index >= 0 ? std::optional<std::size_t>(static_cast<std::size_t>(idAt(index) - 1)) : std::nullopt;
            owner_.selectTool(column);
            if (contextMenu) {
                owner_.toolMenu(column, contextMenu);
                return;
            }

            cancelDrag();
            movePointer(position);
            resizing_ = gripAt(position.x);
            if (resizing_ >= 0) widthAtPress_ = columns_[static_cast<std::size_t>(resizing_)].width;
            else if (index >= 0) {
                const auto bounds = columnBounds(index);
                pressed_ = idAt(index);
                drag_ = Drag{pressed_, index, position.x + scroll_ - bounds.x, bounds.x, owner_.document->revision()};
            }
            repaint();
        }

        void dragPointer(Point position, int deltaX, bool moved) {
            if (!moved) return;
            if (resizing_ >= 0) {
                auto& column = columns_[static_cast<std::size_t>(resizing_)];
                const auto width = std::clamp(widthAtPress_ + deltaX, 72, 320);
                if (width != column.width) {
                    column.width = width;
                    onLayoutChanged_();
                }
                return;
            }
            if (!drag_) return;
            if (drag_->revision != owner_.document->revision() || position.y < -50 || position.y >= frame_.height + 50) {
                cancelDrag();
                return;
            }
            drag_->moving = true;
            const auto id = drag_->id;
            const auto width = columns_[static_cast<std::size_t>(indexOf(id))].width;
            const auto maximum = static_cast<float>(std::max(0, totalWidth() - width));
            drag_->left = std::clamp(position.x + scroll_ - drag_->pointerInset, 0.0f, maximum);
            int target = 0;
            int left = 0;
            for (const auto& column : columns_) {
                if (column.id == id) continue;
                if (drag_->left < left + column.width / 2.0) break;
                left += column.width;
                ++target;
            }
            moveColumn(id, target);
            repaint();
        }

        void releasePointer(Point position, int deltaX, bool moved) {
            if (drag_) dragPointer(position, deltaX, moved);
            const auto drag = std::exchange(drag_, std::nullopt);
            input_.stopWatchingEscape();
            resizing_ = -1;
            pressed_ = 0;
            movePointer(position);
            if (drag && drag->moving) commitDrag(owner_, drag->revision, drag->id, indexOf(drag->id));
        }

        void handlePointer(const desktop::AppKitTableHeaderInput::Event& event) {
            using Phase = desktop::AppKitTableHeaderInput::Phase;
            const auto deltaX = juce::roundToInt(event.deltaX);
            switch (event.phase) {
                case Phase::move: movePointer(event.local); break;
                case Phase::exit: hovered_ = 0; repaint(); break;
                case Phase::press:
                    pressPointer(event.local, event.contextMenu ? std::optional(event.screen) : std::nullopt);
                    if (!event.contextMenu && event.clicks == 2 && columnAt(event.local.x) >= 0) {
                        cancelDrag();
                        owner_.showToolProperties();
                    }
                    break;
                case Phase::drag: dragPointer(event.local, deltaX, event.moved); break;
                case Phase::release: releasePointer(event.local, deltaX, event.moved); break;
            }
        }

        bool cancelDrag() {
            const auto drag = std::exchange(drag_, std::nullopt);
            input_.stopWatchingEscape();
            resizing_ = -1;
            pressed_ = 0;
            if (drag && drag->moving) moveColumn(drag->id, drag->originalIndex);
            repaint();
            return drag && drag->moving;
        }

        ToolGraphEditor& owner_;
        const std::function<void()> onLayoutChanged_;
        std::vector<Column> columns_;
        std::optional<Drag> drag_;
        Rect frame_;
        int scroll_ = 0, hovered_ = 0, pressed_ = 0, resizing_ = -1, widthAtPress_ = 0;
        desktop::sequence::View surface_{[this](auto& painter) { paint(painter); },
            {"Unavailable", {}, false, "PRODUCER_TOOLGRAPH_HEADER_SURFACE_FAILURE", "ToolGraph column heading"}};
        desktop::AppKitTableHeaderInput input_{"Tool columns", {
            .pointer = [this](const auto& event) { handlePointer(event); },
            .resizeCursor = [this](float x) { return resizing_ >= 0 || gripAt(x) >= 0; },
            .cancelDrag = [this] {
                return drag_ && drag_->moving && cancelDrag();
            }}};
    };

public:
    explicit Matrix(ToolGraphEditor& owner) : owner_(owner) {}

    void refresh() {
        header_.refresh();
        layout();
    }

    void place(void* host, Rect frame) {
        host_ = host;
        bounds_ = frame;
        layout();
    }

    Rect bounds() const { return bounds_; }
    Rect rowsBounds() const { return rowsFrame_; }
    bool hasNativeColumnHeader() const { return header_.attached(); }
    bool nativeHeaderFocused() const { return header_.focused(); }
    bool focusNativeHeader() { return header_.focus(); }
    bool nativeInputFocused() const { return host_ && cellInput_.focused(); }
    void focusNativeInput() { if (host_) cellInput_.focus(); }
    void* nativeAssignmentView() const { return host_ && header_.count() > 0 ? cellInput_.nativeView() : nullptr; }

    void revealGroupScroll(int offset) { setOffset(offsetX_, offset); }

    void dropVelocityTool(Point position) {
        const auto column = header_.columnAt(position.x - headerFrame_.x);
        const auto insertAt = column >= 0 ? static_cast<std::size_t>(header_.idAt(column) - 1) : owner_.tools_.size();
        const auto inside = position.x >= rowsFrame_.x && position.x < rowsFrame_.right()
            && position.y >= rowsFrame_.y && position.y < rowsFrame_.bottom();
        const auto row = inside ? static_cast<int>(position.y - rowsFrame_.y + offsetY_) / graphRowHeight : -1;
        owner_.insertTool(insertAt, row >= 0 ? row + owner_.firstGroupRow() : owner_.group_);
    }

    void syncAssignmentRows() {
        if (!host_ || rowsFrame_.empty()) {
            cellInput_.detach();
            rowsSurface_.detach();
            return;
        }
        rowsSurface_.attach(host_, rowsFrame_);
        cellInput_.attach(host_, rowsFrame_);
        const Rect size{0, 0, rowsFrame_.width, rowsFrame_.height};
        std::vector<AssignmentCells::Cell> cells;
        visitVisibleAssignments([&](auto address, auto bounds) {
            const auto state = owner_.assignment(address.row, static_cast<std::size_t>(address.column));
            cells.push_back({address, bounds.intersect(size), assignmentTitle(owner_, address.row, address.column, state).toStdString()});
        });
        cellInput_.setCells(std::move(cells));
        rowsSurface_.invalidate(size);
    }

private:
    using AssignmentCells = desktop::AppKitAssignmentCells;
    using Scrollbar = desktop::AppKitHorizontalScrollbar;
    static constexpr int railWidth = 18;

    int rowCount() const { return owner_.groupRowCount(); }

    void layout() {
        auto area = bounds_.reduced(1);
        headerFrame_ = area.removeFromTop(graphRowHeight);
        const auto width = header_.totalWidth();
        const auto height = rowCount() * graphRowHeight;
        const bool canShowBars = area.width > railWidth && area.height > railWidth;
        const bool showVertical = canShowBars && (height > area.height || (width > area.width && height > area.height - railWidth));
        const bool showHorizontal = canShowBars && width > area.width - (showVertical ? railWidth : 0);
        verticalFrame_ = showVertical ? area.removeFromRight(railWidth) : Rect{};
        horizontalFrame_ = showHorizontal ? area.removeFromBottom(railWidth) : Rect{};
        if (!verticalFrame_.empty()) verticalFrame_.height = area.height;
        rowsFrame_ = area;
        rowsFrame_.height = std::min(area.height, static_cast<float>(height));
        if (host_ && !bounds_.empty()) {
            outline_.attach(host_, bounds_);
            outline_.invalidate({0, 0, bounds_.width, bounds_.height});
        } else outline_.detach();
        updateViewport();
    }

    void setOffset(int x, int y) {
        if (x == offsetX_ && y == offsetY_) return;
        offsetX_ = x;
        offsetY_ = y;
        updateViewport();
    }

    void updateViewport() {
        const int height = rowCount() * graphRowHeight;
        const int width = header_.totalWidth();
        offsetX_ = std::clamp(offsetX_, 0, std::max(0, width - static_cast<int>(rowsFrame_.width)));
        offsetY_ = std::clamp(offsetY_, 0, std::max(0, height - static_cast<int>(rowsFrame_.height)));
        header_.place(host_, headerFrame_, offsetX_);
        syncAssignmentRows();
        if (host_ && !verticalFrame_.empty())
            vertical_.attachRange(host_, verticalFrame_, {double(height), rowsFrame_.height, double(offsetY_), graphRowHeight}, bounds_);
        else vertical_.detach();
        if (host_ && !horizontalFrame_.empty())
            horizontal_.attachRange(host_, horizontalFrame_, {double(width), rowsFrame_.width, double(offsetX_), 20}, bounds_);
        else horizontal_.detach();
        owner_.syncGroupScroll(offsetY_);
        if (host_) owner_.syncDirectKeyViews();
    }

    bool scrollWheel(float x, float y, bool shift) {
        const auto [deltaX, deltaY] = desktop::viewportWheelOffset(x, y, shift, false,
            !horizontalFrame_.empty(), !verticalFrame_.empty(), 20, graphRowHeight);
        if (deltaX == 0 && deltaY == 0) return false;
        setOffset(offsetX_ + deltaX, offsetY_ + deltaY);
        return true;
    }

    template<typename Visitor>
    void visitVisibleAssignments(Visitor&& visit) const {
        const Rect visible{0, 0, rowsFrame_.width, rowsFrame_.height};
        const auto first = offsetY_ / graphRowHeight;
        const auto last = std::min(rowCount(), first + static_cast<int>(rowsFrame_.height) / graphRowHeight + 2);
        for (int row = first; row < last; ++row) {
            for (int column = 0; column < header_.count(); ++column) {
                auto cell = header_.columnBounds(column);
                cell.x -= offsetX_;
                cell.y = static_cast<float>(row * graphRowHeight - offsetY_);
                cell.height = graphRowHeight;
                if (!cell.intersect(visible).empty())
                    visit(AssignmentCells::Address{row + owner_.firstGroupRow(), header_.idAt(column) - 1}, cell);
            }
        }
    }

    std::optional<AssignmentCells::Address> navigate(AssignmentCells::Address from, AssignmentCells::Navigation step) {
        auto row = from.row - owner_.firstGroupRow();
        int column = 0;
        while (column < header_.count() && header_.idAt(column) != from.column + 1) ++column;
        if (column == header_.count()) column = 0;
        switch (step) {
            case AssignmentCells::Navigation::previous:
                if (--column < 0) { column = header_.count() - 1; --row; }
                break;
            case AssignmentCells::Navigation::next:
                if (++column >= header_.count()) { column = 0; ++row; }
                break;
            case AssignmentCells::Navigation::left: --column; break;
            case AssignmentCells::Navigation::right: ++column; break;
            case AssignmentCells::Navigation::up: --row; break;
            case AssignmentCells::Navigation::down: ++row; break;
        }
        if (!juce::isPositiveAndBelow(row, rowCount()) || !juce::isPositiveAndBelow(column, header_.count())) return {};
        const auto cell = header_.columnBounds(column);
        const auto left = std::min(cell.x, std::max(static_cast<float>(offsetX_), cell.right() - rowsFrame_.width));
        const auto top = static_cast<float>(row * graphRowHeight);
        const auto y = std::min(top, std::max(static_cast<float>(offsetY_), top + graphRowHeight - rowsFrame_.height));
        setOffset(static_cast<int>(left), static_cast<int>(y));
        return AssignmentCells::Address{row + owner_.firstGroupRow(), header_.idAt(column) - 1};
    }

    static void commitDrag(ToolGraphEditor& owner, std::uint64_t revision, int id, int to) {
        if (to < 0 || id - 1 == to) return;
        juce::MessageManager::callAsync([safe = Reference(&owner), revision, id, to] {
            if (!safe) return;
            if (safe->document->revision() == revision)
                safe->moveTool(static_cast<std::size_t>(id - 1), static_cast<std::size_t>(to));
            else safe->refreshDocument();
        });
    }

    ToolGraphEditor& owner_;
    void* host_ = nullptr;
    Rect bounds_, headerFrame_, rowsFrame_, verticalFrame_, horizontalFrame_;
    int offsetX_ = 0, offsetY_ = 0;
    GraphHeader header_{owner_, [this] { layout(); }};
    desktop::sequence::View outline_{[this](auto& painter) {
        painter.outline({0, 0, bounds_.width, bounds_.height}, 0xff808080);
    }, {.surfaceName = "ToolGraph matrix outline"}};
    desktop::sequence::View rowsSurface_{[this](auto& painter) {
        painter.fill({0, 0, rowsFrame_.width, rowsFrame_.height}, 0xffffffff);
        visitVisibleAssignments([&](auto address, auto bounds) {
            if (bounds.intersect(painter.dirty()).empty()) return;
            const auto column = static_cast<std::size_t>(address.column);
            paintAssignmentCell(painter, bounds, owner_.assignment(address.row, column),
                cellInput_.highlighted(address) || owner_.tool_ == column);
        });
    }, {"Unavailable", {}, false, "PRODUCER_TOOLGRAPH_ROWS_SURFACE_FAILURE", "ToolGraph assignment rows"}};
    desktop::AppKitVerticalScrollbar vertical_{"Tool assignments vertical scroll",
        [this](double offset) { setOffset(offsetX_, juce::roundToInt(offset)); }, "ToolGraph assignment vertical scrollbar",
        Scrollbar::ArrowExtent::extended, graphRowHeight};
    Scrollbar horizontal_{"Tool assignments horizontal scroll",
        [this](double offset) { setOffset(juce::roundToInt(offset), offsetY_); }, Scrollbar::WheelAxis::horizontal,
        "ToolGraph assignment horizontal scrollbar", Scrollbar::ArrowExtent::extended, 20};
    AssignmentCells cellInput_{AssignmentCells::Actions{
        .activate = [this](auto address) { owner_.toggleAssignment(address.row, static_cast<std::size_t>(address.column)); },
        .contextMenu = [this](auto address, auto screen) { owner_.toolMenu(static_cast<std::size_t>(address.column), screen); },
        .navigate = [this](auto from, auto step) { return navigate(from, step); },
        .leave = [this](bool backwards) {
            desktop::NativeAppKitWindow::focusSiblingView(cellInput_.nativeView(), backwards);
        },
        .scroll = [this](float x, float y, bool shift) { return scrollWheel(x, y, shift); },
        .redraw = [this] { if (rowsSurface_.attached()) rowsSurface_.invalidate({0, 0, rowsFrame_.width, rowsFrame_.height}); }
    }};
};
