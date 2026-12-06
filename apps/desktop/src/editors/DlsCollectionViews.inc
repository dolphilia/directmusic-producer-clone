class DlsEditor::PoolFace final {
    using Scrollbar = desktop::AppKitHorizontalScrollbar;
public:
    explicit PoolFace(DlsEditor& owner) : owner_(owner) {}

    void layout(Rect bounds, Rect bar, Rect zoomIn, Rect zoomOut) {
        bounds_ = bounds;
        barBounds_ = bar;
        zoomBounds_ = {zoomIn, zoomOut};
    }

    void setRange(double length, double extent, double offset, double step) {
        range_ = {length, extent, offset, step};
    }
    void setOffset(double offset) { range_.offset = offset; }

    void present(void* host) {
        if (!host || bounds_.empty()) {
            surface_.detach();
            zoom_.detach();
            scroll_.detach();
            return;
        }
        surface_.attach(host, bounds_);
        owner_.canvas_->present(host, bounds_);
        scroll_.attachRange(host, barBounds_, range_, barBounds_.intersect(bounds_));
        std::array<desktop::AppKitControlButtons::Placement, 2> buttons{};
        std::vector<void*> order;
        if (scroll_.attached() && range_.length > range_.extent) order.push_back(scroll_.nativeView());
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            const auto box = zoomBounds_[index];
            buttons[index] = {box, box.intersect(bounds_), owner_.canZoomWave(index == 0)};
            if (buttons[index].enabled && !buttons[index].clip.empty()) order.push_back(zoom_.nativeButton(index));
        }
        zoom_.attachInView(host, buttons);
        desktop::NativeAppKitWindow::connectKeyViews(order);
        repaintWaveform();
    }

    bool attached() const { return surface_.attached(); }
    void repaintWaveform() { surface_.invalidate(bounds_); }

private:
    DlsEditor& owner_;
    Rect bounds_, barBounds_;
    std::array<Rect, 2> zoomBounds_{};
    Scrollbar::Range range_{1, 1, 0, 1};
    desktop::sequence::View surface_{[this](auto& painter) { paint(painter); },
        {"DLS Wave Pool unavailable", {}, false, "PRODUCER_DLS_WAVE_POOL_SURFACE_FAILURE", "DLS Wave Pool", {}, true}};
    Scrollbar scroll_{"Wave horizontal scroll", [this](double frame) { owner_.scrollWaveTo(frame); },
        Scrollbar::WheelAxis::horizontal, "DLS Wave Pool horizontal scrollbar", Scrollbar::ArrowExtent::thickness};
    desktop::AppKitControlButtons zoom_{std::array<std::string, 2>{"Zoom waveform in", "Zoom waveform out"},
        [this](std::size_t index) { owner_.zoomWave(index == 0); },
        [this](std::size_t index) { surface_.invalidate(zoomBounds_[index]); }, true, {}, true};

    void paint(desktop::sequence::Painter& painter) const {
        const auto canvas = owner_.canvas_->bounds();
        painter.fill(bounds_, 0xffc0c0c0);
        if (!canvas.intersect(painter.dirty()).empty()) {
            const auto plot = owner_.canvas_->waveArea().translated({canvas.x, canvas.y});
            const auto index = owner_.openedPoolWave();
            const auto pcm = index ? std::span<const float>(owner_.view_.waves[*index].mono) : std::span<const float>{};
            const auto frame = [&](std::size_t field) {
                return static_cast<std::size_t>(std::clamp<juce::int64>(owner_.fields_[field]->text().getLargeIntValue(),
                    0, static_cast<juce::int64>(pcm.size())));
            };
            painter.clip(canvas, [&] {
                desktop::sequence::paintPoolWaveform(painter, {canvas, plot, owner_.waveFramesPerPoint_,
                    owner_.waveFirst_, pcm, {frame(0), frame(1)}, owner_.waveformLoop_});
            });
        }
        for (std::size_t index = 0; index < zoomBounds_.size(); ++index)
            desktop::paintWaveZoom(painter, zoomBounds_[index], index == 0, owner_.canZoomWave(index == 0),
                zoom_.hovered(index), zoom_.pressed(index), zoom_.focused(index));
    }
};

class DlsEditor::CollectionFace final {
    using Painter = desktop::sequence::Painter;
    using Point = desktop::sequence::Point;
    using Buttons = desktop::AppKitControlButtons;
public:
    explicit CollectionFace(DlsEditor& owner)
        : owner_(owner), models_{&owner_.tone_, &owner_.import_, &owner_.add_, &owner_.preview_, &owner_.stop_,
              &owner_.inherit_, &owner_.addProjectWave_, &owner_.extractWave_, &owner_.addRegion_, &owner_.duplicateRegion_,
              &owner_.deleteRegion_, &owner_.trim_, &owner_.scale_},
          buttons_(captions(), [this](std::size_t index) {
              const auto& item = *models_[index];
              if (item.isVisible() && item.isEnabled()) if (const auto action = item.onClick) action();
          }, [this](std::size_t index) { surface_.invalidate(models_[index]->bounds()); }, true, {}, true),
          pcm_([this](auto area) { surface_.invalidate(area); }, [this] {
              if (attached()) present(owner_.directView_);
          }) {}

    void layout(Rect bounds, Point pcmOrigin, bool editPcm) {
        bounds_ = bounds;
        pcm_.layout(pcmOrigin, editPcm);
    }

    void present(void* host) {
        const std::array choices{&owner_.instruments_, &owner_.regions_, &owner_.waves_, &owner_.page_};
        if (!host || bounds_.empty()) {
            for (auto* choice : choices) choice->present(nullptr, {});
            for (const auto& field : owner_.fields_) field->present(nullptr, {});
            pcm_.place(nullptr, {}, {});
            buttons_.detach();
            surface_.detach();
            return;
        }
        surface_.attach(host, bounds_);
        owner_.canvas_->present(host, bounds_);
        std::vector<void*> keyViews;
        for (auto* choice : choices) {
            choice->present(host, bounds_);
            if (auto* view = choice->inputView()) keyViews.push_back(view);
        }
        std::array<Buttons::Placement, 13> placements{};
        for (std::size_t index = 0; index < placements.size(); ++index) {
            const auto& item = *models_[index];
            if (!item.isVisible()) continue;
            const auto frame = item.bounds();
            placements[index] = {frame, frame.intersect(bounds_), item.isEnabled()};
            if (item.tooltip.isNotEmpty()) buttons_.setTooltip(index, item.tooltip.toStdString());
            if (item.isEnabled() && !placements[index].clip.empty()) keyViews.push_back(buttons_.nativeButton(index));
        }
        buttons_.attachInView(host, placements);
        pcm_.place(host, bounds_, bounds_);
        for (auto* view : pcm_.keyViews()) if (view) keyViews.push_back(view);
        std::array<std::string, 7> captions;
        std::array<Buttons::Label, 7> labels{};
        const auto& notice = owner_.notice_;
        captions[0] = notice.text.toStdString();
        labels[0] = {notice.bounds.intersect(bounds_), captions[0]};
        for (std::size_t index = 0; index < owner_.fields_.size(); ++index) {
            auto& field = *owner_.fields_[index];
            field.present(host, bounds_);
            if (auto* view = field.nativeKeyView()) keyViews.push_back(view);
            if (field.isVisible()) {
                captions[index + 1] = field.caption().toStdString();
                labels[index + 1] = {field.labelBounds().intersect(bounds_), captions[index + 1]};
            }
        }
        buttons_.setLabels(host, labels);
        if (auto* view = owner_.canvas_->nativeKeyView()) keyViews.push_back(view);
        desktop::NativeAppKitWindow::connectKeyViews(keyViews);
        surface_.invalidate(bounds_);
    }

    bool attached() const { return surface_.attached(); }
    void repaintWaveform() { surface_.invalidate(owner_.canvas_->bounds()); }
    void repaintNotice() { surface_.invalidate(owner_.notice_.bounds); }
    void bindPcmCommands(desktop::NativeApplicationCommands& commands) { pcm_.bind(commands); }

private:
    DlsEditor& owner_;
    const std::array<CollectionButton*, 13> models_;
    Rect bounds_;
    desktop::sequence::View surface_{[this](auto& painter) { paint(painter); },
        {"DLS Collection unavailable", {}, false, "PRODUCER_DLS_COLLECTION_SURFACE_FAILURE", "DLS Collection", {}, true}};
    Buttons buttons_;
    desktop::NativePcmButtons pcm_;

    std::array<std::string, 13> captions() const {
        std::array<std::string, 13> titles;
        std::ranges::transform(models_, titles.begin(), [](const auto* item) { return item->caption.toStdString(); });
        return titles;
    }

    void paint(Painter& painter) const {
        painter.fill(bounds_, 0xffc0c0c0);
        for (std::size_t index = 0; index < models_.size(); ++index) {
            const auto& item = *models_[index];
            const auto bounds = item.bounds();
            if (!item.isVisible() || bounds.intersect(painter.dirty()).empty()) continue;
            desktop::paintClassicButton(painter, bounds, {item.caption.toStdString(), producerActionTextHeight(item.caption),
                item.isEnabled(), buttons_.hovered(index), buttons_.pressed(index), false, false, 4, 0.7f});
        }
        pcm_.paint(painter);
        for (const auto& field : owner_.fields_) if (field->isVisible()) field->paintLabel(painter);
        const auto waveform = owner_.canvas_->bounds();
        if (!waveform.intersect(painter.dirty()).empty()) painter.clip(waveform, [&] { paintWaveform(painter); });
        owner_.notice_.paint(painter);
    }

    void paintWaveform(Painter&) const;
    void paintSamples(Painter&, Rect wave) const;
};

void DlsEditor::CollectionFace::paintWaveform(Painter& painter) const {
    const auto canvas = owner_.canvas_->bounds();
    const auto area = canvas.reduced(8);
    auto bounds = area;
    bounds.removeFromBottom(64);
    painter.fill(canvas, 0xffd4d0c8);
    painter.fill(bounds, 0xfff7f7f7);
    painter.outline(bounds, 0xff808080);
    painter.fill({bounds.x, bounds.y + std::floor(bounds.height / 2), bounds.width, 1}, 0xff808080);
    if (!bounds.empty() && owner_.wave_ < owner_.view_.waves.size()) paintSamples(painter, bounds);

    const Rect keys{area.x, area.bottom() - 52, area.width, 52};
    const auto width = keys.width / 128;
    for (int key = 0; key < 128; ++key) {
        const auto pitch = key % 12;
        const bool black = pitch == 1 || pitch == 3 || pitch == 6 || pitch == 8 || pitch == 10;
        const auto& regions = owner_.view_.regions;
        const bool inRange = std::ranges::any_of(regions, [&](const auto& region) {
            return region.instrument == owner_.instrument_ && (!owner_.region_ || region.index == *owner_.region_) &&
                key >= region.keyLow && key <= region.keyHigh;
        });
        const auto colour = inRange ? (black ? 0xff607ca4 : 0xffa8c2e8) : (black ? 0xff000000 : 0xffffffff);
        painter.fill({keys.x + key * width, keys.y, std::max(1.0f, width - 1), keys.height}, colour, true);
    }
}

void DlsEditor::CollectionFace::paintSamples(Painter& painter, Rect wave) const {
    const auto& pcm = owner_.view_.waves[owner_.wave_].mono;
    if (pcm.empty()) return;
    const auto bounds = wave;
    const bool editing = owner_.page_.getSelectedId() == 5;
    const auto selectedFrame = [&](std::size_t index) {
        return static_cast<std::size_t>(std::clamp<juce::int64>(owner_.fields_[index]->text().getLargeIntValue(), 0, pcm.size()));
    };
    if (editing) {
        const auto begin = selectedFrame(0), end = selectedFrame(1);
        if (end > begin && (begin != 0 || end != pcm.size()))
            painter.fill({bounds.x + begin * bounds.width / pcm.size(), bounds.y,
                (end - begin) * bounds.width / pcm.size(), bounds.height}, 0xffc4d7ef, true);
    }
    const auto ink = editing ? 0xff000000 : 0xff000080;
    const auto level = [&](float value) { return bounds.y + std::floor(bounds.height / 2) - value * std::max(0.0f, std::floor(bounds.height / 2) - 3); };
    const auto width = static_cast<std::size_t>(bounds.width);
    if (pcm.size() <= width * 2) {
        std::vector<Point> trace;
        trace.reserve(pcm.size());
        const auto step = static_cast<float>(width - 1) / std::max<std::size_t>(1, pcm.size() - 1);
        for (std::size_t i = 0; i < pcm.size(); ++i) trace.push_back({bounds.x + i * step, level(pcm[i])});
        painter.stroke(trace, 1, ink);
    } else {
        for (std::size_t x = 0; x < width; ++x) {
            const auto start = x * pcm.size() / width, end = (x + 1) * pcm.size() / width;
            const auto [low, high] = std::minmax_element(pcm.begin() + start, pcm.begin() + end);
            const auto top = level(*high);
            painter.fill({bounds.x + x, top, 1, level(*low) + 1 - top}, ink, true);
        }
    }
    if (editing) {
        const auto marker = [&](std::size_t frame, std::uint32_t colour) {
            const auto x = std::min(bounds.right() - 1, bounds.x + static_cast<float>(frame * width / pcm.size()));
            painter.fill({x, bounds.y, 1, bounds.height}, colour);
        };
        if (const auto at = selectedFrame(3); at > 0) marker(at, 0xff666666);
        const auto [begin, end] = owner_.waveformLoop_.value_or(std::pair{std::size_t{0}, pcm.size()});
        marker(begin, 0xff00853f);
        marker(end, 0xff164680);
    }
}
