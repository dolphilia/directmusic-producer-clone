#include "TransportOptions.h"
#include "DrumKeyNames.h"
#include "ProducerLook.h"
#include "ReskiaRaster.h"

#include <charconv>
#include <cmath>
#include <limits>

namespace desktop {
namespace {
namespace engine=producer::engine;
constexpr auto notify=juce::dontSendNotification;

class TransportLabel final : public juce::Label {
public:
    using Label::Label;

private:
    void paint(juce::Graphics& output) override {
        paintClassicControl(output, getLocalBounds(), "Transport options labels", [this](juce::Graphics& g) {
            juce::Label::paint(g);
        });
    }
};

class TransportDialogWindow : public juce::DialogWindow {
protected:
    using DialogWindow::DialogWindow;

private:
    void paint(juce::Graphics& output) override {
        paintClassicControl(output, getLocalBounds(), "Transport options dialog background", [this](juce::Graphics& g) {
            juce::DialogWindow::paint(g);
        });
    }
};

class TransitionForm final : public juce::Component {
public:
    TransitionForm(TransitionOptions options,const juce::StringArray& bridges,int bridgeId) {
        setSize(459,305);
        for(auto* frame:{&boundaryFrame,&alignFrame,&segmentFrame,&patternFrame}){
            frame->setInterceptsMouseClicks(false,false);
            addAndMakeVisible(*frame);
        }
        for(auto* child:std::initializer_list<juce::Component*>{&marker,&useDefault,&boundary,&alignMessage,
                &markerFallback,&bridge,&pattern,&customLabel,&custom,&customUp,&customDown,&modulate,&toNothing,&longPattern,
                &ok,&cancel})addAndMakeVisible(*child);
        for(auto* label:{&alignMessage,&customLabel,&markerFallback}){
            label->setFont(juce::FontOptions(11.0f));
            label->setColour(juce::Label::textColourId,juce::Colours::grey);
            label->setBorderSize({});
        }
        marker.setToggleState(options.marker,notify);
        marker.onClick=[this]{updateEnabled();};
        useDefault.setToggleState(options.useDefault,notify);
        useDefault.onClick=[this]{updateEnabled();};
        boundary.setTitle(TRANS("Performance Boundary"));
        int id=1;
        for(const auto* label:{"Immediate","Grid","Beat","Barline","Align to Beat","Align to Barline",
                               "Align to Segment","End of Segment","End of Segment Queue"})
            boundary.addItem(TRANS(label),id++);
        boundary.setSelectedId(static_cast<int>(options.boundary)+1,notify);
        boundary.onChange=[this]{updateEnabled();};
        setupRadios(align,1);
        setupRadios(cut,2);
        setupRadios(timing,3);
        setupRadios(patternLength,4);
        setupRadios(additional,5);
        const auto entry=std::find(validStarts.begin(),validStarts.end(),options.validStart);
        align[entry==validStarts.end()?0:static_cast<std::size_t>(entry-validStarts.begin())].setToggleState(true,notify);
        const auto cutoff=std::find(cuts.begin(),cuts.end(),options.cut);
        cut[cutoff==cuts.end()?2:static_cast<std::size_t>(cutoff-cuts.begin())].setToggleState(true,notify);
        timing[options.prepare?1:0].setToggleState(true,notify);
        bridge.setTitle(TRANS("Transition Segment"));
        bridge.addItem(TRANS("None"),1);
        bridge.addItemList(bridges,2);
        bridge.setSelectedId(bridgeId,notify);
        pattern.setTitle(TRANS("Transition Pattern"));
        pattern.addItem(TRANS("None"),1);
        pattern.setSelectedId(1,notify);
        custom.setTitle("Custom");
        custom.setFont(juce::FontOptions(11.0f));
        custom.setText("100",false);
        custom.setColour(juce::TextEditor::backgroundColourId,juce::Colour(0xffeeeeee));
        custom.setColour(juce::TextEditor::textColourId,juce::Colour(0xff404040));
        customUp.setTitle("Increase Custom");
        customDown.setTitle("Decrease Custom");
        for(auto* control:std::initializer_list<juce::Component*>{&custom,&customUp,&customDown,&modulate,&toNothing,&longPattern})
            control->setEnabled(false);
        for(auto& choice:patternLength)choice.setEnabled(false);
        for(auto& choice:additional)choice.setEnabled(false);
        ok.isDefault=[this]{return !cancel.hasKeyboardFocus(false);};
        cancel.isDefault=[this]{return cancel.hasKeyboardFocus(false);};
        updateEnabled();
    }

    TransitionOptions value() const {
        TransitionOptions options;
        options.useDefault=useDefault.getToggleState();
        options.marker=marker.getToggleState();
        options.boundary=boundaryChoice();
        options.validStart=validStarts[selected(align)];
        options.cut=cuts[selected(cut)];
        options.prepare=timing[1].getToggleState();
        return options;
    }
    int bridgeId() const {
        return !useDefault.getToggleState()&&TransitionOptions::isAligned(boundaryChoice())?1:bridge.getSelectedId();
    }

    ProducerDialogButton ok{"OK"},cancel{TRANS("Cancel")};

private:
    static constexpr std::array validStarts{engine::ValidStart::tick,engine::ValidStart::grid,
        engine::ValidStart::beat,engine::ValidStart::measure};
    static constexpr std::array cuts{engine::LaunchInvalidation::preserve,engine::LaunchInvalidation::cutPrimary,
        engine::LaunchInvalidation::cutAll};
    ProducerGroupFrame boundaryFrame{TRANS("Performance Boundary")},alignFrame{TRANS("Align Options")},
        segmentFrame{TRANS("Transition Segment")},patternFrame{TRANS("Transition Pattern")};
    ProducerCheckBox marker{TRANS("Transition at next marker")},useDefault{TRANS("Use Segment's Default")},
        modulate{TRANS("Modulate")},toNothing{TRANS("Transition to Nothing")},longPattern{TRANS("Long")};
    ProducerClassicComboBox boundary,bridge,pattern;
    TransportLabel markerFallback{"",TRANS("If no markers, transition:")},
        alignMessage{"",TRANS("If no enter switchpoints\n(destination), switch:")},customLabel{"",TRANS("Custom:")};
    ProducerInsetTextEditor custom;
    ProducerSpinButton customUp{true},customDown{false};
    std::array<ProducerRadioButton,4> align{ProducerRadioButton(TRANS("at any Time")),ProducerRadioButton(TRANS("on any Grid")),
        ProducerRadioButton(TRANS("on any Beat")),ProducerRadioButton(TRANS("on any Barline"))};
    std::array<ProducerRadioButton,3> cut{ProducerRadioButton(TRANS("Don't Cut Off")),ProducerRadioButton(TRANS("Don't Cut Off Secondary Segments")),
        ProducerRadioButton(TRANS("Cut Off (Regenerate 2ndary Segs)"))};
    std::array<ProducerRadioButton,2> timing{ProducerRadioButton(TRANS("Quick Response")),ProducerRadioButton(TRANS("After Prepare Time"))},
        patternLength{ProducerRadioButton(TRANS("Play Entire Pattern")),ProducerRadioButton(TRANS("Play 1 Bar of Pattern"))},
        additional{ProducerRadioButton(TRANS("Play Entire Additional Pattern")),ProducerRadioButton(TRANS("Play 1 Bar of Additional Pattern"))};

    void setupRadios(auto& controls,int group) {
        for(std::size_t index=0;index<controls.size();++index){
            auto& control=controls[index];
            control.setRadioGroupId(group,notify);
            control.moveSelection=[&controls,index](int delta){
                const int count=static_cast<int>(controls.size());
                auto& next=controls[static_cast<std::size_t>((static_cast<int>(index)+delta+count)%count)];
                next.setToggleState(true,notify);
                next.grabKeyboardFocus();
            };
            addAndMakeVisible(control);
        }
    }
    static std::size_t selected(const auto& controls) {
        const auto choice=std::find_if(controls.begin(),controls.end(),[](const auto& control){return control.getToggleState();});
        return choice==controls.end()?0:static_cast<std::size_t>(choice-controls.begin());
    }
    TransitionOptions::Boundary boundaryChoice() const {
        return static_cast<TransitionOptions::Boundary>(boundary.getSelectedId()-1);
    }
    void updateEnabled() {
        const bool explicitBoundary=!useDefault.getToggleState();
        const bool aligned=explicitBoundary&&TransitionOptions::isAligned(boundaryChoice());
        if(aligned)marker.setToggleState(false,notify);
        marker.setEnabled(!aligned);
        markerFallback.setVisible(marker.getToggleState());
        markerFallback.setColour(juce::Label::textColourId,juce::Colours::black);
        bridge.setEnabled(!aligned);
        pattern.setEnabled(!aligned);
        boundary.setEnabled(explicitBoundary);
        alignMessage.setColour(juce::Label::textColourId,aligned?juce::Colours::black:juce::Colours::grey);
        for(auto& control:align)control.setEnabled(aligned);
        for(auto& control:cut)control.setEnabled(explicitBoundary);
        for(auto& control:timing)control.setEnabled(explicitBoundary);
    }
    void resized() override {
        boundaryFrame.setBounds(13,0,197,96);
        marker.setBounds(17,17,187,17);
        markerFallback.setBounds(17,33,185,14);
        useDefault.setBounds(17,47,187,17);
        boundary.setBounds(22,68,178,18);
        alignFrame.setBounds(17,97,195,109);
        alignMessage.setBounds(27,109,176,28);
        placeRadios(align,38,140,168);
        placeRadios(cut,11,212,209);
        placeRadios(timing,11,263,197);
        segmentFrame.setBounds(230,9,214,48);
        bridge.setBounds(243,28,189,19);
        patternFrame.setBounds(230,66,214,196);
        pattern.setBounds(243,85,189,19);
        customLabel.setBounds(330,110,47,19);
        custom.setBounds(377,110,42,19);
        customUp.setBounds(419,110,13,10);
        customDown.setBounds(419,120,13,9);
        placeRadios(patternLength,242,135,194);
        modulate.setBounds(239,170,192,17);
        toNothing.setBounds(239,188,192,17);
        longPattern.setBounds(239,208,192,17);
        placeRadios(additional,244,225,195);
        ok.setBounds(213,273,88,21);
        cancel.setBounds(358,273,88,21);
    }
    static void placeRadios(auto& controls,int x,int y,int width) {
        for(auto& control:controls){
            control.setBounds(x,y,width,15);
            y+=15;
        }
    }
};

class TransitionDialog final : public TransportDialogWindow {
public:
    TransitionDialog(juce::Component& owner,const TransitionOptions& options,const juce::StringArray& bridges,int bridgeId)
        : TransportDialogWindow(TRANS("Transition Options"),juce::Colour(0xffefefef),false,false),form(options,bridges,bridgeId) {
        setAssociatedComponent(&owner);
        setUsingNativeTitleBar(true);
        setContentNonOwned(&form,true);
        centreAroundComponent(&owner,getWidth(),getHeight());
        form.ok.onClick=[this]{exitModalState(1);};
        form.cancel.onClick=[this]{closeButtonPressed();};
        desktop::addAppOwnedWindowToDesktop(*this, "Transition options");
    }
    ~TransitionDialog() override {clearContentComponent();}
    TransitionOptions value() const {return form.value();}
    int bridgeId() const {return form.bridgeId();}
    void focusDefault() {form.ok.grabKeyboardFocus();}

private:
    void closeButtonPressed() override {exitModalState(0);}
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::escapeKey){closeButtonPressed();return true;}
        if(key==juce::KeyPress::returnKey){exitModalState(form.cancel.hasKeyboardFocus(false)?0:1);return true;}
        return DialogWindow::keyPressed(key);
    }
    TransitionForm form;
};

class MidiExportStartDialog final : public juce::DialogWindow {
public:
    MidiExportStartDialog(juce::Component& owner,bool leadIn)
        : DialogWindow("Set MIDI Export Start Time",juce::Colour(0xffefefef),false,false) {
        setAssociatedComponent(&owner);
        setUsingNativeTitleBar(true);
        for(auto* choice:{&leadIn_,&barOne_}){
            form_.addAndMakeVisible(*choice);
            choice->setRadioGroupId(1,notify);
        }
        leadIn_.moveSelection=[this](int){select(barOne_);};
        barOne_.moveSelection=[this](int){select(leadIn_);};
        (leadIn?leadIn_:barOne_).setToggleState(true,notify);
        form_.addAndMakeVisible(ok_);
        form_.addAndMakeVisible(cancel_);
        ok_.isDefault=[this]{return !cancel_.hasKeyboardFocus(false);};
        cancel_.isDefault=[this]{return cancel_.hasKeyboardFocus(false);};
        ok_.onClick=[this]{exitModalState(1);};
        cancel_.onClick=[this]{closeButtonPressed();};
        leadIn_.setBounds(18,11,182,21);
        barOne_.setBounds(18,32,182,21);
        ok_.setBounds(216,9,88,21);
        cancel_.setBounds(216,37,88,21);
        form_.setSize(312,71);
        setContentNonOwned(&form_,true);
        centreAroundComponent(&owner,getWidth(),getHeight());
        desktop::addAppOwnedWindowToDesktop(*this, "MIDI export start");
    }
    ~MidiExportStartDialog() override {clearContentComponent();}
    bool leadIn() const {return leadIn_.getToggleState();}
    void focusDefault() {ok_.grabKeyboardFocus();}

private:
    void closeButtonPressed() override {exitModalState(0);}
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::escapeKey){closeButtonPressed();return true;}
        if(key==juce::KeyPress::returnKey){exitModalState(cancel_.hasKeyboardFocus(false)?0:1);return true;}
        return DialogWindow::keyPressed(key);
    }
    static void select(ProducerRadioButton& choice) {
        choice.setToggleState(true,notify);
        choice.grabKeyboardFocus();
    }
    juce::Component form_;
    ProducerRadioButton leadIn_{"Save lead-in measure"},barOne_{"Start at bar 1"};
    ProducerDialogButton ok_{"OK"},cancel_{"Cancel"};
};

int integer(const juce::String& field,const juce::String& text,int minimum,int maximum){
    const auto value=text.trim().toStdString();
    int result=0;
    const auto [end,ec]=std::from_chars(value.data(),value.data()+value.size(),result);
    if(ec!=std::errc{}||end!=value.data()+value.size()||result<minimum||result>maximum)
        throw std::runtime_error((field+" must be between "+juce::String(minimum)+" and "+juce::String(maximum)+".").toStdString());
    return result;
}

class TransportNumberField final : public juce::Component {
public:
    TransportNumberField(const juce::String& name, int value, int minimum, int maximum)
        : TransportNumberField(name, juce::String(value), minimum, maximum, false) {}
    TransportNumberField(const juce::String& name, const juce::String& value, int minimum, int maximum, bool fractional)
        : minimum_(minimum), maximum_(maximum) {
        field_.setTitle(name);
        field_.setFont(juce::FontOptions(11.0f));
        field_.setColour(juce::TextEditor::textColourId, juce::Colours::black);
        field_.setColour(juce::TextEditor::backgroundColourId, juce::Colours::white);
        field_.setColour(juce::TextEditor::highlightColourId, juce::Colour(0xff0066b8));
        field_.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
        field_.setBorder({1, 1, 1, 1});
        field_.setIndents(2, 1);
        field_.setInputRestrictions(fractional ? 12 : 6, fractional ? "0123456789.-" : "0123456789");
        field_.setEscapeAndReturnKeysConsumed(false);
        field_.setSelectAllWhenFocused(true);
        field_.setText(value, false);
        addAndMakeVisible(field_);
        for (auto* button : {&up_, &down_}) {
            const int step = button == &up_ ? 1 : -1;
            button->setTitle(button->getName() + " " + name);
            button->setWantsKeyboardFocus(false);
            button->setRepeatSpeed(450, 90);
            button->onClick = [this, step, fractional] {
                if (fractional) {
                    const auto next = std::clamp(field_.getText().getDoubleValue() + step, double(minimum_), double(maximum_));
                    field_.setText(juce::String(next, 6).trimCharactersAtEnd("0").trimCharactersAtEnd("."));
                } else {
                    field_.setText(juce::String(std::clamp(field_.getText().getIntValue() + step, minimum_, maximum_)));
                }
            };
            addAndMakeVisible(*button);
        }
    }
    int value() const { return integer(field_.getTitle(), field_.getText(), minimum_, maximum_); }
    juce::String text() const { return field_.getText(); }
    void focusValue() { field_.grabKeyboardFocus(); field_.selectAll(); }

private:
    void resized() override {
        field_.setBounds(getLocalBounds());
        const auto spins = getLocalBounds().reduced(1).withWidth(15).withRightX(getWidth() - 1);
        field_.setBorder({1, 1, 1, spins.getWidth() + 1});
        up_.setBounds(spins.withHeight(spins.getHeight() / 2));
        down_.setBounds(spins.withTop(up_.getBottom()));
    }
    ProducerInsetTextEditor field_;
    ProducerSpinButton up_{true}, down_{false};
    const int minimum_, maximum_;
};

class MetronomeForm final : public juce::Component {
public:
    explicit MetronomeForm(const MetronomeOptions& options)
        : enabled_(options.enabled),
          downbeatVelocity_("Beat One Velocity", static_cast<int>(options.sound.downbeat.velocity), 0, 127),
          beatVelocity_("Other Beats Velocity", static_cast<int>(options.sound.beat.velocity), 0, 127),
          channel_("PChannel", static_cast<int>(options.sound.pchannel + 1), 1, 4096),
          bars_("Count-In Bars", static_cast<int>(options.bars), 0, 8) {
        for (auto* group : {&downbeat_, &beats_, &downbeatVelocityFrame_, &downbeatNoteFrame_, &beatVelocityFrame_,
                            &beatNoteFrame_, &channelFrame_, &countIn_}) {
            group->setInterceptsMouseClicks(false, false);
            addAndMakeVisible(*group);
        }
        for (auto* child : std::initializer_list<juce::Component*>{&downbeatVelocity_, &downbeatNote_, &beatVelocity_,
                 &beatNote_, &channel_, &bars_, &recordOnly_, &allPlayback_, &ok, &cancel})
            addAndMakeVisible(*child);
        setupNotes(downbeatNote_, "Beat One Note value", options.sound.downbeat.note);
        setupNotes(beatNote_, "Other Beats Note value", options.sound.beat.note);
        recordOnly_.setRadioGroupId(1, notify);
        allPlayback_.setRadioGroupId(1, notify);
        recordOnly_.moveSelection = [this](int) { select(allPlayback_); };
        allPlayback_.moveSelection = [this](int) { select(recordOnly_); };
        (options.recordOnly ? recordOnly_ : allPlayback_).setToggleState(true, notify);
        ok.isDefault = [this] { return !cancel.hasKeyboardFocus(false); };
        cancel.isDefault = [this] { return cancel.hasKeyboardFocus(false); };
        setSize(366, 221);
    }
    void resized() override {
        downbeat_.setBounds(13, 8, 300, 56);
        downbeatVelocityFrame_.setBounds(21, 18, 77, 40);
        downbeatNoteFrame_.setBounds(113, 18, 192, 40);
        downbeatVelocity_.setBounds(31, 35, 60, 17);
        downbeatNote_.setBounds(122, 35, 173, 18);
        beats_.setBounds(13, 66, 300, 56);
        beatVelocityFrame_.setBounds(21, 76, 77, 40);
        beatNoteFrame_.setBounds(113, 76, 192, 40);
        beatVelocity_.setBounds(31, 93, 60, 17);
        beatNote_.setBounds(122, 93, 173, 18);
        channelFrame_.setBounds(13, 129, 78, 38);
        countIn_.setBounds(106, 129, 193, 45);
        channel_.setBounds(23, 144, 60, 17);
        bars_.setBounds(115, 147, 45, 17);
        recordOnly_.setBounds(180, 140, 110, 16);
        allPlayback_.setBounds(180, 156, 110, 16);
        ok.setBounds(57, 187, 88, 24);
        cancel.setBounds(169, 187, 88, 24);
    }
    void focusDefault() { downbeatVelocity_.focusValue(); }
    MetronomeOptions value() const {
        MetronomeOptions options;
        options.enabled = enabled_;
        options.sound.downbeat = {static_cast<unsigned>(downbeatNote_.getSelectedId() - 1),
                                  static_cast<unsigned>(downbeatVelocity_.value())};
        options.sound.beat = {static_cast<unsigned>(beatNote_.getSelectedId() - 1),
                               static_cast<unsigned>(beatVelocity_.value())};
        options.sound.pchannel = static_cast<unsigned>(channel_.value() - 1);
        options.bars = static_cast<unsigned>(bars_.value());
        options.recordOnly = recordOnly_.getToggleState();
        return options;
    }
    ProducerDialogButton ok{"OK"}, cancel{"Cancel"};

private:
    static void setupNotes(ProducerListComboBox& control, const juce::String& name, unsigned selected) {
        control.setTitle(name);
        constexpr const char* tones[]{"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        for (int note = 127; note >= 0; --note) {
            auto label = juce::String(tones[note % 12]) + " " + juce::String(note / 12);
            if (const auto* drum = drumKeyName(note); *drum != '\0') label += " - " + juce::String(drum);
            control.addItem(label, note + 1);
        }
        control.setSelectedId(static_cast<int>(selected) + 1, notify);
    }
    static void select(ProducerRadioButton& choice) {
        choice.setToggleState(true, notify);
        choice.grabKeyboardFocus();
    }
    const bool enabled_;
    ProducerGroupFrame downbeat_{"Beat One"}, beats_{"Other Beats"}, downbeatVelocityFrame_{"Velocity"},
        downbeatNoteFrame_{"Note value"}, beatVelocityFrame_{"Velocity"}, beatNoteFrame_{"Note value"},
        channelFrame_{"PChannel"}, countIn_{"Count-In Bars"};
    TransportNumberField downbeatVelocity_, beatVelocity_, channel_, bars_;
    ProducerListComboBox downbeatNote_{12, 7, true}, beatNote_{12, 7, true};
    ProducerRadioButton recordOnly_{"Record Only"}, allPlayback_{"All Playback"};
};

class DeviceField final : public ProducerClassicComboBox {
public:
    DeviceField(const juce::String& title,std::vector<engine::MidiDevice> devices,const std::string& selected,
                const char* first="None",bool followsInput=false)
        : devices_(std::move(devices)),hasFollowInput_(followsInput) {
        setTitle(title);addItem(first,1);
        int selectedId=1;
        for(std::size_t i=0;i<devices_.size();++i){
            const auto id=static_cast<int>(i)+2;
            addItem(juce::String(devices_[i].name),id);
            if(devices_[i].id==selected)selectedId=id;
        }
        if(selectedId==1&&!selected.empty()){
            selectedId=static_cast<int>(devices_.size())+2;
            addItem("Disconnected (saved device)",selectedId);
            devices_.push_back({selected,{}});
        }
        if(hasFollowInput_)addItem("Same as MIDI Input",followInputId);
        setSelectedId(selectedId,notify);
    }
    std::string deviceId() const {
        const auto index=getSelectedId()-2;
        return index<0?std::string{}:devices_.at(static_cast<std::size_t>(index)).id;
    }
    std::optional<std::string> echoSelection() const {
        if(getSelectedId()==followInputId)return {};
        return deviceId();
    }
    void setEchoSelection(const std::optional<std::string>& selected){
        if(!selected&&hasFollowInput_){setSelectedId(followInputId,notify);return;}
        const auto found=selected?std::find_if(devices_.begin(),devices_.end(),
            [&](const auto& device){return device.id==*selected;}):devices_.end();
        setSelectedId(found==devices_.end()?1:static_cast<int>(found-devices_.begin())+2,notify);
    }
private:
    static constexpr int followInputId=std::numeric_limits<int>::max();
    std::vector<engine::MidiDevice> devices_;
    bool hasFollowInput_;
};

class EchoRangeField final : public juce::Component,private juce::KeyListener {
public:
    explicit EchoRangeField(const juce::String& title) {
        field_.setTitle(title);
        field_.setFont(juce::FontOptions(11.0f));
        field_.setColour(juce::TextEditor::textColourId,juce::Colours::black);
        field_.setColour(juce::TextEditor::backgroundColourId,juce::Colours::white);
        field_.setColour(juce::TextEditor::highlightColourId,juce::Colour(0xff0a64ad));
        field_.setColour(juce::TextEditor::highlightedTextColourId,juce::Colours::white);
        field_.setBorder({1,2,1,2});
        field_.setIndents(2,1);
        field_.setReadOnly(true);
        field_.setEscapeAndReturnKeysConsumed(false);
        field_.addKeyListener(this);
        for(auto* button:{&up_,&down_}){
            const int step=button==&up_?1:-1;
            button->setTitle(button->getName()+" "+title);
            button->setWantsKeyboardFocus(false);
            button->setRepeatSpeed(450,90);
            button->onClick=[this,step]{stepPort(step);};
            addAndMakeVisible(*button);
        }
        addAndMakeVisible(field_);
        showPort(0);
    }
    ~EchoRangeField() override {field_.removeKeyListener(this);}
    void setPort(std::optional<unsigned> port,unsigned legacyPort){
        port_=port;
        showPort(port.value_or(legacyPort));
    }
    void setLegacyPort(unsigned port){if(!port_)showPort(port);}
    std::optional<unsigned> port() const {return port_;}

private:
    using juce::Component::keyPressed;
    ProducerInsetTextEditor field_;
    ProducerSpinButton up_{true},down_{false};
    std::optional<unsigned> port_;
    unsigned shown_=0;

    void showPort(unsigned port){
        shown_=port;
        field_.setText(juce::String(port*16+1)+" - "+juce::String((port+1)*16),false);
        field_.setDescription(field_.getText());
        up_.setEnabled(port<255);
        down_.setEnabled(port>0);
    }
    void stepPort(int step){
        const auto port=static_cast<unsigned>(std::clamp(static_cast<int>(shown_)+step,0,255));
        if(port==shown_)return;
        port_=port;
        showPort(port);
        field_.grabKeyboardFocus();
        field_.selectAll();
    }
    void resized() override {
        auto bounds=getLocalBounds();
        auto spin=bounds.removeFromRight(15);
        up_.setBounds(spin.removeFromTop((spin.getHeight()+1)/2));
        down_.setBounds(spin);
        field_.setBounds(bounds);
    }
    bool keyPressed(const juce::KeyPress& key,juce::Component*) override {
        if(key!=juce::KeyPress::upKey&&key!=juce::KeyPress::downKey)return false;
        stepPort(key==juce::KeyPress::upKey?1:-1);
        return true;
    }
};

class EchoRoutesDialog final : public TransportDialogWindow {
public:
    EchoRoutesDialog(juce::Component& owner,const engine::MidiEchoRoutes& routes,
            const std::vector<engine::MidiDevice>& inputs,unsigned legacyPort,bool canFollow,
            std::function<void(engine::MidiEchoRoutes)> apply)
        : TransportDialogWindow("Echo MIDI Input",juce::Colour(0xffefefef),false,false),legacyPort_(legacyPort),
          apply_(std::move(apply)) {
        setAssociatedComponent(&owner);
        setUsingNativeTitleBar(true);
        content_.setSize(404,244);
        for(auto* label:{&inputLabel_,&rangeLabel_}){
            label->setFont(juce::FontOptions(11.0f));
            label->setColour(juce::Label::textColourId,juce::Colours::black);
            label->setBorderSize({});
            content_.addAndMakeVisible(*label);
        }
        inputLabel_.setBounds(12,7,228,17);
        rangeLabel_.setBounds(257,7,124,17);
        for(std::size_t i=0;i<rows_.size();++i){
            auto& row=rows_[i];
            const auto suffix=" row "+juce::String(static_cast<int>(i+1));
            row.input=std::make_unique<DeviceField>("Echo MIDI Input Device"+suffix,inputs,
                routes[i].inputId.value_or(""),"None",i==0&&canFollow);
            row.input->setEchoSelection(routes[i].inputId);
            row.range=std::make_unique<EchoRangeField>("Output PChannels"+suffix);
            row.range->setPort(routes[i].port,i==0?legacyPort_:0);
            const int y=27+22*static_cast<int>(i);
            row.input->setBounds(12,y,226,18);
            row.range->setBounds(257,y,116,18);
            content_.addAndMakeVisible(*row.input);
            content_.addAndMakeVisible(*row.range);
        }
        content_.addAndMakeVisible(ok_);
        content_.addAndMakeVisible(cancel_);
        ok_.setBounds(12,207,88,21);
        cancel_.setBounds(302,207,88,21);
        ok_.isDefault=[this]{return !cancel_.hasKeyboardFocus(false);};
        cancel_.isDefault=[this]{return cancel_.hasKeyboardFocus(false);};
        ok_.onClick=[this]{accept();};
        cancel_.onClick=[this]{closeButtonPressed();};
        setContentNonOwned(&content_,true);
        centreAroundComponent(&owner,getWidth(),getHeight());
        desktop::addAppOwnedWindowToDesktop(*this, "MIDI echo routes");
        enterModalState(true);
        ok_.grabKeyboardFocus();
    }
    ~EchoRoutesDialog() override {clearContentComponent();}

private:
    struct Row {
        std::unique_ptr<DeviceField> input;
        std::unique_ptr<EchoRangeField> range;
    };
    juce::Component content_;
    TransportLabel inputLabel_{"","Echo MIDI Input Device:"},rangeLabel_{"","Output PChannels:"};
    std::array<Row,engine::MidiEchoRoutes{}.size()> rows_;
    ProducerDialogButton ok_{"OK"},cancel_{"Cancel"};
    unsigned legacyPort_;
    std::function<void(engine::MidiEchoRoutes)> apply_;

    void accept(){
        engine::MidiEchoRoutes routes;
        for(std::size_t i=0;i<rows_.size();++i)
            routes[i]={rows_[i].input->echoSelection(),rows_[i].range->port()};
        apply_(std::move(routes));
        closeButtonPressed();
    }
    void closeButtonPressed() override {exitModalState(0);setVisible(false);}
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::escapeKey){closeButtonPressed();return true;}
        if(key==juce::KeyPress::returnKey){
            if(cancel_.hasKeyboardFocus(false))closeButtonPressed();else accept();
            return true;
        }
        return DialogWindow::keyPressed(key);
    }
};

class PerformanceForm final : public juce::Component {
public:
    PerformanceForm(const PerformanceOptions& options,std::vector<engine::MidiDevice> inputs,
        std::vector<engine::MidiDevice> outputs,std::vector<engine::MidiDevice> audioOutputs,
        const engine::AudioStats& stats,const juce::String& audioPath,bool canChangeAudio)
        : inputs_(std::move(inputs)),echoRoutes_(options.midi.echoRoutes),
          input_("MIDI Input",inputs_,options.midi.inputId),
          echoInput_("Echo MIDI Input Device",inputs_,echoRoutes_.front().inputId.value_or(""),"None",
                     !inputs_.empty()||(!echoRoutes_.front().inputId&&!options.midi.inputId.empty())),
          output_("MIDI Output",std::move(outputs),options.midi.outputId),
          device_("Audio Output",std::move(audioOutputs),options.audioDevice,"System Default"),
          canChangeAudio_(canChangeAudio),activeRate_(stats.sampleRate>0?juce::roundToInt(stats.sampleRate):44100) {
        for(auto* group:{&inputGroup_,&echoGroup_,&latencyGroup_,&audioGroup_,&downloadGroup_}){
            group->setInterceptsMouseClicks(false,false);
            addAndMakeVisible(*group);
        }
        for(auto* child:std::initializer_list<juce::Component*>{&input_,&echoInput_,&echoEnabled_,&echoRange_,&advanced_,&output_,&monitoring_,&device_,
                &latencyUp_,&latencyDown_,&voicesUp_,&voicesDown_,&synth_,&resetLatency_,&persistLatency_,&ok,&cancel})addAndMakeVisible(*child);
        setupNumber(inputPort_,"Input Port",static_cast<int>(options.midi.inputPort)+1);
        setupNumber(outputPort_,"Output Port",static_cast<int>(options.midi.outputPort)+1);
        setupNumber(latency_,"MIDI output offset (ms)",options.midi.latencyAdjustmentMs,true);
        setupNumber(voices_,"Number of Voices",static_cast<int>(options.voices));
        setupNumber(rate_,"Other Sample Rate (Hz)",options.rate?options.rate:activeRate_);
        setupNumber(buffer_,"Buffer frames",options.buffer);
        buffer_.setTooltip("0 uses the audio device's default buffer size");
        setupSpinner(latencyUp_,latencyDown_,latency_,-1000,1000);
        setupSpinner(voicesUp_,voicesDown_,voices_,1,engine::maximumSynthVoices);
        for(auto* label:{&inputPortLabel_,&echoInputLabel_,&outputLabel_,&outputPortLabel_,&monitoringLabel_,&echoRangeLabel_,
                &latencyLabel_,&ms_,&measured_,&voicesLabel_,&rateLabel_,&hz_,&synthLabel_,
                &deviceLabel_,&bufferLabel_,&active_,&download_,&path_}){
            label->setFont(juce::FontOptions(11.0f));
            label->setColour(juce::Label::textColourId,juce::Colours::black);
            label->setBorderSize({});
            addAndMakeVisible(*label);
        }
        monitoring_.setTitle("Input monitoring");
        monitoring_.addItemList({"Internal synth","MIDI Thru","Synth + Thru"},1);
        monitoring_.setSelectedId(options.echoMode,notify);
        echoEnabled_.setToggleState(options.midi.echo||options.midi.thru,notify);
        if(echoRoutes_.front().inputId||!options.midi.inputId.empty())
            echoInput_.setEchoSelection(echoRoutes_.front().inputId);
        echoRange_.setPort(echoRoutes_.front().port,legacyPort());
        input_.onChange=output_.onChange=[this]{updateMidiFields();};
        inputPort_.onTextChange=[this]{echoRange_.setLegacyPort(legacyPort());};
        advanced_.onClick=[this]{showAdvanced();};
        updateMidiFields();

        for(std::size_t i=0;i<rates_.size();++i){
            auto& choice=rates_[i];
            choice.setRadioGroupId(1,notify);
            choice.setEnabled(canChangeAudio_);
            choice.onClick=[this]{updateRateField();};
            choice.moveSelection=[this,i](int delta){
                const auto count=static_cast<int>(rates_.size());
                auto& next=rates_[static_cast<std::size_t>((static_cast<int>(i)+delta+count)%count)];
                next.setToggleState(true,notify);
                next.grabKeyboardFocus();
                updateRateField();
            };
            addAndMakeVisible(choice);
        }
        const auto preset=std::find(sampleRates_.begin(),sampleRates_.end(),options.rate);
        rates_[static_cast<std::size_t>(preset-sampleRates_.begin())].setToggleState(true,notify);
        if(preset==sampleRates_.end())otherRate_=rate_.getText();
        rate_.onTextChange=[this]{rate_.setDescription(rate_.getText()+" Hz");};
        updateRateField();

        resetLatency_.onClick=[this]{latency_.setText("0",false);};
        persistLatency_.setToggleState(options.persistLatency,notify);
        persistLatency_.setTooltip("Keep the MIDI output offset when the default AudioPath changes.");
        measured_.setText(stats.outputReady&&stats.sampleRate>0?
            "Core Audio output latency: "+juce::String(1000.0*stats.synth.outputLatencySamples/stats.sampleRate,1)+" ms":
            "Audio output unavailable",notify);
        measured_.setTooltip("Output latency reported by the active audio device when this dialog opened.");
        for(auto* field:{&voices_,&buffer_})setNumberEnabled(*field,canChangeAudio_);
        for(auto* field:std::initializer_list<juce::Component*>{&voicesUp_,&voicesDown_,&device_})
            field->setEnabled(canChangeAudio_);
        active_.setText(canChangeAudio_&&stats.outputReady?
            "Active: "+juce::String(stats.sampleRate,0)+" Hz / "+juce::String(stats.bufferFrames)+" frames, "+
                juce::String(stats.synth.voices)+" voices":
            canChangeAudio_?"0 frames uses the device default.":"Stop playback or capture to change audio settings.",notify);
        synth_.setTitle("Default Synthesizer");
        synth_.addItem("Producer PCM and built-in tones",1);
        synth_.addItem("Microsoft GS Wavetable Synth (Windows only)",2);
        synth_.addItem("Microsoft MIDI Mapper (Windows only)",3);
        synth_.addItem("Microsoft Synthesizer (Windows only)",4);
        synth_.addItem("GeneralUser GS (SoundFont)",static_cast<int>(PerformanceOptions::Synthesizer::generalUser));
        synth_.addItem("SoundFont file…",static_cast<int>(PerformanceOptions::Synthesizer::custom));
        for(int id=2;id<=4;++id)synth_.setItemEnabled(id,false);
        synth_.setSelectedId(static_cast<int>(options.synthesizer),notify);
        synth_.setEnabled(canChangeAudio_);
        soundFont_=juce::String(options.soundFontPath);
        addChildComponent(browseSoundFont_);
        browseSoundFont_.setEnabled(canChangeAudio_);
        browseSoundFont_.onClick=[this]{chooseSoundFont();};
        synth_.onChange=[this]{updateSoundFontField();resized();};
        updateSoundFontField();
        download_.setText("Loaded sample PCM: "+juce::String(static_cast<double>(stats.synth.loadedPcmBytes)/1024,1)+" KiB",notify);
        path_.setText("AudioPath: "+audioPath,notify);
        ok.isDefault=[this]{return !cancel.hasKeyboardFocus(false);};
        cancel.isDefault=[this]{return cancel.hasKeyboardFocus(false);};
        setSize(568,335);
    }

    void resized() override {
        inputGroup_.setBounds(12,9,252,64);
        echoGroup_.setBounds(12,81,252,151);
        latencyGroup_.setBounds(12,244,252,81);
        audioGroup_.setBounds(281,9,275,227);
        downloadGroup_.setBounds(281,244,275,46);

        input_.setBounds(25,27,225,18);
        inputPortLabel_.setBounds(25,48,86,18);
        inputPort_.setBounds(202,48,48,18);
        echoInputLabel_.setBounds(25,94,225,14);
        echoInput_.setBounds(25,109,225,18);
        echoEnabled_.setBounds(25,129,109,17);
        echoRangeLabel_.setBounds(139,129,111,16);
        advanced_.setBounds(25,150,95,21);
        echoRange_.setBounds(139,151,111,18);
        monitoringLabel_.setBounds(25,173,112,15);
        outputPortLabel_.setBounds(151,173,99,15);
        monitoring_.setBounds(25,189,112,18);
        outputPort_.setBounds(151,189,99,18);
        outputLabel_.setBounds(25,209,82,17);
        output_.setBounds(109,209,141,18);
        latencyLabel_.setBounds(25,252,225,15);
        latency_.setBounds(25,268,49,18);
        latencyUp_.setBounds(74,268,14,9);
        latencyDown_.setBounds(74,277,14,9);
        ms_.setBounds(93,268,20,18);
        resetLatency_.setBounds(130,266,108,21);
        persistLatency_.setBounds(25,287,225,17);
        measured_.setBounds(25,305,225,16);

        voicesLabel_.setBounds(291,25,123,18);
        voices_.setBounds(419,25,40,18);
        voicesUp_.setBounds(459,25,14,9);
        voicesDown_.setBounds(459,34,14,9);
        rateLabel_.setBounds(291,51,87,15);
        for(std::size_t i=0;i<5;++i)
            rates_[i].setBounds(375,50+static_cast<int>(i)*16,76,16);
        rates_[5].setBounds(453,98,96,16);
        rates_.back().setBounds(453,50,92,16);
        rate_.setBounds(469,68,51,17);
        hz_.setBounds(525,68,22,17);
        synthLabel_.setBounds(291,134,256,15);
        synth_.setBounds(293,151,customSoundFont()?175:250,18);
        browseSoundFont_.setBounds(475,150,68,20);
        deviceLabel_.setBounds(291,176,93,18);
        device_.setBounds(387,176,156,18);
        bufferLabel_.setBounds(291,197,93,17);
        buffer_.setBounds(387,197,52,17);
        active_.setBounds(291,217,252,15);
        download_.setBounds(291,257,252,14);
        path_.setBounds(291,272,252,14);

        ok.setBounds(358,303,88,21);
        cancel.setBounds(466,303,88,21);
    }

    PerformanceOptions value() const {
        PerformanceOptions options;
        options.echoMode=monitoring_.getSelectedId();
        const int mode=echoEnabled_.getToggleState()?options.echoMode:0;
        options.midi={input_.deviceId(),output_.deviceId(),
            static_cast<unsigned>(integer("Input Port",inputPort_.getText(),1,256)-1),
            static_cast<unsigned>(integer("Output Port",outputPort_.getText(),1,256)-1),
            bool(mode&1),bool(mode&2),integer("MIDI output offset",latency_.getText(),-1000,1000),
            echoDraft()};
        options.audioDevice=device_.deviceId();
        options.persistLatency=persistLatency_.getToggleState();
        const auto preset=selectedRate();
        options.rate=preset==sampleRates_.size()?integer("Other Sample Rate",rate_.getText(),8000,384000):sampleRates_[preset];
        options.buffer=integer("Buffer",buffer_.getText(),0,8192);
        if(options.buffer&&options.buffer<16)throw std::runtime_error("Buffer must be 0 or at least 16 frames.");
        options.voices=static_cast<unsigned>(integer("Number of Voices",voices_.getText(),1,engine::maximumSynthVoices));
        options.synthesizer=static_cast<PerformanceOptions::Synthesizer>(synth_.getSelectedId());
        options.soundFontPath=soundFont_.toStdString();
        if(customSoundFont()&&soundFont_.isEmpty())throw std::runtime_error("Choose a SoundFont (.sf2) file.");
        return options;
    }

    ProducerDialogButton ok{"OK"},cancel{"Cancel"};

private:
    static constexpr std::array sampleRates_{11025,22050,44100,48000,96000,0};
    std::array<ProducerRadioButton,sampleRates_.size()+1> rates_{
        ProducerRadioButton("11 kHz"),ProducerRadioButton("22 kHz"),ProducerRadioButton("44 kHz"),
        ProducerRadioButton("48 kHz"),ProducerRadioButton("96 kHz"),ProducerRadioButton("Device Default"),
        ProducerRadioButton("Other")};
    ProducerGroupFrame inputGroup_{"MIDI Input"},echoGroup_{"Echo MIDI Input"},
        latencyGroup_{"Adjust Latency"},audioGroup_{"Audio Initialization Settings"},downloadGroup_{"Download Status"};
    std::vector<engine::MidiDevice> inputs_;
    engine::MidiEchoRoutes echoRoutes_;
    DeviceField input_,echoInput_,output_,device_;
    EchoRangeField echoRange_{"Output PChannels"};
    ProducerCheckBox echoEnabled_{"Echo MIDI In"};
    ProducerDialogButton advanced_{"Advanced"};
    std::unique_ptr<EchoRoutesDialog> advancedDialog_;
    ProducerInsetTextEditor inputPort_,outputPort_,latency_,voices_,rate_,buffer_;
    ProducerSpinButton latencyUp_{true},latencyDown_{false},voicesUp_{true},voicesDown_{false};
    ProducerClassicComboBox monitoring_,synth_{12};
    ProducerDialogButton browseSoundFont_{"Browse…"};
    std::unique_ptr<juce::FileChooser> soundFontChooser_;
    juce::String soundFont_;
    TransportLabel inputPortLabel_{"","Input Port"},echoInputLabel_{"","Echo MIDI Input Device"},outputLabel_{"","MIDI Output"},
        outputPortLabel_{"","Output Port"},monitoringLabel_{"","Input Monitoring"},echoRangeLabel_{"","Output PChannels:"},
        latencyLabel_{"","MIDI output offset"},ms_{"","ms"},measured_,
        voicesLabel_{"","Number of Voices:"},rateLabel_{"","Sample Rate:"},hz_{"","Hz"},
        synthLabel_{"","Default Synthesizer:"},
        deviceLabel_{"","Core Audio Output:"},bufferLabel_{"","Buffer frames:"},active_,download_,path_;
    ProducerDialogButton resetLatency_{"Set to Default"};
    ProducerCheckBox persistLatency_{"Persist to all Audiopaths"};
    const bool canChangeAudio_;
    const int activeRate_;
    std::optional<juce::String> otherRate_;
    bool showingOtherRate_=false;

    bool customSoundFont() const {
        return synth_.getSelectedId()==static_cast<int>(PerformanceOptions::Synthesizer::custom);
    }
    void updateSoundFontField(){
        browseSoundFont_.setVisible(customSoundFont());
        synth_.changeItemText(static_cast<int>(PerformanceOptions::Synthesizer::custom),
            soundFont_.isEmpty()?"SoundFont file…":juce::File(soundFont_).getFileName());
        const auto tooltip=customSoundFont()&&soundFont_.isNotEmpty()?soundFont_:
            juce::String("Choose the default synthesizer for notes without an assigned DLS collection.");
        synth_.setTooltip(tooltip);
        browseSoundFont_.setTooltip(soundFont_.isEmpty()?"Choose a SoundFont (.sf2) file":soundFont_);
    }
    void chooseSoundFont(){
        soundFontChooser_=std::make_unique<juce::FileChooser>("Choose a SoundFont",
            soundFont_.isEmpty()?juce::File{}:juce::File(soundFont_),"*.sf2");
        soundFontChooser_->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,
            [safe=juce::Component::SafePointer<PerformanceForm>(this)](const auto& selected){
                if(!safe||!selected.getResult().existsAsFile())return;
                safe->soundFont_=selected.getResult().getFullPathName();
                safe->updateSoundFontField();
            });
    }

    void setupNumber(ProducerInsetTextEditor& field,const juce::String& title,int value,bool negative=false){
        field.setTitle(title);
        field.setFont(juce::FontOptions(11.0f));
        field.setColour(juce::TextEditor::textColourId,juce::Colours::black);
        field.setColour(juce::TextEditor::backgroundColourId,juce::Colours::white);
        field.setBorder({1,2,1,2});
        field.setIndents(2,1);
        field.setEscapeAndReturnKeysConsumed(false);
        field.setInputRestrictions(6,negative?"0123456789-":"0123456789");
        field.setText(juce::String(value),false);
        addAndMakeVisible(field);
    }
    static void setupSpinner(ProducerSpinButton& up,ProducerSpinButton& down,ProducerInsetTextEditor& field,
                             int minimum,int maximum){
        for(auto* button:{&up,&down}){
            const int step=button==&up?1:-1;
            button->setTitle(button->getName()+" "+field.getTitle());
            button->setWantsKeyboardFocus(false);
            button->setRepeatSpeed(450,90);
            button->onClick=[&field,minimum,maximum,step]{
                field.setText(juce::String(std::clamp(field.getText().getIntValue()+step,minimum,maximum)));
            };
        }
    }
    static void setNumberEnabled(ProducerInsetTextEditor& field,bool enabled){
        if(field.isEnabled()==enabled)return;
        field.setEnabled(enabled);
        field.setReadOnly(!enabled);
        field.applyColourToAllText(enabled?juce::Colours::black:juce::Colours::grey);
    }
    std::size_t selectedRate() const {
        const auto selected=std::find_if(rates_.begin(),rates_.end()-1,[](const auto& choice){return choice.getToggleState();});
        return static_cast<std::size_t>(selected-rates_.begin());
    }
    void updateRateField(){
        const auto preset=selectedRate();
        const bool custom=preset==sampleRates_.size();
        if(showingOtherRate_)otherRate_=rate_.getText();
        if(custom)rate_.setText(otherRate_.value_or(rate_.getText()),false);
        else rate_.setText(juce::String(sampleRates_[preset]?sampleRates_[preset]:activeRate_),false);
        showingOtherRate_=custom;
        const bool editable=canChangeAudio_&&custom;
        setNumberEnabled(rate_,editable);
        rate_.setDescription(rate_.getText()+" Hz");
        hz_.setColour(juce::Label::textColourId,editable?juce::Colours::black:juce::Colours::grey);
    }
    void updateMidiFields(){
        setNumberEnabled(inputPort_,input_.getSelectedId()>1);
        setNumberEnabled(outputPort_,output_.getSelectedId()>1);
    }
    unsigned legacyPort() const {
        return static_cast<unsigned>(std::clamp(inputPort_.getText().getIntValue(),1,256)-1);
    }
    engine::MidiEchoRoutes echoDraft() const {
        auto routes=echoRoutes_;
        routes.front()={echoInput_.echoSelection(),echoRange_.port()};
        return routes;
    }
    void showAdvanced(){
        auto& owner=*getTopLevelComponent();
        advancedDialog_=std::make_unique<EchoRoutesDialog>(owner,echoDraft(),inputs_,legacyPort(),
            !inputs_.empty()||!input_.deviceId().empty(),[this](auto routes){
                echoRoutes_=std::move(routes);
                echoInput_.setEchoSelection(echoRoutes_.front().inputId);
                echoRange_.setPort(echoRoutes_.front().port,legacyPort());
            });
    }
};

class PerformanceDialog final : public TransportDialogWindow {
public:
    PerformanceDialog(juce::Component& owner,const PerformanceOptions& options,std::vector<engine::MidiDevice> inputs,
        std::vector<engine::MidiDevice> outputs,std::vector<engine::MidiDevice> audioOutputs,
        const engine::AudioStats& stats,const juce::String& audioPath,bool canChangeAudio)
        : TransportDialogWindow("MIDI/Performance Options",juce::Colour(0xffefefef),false,false),
          form_(options,std::move(inputs),std::move(outputs),std::move(audioOutputs),stats,audioPath,canChangeAudio) {
        setAssociatedComponent(&owner);
        setUsingNativeTitleBar(true);
        setContentNonOwned(&form_,true);
        centreAroundComponent(&owner,getWidth(),getHeight());
        form_.ok.onClick=[this]{exitModalState(1);};
        form_.cancel.onClick=[this]{closeButtonPressed();};
        desktop::addAppOwnedWindowToDesktop(*this, "Performance options");
    }
    ~PerformanceDialog() override {clearContentComponent();}
    PerformanceOptions value() const {return form_.value();}
    void focusDefault() {form_.ok.grabKeyboardFocus();}

private:
    void closeButtonPressed() override {exitModalState(0);}
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::escapeKey){closeButtonPressed();return true;}
        if(key==juce::KeyPress::returnKey){exitModalState(form_.cancel.hasKeyboardFocus(false)?0:1);return true;}
        return DialogWindow::keyPressed(key);
    }
    PerformanceForm form_;
};

class MetronomeDialog final : public TransportDialogWindow {
public:
    MetronomeDialog(juce::Component& owner, const MetronomeOptions& options,
                    std::function<void(const MetronomeOptions&)> apply)
        : TransportDialogWindow("Metronome Options", juce::Colour(0xffefefef), false, false),
          form_(options), apply_(std::move(apply)) {
        setAssociatedComponent(&owner);
        setUsingNativeTitleBar(true);
        setContentNonOwned(&form_, true);
        centreAroundComponent(&owner, getWidth(), getHeight());
        form_.ok.onClick = [this] { accept(); };
        form_.cancel.onClick = [this] { closeButtonPressed(); };
        desktop::addAppOwnedWindowToDesktop(*this, "Metronome options");
        enterModalState(true);
        form_.focusDefault();
    }
    ~MetronomeDialog() override { clearContentComponent(); }

private:
    void accept() {
        try {
            apply_(form_.value());
            closeButtonPressed();
        } catch (const std::exception& error) {
            juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, getName(),
                                                  juce::String(error.what()), "OK", this);
        }
    }
    void closeButtonPressed() override {
        exitModalState(0);
        setVisible(false);
    }
    bool keyPressed(const juce::KeyPress& key) override {
        if (key == juce::KeyPress::escapeKey) {
            closeButtonPressed();
            return true;
        }
        if (key == juce::KeyPress::returnKey) {
            accept();
            return true;
        }
        return DialogWindow::keyPressed(key);
    }
    MetronomeForm form_;
    std::function<void(const MetronomeOptions&)> apply_;
};

class AlternateTempoDialog final : public TransportDialogWindow {
public:
    AlternateTempoDialog(juce::Component& owner, double percent, int minimum, int maximum,
                         std::function<bool(double)> apply)
        : TransportDialogWindow("Alternate Tempo", juce::Colour(0xffefefef), false, false),
          percent_("Alternate Tempo (%)", juce::String(percent, 6).trimCharactersAtEnd("0").trimCharactersAtEnd("."),
                   minimum, maximum, true),
          minimum_(minimum), maximum_(maximum), apply_(std::move(apply)) {
        setAssociatedComponent(&owner);
        setUsingNativeTitleBar(true);
        for (auto* label : {&label_, &unit_}) {
            label->setFont(juce::FontOptions(11.0f));
            label->setColour(juce::Label::textColourId, juce::Colours::black);
            label->setBorderSize({});
            label->setInterceptsMouseClicks(false, false);
            form_.addAndMakeVisible(*label);
        }
        form_.addAndMakeVisible(percent_);
        form_.addAndMakeVisible(ok_);
        form_.addAndMakeVisible(cancel_);
        label_.setBounds(18, 27, 92, 18);
        percent_.setBounds(115, 27, 60, 18);
        unit_.setBounds(180, 27, 14, 18);
        ok_.setBounds(225, 13, 86, 22);
        cancel_.setBounds(225, 38, 86, 22);
        ok_.isDefault = [this] { return !cancel_.hasKeyboardFocus(false); };
        cancel_.isDefault = [this] { return cancel_.hasKeyboardFocus(false); };
        ok_.onClick = [this] { accept(); };
        cancel_.onClick = [this] { closeButtonPressed(); };
        form_.setSize(326, 71);
        setContentNonOwned(&form_, true);
        setResizeLimits(1, 1, 32768, 32768);
        centreAroundComponent(&owner, getWidth(), getHeight());
        desktop::addAppOwnedWindowToDesktop(*this, "Alternate tempo");
        enterModalState(true);
        percent_.focusValue();
    }
    ~AlternateTempoDialog() override { clearContentComponent(); }

private:
    void accept() {
        const auto text = percent_.text().trim().toStdString();
        std::size_t parsed = 0;
        double value = 0;
        try { value = std::stod(text, &parsed); } catch (const std::exception&) {}
        if (parsed == 0 || parsed != text.size() || !std::isfinite(value)) {
            juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, getName(),
                "Enter a numeric percentage.", "OK", this);
            return;
        }
        if (apply_(std::clamp(value, double(minimum_), double(maximum_)))) closeButtonPressed();
    }
    void closeButtonPressed() override {
        exitModalState(0);
        setVisible(false);
    }
    bool keyPressed(const juce::KeyPress& key) override {
        if (key == juce::KeyPress::escapeKey) {
            closeButtonPressed();
            return true;
        }
        if (key == juce::KeyPress::returnKey) {
            if (cancel_.hasKeyboardFocus(false)) closeButtonPressed();
            else accept();
            return true;
        }
        return DialogWindow::keyPressed(key);
    }
    juce::Component form_;
    TransportLabel label_{"", "Alternate Tempo"}, unit_{"", "%"};
    TransportNumberField percent_;
    ProducerDialogButton ok_{"OK"}, cancel_{"Cancel"};
    const int minimum_, maximum_;
    std::function<bool(double)> apply_;
};
}

MetronomeOptions loadMetronomeOptions(const juce::PropertiesFile& settings){
    MetronomeOptions options;
    if(const auto xml=settings.getXmlValue("metronome-options")){
        const auto read=[&](const char* key,int value,int limit){return static_cast<unsigned>(std::clamp(xml->getIntAttribute(key,value),0,limit));};
        options.sound={{read("downbeatNote",36,127),read("downbeatVelocity",117,127)},
                       {read("beatNote",37,127),read("beatVelocity",100,127)},read("pchannel",9,4095)};
        options.bars=read("bars",0,8);
        options.recordOnly=xml->getBoolAttribute("recordOnly",true);
        options.enabled=xml->getBoolAttribute("enabled",false);
    }
    return options;
}
void saveMetronomeOptions(juce::PropertiesFile& settings,const MetronomeOptions& options){
    juce::XmlElement xml("Metronome");
    xml.setAttribute("downbeatNote",static_cast<int>(options.sound.downbeat.note));
    xml.setAttribute("downbeatVelocity",static_cast<int>(options.sound.downbeat.velocity));
    xml.setAttribute("beatNote",static_cast<int>(options.sound.beat.note));
    xml.setAttribute("beatVelocity",static_cast<int>(options.sound.beat.velocity));
    xml.setAttribute("pchannel",static_cast<int>(options.sound.pchannel));
    xml.setAttribute("bars",static_cast<int>(options.bars));
    xml.setAttribute("recordOnly",options.recordOnly);xml.setAttribute("enabled",options.enabled);
    settings.setValue("metronome-options",&xml);
}
TempoModifierOptions loadTempoModifierOptions(const juce::PropertiesFile& settings) {
    const auto xml=settings.getXmlValue("tempo-modifier");
    if(!xml||!xml->hasTagName("TempoModifier"))return {};
    const auto text=xml->getStringAttribute("factor");
    auto end=text.getCharPointer();
    const auto factor=juce::CharacterFunctions::readDoubleValue(end);
    if(!end.isEmpty()||!engine::PlaybackSettings::validSpeed(factor))return {};
    return {factor,xml->getBoolAttribute("enabled",true)};
}
void saveTempoModifierOptions(juce::PropertiesFile& settings,const TempoModifierOptions& options) {
    juce::XmlElement xml("TempoModifier");
    xml.setAttribute("factor",options.factor);
    xml.setAttribute("enabled",options.enabled);
    settings.setValue("tempo-modifier",&xml);
}
PerformanceOptions loadPerformanceOptions(const juce::PropertiesFile& settings){
    PerformanceOptions options;
    if(const auto xml=settings.getXmlValue("midi-performance-options")){
        options.midi.inputId=xml->getStringAttribute("input").toStdString();
        options.midi.outputId=xml->getStringAttribute("output").toStdString();
        if(xml->hasAttribute("echoInput"))options.midi.echoRoutes.front().inputId=xml->getStringAttribute("echoInput").toStdString();
        if(xml->hasAttribute("echoPort"))options.midi.echoRoutes.front().port=
            static_cast<unsigned>(std::clamp(xml->getIntAttribute("echoPort"),0,255));
        for(auto* route:xml->getChildWithTagNameIterator("EchoRoute")){
            const int row=route->getIntAttribute("row");
            if(row<2||row>static_cast<int>(options.midi.echoRoutes.size()))continue;
            auto& target=options.midi.echoRoutes[static_cast<std::size_t>(row-1)];
            target.inputId=route->getStringAttribute("input").toStdString();
            target.port=static_cast<unsigned>(std::clamp(route->getIntAttribute("port"),0,255));
        }
        options.midi.inputPort=static_cast<unsigned>(std::clamp(xml->getIntAttribute("inputPort"),0,255));
        options.midi.outputPort=static_cast<unsigned>(std::clamp(xml->getIntAttribute("outputPort"),0,255));
        options.midi.echo=xml->getBoolAttribute("echo");options.midi.thru=xml->getBoolAttribute("thru");
        options.echoMode=std::clamp(xml->getIntAttribute("echoMode",(options.midi.echo?1:0)+(options.midi.thru?2:0)),1,3);
        options.midi.latencyAdjustmentMs=std::clamp(xml->getIntAttribute("latencyAdjustment"),-1000,1000);
        options.persistLatency=xml->getBoolAttribute("persistLatency");
        options.audioDevice=xml->getStringAttribute("audioDevice").toStdString();
        const auto synth=xml->getIntAttribute("synthesizer",static_cast<int>(options.synthesizer));
        if(synth==static_cast<int>(PerformanceOptions::Synthesizer::builtIn)||
            synth==static_cast<int>(PerformanceOptions::Synthesizer::custom))
            options.synthesizer=static_cast<PerformanceOptions::Synthesizer>(synth);
        options.soundFontPath=xml->getStringAttribute("soundFontPath").toStdString();
        options.rate=xml->getIntAttribute("sampleRate");
        if(options.rate<8000||options.rate>384000)options.rate=0;
        options.buffer=xml->getIntAttribute("bufferFrames");
        if(options.buffer<16||options.buffer>8192)options.buffer=0;
        options.voices=static_cast<unsigned>(std::clamp(xml->getIntAttribute("voices",engine::maximumSynthVoices),1,
            static_cast<int>(engine::maximumSynthVoices)));
    }
    return options;
}
void savePerformanceOptions(juce::PropertiesFile& settings,const PerformanceOptions& options){
    juce::XmlElement xml("MidiPerformance");
    xml.setAttribute("input",juce::String(options.midi.inputId));xml.setAttribute("output",juce::String(options.midi.outputId));
    const auto& routes=options.midi.echoRoutes;
    if(routes.front().inputId)xml.setAttribute("echoInput",juce::String(*routes.front().inputId));
    if(routes.front().port)xml.setAttribute("echoPort",static_cast<int>(*routes.front().port));
    for(std::size_t i=1;i<routes.size();++i){
        const auto& route=routes[i];
        if(!route.port&&(!route.inputId||route.inputId->empty()))continue;
        auto* element=xml.createNewChildElement("EchoRoute");
        element->setAttribute("row",static_cast<int>(i+1));
        element->setAttribute("input",juce::String(route.inputId.value_or("")));
        element->setAttribute("port",static_cast<int>(route.port.value_or(0)));
    }
    xml.setAttribute("echoMode",options.echoMode);
    xml.setAttribute("inputPort",static_cast<int>(options.midi.inputPort));xml.setAttribute("outputPort",static_cast<int>(options.midi.outputPort));
    xml.setAttribute("echo",options.midi.echo);xml.setAttribute("thru",options.midi.thru);
    xml.setAttribute("latencyAdjustment",options.midi.latencyAdjustmentMs);
    xml.setAttribute("persistLatency",options.persistLatency);
    xml.setAttribute("audioDevice",juce::String(options.audioDevice));
    xml.setAttribute("synthesizer",static_cast<int>(options.synthesizer));
    xml.setAttribute("soundFontPath",juce::String(options.soundFontPath));
    xml.setAttribute("sampleRate",options.rate);xml.setAttribute("bufferFrames",options.buffer);
    xml.setAttribute("voices",static_cast<int>(options.voices));
    settings.setValue("midi-performance-options",&xml);
}
std::unique_ptr<juce::DialogWindow> metronomeOptionsDialog(juce::Component& owner,const MetronomeOptions& options,
        std::function<void(const MetronomeOptions&)> apply){
    return std::make_unique<MetronomeDialog>(owner,options,std::move(apply));
}
std::unique_ptr<juce::DialogWindow> alternateTempoDialog(juce::Component& owner,double percent,
        int minimum,int maximum,std::function<bool(double)> apply){
    return std::make_unique<AlternateTempoDialog>(owner,percent,minimum,maximum,std::move(apply));
}
std::unique_ptr<juce::DialogWindow> performanceOptionsDialog(juce::Component& owner,const PerformanceOptions& options,
        std::vector<engine::MidiDevice> inputs,std::vector<engine::MidiDevice> outputs,
        std::vector<engine::MidiDevice> audioOutputs,const engine::AudioStats& stats,
        const juce::String& audioPath,bool canChangeAudio,std::function<void(const PerformanceOptions&)> apply){
    auto window=std::make_unique<PerformanceDialog>(owner,options,std::move(inputs),std::move(outputs),
        std::move(audioOutputs),stats,audioPath,canChangeAudio);
    window->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer(window.get()),apply=std::move(apply)](int result){
            if(!safe)return;
            safe->setVisible(false);
            if(result==1)try{apply(safe->value());}
            catch(const std::exception& error){
                juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon,safe->getName(),juce::String(error.what()));
            }
        }),false);
    window->focusDefault();
    return window;
}
std::unique_ptr<juce::DialogWindow> transitionOptionsDialog(juce::Component& owner,const TransitionOptions& options,
        const juce::StringArray& bridges,int bridgeId,std::function<void(TransitionOptions,int)> apply){
    auto window=std::make_unique<TransitionDialog>(owner,options,bridges,bridgeId);
    window->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer(window.get()),apply=std::move(apply)](int result){
            if(!safe)return;
            safe->setVisible(false);
            if(result==1)apply(safe->value(),safe->bridgeId());
        }),false);
    window->focusDefault();
    return window;
}
std::unique_ptr<juce::DialogWindow> midiExportStartDialog(juce::Component& owner,bool leadIn,
        std::function<void(std::optional<bool>)> dismissed){
    auto window=std::make_unique<MidiExportStartDialog>(owner,leadIn);
    window->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer(window.get()),dismissed=std::move(dismissed)](int result){
            if(!safe)return;
            safe->setVisible(false);
            dismissed(result==1?std::optional{safe->leadIn()}:std::nullopt);
        }),false);
    window->focusDefault();
    return window;
}
}
