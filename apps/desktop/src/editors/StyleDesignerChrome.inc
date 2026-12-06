class StyleEditor::ChromeFace final {
public:
    explicit ChromeFace(StyleEditor& editor) : editor_(editor) {
        controls_.setTooltip(settingsButton,"Edit the Style name, tempo and time signature");
        controls_.setPreservesMouseFocus(tempoUp,true);
        controls_.setPreservesMouseFocus(tempoDown,true);
        bandLabelInput_.setAccessible(false);
    }

    void present(void* host) {
        host_ = desktop::NativeAppKitWindow::viewIsShowing(host) ? host : nullptr;
        const auto clip = editor_.bounds_;
        if (host_) {
            surface_.attach(host_,clip);
            surface_.invalidate(clip);
        } else {
            if (editor_.tempo_.attached()) editor_.tempo_.detach(false);
            bandLabelInput_.detach();
            controls_.detach();
            surface_.detach();
        }
        editor_.patterns_->present(host_,clip);
        editor_.motifs_->present(host_,clip);
        editor_.form_.present(host_,{},clip);
        editor_.bands_.present(host_,clip);
        if (!host_) return;

        const auto& tempo = editor_.tempoBounds_;
        if (!tempo.intersect(clip).empty())
            editor_.tempo_.attach(host_,tempo,tempo.intersect(clip),desktop::ClassicTextInput::Host::peer);
        const auto& band = editor_.bandLabelBounds_;
        const auto bandClip = band.intersect(clip).translated({-band.x,-band.y});
        bandLabelInput_.attach(host_,band,bandClip);
        const bool hasBand = editor_.bands_.getSelectedId() > 0;
        const std::array fields{editor_.settingsBounds_,editor_.tempoUpBounds_,editor_.tempoDownBounds_,
                               editor_.defaultBandBounds_,editor_.settingsVisible_?editor_.applyBounds_:seq::Rect{}};
        std::array<desktop::AppKitControlButtons::Placement,buttonCount> placed{};
        for (std::size_t index=0; index<fields.size(); ++index)
            placed[index] = {fields[index],fields[index].intersect(clip),index!=defaultBand||hasBand};
        controls_.attachInView(host_,placed);
        controls_.setChecked(defaultBand,editor_.bands_.getSelectedId()==1);
        const std::array<desktop::AppKitControlButtons::Label,2> labels{{
            {editor_.tempoLabelBounds_.intersect(clip),"Tempo:"},{band.intersect(clip),"Bands:"}
        }};
        controls_.setLabels(host_,labels);

        std::vector<void*> keys;
        const auto append = [&](void* view) {if (view) keys.push_back(view);};
        const auto appendButton = [&](std::size_t index) {
            if (placed[index].enabled && !placed[index].clip.empty()) append(controls_.nativeButton(index));
        };
        appendButton(settingsButton);
        if (editor_.tempo_.attached()) append(editor_.tempo_.accessibilityHandle());
        appendButton(tempoUp);
        appendButton(tempoDown);
        if (editor_.bands_.isEnabled()) append(editor_.bands_.inputView());
        appendButton(defaultBand);
        editor_.form_.appendIndependentKeyViews(keys);
        appendButton(applyButton);
        append(editor_.patterns_->nativeKeyView());
        append(editor_.motifs_->nativeKeyView());
        desktop::NativeAppKitWindow::connectKeyViews(keys);
    }

    bool attached() const { return surface_.attached(); }

private:
    enum ButtonIndex : std::size_t {settingsButton,tempoUp,tempoDown,defaultBand,applyButton,buttonCount};

    void activate(std::size_t index) {
        switch (index) {
            case settingsButton:
                editor_.settingsVisible_ = !editor_.settingsVisible_;
                editor_.layout();
                break;
            case tempoUp: editor_.stepTempo(1); break;
            case tempoDown: editor_.stepTempo(-1); break;
            case defaultBand: editor_.makeDefaultBand(); break;
            case applyButton: editor_.applyStyle(); break;
            default: break;
        }
    }

    void paint(seq::Painter& painter) const {
        painter.fill(editor_.bounds_,0xffeeeeee);
        for (const auto* list : {editor_.patterns_.get(),editor_.motifs_.get()}) {
            const auto box = list->bounds();
            if (box.intersect(painter.dirty()).empty()) continue;
            painter.fill(box.reduced(2),0xffffffff);
            paintStyleInset(painter,box);
        }
        const auto settings = editor_.settingsBounds_;
        if (!settings.intersect(painter.dirty()).empty()) {
            const auto pressed = controls_.pressed(settingsButton);
            desktop::paintClassicButtonFace(painter,settings,{{},11,true,controls_.hovered(settingsButton),pressed});
            const auto shift = pressed?1.0f:0.0f;
            const auto centre = settings.x+std::floor(settings.width/2);
            const auto meter = editor_.view_.settings.meter;
            const auto caption = juce::String(meter.beats)+"/"+juce::String(meter.denominator);
            painter.text({settings.x+10+shift,settings.y+shift,centre-settings.x-10,settings.height},
                         caption.toRawUTF8(),seq::Font::caption,11,0xff000000);
            desktop::paintBeatDivision(painter,{centre+5+shift,settings.y+1+shift,settings.right()-centre-7,settings.height-2},
                {static_cast<int>(meter.grids),static_cast<int>(meter.denominator)},0xff000000,11);
            painter.fill({centre-1+shift,settings.y+6+shift,1,settings.height-12},0xff999999);
        }
        painter.text(editor_.tempoLabelBounds_,"Tempo:",seq::Font::caption,11,0xff000000);
        painter.text(editor_.bandLabelBounds_,"Bands:",seq::Font::caption,11,0xff000000);
        auto tempo = editor_.tempoBounds_;
        tempo.width = styleTempoWidth;
        painter.fill(tempo,0xffffffff);
        paintStyleInset(painter,tempo);
        desktop::paintPropertySpin(painter,editor_.tempoUpBounds_,true,true,controls_.pressed(tempoUp));
        desktop::paintPropertySpin(painter,editor_.tempoDownBounds_,false,true,controls_.pressed(tempoDown));
        const auto selectedBand = editor_.bands_.getSelectedId();
        desktop::paintPropertyCheck(painter,editor_.defaultBandBounds_,"Default",12,selectedBand>0,selectedBand==1,
            controls_.pressed(defaultBand),controls_.focused(defaultBand),false,true);
        if (editor_.settingsVisible_)
            desktop::paintClassicButton(painter,editor_.applyBounds_,{"Apply Style",12,true,controls_.hovered(applyButton),
                controls_.pressed(applyButton),false,controls_.focused(applyButton),4,0.7f});
    }

    StyleEditor& editor_;
    void* host_ = nullptr;
    seq::View surface_{[this](auto& painter) {paint(painter);},{"Style Designer unavailable",{},false,
        "PRODUCER_STYLE_DESIGNER_SURFACE_FAILURE","Style Designer controls",std::nullopt,true}};
    desktop::AppKitControlButtons controls_{std::array<std::string,buttonCount>{
        "Style Settings","Increase Style Tempo","Decrease Style Tempo","Default Style Band","Apply Style"
    },[this](std::size_t index) {activate(index);},[this](std::size_t) {surface_.invalidate(editor_.bounds_);},
        true,defaultBand,true};
    desktop::AppKitEditorPointer bandLabelInput_{"Style Bands","",{
        .press=[](auto event){return event.contextMenu;},
        .drag={},
        .release=[this](auto event) {
            if (event.contextMenu&&!event.dragged) editor_.showBandActions({event.screen.x,event.screen.y,1,1});
        },
        .cancel={},.scroll={}
    }};
};
