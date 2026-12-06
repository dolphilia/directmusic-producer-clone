class ToolGraphEditor::ListHeading final {
public:
    explicit ListHeading(std::string caption) : caption_(std::move(caption)) {}

    void place(void* host, desktop::sequence::Rect frame) {
        size_ = {0, 0, frame.width, frame.height};
        if (!host || frame.empty()) {
            surface_.detach();
            labels_.detach();
            return;
        }
        surface_.attach(host, frame);
        surface_.invalidate(size_);
        const desktop::AppKitControlButtons::Label label{frame, caption_};
        labels_.setLabels(host, std::span(&label, 1));
    }

private:
    const std::string caption_;
    desktop::sequence::Rect size_;
    desktop::AppKitControlButtons labels_{std::span<const std::string>{}, {}, {}, false};
    desktop::sequence::View surface_{[this](auto& painter) {
        painter.fill(size_, 0xffd4d0c8);
        painter.text({5, 1, size_.width - 10, size_.height - 2}, caption_, desktop::sequence::Font::caption, 12, 0xff000000);
    }, {"Heading unavailable", {}, false, "PRODUCER_TOOLGRAPH_HEADING_SURFACE_FAILURE", "ToolGraph list heading"}};
};

class ToolGraphEditor::Groups final {
public:
    explicit Groups(ToolGraphEditor& owner) : owner_(owner) {}

    void place(void* host, desktop::sequence::Rect frame) {
        heading_.place(host, frame.removeFromTop(graphRowHeight));
        bounds_ = frame;
        if (!host || frame.empty() || frame.height < graphRowHeight) {
            if (host_) list_.detach();
            host_ = nullptr;
        } else if (host == host_) {
            list_.setFrame(frame);
        } else {
            list_.detach();
            host_ = list_.attach(host, frame) ? host : nullptr;
        }
    }

    void refresh() {
        std::vector<desktop::ClassicPopupItem> items;
        const auto first = owner_.firstGroupRow();
        for (int row = 0; row < owner_.groupRowCount(); ++row)
            items.push_back({row, owner_.groupName(row + first).toStdString(), 12, true});
        list_.setItems(std::move(items), owner_.valid_ ? owner_.group_ - first : -1, false);
    }

    void selectRow(int row) {
        list_.setSelectedRows({row}, false);
        setActiveGroup(list_.selectedRow());
    }

    void selectAll() {
        std::vector<int> rows;
        for (int row = 1 - owner_.firstGroupRow(); row < owner_.groupRowCount(); ++row) rows.push_back(row);
        list_.setSelectedRows(rows, false);
        setActiveGroup(list_.selectedRow());
    }

    std::vector<std::size_t> selectedGroups() const {
        std::vector<std::size_t> result;
        for (const int row : list_.selectedRows()) {
            const auto group = row + owner_.firstGroupRow();
            if (group > 0) result.push_back(static_cast<std::size_t>(group - 1));
        }
        return result;
    }

    desktop::sequence::Rect bounds() const { return bounds_; }
    bool hasFocus() const { return host_ && list_.hasKeyboardFocus(); }
    void focus() { if (host_) list_.focus(); }
    bool restoreNativeFocus() { focus(); return hasFocus(); }
    void* nativeView() const { return host_ ? list_.nativeView() : nullptr; }
    void setScrollOffset(int offset) { if (host_) list_.setScrollOffset(offset); }

private:
    void setActiveGroup(int row) {
        owner_.group_ = row >= 0 ? row + owner_.firstGroupRow() : 0;
        owner_.syncControls();
    }

    void editSelectedGroup(int row) {
        const auto group = row + owner_.firstGroupRow();
        if (row >= 0 && row < owner_.groupRowCount() && group > 0)
            owner_.editGroup(static_cast<std::size_t>(group - 1));
    }

    bool shortcut(desktop::ClassicChoiceList::Shortcut key) {
        if (key.option || key.control || !owner_.valid_) return false;
        if (key.command && !key.shift && key.code == 0) {
            selectAll();
            return true;
        }
        if (key.command && key.shift && key.code == 34) {
            owner_.editGroup({});
            return true;
        }
        if (!key.command && !key.shift && (key.code == 51 || key.code == 117)) {
            owner_.removeGroups(selectedGroups());
            return true;
        }
        return false;
    }

    ToolGraphEditor& owner_;
    void* host_ = nullptr;
    desktop::sequence::Rect bounds_;
    ListHeading heading_{"PChannel Group"};
    desktop::ClassicChoiceList list_{{
        .label = "PChannel Group", .rowHeight = graphRowHeight, .row = graphListStyle,
        .failureVariable = "PRODUCER_TOOLGRAPH_GROUPS_SURFACE_FAILURE", .surfaceName = "ToolGraph PChannel groups",
        .unavailableStatus = "PChannel groups unavailable", .viewportColour = 0xffffffff,
        .tooltipsForRows = true, .multipleSelection = true, .framed = true,
        .scrollbarLabel = "PChannel Group vertical scroll", .onDoubleClick = [this](int row) { editSelectedGroup(row); },
        .classicScrollbar = true, .frameColour = 0xff808080,
        .onActivate = [this](int row) { editSelectedGroup(row); }, .documentKeyLoop = true,
        .onShortcut = [this](auto key) { return shortcut(key); },
        .onContextMenu = [this](int row, auto screen) {
            owner_.groupMenu(row < 0 ? 0 : row + owner_.firstGroupRow(), screen);
        }, .contextMenuOnBackground = true,
        .onScroll = [this](int offset) { owner_.scrollAssignmentsTo(offset); }
    }, [this](int row) { setActiveGroup(row); }};
};

class ToolGraphEditor::Palette final {
public:
    explicit Palette(ToolGraphEditor& owner) : owner_(owner) { list_.setItems({{0, velocityToolLabel, 12, true}}, -1); }

    void place(void* host, desktop::sequence::Rect frame) {
        heading_.place(host, frame.removeFromTop(graphRowHeight));
        bounds_ = frame;
        if (!host || frame.empty() || frame.height < graphRowHeight) {
            if (host_) detach();
        } else if (host == host_) {
            list_.setFrame(frame);
        } else {
            detach();
            host_ = list_.attach(host, frame) ? host : nullptr;
        }
    }

    desktop::sequence::Rect bounds() const { return bounds_; }
    void* nativeView() const { return host_ ? list_.nativeView() : nullptr; }
    bool snapshotDrag(const juce::File& file) const {
        return file.getParentDirectory().createDirectory() && preview_.writePNG(file.getFullPathName().toRawUTF8());
    }

private:
    using Point = desktop::sequence::Point;
    using Rect = desktop::sequence::Rect;
    struct Drag { Rect bounds; Point offset; std::uint64_t revision; };

    void detach() {
        drag_.reset();
        preview_.close();
        list_.detach();
        host_ = nullptr;
    }

    void insertTool(int row) {
        if (row == 0) owner_.insertTool(owner_.tools_.size(), owner_.group_);
    }

    void handleDrag(const desktop::ClassicChoiceList::RowDrag& event) {
        using Phase = desktop::ClassicChoiceList::RowDrag::Phase;
        if (event.phase == Phase::begin) {
            if (!host_ || event.rowBounds.empty() || !owner_.valid_) return;
            const auto row = event.rowBounds;
            const Point offset{std::clamp(row.x - event.pointer.x, -row.width, 0.0f),
                               std::clamp(row.y - event.pointer.y, -row.height, 0.0f)};
            drag_ = Drag{{event.pointer.x + offset.x, event.pointer.y + offset.y, row.width, row.height},
                offset, owner_.document->revision()};
            const Rect size{0, 0, row.width, row.height};
            preview_.show(host_, drag_->bounds, [size, selected = list_.selectedRow() == event.row](auto& painter) {
                painter.withOpacity(size, 0.6f, [&] {
                    desktop::paintClassicChoiceRow(painter, size, velocityToolLabel, selected, true, graphListStyle, 12);
                });
            }, {"Tool drag unavailable", {}, false, "PRODUCER_TOOLGRAPH_PALETTE_DRAG_SURFACE_FAILURE",
                "ToolGraph palette drag"}, [this] { finishDrag(false); });
        } else if (event.phase == Phase::move && drag_) {
            drag_->bounds.x = event.pointer.x + drag_->offset.x;
            drag_->bounds.y = event.pointer.y + drag_->offset.y;
            preview_.move(drag_->bounds);
        } else if (event.phase == Phase::end) {
            releaseDrag(event.pointer);
        }
    }

    void releaseDrag(Point);
    void finishDrag(bool accepted) {
        const auto previous = std::exchange(drag_, {});
        if (!previous) return;
        auto* view = nativeView();
        if (accepted || !view) {
            preview_.dismiss();
            return;
        }
        const auto area = desktop::NativeAppKitWindow::viewBoundsOnScreen(view, {0, 0, bounds_.width, bounds_.height});
        const auto shape = previous->bounds;
        preview_.dismiss(Rect{area.x + (area.width - shape.width) / 2, area.y + (area.height - shape.height) / 2,
            shape.width, shape.height});
    }

    ToolGraphEditor& owner_;
    void* host_ = nullptr;
    Rect bounds_;
    std::optional<Drag> drag_;
    desktop::NativeDragPreview preview_;
    ListHeading heading_{"Tool Palette"};
    desktop::ClassicChoiceList list_{{
        .label = "Tool Palette", .rowHeight = graphRowHeight, .row = graphListStyle,
        .failureVariable = "PRODUCER_TOOLGRAPH_PALETTE_SURFACE_FAILURE", .surfaceName = "ToolGraph palette",
        .unavailableStatus = "Tool Palette unavailable", .viewportColour = 0xffffffff, .framed = true,
        .onDoubleClick = [this](int row) { insertTool(row); }, .singleSelectionKeyboard = true,
        .frameColour = 0xff808080, .onActivate = [this](int row) { insertTool(row); }, .documentKeyLoop = true,
        .activateOnSingleClick = false, .onRowDrag = [this](const auto& event) { handleDrag(event); }
    }, {}};
};
