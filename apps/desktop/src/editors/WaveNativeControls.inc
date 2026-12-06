class WaveEditor::Field final {
public:
    Field(std::function<void()> submit, std::function<void()> cancel, std::function<void()> change,
          std::function<void()> focusChanged)
        : input_("", "", desktop::ClassicTextInput::Actions{
              .submit = [submit = std::move(submit)](std::string) { submit(); },
              .cancel = [cancel = std::move(cancel)](bool restore) { if (restore) cancel(); },
              .change = [change = std::move(change)](std::string) { change(); },
              .tab = [this](bool backwards) {
                  desktop::NativeAppKitWindow::focusSiblingView(input_.accessibilityHandle(), backwards);
              },
              .focusChanged = std::move(focusChanged)}, style()) {}

    juce::String text() const { return juce::String(input_.text()); }
    bool focused() const { return input_.focused(); }
    void resignFocus() { input_.resignFocus(); }
    void setText(const juce::String& text) { input_.setText(text.toStdString()); }
    void setFieldTitle(const juce::String& title) { input_.setTitle(title.toStdString()); }
    void* inputView() const { return input_.attached() ? input_.accessibilityHandle() : nullptr; }

    void present(void* host, Rect clip) {
        const auto visible = bounds.intersect(clip);
        if (!host || visible.empty() || !input_.attach(host, bounds, visible, desktop::ClassicTextInput::Host::peer))
            input_.detach(false);
    }

    Rect bounds;

private:
    static desktop::ClassicTextInput::Style style() {
        desktop::ClassicTextInput::Style result;
        result.size = 10.5f;
        result.textInset = {2, 0};
        result.editingInset = {2, 0};
        result.border = desktop::ClassicTextInput::Border::simpleInset;
        return result;
    }

    desktop::ClassicTextInput input_;
};

class WaveEditor::Controls final {
    using Buttons = desktop::AppKitControlButtons;
    using Scrollbar = desktop::AppKitHorizontalScrollbar;
    using View = desktop::sequence::View;
    static constexpr std::array pageCaptions{"Sample / Loop", "PCM Edit"};
    static constexpr std::size_t streaming = 11, zoomIn = 12, zoomOut = 13, hide = 14;

public:
    explicit Controls(WaveEditor& owner)
        : owner_(owner),
          models_{&owner.tone_, &owner.apply_, &owner.trim_, &owner.scale_, &owner.play_, &owner.stop_,
              &owner.insert_, &owner.export_, &owner.fit_, &owner.setLoop_, &owner.loopTools_,
              &owner.streaming_, &owner.zoomIn_, &owner.zoomOut_, &owner.tools_},
          buttons_(titles(), [this](std::size_t index) {
              const auto& model = *models_[index];
              if (model.visible && model.enabled)
                  if (const auto action = model.onClick) action();
          }, [this](std::size_t index) { surface_.invalidate(models_[index]->bounds); }, true, {}, true),
          pageButton_(std::array<std::string, 1>{"Wave property page"},
              [this](std::size_t) { openPage(false); }, [this](std::size_t) { repaintPage(); }, false, {}, true,
              std::array{Buttons::Role::choice}, [this](std::size_t) { openPage(true); }),
          pcm_([this](auto area) { surface_.invalidate(area); }, [this] { present(); }) {
        pageButton_.setChoiceKeyAction(0, [this](unsigned key, bool option) {
            if (key == 118 || (option && key == 125)) {
                openPage(false);
                return true;
            }
            if (option || key < 123 || key > 126) return false;
            owner_.selectPage(key == 123 || key == 126 ? 1 : 2);
            return true;
        });
    }

    void bindPcmCommands(desktop::NativeApplicationCommands& commands) { pcm_.bind(commands); }
    void layoutPcmButtons(desktop::sequence::Point origin, bool visible) { pcm_.layout(origin, visible); }
    void setRange(Scrollbar::Range range) { scrollRange_ = range; }
    bool focusStreamingButton() { return buttons_.focus(streaming); }
    bool focusPage() { return owner_.toolsVisible_ && pageButton_.focus(0); }
    bool snapshotPage(const juce::File& path) const {
        return path.getParentDirectory().createDirectory() && pagePopup_.writePNG(path.getFullPathName().toRawUTF8());
    }

    void present() {
        const auto bounds = owner_.bounds_;
        auto* host = owner_.directView_;
        if (bounds.empty() || !desktop::NativeAppKitWindow::viewIsShowing(host)) {
            pagePopup_.close();
            pageButton_.detach();
            pageFace_.detach();
            buttons_.detach();
            scroll_.detach();
            pcm_.place(nullptr, {}, {});
            for (const auto& field : owner_.fields_) field->present(nullptr, {});
            owner_.canvas_->present(nullptr, {});
            surface_.detach();
            return;
        }

        surface_.attach(host, bounds);
        owner_.canvas_->present(host, bounds);
        const auto bar = owner_.scrollBounds_;
        scroll_.attachRange(host, bar, scrollRange_, bar.intersect(bounds));
        if (owner_.toolsVisible_) {
            const auto page = owner_.pageBounds_;
            pageFace_.attach(host, page);
            pageButton_.attachInView(host, std::array{Buttons::Placement{page, page.intersect(bounds), true}});
            updatePageButton();
        } else {
            pagePopup_.close();
            pageFace_.detach();
            pageButton_.detach();
        }

        const auto buttonLayout = [bounds](const TextButton* model) -> Buttons::Placement {
            if (!model->visible) return {};
            return {model->bounds, model->bounds.intersect(bounds), model->enabled};
        };
        std::array<Buttons::Placement, hide + 1> placements;
        std::ranges::transform(models_, placements.begin(), buttonLayout);
        buttons_.attachInView(host, placements);
        pcm_.place(host, bounds, bounds);
        for (const auto& field : owner_.fields_) field->present(host, bounds);
        std::array<Buttons::Label, 7> captions{};
        std::array<std::string, 7> text;
        const auto placeLabel = [&](const Label& label, std::size_t index) {
            if (!label.visible) return;
            text[index] = label.text.toStdString();
            captions[index] = {label.bounds.intersect(bounds), text[index]};
        };
        for (std::size_t index = 0; index < owner_.labels_.size(); ++index) placeLabel(owner_.labels_[index], index);
        placeLabel(owner_.visibleRange_, 5);
        placeLabel(owner_.notice_, 6);
        buttons_.setLabels(host, captions);

        std::vector<void*> keyViews;
        if (owner_.toolsVisible_) keyViews.push_back(pageButton_.nativeButton(0));
        for (const auto& field : owner_.fields_) if (auto* view = field->inputView()) keyViews.push_back(view);
        for (std::size_t index = 0; index < placements.size(); ++index) {
            if (index == zoomIn) for (auto* view : pcm_.keyViews()) if (view) keyViews.push_back(view);
            if (placements[index].enabled && !placements[index].clip.empty()) keyViews.push_back(buttons_.nativeButton(index));
        }
        if (scroll_.attached()) keyViews.push_back(scroll_.nativeView());
        if (auto* view = owner_.canvas_->inputView()) keyViews.push_back(view);
        desktop::NativeAppKitWindow::connectKeyViews(keyViews);
        surface_.invalidate(bounds);
    }

private:
    WaveEditor& owner_;
    const std::array<TextButton*, hide + 1> models_;
    View surface_{[this](auto& painter) { paint(painter); }, {"Wave controls unavailable", {}, false,
        "PRODUCER_WAVE_CONTROLS_SURFACE_FAILURE", "Wave controls", std::nullopt, true}};
    View pageFace_{[this](auto& painter) { paintPage(painter); }, {"Combo display unavailable", {}, false,
        "PRODUCER_COMBO_SURFACE_FAILURE", "Classic combo face"}};
    Buttons buttons_, pageButton_;
    desktop::ClassicChoicePopup pagePopup_;
    desktop::NativePcmButtons pcm_;
    Scrollbar::Range scrollRange_{1, 1, 0, 1};
    Scrollbar scroll_{"Waveform horizontal scroll", [this](double position) { owner_.scrollTo(position); },
        Scrollbar::WheelAxis::horizontal, "Waveform horizontal scrollbar", Scrollbar::ArrowExtent::thickness};

    std::array<std::string, hide + 1> titles() const {
        std::array<std::string, hide + 1> result;
        std::ranges::transform(models_, result.begin(), [](const auto* model) {
            return model->accessibilityTitle.empty() ? model->caption : model->accessibilityTitle;
        });
        return result;
    }

    void openPage(bool fromPress) {
        if (!owner_.toolsVisible_ || pagePopup_.visible()) return;
        auto* anchor = pageButton_.nativeButton(0);
        if (!desktop::NativeAppKitWindow::viewIsShowing(anchor)) return;
        for (const auto& field : owner_.fields_) field->resignFocus();
        const auto bounds = owner_.pageBounds_;
        const auto clip = bounds.intersect(owner_.bounds_);
        auto width = static_cast<int>(bounds.width);
        std::vector<desktop::ClassicPopupItem> items;
        for (std::size_t index = 0; index < pageCaptions.size(); ++index) {
            const auto* caption = pageCaptions[index];
            width = std::max(width, 32 + static_cast<int>(std::ceil(desktop::sequence::measureText(
                caption, desktop::sequence::Font::caption, 12))));
            items.push_back({static_cast<int>(index + 1), caption, 12, true});
        }
        desktop::ClassicPopupOptions options{{bounds.x - clip.x, bounds.y - clip.y, bounds.width, bounds.height},
            22, width, owner_.page_, 0xff2d91e8, "PRODUCER_COMBO_POPUP_SURFACE_FAILURE",
            desktop::ClassicPopupStyle::compactMenu};
        options.embedWhenFits = true;
        options.alignSelectionWithAnchor = true;
        options.openedOnMouseDown = fromPress;
        options.accessibilityLabel = "Wave property page";
        if (pagePopup_.open(anchor, options, std::move(items), [safe = Reference(&owner_)](int selected) {
            if (!safe) return;
            auto& controls = *safe->controls_;
            controls.pagePopup_.close();
            controls.updatePageButton();
            controls.focusPage();
            if (selected != 0) safe->selectPage(selected);
        })) updatePageButton();
    }

    void updatePageButton() {
        pageButton_.setChoice(0, pageCaptions[static_cast<std::size_t>(owner_.page_ - 1)], pagePopup_.visible());
        repaintPage();
    }

    void repaintPage() { pageFace_.invalidate({0, 0, owner_.pageBounds_.width, owner_.pageBounds_.height}); }

    void paintPage(desktop::sequence::Painter& painter) const {
        const Rect face{0, 0, owner_.pageBounds_.width, owner_.pageBounds_.height};
        desktop::paintClassicCombo(painter, face, {.caption = pageCaptions[static_cast<std::size_t>(owner_.page_ - 1)],
            .textHeight = 15, .focused = pageButton_.focused(0) && !pagePopup_.visible(),
            .popupOpen = pagePopup_.visible(), .highlightFocusedValue = false, .textInset = 4});
    }

    void paint(desktop::sequence::Painter& painter) const {
        using desktop::sequence::Font;
        using desktop::sequence::TextAlignment;
        const auto bounds = owner_.bounds_;
        // The waveform and scrollbar own their respective backgrounds.
        const auto wave = owner_.canvas_->bounds().intersect(bounds);
        const auto bar = owner_.scrollBounds_.intersect(bounds);
        auto bands = std::array{bounds.y, wave.y, wave.bottom(), bar.y, bar.bottom(), bounds.bottom()};
        std::ranges::sort(bands);
        for (std::size_t i = 1; i < bands.size(); ++i) {
            Rect strip{bounds.x, bands[i - 1], bounds.width, bands[i] - bands[i - 1]};
            if (strip.empty()) continue;
            const auto covered = strip.intersect(wave).empty() ? strip.intersect(bar) : strip.intersect(wave);
            if (covered.empty()) painter.fill(strip, 0xffc0c0c0);
            else {
                painter.fill(strip.removeFromLeft(covered.x - strip.x), 0xffc0c0c0);
                painter.fill(strip.removeFromRight(strip.right() - covered.right()), 0xffc0c0c0);
            }
        }

        for (const auto index : {zoomIn, zoomOut}) {
            const auto& button = *models_[index];
            desktop::paintWaveZoom(painter, button.bounds, index == zoomIn, button.enabled,
                buttons_.hovered(index), buttons_.pressed(index), buttons_.focused(index));
        }
        if (!owner_.toolsVisible_) return;
        const auto paintLabel = [&](const Label& label) {
            if (!label.visible) return;
            auto frame = label.bounds;
            frame.removeFromLeft(3);
            frame.removeFromRight(3);
            painter.text(frame, label.text.toRawUTF8(), Font::caption, 12, 0xff000000, TextAlignment::left, 0.7f, true);
        };
        for (const auto& label : owner_.labels_) paintLabel(label);
        paintLabel(owner_.visibleRange_);
        paintLabel(owner_.notice_);

        for (std::size_t index = 0; index < zoomIn; ++index) {
            const auto& button = *models_[index];
            if (!button.visible || button.bounds.intersect(painter.dirty()).empty()) continue;
            desktop::paintClassicButton(painter, button.bounds, {button.caption, producerActionTextHeight(button.caption.c_str()),
                button.enabled, buttons_.hovered(index), buttons_.pressed(index), false, false, 4, 0.7f});
        }
        pcm_.paint(painter);
        const auto& tools = *models_[hide];
        desktop::paintClassicButton(painter, tools.bounds, {tools.caption, 11, tools.enabled, false,
            buttons_.pressed(hide), false, buttons_.focused(hide), 4, 0.7f});
    }
};
