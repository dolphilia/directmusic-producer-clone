class ChordMapEditor::RulerFace final {
public:
    explicit RulerFace(const ChordMapEditor& editor) : editor_(editor) {}

    void present(void* host) {
        if (!host || editor_.detailsVisible_ || editor_.pathRuler_.empty()) {
            view_.detach();
            return;
        }
        const auto& palette = editor_.paletteHeading_;
        const seq::Rect frame{palette.x,palette.y,editor_.pathRuler_.right()-palette.x,palette.height+paletteLead};
        view_.attach(host,frame);
        view_.invalidate({0,0,frame.width,frame.height});
    }

private:
    void paint(seq::Painter& painter) const {
        const seq::Point offset{-editor_.paletteHeading_.x,-editor_.paletteHeading_.y};
        const auto palette = editor_.paletteHeading_.translated(offset);
        painter.fill({palette.x,palette.y,palette.width,palette.height+paletteLead},0xffdfdcf5);
        painter.outline(palette,0xff000000);
        painter.text({palette.x+2,palette.y,palette.width-4,16},"4/4",seq::Font::captionBold,12,0xff000000);
        const auto ruler = editor_.pathRuler_.translated(offset);
        const auto left = editor_.graphViewport_->getViewPositionX();
        painter.clip(ruler,[&] {
            painter.verticalGradient(ruler,0xffbdbdbd,0xffffffff);
            for (int beat=left/beatWidth;;++beat) {
                const auto x = ruler.x+beat*beatWidth-left;
                if (x >= ruler.right()) break;
                const bool bar = beat%beatsPerBar==0;
                painter.fill({x,ruler.y,1,ruler.height},bar?0xff000000:0xff6b7198);
                if (bar) painter.text({x+2,ruler.bottom()-16,beatWidth,15},std::to_string(beat/beatsPerBar+1),
                                      seq::Font::captionBold,12,0xff000000);
            }
            if (const auto cursor = editor_.graph_->cursor())
                painter.fill({ruler.x+cursor->x-left,ruler.y,1,ruler.height},0xffb10000);
            painter.outline(ruler,0xff000000);
        });
    }

    const ChordMapEditor& editor_;
    seq::View view_{[this](auto& painter){paint(painter);},{"ChordMap ruler unavailable",{},false,
        "PRODUCER_CHORD_MAP_RULER_SURFACE_FAILURE","ChordMap ruler"}};
};

class ChordMapEditor::ChromeFace final {
public:
    explicit ChromeFace(ChordMapEditor& editor) : editor_(editor) {}

    void present(void* host) {
        host_ = desktop::NativeAppKitWindow::viewIsShowing(host) ? host : nullptr;
        if (host_) {
            view_.attach(host_,editor_.bounds_);
            view_.invalidate(editor_.bounds_);
        } else view_.detach();
        const auto pathHost = !editor_.detailsVisible_ ? host_ : nullptr;
        const auto detailHost = editor_.detailsVisible_ ? host_ : nullptr;
        editor_.rulerFace_->present(pathHost);
        editor_.signpostTable_->present(pathHost,editor_.signpostFrame_,editor_.bounds_);
        editor_.pathPalette_->present(pathHost,{},editor_.bounds_);
        editor_.form_.present(detailHost,{},editor_.bounds_);
        for (auto* choice : choices()) choice->present(detailHost,editor_.bounds_);
        editor_.placeHarmonyKeyboards();
        editor_.graphViewport_->present(host_,{},editor_.bounds_);
        editor_.graph_->present(host_,{},editor_.bounds_);
        if (pathHost) {
            divider_.attach(pathHost,editor_.dividerFrame_);
            divider_.setPaneWidth(juce::roundToInt(editor_.signpostFrame_.width),minSignpostWidth,maximumSignpostWidth(),true);
        } else {
            divider_.detach();
            drag_.reset();
            dividerHighlighted_=false;
        }
        presentButtons(detailHost);
        connectDetailsKeyViews();
    }

    void connectDetailsKeyViews() {
        if (!host_ || !editor_.detailsVisible_) return;
        std::vector<void*> keyViews;
        const auto add = [&](void* view){if (view) keyViews.push_back(view);};
        const auto buttons = detailsButtons();
        const auto addButton = [&](std::size_t index) {
            if (buttons[index]->isVisible() && buttons[index]->isEnabled()) add(controls_.nativeButton(index));
        };
        add(editor_.palette_.inputView());
        addButton(0);
        editor_.graph_->appendDetailsKeyViews(keyViews);
        for (const auto* choice : {&editor_.node_,&editor_.page_,&editor_.record_,&editor_.destination_,
                                  &editor_.layer_,&editor_.cadence_})
            if (choice->isEnabled()) add(choice->inputView());
        if (editor_.chordKeys_.isEnabled()) add(editor_.chordKeys_.independentInputView());
        if (editor_.scaleKeys_.isEnabled()) add(editor_.scaleKeys_.independentInputView());
        editor_.form_.appendIndependentKeyViews(keyViews);
        for (std::size_t index=1; index<buttons.size(); ++index) addButton(index);
        desktop::NativeAppKitWindow::connectKeyViews(keyViews);
    }

private:
    std::array<DetailsButton*,6> detailsButtons() const {
        return {&editor_.addNode_,&editor_.apply_,&editor_.add_,&editor_.remove_,&editor_.addCadence_,&editor_.removeCadence_};
    }
    std::array<desktop::AppKitEditorChoice*,7> choices() const {
        return {&editor_.palette_,&editor_.node_,&editor_.page_,&editor_.record_,&editor_.layer_,
                &editor_.destination_,&editor_.cadence_};
    }
    std::array<DetailsLabel*,3> detailsLabels() const {
        return {&editor_.status_,&editor_.chordKeysLabel_,&editor_.scaleKeysLabel_};
    }

    void presentButtons(void* host) {
        if (!host) {
            controls_.detach();
            return;
        }
        std::array<desktop::AppKitControlButtons::Placement,6> placements{};
        const auto buttons = detailsButtons();
        for (std::size_t i=0; i<buttons.size(); ++i) {
            const auto& button = *buttons[i];
            if (!button.isVisible()) continue;
            controls_.setTitle(i,button.getButtonText().toStdString());
            placements[i] = {button.bounds,button.bounds.intersect(editor_.bounds_),button.isEnabled()};
        }
        controls_.attachInView(host,placements);
        const auto labels = detailsLabels();
        std::array<std::string,3> texts;
        std::array<desktop::AppKitControlButtons::Label,3> captions{};
        for (std::size_t i=0; i<labels.size(); ++i) {
            const auto& label = *labels[i];
            if (!label.isVisible()) continue;
            texts[i] = label.text.toStdString();
            captions[i] = {label.bounds.intersect(editor_.bounds_),texts[i]};
        }
        controls_.setLabels(host,captions);
    }

    void paint(seq::Painter& painter) const {
        painter.fill(editor_.bounds_,0xffc0c0c0);
        if (!editor_.detailsVisible_) {
            const auto bounds = editor_.signpostFrame_;
            painter.fill(bounds,signpostBackground);
            painter.outline(bounds,0xffdddddd);
            painter.outline(bounds.reduced(1),0xffdddddd);
            desktop::DesignerControls::paintDivider(painter,editor_.dividerFrame_,dividerHighlighted_);
            return;
        }
        const auto buttons = detailsButtons();
        for (std::size_t i=0; i<buttons.size(); ++i) {
            const auto& button = *buttons[i];
            if (!button.isVisible() || button.bounds.intersect(painter.dirty()).empty()) continue;
            const auto& label = button.getButtonText();
            desktop::paintClassicButton(painter,button.bounds,{label.toStdString(),producerActionTextHeight(label),
                button.isEnabled(),controls_.hovered(i),controls_.pressed(i),false,controls_.focused(i),4,0.7f});
        }
        for (const auto* label : detailsLabels()) {
            if (!label->isVisible()) continue;
            auto box = label->bounds.reduced(1);
            box.x += 4;
            box.width -= 8;
            if (box.intersect(painter.dirty()).empty()) continue;
            const auto height = juce::LocalisedStrings::getCurrentMappings()
                ? producerJapaneseTextHeight(label->text,12,11) : 12;
            painter.text(box,label->text.toRawUTF8(),seq::Font::caption,height,0xff000000);
        }
    }

    struct Drag { float origin; int width; std::optional<double> previousRatio; };

    int maximumSignpostWidth() const {
        const auto space = editor_.bounds_.reduced(pathMargin).width;
        return std::max(minSignpostWidth,juce::roundToInt(space)-minPathWidth-pathDividerWidth);
    }

    void resizePane(int requested) {
        const auto space = editor_.bounds_.reduced(pathMargin).width;
        if (space <= pathDividerWidth) return;
        const auto width = std::clamp(requested,minSignpostWidth,maximumSignpostWidth());
        if (width == juce::roundToInt(editor_.signpostFrame_.width)) return;
        editor_.signpostRatio_ = width/static_cast<double>(space-pathDividerWidth);
        editor_.layout();
    }

    void moveDivider(float x) {
        if (drag_) resizePane(drag_->width - juce::roundToInt(x-drag_->origin));
    }

    ChordMapEditor& editor_;
    void* host_ = nullptr;
    bool dividerHighlighted_ = false;
    std::optional<Drag> drag_;
    seq::View view_{[this](auto& painter){paint(painter);},{"ChordMap controls unavailable",{},false,
        "PRODUCER_CHORD_MAP_CHROME_SURFACE_FAILURE","ChordMap document controls",std::nullopt,true}};
    desktop::AppKitControlButtons controls_{std::array<std::string,6>{},[this](std::size_t index) {
        const auto& button = *detailsButtons()[index];
        if (button.isEnabled() && button.isVisible() && desktop::NativeAppKitWindow::viewIsShowing(host_))
            if (const auto action=button.onClick) action();
    },[this](std::size_t index) {view_.invalidate(detailsButtons()[index]->bounds);},true,std::nullopt,true};
    desktop::AppKitPaneControl divider_{desktop::AppKitPaneControl::Kind::editorDivider,{
        .begin = [this](auto point) {
            drag_ = Drag{point.x,juce::roundToInt(editor_.signpostFrame_.width),editor_.signpostRatio_};
        },
        .move = [this](auto point) {moveDivider(point.x);},
        .end = [this](auto point) {moveDivider(point.x);drag_.reset();},
        .cancel = [this] {
            const auto drag = std::exchange(drag_,{});
            if (!drag) return false;
            divider_.finishTracking();
            editor_.signpostRatio_ = drag->previousRatio;
            editor_.layout();
            return true;
        },
        .resize = [this](int width){resizePane(width);},
        .highlight = [this](bool active){dividerHighlighted_=active;view_.invalidate(editor_.dividerFrame_);}
    },"Signpost table width"};
};
