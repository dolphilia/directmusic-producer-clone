class BandEditor::Keyboard final {
public:
    explicit Keyboard(BandEditor& owner) : owner_(owner) {}

    void place(void* host, seq::Rect frame, seq::Rect viewport) {
        size_ = {0, 0, frame.width, frame.height};
        auto clip = frame.intersect(viewport);
        clip.x -= frame.x;
        clip.y -= frame.y;
        if (host && !clip.empty()) {
            surface_.attach(host, frame);
            input_.attach(host, frame, clip);
            repaint();
        } else {
            input_.detach();
            surface_.detach();
        }
    }

    void repaint() { if (surface_.attached()) surface_.invalidate(size_); }

private:
    void paint(seq::Painter& painter) const {
        painter.fill(size_, 0xffd4d0c8);
        if (!owner_.valid_ || owner_.selected_ >= owner_.band_.instruments.size()) return;
        const auto& instrument = owner_.band_.instruments[owner_.selected_];
        const auto mask = preview_.value_or(instrument.keys);
        const float width = size_.width / 128.0f;
        for (unsigned key = 0; key < 128; ++key) {
            const auto pc = key % 12;
            const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
            const bool selected = producer::music::contains(mask, key) && (preview_ || (instrument.flags & 0x10));
            const auto colour = selected ? (black ? 0xff607ca4 : 0xffa8c2e8) : (black ? 0xff000000 : 0xffffffff);
            painter.fill({key * width, 0, std::max(1.0f, width - 1), size_.height}, colour, true);
        }
    }

    unsigned key(float x) const {
        return static_cast<unsigned>(std::clamp(static_cast<int>(x * 128.0f / std::max(1.0f, size_.width)), 0, 127));
    }

    void select(unsigned at) {
        preview_ = producer::music::KeyMask{};
        for (auto note = std::min(*start_, at); note <= std::max(*start_, at); ++note)
            (*preview_)[note / 32] |= std::uint32_t(1) << (note % 32);
        repaint();
    }

    bool press(float x, bool toggleOne) {
        if (!owner_.valid_ || owner_.selected_ >= owner_.band_.instruments.size()) return false;
        start_ = key(x);
        toggle_ = toggleOne;
        instrument_ = owner_.selected_;
        revision_ = owner_.document->revision();
        if (toggle_) {
            preview_ = owner_.band_.instruments[instrument_].keys;
            (*preview_)[*start_ / 32] ^= std::uint32_t(1) << (*start_ % 32);
            repaint();
        } else select(*start_);
        return true;
    }

    void release() {
        if (!start_ || !preview_) return;
        const auto mask = *preview_;
        cancel();
        if (revision_ != owner_.document->revision()) return;
        owner_.commit("Band Download Keys", [&](auto& band) {
            auto instrument = dm::inspectBand(band).instruments.at(instrument_);
            instrument.keys = mask;
            instrument.flags |= 0x10;
            dm::changeBandInstrument(band, instrument_, instrument);
        });
    }

    void cancel() {
        start_.reset();
        preview_.reset();
        repaint();
    }

    BandEditor& owner_;
    seq::Rect size_;
    std::optional<unsigned> start_;
    std::optional<producer::music::KeyMask> preview_;
    std::size_t instrument_ = 0;
    std::uint64_t revision_ = 0;
    bool toggle_ = false;
    seq::View surface_{[this](auto& painter) { paint(painter); }, {"Band DLS keys unavailable", {}, false,
        "PRODUCER_BAND_KEYS_SURFACE_FAILURE", "Band DLS keys"}};
    desktop::AppKitEditorPointer input_{"Band DLS download keys",
        "Drag a range; Command-click toggles one key. Whole DLS Regions intersecting the selected keys are loaded.", {
            .press = [this](auto event) { return press(std::round(event.local.x), event.toggle); },
            .drag = [this](auto event) { if (start_ && !toggle_) select(key(std::round(event.local.x))); },
            .release = [this](auto) { release(); }, .cancel = [this] { cancel(); },
            .scroll = [this](float x, float y, bool shift) { return owner_.scrollDirectEditor({}, x, y, shift); }
        }};
};

class BandEditor::Mixer final {
public:
    explicit Mixer(BandEditor& owner) : owner_(owner) {}

    void place(void* host, seq::Rect frame, seq::Rect viewport) {
        size_ = {0, 0, frame.width, frame.height};
        auto clip = frame.intersect(viewport);
        clip.x -= frame.x;
        clip.y -= frame.y;
        if (host && !clip.empty()) {
            surface_.attach(host, frame);
            input_.attach(host, frame, clip);
            repaint();
        } else {
            input_.detach();
            surface_.detach();
        }
    }

    void repaint() { if (surface_.attached()) surface_.invalidate(size_); }

private:
    seq::Rect travel() const { return {12, 10, size_.width - 24, size_.height - 20}; }
    seq::Point position(int pan, int volume) const {
        const auto grid = travel();
        return {grid.x + grid.width * pan / 127.0f, grid.bottom() - grid.height * volume / 127.0f};
    }
    seq::Rect marker(const dm::BandInstrument& instrument) const {
        const auto p = preview_ && original_ && original_->pchannel == instrument.pchannel
            ? position(preview_->first, preview_->second) : position(instrument.pan, instrument.volume);
        return {std::round(p.x - 12), std::round(p.y - 10), 24, 20};
    }

    void paint(seq::Painter& painter) const {
        if (size_.empty()) return;
        painter.fill(size_, 0xffbfbfbf);
        const auto grid = [&](std::uint32_t colour, float offset) {
            for (auto x = 8 + offset; x < size_.right() - 1; x += 8) painter.fill({x, 0, 1, size_.height}, colour);
            for (auto y = 8 + offset; y < size_.bottom() - 1; y += 8) painter.fill({0, y, size_.width, 1}, colour);
        };
        grid(0xffd5d5d5, 1);
        grid(0xff9b9b9b, 0);
        const auto centre = position(63, 63);
        painter.fill({std::round(centre.x), 0, 1, size_.height}, 0xff8e895c);
        painter.fill({0, std::round(centre.y), size_.width, 1}, 0xff8e895c);
        painter.outline(size_, 0xff777777);
        if (!owner_.valid_) return;
        const auto& instruments = owner_.band_.instruments;
        const auto draw = [&](const auto& instrument, bool selected) {
            const auto box = marker(instrument);
            painter.fill(box, selected ? 0xffd52723 : 0xffc9c9c9);
            painter.outline(box, 0xff3c3c3c);
            painter.fill({box.x, box.y, box.width - 1, 1}, 0xccffffff);
            painter.fill({box.x, box.y, 1, box.height - 1}, 0xccffffff);
            const auto number = std::to_string(static_cast<std::uint64_t>(instrument.pchannel) + 1);
            painter.text(box, number, seq::Font::caption, 11,
                selected ? 0xffffffff : (instrument.flags & 1u) ? 0xff171717 : 0xff656565,
                seq::TextAlignment::centre, 0.55f, true);
        };
        for (std::size_t index = 0; index < instruments.size(); ++index)
            if (index != owner_.selected_) draw(instruments[index], false);
        if (owner_.selected_ < instruments.size()) draw(instruments[owner_.selected_], owner_.channelHighlighted_);
    }

    bool press(const desktop::AppKitEditorPointer::Event& event) {
        if (!owner_.valid_) return false;
        const auto& instruments = owner_.band_.instruments;
        auto index = owner_.selected_;
        const auto contains = [this, &event](const auto& instrument) {
            const auto area = marker(instrument);
            const auto x = std::round(event.local.x), y = std::round(event.local.y);
            return x >= area.x && x < area.right() && y >= area.y && y < area.bottom();
        };
        if (index >= instruments.size() || !contains(instruments[index])) {
            const auto found = std::find_if(instruments.rbegin(), instruments.rend(), contains);
            if (found == instruments.rend()) return false;
            index = static_cast<std::size_t>(std::prev(found.base()) - instruments.begin());
        }
        selectInstrument(index);
        if (event.contextMenu) {
            owner_.showChannelMenu(event.screen);
            return false;
        }
        if (event.clicks > 1) {
            if (owner_.requestProperties) owner_.requestProperties();
            return false;
        }
        original_ = instruments[index];
        start_ = event.local;
        revision_ = owner_.document->revision();
        return true;
    }

    void selectInstrument(std::size_t index);

    std::optional<std::pair<int, int>> valuesAt(seq::Point point) const {
        const auto grid = travel();
        if (grid.empty() || (point.x == start_.x && point.y == start_.y)) return std::nullopt;
        const auto pan = std::clamp(static_cast<int>(std::lround(original_->pan + (point.x - start_.x) * 127 / grid.width)), 0, 127);
        const auto volume = std::clamp(static_cast<int>(std::lround(original_->volume - (point.y - start_.y) * 127 / grid.height)), 0, 127);
        return std::pair(pan, volume);
    }

    void drag(seq::Point point) {
        if (!original_) return;
        preview_ = valuesAt(point);
        owner_.updateMixReadout(preview_);
        repaint();
    }

    void release(const desktop::AppKitEditorPointer::Event& event) {
        if (!original_) return;
        const auto channel = original_->pchannel;
        const auto values = event.dragged && revision_ == owner_.document->revision() ? valuesAt(event.local) : std::nullopt;
        cancel();
        if (!values) return;
        owner_.commit("Band Pan / Volume", [&](auto& band) {
            const auto view = dm::inspectBand(band);
            const auto found = std::ranges::find(view.instruments, channel, &dm::BandInstrument::pchannel);
            if (found == view.instruments.end()) return;
            auto instrument = *found;
            instrument.pan = static_cast<std::uint8_t>(values->first);
            instrument.volume = static_cast<std::uint8_t>(values->second);
            instrument.flags |= 0x60u;
            dm::changeBandInstrument(band, static_cast<std::size_t>(found - view.instruments.begin()), instrument);
        });
    }

    void cancel() {
        original_.reset();
        preview_.reset();
        owner_.updateMixReadout();
        repaint();
    }

    BandEditor& owner_;
    seq::Rect size_;
    seq::Point start_{};
    std::optional<dm::BandInstrument> original_;
    std::optional<std::pair<int, int>> preview_;
    std::uint64_t revision_ = 0;
    seq::View surface_{[this](auto& painter) { paint(painter); }, {"Band mixer unavailable", {}, false,
        "PRODUCER_BAND_MIXER_SURFACE_FAILURE", "Band mixer"}};
    desktop::AppKitEditorPointer input_{"Band pan and volume mixer",
        "Drag a PChannel marker left or right for pan, up or down for volume.", {
            .press = [this](auto event) { return press(event); }, .drag = [this](auto event) { drag(event.local); },
            .release = [this](auto event) { release(event); }, .cancel = [this] { cancel(); },
            .scroll = [this](float x, float y, bool shift) { return owner_.scrollDirectEditor({}, x, y, shift); }
        }};
};

class BandEditor::ChannelTable final {
public:
    explicit ChannelTable(BandEditor& owner) : owner_(owner) {}

    void place(void* host, seq::Rect frame, seq::Rect clip) {
        frame_ = frame;
        clip_ = clip;
        host_ = host && !frame.intersect(clip).empty() ? host : nullptr;
        layout();
    }

    void refreshFace() { rows_.refreshPresentation(); }
    void updateContent() {
        std::vector<desktop::ClassicPopupItem> items;
        for (int row = 0; row < owner_.channelCount(); ++row)
            items.push_back({row, owner_.rowName(row).toStdString(), 12, true});
        rows_.setItems(std::move(items), rows_.selectedRow(), false);
        layout();
    }

    void selectRow(int row, bool dontScroll = false) {
        rows_.setSelectedRow(row, !dontScroll);
        owner_.selectChannelRow(rows_.selectedRow());
    }
    void deselectAllRows() { selectRow(-1); }
    void* nativeRowsView() const { return rowsHost_ ? rows_.nativeView() : nullptr; }
    bool focusNativeRows() {
        if (!nativeRowsView()) return false;
        rows_.focus();
        return rows_.hasKeyboardFocus();
    }

private:
    static constexpr int rowHeight = 18;
    static constexpr int railWidth = 18;
    static constexpr int unlimited = std::numeric_limits<int>::max();

    void layout() {
        auto area = frame_.reduced(1);
        heading_ = area.removeFromTop(27);
        const auto rowsHeight = owner_.channelCount() * rowHeight;
        const auto vertical = rowsHeight > area.height && area.width > railWidth;
        const int fitted = static_cast<int>(area.width) - (vertical ? railWidth : 0);
        if (fittedWidth_ != fitted) {
            fittedWidth_ = fitted;
            columns_.fit(fitted);
        }
        const auto horizontal = columns_.width() > fitted && area.height > railWidth;
        horizontalFrame_ = horizontal ? area.removeFromBottom(railWidth) : seq::Rect{};
        verticalFrame_ = (vertical || (horizontal && rowsHeight > area.height)) ? area.removeFromRight(railWidth) : seq::Rect{};
        if (!horizontalFrame_.empty()) horizontalFrame_.width = area.width;
        body_ = area;

        if (host_) {
            outline_.attach(host_, frame_);
            outline_.invalidate({0, 0, frame_.width, frame_.height});
        } else outline_.detach();

        auto visible = body_.intersect(clip_);
        auto* rowsHost = body_.height >= rowHeight && !visible.empty() ? host_ : nullptr;
        if (rowsHost != rowsHost_) {
            rows_.detach();
            rowsHost_ = rowsHost && rows_.attach(rowsHost, body_) ? rowsHost : nullptr;
        } else if (rowsHost_) rows_.setFrame(body_);
        if (rowsHost_) {
            visible.x -= body_.x;
            visible.y -= body_.y;
            rows_.setContentClip(visible);
        }
        syncOffsets(offsetX_, offsetY_);
    }

    void syncOffsets(int x, int y) {
        offsetX_ = std::clamp(x, 0, std::max(0, columns_.width() - static_cast<int>(body_.width)));
        offsetY_ = std::clamp(y, 0, std::max(0, owner_.channelCount() * rowHeight - static_cast<int>(body_.height)));
        header_.place(host_, heading_, offsetX_);
        if (rowsHost_) rows_.setScrollOffset(offsetY_);
        refreshFace();
        syncRails();
    }

    void syncRails() {
        const auto clip = frame_.intersect(clip_);
        if (host_ && !horizontalFrame_.intersect(clip).empty())
            horizontal_.attachRange(host_, horizontalFrame_, {double(columns_.width()), body_.width, double(offsetX_), 20}, clip);
        else horizontal_.detach();
        if (host_ && !verticalFrame_.intersect(clip).empty())
            vertical_.attachRange(host_, verticalFrame_, {double(owner_.channelCount()) * rowHeight,
                body_.height, double(offsetY_), rowHeight}, clip);
        else vertical_.detach();
    }

    bool scroll(float x, float y, bool shift) {
        const auto [deltaX, deltaY] = desktop::viewportWheelOffset(x, y, shift, false,
            !horizontalFrame_.empty(), !verticalFrame_.empty(), 20, rowHeight);
        const auto oldX = offsetX_, oldY = offsetY_;
        if (deltaX || deltaY) syncOffsets(offsetX_ + deltaX, offsetY_ + deltaY);
        return offsetX_ != oldX || offsetY_ != oldY || owner_.scrollDirectEditor({}, x, y, shift);
    }

    seq::Rect cellBounds(seq::Rect row, int column) const {
        return {row.x + columns_.start(column) - offsetX_, row.y, static_cast<float>(columns_.width(column)), row.height};
    }

    void paintRow(seq::Painter& painter, seq::Rect row, int index, bool selected) const {
        if (!juce::isPositiveAndBelow(index, owner_.channelCount())) return;
        const auto& instrument = owner_.band_.instruments[static_cast<std::size_t>(index)];
        if (selected) {
            auto mark = row;
            mark.x -= offsetX_;
            mark.width = static_cast<float>(columns_.width());
            if (owner_.channelHighlighted_) painter.fill(mark, selectedRowColour);
            const auto left = mark.x + 1;
            const auto right = mark.right() - 2;
            for (auto x = left; x <= right; x += 2) {
                painter.fill({x, mark.y, 1, 1}, rowFocusColour);
                painter.fill({x, mark.bottom() - 1, 1, 1}, rowFocusColour);
            }
            for (auto y = mark.y + 2; y < mark.bottom() - 1; y += 2) {
                painter.fill({left, y, 1, 1}, rowFocusColour);
                painter.fill({right, y, 1, 1}, rowFocusColour);
            }
        }
        const bool highlighted = selected && owner_.channelHighlighted_;
        for (int column = channelNumber; column <= priority; ++column) {
            auto cell = cellBounds(row, column - 1);
            if (cell.intersect(painter.dirty()).empty()) continue;
            const auto style = cellStyle(instrument, column);
            const auto text = owner_.cellText(static_cast<std::size_t>(index), column);
            const auto colour = highlighted ? 0xffffffff : style.inactive ? 0xff656565 : 0xff171717;
            painter.text({cell.x + 4, cell.y, cell.width - 8, cell.height}, text.toRawUTF8(),
                style.bold ? seq::Font::captionBold : seq::Font::caption, 11, colour,
                column == octave ? seq::TextAlignment::centre : seq::TextAlignment::left, 1, true);
        }
    }

    BandEditor& owner_;
    void* host_ = nullptr;
    void* rowsHost_ = nullptr;
    seq::Rect frame_, clip_, heading_, body_, verticalFrame_, horizontalFrame_;
    int fittedWidth_ = -1, offsetX_ = 0, offsetY_ = 0;
    desktop::TableColumns columns_{{{"PCh#", 34, 32, unlimited, true}, {"PCh Name", 87, 68, unlimited, true},
        {"Instrument", 102, 80, unlimited, true}, {"Oct", 28, 26, unlimited, true},
        {"Trans", 37, 34, unlimited, true}, {"Priority", 120, 63, unlimited, true}}};
    seq::View outline_{[this](auto& painter) {
        painter.outline({0, 0, frame_.width, frame_.height}, 0xff9a9a9a);
    }, {.surfaceName = "Band PChannels outline"}};
    desktop::AppKitColumnHeader header_{"Band PChannels columns",
        {"Unavailable", {}, false, "PRODUCER_TABLE_HEADER_SURFACE_FAILURE", "Band table heading"}, columns_,
        [this] { syncOffsets(offsetX_, offsetY_); }};
    desktop::AppKitVerticalScrollbar vertical_{"Band PChannels vertical scroll",
        [this](double offset) { syncOffsets(offsetX_, juce::roundToInt(offset)); }, "Fixed table vertical scrollbar",
        desktop::AppKitHorizontalScrollbar::ArrowExtent::extended, rowHeight};
    desktop::AppKitHorizontalScrollbar horizontal_{"Band PChannels horizontal scroll",
        [this](double offset) { syncOffsets(juce::roundToInt(offset), offsetY_); },
        desktop::AppKitHorizontalScrollbar::WheelAxis::horizontal, "Fixed table horizontal scrollbar",
        desktop::AppKitHorizontalScrollbar::ArrowExtent::extended, 20};
    desktop::ClassicChoiceList rows_{{
        .label = "Band PChannels", .rowHeight = rowHeight, .row = {}, .failureVariable = "PRODUCER_BAND_TABLE_SURFACE_FAILURE",
        .surfaceName = "Band PChannel rows", .unavailableStatus = "Band PChannels unavailable", .viewportColour = 0xffffffff,
        .onDoubleClick = [this](int row) { owner_.activateChannelRow(row); },
        .paintRow = [this](auto& painter, auto frame, int row, bool selected) { paintRow(painter, frame, row, selected); },
        .accessibleCells = [this](int row, seq::Rect frame) {
            std::vector<desktop::ClassicChoiceList::AccessibleCell> cells;
            for (int column = channelNumber; column <= priority; ++column)
                cells.push_back({cellBounds(frame, column - 1), owner_.cellText(static_cast<std::size_t>(row), column).toStdString()});
            return cells;
        },
        .singleSelectionKeyboard = true, .onActivate = [this](int row) { owner_.activateChannelRow(row); },
        .showScrollbar = false, .frameInset = 0, .documentKeyLoop = true,
        .onShortcut = [this](auto key) {
            if (key.command || key.control || key.option || key.shift || (key.code != 51 && key.code != 117)) return false;
            owner_.deleteChannelRow(rows_.selectedRow());
            return true;
        },
        .onContextMenu = [this](int row, seq::Point screen) {
            if (row >= 0) owner_.highlightChannel();
            owner_.showChannelMenu(screen);
        },
        .onRowClick = [this](int, auto) { owner_.highlightChannel(); }, .contextMenuOnBackground = true,
        .onScroll = [this](int offset) { offsetY_ = offset; syncRails(); }, .activateOnSingleClick = false,
        .onWheel = [this](float x, float y, bool shift) { return scroll(x, y, shift); }
    }, [this](int row) { owner_.selectChannelRow(row); }};
};

void BandEditor::Mixer::selectInstrument(std::size_t index) {
    owner_.list_->selectRow(static_cast<int>(index));
    owner_.highlightChannel();
}

class BandEditor::Chrome final {
public:
    explicit Chrome(BandEditor& editor) : editor_(editor), buttons_{
        &editor.add_, &editor.properties_, &editor.insert_, &editor.assign_, &editor.allKeys_, &editor.noKeys_},
        controls_(captions(), [this](std::size_t index) {
            const auto* button = buttons_[index];
            if (button->enabled && button->visible)
                if (const auto action = button->onClick) action();
        }, [this](std::size_t index) {
            if (surface_.attached()) surface_.invalidate(buttons_[index]->bounds);
        }, true, {}, true) {}

    void place(void* host, seq::Rect visible) {
        if (!host) {
            controls_.detach();
            surface_.detach();
            return;
        }
        surface_.attach(host, editor_.contentBounds_);
        surface_.invalidate(visible);
        std::array<desktop::AppKitControlButtons::Placement, 6> placements{};
        std::vector<void*> keys;
        if (auto* rows = editor_.list_->nativeRowsView()) keys.push_back(rows);
        for (std::size_t index = 0; index < buttons_.size(); ++index) {
            const auto& button = *buttons_[index];
            const auto bounds = button.bounds.intersect(visible);
            if (!button.visible || bounds.empty()) continue;
            placements[index] = {button.bounds, bounds, button.enabled};
            if (button.enabled) keys.push_back(controls_.nativeButton(index));
        }
        controls_.attachInView(host, placements);
        desktop::NativeAppKitWindow::connectKeyViews(keys);
        const std::array<desktop::AppKitControlButtons::Label, 2> labels{{
            {editor_.downloadKeysBounds_.intersect(visible), keysCaption},
            {editor_.noticeBounds_.intersect(visible), editor_.notice_}
        }};
        controls_.setLabels(host, labels);
    }

    bool attached() const { return surface_.attached(); }
    bool focusFirstButton() { return controls_.focus(0); }

private:
    static constexpr auto keysCaption = "DLS Download Keys (0-127)";

    std::array<std::string, 6> captions() const {
        std::array<std::string, 6> result;
        std::ranges::transform(buttons_, result.begin(), [](const auto* button) { return button->caption; });
        return result;
    }

    void paint(seq::Painter& painter) const {
        painter.fill(editor_.contentBounds_, 0xffeeeeee);
        for (std::size_t index = 0; index < buttons_.size(); ++index) {
            const auto& button = *buttons_[index];
            if (!button.visible || button.bounds.intersect(painter.dirty()).empty()) continue;
            desktop::paintClassicButton(painter, button.bounds, {button.caption,
                producerJapaneseTextHeight(juce::String(button.caption), 12, 9),
                button.enabled, controls_.hovered(index), controls_.pressed(index), false, false, 4, 0.7f});
        }
        const auto label = [&](seq::Rect bounds, std::string_view text, float height) {
            painter.text({bounds.x + 5, bounds.y + 1, bounds.width - 10, bounds.height - 2}, text,
                seq::Font::caption, height, 0xff000000, seq::TextAlignment::left, 0.7f, true);
        };
        label(editor_.downloadKeysBounds_, keysCaption, 12);
        if (!editor_.notice_.empty()) label(editor_.noticeBounds_, editor_.notice_,
            producerJapaneseTextHeight(juce::String(editor_.notice_), 15, 11));
    }

    BandEditor& editor_;
    const std::array<PanelButton*, 6> buttons_;
    seq::View surface_{[this](auto& painter) { paint(painter); }, {"Band Designer controls unavailable", {}, false,
        "PRODUCER_BAND_DESIGNER_SURFACE_FAILURE", "Band Designer controls", {}, true}};
    desktop::AppKitControlButtons controls_;
};
