// Both presentations use Timeline's document, selection and edit commands.
class Timeline::VerticalCanvas final : public juce::Component,
                                      public juce::DragAndDropTarget,
                                      private juce::ScrollBar::Listener,
                                      public juce::SettableTooltipClient {
public:
    explicit VerticalCanvas(Timeline& owner)
        : editor(owner), source(*owner.canvas_) {
        setOpaque(true);
        setWantsKeyboardFocus(true);
        setViewportIgnoreDragFlag(true);
        setTitle("Vertical Segment Timeline");
        for (auto* bar : {&columnsBar, &timeBar}) {
            bar->setAutoHide(false);
            bar->addListener(this);
            addAndMakeVisible(*bar);
        }
        columnsBar.setTitle("Track columns");
        timeBar.setTitle("Vertical Segment time");
        columnsBar.setSingleStepSize(24);
    }

    ~VerticalCanvas() override {
        columnsBar.removeListener(this);
        timeBar.removeListener(this);
    }

    void refresh() {
        const auto revision = editor.document->revision();
        if (revision != columnRevision) {
            resizing.reset();
            rangeAnchor.reset();
            stripSelection.reset();
            lasso.reset();
            timedDrag.reset();
            drawingCurve.reset();
            muteStroke.reset();
            paramDrag.reset();
            referenceDrag.reset();
            finishNoteAudition();
            columnRevision = revision;
            rebuildColumns();
        }
        syncScrollbars();
        repaint();
    }

    void openAt(Tick position, bool revealPosition) {
        refresh();
        if (revealPosition && (position < first || position > lastTick()))
            first = manualStart(position);
        updatePlayhead(true);
    }

    void updatePlayhead(bool reposition = false) {
        updatePlaybackViewport(reposition);
        syncScrollbars();
        repaint();
    }

    void updatePlaybackPosition(std::optional<Tick> previous, bool instrumentNamesChanged) {
        const auto previousStart = first;
        const auto wasBrowsing = browse;
        updatePlaybackViewport(false);
        if (!previous || !editor.playhead_ || first != previousStart || browse != wasBrowsing) {
            syncScrollbars();
            repaint();
            return;
        }

        if (instrumentNamesChanged)
            repaint(rulerWidth, selectorHeight, gridRight() - rulerWidth, headerHeight);
        if (editor.verticalPages_) {
            const auto oldLine = positionLine(*previous);
            const auto newLine = positionLine(*editor.playhead_);
            if (newLine != oldLine) {
                if (!oldLine.isEmpty()) repaint(oldLine);
                if (!newLine.isEmpty()) repaint(newLine);
            }
        }
    }

    void reveal(Tick tick, std::optional<std::size_t> track = {}) {
        browse = false;
        if (!track || tick < first || tick > lastTick()) first = manualStart(tick);
        if (track) {
            const auto column = std::ranges::find(columns,*track,&Column::track);
            if (column != columns.end()) {
                const auto i = static_cast<std::size_t>(column - columns.begin());
                if (xFor(i) < rulerWidth || xFor(i + 1) > gridRight()) left = columnOffsets[i];
            }
        }
        syncScrollbars();
        repaint();
    }

    void zoomTime(bool in) {
        const auto anchor = editor.playhead_.value_or(editor.cursor);
        const auto distance = gridBottom() - timeY(anchor);
        pointsPerQuarter = std::clamp(pointsPerQuarter * (in ? 1.25 : .8), 5.0, 288.0);
        first = manualStart(anchor - static_cast<Tick>(std::lround(distance / scale())));
        updatePlayhead();
    }

    void saveState(ViewState& state) const {
        state.hasVerticalLayout = true;
        state.verticalOrigin = first;
        state.verticalZoom = pointsPerQuarter;
        state.verticalColumnsOffset = left;
        state.verticalMusic = showMusic;
        state.verticalClock = showClock;
        state.verticalFoldedControllers = foldedControllers;
        for (const auto& column : columns)
            state.verticalColumns.push_back({columnKey(column), column.width, column.lowPitch});
    }

    void restoreState(const ViewState& state) {
        refresh();
        pointsPerQuarter = std::isfinite(state.verticalZoom)
            ? std::clamp(state.verticalZoom, 5., 288.) : ViewState{}.verticalZoom;
        first = manualStart(state.verticalOrigin);
        left = state.verticalColumnsOffset;
        showClock = state.verticalClock;
        showMusic = state.verticalMusic || !showClock;
        foldedControllers = state.verticalFoldedControllers;
        for (auto& column : columns) {
            const auto saved = std::ranges::find(state.verticalColumns, columnKey(column),
                &ViewState::VerticalColumn::key);
            if (saved == state.verticalColumns.end()) continue;
            column.width = std::clamp(saved->width, column.piano() ? 100 : 46, 640);
            column.lowPitch = std::clamp(saved->pitch, 0, std::max(0, 128 - column.width / 10));
        }
        recalculateOffsets();
        syncScrollbars();
        repaint();
    }

    juce::String notePointer() const {
        if (!dragging) return {};
        switch (dragging->handle) {
            case Canvas::NoteHandle::move: return "move";
            case Canvas::NoteHandle::start: return "start";
            case Canvas::NoteHandle::end: return "end";
            case Canvas::NoteHandle::velocity: return "velocity";
        }
        return {};
    }

private:
    static constexpr int rulerWidth = 54;
    static constexpr int rail = ProducerLook::classicScrollbarThickness;
    static constexpr int keyboardHeight = 39;
    static constexpr int whiteKeyFrontHeight = 10;
    static constexpr int selectorHeight = 6;
    static constexpr int headerHeight = 21;

    struct Column {
        std::size_t track;
        std::uint32_t trackClass;
        std::optional<std::uint32_t> channel;
        std::optional<music::Controller> controller;
        juce::String title;
        music::MeterMap meter;
        int width, lowPitch = 48;
        std::optional<dm::WavePartAddress> wave = std::nullopt;
        std::uint32_t layer = 0;
        std::optional<Canvas::PatternKey> pattern = std::nullopt;
        std::optional<dm::ParamAddress> parameter = std::nullopt;
        bool piano() const { return trackClass == dm::sequenceTrackClass && channel && !controller; }
    };

    static juce::String columnKey(const Column& column) {
        auto key = juce::String(static_cast<juce::int64>(column.track)) + ":" +
            juce::String(column.trackClass) + ":" + column.title;
        if (column.channel) key += ":" + juce::String(*column.channel);
        if (column.controller) key += ":" + juce::String(column.controller->type) + ":" +
            juce::String(column.controller->data) + ":" + juce::String(column.controller->parameter);
        if (column.wave) key += ":" + juce::String(static_cast<juce::int64>(column.wave->part)) +
            ":" + juce::String(column.layer);
        if (column.pattern) key += ":" + juce::String(static_cast<juce::int64>(column.pattern->reference)) +
            ":" + juce::String(static_cast<juce::int64>(column.pattern->display));
        if (column.parameter) key += ":" + juce::String(static_cast<juce::int64>(column.parameter->object)) +
            ":" + juce::String(static_cast<juce::int64>(column.parameter->parameter));
        return key;
    }

    struct Resize {
        std::size_t column;
        int initialWidth;
    };

    struct NoteDrag {
        std::size_t column;
        Tick tickAtPress, anchor;
        int pitchAtPress;
        std::uint64_t revision;
        Canvas::NoteHandle handle;
        std::vector<dm::NoteChange> originals;
        std::map<std::size_t,music::Note> preview;
    };

    struct NoteLasso {
        std::size_t column;
        juce::Point<int> start;
        juce::Rectangle<int> bounds;
        std::vector<std::size_t> previous, initial;
        std::optional<std::size_t> previousStatus;
        bool active = false;
    };

    struct CurveDrag {
        std::size_t column, index;
        music::Curve initial, preview;
        Tick tickAtPress;
        int valueAtPress;
        std::uint64_t revision;
        enum class Part { body, start, end } part;
    };

    struct CurveDraw {
        std::size_t column;
        music::Curve curve;
        Tick pointerStart;
        std::uint64_t revision;
        bool preview = false;
    };

    struct WaveDrag {
        dm::WaveItem initial, preview;
        Tick tickAtPress;
        std::uint64_t revision;
        bool resizeEnd;
    };

    struct ParamDrag {
        std::size_t column;
        std::optional<std::size_t> index;
        music::ParameterCurve initial;
        std::optional<music::ParameterCurve> preview;
        Tick pointer;
        std::uint64_t revision;
        Canvas::ParamDrag handle;
    };

    struct ReferenceDrag {
        std::size_t column;
        Selection kind;
        Tick beat;
        std::uint64_t revision;
        std::vector<std::size_t> items;
        std::optional<std::size_t> clickSelection;
        std::optional<Tick> rangePosition;
        std::optional<Tick> destination;
    };

    Timeline& editor;
    Canvas& source;
    ProducerScrollBar columnsBar{false}, timeBar{true};
    std::vector<Column> columns;
    std::vector<int> columnOffsets;
    std::set<Canvas::PartKey> foldedControllers;
    music::MeterMap segmentMeter;
    music::TempoMap tempo;
    std::uint64_t columnRevision = UINT64_MAX;
    double pointsPerQuarter = 61.0;
    Tick first = 0;
    int left = 0;
    bool showMusic = true, showClock = false;
    bool browse = false, wasFollowing = false;
    std::optional<Resize> resizing;
    std::optional<NoteDrag> dragging;
    std::optional<NoteLasso> lasso;
    std::optional<Canvas::NoteAudition> noteAudition;
    std::optional<CurveDrag> draggingCurve;
    std::optional<CurveDraw> drawingCurve;
    std::optional<WaveDrag> draggingWave;
    std::optional<Canvas::MuteStroke> muteStroke;
    std::optional<Canvas::StripDrag> timedDrag;
    std::optional<ParamDrag> paramDrag;
    std::optional<ReferenceDrag> referenceDrag;
    std::optional<std::pair<std::size_t,Tick>> waveDrop;
    std::optional<Tick> rangeAnchor;
    std::optional<bool> stripSelection;

    double scale() const { return pointsPerQuarter / music::clocksPerQuarter; }
    int gridRight() const { return std::max(rulerWidth, getWidth() - rail); }
    static constexpr int gridTop() { return selectorHeight + headerHeight; }
    int gridBottom() const { return std::max(gridTop(), getHeight() - rail - keyboardHeight); }
    int gridHeight() const { return gridBottom() - gridTop(); }
    static bool isSelectorY(int y) { return y >= 0 && y < selectorHeight; }
    static bool isHeaderY(int y) { return y >= 0 && y < gridTop(); }
    bool isGridY(int y) const { return y >= gridTop() && y < gridBottom(); }
    Tick minimumTick() const { return std::min<Tick>(0, source.sequenceStart); }
    double visibleDuration() const { return gridHeight() / scale(); }
    Tick lastTick() const { return tickAt(gridTop()); }
    Tick lastStart() const {
        return std::max(minimumTick(), editor.document->segment().length -
            static_cast<Tick>(visibleDuration()));
    }
    Tick manualStart(Tick tick) const { return std::clamp(tick, minimumTick(), lastStart()); }
    int timeY(Tick tick) const {
        const auto relative = std::clamp((tick - first) * scale(), -1000000., 1000000.);
        return gridBottom() - static_cast<int>(std::lround(relative));
    }
    Tick tickAt(int y) const {
        return first + static_cast<Tick>(std::llround((gridBottom() - y) / scale()));
    }

    music::Pulse displayedPulse(const music::MeterMap& meter, Tick at, bool finer) const {
        if (finer && meter.gridLength(at) * scale() >= 4) return music::Pulse::grid;
        return meter.beatLength(at) * scale() >= 4 ? music::Pulse::beat : music::Pulse::measure;
    }

    Tick tickOnGrid(int y, const music::MeterMap& meter, bool finer) const {
        const auto raw = tickAt(y);
        const auto pulse = displayedPulse(meter, raw, finer);
        const auto before = meter.boundaryAtOrBefore(raw, pulse);
        if (timeY(before) == y) return before;
        const auto after = meter.boundaryAtOrAfter(raw, pulse);
        return timeY(after) == y ? after : raw;
    }

    void rebuildColumns() {
        const auto& segment = editor.document->segment();
        auto previous = std::move(columns);
        columns.clear();
        segmentMeter = music::MeterMap(segment.meters);
        tempo = music::TempoMap(segment.tempos);
        const auto append = [&](const dm::TrackInfo& track) {
            const auto group = groupLabel(track.groups) + ": ";
            const auto meter = dm::trackMeter(segment, track.index);
            if (track.classId == dm::sequenceTrackClass) {
                for (const auto& key : source.partOrder) {
                    if (key.first != track.index) continue;
                    const auto& part = *source.parts.at(key);
                    const auto pitch = std::clamp(part.cursorPitch - 13, 0, 103);
                    columns.push_back({track.index, track.classId, key.second, {},
                        part.header.getButtonText(), meter, 257, pitch});
                    for (const auto controller : part.info.controllers)
                        columns.push_back({track.index, track.classId, key.second, controller,
                            Timeline::controllerName(controller), meter, 106});
                }
                return;
            }
            if (track.classId == dm::waveTrackClass) {
                for (const auto& lane : source.waveLanes) {
                    if (lane.info.address.track != track.index) continue;
                    const auto title = source.waveHeader(segment, lane);
                    for (std::uint32_t layer = 0; layer < std::min(lane.info.layers + 1, dm::waveLayerLimit); ++layer)
                        columns.push_back({track.index, track.classId, {}, {},
                            title + " " + Canvas::layerName(layer), meter, 116, 48,
                            lane.info.address, layer});
                }
                if (!columns.empty() && columns.back().track == track.index) return;
            }
            if (track.classId == dm::muteTrackClass)
                if (const auto lane = source.muteLanes.find(track.index);
                    lane != source.muteLanes.end() && !lane->second.channels.empty()) {
                    for (const auto channel : lane->second.channels)
                        columns.push_back({track.index,track.classId,channel,{},
                            group + TRANS("Mute") + " " + juce::String(channel + 1),meter,76});
                    return;
                }
            if (track.classId == dm::patternTrackClass) {
                for (const auto& key : source.patternDisplayOrder) {
                    if (key.track != track.index) continue;
                    const auto& lane = *source.patternLanes.at(key);
                    auto patternMeter = meter;
                    if (lane.part) {
                        const auto& signature = lane.part->meter;
                        patternMeter = music::MeterMap({{0,static_cast<std::uint8_t>(signature.beats),
                            static_cast<std::uint8_t>(signature.denominator),static_cast<std::uint16_t>(signature.grids)}});
                    }
                    columns.push_back({track.index,track.classId,lane.channel,{},
                        group + lane.name,patternMeter,162,48,{},0,key});
                }
                if (!columns.empty() && columns.back().track == track.index) return;
            }
            if (track.classId == dm::paramTrackClass) {
                for (const auto& row : source.paramRows) {
                    if (row.address.track != track.index) continue;
                    auto title = Canvas::paramHeader(segment,row);
                    if (row.echo && !row.expanded) title += juce::String(" ") + Canvas::echoParameterName(*row.echo);
                    columns.push_back({track.index,track.classId,{},{},
                        title,meter,126,48,{},0,{},row.address});
                }
                if (!columns.empty() && columns.back().track == track.index) return;
            }
            columns.push_back({track.index, track.classId, {}, {},
                group + TRANS(juce::String(track.name)), meter, 92});
        };
        for (const auto& row : source.trackRows)
            if (const auto track = std::ranges::find(segment.tracks, row.index, &dm::TrackInfo::index);
                track != segment.tracks.end()) append(*track);
        for (const auto& track : segment.tracks)
            if (std::ranges::none_of(source.trackRows, [&](const auto& row) { return row.index == track.index; }))
                append(track);
        for (auto& column : columns) {
            const auto prior = std::ranges::find_if(previous, [&](const auto& entry) {
                return column.track == entry.track && column.trackClass == entry.trackClass &&
                    column.channel == entry.channel && column.controller == entry.controller &&
                    column.wave == entry.wave && column.layer == entry.layer && column.pattern == entry.pattern &&
                    column.parameter == entry.parameter &&
                    column.title == entry.title;
            });
            if (prior != previous.end()) {
                column.width = prior->width;
                column.lowPitch = prior->lowPitch;
            }
        }
        recalculateOffsets();
    }

    void recalculateOffsets() {
        columnOffsets.clear();
        columnOffsets.push_back(0);
        for (const auto& column : columns)
            columnOffsets.push_back(columnOffsets.back() + (controllerHidden(column) ? 0 : column.width));
    }

    bool controllerHidden(const Column& column) const {
        return column.controller && foldedControllers.contains({column.track,*column.channel});
    }

    void updatePlaybackViewport(bool reposition) {
        if (reposition) browse = false;
        const auto position = editor.playhead_;
        const bool playing = position && editor.followingPlayhead_;
        if (playing && (!browse || reposition)) {
            if (!editor.verticalPages_) {
                first = *position;
            } else {
                const auto span = visibleDuration();
                if (reposition || *position < first || *position >= first + span * .9) {
                    const auto recent = *position - static_cast<Tick>(span * .25);
                    first = manualStart(recent);
                }
            }
        } else if (!playing) {
            if (wasFollowing && !browse) first = manualStart(first);
            browse = false;
        }
        wasFollowing = playing;
    }

    void syncScrollbars() {
        const auto scrollableWidth = std::max(1, gridRight() - rulerWidth);
        const auto totalWidth = columnOffsets.empty() ? 0 : columnOffsets.back();
        left = std::clamp(left, 0, std::max(0, totalWidth - scrollableWidth));
        columnsBar.setRangeLimits(0, std::max(totalWidth, scrollableWidth), juce::dontSendNotification);
        columnsBar.setCurrentRange(left, scrollableWidth, juce::dontSendNotification);
        auto span = std::max(1., visibleDuration());
        const auto end = std::max<double>(editor.document->segment().length, first + span);
        timeBar.setRangeLimits(0, std::max(span, end - minimumTick()), juce::dontSendNotification);
        timeBar.setCurrentRange(end - first - span, span, juce::dontSendNotification);
        timeBar.setSingleStepSize(music::clocksPerQuarter / 2);
    }

    void resized() override {
        columnsBar.setBounds(0, getHeight() - rail, gridRight(), rail);
        timeBar.setBounds(gridRight(), gridTop(), rail, gridHeight());
        updatePlayhead();
    }

    void scrollBarMoved(juce::ScrollBar* bar, double position) override {
        if (bar == &columnsBar) left = static_cast<int>(position);
        else {
            const auto end = timeBar.getMaximumRangeLimit() + minimumTick();
            browse = editor.playhead_.has_value();
            first = manualStart(static_cast<Tick>(std::llround(end - timeBar.getCurrentRangeSize() - position)));
        }
        syncScrollbars();
        repaint();
    }

    int xFor(std::size_t i) const { return rulerWidth + columnOffsets[i] - left; }
    std::optional<std::size_t> columnAt(int x) const {
        if (x < rulerWidth || x >= gridRight()) return {};
        const auto offset = x - rulerWidth + left;
        const auto next = std::ranges::upper_bound(columnOffsets, offset);
        if (next == columnOffsets.end()) return {};
        return static_cast<std::size_t>(next - columnOffsets.begin() - 1);
    }
    static int pitchCount(const Column& column) {
        return std::clamp(column.width / 10, 1, 128 - column.lowPitch);
    }
    int pitchX(std::size_t i, int pitch) const {
        const auto& column = columns[i];
        return xFor(i) + (pitch - column.lowPitch) * column.width / pitchCount(column);
    }
    int pitchAt(std::size_t i, int x) const {
        const auto& column = columns[i];
        return column.lowPitch + std::clamp(((x - xFor(i) + 1) * pitchCount(column) - 1) /
            column.width, 0, pitchCount(column) - 1);
    }
    static bool sharp(int pitch) {
        constexpr std::array<bool,12> black{false,true,false,true,false,false,true,false,true,false,true,false};
        return black[static_cast<std::size_t>(pitch % 12)];
    }

    juce::Rectangle<int> keyboardKeyBounds(std::size_t i, int pitch) const {
        const auto top = gridBottom();
        if (sharp(pitch)) {
            const auto left = pitchX(i, pitch);
            return {left, top, pitchX(i, pitch + 1) - left, keyboardHeight - whiteKeyFrontHeight};
        }

        // Keep the B–C and E–F edges aligned with the roll. Divide each group of
        // white keys evenly so the other boundaries run under the black keys.
        const int chroma = pitch % 12;
        const int octave = pitch - chroma;
        const int first = chroma < 5 ? 0 : 5;
        const int last = first == 0 ? 5 : 12;
        const int count = first == 0 ? 3 : 4;
        const int index = (chroma - first) / 2;
        const int start = pitchX(i, octave + first);
        const int span = pitchX(i, octave + last) - start;
        const int left = start + index * span / count;
        return {left, top, start + (index + 1) * span / count - left, keyboardHeight};
    }

    int keyboardPitchAt(std::size_t i, juce::Point<int> point) const {
        const auto pitch = pitchAt(i, point.x);
        if (!sharp(pitch) || keyboardKeyBounds(i, pitch).contains(point)) return pitch;
        return keyboardKeyBounds(i, pitch - 1).contains(point) ? pitch - 1 : pitch + 1;
    }

    void paintKeyboard(juce::Graphics& g, std::size_t i) const {
        const auto& column = columns[i];
        const juce::Rectangle<int> keyboard{xFor(i), gridBottom(), column.width, keyboardHeight};
        const juce::Graphics::ScopedSaveState clip(g);
        if (!g.reduceClipRegion(keyboard)) return;
        g.setColour(juce::Colour(desktop::timelinePianoWhiteKeyColour));
        g.fillRect(keyboard);

        const auto endPitch = column.lowPitch + pitchCount(column);
        // A cropped black key can still leave part of a neighbouring white key visible.
        for (int pitch = std::max(0, column.lowPitch - 1); pitch < std::min(128, endPitch + 1); ++pitch) {
            if (sharp(pitch)) continue;
            const auto key = keyboardKeyBounds(i, pitch);
            g.setColour(juce::Colour(0xff887f6d));
            g.fillRect(key.withWidth(1));
            if (pitch % 12 == 0) {
                g.setColour(juce::Colours::black);
                g.setFont(juce::FontOptions(10.0f));
                const auto front = key.withTop(key.getBottom() - whiteKeyFrontHeight).withTrimmedLeft(1);
                g.drawText("C" + juce::String(pitch / 12 - 1), front, juce::Justification::centredLeft);
            }
        }
        g.setColour(juce::Colours::black);
        for (int pitch = column.lowPitch; pitch < endPitch; ++pitch)
            if (sharp(pitch)) g.fillRect(keyboardKeyBounds(i, pitch));
    }

    void paintGrid(juce::Graphics& g, juce::Rectangle<int> area, const music::MeterMap& meter, bool finer,
                   bool labels = false, std::optional<Tick> sequenceEnd = {}) const {
        const auto topTick = std::min(lastTick(), sequenceEnd.value_or(editor.document->segment().length));
        int priorY = INT_MIN;
        const auto draw = [&](Tick firstTick, Tick last, music::Pulse pulse) {
            for (auto tick = meter.boundaryAtOrAfter(firstTick, pulse); tick <= last;) {
                const auto position = meter.gridPosition(tick);
                const bool measure = position.beat == 1 && position.grid == 1;
                const bool beat = position.grid == 1;
                const auto y = timeY(tick);
                if (y != priorY || measure) {
                    g.setColour(juce::Colour(measure ? desktop::timelineRuleColour :
                        beat ? desktop::timelineBeatColour : desktop::timelineGridColour));
                    g.fillRect(area.getX(), std::min(y, gridBottom() - 1), area.getWidth(),
                        measure ? timelineRuleWidth : 1);
                    if (labels && measure && showMusic) {
                        const auto selected = editor.range_ && editor.rulerSelected_ &&
                            tick >= editor.range_->first && tick < editor.range_->second;
                        g.setColour(selected ? juce::Colours::white : juce::Colours::black);
                        g.setFont(timingTrackFont());
                        g.drawText(juce::String(position.measure), 3, y - 16, rulerWidth - 7, 15,
                            juce::Justification::centredRight, false);
                    }
                    priorY = y;
                }
                const auto next = meter.boundaryAtOrAfter(tick + 1, pulse);
                if (next <= tick) break;
                tick = next;
            }
        };
        auto start = std::max(first, minimumTick());
        for (const auto& change : meter.events()) {
            if (change.time <= start || change.time > topTick) continue;
            draw(start, change.time - 1, displayedPulse(meter, start, finer));
            start = change.time;
        }
        if (start <= topTick) draw(start, topTick, displayedPulse(meter, start, finer));
    }

    void paintRuler(juce::Graphics& g) const {
        const juce::Rectangle<int> ruler{0, gridTop(), rulerWidth, gridHeight()};
        juce::Graphics::ScopedSaveState clip(g);
        if (!g.reduceClipRegion(ruler)) return;
        paintTimelineRowBackground(g, ruler, editor.rulerActive_,
            desktop::TimelineBackgroundDirection::leftToRight);
        if (editor.range_ && editor.rulerSelected_) {
            const auto y1 = timeY(editor.range_->second), y2 = timeY(editor.range_->first);
            g.setColour(juce::Colours::black);
            g.fillRect(0, y1, rulerWidth, y2 - y1);
        }
        paintGrid(g, ruler, segmentMeter, false, true);
        if (showClock) {
            const auto from = std::ceil(tempo.seconds(first));
            const auto to = std::floor(tempo.seconds(std::min(lastTick(), editor.document->segment().length)));
            const auto step = std::max(1., std::ceil((to - from) * 25 / std::max(1, gridHeight())));
            for (auto sec = from; sec <= to; sec += step) {
                const auto seconds = static_cast<int>(std::clamp(sec, 0., double(INT_MAX)));
                const auto tick = tempo.ticks(sec);
                const auto y = timeY(tick);
                const auto selected = editor.range_ && editor.rulerSelected_ &&
                    tick >= editor.range_->first && tick < editor.range_->second;
                g.setColour(selected ? juce::Colours::white : juce::Colours::black);
                g.setFont(juce::FontOptions(10.f));
                g.drawText(juce::String(seconds / 60) + ":" + juce::String(seconds % 60).paddedLeft('0', 2),
                    17, y - 13, rulerWidth - 20, 12, juce::Justification::centredLeft, false);
            }
        }
        paintBoundaries(g);
        g.setColour(juce::Colours::black);
        g.fillRect(ruler.withLeft(rulerWidth - 2));
    }

    Tick clockTick(std::uint64_t referenceTime) const {
        return tempo.ticks(referenceTime / 10'000'000.0);
    }

    void paintBoundaries(juce::Graphics& g) const {
        const auto& view = editor.document->segment();
        if (view.length <= 0) return;
        const auto end = view.referenceLength ? clockTick(*view.referenceLength) : view.length;
        const auto start = view.clockLoop ? clockTick(view.referenceStart)
            : view.referenceLength ? 0 : view.playbackMusicStart();
        const auto flag = [&](Tick tick,int x,juce::Colour colour,bool up) {
            if (tick < first || tick > lastTick()) return;
            const auto y = static_cast<float>(std::min(timeY(tick),gridBottom() - 1));
            juce::Path arrow;
            arrow.addTriangle(static_cast<float>(x),y,static_cast<float>(x+6),y,
                static_cast<float>(x+3),std::clamp(y + (up ? -6.f : 6.f),static_cast<float>(gridTop()),
                    static_cast<float>(gridBottom()-1)));
            g.setColour(colour);
            g.fillPath(arrow);
            g.fillRect(x,static_cast<int>(y),7,1);
        };
        flag(start,3,juce::Colour(0xff175d30),true);
        flag(end,3,juce::Colours::black,false);
        if (view.repeats && !view.reversedClockLoop()) {
            const auto begin = view.clockLoop ? clockTick(view.referenceLoopStart) : view.loopStart;
            const auto limit = view.clockLoop ? (view.referenceLoopEnd ? clockTick(view.referenceLoopEnd) : end)
                : (view.loopEnd ? view.loopEnd : end);
            const auto blue = juce::Colour(0xff263f86);
            if (limit > begin) {
                const auto top = std::max(gridTop(),timeY(limit));
                const auto bottom = std::min(gridBottom(),timeY(begin));
                g.setColour(blue);
                if (bottom > top) g.fillRect(13,top,1,bottom-top);
                flag(begin,10,blue,true);
                flag(limit,10,blue,false);
            }
        }
    }

    juce::Rectangle<int> noteBounds(std::size_t column, const music::Note& note) const {
        const auto start = note.milliseconds ? tempo.ticks(note.time / 1000.) : note.time;
        const auto end = note.milliseconds ? tempo.ticks((note.time + note.duration) / 1000.) : note.time + note.duration;
        const auto x = pitchX(column, note.pitch);
        const auto y = timeY(start);
        const auto height = std::max(2, y - timeY(end));
        const auto keyWidth = pitchX(column, note.pitch + 1) - x;
        const auto width = std::clamp((note.velocity * keyWidth + 63) / 127, 1, std::max(1, keyWidth - 1));
        return {x + 1, y - height, width, height};
    }

    void paintPiano(juce::Graphics& g, std::size_t i, juce::Rectangle<int> roll) const {
        const auto& column = columns[i];
        const Canvas::PartKey key{column.track, *column.channel};
        const auto endPitch = column.lowPitch + pitchCount(column);
        const auto& segment = editor.document->segment();
        if (source.isPartRollActive(key)) {
            paintTimelineRowBackground(g, roll, true, desktop::TimelineBackgroundDirection::leftToRight);
        } else {
            g.setColour(juce::Colours::white);
            g.fillRect(roll);
        }
        for (int pitch = column.lowPitch; pitch < endPitch; ++pitch) {
            const auto x = pitchX(i, pitch), width = pitchX(i, pitch + 1) - x;
            if (sharp(pitch)) {
                g.setColour(juce::Colour(desktop::timelinePianoSharpRowColour));
                g.fillRect(x, roll.getY(), width, roll.getHeight());
            }
            g.setColour(juce::Colour(0xff887f6d));
            g.fillRect(x, roll.getY(), 1, roll.getHeight());
        }
        paintKeyboard(g, i);
        juce::Graphics::ScopedSaveState clip(g);
        if (!g.reduceClipRegion(roll)) return;
        const auto part = source.parts.find(key);
        if (part != source.parts.end())
            paintGrid(g, roll, column.meter, true, false,
                Canvas::sequenceEnd(*part->second, segment, column.meter));
        const bool active = key == source.activeKey();
        for (const auto& ref : segment.notes) {
            if (ref.track != column.track || ref.note.channel != *column.channel) continue;
            const auto& note = previewNote(i,ref);
            if (note.pitch < column.lowPitch || note.pitch >= endPitch) continue;
            const auto bounds = noteBounds(i, note);
            if (!bounds.intersects(roll)) continue;
            g.setColour(desktop::pianoRollNoteColour(active && selectedContains(editor.selection_.notes, ref.index)));
            g.fillRect(bounds);
        }
        if (lasso && lasso->column == i && lasso->active) {
            g.setColour(juce::Colour(0xff000080));
            g.drawRect(lasso->bounds);
        }
    }

    const music::Note& previewNote(std::size_t column,const dm::NoteRef& ref) const {
        if (dragging && dragging->column == column && dragging->revision == editor.document->revision())
            if (const auto found = dragging->preview.find(ref.index); found != dragging->preview.end())
                return found->second;
        return ref.note;
    }

    void paintMuteColumn(juce::Graphics& g,const Column& column,juce::Rectangle<int> area) const {
        const auto* track = source.muteTrackData(column.track);
        if (!track || !column.channel) return;
        if (!track->issue.empty()) {
            g.setColour(juce::Colours::darkred);
            g.drawText(juce::String::fromUTF8(track->issue.c_str()),area.withHeight(16).reduced(3,0),
                juce::Justification::centredLeft);
            return;
        }
        const auto end = editor.document->segment().length;
        for (auto event = track->events.begin(); event != track->events.end(); ++event) {
            if (event->channel != *column.channel || event->target == event->channel) continue;
            const auto next = std::find_if(std::next(event),track->events.end(),[&](const auto& entry) {
                return entry.channel == event->channel;
            });
            const auto y = timeY(next != track->events.end() ? next->time : end);
            const auto box = juce::Rectangle<int>(area.getX(),y,area.getWidth(),timeY(event->time) - y)
                .getIntersection(area);
            if (box.isEmpty()) continue;
            const bool muted = event->target == music::mutedChannel;
            g.setColour(juce::Colour(muted ? 0xff6e6984 : 0xff536d87));
            g.fillRect(box.reduced(1,1));
            g.setColour(juce::Colours::white);
            g.setFont(juce::FontOptions(11.f));
            g.drawText(muted ? "Muted" : "→ " + juce::String(event->target + 1),box.reduced(3,0),
                juce::Justification::centred,false);
        }
        if (muteStroke && muteStroke->first.track == column.track &&
            muteStroke->first.channel == *column.channel) {
            for (const auto& cell : {std::optional(muteStroke->first),muteStroke->last}) {
                if (!cell) continue;
                const auto top = timeY(cell->end);
                g.setColour(juce::Colour(0xff172c68));
                g.drawRect(area.withY(top).withHeight(timeY(cell->begin)-top).reduced(1,0));
            }
        }
    }

    void paintPatternColumn(juce::Graphics& g,const Column& column,juce::Rectangle<int> area) const {
        const auto found = source.patternLanes.find(*column.pattern);
        if (found == source.patternLanes.end()) return;
        const auto& lane = *found->second;
        if (!lane.part || !lane.harmony) return;
        const auto& part = *lane.part;
        const auto end = editor.document->segment().length;
        const desktop::PatternRepeats repeats{lane.patternLength,dm::stylePatternLength(part.meter,part.measures),end};
        const auto draw = [&](Tick at,Tick limit,Tick duration,int pitch) {
            const auto bottom = timeY(at);
            const auto y = timeY(std::min(at + duration,limit));
            const auto x = area.getX() + 3 + pitch * (area.getWidth() - 7) / 127;
            g.fillRect(x,y,3,std::max(1,bottom - y));
        };
        const auto last = lastTick();
        g.setColour(desktop::pianoRollNoteColour(false,lane.noteColours));
        for (const auto& note : part.notes) {
            if (note.duration <= 0 || (note.variations & lane.visibleVariations) == 0) continue;
            const auto pitch = dm::styleNotePitch(part,note,lane.level,*lane.harmony);
            if (!pitch) continue;
            const auto grid = dm::styleGridTime(part.meter,note.grid);
            const auto at = grid + note.offset;
            if (at <= last && at < end && at + note.duration > first)
                draw(at,end,note.duration,*pitch);
            repeats.visit(grid,at,note.duration,first,last,[&](Tick base,Tick limit) {
                draw(base + at,limit,note.duration,*pitch);
            });
        }
    }

    void paintChordMapColumn(juce::Graphics& g,const Column& column,juce::Rectangle<int> area) const {
        g.setFont(timingTrackFont());
        if (!editor.chordMapIssue_.empty()) {
            g.setColour(juce::Colours::darkred);
            g.drawText(editor.chordMapIssue_,area.withHeight(16).reduced(3,0),juce::Justification::centredLeft);
            return;
        }
        for (const auto& ref : editor.chordMaps_) {
            if (ref.track != column.track) continue;
            const auto y = timeY(column.meter.measureStart(ref.time));
            const bool selected = editor.kind_ == Selection::chordMapRef &&
                editor.event_ == std::pair(ref.track,ref.index);
            const auto label = !ref.source.assigned() ? "Empty" :
                ref.source.name.empty() ? ref.source.filename : ref.source.name;
            const auto box = area.withY(y - 15).withHeight(14).reduced(2,0);
            g.setColour(juce::Colour(selected ? 0xffffffc0 : 0xfff1f1f1));
            g.fillRect(box);
            g.setColour(juce::Colours::black);
            g.drawText(juce::String::fromUTF8(label.c_str()),box.reduced(2,0),juce::Justification::centredLeft);
        }
    }

    const Canvas::ParamRow* parameterRow(dm::ParamAddress address) const {
        const auto row = std::ranges::find(source.paramRows,address,&Canvas::ParamRow::address);
        return row == source.paramRows.end() ? nullptr : &*row;
    }

    static bool parameterUsesMilliseconds(const Canvas::ParamRow* row) {
        return row && row->clockTime && row->echo && row->echo->target.timeFormat == dm::paramTimeReference;
    }

    Tick parameterTick(Tick time, bool milliseconds) const {
        return milliseconds ? tempo.ticks(time / 1000.0) : time;
    }

    Tick parameterTime(Tick tick, bool milliseconds) const {
        return milliseconds ? tempo.sample(tick, 1000.) : tick;
    }

    float parameterMaximum(const Column& column) const {
        const auto* row = parameterRow(*column.parameter);
        return row && row->echo ? echoParameterMaximum : 1.f;
    }

    float parameterX(std::size_t index,double value,float maximum) const {
        return static_cast<float>(xFor(index) + 5 + (columns[index].width - 10) * std::clamp(value / maximum,0.,1.));
    }

    float parameterValueAt(std::size_t index,int x,float maximum) const {
        return maximum * std::clamp(float(x - xFor(index) - 5) / (columns[index].width - 10),0.f,1.f);
    }

    void paintParameterColumn(juce::Graphics& g,std::size_t index,juce::Rectangle<int> area) const {
        const auto& column = columns[index];
        const auto address = *column.parameter;
        const auto* track = paramTrack(editor.document->segment(),address.track);
        if (!track) return;
        if (!track->issue.empty()) {
            g.setColour(juce::Colours::darkred);
            g.drawText(juce::String::fromUTF8(track->issue.c_str()),area.withHeight(16).reduced(3,0),
                juce::Justification::centredLeft);
        }
        if (address.object >= track->objects.size()) return;
        const auto& object = track->objects[address.object];
        if (address.parameter >= object.parameters.size()) return;
        const auto& lane = object.parameters[address.parameter];
        const auto maximum = parameterMaximum(column);
        const bool milliseconds = parameterUsesMilliseconds(parameterRow(address));
        const auto draw = [&](const music::ParameterCurve& curve,bool selected) {
            const auto start = parameterTick(curve.start, milliseconds);
            const auto end = parameterTick(curve.end, milliseconds);
            if (end < first || start > lastTick()) return;
            const auto bottom = timeY(start);
            const auto top = std::min(bottom - 2,timeY(end));
            g.setColour(juce::Colour(selected ? 0xffc0cce1 : 0xffe4e8ee));
            g.fillRect(area.getX()+1,top,area.getWidth()-2,bottom-top);
            if (!music::knownParameterShape(curve.shape)) return;
            juce::Path path;
            const auto at = [&](double fraction) {
                return parameterX(index,music::parameterValue(curve,fraction),maximum);
            };
            path.startNewSubPath(at(0),static_cast<float>(bottom));
            constexpr int samples = 32;
            for (int i = 1; i <= samples; ++i) {
                const auto fraction = i / double(samples);
                auto y = bottom + (top - bottom) * fraction;
                if (milliseconds && end > start) {
                    const auto time = curve.start + std::llround((curve.end - curve.start) * fraction);
                    y = timeY(parameterTick(time, true));
                }
                path.lineTo(at(fraction),static_cast<float>(y));
            }
            g.setColour(juce::Colour(selected ? 0xff000080 : 0xff22549d));
            g.strokePath(path,juce::PathStrokeType(1.4f));
            if (selected) {
                g.fillRect(at(0)-2,static_cast<float>(bottom)-2,4.f,4.f);
                g.fillRect(at(1)-2,static_cast<float>(top)-2,4.f,4.f);
            }
        };
        const auto* gesture = paramDrag && paramDrag->column == index ? &*paramDrag : nullptr;
        const auto selection = editor.param_ == address ? editor.paramCurveSelection() : std::vector<std::size_t>{};
        for (std::size_t i = 0; i < lane.curves.size(); ++i) {
            draw(gesture && gesture->index == i && gesture->preview ? *gesture->preview : lane.curves[i],
                selectedContains(selection,i));
        }
        if (gesture && !gesture->index && gesture->preview) draw(*gesture->preview,true);
    }

    void paintTimedColumn(juce::Graphics& g, std::size_t i, juce::Rectangle<int> area) const {
        const auto& column = columns[i];
        juce::Graphics::ScopedSaveState clip(g);
        if (!g.reduceClipRegion(area)) return;
        paintTimelineRowBackground(g, area, editor.header_ == column.track,
            desktop::TimelineBackgroundDirection::leftToRight);
        paintGrid(g, area, column.meter, false);
        if (column.wave) {
            paintWave(g, i, area);
            return;
        }
        if (column.pattern) {
            paintPatternColumn(g,column,area);
            return;
        }
        if (column.trackClass == dm::muteTrackClass) {
            paintMuteColumn(g,column,area);
            return;
        }
        if (column.trackClass == dm::chordMapTrackClass) {
            paintChordMapColumn(g,column,area);
            return;
        }
        if (column.parameter) {
            paintParameterColumn(g,i,area);
            return;
        }
        if (column.controller) {
            const auto draw = [&](const music::Curve& curve,bool selected) {
                const auto end = curve.time + curve.duration;
                if (end < first || curve.time > lastTick()) return;
                juce::Path shape;
                constexpr int points = 32;
                for (int point = 0; point <= points; ++point) {
                    const auto fraction = point / double(points);
                    const auto value = music::curveValue(curve, fraction);
                    const auto x = static_cast<float>(curveX(i, value));
                    const auto y = static_cast<float>(timeY(curve.time + static_cast<Tick>(curve.duration * fraction)));
                    if (point == 0) shape.startNewSubPath(x, y);
                    else shape.lineTo(x, y);
                }
                g.setColour(desktop::pianoRollNoteColour(selected));
                g.strokePath(shape, juce::PathStrokeType(1.4f));
                if (selected) {
                    g.fillRect(static_cast<int>(std::lround(curveX(i, curve.start))) - 2,
                        timeY(curve.time) - 2, 5, 5);
                    g.fillRect(static_cast<int>(std::lround(curveX(i, curve.end))) - 2,
                        timeY(end) - 2, 5, 5);
                }
            };
            for (const auto& ref : editor.document->segment().curves) {
                if (!inControllerColumn(column, ref)) continue;
                const auto& curve = draggingCurve && draggingCurve->column == i &&
                    draggingCurve->index == ref.index && draggingCurve->revision == editor.document->revision()
                    ? draggingCurve->preview : ref.curve;
                const auto selected = editor.kind_ == Selection::curve && editor.track_ == column.track &&
                    editor.partChannel_ == column.channel && selectedContains(editor.selection_.curves, ref.index);
                draw(curve,selected);
            }
            if (drawingCurve && drawingCurve->column == i && drawingCurve->preview)
                draw(drawingCurve->curve,true);
        } else if (const auto kind = Canvas::movableStrip(column.trackClass)) {
            g.setFont(timingTrackFont());
            std::array<int,2> previousY{INT_MIN,INT_MIN};
            const auto items = source.stripItems(column.track, *kind, column.meter);
            const auto selectedItem = editor.kind_ == *kind && editor.event_ && editor.event_->first == column.track
                ? std::ranges::find(items,editor.event_->second,&Canvas::StripItem::index) : items.end();
            const bool showsContext = *kind == Selection::tempo || *kind == Selection::meter ||
                *kind == Selection::band || *kind == Selection::chord || *kind == Selection::command ||
                *kind == Selection::styleRef || *kind == Selection::signpost ||
                *kind == Selection::scriptCall || *kind == Selection::segmentRef;
            const Canvas::StripItem* context = nullptr;
            for (const auto& item : items) {
                if (showsContext && item.anchor < first &&
                    (!context || item.anchor >= context->anchor)) context = &item;
                const auto y = timeY(item.anchor);
                const auto lane = *kind == Selection::marker && item.lower ? 1u : 0u;
                if (y <= gridTop() || y > gridBottom() || y == previousY[lane]) continue;
                if (selectedItem != items.end() && selectedItem->anchor == item.anchor &&
                    selectedItem->lower == item.lower && &*selectedItem != &item)
                    continue;
                if (selectedItem == items.end() || selectedItem->anchor != item.anchor) {
                    if (*kind == Selection::tempo) {
                        const auto tempo = source.tempoLabels.find({column.track,item.anchor});
                        if (tempo != source.tempoLabels.end() && tempo->second != item.index) continue;
                    }
                    const auto front = *kind == Selection::segmentRef ? editor.segmentTriggerFront(column.track,item.anchor) :
                        *kind == Selection::scriptCall ? editor.scriptRoutineFront(column.track,item.anchor) : std::nullopt;
                    if (front && *front != item.index && std::ranges::find(items,*front,&Canvas::StripItem::index) != items.end())
                        continue;
                }
                const auto anchor = *kind == Selection::marker
                    ? area.withWidth(area.getWidth() / 2).translated(static_cast<int>(lane) * area.getWidth() / 2,0)
                    : area;
                const auto* group = editor.kind_ == *kind && *kind == Selection::scriptCall
                    ? editor.selectedScriptRoutineGroup() : nullptr;
                const bool selected = editor.kind_ == *kind && editor.event_ && editor.event_->first == column.track &&
                    (editor.event_->second == item.index || (group && selectedContains(group->events,item.index)) ||
                     (*kind == Selection::segmentRef && selectedContains(editor.selectedSegmentTriggers_,item.index)));
                g.setColour(selected ? juce::Colour(0xffffffc0) : juce::Colour(0xfff1f1f1));
                g.fillRect(anchor.getX() + 2, y - 15, anchor.getWidth() - 4, 14);
                g.setColour(juce::Colours::black);
                g.drawText(item.label, anchor.getX() + 4, y - 15, anchor.getWidth() - 8, 14,
                    juce::Justification::centredLeft);
                previousY[lane] = y;
            }
            const auto pulse = Canvas::stripPulse(*kind);
            const auto at = column.meter.boundaryAtOrAfter(first, pulse);
            const auto y = timeY(at);
            if (context && y >= gridTop() + 15 && std::ranges::none_of(items, [&](const auto& item) {
                    return item.anchor >= first && item.anchor <= at;
                })) {
                g.setColour(juce::Colour(0xff737373));
                g.drawText(context->label, area.getX() + 4, y - 15, area.getWidth() - 8, 14,
                    juce::Justification::centredLeft);
            }
            if (timedDrag && timedDrag->source.row.index == column.track && timedDrag->destination) {
                const auto y = timeY(timedDrag->destination->time);
                const auto width = *kind == Selection::marker ? area.getWidth() / 2 : area.getWidth();
                const auto x = area.getX() + (timedDrag->source.item.lower ? width : 0);
                g.setColour(juce::Colour(0xff172c68));
                g.drawRect(x + 1,y - 15,width - 2,14);
            }
            if (referenceDrag && referenceDrag->column == i && referenceDrag->destination) {
                const auto delta = *referenceDrag->destination - referenceDrag->beat;
                g.setColour(juce::Colour(0xff172c68));
                for (const auto& item : items) {
                    if (selectedContains(referenceDrag->items,item.index))
                        g.drawRect(area.getX()+1,timeY(item.anchor+delta)-15,area.getWidth()-2,14);
                }
            }
        }
    }

    void paint(juce::Graphics& output) override {
        static const bool profile =
            juce::SystemStats::getEnvironmentVariable("PRODUCER_VERTICAL_PAINT_PROFILE", {}) == "1";
        desktop::paintEditorRegion(output, getLocalBounds(), "Vertical Timeline",
            [this](juce::Graphics& graphics) {
                if (!profile) {
                    paintTimeline(graphics);
                    return;
                }

                const auto clip = graphics.getClipBounds();
                const auto begin = juce::Time::getHighResolutionTicks();
                paintTimeline(graphics);
                const auto end = juce::Time::getHighResolutionTicks();
#if PRODUCER_DESKTOP_RESKIA
                const auto* renderer = desktop::isReskiaRaster(graphics) ? "Reskia" : "JUCE";
#else
                const auto* renderer = "JUCE";
#endif
                juce::Logger::writeToLog(juce::String("Vertical Timeline paint renderer=") + renderer
                    + " playing=" + juce::String(editor.playhead_.has_value() ? 1 : 0)
                    + " begin=" + juce::String(begin) + " end=" + juce::String(end)
                    + " clip=" + juce::String(clip.getWidth()) + "x" + juce::String(clip.getHeight()));
            });
    }

    void paintTimeline(juce::Graphics& g) {
        g.fillAll(juce::Colour(0xffc0c0c0));
        paintRuler(g);
        {
            juce::Graphics::ScopedSaveState clip(g);
            g.reduceClipRegion(rulerWidth, 0, gridRight() - rulerWidth, getHeight() - rail);
            for (std::size_t i = 0; i < columns.size(); ++i) {
                const auto x = xFor(i);
                const auto& column = columns[i];
                if (controllerHidden(column) || x + column.width <= rulerWidth || x >= gridRight()) continue;
                const juce::Rectangle<int> roll{x, gridTop(), column.width, gridHeight()};
                if (column.piano()) paintPiano(g, i, roll);
                else paintTimedColumn(g, i, roll);
                if (editor.rulerSelected_ && editor.range_ && editor.selectedStrips_.contains(column.track)) {
                    const auto top = std::max(gridTop(),timeY(editor.range_->second));
                    const auto bottom = std::min(gridBottom(),timeY(editor.range_->first));
                    if (bottom > top) {
                        g.setColour(juce::Colour(0x44232c57));
                        g.fillRect(x,top,column.width,bottom-top);
                    }
                }
                const auto header = juce::Rectangle<int>{x, selectorHeight, column.width, headerHeight};
                Canvas::paintStripHeader(g, header, editor.header_ == column.track,
                    desktop::TimelineBackgroundDirection::leftToRight);
                paintSelector(g, {x, 0, column.width, selectorHeight}, editor.selectedStrips_.contains(column.track));
                g.setColour(juce::Colours::black);
                g.setFont(timingTrackFont());
                const auto instruments = instrumentArea(i);
                const auto variations = waveVariationArea(i);
                const auto titleEnd = !instruments.isEmpty() ? instruments.getX() :
                    !variations.isEmpty() ? variations.getX() : header.getRight();
                g.drawText(column.title, header.withRight(titleEnd).reduced(4,0),juce::Justification::centredLeft);
                if (!instruments.isEmpty()) paintInstrumentControls(g,i,instruments);
                if (!variations.isEmpty()) paintWaveVariation(g,variations);
                g.fillRect(x + column.width - 1, 0, 1, gridBottom() + keyboardHeight);
            }
        }
        g.setColour(juce::Colours::black);
        g.fillRect(0, gridBottom(), gridRight(), 1);
        g.fillRect(0, gridTop() - 1, gridRight(), 1);
        paintSelector(g,{0,0,rulerWidth,selectorHeight},
            source.entireRulerSelected(editor.document->segment().length));
        g.setColour(juce::Colours::black);
        g.setFont(juce::FontOptions(11.f));
        g.drawText(TRANS(browse ? "Follow" : showClock ? (showMusic ? "Bar / Sec" : "Sec") : "Bar"),
            4, selectorHeight, rulerWidth - 8, headerHeight, juce::Justification::centredLeft);
        if (!editor.playhead_ || editor.verticalPages_) {
            g.setColour(editor.playhead_ ? juce::Colours::red : juce::Colour(0xff1818c0));
            g.fillRect(positionLine(editor.playhead_.value_or(editor.cursor)));
        }
    }

    juce::Rectangle<int> positionLine(Tick tick) const {
        const auto y = timeY(tick);
        if (y < gridTop() || y > gridBottom() || gridHeight() <= 0)
            return {};
        return {0, std::min(y, gridBottom() - 1), gridRight(), 1};
    }

    static void paintSelector(juce::Graphics& g,juce::Rectangle<int> area,bool selected) {
        g.setColour(juce::Colour(0xfff3f3f3));
        g.fillRect(area);
        g.setColour(juce::Colour(selected ? 0xffe72c36 : 0xffb8b8b8));
        g.fillRect(area.reduced(1));
    }

    void setStripSelection(std::size_t track,bool selected) {
        const auto changed = selected ? editor.selectedStrips_.insert(track).second
            : editor.selectedStrips_.erase(track) != 0;
        if (changed) editor.notifySelection();
    }

    const dm::NoteRef* hitNote(std::size_t i, juce::Point<int> point) const {
        const auto& column = columns[i];
        const auto& notes = editor.document->segment().notes;
        for (const auto& ref : notes | std::views::reverse)
            if (ref.track == column.track && ref.note.channel == column.channel &&
                noteBounds(i, ref.note).contains(point)) return &ref;
        return nullptr;
    }

    static bool inControllerColumn(const Column& column, const dm::CurveRef& ref) {
        return ref.supported && ref.track == column.track && ref.curve.channel == column.channel &&
            ref.curve.controller == *column.controller && !ref.curve.milliseconds;
    }

    double curveX(std::size_t i, double value) const {
        const auto& column = columns[i];
        const auto controller = *column.controller;
        const auto low = music::controllerMinimum(controller);
        const auto range = std::max(1, music::controllerMaximum(controller) - low);
        return xFor(i) + 2 + (column.width - 5) * (value - low) / range;
    }

    int curveValueAt(std::size_t i, int x) const {
        const auto& column = columns[i];
        const auto controller = *column.controller;
        const auto low = music::controllerMinimum(controller);
        const auto high = music::controllerMaximum(controller);
        const auto fraction = std::clamp((x - xFor(i) - 2.) / (column.width - 5), 0., 1.);
        return low + static_cast<int>(std::lround(fraction * (high - low)));
    }

    const Canvas::WaveLane* waveLane(const Column& column) const {
        const auto lane = std::ranges::find_if(source.waveLanes, [&](const auto& entry) {
            return entry.info.address == column.wave;
        });
        return lane == source.waveLanes.end() ? nullptr : &*lane;
    }

    bool waveInColumn(const Column& column, const dm::WaveItem& item) const {
        if (!column.wave || item.layer != column.layer ||
            dm::WavePartAddress{item.address.track, item.address.part} != column.wave) return false;
        const auto* lane = waveLane(column);
        return lane && source.waveVisible(*lane, item, lane->visible(), false);
    }

    juce::Rectangle<int> waveBounds(std::size_t i, const dm::WaveItem& item) const {
        const auto [begin, end] = dm::waveDisplaySpan(item, tempo);
        const auto bottom = timeY(begin), top = timeY(end);
        return {xFor(i) + 2, top, columns[i].width - 4, std::max(2, bottom - top)};
    }

    void previewWave(const juce::MouseEvent& event) {
        auto& drag = *draggingWave;
        drag.preview = drag.initial;
        if (event.getDistanceFromDragStart() < 3 || drag.revision != editor.document->revision()) return;
        auto preview = drag.initial;
        if (!drag.resizeEnd) {
            const auto i = columnAt(event.x);
            if (!i || !isGridY(event.y)) return;
            const auto& column = columns[*i];
            const auto* lane = waveLane(column);
            if (!lane) return;
            const auto part = lane->info.address;
            if (part != dm::WavePartAddress{preview.address.track, preview.address.part} &&
                (part.part == SIZE_MAX || (preview.variations & lane->info.settings.variations) != preview.variations))
                return;
            preview.address.track = part.track;
            preview.address.part = part.part;
            preview.layer = column.layer;
            preview.clockTime = lane->info.clockTime;
            if (!waveInColumn(column, preview)) return;
        }
        const auto [begin, end] = dm::waveTimelineSpan(drag.initial, tempo);
        const auto anchor = drag.resizeEnd ? end : begin;
        const auto delta = tickAt(event.y) - drag.tickAtPress;
        const bool unsnapped = editor.snap_ == 0 || event.mods.isAltDown();
        const auto position = anchor + delta;
        const auto target = std::max<Tick>(drag.resizeEnd ? begin + 1 : 0,
            unsnapped || !delta ? position : editor.snapped(position, preview.address.track));
        if (preview.clockTime == drag.initial.clockTime) {
            if (delta) preview.placement = dm::wavePlacementAt(drag.initial, tempo, target, drag.resizeEnd, unsnapped);
        } else if (preview.clockTime) {
            constexpr auto rate = 10000000;
            preview.placement.time = tempo.sample(target, rate);
            if (preview.placement.duration)
                preview.placement.duration = std::max<Tick>(1, tempo.sample(end, rate) - tempo.sample(begin, rate));
        } else {
            preview.placement.time = target;
            if (preview.placement.duration) {
                const auto duration = preview.placement.duration / 10000000.0;
                preview.placement.duration = std::max<Tick>(1, tempo.ticks(tempo.seconds(target) + duration) - target);
            }
        }
        (void)dm::waveTimelineSpan(preview, tempo);
        drag.preview = std::move(preview);
    }

    void paintWave(juce::Graphics& g, std::size_t i, juce::Rectangle<int> area) const {
        for (const auto& event : source.waveItems) {
            const bool preview = draggingWave && draggingWave->initial.address == event.address &&
                draggingWave->revision == editor.document->revision();
            const auto& wave = preview ? draggingWave->preview : event;
            if (!waveInColumn(columns[i], wave)) continue;
            const auto rect = waveBounds(i, wave);
            const auto visible = rect.getIntersection(area);
            if (visible.isEmpty()) continue;
            const auto selected = selectedContains(editor.waves_, event.address);
            g.setColour(juce::Colour(selected ? 0xffffffb8 : 0xffd8e4ef));
            g.fillRect(rect);
            g.setColour(juce::Colour(selected ? 0xff25205c : 0xff485c74));
            g.drawRect(rect);
            const auto* thumbnail = editor.waveThumbnail ? editor.waveThumbnail(wave.reference) : nullptr;
            if (thumbnail && thumbnail->frames && !thumbnail->peaks.empty()) {
                const auto offset = thumbnail->rate * (wave.placement.offset / 10000000.0);
                const auto seconds = wave.clockTime ? wave.placement.duration / 10000000.0 :
                    std::max(0.0, tempo.seconds(wave.placement.time + wave.placement.duration) -
                        tempo.seconds(wave.placement.time) - wave.placement.offset / 10000000.0);
                const auto length = thumbnail->rate * seconds * std::exp2(wave.placement.pitch / 1200.0);
                const auto halfWidth = std::max(1, rect.getWidth() / 2 - 4);
                for (int y = visible.getY(); y < visible.getBottom(); ++y) {
                    auto frame = offset + length * (rect.getBottom() - y - 1) / rect.getHeight();
                    if ((wave.loopStart || wave.loopEnd) && wave.loopEnd >= wave.loopStart &&
                        frame >= wave.loopEnd + 1.0)
                        frame = wave.loopStart + std::fmod(frame - wave.loopStart,
                            wave.loopEnd - wave.loopStart + 1.0);
                    if (!std::isfinite(frame) || frame < 0 || frame >= thumbnail->frames) continue;
                    const auto peak = static_cast<std::size_t>(frame * thumbnail->peaks.size() / thumbnail->frames);
                    const auto& [low, high] = thumbnail->peaks[std::min(peak, thumbnail->peaks.size() - 1)];
                    g.drawHorizontalLine(y, static_cast<float>(rect.getCentreX() + low * halfWidth),
                        static_cast<float>(rect.getCentreX() + high * halfWidth));
                }
            }
            auto label = thumbnail ? thumbnail->name :
                juce::String(wave.reference.filename).fromLastOccurrenceOf("\\", false, false)
                    .fromLastOccurrenceOf("/", false, false);
            if (label.isEmpty()) label = wave.hasSource() ? "Wave" : "Empty Wave";
            const auto caption = rect.withY(std::max(rect.getY(), visible.getBottom() - 14))
                .withHeight(std::min(rect.getHeight(), 14));
            g.setColour(juce::Colour(selected ? 0xffffffb8 : 0xffeef4ff));
            g.fillRect(caption.reduced(1, 0));
            g.setColour(wave.hasSource() ? juce::Colours::black : juce::Colours::darkred);
            g.setFont(timingTrackFont());
            g.drawText(label, caption.reduced(3, 0),
                juce::Justification::centredLeft);
        }
        if (waveDrop && waveDrop->first == i) {
            g.setColour(juce::Colour(0x22173672));
            g.fillRect(area);
            g.setColour(juce::Colour(0xff173672));
            g.drawRect(area);
            g.fillRect(area.getX(), timeY(waveDrop->second), area.getWidth(), 1);
        }
    }

    void selectWave(std::size_t i, juce::Point<int> point,bool extend,bool gesture) {
        const auto& column = columns[i];
        if (!isGridY(point.y)) {
            editor.clearSelection(false);
            editor.wavePart_ = column.wave;
            editor.kind_ = Selection::wave;
            for (const auto& wave : source.waveItems)
                if (waveInColumn(column,wave)) editor.waves_.push_back(wave.address);
            editor.notifySelection();
            return;
        }
        const auto at = std::clamp<Tick>(tickAt(point.y), 0, editor.document->segment().length);
        editor.cursor = at;
        for (const auto& wave : source.waveItems | std::views::reverse) {
            if (!waveInColumn(column, wave) || !waveBounds(i, wave).contains(point)) continue;
            if (extend && editor.wavePart_ == column.wave) {
                const auto found = std::ranges::find(editor.waves_,wave.address);
                if (found == editor.waves_.end()) editor.waves_.push_back(wave.address);
                else editor.waves_.erase(found);
                editor.notifySelection();
                return;
            }
            editor.selectWave(wave.address);
            if (gesture) draggingWave = WaveDrag{wave, wave, at, editor.document->revision(),
                point.y <= waveBounds(i, wave).getY() + 4};
            return;
        }
        editor.clearSelection(false);
        editor.wavePart_ = column.wave;
        editor.kind_ = Selection::wave;
        editor.notifySelection();
    }

    void selectController(std::size_t i, juce::Point<int> point, bool extend,bool gesture = false) {
        const auto& column = columns[i];
        source.activate({column.track, *column.channel});
        if (!extend) editor.clearSelection(false);
        source.showCurve(*column.controller);
        source.ccFocus = true;
        const auto& segment = editor.document->segment();
        const auto at = std::clamp<Tick>(tickOnGrid(point.y, column.meter, false), 0, segment.length);
        editor.kind_ = Selection::curve;
        editor.cursor = at;
        if (auto* row = source.activePart(); row && row->armedController == column.controller && gesture && !extend) {
            row->armedController.reset();
            const auto snapped = std::clamp<Tick>(editor.snapped(at,column.track),0,segment.length);
            if (snapped < segment.length) {
                music::Curve curve;
                curve.controller = *column.controller;
                curve.channel = *column.channel;
                curve.time = snapped;
                curve.duration = 1;
                curve.shape = 4;
                curve.flags = 1;
                curve.start = curve.end = static_cast<std::int16_t>(curveValueAt(i,point.x));
                drawingCurve = CurveDraw{i,curve,at,editor.document->revision()};
            }
            editor.notifySelection();
            return;
        }
        for (const auto& ref : segment.curves | std::views::reverse) {
            if (!inControllerColumn(column, ref)) continue;
            const auto& curve = ref.curve;
            const auto end = curve.time + curve.duration;
            const auto near = [&](Tick tick, double value) {
                return std::abs(timeY(tick) - point.y) <= 5 && std::abs(curveX(i, value) - point.x) <= 5;
            };
            const auto part = near(end, curve.end) ? CurveDrag::Part::end :
                near(curve.time, curve.start) ? CurveDrag::Part::start : CurveDrag::Part::body;
            if (part == CurveDrag::Part::body) {
                if (at < curve.time || at > end || curve.duration <= 0) continue;
                const auto fraction = (at - curve.time) / double(curve.duration);
                if (std::abs(curveX(i, music::curveValue(curve, fraction)) - point.x) > 5) continue;
            }
            if (extend) toggle(editor.selection_.curves, ref.index);
            else if (gesture) {
                editor.selection_.curves = {ref.index};
                draggingCurve = CurveDrag{i, ref.index, curve, curve, at,
                    curveValueAt(i, point.x), editor.document->revision(), part};
            } else editor.selection_.curves = {ref.index};
            break;
        }
        editor.notifySelection();
    }

    void showControllerMenu(const Column& column,juce::Point<int> position) {
        const Canvas::PartKey key{column.track,*column.channel};
        const auto part = source.parts.find(key);
        if (part == source.parts.end()) return;
        static ProducerMenuLook look{220,ProducerMenuLook::Scope::popupAndSubmenus};
        juce::PopupMenu menu;
        menu.setLookAndFeel(&look);
        menu.addItem(1,TRANS("Add New CC Track..."));
        menu.addItem(2,foldedControllers.contains(key) ? "Show CC Tracks" : "Hide CC Tracks",!part->second->info.controllers.empty());
        menu.addSeparator();
        menu.addItem(3,TRANS("Properties"),bool(editor.requestProperties));
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this)
            .withTargetScreenArea({position.x,position.y,1,1}),
            [safe = juce::Component::SafePointer<VerticalCanvas>(this),key](int action) {
                if (!safe || !safe->source.parts.contains(key)) return;
                if (action == 1) {
                    safe->foldedControllers.erase(key);
                    safe->recalculateOffsets();
                    safe->syncScrollbars();
                    safe->source.addControllerLane(key);
                } else if (action == 2) {
                    if (!safe->foldedControllers.erase(key)) safe->foldedControllers.insert(key);
                    safe->recalculateOffsets();
                    safe->syncScrollbars();
                } else if (action == 3 && safe->editor.requestProperties) safe->editor.requestProperties();
                safe->repaint();
            });
    }

    void previewController(const juce::MouseEvent& event) {
        auto& draw = *drawingCurve;
        const auto length = editor.document->segment().length;
        if (draw.revision != editor.document->revision() || event.getDistanceFromDragStart() < 3 ||
            draw.curve.time >= length) return;
        auto& curve = draw.curve;
        const auto target = tickAt(event.y);
        const auto span = target - (editor.snap_ == 0 ? curve.time : draw.pointerStart);
        curve.duration = std::clamp<Tick>(span,1,std::min<Tick>(INT32_MAX,length-curve.time));
        curve.end = static_cast<std::int16_t>(curveValueAt(draw.column,event.x));
        curve.resetDuration = std::clamp<Tick>(length-curve.time-(curve.controller.type == 3 ? 0 : curve.duration),0,INT32_MAX);
        draw.preview = true;
    }

    static Canvas::NoteHandle noteHandle(juce::Rectangle<int> bounds,juce::Point<int> point) {
        if (bounds.getHeight() >= 11) {
            if (point.y < bounds.getY() + 3) return Canvas::NoteHandle::end;
            if (point.y >= bounds.getBottom() - 3) return Canvas::NoteHandle::start;
        }
        if (bounds.getWidth() >= 5 && point.x >= bounds.getRight() - 2)
            return Canvas::NoteHandle::velocity;
        return Canvas::NoteHandle::move;
    }

    void finishNoteAudition() {
        if (std::exchange(noteAudition,{}) && editor.stopEditedNoteAudition)
            editor.stopEditedNoteAudition();
    }

    void selectPiano(std::size_t i, juce::Point<int> point, bool extend,bool gesture) {
        const auto& column = columns[i];
        source.activate({column.track, *column.channel});
        source.clearCCFocus();
        auto* part = source.activePart();
        if (!part) return;
        const bool onKeyboard = point.y >= gridBottom();
        const auto pitch = onKeyboard ? keyboardPitchAt(i, point) : pitchAt(i, point.x);
        part->cursorPitch = pitch;
        if (onKeyboard) {
            source.selectHeader(column.track);
            if (gesture && point.y < gridBottom() + keyboardHeight && editor.auditionKey)
                editor.auditionKey(*column.channel, part->info.groups, static_cast<std::uint8_t>(pitch), editor.cursor);
            return;
        }

        const auto end = Canvas::sequenceEnd(*part, editor.document->segment(), column.meter);
        const auto at = std::clamp(tickOnGrid(point.y, column.meter, true), std::min(part->begin, end), end);
        const auto* hit = hitNote(i, point);
        const auto previous = editor.selection_.notes;
        const auto previousStatus = editor.statusNoteIndex_;
        editor.clearSelection(false);
        editor.cursor = at;
        editor.kind_ = Selection::note;
        if (hit) {
            if (extend) {
                editor.selection_.notes = previous;
                toggle(editor.selection_.notes,hit->index);
            } else {
                editor.selection_.notes = selectedContains(previous,hit->index)
                    ? previous : std::vector<std::size_t>{hit->index};
            }
            if (selectedContains(editor.selection_.notes,hit->index)) editor.statusNoteIndex_ = hit->index;
            if (gesture && !extend && !hit->note.milliseconds) {
                const auto handle = noteHandle(noteBounds(i,hit->note),point);
                const auto anchor = hit->note.time + (handle == Canvas::NoteHandle::end ? hit->note.duration : 0);
                dragging = NoteDrag{i,at,anchor,pitch,editor.document->revision(),handle,{},{}};
                for (const auto& ref : editor.document->segment().notes) {
                    if (ref.track == column.track && ref.note.channel == *column.channel &&
                        selectedContains(editor.selection_.notes,ref.index))
                        dragging->originals.push_back({ref.index,ref.note,{}});
                }
                if (editor.auditionEditedNote && editor.auditionEditedNote(hit->note,part->info.groups))
                    noteAudition = Canvas::NoteAudition{hit->index,hit->note.pitch,hit->note.velocity};
            }
        } else {
            editor.header_ = column.track;
            if (extend) {
                editor.selection_.notes = previous;
                editor.statusNoteIndex_ = previousStatus;
            }
            if (gesture)
                lasso = NoteLasso{i,point,{},previous,editor.selection_.notes,previousStatus};
        }
        editor.notifySelection();
    }

    void selectColumn(std::size_t index, juce::Point<int> point, bool popup) {
        const auto& column = columns[index];
        if (!isGridY(point.y)) {
            if (column.piano()) source.activate({column.track, *column.channel});
            if (column.pattern) source.selectPatternHeader(*column.pattern);
            else if (column.trackClass == dm::chordMapTrackClass) {
                editor.clearSelection(false);
                editor.kind_ = Selection::chordMapHeader;
                editor.header_ = column.track;
                editor.notifySelection();
            } else source.selectHeader(column.track);
            return;
        }
        const auto length = editor.document->segment().length;
        if (length <= 0) {
            source.selectHeader(column.track);
            return;
        }
        const auto at = std::clamp<Tick>(tickAt(point.y),0,length - 1);
        editor.cursor = at;
        if (column.pattern) {
            source.selectPatternHeader(*column.pattern);
            return;
        }
        if (column.trackClass == dm::bandTrackClass) {
            source.selectBandCell(column.track,at);
            return;
        }
        if (column.trackClass == dm::chordMapTrackClass) {
            editor.clearSelection(false);
            editor.kind_ = Selection::chordMapRef;
            editor.event_ = std::pair(column.track,SIZE_MAX);
            const auto measure = column.meter.measureStart(at);
            const auto ref = std::ranges::find_if(editor.chordMaps_,[&](const auto& entry) {
                return entry.track == column.track && column.meter.measureStart(entry.time) == measure;
            });
            if (ref != editor.chordMaps_.end()) editor.event_->second = ref->index;
            editor.notifySelection();
            return;
        }
        if (const auto kind = Canvas::movableStrip(column.trackClass)) {
            const auto lower = point.x >= xFor(index) + column.width / 2;
            const auto items = source.stripItems(column.track, *kind, column.meter);
            const auto hit = std::ranges::find_if(items, [&](const auto& item) {
                const auto y = timeY(item.anchor);
                return point.y <= y && point.y >= y - 15 &&
                    (*kind != Selection::marker || item.lower == lower);
            });
            if (*kind == Selection::tempo || *kind == Selection::meter) {
                if (*kind == Selection::tempo && hit != items.end()) {
                    const auto cell = source.timingCell(column.meter, hit->anchor, music::Pulse::beat);
                    const auto choices = source.temposIn(column.track, cell);
                    if (const auto* displayed = source.displayedTempo(column.track, cell.first, choices)) {
                        source.selectTimingCell(*kind, column.track, at, displayed->tempo.time, displayed->index);
                        return;
                    }
                }
                source.selectTimingCell(*kind, column.track, at,
                    hit == items.end() ? std::nullopt : std::optional(hit->anchor));
                return;
            }
            const auto markerRange = *kind == Selection::marker && popup ? editor.range_ : std::nullopt;
            editor.clearSelection(false);
            editor.kind_ = *kind;
            editor.event_ = std::pair(column.track,hit != items.end() ? hit->index : SIZE_MAX);
            editor.cursor = hit != items.end() ? hit->time : source.timedPosition(at,*kind,column.meter);
            if (*kind == Selection::marker) {
                editor.markerKind_ = lower ? dm::MarkerKind::enter : dm::MarkerKind::play;
                editor.range_ = markerRange;
                editor.rulerSelected_ = markerRange.has_value();
            }
            editor.notifySelection();
            return;
        }
        source.selectHeader(column.track);
    }

    std::optional<Canvas::MuteCell> muteCellAt(juce::Point<int> point) const {
        const auto i = columnAt(point.x);
        if (!i || !isGridY(point.y)) return {};
        const auto& column = columns[*i];
        if (column.trackClass != dm::muteTrackClass || !column.channel) return {};
        const auto at = tickAt(point.y);
        if (at < 0 || at >= editor.document->segment().length) return {};
        const auto* track = source.muteTrackData(column.track);
        if (!track || !track->issue.empty()) return {};
        const auto begin = column.meter.boundaryAtOrBefore(at,music::Pulse::beat);
        return Canvas::MuteCell{column.track,*column.channel,begin,
            std::min(editor.document->segment().length,nextBeat(column.meter,begin))};
    }

    std::optional<Canvas::MuteCell> muteStrokeEnd(juce::Point<int> point) const {
        const auto cell = muteCellAt(point);
        if (cell && cell->track == muteStroke->first.track && cell->channel == muteStroke->first.channel)
            return cell;
        return {};
    }

    void armTimedDrag(const Column& column,int y) {
        if (!editor.event_ || editor.event_->first != column.track || editor.event_->second == SIZE_MAX ||
            editor.kind_ == Selection::segmentRef || editor.kind_ == Selection::scriptCall) return;
        if (Canvas::movableStrip(column.trackClass) != editor.kind_) return;
        const auto row = std::ranges::find(source.trackRows,column.track,&Canvas::TrackRow::index);
        if (row == source.trackRows.end()) return;
        const auto items = source.stripItems(column.track,editor.kind_,column.meter);
        const auto item = std::ranges::find(items,editor.event_->second,&Canvas::StripItem::index);
        if (item == items.end() || y > timeY(item->anchor) || y < timeY(item->anchor) - 15) return;
        timedDrag = Canvas::StripDrag{{*row,editor.kind_,*item},editor.document->revision(),{}};
    }

    std::optional<Canvas::StripPlacement> timedDestination(const juce::MouseEvent& event) const {
        const auto column = columnAt(event.x);
        if (!column || columns[*column].track != timedDrag->source.row.index || !isGridY(event.y) ||
            std::abs(event.getDistanceFromDragStartY()) < 3) return {};
        const auto& lane = columns[*column];
        if (timedDrag->source.kind == Selection::marker &&
            (event.x >= xFor(*column) + lane.width / 2) != timedDrag->source.item.lower) return {};
        const auto destination = source.stripDestination(*timedDrag,tickAt(event.y));
        if (destination && event.mods.isAltDown() && destination->occupant) return {};
        return destination;
    }

    void pressReference(std::size_t i,const juce::MouseEvent& event,Selection kind) {
        const auto& column = columns[i];
        const auto& view = editor.document->segment();
        if (!isGridY(event.y) || view.length <= 0) {
            editor.clearSelection(false);
            editor.kind_ = kind;
            editor.header_ = column.track;
            editor.event_ = std::pair(column.track,SIZE_MAX);
            editor.notifySelection();
            if (event.mods.isPopupMenu()) editor.contextMenu(event.getScreenPosition());
            return;
        }
        const auto at = std::clamp<Tick>(tickOnGrid(event.y,column.meter,false),0,view.length-1);
        const auto beat = column.meter.boundaryAtOrBefore(at,music::Pulse::beat);
        std::optional<Canvas::StripItemHit> hit;
        const auto items = source.stripItems(column.track,kind,column.meter);
        const auto row = std::ranges::find(source.trackRows,column.track,&Canvas::TrackRow::index);
        if (row != source.trackRows.end()) {
            const auto selected = editor.kind_ == kind && editor.event_ && editor.event_->first == column.track
                ? std::optional(editor.event_->second) : std::nullopt;
            for (const auto& item : items) {
                const auto y = timeY(item.anchor);
                if (event.y > y || event.y < y-15) continue;
                const auto front = kind == Selection::scriptCall ? editor.scriptRoutineFront(column.track,item.anchor)
                    : editor.segmentTriggerFront(column.track,item.anchor);
                if (!hit || hit->item.anchor > item.anchor || selected == item.index ||
                    (selected != hit->item.index && front == item.index)) hit = Canvas::StripItemHit{*row,kind,item};
            }
        }
        const bool popup = event.mods.isPopupMenu();
        if (kind == Selection::segmentRef) {
            if (popup && editor.kind_ == kind && editor.event_ && editor.event_->first == column.track &&
                !editor.selectedSegmentTriggers_.empty()) {
                source.segmentTriggerMenu(event.getScreenPosition());
                return;
            }
            source.beginTriggerSelection(event,column.track,at,hit);
            auto drag = std::exchange(source.triggerDrag,{});
            source.gesture = Canvas::Gesture::none;
            if (!popup && !drag.items.empty())
                referenceDrag = ReferenceDrag{i,kind,drag.beat,drag.revision,std::move(drag.items),drag.clickSelection,{},{}};
            if (popup) source.segmentTriggerMenu(event.getScreenPosition());
            return;
        }
        const auto track = std::ranges::find(view.scripts,column.track,&dm::ScriptTrack::index);
        if (track == view.scripts.end()) return;
        if (popup || track->referenceTime || !track->issue.empty()) {
            if (!popup || editor.kind_ != kind || !editor.event_ ||
                editor.event_->first != column.track || !editor.selectedScriptRoutineGroup()) {
                const auto item = hit ? std::optional(hit->item.index) : source.scriptRoutineInCell(*track,column.meter,at,view.length);
                source.setScriptSelection(column.track,item,item ? track->events[*item].time : at,beat,{},!item);
            }
            if (popup) source.scriptCellMenu(event.getScreenPosition(),at);
            return;
        }
        source.beginScriptSelection(event,*track,at,hit);
        auto drag = std::exchange(source.scriptDrag,{});
        source.gesture = Canvas::Gesture::none;
        if (!drag.items.empty() || drag.rangeOnRelease)
            referenceDrag = ReferenceDrag{i,kind,drag.beat,drag.revision,std::move(drag.items),drag.clickSelection,
                drag.rangeOnRelease ? std::optional(drag.press) : std::nullopt,{}};
    }

    std::optional<Tick> referenceDestination(const juce::MouseEvent& event) const {
        const auto& drag = *referenceDrag;
        if (drag.revision != editor.document->revision() || drag.items.empty() ||
            columnAt(event.x) != drag.column || !isGridY(event.y) ||
            event.getDistanceFromDragStart() < 3) return {};
        const auto& column = columns[drag.column];
        const auto at = tickOnGrid(event.y,column.meter,false);
        const auto length = editor.document->segment().length;
        if (at < 0 || at >= length) return {};
        const auto beat = column.meter.boundaryAtOrBefore(at,music::Pulse::beat);
        if (beat == drag.beat) return {};
        const auto delta = beat-drag.beat;
        const auto items = source.stripItems(column.track,drag.kind,column.meter);
        const auto fits = [&](Tick time) { return time + delta >= 0 && time + delta < length; };
        for (const auto index : drag.items) {
            const auto item = std::ranges::find(items,index,&Canvas::StripItem::index);
            if (item == items.end() || !fits(item->time) || (item->relatedTime && !fits(*item->relatedTime))) return {};
        }
        if (source.positionStripGroup(column.track,drag.kind,drag.items,delta,event.mods.isAltDown()).empty()) return {};
        return beat;
    }

    void commitReference(const juce::MouseEvent& event) {
        const auto destination = referenceDestination(event);
        const auto drag = std::exchange(referenceDrag,{});
        if (drag->revision != editor.document->revision()) return;
        const auto& column = columns[drag->column];
        const auto track = column.track;
        if (destination) {
            auto placed = source.commitStripGroup(track,drag->kind,drag->items,*destination-drag->beat,
                event.mods.isAltDown(),drag->revision);
            if (placed.empty()) return;
            if (drag->kind == Selection::segmentRef)
                source.setTriggerSelection(track,std::move(placed),tickAt(event.y),*destination);
            else {
                const auto single = placed.size() == 1 ? std::optional(placed.front()) : std::nullopt;
                std::optional<ScriptRoutineGroup> group;
                if (!single) group = ScriptRoutineGroup{std::move(placed),editor.document->revision(),false};
                source.setScriptSelection(track,single,*destination,*destination,std::move(group));
            }
        } else if (drag->rangePosition && editor.selectedScriptTrack()) {
            source.selectScriptRange(*editor.selectedScriptTrack(),*drag->rangePosition);
        } else if (drag->clickSelection && !event.mouseWasDraggedSinceMouseDown()) {
            if (drag->kind == Selection::segmentRef)
                source.setTriggerSelection(track,{*drag->clickSelection},tickAt(event.y),drag->beat);
            else if (const auto* script = editor.selectedScriptTrack()) {
                const auto at = script->events[*drag->clickSelection].time;
                source.setScriptSelection(track,drag->clickSelection,at,drag->beat);
            }
        }
    }

    void pressParameter(std::size_t i,const juce::MouseEvent& event) {
        const auto& column = columns[i];
        const auto address = *column.parameter;
        const auto length = editor.document->segment().length;
        const auto at = std::clamp<Tick>(tickAt(event.y),0,std::max<Tick>(0,length - 1));
        const bool inRoll = isGridY(event.y) && length > 0;
        const bool press = event.mods.isLeftButtonDown() && !event.mods.isPopupMenu() && event.getNumberOfClicks() == 1;
        auto previous = editor.param_ == address ? editor.paramCurveSelection() : std::vector<std::size_t>{};
        editor.clearSelection(false);
        editor.kind_ = Selection::parameter;
        editor.param_ = address;
        editor.event_ = std::pair(address.track,SIZE_MAX);
        const auto* lane = editor.selectedParamLane();
        const auto* object = editor.selectedParamObject();
        const auto* row = parameterRow(address);
        const bool milliseconds = parameterUsesMilliseconds(row);
        if (inRoll) editor.cursor = source.timedPosition(at,Selection::parameter,column.meter);
        if (lane && inRoll) {
            const auto maximum = parameterMaximum(column);
            if (press && source.armedParam == address) {
                source.armedParam.reset();
                const auto value = parameterValueAt(i,event.x,maximum);
                const auto shape = maximum == echoParameterMaximum ? music::ParameterShape::sine : music::ParameterShape::linear;
                const auto time = std::min<Tick>(parameterTime(editor.cursor, milliseconds), INT32_MAX);
                paramDrag = ParamDrag{i,{}, {time,time,value,value,shape}, {},at,
                    editor.document->revision(),Canvas::ParamDrag::move};
            } else {
                for (std::size_t index = 0; index < lane->curves.size(); ++index) {
                    const auto& curve = lane->curves[index];
                    const auto startY = timeY(parameterTick(curve.start, milliseconds));
                    const auto endY = std::min(timeY(parameterTick(curve.end, milliseconds)),startY - 2);
                    if (event.y >= endY - 3 && event.y <= startY + 3) editor.event_->second = index;
                }
                if (const auto* curve = editor.selectedParamCurve()) {
                    editor.cursor = parameterTick(curve->start, milliseconds);
                    if (row && row->echo && (event.mods.isCommandDown() || event.mods.isPopupMenu())) {
                        const auto index = editor.event_->second;
                        if (press && event.mods.isCommandDown()) {
                            toggle(previous,index);
                            editor.setParamCurveSelection(std::move(previous),index);
                        } else if (event.mods.isPopupMenu() && selectedContains(previous,index)) {
                            editor.setParamCurveSelection(std::move(previous),index);
                        }
                    }
                    const bool editable = dm::velocityParameter(object->target,*lane) ||
                        (row && row->echo && row->echo->name.isNotEmpty() && dm::editableEchoCurve(*curve));
                    if (press && !event.mods.isCommandDown() && editable && curve->end >= curve->start &&
                        curve->end - curve->start <= std::min<Tick>(parameterTime(length, milliseconds), INT32_MAX)) {
                        const auto near = [&](double value,Tick time) {
                            return std::abs(parameterX(i,value,maximum) - event.x) <= 5 &&
                                std::abs(timeY(parameterTick(time, milliseconds))-event.y) <= 5;
                        };
                        const auto handle = near(curve->to,curve->end) ? Canvas::ParamDrag::end :
                            near(curve->from,curve->start) ? Canvas::ParamDrag::start : Canvas::ParamDrag::move;
                        paramDrag = ParamDrag{i,editor.event_->second,*curve,{},at,editor.document->revision(),handle};
                    }
                }
            }
        }
        editor.notifySelection();
        if (row && event.mods.isPopupMenu()) source.parameterMenu(*row,inRoll,event.getScreenPosition(),at);
    }

    void previewParameter(const juce::MouseEvent& event) {
        auto& drag = *paramDrag;
        if (drag.revision != editor.document->revision() || event.getDistanceFromDragStart() < 3) return;
        const auto& column = columns[drag.column];
        const auto maximum = parameterMaximum(column);
        const bool milliseconds = parameterUsesMilliseconds(parameterRow(*column.parameter));
        const auto segmentEnd = editor.document->segment().length;
        const auto length = std::min<Tick>(parameterTime(segmentEnd, milliseconds), INT32_MAX);
        const auto position = std::clamp<Tick>(tickAt(event.y),0,segmentEnd);
        const auto target = [&](Tick tick) { return event.mods.isAltDown() ? tick : editor.snapped(tick,column.track); };
        auto curve = drag.initial;
        if (!drag.index) {
            const auto at = std::clamp<Tick>(parameterTime(target(position), milliseconds),0,length);
            const auto value = parameterValueAt(drag.column,event.x,maximum);
            if (at < curve.start) {
                curve.end = curve.start;
                curve.start = at;
                curve.to = curve.from;
                curve.from = value;
            } else {
                curve.end = at;
                curve.to = value;
            }
            drag.preview = curve.start != curve.end ? std::optional(curve) : std::nullopt;
            return;
        }
        const auto delta = position - drag.pointer;
        const auto move = [&](Tick time) {
            if (delta == 0) return time;
            const auto tick = parameterTick(time, milliseconds);
            return parameterTime(target(tick + delta), milliseconds);
        };
        const auto change = event.getDistanceFromDragStartX() * maximum / (column.width - 10);
        if (drag.handle == Canvas::ParamDrag::start) {
            curve.start = std::clamp<Tick>(move(curve.start),0,std::max<Tick>(0,curve.end));
            curve.from = std::clamp(curve.from + change,0.f,maximum);
        } else if (drag.handle == Canvas::ParamDrag::end) {
            curve.end = std::clamp<Tick>(move(curve.end),std::min(length,curve.start),length);
            curve.to = std::clamp(curve.to + change,0.f,maximum);
        } else {
            const auto duration = curve.end - curve.start;
            curve.start = std::clamp<Tick>(move(curve.start),0,length - duration);
            curve.end = curve.start + duration;
            const auto low = std::min(0.f,-std::min(curve.from,curve.to));
            const auto high = std::max(0.f,maximum - std::max(curve.from,curve.to));
            const auto shift = std::clamp(change,low,high);
            curve.from += shift;
            curve.to += shift;
        }
        drag.preview = curve != drag.initial ? std::optional(curve) : std::nullopt;
    }

    juce::Rectangle<int> instrumentArea(std::size_t i) const {
        const auto& column = columns[i];
        if (!column.piano()) return {};
        const auto width = std::min(105,column.width / 2);
        return {xFor(i + 1) - width - 6,selectorHeight + 1,width,headerHeight - 3};
    }

    juce::Rectangle<int> waveVariationArea(std::size_t i) const {
        const auto& column = columns[i];
        if (!column.wave || column.wave->part == SIZE_MAX || column.layer != 0) return {};
        constexpr int width = 27;
        return {xFor(i+1)-width-6,selectorHeight + 1,width,headerHeight - 3};
    }

    void paintWaveVariation(juce::Graphics& g,juce::Rectangle<int> area) const {
        g.setColour(juce::Colour(0xfff5f5f5));
        g.fillRect(area);
        g.setColour(juce::Colour(0xff858585));
        g.drawRect(area);
        g.setColour(juce::Colours::black);
        g.setFont(juce::FontOptions(11.f));
        g.drawText("Var",area,juce::Justification::centred);
    }

    void paintInstrumentControls(juce::Graphics& g,std::size_t i,juce::Rectangle<int> area) const {
        const auto& column = columns[i];
        const auto part = source.parts.find({column.track,*column.channel});
        if (part == source.parts.end()) return;
        auto actions = area.removeFromRight(19);
        for (const auto button : {area,actions}) {
            g.setColour(juce::Colour(0xfff5f5f5));
            g.fillRect(button);
            g.setColour(juce::Colour(0xff858585));
            g.drawRect(button);
        }
        g.setColour(juce::Colours::black);
        g.setFont(juce::FontOptions(11.f));
        const auto name = part->second->controls.instrument.getButtonText();
        g.drawText(name.isEmpty() ? TRANS("No Instrument") : name,area.reduced(3,0),juce::Justification::centredLeft);
        desktop::drawControlIcon(g,"instrument-keyboard",actions.getCentreX() - 6,actions.getCentreY() - 6);
    }

    void mouseMove(const juce::MouseEvent& event) override {
        const auto i = columnAt(event.x);
        const bool inHeader = isHeaderY(event.y);
        const bool onSelector = isSelectorY(event.y);
        const auto divider = i && inHeader && !onSelector && xFor(*i + 1) - event.x <= 5;
        auto cursor = divider ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor;
        if (i && columns[*i].piano() && isGridY(event.y))
            if (const auto* hit = hitNote(*i,event.getPosition())) {
                switch (noteHandle(noteBounds(*i,hit->note),event.getPosition())) {
                    case Canvas::NoteHandle::move: cursor = juce::MouseCursor::DraggingHandCursor; break;
                    case Canvas::NoteHandle::velocity: cursor = juce::MouseCursor::LeftRightResizeCursor; break;
                    default: cursor = juce::MouseCursor::UpDownResizeCursor; break;
                }
            }
        setMouseCursor(cursor);
        juce::String tooltip;
        if (i && inHeader) {
            tooltip = columns[*i].title;
            if (onSelector) tooltip = "Select Track: " + tooltip;
            else if (waveVariationArea(*i).contains(event.getPosition())) tooltip = "Wave Variation Visibility";
            else if (const auto area = instrumentArea(*i); area.contains(event.getPosition())) {
                if (event.x >= area.getRight() - 19) tooltip = "Band actions";
                else if (const auto part = source.parts.find({columns[*i].track,*columns[*i].channel});
                         part != source.parts.end())
                    tooltip = part->second->controls.instrument.getTooltip();
            }
        }
        if (event.x < rulerWidth && inHeader)
            tooltip = onSelector ? "Select All Time" : browse ? "Follow Playback" : "Music Time / Clock Time";
        setTooltip(tooltip);
    }

    void mouseDown(const juce::MouseEvent& event) override {
        grabKeyboardFocus();
        const bool inHeader = isHeaderY(event.y);
        const bool inGrid = isGridY(event.y);
        const bool onSelector = isSelectorY(event.y);
        if (const auto i = columnAt(event.x)) {
            const auto& column = columns[*i];
            if (onSelector && event.mods.isLeftButtonDown() && !event.mods.isPopupMenu()) {
                stripSelection = !editor.selectedStrips_.contains(column.track);
                setStripSelection(column.track,*stripSelection);
                return;
            }
            if (inHeader && !onSelector && xFor(*i + 1) - event.x <= 5 &&
                event.mods.isLeftButtonDown() && !event.mods.isPopupMenu()) {
                resizing = Resize{*i, column.width};
                return;
            }
            const bool popup = event.mods.isPopupMenu();
            const bool extend = !popup && (event.mods.isShiftDown() || event.mods.isCommandDown());
            if (const auto area = waveVariationArea(*i); !popup && area.contains(event.getPosition())) {
                if (const auto* lane = waveLane(column))
                    source.waveVariationMenu(*lane).showMenuAsync(juce::PopupMenu::Options()
                        .withTargetComponent(this).withTargetScreenArea(area.withPosition(localPointToGlobal(area.getPosition()))));
                return;
            }
            if (column.piano() && popup && inHeader) {
                source.activate({column.track,*column.channel});
                source.selectHeader(column.track);
                showControllerMenu(column,event.getScreenPosition());
                return;
            }
            if (column.parameter) {
                pressParameter(*i,event);
                return;
            }
            if (column.trackClass == dm::segmentTriggerClass || column.trackClass == dm::scriptTrackClass) {
                pressReference(*i,event,column.trackClass == dm::segmentTriggerClass ? Selection::segmentRef : Selection::scriptCall);
                return;
            }
            if (const auto area = instrumentArea(*i); !popup && event.mods.isLeftButtonDown() &&
                area.contains(event.getPosition())) {
                const Canvas::PartKey part{column.track,*column.channel};
                const auto anchor = localPointToGlobal(area.getBottomLeft());
                if (event.x >= area.getRight() - 19) source.showPartInstruments(part,anchor);
                else source.showPartPatchMenu(part,anchor);
                return;
            }
            if (column.trackClass == dm::muteTrackClass && column.channel) {
                const auto cell = muteCellAt(event.getPosition());
                const auto at = std::clamp<Tick>(inGrid ? tickAt(event.y) : editor.cursor,
                    0,editor.document->segment().length);
                const auto beat = cell ? cell->begin : at;
                const auto* track = cell ? source.muteTrackData(column.track) : nullptr;
                const auto selected = track ? muteEventAt(*track,*column.channel,at) : SIZE_MAX;
                const bool remap = selected != SIZE_MAX && isMuteRemap(track->events[selected]);
                const bool edit = cell && !popup && !event.mods.isAltDown() && event.getNumberOfClicks() == 1;
                editor.clearSelection(false);
                editor.selectMute(column.track,*column.channel,(edit || event.mods.isAltDown() || remap) ? at : beat);
                if (popup) source.muteMenu(cell.has_value(),event.getScreenPosition(),event.mods.isAltDown() ? at : beat,at);
                else if (edit) {
                    muteStroke = Canvas::MuteStroke{*cell,at,{},editor.document->revision()};
                    repaint();
                }
                return;
            }
            if (column.piano() && !inHeader && event.y < gridBottom() + keyboardHeight)
                selectPiano(*i, event.getPosition(), extend, event.mods.isLeftButtonDown() && !popup);
            else if (column.controller && inGrid)
                selectController(*i,event.getPosition(),extend,event.mods.isLeftButtonDown() && !popup);
            else if (column.wave)
                selectWave(*i,event.getPosition(),extend,event.mods.isLeftButtonDown() && !popup);
            else selectColumn(*i, event.getPosition(), popup);
            if (!popup && !extend && event.getNumberOfClicks() == 1 && event.mods.isLeftButtonDown() &&
                inGrid) armTimedDrag(column,event.y);
            if (event.mods.isPopupMenu()) {
                dragging.reset();
                draggingCurve.reset();
                draggingWave.reset();
                if (column.wave) {
                    if (const auto* lane = waveLane(column)) {
                        const auto item = editor.waves_.size() == 1
                            ? std::ranges::find(source.waveItems,editor.waves_.front(),&dm::WaveItem::address) : source.waveItems.end();
                        source.showWaveRowMenu(*lane,column.layer,item != source.waveItems.end() ? &*item : nullptr,
                            inGrid ? tickAt(event.y) : editor.cursor,event.getScreenPosition(),!inGrid);
                    }
                } else if (inGrid && column.trackClass == dm::bandTrackClass)
                    source.showBandCellMenu(column.track,event.getScreenPosition());
                else if (inGrid && column.controller && source.activePart())
                    source.ccMenu(*source.activePart(),true,event.getScreenPosition());
                else if (column.pattern) source.showPatternMenu(*column.pattern,event.getScreenPosition());
                else if (editor.kind_ == Selection::chordMapRef) {
                    const bool occupied = editor.selectedChordMapRef() != nullptr;
                    source.timedTrackCellMenu(event.getScreenPosition(),Selection::chordMapRef,
                        !occupied && editor.chordMapIssue_.empty() && column.meter.measureStart(editor.cursor) == 0 &&
                        editor.document->segment().length > 0,occupied);
                }
                else if (inGrid && (editor.kind_ == Selection::tempo ||
                    editor.kind_ == Selection::meter || editor.kind_ == Selection::lyric))
                    source.timingMenu(editor.kind_,event.getScreenPosition());
                else if (inGrid && editor.kind_ == Selection::marker)
                    source.markerMenu(event.getScreenPosition());
                else if (inGrid && editor.kind_ == Selection::chord)
                    editor.showChordMenu(event.getScreenPosition());
                else if (inGrid && editor.kind_ == Selection::command)
                    source.timedTrackCellMenu(event.getScreenPosition(),Selection::command,
                        editor.canCommand(editInsertCommand,{}),editor.selectedCommand()!=nullptr);
                else if (inGrid && editor.kind_ == Selection::signpost) {
                    const auto at = tickAt(event.y);
                    const bool occupied = editor.selectedSignpost() != nullptr;
                    source.timedTrackCellMenu(event.getScreenPosition(),Selection::signpost,
                        at >= 0 && at < editor.document->segment().length && !occupied,occupied);
                }
                else editor.contextMenu(event.getScreenPosition());
            }
        } else if (event.x < rulerWidth) {
            if (inHeader) {
                if (onSelector && event.mods.isLeftButtonDown() && !event.mods.isPopupMenu()) {
                    source.setRulerSelection(!source.entireRulerSelected(editor.document->segment().length));
                    return;
                }
                if (event.mods.isPopupMenu()) {
                    juce::PopupMenu options;
                    options.addItem(1, TRANS("Music Time"), true, showMusic);
                    options.addItem(2, TRANS("Clock Time"), true, showClock);
                    options.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(
                        {event.getScreenX(), event.getScreenY(), 1, 1}),
                        [safe = juce::Component::SafePointer<VerticalCanvas>(this)](int item) {
                            if (!safe) return;
                            if (item == 1) safe->showMusic = !safe->showMusic;
                            if (item == 2) safe->showClock = !safe->showClock;
                            if (!safe->showClock && !safe->showMusic) safe->showMusic = true;
                            safe->repaint();
                        });
                } else if (browse) {
                    updatePlayhead(true);
                } else if (!editor.followingPlayhead_) {
                    showMusic = !showMusic;
                    showClock = !showMusic;
                    repaint();
                }
                return;
            }
            if (!inGrid) return;
            if (event.mods.isPopupMenu()) {
                editor.contextMenu(event.getScreenPosition(), ContextMenuTarget::ruler);
                return;
            }
            const auto length = editor.document->segment().length;
            const auto position = std::clamp<Tick>(tickOnGrid(event.y,segmentMeter,false),0,length);
            const auto snap = [&](Tick tick) { return std::clamp<Tick>(editor.snapped(tick),0,length); };
            const auto snapped = snap(position);
            const auto anchor = event.mods.isShiftDown() ? rangeAnchor.value_or(snap(editor.cursor)) : snapped;
            editor.clearSelection(false);
            editor.cursor = anchor != snapped ? std::min(anchor,snapped) : position;
            editor.rulerActive_ = true;
            if (event.mods.isLeftButtonDown()) {
                rangeAnchor = anchor;
                editor.rulerSelected_ = true;
                if (anchor != snapped) editor.range_.emplace(std::minmax(anchor,snapped));
            }
            editor.notifySelection();
        }
    }

    void mouseDrag(const juce::MouseEvent& event) override {
        if (stripSelection) {
            if (isSelectorY(event.y))
                if (const auto i = columnAt(event.x)) setStripSelection(columns[*i].track,*stripSelection);
            return;
        }
        if (resizing) {
            columns[resizing->column].width = std::clamp(resizing->initialWidth + event.getDistanceFromDragStartX(),
                columns[resizing->column].piano() ? 100 : 46, 640);
            recalculateOffsets();
            syncScrollbars();
            repaint();
            return;
        }
        if (rangeAnchor) {
            const auto at = std::clamp<Tick>(editor.snapped(tickOnGrid(event.y,segmentMeter,true)),0,
                editor.document->segment().length);
            editor.range_ = std::pair(std::min(at, *rangeAnchor), std::max(at, *rangeAnchor));
            if (at == *rangeAnchor) editor.range_.reset();
            editor.cursor = std::min(at,*rangeAnchor);
            editor.notifySelection();
            return;
        }
        if (muteStroke) {
            muteStroke->last = muteStrokeEnd(event.getPosition());
            repaint();
            return;
        }
        if (timedDrag) {
            timedDrag->destination = timedDestination(event);
            repaint();
            return;
        }
        if (paramDrag) {
            previewParameter(event);
            repaint();
            return;
        }
        if (referenceDrag) {
            referenceDrag->destination = referenceDestination(event);
            repaint();
            return;
        }
        if (drawingCurve) {
            previewController(event);
            repaint();
            return;
        }
        if (draggingWave) {
            source.safely([&] { previewWave(event); });
            repaint();
            return;
        }
        if (draggingCurve && event.getDistanceFromDragStart() >= 3 &&
            draggingCurve->revision == editor.document->revision()) {
            auto& drag = *draggingCurve;
            const auto& column = columns[drag.column];
            const auto low = music::controllerMinimum(*column.controller);
            const auto high = music::controllerMaximum(*column.controller);
            const auto valueDelta = curveValueAt(drag.column, event.x) - drag.valueAtPress;
            const auto timeDelta = tickAt(event.y) - drag.tickAtPress;
            const auto time = [&](Tick tick) {
                if (timeDelta == 0) return tick;
                return event.mods.isAltDown() ? tick + timeDelta
                    : editor.snapped(tick + timeDelta, column.track);
            };
            auto curve = drag.initial;
            const auto end = curve.time + curve.duration;
            switch (drag.part) {
                case CurveDrag::Part::body: {
                    const auto lower = low - std::min(curve.start, curve.end);
                    const auto upper = high - std::max(curve.start, curve.end);
                    const auto shift = lower <= upper ? std::clamp(valueDelta, lower, upper) : 0;
                    curve.start = static_cast<std::int16_t>(curve.start + shift);
                    curve.end = static_cast<std::int16_t>(curve.end + shift);
                    curve.time = std::max<Tick>(0, time(curve.time));
                    break;
                }
                case CurveDrag::Part::start:
                    curve.time = std::clamp<Tick>(time(curve.time), 0, std::max<Tick>(0, end));
                    curve.duration = std::max<Tick>(0, end - curve.time);
                    curve.start = static_cast<std::int16_t>(std::clamp(curve.start + valueDelta, low, high));
                    break;
                case CurveDrag::Part::end:
                    curve.duration = std::max<Tick>(0, time(end) - curve.time);
                    curve.end = static_cast<std::int16_t>(std::clamp(curve.end + valueDelta, low, high));
                    break;
            }
            drag.preview = curve;
            repaint();
            return;
        }
        if (lasso && event.getDistanceFromDragStart() >= 3) {
            auto& selection = *lasso;
            const auto& column = columns[selection.column];
            const juce::Rectangle<int> roll{xFor(selection.column),gridTop(),column.width,gridHeight()};
            selection.bounds = juce::Rectangle<int>(selection.start,event.getPosition()).getIntersection(roll);
            selection.active = true;
            editor.selection_.notes = selection.initial;
            const auto endPitch = column.lowPitch + pitchCount(column);
            for (const auto& ref : editor.document->segment().notes) {
                if (ref.track == column.track && ref.note.channel == *column.channel &&
                    ref.note.pitch >= column.lowPitch && ref.note.pitch < endPitch &&
                    noteBounds(selection.column,ref.note).intersects(selection.bounds) &&
                    !selectedContains(editor.selection_.notes,ref.index))
                    editor.selection_.notes.push_back(ref.index);
            }
            editor.statusNoteIndex_ = editor.selection_.notes.empty()
                ? std::nullopt : std::optional(editor.selection_.notes.back());
            editor.notifySelection();
            return;
        }
        if (!dragging || event.getDistanceFromDragStart() < 3 ||
            dragging->revision != editor.document->revision()) return;
        auto& drag = *dragging;
        const auto& column = columns[drag.column];
        const auto* part = source.activePart();
        if (!part || part->info.track != column.track || part->info.channel != column.channel) return;
        const auto position = tickOnGrid(event.y,column.meter,true);
        const auto pitchDelta = pitchAt(drag.column,event.x) - drag.pitchAtPress;
        const auto velocityDelta = Tick{event.getDistanceFromDragStartX()} * 128 /
            (column.width / pitchCount(column) + 16);
        drag.preview = source.sequenceDragChanges(drag.originals,drag.handle,drag.anchor,column.track,
            drag.tickAtPress,position,pitchDelta,velocityDelta,event.mods.isAltDown());
        if (noteAudition && editor.auditionEditedNote) {
            const auto original = std::ranges::find(drag.originals,noteAudition->index,&dm::NoteChange::index);
            if (original != drag.originals.end()) {
                const auto found = drag.preview.find(noteAudition->index);
                const auto& note = found == drag.preview.end() ? original->note : found->second;
                if (noteAudition->pitch != note.pitch || noteAudition->velocity != note.velocity) {
                    noteAudition->pitch = note.pitch;
                    noteAudition->velocity = note.velocity;
                    editor.auditionEditedNote(note,part->info.groups);
                }
            }
        }
        repaint();
    }

    void mouseUp(const juce::MouseEvent& event) override {
        stripSelection.reset();
        resizing.reset();
        rangeAnchor.reset();
        lasso.reset();
        finishNoteAudition();
        if (muteStroke) {
            const auto last = muteStrokeEnd(event.getPosition());
            const auto stroke = std::exchange(muteStroke,{});
            if (last && stroke->revision == editor.document->revision()) {
                const auto& begin = stroke->first;
                const std::array beats{std::pair(begin.begin,begin.end),std::pair(last->begin,last->end)};
                const bool same = begin.begin == last->begin;
                source.safely([&] { editor.toggleMuteBeats(begin.track,begin.channel,std::span(beats).first(same ? 1 : 2),
                    same ? tickAt(event.y) : stroke->startCursor); });
            }
            repaint();
            return;
        }
        if (timedDrag) {
            const auto destination = timedDestination(event);
            const auto drag = std::exchange(timedDrag,{});
            if (destination) source.safely([&] { source.commitStripDrag(*drag,*destination,event.mods.isAltDown()); });
            repaint();
            return;
        }
        if (paramDrag) {
            previewParameter(event);
            const auto drag = std::exchange(paramDrag,{});
            if (drag->preview && drag->revision == editor.document->revision()) source.safely([&] {
                const auto& column = columns[drag->column];
                const auto cursor = parameterTick(drag->preview->start, parameterUsesMilliseconds(parameterRow(*column.parameter)));
                if (!drag->index) editor.insertParamCurve(*drag->preview, cursor);
                else if (editor.event_ == std::pair(columns[drag->column].track,*drag->index))
                    editor.editParamCurve(*drag->preview, cursor);
            });
            repaint();
            return;
        }
        if (referenceDrag) {
            source.safely([&] { commitReference(event); });
            repaint();
            return;
        }
        if (drawingCurve) {
            previewController(event);
            const auto draw = std::exchange(drawingCurve,{});
            if (draw->preview && draw->revision == editor.document->revision())
                source.safely([&] { editor.insertCurve(draw->curve,false); });
            repaint();
            return;
        }
        if (const auto drag = std::exchange(dragging, {}); drag &&
            drag->revision == editor.document->revision() && !drag->preview.empty()) {
            std::vector<dm::NoteChange> changes;
            for (const auto& [index,note] : drag->preview) changes.push_back({index,note,{}});
            const auto* label = drag->handle == Canvas::NoteHandle::move ? "Move Notes" :
                drag->handle == Canvas::NoteHandle::velocity ? "Change Note Velocity" : "Resize Notes";
            source.safely([&] { editor.changedNotes(label,changes); });
        }
        if (const auto drag = std::exchange(draggingCurve, {}); drag &&
            drag->revision == editor.document->revision()) {
            const auto& curve = drag->preview;
            if (curve.time != drag->initial.time || curve.duration != drag->initial.duration ||
                curve.start != drag->initial.start || curve.end != drag->initial.end)
                source.safely([&] { editor.editSequenceCurves({{drag->index, curve}}, "Edit Controller Curve"); });
        }
        if (draggingWave) source.safely([&] { previewWave(event); });
        if (const auto drag = std::exchange(draggingWave, {}); drag &&
            drag->revision == editor.document->revision()) {
            const auto& wave = drag->preview;
            const auto& initial = drag->initial;
            const dm::WavePartAddress destination{wave.address.track, wave.address.part};
            const bool partChanged = destination != dm::WavePartAddress{initial.address.track, initial.address.part};
            const bool timeChanged = wave.placement.time != initial.placement.time ||
                wave.placement.duration != initial.placement.duration;
            const bool layerChanged = wave.layer != initial.layer;
            if (partChanged || timeChanged || layerChanged) source.safely([&] {
                std::optional<dm::WaveAddress> moved;
                editor.commit(drag->resizeEnd ? "Resize Wave" : "Move Wave Events", [&](auto& root) {
                    if (partChanged) {
                        std::optional<std::int32_t> logical;
                        if (!wave.clockTime) {
                            const auto& segment = editor.document->segment();
                            const auto to = dm::trackMeter(segment, wave.address.track)
                                .boundaryAtOrBefore(wave.placement.time, music::Pulse::beat);
                            Tick offset = 0;
                            if (!initial.clockTime) {
                                const auto from = dm::trackMeter(segment, initial.address.track)
                                    .boundaryAtOrBefore(initial.placement.time, music::Pulse::beat);
                                offset = initial.logicalTime - from;
                            }
                            logical = static_cast<std::int32_t>(std::clamp<Tick>(to + offset, INT32_MIN, INT32_MAX));
                        }
                        moved = dm::moveWaveToPart(root, initial.address, destination, wave.layer, wave.placement, logical);
                        return;
                    }
                    if (timeChanged) {
                        std::optional<std::int32_t> logical;
                        if (!wave.clockTime && wave.placement.time != initial.placement.time)
                            logical = dm::waveLogicalTimeAfterMove(initial,
                                dm::trackMeter(editor.document->segment(), wave.address.track), wave.placement.time);
                        const std::array positions{dm::WavePosition{wave.address, wave.placement.time,
                            wave.placement.duration, logical}};
                        dm::placeWavesOnTimeline(root, positions);
                    }
                    if (layerChanged) dm::setWaveItemLayer(root, wave.address, wave.layer);
                });
                if (moved) editor.selectWave(*moved);
            });
        }
        repaint();
    }

    void mouseDoubleClick(const juce::MouseEvent& event) override {
        if (!event.mods.isLeftButtonDown() || event.mods.isPopupMenu()) return;
        const auto i = columnAt(event.x);
        if (!i) return;
        const auto& column = columns[*i];
        if (column.wave) {
            if (editor.openWaveTrack) editor.openWaveTrack(column.track,
                editor.waves_.size() == 1 ? std::optional(editor.waves_.front()) : std::nullopt);
            return;
        }
        if (column.pattern) {
            if (editor.openPatternTrack)
                editor.openPatternTrack(column.pattern->track,column.pattern->reference,PatternEditorPage::roll);
            return;
        }
        if (!isGridY(event.y)) return;
        if (column.piano() && !hitNote(*i, event.getPosition())) {
            selectPiano(*i, event.getPosition(), false, false);
            source.safely([&] { source.insertNote(Canvas::NoteInsert::keepPosition); });
        } else if (column.controller) {
            selectController(*i, event.getPosition(), false);
            if (editor.selection_.curves.empty())
                source.safely([&] { editor.insertCurve(editor.snapped(editor.cursor, column.track),
                    curveValueAt(*i, event.x)); });
            else if (editor.requestProperties) editor.requestProperties();
        } else if (column.trackClass == tempoTrackClass || column.trackClass == dm::meterTrackClass) {
            const auto track = column.track;
            source.safely([&] {
                if (column.trackClass == tempoTrackClass) editor.insertTempo(track);
                else editor.insertMeter(track);
            });
        } else if (column.trackClass == dm::bandTrackClass) {
            if (const auto band = editor.selectedBand(); band && editor.openBand)
                editor.openBand(*band,{});
        } else source.safely([&] {
            if (editor.kind_ == Selection::chordMapRef && !editor.selectedChordMapRef()) editor.insertChordMapReference();
            else if (editor.kind_ == Selection::chord && !editor.selectedChord()) editor.insertChord();
            else if (editor.kind_ == Selection::signpost && !editor.selectedSignpost()) editor.insertSignpost();
            else if (editor.kind_ == Selection::command && editor.canCommand(editInsertCommand,{})) editor.insertCommand();
            else if (editor.kind_ == Selection::marker && !editor.selectedMarker()) editor.insertMarker();
            else if (editor.kind_ == Selection::lyric && editor.canCommand(editInsertLyric,{})) editor.insertLyric();
            else if (editor.kind_ == Selection::segmentRef) editor.insertSegmentRef();
            else if (editor.kind_ == Selection::scriptCall && !editor.selectedScriptCall()) editor.insertScriptCall();
            else if (editor.requestProperties) editor.requestProperties();
        });
    }

    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override {
        if (const auto i = columnAt(event.x); i && columns[*i].piano() &&
            event.y >= gridBottom() && event.y < gridBottom() + keyboardHeight &&
            std::abs(wheel.deltaY) > std::abs(wheel.deltaX)) {
            auto& column = columns[*i];
            column.lowPitch = std::clamp(column.lowPitch + (wheel.deltaY > 0 ? 3 : -3),
                0, std::max(0, 128 - column.width / 10));
        } else if (event.mods.isShiftDown() || std::abs(wheel.deltaX) > std::abs(wheel.deltaY)) {
            left -= static_cast<int>(std::lround((event.mods.isShiftDown() ? wheel.deltaY : wheel.deltaX) * 160));
        } else {
            browse = editor.playhead_.has_value();
            first = manualStart(first + static_cast<Tick>(std::llround(wheel.deltaY * visibleDuration())));
        }
        syncScrollbars();
        repaint();
    }

    bool keyPressed(const juce::KeyPress& key) override {
        auto* part = source.activePart();
        if (key == juce::KeyPress::escapeKey &&
            (dragging || lasso || draggingCurve || draggingWave || resizing || rangeAnchor || muteStroke || timedDrag ||
                paramDrag || source.armedParam || referenceDrag || drawingCurve || (part && part->armedController))) {
            if (resizing) {
                columns[resizing->column].width = resizing->initialWidth;
                recalculateOffsets();
                syncScrollbars();
            }
            finishNoteAudition();
            dragging.reset();
            draggingCurve.reset();
            drawingCurve.reset();
            if (part) part->armedController.reset();
            draggingWave.reset();
            muteStroke.reset();
            timedDrag.reset();
            paramDrag.reset();
            referenceDrag.reset();
            if (source.armedParam) source.cancelParameterDraw();
            if (const auto selection = std::exchange(lasso,{}); selection && selection->active) {
                editor.selection_.notes = selection->previous;
                editor.statusNoteIndex_ = selection->previousStatus;
                editor.notifySelection();
            }
            resizing.reset();
            rangeAnchor.reset();
            repaint();
            return true;
        }
        if (part && source.ccFocus && editor.kind_ == Selection::curve &&
            (key.isKeyCode(juce::KeyPress::insertKey) ||
             key == juce::KeyPress(juce::KeyPress::returnKey,juce::ModifierKeys::altModifier,0))) {
            source.armCurve(*part);
            return true;
        }
        if (!key.getModifiers().isAnyModifierKeyDown() && (key.isKeyCode('I') || key.isKeyCode('O'))) {
            zoomTime(key.isKeyCode('I'));
            return true;
        }
        if (key.getKeyCode() == juce::KeyPress::upKey || key.getKeyCode() == juce::KeyPress::downKey) {
            const auto direction = key.getKeyCode() == juce::KeyPress::upKey ? 1 : -1;
            const auto at = editor.cursor;
            const auto& view = editor.document->segment();
            const auto track = editor.rulerActive_ ? SIZE_MAX : editor.event_
                ? editor.event_->first : editor.header_.value_or(editor.track_);
            auto target = at + direction * (key.getModifiers().isAltDown() ? 1 : std::max<Tick>(1,editor.snap_));
            if (!key.getModifiers().isAltDown()) {
                if (const auto pulse = snapPulse(editor.snap_)) {
                    const auto meter = track == SIZE_MAX ? segmentMeter : dm::trackMeter(view,track);
                    const auto [begin,end] = source.timingCell(meter,at,*pulse);
                    const auto [nextBegin,nextEnd] = source.timingCell(meter,direction < 0 ? begin - 1 : end,*pulse);
                    target = nextBegin + (at - begin) * (nextEnd - nextBegin) / (end - begin);
                }
            }
            editor.cursor = std::clamp<Tick>(target,0,view.length);
            if (editor.emptyScriptCell_) editor.emptyScriptCell_ = editor.cursor;
            if (editor.cursor < first || editor.cursor > lastTick()) reveal(editor.cursor);
            editor.notifySelection();
            return true;
        }
        return source.keyPressed(key);
    }

    bool isInterestedInDragSource(const SourceDetails& details) override {
        const auto* drag = dynamic_cast<ProjectTreeDrag*>(details.description.getObject());
        const auto document = drag ? drag->document.lock() : nullptr;
        return document && ((editor.dropWaveSource && document->kind() == dm::Kind::wave) ||
            (drag->fileRow && document->kind() == dm::Kind::script));
    }

    void itemDragMove(const SourceDetails& details) override {
        const auto* drag = dynamic_cast<ProjectTreeDrag*>(details.description.getObject());
        const auto document = drag ? drag->document.lock() : nullptr;
        if (!document || document->kind() != dm::Kind::wave) return;
        const auto point = details.localPosition;
        const auto i = columnAt(point.x);
        const auto raw = tickAt(point.y);
        const auto length = editor.document->segment().length;
        waveDrop.reset();
        if (i && columns[*i].wave && isGridY(point.y) && raw >= 0 && raw <= length) {
            const auto* lane = waveLane(columns[*i]);
            if (lane && lane->info.address.part != SIZE_MAX && (lane->visible() & lane->info.settings.variations))
                waveDrop = std::pair(*i, std::clamp<Tick>(editor.snapped(raw, columns[*i].track), 0, length));
        }
        repaint();
    }

    void itemDragExit(const SourceDetails&) override {
        waveDrop.reset();
        repaint();
    }

    void itemDropped(const SourceDetails& details) override {
        const auto* drag = dynamic_cast<ProjectTreeDrag*>(details.description.getObject());
        const auto document = drag ? drag->document.lock() : nullptr;
        if (!document) return;
        if (document->kind() == dm::Kind::script) {
            const auto point = details.localPosition;
            const auto column = columnAt(point.x);
            if (drag->fileRow && column && columns[*column].trackClass == dm::scriptTrackClass &&
                isGridY(point.y) && tickAt(point.y) < editor.document->segment().length)
                if (auto* tree = dynamic_cast<juce::TreeView*>(details.sourceComponent.get()))
                    tree->clearSelectedItems();
            return;
        }
        itemDragMove(details);
        const auto target = std::exchange(waveDrop, {});
        repaint();
        if (!target) return;
        const auto& column = columns[target->first];
        const auto* lane = waveLane(column);
        if (!lane) return;
        juce::MessageManager::callAsync([safe = juce::Component::SafePointer<VerticalCanvas>(this),
            sourceDocument = drag->document, part = *column.wave, layer = column.layer,
            mask = lane->visible() & lane->info.settings.variations, tick = target->second,
            revision = editor.document->revision()] {
            if (auto document = sourceDocument.lock(); safe && document && document->kind() == dm::Kind::wave &&
                safe->editor.dropWaveSource && safe->editor.document->revision() == revision)
                safe->editor.dropWaveSource(document, part, layer, mask, tick);
        });
    }
};
