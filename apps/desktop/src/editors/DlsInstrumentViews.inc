class DlsEditor::InstrumentPanel final {
    using Point = desktop::sequence::Point;
    using Painter = desktop::sequence::Painter;
    using Buttons = desktop::AppKitControlButtons;
    using View = desktop::sequence::View;

    struct Label {
        explicit Label(juce::String value = {}) : text(std::move(value)) {}
        void setBounds(float x, float y, float width, float height) { bounds = {x, y, width, height}; }
        void paint(Painter& painter, desktop::sequence::TextAlignment alignment = desktop::sequence::TextAlignment::left) const {
            if (frame) {
                painter.fill(bounds, 0xfff5f5f5);
                painter.outline(bounds, 0xff808080);
            }
            auto caption = bounds;
            caption.removeFromLeft(3);
            caption.removeFromRight(3);
            painter.text(caption, text.toRawUTF8(), desktop::sequence::Font::caption, 11, ink, alignment);
        }
        juce::String text;
        Rect bounds;
        std::uint32_t ink = 0xff000000;
        bool frame = false;
    };

    class Field final {
    public:
        explicit Field(juce::String caption, juce::String title = {})
            : label(std::move(caption)),
              input_(title.isEmpty() ? label.text.toStdString() : title.toStdString(), {}, desktop::ClassicTextInput::Actions{
                  .submit = [this](std::string) { if (const auto commit = submit) commit(); },
                  .cancel = [this](bool restore) { if (restore) if (const auto reset = cancel) reset(); },
                  .tab = [this](bool backwards) {
                      desktop::NativeAppKitWindow::focusSiblingView(input_.accessibilityHandle(), backwards);
                  }}, inputStyle()) {}

        juce::String text() const { return juce::String(input_.text()); }
        void show(unsigned value) { show(juce::String(value)); }
        void show(const juce::String& value) { input_.setText(value.toStdString()); }
        void setEnabled(bool enabled) { enabled_ = enabled; input_.setEnabled(enabled); }
        void place(int x, int y, int labelWidth, int width) {
            label.setBounds(x, y, labelWidth, 21);
            bounds_ = {static_cast<float>(x + labelWidth), static_cast<float>(y), static_cast<float>(width), 21};
        }
        void present(void* host, Rect clip) {
            if (!host || (bounds_.intersect(clip).empty() && !input_.focused())
                || !input_.attach(host, bounds_, clip, desktop::ClassicTextInput::Host::peer)) input_.detach(false);
        }
        void* keyView() const { return input_.attached() && enabled_ ? input_.accessibilityHandle() : nullptr; }

        Label label;
        std::function<void()> submit, cancel;

    private:
        desktop::ClassicTextInput input_;
        Rect bounds_;
        bool enabled_ = true;
        static desktop::ClassicTextInput::Style inputStyle() {
            desktop::ClassicTextInput::Style style;
            style.size = 10.5f;
            style.textInset = {2, 0};
            style.editingInset = {2, 0};
            style.border = desktop::ClassicTextInput::Border::simpleInset;
            return style;
        }
    };

    struct Check : CollectionButton {
        using CollectionButton::CollectionButton;
        bool checked = false;
    };

    class Keyboard final {
    public:
        explicit Keyboard(InstrumentPanel& owner) : owner_(owner) {}
        void layout(Rect bounds) { bounds_ = bounds; }
        void present(void* host, Rect clip) {
            const auto view = bounds_.intersect(clip);
            if (!host || view.empty()) {
                surface_.detach();
                input_.detach();
                if (!host) menu_.close();
                return;
            }
            const auto local = view.translated({-bounds_.x, -bounds_.y});
            surface_.attach(host, bounds_);
            surface_.setContentClip(local);
            input_.attach(host, bounds_, local);
            repaint();
        }
        void repaint() { surface_.invalidate(localBounds()); }
        bool focus() const { return input_.focus(); }
        void* keyView() const { return input_.nativeView(); }
        bool snapshotContextMenu(const juce::File& file) const { return menu_.snapshot(file); }

    private:
        InstrumentPanel& owner_;
        Rect bounds_;
        desktop::ClassicContextMenu menu_;
        View surface_{[this](auto& painter) { paint(painter); },
            {.unavailableMessage = "DLS keyboard rendering unavailable", .accessibilityLabel = {}}};
        desktop::AppKitEditorPointer input_{"DLS layers and audition keyboard", "", {
            .press = [this](auto event) {
                press({std::round(event.local.x), std::round(event.local.y)}, event.screen, event.contextMenu);
                return false;
            },
            .drag = {}, .release = {}, .cancel = {},
            .scroll = [this](float x, float y, bool shift) { return owner_.owner.scrollDirectEditor({}, x, y, shift); }
        }, true};

        Rect localBounds() const { return {0, 0, bounds_.width, bounds_.height}; }
        static bool black(int note) {
            const auto pc = note % 12;
            return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
        }
        static int whiteIndex(int note) {
            constexpr int positions[]{0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6};
            return (note / 12) * 7 + positions[note % 12];
        }
        int whiteX(int white) const { return 31 + juce::roundToInt((bounds_.width - 31) * white / 75.0); }
        int blackWidth() const { return std::max(2, (static_cast<int>(bounds_.width) - 31) / 122); }
        int keyX(int note) const { return whiteX(whiteIndex(note)) - (black(note) ? blackWidth() / 2 : 0); }
        Rect regionBounds(const dm::Region& region) const {
            const auto left = keyX(region.keyLow);
            const auto right = region.keyHigh == 127 ? static_cast<int>(bounds_.width) : keyX(region.keyHigh + 1);
            return {static_cast<float>(left), 32, static_cast<float>(std::max(1, right - left)), 10};
        }
        std::optional<std::size_t> regionAt(Point position) const {
            const auto& editor = owner_.owner;
            const auto& regions = editor.view_.regions;
            const auto match = std::find_if(regions.rbegin(), regions.rend(), [&](const auto& region) {
                return region.instrument == editor.instrument_ && regionBounds(region).contains(position);
            });
            return match == regions.rend() ? std::nullopt : std::optional(match->index);
        }
        void press(Point position, Point screen, bool context) {
            if (position.x < 31) return;
            if (context) {
                if (const auto region = regionAt(position)) showRegionMenu(*region, screen);
                return;
            }
            if (position.y < 42) {
                if (const auto region = regionAt(position)) owner_.owner.selectRegion(*region);
                return;
            }
            if (position.y < 63) {
                for (int note = 0; note < 128; ++note) {
                    if (black(note) && position.x >= keyX(note) && position.x < keyX(note) + blackWidth()) {
                        owner_.owner.play(note);
                        return;
                    }
                }
            }
            for (int note = 0; note < 128; ++note) {
                if (!black(note) && position.x < whiteX(whiteIndex(note) + 1)) {
                    owner_.owner.play(note);
                    return;
                }
            }
        }
        void showRegionMenu(std::size_t region, Point position) {
            auto& editor = owner_.owner;
            const auto instrument = editor.instrument_;
            const auto canDelete = std::ranges::count(editor.view_.regions, instrument, &dm::Region::instrument) > 1;
            editor.selectRegion(region);
            using Item = desktop::ClassicContextMenu::Item;
            menu_.openOnScreen(editor.directEditorView(), position, {
                {1, TRANS("Insert Region")}, {2, TRANS("Insert Layer"), false}, Item::separator(),
                {3, TRANS("Delete Region"), canDelete}, {4, TRANS("Delete Layer"), false}, Item::separator(),
                {5, TRANS("Properties"), editor.requestRegionProperties != nullptr}
            }, "DLS region menu", "PRODUCER_DLS_REGION_MENU_SURFACE_FAILURE", {.embed = true, .standard = true, .minimumWidth = 168},
            [safe = DlsEditor::Reference(&editor), instrument, region](int action) {
                if (!safe || !action || !safe->showInstrumentPanel_ || safe->instrument_ != instrument) return;
                if (std::ranges::none_of(safe->view_.regions, [=](const auto& item) {
                    return item.instrument == instrument && item.index == region;
                })) return;
                safe->selectRegion(region);
                if (action == 1) safe->addRegion_.onClick();
                else if (action == 3) safe->deleteRegion_.onClick();
                else if (action == 5 && safe->requestRegionProperties) safe->requestRegionProperties(instrument, region);
            });
        }
        void paint(Painter& painter) const {
            namespace scene = desktop::sequence;
            auto area = localBounds();
            area.removeFromLeft(31);
            auto keys = area;
            keys.removeFromTop(42);
            scene::DlsKeyboard keyboard{area, keys, {}, {}, {}, {}};
            const auto& editor = owner_.owner;
            for (const auto& region : editor.view_.regions) {
                if (region.instrument != editor.instrument_) continue;
                const auto name = juce::String(editor.view_.waves[region.wave].name).toUpperCase();
                keyboard.regions.push_back({regionBounds(region), name.toStdString(), &region == owner_.selected});
            }
            for (int note = 0; note < 128; ++note) {
                const auto x = static_cast<float>(keyX(note));
                if (black(note)) {
                    keyboard.blackKeys.push_back({x, 42, static_cast<float>(blackWidth()), 21});
                    continue;
                }
                keyboard.separators.push_back({x, 42, 1, keys.bottom() - 42});
                if (note % 12 == 0) {
                    const auto right = static_cast<float>(whiteX(whiteIndex(note) + 1));
                    keyboard.octaves.push_back({{x + 1, keys.bottom() - 12, std::max(13.0f, right - x - 1), 11}, note / 12});
                }
            }
            scene::paintDlsKeyboard(painter, keyboard);
        }
    };

    class Graph final {
    public:
        explicit Graph(InstrumentPanel& owner) : owner_(owner) {}
        void layout(Rect bounds) { bounds_ = bounds; }
        bool focus() const { return input_.focus(); }
        void* keyView() const { return input_.nativeView(); }
        void repaint() { surface_.invalidate(localBounds()); }
        void present(void* host, Rect clip) {
            const auto view = bounds_.intersect(clip);
            if (!host || view.empty()) {
                input_.detach();
                surface_.detach();
                return;
            }
            const auto local = view.translated({-bounds_.x, -bounds_.y});
            surface_.attach(host, bounds_);
            surface_.setContentClip(local);
            input_.attach(host, bounds_, local);
            repaint();
        }

    private:
        InstrumentPanel& owner_;
        Rect bounds_;
        View surface_{[this](auto& painter) { paint(painter); },
            {.unavailableMessage = "DLS envelope rendering unavailable", .accessibilityLabel = {}}};
        desktop::AppKitEditorPointer input_{"Volume envelope", "", {
            .press = {}, .drag = {}, .release = {}, .cancel = {},
            .scroll = [this](float x, float y, bool shift) { return owner_.owner.scrollDirectEditor({}, x, y, shift); }
        }, true};

        Rect localBounds() const { return {0, 0, bounds_.width, bounds_.height}; }
        void paint(Painter& painter) const {
            constexpr float start = 4, top = 4;
            const auto end = bounds_.width - 1, bottom = bounds_.height - 1;
            const auto& env = owner_.envelope;
            // Keep room for the sustain preview at the closed graph's scale.
            const auto total = std::max(7.2, 1.25 * (env.attack + env.decay + env.release));
            const auto width = end - start;
            const auto peak = start + static_cast<float>(env.attack / total) * width;
            const auto decay = peak + static_cast<float>(env.decay / total) * width;
            const auto tail = end - std::max(2.0f, static_cast<float>(env.release / total) * width);
            const auto sustain = bottom - static_cast<float>(env.sustain) * (bottom - top);
            const std::array<Point, 5> path{{{start, bottom}, {peak, top}, {decay, sustain}, {tail, sustain}, {end, bottom}}};
            auto area = localBounds();
            area.removeFromTop(top);
            desktop::sequence::paintDlsEnvelope(painter, area, path);
        }
    };

public:
    explicit InstrumentPanel(DlsEditor& editor) : owner(editor), keyboard(*this), graph(*this),
        buttonInput_(buttonCaptions(), [this](std::size_t index) { activate(index); },
            [this](std::size_t index) { surface_.invalidate(buttonAt(index).bounds()); }, true, {}, true,
            std::array{Buttons::Role::push, Buttons::Role::push, Buttons::Role::push, Buttons::Role::push,
                Buttons::Role::push, Buttons::Role::push, Buttons::Role::push, Buttons::Role::checkBox,
                Buttons::Role::checkBox, Buttons::Role::checkBox, Buttons::Role::checkBox}) {
        condition.frame = volume.frame = true;
        for (auto* check : {&useInstrument, &dls1}) check->setEnabled(false);
        for (auto& tab : articulationTabs) tab.setEnabled(false);
        wave.setTitle("Region Wave");
        wave.onChange = [this] {
            if (wave.getSelectedId() > 0)
                editRegion([this](auto& region) { region.wave = static_cast<std::size_t>(wave.getSelectedId() - 1); });
        };
        details.onClick = [this] { owner.openCollection(); };
        waveEdit.onClick = [this] { if (selected) owner.openPoolWave(selected->wave); };
        stop.onClick = [this] { if (owner.stopAudition) owner.stopAudition(); };
        drums.onClick = [this] { editBank(); };
        overlap.onClick = [this] { editRegion([this](auto& region) {
            constexpr unsigned selfNonExclusive = 1;
            region.options = static_cast<std::uint16_t>((region.options & ~selfNonExclusive)
                | (overlap.checked ? selfNonExclusive : 0));
        }); };
        for (auto* field : fields_) field->cancel = [this] { refresh(); };
        for (auto* field : {&msb, &lsb, &patch}) field->submit = [this] { editBank(); };
        bindRegion(root, [](auto& r, const auto& field) { r.unityNote = static_cast<std::uint16_t>(noteNumber(field)); });
        bindRegion(lowKey, [](auto& r, const auto& field) { r.keyLow = static_cast<std::uint16_t>(noteNumber(field)); });
        bindRegion(highKey, [](auto& r, const auto& field) { r.keyHigh = static_cast<std::uint16_t>(noteNumber(field)); });
        bindRegion(lowVelocity, [](auto& r, const auto& field) { r.velocityLow = static_cast<std::uint16_t>(number(field, 0, 127)); });
        bindRegion(highVelocity, [](auto& r, const auto& field) { r.velocityHigh = static_cast<std::uint16_t>(number(field, 0, 127)); });
        bindRegion(group, [](auto& r, const auto& field) {
            r.keyGroup = field.trim().equalsIgnoreCase("No Group") ? 0 : static_cast<std::uint16_t>(number(field, 0, 15));
        });
        using Envelope = producer::music::Envelope;
        bindEnvelope(attack, &Envelope::attack, 60);
        bindEnvelope(decay, &Envelope::decay, 60);
        bindEnvelope(sustain, &Envelope::sustain, 100);
        release.submit = [this] {
            const auto displayed = juce::String(envelope.release, 3);
            if (release.text().trim() == displayed) {
                release.show(displayed);
                graph.focus();
                return;
            }
            if (owner.change("DLS Volume Release", [this](auto& document) {
                dm::setDlsInstrumentRelease(document, owner.instrument_, decimal(release.text(), 0, 60));
            })) graph.focus();
        };
        attack.label.ink = 0xffff0000;
        decay.label.ink = 0xff338455;
        release.label.ink = 0xff0000ff;
    }

    bool attached() const { return surface_.attached(); }
    bool snapshotWaveChoices(const juce::File& file) const { return wave.snapshot(file); }
    bool snapshotContextMenu(const juce::File& file) const { return keyboard.snapshotContextMenu(file); }
    bool focusNative() const { return keyboard.focus() || graph.focus(); }

    void layout(int width, int height) {
        bounds_ = {0, 0, static_cast<float>(width), static_cast<float>(height)};
        const float w = std::min(width - 16, 724);
        keyboard.layout({8, 8, std::min(w, 631.0f), 78});
        instrumentFrame = {8, 87, w, 53};
        msb.place(15, 107, 31, 49);
        lsb.place(104, 107, 31, 49);
        patch.place(194, 107, 38, 49);
        drums.setBounds(288, 107, 75, 21);
        stop.setBounds(w - 60, 107, 60, 21);
        regionFrame = {8, 141, w, 101};
        wave.setBounds(59, 159, 186, 21);
        waveEdit.setBounds(251, 159, 46, 21);
        root.place(311, 159, 31, 61);
        condition.setBounds(485, 159, w - 493, 21);
        lowKey.place(15, 186, 83, 60);
        highKey.place(172, 186, 22, 60);
        lowVelocity.place(257, 186, 96, 57);
        highVelocity.place(425, 186, 22, 57);
        overlap.setBounds(15, 212, 156, 21);
        useInstrument.setBounds(179, 212, 173, 21);
        group.place(365, 212, 67, 70);
        articulationFrame = {8, 243, w, 268};
        volume.setBounds(20, 263, 68, 21);
        float x = 97;
        for (auto& tab : articulationTabs) {
            tab.setBounds(x, 263, 68, 21);
            x += 77;
        }
        dls1.setBounds(x + 15, 263, 135, 21);
        attack.place(24, 333, 72, 52);
        decay.place(24, 388, 72, 52);
        sustain.place(24, 415, 72, 52);
        release.place(24, 442, 72, 52);
        graph.layout({258, 295, std::min(402.0f, w - 258), 102});
        details.setBounds(20, 478, 112, 23);
    }

    void present(void* host, Rect clip) {
        if (!host || clip.empty()) {
            host_ = nullptr;
            keyboard.present(nullptr, {});
            graph.present(nullptr, {});
            wave.present(nullptr, {});
            for (auto* field : fields_) field->present(nullptr, {});
            buttonInput_.detach();
            surface_.detach();
            return;
        }
        host_ = host;
        clip_ = clip;
        surface_.attach(host, bounds_);
        surface_.setContentClip(clip_);
        keyboard.present(host, clip_);
        graph.present(host, clip_);
        wave.present(host, clip_);
        for (auto* field : fields_) field->present(host, clip_);
        std::array<Buttons::Placement, 11> buttons{};
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            const auto& item = buttonAt(index);
            const auto rect = item.bounds();
            buttons[index] = {rect, rect.intersect(clip_), item.isEnabled()};
            if (index >= actionButtons_.size()) buttonInput_.setChecked(index, checks_[index - actionButtons_.size()]->checked);
        }
        buttonInput_.attachInView(host, buttons);
        const auto keyView = [&](std::size_t index) -> void* {
            if (!buttons[index].enabled || buttons[index].clip.empty()) return nullptr;
            return buttonInput_.nativeButton(index);
        };
        std::vector<void*> order{keyboard.keyView(), msb.keyView(), lsb.keyView(), patch.keyView(),
            keyView(7), keyView(2), wave.inputView(), keyView(1), root.keyView(), lowKey.keyView(), highKey.keyView(),
            lowVelocity.keyView(), highVelocity.keyView(), keyView(8), group.keyView(), graph.keyView(),
            attack.keyView(), decay.keyView(), sustain.keyView(), release.keyView(), keyView(0)};
        std::erase(order, nullptr);
        desktop::NativeAppKitWindow::connectKeyViews(order);
        std::array<Buttons::Label, 15> labels;
        std::array<std::string, 15> captions;
        const auto putLabel = [&](const Label& label, std::size_t index) {
            captions[index] = label.text.toStdString();
            labels[index] = {label.bounds.intersect(clip_), captions[index]};
        };
        putLabel(condition, 0);
        putLabel(volume, 1);
        for (std::size_t index = 0; index < fields_.size(); ++index) putLabel(fields_[index]->label, index + 2);
        buttonInput_.setLabels(host, labels);
        surface_.invalidate(bounds_);
    }

    void refresh() {
        if (owner.instrument_ >= owner.view_.instruments.size()) return;
        const auto& current = owner.view_.instruments[owner.instrument_];
        const auto& instrument = dm::dlsInstrumentAt(owner.document->root(), owner.instrument_);
        msb.show((current.bank >> 8) & 127u);
        lsb.show(current.bank & 127u);
        patch.show(current.program);
        drums.checked = (current.bank & 0x80000000u) != 0;
        selected = nullptr;
        for (const auto& region : owner.view_.regions)
            if (region.instrument == owner.instrument_ && owner.region_ && region.index == *owner.region_) selected = &region;
        const auto* region = selected ? &dm::dlsRegionAt(owner.document->root(), owner.instrument_, selected->index) : nullptr;
        wave.clear(juce::dontSendNotification);
        for (std::size_t index = 0; index < owner.view_.waves.size(); ++index) {
            const auto& name = owner.view_.waves[index].name;
            wave.addItem(name.empty() ? "Wave " + juce::String(index + 1) : juce::String(name), static_cast<int>(index + 1));
        }
        if (selected) {
            wave.setSelectedId(static_cast<int>(selected->wave + 1), juce::dontSendNotification);
            root.show(noteName(selected->unityNote));
            lowKey.show(noteName(selected->keyLow));
            highKey.show(noteName(selected->keyHigh));
            lowVelocity.show(selected->velocityLow);
            highVelocity.show(selected->velocityHigh);
            group.show(selected->keyGroup ? juce::String(selected->keyGroup) : juce::String("No Group"));
        } else {
            for (auto* field : {&root, &lowKey, &highKey, &lowVelocity, &highVelocity, &group}) field->show(juce::String{});
        }
        condition.text = region && region->find("cdl ") ? "Conditional" : "<None>";
        useInstrument.checked = region && !hasArticulation(*region);
        overlap.checked = selected && (selected->options & 1u);
        wave.setEnabled(selected != nullptr);
        waveEdit.setEnabled(selected != nullptr);
        overlap.setEnabled(selected != nullptr);
        for (auto* field : {&root, &lowKey, &highKey, &lowVelocity, &highVelocity, &group}) field->setEnabled(selected != nullptr);
        dls1.checked = instrument.find("LIST", "lar2") == nullptr;
        unsigned unsupported = 0;
        envelope = dm::dlsEnvelope(instrument, nullptr, unsupported);
        attack.show(juce::String(envelope.attack, 3));
        decay.show(juce::String(envelope.decay, 3));
        sustain.show(juce::String(envelope.sustain * 100, 1));
        release.show(juce::String(envelope.release, 3));
        if (host_) present(host_, clip_);
    }

private:
    DlsEditor& owner;
    const dm::Region* selected = nullptr;
    producer::music::Envelope envelope;
    Rect instrumentFrame, regionFrame, articulationFrame;
    Rect bounds_, clip_;
    void* host_ = nullptr;
    Keyboard keyboard;
    Graph graph;
    desktop::AppKitEditorChoice wave{11, desktop::AppKitEditorChoice::Placement::adjacent};
    Label condition, volume{TRANS("Volume")};
    Check drums{TRANS("Drums")}, overlap{TRANS("Note Overlap Allowed")},
        useInstrument{TRANS("Use Instrument Articulation")}, dls1{TRANS("DLS1 Articulation")};
    CollectionButton details{TRANS("Details...")}, waveEdit{TRANS("Edit")}, stop{TRANS("Stop")};
    std::array<CollectionButton, 4> articulationTabs{CollectionButton{"Pitch"}, CollectionButton{"Mod LFO"},
        CollectionButton{"Vib LFO"}, CollectionButton{"Filter"}};
    Field msb{"MSB"}, lsb{"LSB"}, patch{TRANS("Patch")}, root{TRANS("Root")}, lowKey{TRANS("Note Range")},
        highKey{TRANS("to"), "Note Range high"}, lowVelocity{TRANS("Velocity Range")},
        highVelocity{TRANS("to"), "Velocity Range high"}, group{TRANS("Key Group")},
        attack{TRANS("Attack")}, decay{TRANS("Decay")}, sustain{TRANS("Sustain (%)")}, release{TRANS("Release")};
    const std::array<Field*, 13> fields_{&msb, &lsb, &patch, &root, &lowKey, &highKey, &lowVelocity, &highVelocity,
        &group, &attack, &decay, &sustain, &release};
    const std::array<CollectionButton*, 7> actionButtons_{&details, &waveEdit, &stop, &articulationTabs[0],
        &articulationTabs[1], &articulationTabs[2], &articulationTabs[3]};
    const std::array<Check*, 4> checks_{&drums, &overlap, &useInstrument, &dls1};
    View surface_{[this](auto& painter) { paint(painter); }, {"DLS Instrument controls unavailable", {}, false,
        "PRODUCER_DLS_INSTRUMENT_PANEL_SURFACE_FAILURE", "DLS Instrument controls", {}, true}};
    Buttons buttonInput_;

    const CollectionButton& buttonAt(std::size_t index) const {
        return index < actionButtons_.size() ? *actionButtons_[index] : *checks_[index - actionButtons_.size()];
    }
    std::array<std::string, 11> buttonCaptions() const {
        std::array<std::string, 11> captions;
        for (std::size_t index = 0; index < captions.size(); ++index) captions[index] = buttonAt(index).caption.toStdString();
        return captions;
    }
    void activate(std::size_t index) {
        const auto& button = buttonAt(index);
        const auto action = button.onClick;
        if (!button.isEnabled() || !action) return;
        if (index >= actionButtons_.size()) {
            auto& check = *checks_[index - actionButtons_.size()];
            check.checked = !check.checked;
        }
        action();
    }

    void paint(Painter& painter) const {
        using desktop::sequence::Font;
        using desktop::sequence::TextAlignment;
        painter.fill(bounds_, 0xffececec);
        desktop::paintPropertyFrame(painter, instrumentFrame, TRANS("Instrument").toRawUTF8());
        desktop::paintPropertyFrame(painter, regionFrame, TRANS("Region").toRawUTF8());
        desktop::paintPropertyFrame(painter, articulationFrame, TRANS("Instrument Articulation").toRawUTF8());
        painter.text({15, 159, 42, 21}, "Wave", Font::caption, 11, 0xff000000);
        painter.text({426, 159, 56, 21}, "Condition", Font::caption, 11, 0xff000000);
        painter.text({96, 307, 58, 18}, "seconds", Font::caption, 11, 0xff000000);
        condition.paint(painter);
        volume.paint(painter, TextAlignment::centre);
        for (const auto* field : fields_) field->label.paint(painter);
        for (std::size_t index = 0; index < actionButtons_.size(); ++index) {
            const auto& model = *actionButtons_[index];
            desktop::paintClassicButton(painter, model.bounds(), {model.caption.toStdString(),
                producerJapaneseTextHeight(model.caption, 11, 10), model.isEnabled(), buttonInput_.hovered(index),
                buttonInput_.pressed(index), false, buttonInput_.focused(index), 4, 0.7f});
        }
        for (std::size_t index = 0; index < checks_.size(); ++index) {
            const auto& check = *checks_[index];
            const auto at = actionButtons_.size() + index;
            desktop::paintPropertyCheck(painter, check.bounds(), check.caption.toRawUTF8(),
                producerJapaneseTextHeight(check.caption, 11, 10), check.isEnabled(), check.checked,
                buttonInput_.pressed(at), buttonInput_.focused(at));
        }
    }

    void editBank(){
        owner.change("DLS Instrument",[this](auto& document){
            const auto bank=static_cast<std::uint32_t>((number(msb.text(),0,127)<<8)|number(lsb.text(),0,127))
                |(drums.checked?0x80000000u:0);
            dm::changeDlsInstrument(document,owner.instrument_,bank,static_cast<std::uint32_t>(number(patch.text(),0,127)),
                owner.view_.instruments[owner.instrument_].name);
        });
    }
    void editRegion(const std::function<void(dm::Region&)>& edit){
        if(!selected)return;
        owner.change("DLS Region",[this,&edit](auto& document){
            auto region=*selected;edit(region);
            dm::changeDlsRegion(document,owner.instrument_,region.index,region);
        });
    }
    void bindRegion(Field& field,const std::function<void(dm::Region&,const juce::String&)>& edit){
        field.submit=[this,&field,edit]{editRegion([&](auto& r){edit(r,field.text());});};
    }
    void bindEnvelope(Field& field,double producer::music::Envelope::*member,int limit){
        field.submit=[this,&field,member,limit]{
            const auto isPercent=limit==100;
            const auto displayed=juce::String((envelope.*member)*(isPercent?100:1),isPercent?1:3);
            if(field.text().trim()==displayed){field.show(displayed);return;}
            owner.change("DLS Volume Articulation",[this,&field,member,limit](auto& document){
                auto edited=envelope;
                const auto value=decimal(field.text(),0,limit);
                edited.*member=limit==100?value/100:value;
                dm::setDlsEnvelope(document,owner.instrument_,std::nullopt,edited);
            });
        };
    }
};

class DlsEditor::InstrumentViewportFace final {
    using Scrollbar = desktop::AppKitHorizontalScrollbar;
public:
    explicit InstrumentViewportFace(DlsEditor& owner) : owner_(owner) {}

    void layout(Rect bounds) {
        bounds_ = bounds;
        visible_ = bounds;
        visible_.removeFromBottom(28);
        const int width = static_cast<int>(visible_.width);
        const int height = static_cast<int>(visible_.height);
        const bool narrow = width < minimumWidth;
        const bool needsVertical = height < panelHeight || (narrow && height < panelHeight + thickness);
        contentWidth_ = std::max(minimumWidth, width - (needsVertical ? thickness : 0));
        const bool canShow = width > thickness && height > thickness;
        verticalShown_ = canShow && needsVertical;
        horizontalShown_ = canShow && contentWidth_ > width - (verticalShown_ ? thickness : 0);
        verticalBounds_ = verticalShown_ ? visible_.removeFromRight(thickness) : Rect{};
        horizontalBounds_ = horizontalShown_ ? visible_.removeFromBottom(thickness) : Rect{};
        if (horizontalShown_) verticalBounds_.removeFromBottom(thickness);
        owner_.instrumentPanel_->layout(contentWidth_, panelHeight);
        clampOffset();
    }

    void present(void* host) {
        host_ = host;
        if (!host_) {
            owner_.instrumentPanel_->present(nullptr, {});
            viewport_.detach();
            vertical_.detach();
            horizontal_.detach();
            surface_.detach();
            return;
        }
        surface_.attach(host_, bounds_);
        const Rect content{-static_cast<float>(x_), -static_cast<float>(y_), static_cast<float>(contentWidth_), panelHeight};
        auto* child = viewport_.place(host_, visible_, content);
        owner_.instrumentPanel_->present(child, {static_cast<float>(x_), static_cast<float>(y_), visible_.width, visible_.height});
        if (horizontalShown_) horizontal_.attach(host_, horizontalBounds_, horizontalBounds_, contentWidth_, x_);
        else horizontal_.detach();
        if (verticalShown_) vertical_.attach(host_, verticalBounds_, verticalBounds_, panelHeight, y_);
        else vertical_.detach();
        surface_.invalidate(bounds_);
    }

    void repaintNotice() { surface_.invalidate(owner_.notice_.bounds); }
    bool attached() const { return surface_.attached(); }
    bool scroll(float dx, float dy, bool shift) {
        const auto [x, y] = desktop::viewportWheelOffset(dx, dy, shift, false, horizontalShown_, verticalShown_, 16, 16);
        if (x == 0 && y == 0) return false;
        setOffset(x_ + x, y_ + y);
        return true;
    }

private:
    static constexpr int thickness = 18, minimumWidth = 652, panelHeight = 519;
    DlsEditor& owner_;
    void* host_ = nullptr;
    Rect bounds_, visible_, verticalBounds_, horizontalBounds_;
    int contentWidth_ = minimumWidth, x_ = 0, y_ = 0;
    bool verticalShown_ = false, horizontalShown_ = false;
    desktop::AppKitDocumentViewport viewport_;
    desktop::sequence::View surface_{[this](auto& painter) { paint(painter); },
        {"DLS Instrument viewport unavailable", {}, false, "PRODUCER_DLS_INSTRUMENT_VIEWPORT_SURFACE_FAILURE",
            "DLS Instrument viewport", {}, true}};
    desktop::AppKitVerticalScrollbar vertical_{"DLS Instrument editor vertical scroll",
        [this](double y) { setOffset(x_, juce::roundToInt(y)); }, "DLS Instrument vertical scrollbar"};
    Scrollbar horizontal_{"DLS Instrument editor horizontal scroll",
        [this](double x) { setOffset(juce::roundToInt(x), y_); }, Scrollbar::WheelAxis::horizontal, "DLS Instrument horizontal scrollbar"};

    void clampOffset() {
        x_ = std::clamp(x_, 0, std::max(0, contentWidth_ - static_cast<int>(visible_.width)));
        y_ = std::clamp(y_, 0, std::max(0, panelHeight - static_cast<int>(visible_.height)));
    }
    void setOffset(int x, int y) {
        x_ = x;
        y_ = y;
        clampOffset();
        present(host_);
    }
    void paint(desktop::sequence::Painter& painter) const {
        painter.fill(bounds_, 0xffc0c0c0);
        owner_.notice_.paint(painter);
    }
};
