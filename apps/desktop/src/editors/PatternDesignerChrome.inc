class PatternEditor::ChromeFace final {
    using Pointer = desktop::AppKitEditorPointer;
    using Buttons = desktop::AppKitControlButtons;
    enum ButtonIndex : std::size_t {
        actionCount = 18, firstToggle = actionCount, disclosure = 22, firstMembership, buttonCount = firstMembership + 32
    };

public:
    explicit ChromeFace(PatternEditor& editor)
        : editor_(editor), buttons_(collectButtons()),
          controls_(titles(), [this](auto index) { activate(index); }, [this](auto index) { redraw(*buttons_[index]); },
                    true, std::nullopt, true, roles()) {}

    void present(void* host) {
        host_ = desktop::NativeAppKitWindow::viewIsShowing(host) ? host : nullptr;
        const auto clip = editor_.localBounds();
        if (host_) {
            surface_.attach(host_, clip);
            surface_.invalidate(clip);
        } else {
            controls_.detach();
            motifRail_.detach();
            surface_.detach();
        }
        for (auto* choice : choices()) choice->present(host_, clip);
        editor_.form_.present(host_, {}, clip);
        editor_.variationTable_->present(host_, clip);
        editor_.roll_.present(host_, clip);
        placeVariations(clip);
        if (!host_) return;

        std::array<Buttons::Placement, buttonCount> placements{};
        for (std::size_t index = 0; index < buttons_.size(); ++index) {
            const auto& button = *buttons_[index];
            if (!button.visible) continue;
            placements[index] = {button.bounds, button.bounds.intersect(clip), button.enabled && editor_.enabled_};
            controls_.setTitle(index, title(button));
            if (isToggle(index)) controls_.setChecked(index, button.checked);
        }
        controls_.attachInView(host_, placements);
        controls_.setTooltip(disclosure, editor_.partDisclosure_.description.toStdString());
        std::array<Buttons::Label, 4> labels{};
        std::array<std::string, 4> values;
        const auto captions = captionControls();
        for (std::size_t index = 0; index < captions.size(); ++index) {
            const auto& caption = *captions[index];
            if (!caption.visible) continue;
            values[index] = caption.text.toStdString();
            labels[index] = {caption.bounds.intersect(clip), values[index]};
        }
        controls_.setLabels(host_, labels);
        const auto& bar = editor_.motifScroll_;
        const auto railClip = bar.bounds.intersect(clip);
        if (bar.visible && !railClip.empty()) {
            const auto minimum = bar.limits.getStart();
            motifRail_.attachRange(host_, bar.bounds,
                {bar.limits.getLength(), bar.range.getLength(), bar.range.getStart() - minimum,
                 static_cast<double>(producer::music::clocksPerQuarter), minimum}, railClip);
        } else motifRail_.detach();
        reconnectKeyViews();
    }

    bool attached() const { return surface_.attached(); }
    bool focusDisclosure() { return editor_.partDisclosure_.visible && controls_.focus(disclosure); }

    void repaintVariations() {
        for (std::size_t index = 0; index < variationInputs_.size(); ++index) {
            const auto& control = editor_.styleVariations_[index];
            if (!control.visible) continue;
            if (auto* input = variationInputs_[index].get(); input && input->nativeView())
                input->configureButton(control.enabled, false, variationDescription(control));
            redraw(control);
        }
    }

    void reconnectKeyViews() {
        if (!host_) return;
        std::vector<void*> keys;
        const auto append = [&](void* view) { if (view) keys.push_back(view); };
        const auto appendChoice = [&](const auto* choice) { if (choice->isEnabled()) append(choice->inputView()); };
        const auto appendButtons = [&](bool top) {
            for (std::size_t index = 0; index < buttons_.size(); ++index) {
                const auto& button = *buttons_[index];
                if (button.visible && button.enabled && (button.bounds.y < 65) == top)
                    append(controls_.nativeButton(index));
            }
        };
        for (const auto* choice : {&editor_.page_, &editor_.part_, &editor_.note_, &editor_.visibleVariation_})
            appendChoice(choice);
        appendButtons(true);
        for (const auto& input : variationInputs_) if (input) append(input->nativeView());
        editor_.form_.appendIndependentKeyViews(keys);
        if (editor_.variationTable_->isVisible()) append(editor_.variationTable_->independentInputView());
        if (editor_.roll_.isVisible()) editor_.roll_.appendIndependentKeyViews(keys);
        append(editor_.form_.scrollbarView());
        if (motifRail_.attached()) append(motifRail_.nativeView());
        for (const auto* choice : {&editor_.previewVariation_, &editor_.previewBand_, &editor_.boundary_})
            appendChoice(choice);
        appendButtons(false);
        desktop::NativeAppKitWindow::connectKeyViews(keys);
    }

private:
    std::array<ActionButton*, buttonCount> collectButtons() const {
        std::array<ActionButton*, buttonCount> buttons{
            &editor_.apply_, &editor_.unique_, &editor_.addNote_, &editor_.cloneNote_, &editor_.deleteNote_,
            &editor_.assignBand_, &editor_.editBand_, &editor_.motifProperties_, &editor_.audition_, &editor_.stop_,
            &editor_.noteProperties_, &editor_.zoomIn_, &editor_.zoomOut_, &editor_.allowAll_, &editor_.disableVariation_,
            &editor_.convertChoices_, &editor_.partProperties_, &editor_.styleVariationChoices_,
            &editor_.loop_, &editor_.resetVariation_, &editor_.enablePlay_, &editor_.notifications_, &editor_.partDisclosure_
        };
        std::ranges::transform(editor_.membership_, buttons.begin() + firstMembership, [](auto& button) { return &button; });
        return buttons;
    }

    static std::string title(const ActionButton& button) {
        return (button.title.isEmpty() ? button.caption : button.title).toStdString();
    }
    std::array<std::string, buttonCount> titles() const {
        std::array<std::string, buttonCount> result;
        std::ranges::transform(buttons_, result.begin(), [](const auto* button) { return title(*button); });
        return result;
    }
    static bool isToggle(std::size_t index) { return index >= firstToggle && index != disclosure; }
    static std::array<Buttons::Role, buttonCount> roles() {
        std::array<Buttons::Role, buttonCount> result;
        for (std::size_t index = 0; index < result.size(); ++index)
            result[index] = isToggle(index) ? Buttons::Role::checkBox : Buttons::Role::push;
        return result;
    }

    auto choices() const -> std::array<desktop::AppKitEditorChoice*, 7> {
        return {&editor_.page_, &editor_.part_, &editor_.note_, &editor_.visibleVariation_,
                &editor_.previewVariation_, &editor_.previewBand_, &editor_.boundary_};
    }
    auto captionControls() const -> std::array<const Caption*, 4> {
        return {&editor_.status_, &editor_.membershipLabel_, &editor_.motifSwitchCaption_, &editor_.motifCCSummary_};
    }

    void activate(std::size_t index) {
        auto& button = *buttons_[index];
        if (!host_ || !editor_.enabled_ || !button.visible || !button.enabled) return;
        if (isToggle(index)) {
            button.checked = !button.checked;
            controls_.setChecked(index, button.checked);
            redraw(button);
        }
        if (const auto action = button.onClick) action();
    }

    void redraw(const Control& control) {
        if (control.visible) surface_.invalidate(control.bounds);
    }

    static std::string variationDescription(const VariationButton& button) {
        std::string description = button.hasNotes ? "Contains notes" : "Empty variation";
        if (button.playbackDisabled) description += ". Playback disabled";
        if (button.playing) description += ". Playing";
        return description;
    }

    void placeVariations(seq::Rect clip) {
        for (std::size_t index = 0; index < variationInputs_.size(); ++index) {
            const auto& control = editor_.styleVariations_[index];
            auto& input = variationInputs_[index];
            const auto box = control.bounds;
            const auto visible = box.intersect(clip);
            if (!host_ || !control.visible || visible.empty()) {
                if (input) input->detach();
                continue;
            }
            if (!input) {
                const auto change = [this, index](bool solo) {
                    const auto& button = editor_.styleVariations_[index];
                    if (!editor_.enabled_ || !button.visible || !button.enabled) return false;
                    editor_.changeVisibleVariation(index, solo);
                    return true;
                };
                input = std::make_unique<Pointer>(control.title.toRawUTF8(), "", Pointer::Actions{
                    .press = [](auto event) { return !event.contextMenu; }, .drag = {},
                    .release = [this, index, change](auto event) {
                        const auto box = editor_.styleVariations_[index].bounds;
                        if (seq::Rect{0, 0, box.width, box.height}.contains(event.local)) change(event.clicks == 2);
                    },
                    .cancel = {}, .scroll = {}, .activate = [change] { return change(false); },
                    .focusChanged = [this, index] { redraw(editor_.styleVariations_[index]); },
                    .appearanceChanged = [this, index] { redraw(editor_.styleVariations_[index]); }
                }, true);
            }
            input->setButtonState(control.title.toStdString(), control.checked, true);
            input->configureButton(control.enabled && editor_.enabled_, false, variationDescription(control));
            input->attach(host_, box, visible.translated({-box.x, -box.y}));
        }
    }

    void paintButton(seq::Painter& painter, std::size_t index) const {
        const auto& button = *buttons_[index];
        const auto box = button.bounds;
        if (!button.visible || box.intersect(painter.dirty()).empty()) return;
        const bool enabled = button.enabled && editor_.enabled_;
        const auto pressed = controls_.pressed(index), focused = controls_.focused(index);
        if (index == disclosure) {
            desktop::paintPartDisclosure(painter, box, button.checked, pressed, focused);
            return;
        }
        if (!isToggle(index)) {
            desktop::paintClassicButton(painter, box, {button.caption.toStdString(), producerActionTextHeight(button.caption),
                enabled, controls_.hovered(index), pressed, false, focused, 4, 0.7f});
            return;
        }
        const auto height = std::min(15.0f, box.height * 0.75f), tickWidth = height * 1.1f;
        const auto diameter = tickWidth * 0.7f;
        const auto x = box.x + 4, y = box.y + (box.height - tickWidth) / 2;
        desktop::paintPropertyRadioIndicator(painter, {x, box.y + (box.height - diameter) / 2, diameter, diameter},
                                             enabled, false, pressed);
        if (button.checked) {
            const auto unit = tickWidth / 9;
            const seq::Point tick[]{{x + 1.5f * unit, y + 3 * unit}, {x + 3 * unit, y + 6 * unit}, {x + 6 * unit, y}};
            painter.stroke(tick, 2.5f * unit, enabled ? 0xff000000 : 0xff808080);
        }
        const auto inset = std::round(tickWidth) + 5;
        painter.text({box.x + inset, box.y, box.width - inset - 2, box.height}, button.caption.toRawUTF8(),
            seq::Font::caption, height, enabled ? 0xff000000 : 0x80000000, seq::TextAlignment::left, 0.7f, true);
        if (focused) painter.outline(box, 0xffbbbbff);
    }

    void paintTimeline(seq::Painter& painter) const {
        using producer::music::Tick;
        const auto rows = editor_.motifTimelineBounds();
        const auto& settings = editor_.view_.patterns[editor_.pattern].settings;
        const auto divider = rows.x + PatternRoll::stylePianoWidth;
        const auto first = static_cast<Tick>(editor_.motifScroll_.getCurrentRangeStart());
        const auto length = dm::stylePatternLength(settings.meter, settings.measures);
        const auto ticksPerPoint = editor_.motifTicksPerPoint_;
        const auto end = divider + std::round(std::clamp((length - first) / ticksPerPoint, 0.0,
            static_cast<double>(std::max(0.0f, rows.right() - divider))));
        const auto chordTop = rows.y + motifRulerHeight;
        const auto partTop = chordTop + motifChordHeight;
        const auto pianoTop = partTop + editor_.motifPartHeaderHeight();
        const auto switchTop = pianoTop + editor_.motifKeyboardHeight();
        const seq::Rect time{divider, rows.y, static_cast<float>(end - divider), rows.height};
        painter.fill({rows.x, rows.y, divider - rows.x, rows.height}, 0xffebe8f8);
        if (!time.empty()) {
            painter.verticalGradient({time.x, partTop, time.width, pianoTop - partTop}, 0xffc7c7d2, 0xffffffff);
            if (!editor_.collapsedMotif_)
                painter.verticalGradient({time.x, switchTop, time.width, time.bottom() - switchTop}, 0xffc7c7d2, 0xffffffff);
            painter.verticalGradient({time.x, time.y, time.width, chordTop - time.y}, 0xffc7c7d2, 0xffffffff);
            const auto beat = producer::music::clocksPerQuarter * 4 / settings.meter.denominator;
            const auto measure = beat * settings.meter.beats;
            const auto last = first + static_cast<Tick>(time.width * ticksPerPoint);
            painter.clip(time, [&] {
                for (auto tick = first < 0 ? 0 : (first / beat + 1) * beat; tick < last; tick += beat) {
                    const auto x = divider + static_cast<float>(std::round((tick - first) / ticksPerPoint));
                    painter.fill({x, time.y, 1, time.height}, tick % measure == 0 ? 0xff202023 : 0xff7373a0);
                }
                for (auto tick = first / measure * measure; tick < last; tick += measure) {
                    const auto x = divider + static_cast<float>(std::round((tick - first) / ticksPerPoint));
                    painter.text({std::max(divider, x) + 3, chordTop - 18, 33, 17}, std::to_string(tick / measure + 1),
                                 seq::Font::caption, 11, 0xff000000);
                }
                if (first == 0)
                    painter.text({divider + 2, chordTop, 45, motifChordHeight}, "2CM7", seq::Font::caption, 11, 0xff000000);
                if (editor_.collapsedMotif_)
                    editor_.roll_.paintNoteSummary(painter, {time.x, partTop, time.width, time.bottom() - partTop}, first, ticksPerPoint);
            });
        }

        const auto caption = [&](float y, float height, const juce::String& value) {
            painter.text({rows.x + 2, y, divider - rows.x - 4, height}, value.toRawUTF8(), seq::Font::timingBold, 12, 0xff000000);
        };
        const auto rule = [&](float y) { painter.fill({rows.x, y, rows.width, 1}, 0xff000000); };
        caption(rows.y, 19, juce::String(settings.meter.beats) + "/" + juce::String(settings.meter.denominator));
        caption(chordTop, motifChordHeight, "(M) Chords for");
        caption(partTop, editor_.collapsedMotif_ ? motifPartHeight : 20, editor_.motifPartCaption_);
        if (!editor_.collapsedMotif_) {
            const auto ccTop = switchTop + motifSwitchHeight;
            caption(ccTop, motifCCHeight, "CC");
            rule(switchTop);
            rule(ccTop);
        }
        painter.outline(rows, 0xff000000);
        painter.outline(rows.reduced(1), 0xff000000);
        for (const auto x : {divider, static_cast<float>(end)}) painter.fill({x, rows.y, 1, rows.height}, 0xff000000);
        rule(chordTop);
        rule(partTop);
        if (first == 0)
            painter.fill({divider + 1, rows.bottom(), 1, editor_.motifScroll_.bounds.y - rows.bottom()}, 0xffbc2424);
    }

    void paint(seq::Painter& painter) const {
        const auto bounds = editor_.localBounds();
        const auto roll = editor_.roll_.isVisible() ? editor_.roll_.presentationBounds().intersect(bounds) : seq::Rect{};
        const auto paintBackground = [&](seq::Rect region) {
            if (region.intersect(painter.dirty()).empty()) return;
            painter.clip(region, [&] {
                painter.fill(region, editor_.motifRoll_ ? 0xffffffff : 0xffc0c0c0);
                if (editor_.motifRoll_ && editor_.pattern < editor_.view_.patterns.size()) paintTimeline(painter);
            });
        };
        if (roll.empty()) paintBackground(bounds);
        else {
            paintBackground({bounds.x, bounds.y, bounds.width, roll.y - bounds.y});
            paintBackground({bounds.x, roll.bottom(), bounds.width, bounds.bottom() - roll.bottom()});
            paintBackground({bounds.x, roll.y, roll.x - bounds.x, roll.height});
            paintBackground({roll.right(), roll.y, bounds.right() - roll.right(), roll.height});
        }
        for (std::size_t index = 0; index < buttons_.size(); ++index) paintButton(painter, index);
        for (std::size_t index = 0; index < variationInputs_.size(); ++index) {
            const auto& button = editor_.styleVariations_[index];
            const auto box = button.bounds;
            if (!button.visible || box.intersect(painter.dirty()).empty()) continue;
            const auto* input = variationInputs_[index].get();
            const auto ink = button.playing ? 0xffb90000u : button.hasNotes ? 0xff000000u : 0xffeeeeeeu;
            desktop::paintVariationButton(painter, box, button.caption.toRawUTF8(), ink, button.enabled && editor_.enabled_,
                true, button.hasNotes, button.playbackDisabled, button.checked,
                input && input->hovered(), input && input->tracking(), input && input->focused());
        }
        for (const auto* caption : captionControls()) {
            if (!caption->visible) continue;
            const auto box = caption->bounds;
            const auto height = producerJapaneseTextHeight(caption->text, caption->height, 11.0f);
            painter.text({box.x + 5, box.y + 1, box.width - 10, box.height - 2}, caption->text.toRawUTF8(),
                         seq::Font::caption, height, 0xff000000);
        }
    }

    PatternEditor& editor_;
    void* host_ = nullptr;
    const std::array<ActionButton*, buttonCount> buttons_;
    seq::View surface_{[this](auto& painter) { paint(painter); }, {"Pattern controls unavailable", {}, false,
        "PRODUCER_PATTERN_DESIGNER_SURFACE_FAILURE", "Pattern and Motif controls", std::nullopt, true}};
    Buttons controls_;
    std::array<std::unique_ptr<Pointer>, 32> variationInputs_;
    desktop::AppKitHorizontalScrollbar motifRail_{"Motif time", [this](double offset) { editor_.moveMotifScroll(offset); },
        desktop::AppKitHorizontalScrollbar::WheelAxis::horizontal, "Motif time scrollbar",
        desktop::AppKitHorizontalScrollbar::ArrowExtent::thickness};
};
