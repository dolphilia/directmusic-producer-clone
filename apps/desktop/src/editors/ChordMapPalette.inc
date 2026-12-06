class ChordMapEditor::Palette final {
public:
    explicit Palette(ChordMapEditor& editor)
        : editor_(editor), list_({
            .label = "Chord Palette", .rowHeight = paletteRowHeight, .row = {},
            .failureVariable = "PRODUCER_CHORD_MAP_PALETTE_SURFACE_FAILURE",
            .surfaceName = "ChordMap Palette", .unavailableStatus = "ChordMap Palette unavailable",
            .viewportColour = 0xffdfdcf5,
            .paintRow = [this](auto& painter, auto bounds, int row, bool selected) {
                if (juce::isPositiveAndBelow(row, count()))
                    paintRow(painter, bounds, rowName(row).toRawUTF8(), blackKey(row), selected);
            },
            .singleSelectionKeyboard = true, .showScrollbar = false, .frameInset = 0, .documentKeyLoop = true,
            .onScroll = [this](int offset) { setOffset(offset); },
            .activateOnSingleClick = false,
            .onRowDrag = [this](const auto& event) { handleDrag(event); },
            .onWheel = [this](float x, float y, bool shift) {
                const auto delta = desktop::viewportWheelOffset(x, y, shift, false, false, true, 16, 16)[1];
                setOffset(offset_ + delta);
                return delta != 0;
            }
          }, [this](int row) {
              selection_ = row;
              if (juce::isPositiveAndBelow(row, count())) editor_.paletteIndex_ = paletteIndex(row);
          }) {}

    void refresh() {
        if (selection_ >= count()) selection_ = -1;
        std::vector<desktop::ClassicPopupItem> items;
        items.reserve(static_cast<std::size_t>(count()));
        for (int row = 0; row < count(); ++row)
            items.push_back({row, rowName(row).toStdString(), 14, true});
        list_.setItems(std::move(items), selection_, false);
        setOffset(offset_);
    }

    void setBounds(seq::Rect bounds) {
        bounds_ = bounds;
        setOffset(offset_);
    }

    void present(void* host, seq::Point origin, seq::Rect clip) {
        const auto frame = bounds_.translated(origin);
        const auto visible = frame.intersect(clip);
        auto* target = host && !visible.empty() ? host : nullptr;
        if (target != host_) {
            const bool restoreFocus = list_.hasKeyboardFocus();
            list_.detach();
            host_ = target && list_.attach(target, frame) ? target : nullptr;
            if (host_ && restoreFocus) list_.focus();
        } else if (host_) list_.setFrame(frame);
        if (!host_) {
            drag_.reset();
            preview_.close();
            return;
        }
        list_.setContentClip(visible.translated({-frame.x, -frame.y}));
        list_.setScrollOffset(offset_);
    }

    void setOffset(int offset) {
        offset = std::clamp(offset, 0, std::max(0, count() * paletteRowHeight - juce::roundToInt(bounds_.height)));
        if (offset_ == offset) return;
        offset_ = offset;
        if (host_) list_.setScrollOffset(offset_);
        if (editor_.detailsVisible_ || editor_.syncingPathScroll_) return;
        const juce::ScopedValueSetter sync(editor_.syncingPathScroll_, true);
        auto& path = *editor_.graphViewport_;
        path.setViewPosition(path.getViewPositionX(), offset_);
    }

    void* nativeKeyView() const { return list_.nativeView(); }

    void deselectAllRows() {
        selection_ = -1;
        list_.setSelectedRow(selection_);
    }

private:
    struct Drag {
        int row;
        std::uint64_t revision;
        seq::Rect home;
        seq::Point inset;
        bool started = false;
    };

    int count() const { return static_cast<int>(editor_.view_.palette.size()); }
    std::size_t paletteIndex(int row) const { return static_cast<std::size_t>(count() - 1 - row); }
    const dm::ChordMapChord& chordAt(int row) const { return editor_.view_.palette[paletteIndex(row)]; }
    juce::String rowName(int row) const { return chordLabel(chordAt(row), true); }

    static void paintRow(seq::Painter& painter, seq::Rect bounds, std::string_view caption, bool black, bool selected) {
        painter.fill(bounds, selected ? 0xff0066b8 : black ? 0xff000000 : 0xfffbfbe7);
        painter.fill({bounds.x, bounds.bottom()-1, bounds.width, 1}, 0xff000000);
        painter.text({bounds.x+4, bounds.y, bounds.width-6, bounds.height}, caption, seq::Font::caption,
                     14, black || selected ? 0xffffffff : 0xff000000);
    }

    bool blackKey(int row) const {
        const auto& chord = chordAt(row);
        const auto root = chord.subChords.empty() ? 0 : chord.subChords.front().harmony.root;
        constexpr unsigned blackKeys = (1u<<1)|(1u<<3)|(1u<<6)|(1u<<8)|(1u<<10);
        return (blackKeys & (1u << (root % 12))) != 0;
    }

    static seq::Point rounded(seq::Point point) { return {std::round(point.x), std::round(point.y)}; }

    void handleDrag(const desktop::ClassicChoiceList::RowDrag& event) {
        using Phase = desktop::ClassicChoiceList::RowDrag::Phase;
        const auto point = rounded(event.pointer);
        if (event.phase == Phase::end) {
            const auto drag = std::exchange(drag_, {});
            if (!drag || !drag->started) return;
            const auto accepted = drag->revision == editor_.document->revision()
                && editor_.dropPaletteChord(paletteIndex(drag->row), point);
            preview_.dismiss(accepted ? std::nullopt : std::optional(drag->home));
            return;
        }
        if (event.phase == Phase::begin) {
            const auto origin = rounded(event.origin);
            const seq::Rect home{std::round(event.rowBounds.x), std::round(event.rowBounds.y),
                std::round(event.rowBounds.width), std::round(event.rowBounds.height)};
            drag_ = Drag{event.row, editor_.document->revision(), home, {origin.x-home.x, origin.y-home.y}};
        }
        if (!drag_) return;
        if (drag_->revision != editor_.document->revision()) {
            cancelDrag();
            return;
        }
        const seq::Rect frame{point.x-drag_->inset.x, point.y-drag_->inset.y, drag_->home.width, drag_->home.height};
        if (drag_->started) {
            preview_.move(frame);
            return;
        }
        const auto row = drag_->row;
        const seq::Rect shape{0, 0, frame.width, frame.height};
        const auto name = rowName(row).toStdString();
        drag_->started = true;
        preview_.show(list_.nativeView(), frame, [shape, name, black = blackKey(row)](auto& painter) {
            painter.withOpacity(shape, 0.6f, [&] { paintRow(painter, shape, name, black, true); });
        }, {"ChordMap Palette drag unavailable", {}, false, "PRODUCER_CHORD_MAP_PALETTE_DRAG_FAILURE",
            "ChordMap Palette drag"}, [this] { cancelDrag(); });
    }

    void cancelDrag() {
        const auto drag = std::exchange(drag_, {});
        if (drag && drag->started) preview_.dismiss(drag->home);
    }

    ChordMapEditor& editor_;
    desktop::ClassicChoiceList list_;
    desktop::NativeDragPreview preview_;
    std::optional<Drag> drag_;
    void* host_ = nullptr;
    seq::Rect bounds_;
    int offset_ = 0, selection_ = -1;
};
