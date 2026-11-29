#include "SegmentCreation.h"
#include "../appearance/ProducerLook.h"
#include "../appearance/ReskiaRaster.h"

#include <producer/formats/style.h>
#include <producer/formats/wave_track.h>
#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>

namespace dm = producer::formats::directmusic;
namespace music = producer::music;
namespace desktop {
juce::String segmentClockText(std::uint64_t milliseconds) {
    const auto padded=[](std::uint64_t value,int digits){
        return juce::String(static_cast<juce::int64>(value)).paddedLeft('0',digits);
    };
    return padded(milliseconds/60000,1)+":"+padded(milliseconds/1000%60,2)+":"+padded(milliseconds%1000,3);
}
namespace {
class SegmentLengthForm final : public juce::Component, private juce::KeyListener {
    static constexpr std::size_t extensionIndex = 4;
    static constexpr auto mixedExtensionText = "---";
    static constexpr std::array<std::int64_t, 3> clockUnits{60000, 1000, 1};
    static constexpr std::int64_t maximumClockMilliseconds = 59'999'999;

    class ModeButton final : public juce::ToggleButton {
    public:
        explicit ModeButton(const juce::String& name) : ToggleButton(name) {}

    private:
        void paintButton(juce::Graphics& output, bool, bool down) override {
            const auto bounds = getLocalBounds();
            paintClassicControl(output, bounds, "Segment length mode", [&](juce::Graphics& g) {
                const juce::Rectangle<float> circle(5.0f, (bounds.getHeight() - 11.0f) / 2.0f, 11.0f, 11.0f);
                drawProducerRadioIndicator(g, circle, isEnabled(), getToggleState(), down);
                const auto label = bounds.withTrimmedLeft(21);
                const juce::Font font{juce::FontOptions(11.0f)};
                g.setFont(font);
                g.setColour(juce::Colours::black);
                g.drawText(getButtonText(), label, juce::Justification::centredLeft);
                if (hasKeyboardFocus(false))
                    drawProducerFocusDots(g, label.withWidth(juce::GlyphArrangement::getStringWidthInt(font, getButtonText())).reduced(0, 3));
            });
        }
    };

    struct NumberField {
        ProducerInsetTextEditor input;
        ProducerSpinButton up{true}, down{false};

        void setValue(std::int64_t value) {
            const juce::String text(static_cast<juce::int64>(value));
            if (input.getText() != text) input.setText(text, false);
        }
        void place(int x, int y, int width) {
            input.setBounds(x, y, width - 16, 16);
            up.setBounds(x + width - 16, y, 16, 8);
            down.setBounds(x + width - 16, y + 8, 16, 8);
        }
        void setEnabled(bool enabled) {
            input.setColour(juce::TextEditor::backgroundColourId, juce::Colour(enabled ? 0xffffffff : 0xffe9e9e9));
            input.setEnabled(enabled);
            input.setReadOnly(!enabled);
            up.setEnabled(enabled);
            down.setEnabled(enabled);
        }
    };

public:
    SegmentLengthForm(const dm::SegmentView& segment, const std::vector<dm::PatternExtraBars>& parts,
                      std::optional<dm::SequencePart> part,const dm::StylePart* patternPart)
        : model_(segment),
          clockLimit_(std::max(maximumClockMilliseconds, static_cast<std::int64_t>(model_.initial().milliseconds.value_or(0)))),
          partOnly_(part.has_value()||patternPart),patternMeasures_(patternPart?patternPart->measures:0) {
        setSize(partOnly_ ? 252 : 506, patternMeasures_ ? 98 : partOnly_ ? 75 : 202);
        for (auto* mode : {&measuresMode, &clockMode}) {
            addAndMakeVisible(mode);
            mode->setRadioGroupId(1);
            mode->addKeyListener(this);
            mode->onClick = [this]{
                const bool editing = std::any_of(fields.begin(), fields.end(), [](const auto& field){
                    return field.input.hasKeyboardFocus(false);
                });
                validate();
                if (editing) focusLength();
            };
        }
        measuresMode.setExplicitFocusOrder(1);
        clockMode.setExplicitFocusOrder(3);
        const auto& initial = model_.initial();
        (initial.milliseconds ? clockMode : measuresMode).setToggleState(true, juce::dontSendNotification);
        const char* names[]{"Measures", "Minute", "Second", "Millisecond", "Extension bars"};
        const int digits[]{3, 3, 2, 3, 12};
        for (std::size_t i = 0; i < fields.size(); ++i) {
            auto& field = fields[i];
            field.input.setTitle(names[i]);
            field.input.setFont(juce::FontOptions(11.0f));
            field.input.setIndents(3, 0);
            field.input.setInputRestrictions(digits[i], i == extensionIndex ? "-0123456789" : "0123456789");
            field.input.setSelectAllWhenFocused(true);
            field.input.setExplicitFocusOrder(i == 0 ? 2 : 3 + static_cast<int>(i));
            field.input.setColour(juce::TextEditor::textColourId, juce::Colours::black);
            field.input.setColour(juce::TextEditor::highlightColourId, juce::Colour(0xff0a55ad));
            field.input.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
            field.input.addKeyListener(this);
            field.input.onTextChange = [this]{ validate(); };
            field.input.onFocusLost = [this, i]{
                if (i==extensionIndex && fields[i].input.getText()==mixedExtensionText) return;
                if (fields[i].input.isEnabled() && (i == extensionIndex || fields[i].input.getText().isNotEmpty())) {
                    if (isClockField(i) && hasClockFields()) {
                        showClock(clockMilliseconds());
                    } else {
                        fields[i].setValue(number(i));
                    }
                    validate();
                }
            };
            labels[i].setText(i == extensionIndex ? juce::String(names[i]) + ":" : names[i], juce::dontSendNotification);
            addAndMakeVisible(labels[i]);
            addAndMakeVisible(field.input);
            for (auto* button : {&field.up, &field.down}) {
                const int delta = button == &field.up ? 1 : -1;
                button->setTitle((delta > 0 ? "Increase " : "Decrease ") + juce::String(names[i]));
                button->setWantsKeyboardFocus(false);
                button->setMouseClickGrabsKeyboardFocus(false);
                button->setRepeatSpeed(400, 100);
                button->onClick = [this, i, delta]{ step(i, delta); };
                addAndMakeVisible(button);
            }
        }
        fields[0].setValue(patternMeasures_?patternMeasures_:initial.milliseconds?std::min(999u,initial.measures):initial.measures);
        if(patternMeasures_)fields[0].input.setInputRestrictions(5,"0123456789");
        const auto count=patternPart?std::optional(patternPart->extraBars.extension):
            part?std::optional(part->extensionBars):extensionBars(parts);
        if(count) fields[extensionIndex].setValue(*count);
        else fields[extensionIndex].input.setText(mixedExtensionText,false);
        initialExtension_=fields[extensionIndex].input.getText();
        showClock(static_cast<std::int64_t>(initial.milliseconds.value_or(0)));
        for (auto* label : {&clockPreview, &measurePreview, &validation}) {
            label->setFont(juce::FontOptions(11.0f));
            addAndMakeVisible(label);
        }
        if (initial.milliseconds) {
            try {
                showMeasureDuration(model_.preview({static_cast<std::uint32_t>(number(0)), {}}).milliseconds);
            } catch (const std::runtime_error&) {
                // An imported Clocktime length can fit even when its last full bar would not.
            }
        }
        for (auto& label : labels) label.setFont(juce::FontOptions(11.0f));
        validation.setColour(juce::Label::textColourId, juce::Colour(0xff861d14));
        addAndMakeVisible(pickup);
        initialPickup_=patternPart?patternPart->extraBars.pickup:part?part->pickupBars!=0:
            std::ranges::any_of(parts,[](const auto& item){return item.pickup;});
        pickup.setToggleState(initialPickup_,juce::dontSendNotification);
        pickup.setExplicitFocusOrder(8);
        addAndMakeVisible(ok_);
        addAndMakeVisible(cancel_);
        ok_.setExplicitFocusOrder(9);
        cancel_.setExplicitFocusOrder(10);
        ok_.isDefault = [this]{ return !cancel_.hasKeyboardFocus(false); };
        cancel_.isDefault = [this]{ return cancel_.hasKeyboardFocus(false); };
        ok_.onClick = [this]{ onAccept(); };
        cancel_.onClick = [this]{ onCancel(); };
        if(partOnly_){
            measuresMode.setVisible(false);
            clockMode.setVisible(false);
            clockPreview.setVisible(false);
            measurePreview.setVisible(false);
            for(std::size_t i=patternMeasures_?1:0;i<extensionIndex;++i){
                labels[i].setVisible(false);
                fields[i].input.setVisible(false);
                fields[i].up.setVisible(false);
                fields[i].down.setVisible(false);
            }
        }
        validate(true);
    }

    std::function<void()> onAccept, onCancel;

    void focusLength() {
        fields[partOnly_&&!patternMeasures_?extensionIndex:!partOnly_&&clockMode.getToggleState()?1:0].input.grabKeyboardFocus();
    }

    std::optional<dm::SegmentLengthChoice> validate(bool opening = false) {
        std::optional<std::uint32_t> extension;
        const auto text=fields[extensionIndex].input.getText();
        if(text!=initialExtension_ && text!=mixedExtensionText)extension=static_cast<std::uint32_t>(number(extensionIndex));
        const auto showPickup=pickup.getToggleState();
        const auto pickupChange=showPickup==initialPickup_?std::nullopt:std::optional(showPickup);
        if(partOnly_){
            auto result=model_.initial();
            if(patternMeasures_){
                const auto measures=fields[0].input.getText().getIntValue();
                const bool valid=measures>0&&measures<=UINT16_MAX;
                ok_.setEnabled(valid);
                if(!valid)return {};
                result.measures=static_cast<unsigned>(measures);
                result.milliseconds.reset();
            }
            result.extensionBars=extension;
            result.displayPickupBar=pickupChange;
            return result;
        }
        const bool clock = clockMode.getToggleState();
        for (std::size_t i = 0; i < extensionIndex; ++i) fields[i].setEnabled(i == 0 ? !clock : clock);
        try {
            dm::SegmentLengthChoice value;
            value.extensionBars=extension;
            value.displayPickupBar=pickupChange;
            value.measures = static_cast<std::uint32_t>(number(0));
            if (clock) {
                if (!hasClockFields()) throw std::runtime_error("Enter a time value in each field");
                value.milliseconds = static_cast<std::uint64_t>(clockMilliseconds());
            } else if (fields[0].input.getText().isEmpty()) {
                throw std::runtime_error("Enter a number of measures");
            }
            const auto preview = model_.preview(value);
            if (clock || opening)
                measurePreview.setText("( " + juce::String(preview.measures) +
                    (preview.measures == 1 ? " Measure )" : " Measures )"), juce::dontSendNotification);
            if (!clock) {
                if (number(0) == fields[0].input.getText().getLargeIntValue())
                    showMeasureDuration(preview.milliseconds);
                if (opening)
                    showClock(static_cast<std::int64_t>(std::min<std::uint64_t>(preview.milliseconds.value_or(0), clockLimit_)));
            }
            validation.setText({}, juce::dontSendNotification);
            ok_.setEnabled(true);
            return value;
        } catch (const std::exception& e) {
            if (!clock) showMeasureDuration(std::nullopt);
            if (clock || opening) measurePreview.setText({}, juce::dontSendNotification);
            validation.setText(e.what(), juce::dontSendNotification);
            ok_.setEnabled(false);
            return std::nullopt;
        }
    }

private:
    void resized() override {
        if(partOnly_){
            const int offset=patternMeasures_?23:0;
            if(patternMeasures_){
                labels[0].setBounds(9,10,95,22);
                fields[0].place(104,13,61);
            }
            labels[extensionIndex].setBounds(9, 10+offset, 95, 22);
            fields[extensionIndex].place(104, 13+offset, 61);
            pickup.setBounds(8, 38+offset, 166, 24);
            ok_.setBounds(173, 7, 69, 21);
            cancel_.setBounds(173, 34, 69, 21);
            return;
        }
        measuresMode.setBounds(8, 34, 136, 24);
        clockMode.setBounds(8, 93, 98, 24);
        for (std::size_t i = 0; i < extensionIndex; ++i) {
            const int x = i == 0 ? 150 : 106 + static_cast<int>(i - 1) * 79;
            const int y = i == 0 ? 39 : 97;
            labels[i].setBounds(x, y - 19, 79, 17);
            fields[i].place(x, y, 69);
        }
        clockPreview.setBounds(226, 39, 145, 18);
        measurePreview.setBounds(338, 97, 149, 18);
        labels[extensionIndex].setBounds(9, 148, 95, 22);
        fields[extensionIndex].place(104, 151, 61);
        pickup.setBounds(8, 172, 180, 24);
        validation.setBounds(183, 148, 311, 43);
        ok_.setBounds(405, 7, 88, 21);
        cancel_.setBounds(405, 34, 88, 21);
    }

    using juce::Component::keyPressed;
    bool keyPressed(const juce::KeyPress& key, juce::Component* source) override {
        if (key == juce::KeyPress::returnKey) { onAccept(); return true; }
        if (key == juce::KeyPress::escapeKey) { onCancel(); return true; }
        if (key == juce::KeyPress::spaceKey && (source == &measuresMode || source == &clockMode)) {
            static_cast<juce::ToggleButton*>(source)->triggerClick();
            return true;
        }
        if (key == juce::KeyPress::upKey || key == juce::KeyPress::downKey) {
            for (std::size_t i = 0; i < fields.size(); ++i) {
                if (source == &fields[i].input) {
                    step(i, key == juce::KeyPress::upKey ? 1 : -1);
                    return true;
                }
            }
        }
        return false;
    }

    static std::optional<std::uint32_t> extensionBars(const std::vector<dm::PatternExtraBars>& parts) {
        std::uint32_t bars=0;
        for(const auto& part:parts)if(part.extension){
            if(bars && bars!=part.extension)return {};
            bars=part.extension;
        }
        return bars;
    }
    std::int64_t maximum(std::size_t index) const {
        const std::int64_t limits[]{999, clockLimit_ / clockUnits[0], 99, 999, dm::maxSequenceExtensionBars};
        return limits[index];
    }
    static std::int64_t minimum(std::size_t index) { return index == 0 ? 1 : 0; }
    static bool isClockField(std::size_t index) { return index > 0 && index < extensionIndex; }
    bool hasClockFields() const {
        return std::all_of(fields.begin() + 1, fields.begin() + extensionIndex,
            [](const auto& field){ return field.input.getText().isNotEmpty(); });
    }
    std::int64_t number(std::size_t index) const {
        const auto entered = static_cast<std::int64_t>(fields[index].input.getText().getLargeIntValue());
        if(index==0&&patternMeasures_)return std::clamp<std::int64_t>(entered,1,UINT16_MAX);
        const auto& initial = model_.initial();
        // Keep an existing music-time length that predates the three-digit editor.
        if (index == 0 && !initial.milliseconds && entered == initial.measures) return entered;
        return std::clamp(entered, minimum(index), maximum(index));
    }
    std::int64_t clockMilliseconds() const {
        return std::min(number(1) * clockUnits[0] + number(2) * clockUnits[1] + number(3), clockLimit_);
    }
    void step(std::size_t index, int delta) {
        auto& field = fields[index];
        field.input.grabKeyboardFocus();
        if (isClockField(index)) {
            showClock(std::clamp(clockMilliseconds() + delta * clockUnits[index - 1],
                std::int64_t{0}, clockLimit_));
        } else if (index == extensionIndex) {
            const auto value = number(index);
            const auto size = maximum(index) + 1;
            field.setValue((value + delta + size) % size);
        } else {
            const auto value = number(index);
            if (value <= maximum(index) || delta < 0)
                field.setValue(std::clamp(value + delta, minimum(index), maximum(index)));
        }
        field.input.selectAll();
        validate();
    }

    void showClock(std::int64_t milliseconds) {
        fields[1].setValue(milliseconds / clockUnits[0]);
        fields[2].setValue(milliseconds / clockUnits[1] % 60);
        fields[3].setValue(milliseconds % clockUnits[1]);
    }

    void showMeasureDuration(std::optional<std::uint64_t> milliseconds) {
        clockPreview.setText(milliseconds ? "( " + segmentClockText(*milliseconds) + " )" : juce::String{},
            juce::dontSendNotification);
    }

    ModeButton measuresMode{"Number Measures"}, clockMode{"Clocktime"};
    ProducerCheckBox pickup{"Display pick-up bar"};
    std::array<NumberField, extensionIndex + 1> fields;
    std::array<juce::Label, extensionIndex + 1> labels;
    juce::Label clockPreview, measurePreview, validation;
    dm::SegmentLengthModel model_;
    const std::int64_t clockLimit_;
    const bool partOnly_;
    const unsigned patternMeasures_;
    bool initialPickup_=false;
    juce::String initialExtension_;
    ProducerDialogButton ok_{"OK"}, cancel_{"Cancel"};
};

class SegmentLengthWindow final : public juce::DialogWindow {
public:
    SegmentLengthWindow(juce::Component& owner, const producer::formats::Chunk& segment,const dm::SegmentView& view,
                        std::optional<dm::SequencePart> part,const dm::StylePart* patternPart)
        : DialogWindow(patternPart?"Set Part Length":part?"Set Extra Bar Length":"Segment Length", juce::Colour(0xffefefef), false, false),
          form_(view,bars(segment,view),part,patternPart) {
        setAssociatedComponent(&owner);
        setLookAndFeel(&owner.getLookAndFeel());
        setUsingNativeTitleBar(true);
        setContentNonOwned(&form_, true);
        centreAroundComponent(&owner, getWidth(), getHeight());
        form_.onAccept = [this]{
            result = form_.validate();
            if (result) exitModalState(1);
        };
        form_.onCancel = [this]{ closeButtonPressed(); };
        desktop::addAppOwnedWindowToDesktop(*this, "Segment length");
    }
    ~SegmentLengthWindow() override { clearContentComponent(); }
    void focusLength() { form_.focusLength(); }
    std::optional<dm::SegmentLengthChoice> result;

private:
    static std::vector<dm::PatternExtraBars> bars(const producer::formats::Chunk& segment,const dm::SegmentView& view){
        std::vector<dm::PatternExtraBars> result;
        for(const auto& part:dm::inspectSequenceParts(segment,view))
            result.push_back({part.extensionBars,part.pickupBars!=0});
        for(const auto& track:view.tracks)if(track.classId==dm::patternTrackClass)
            for(const auto& part:dm::inspectStyle(dm::patternTrackAt(segment,track.index)).parts)result.push_back(part.extraBars);
        return result;
    }
    void closeButtonPressed() override { exitModalState(0); }
    bool keyPressed(const juce::KeyPress& key) override {
        if (key == juce::KeyPress::returnKey) { form_.onAccept(); return true; }
        if (key == juce::KeyPress::escapeKey) { closeButtonPressed(); return true; }
        return DialogWindow::keyPressed(key);
    }
    SegmentLengthForm form_;
};

class SequenceControllerForm final : public juce::Component {
public:
    explicit SequenceControllerForm(const std::vector<music::Controller>& existing) {
        setSize(382, 118);
        explanation_.setText("Specify the type of Control Change\nto be used in this track:", juce::dontSendNotification);
        parameterLabel_.setText("RPN/NRPN Type:", juce::dontSendNotification);
        for (auto* label : {&explanation_, &parameterLabel_, &parameterName_}) {
            label->setFont(juce::FontOptions(11.0f));
            label->setBorderSize({0, 0, 0, 0});
        }
        selector_.setTitle("Controller");
        const auto addChoice = [&](music::Controller controller, juce::String label, int id) {
            if (std::find(existing.begin(), existing.end(), controller) == existing.end()) label += " - create";
            selector_.addItem(label, id);
        };
        const char* specialNames[]{"PBend", "Mono AT", "Poly AT", "RPN", "NRPN"};
        for (std::size_t i = 0; i < specialTypes.size(); ++i)
            addChoice({specialTypes[i], 0, 0}, specialNames[i], static_cast<int>(i) + 1);
        const char* firstNames[]{"", " Mod Wheel", " Breath Controller", "", " Foot Controller",
            " PortamentoTime", "", " Volume", " Balance", "", " Pan", " Expression Controller"};
        for (int number = 0; number < 128; ++number) {
            const auto suffix = number < static_cast<int>(std::size(firstNames)) ? firstNames[number] :
                number == 64 ? " Sustain" : "";
            addChoice({4, static_cast<std::uint8_t>(number), 0}, juce::String(number) + suffix, number + 6);
        }
        selector_.setSelectedId(1, juce::dontSendNotification);
        selector_.setExplicitFocusOrder(1);
        selector_.onChange = [this]{ update(); };
        parameter_.setTitle("RPN/NRPN Type");
        parameter_.setFont(juce::FontOptions(11.0f));
        parameter_.setIndents(3, 0);
        parameter_.setInputRestrictions(5, "0123456789");
        parameter_.setSelectAllWhenFocused(true);
        parameter_.setText("0", false);
        parameter_.setExplicitFocusOrder(2);
        parameter_.onTextChange = [this]{ update(); };
        for (auto* button : {&up_, &down_}) {
            const int delta = button == &up_ ? 1 : -1;
            button->setTitle(delta > 0 ? "Increase RPN/NRPN Type" : "Decrease RPN/NRPN Type");
            button->setWantsKeyboardFocus(false);
            button->setRepeatSpeed(400, 100);
            button->onClick = [this, delta]{
                const int value = std::clamp(parameter_.getText().getIntValue(), 0, 16383);
                parameter_.grabKeyboardFocus();
                parameter_.setText(juce::String(std::clamp(value + delta, 0, 16383)), false);
                parameter_.selectAll();
                update();
            };
        }
        ok_.setExplicitFocusOrder(3);
        cancel_.setExplicitFocusOrder(4);
        ok_.isDefault = [this]{ return !cancel_.hasKeyboardFocus(false); };
        cancel_.isDefault = [this]{ return cancel_.hasKeyboardFocus(false); };
        ok_.onClick = [this]{ onAccept(); };
        cancel_.onClick = [this]{ onCancel(); };
        for (auto* child : std::initializer_list<juce::Component*>{&explanation_, &selector_,
            &parameterLabel_, &parameter_, &parameterName_, &up_, &down_, &ok_, &cancel_})
            addAndMakeVisible(child);
        resized();
        update();
    }

    std::optional<music::Controller> selected() const {
        const int id = selector_.getSelectedId();
        if (id >= 6 && id <= 133) return music::Controller{4, static_cast<std::uint8_t>(id - 6), 0};
        if (id < 1 || id > 5) return {};
        const auto type = specialTypes[static_cast<std::size_t>(id - 1)];
        if (id < 4) return music::Controller{type, 0, 0};
        const auto value = parameter_.getText().getIntValue();
        if (parameter_.getText().isEmpty() || value > 16383) return {};
        return music::Controller{type, 0, static_cast<std::uint16_t>((value / 128) * 256 + value % 128)};
    }

    void focusController() { selector_.grabKeyboardFocus(); }
    std::function<void()> onAccept, onCancel;

private:
    void resized() override {
        explanation_.setBounds(20, 8, 250, 28);
        selector_.setBounds(20, 39, 244, 18);
        parameterLabel_.setBounds(20, 69, 244, 16);
        parameter_.setBounds(20, 88, 45, 16);
        up_.setBounds(65, 88, 16, 8);
        down_.setBounds(65, 96, 16, 8);
        parameterName_.setBounds(89, 88, 180, 16);
        ok_.setBounds(288, 6, 81, 21);
        cancel_.setBounds(288, 36, 81, 21);
    }

    void update() {
        const int id = selector_.getSelectedId();
        const bool showParameter = id == 4 || id == 5;
        for (auto* child : std::initializer_list<juce::Component*>{&parameterLabel_, &parameter_, &parameterName_, &up_, &down_})
            child->setVisible(showParameter);
        const auto controller = selected();
        ok_.setEnabled(controller.has_value());
        parameterName_.setText(!controller ? "Enter a number from 0 to 16383" :
            controller->type == 7 && controller->parameter == 0 ? "Pitch Bend Range" : "",
            juce::dontSendNotification);
    }

    static constexpr std::array<std::uint8_t, 5> specialTypes{3, 5, 6, 7, 8};
    juce::Label explanation_, parameterLabel_, parameterName_;
    ProducerListComboBox selector_{12, 17};
    ProducerInsetTextEditor parameter_;
    ProducerSpinButton up_{true}, down_{false};
    ProducerDialogButton ok_{"OK"}, cancel_{"Cancel"};
};

class SequenceControllerWindow final : public juce::DialogWindow {
public:
    SequenceControllerWindow(juce::Component& owner, const std::vector<music::Controller>& existing)
        : DialogWindow("Add New CC Track", juce::Colour(0xffefefef), false, false), form(existing) {
        setAssociatedComponent(&owner);
        setLookAndFeel(&owner.getLookAndFeel());
        setUsingNativeTitleBar(true);
        setContentNonOwned(&form, true);
        centreAroundComponent(&owner, getWidth(), getHeight());
        form.onAccept = [this]{ if (form.selected()) exitModalState(1); };
        form.onCancel = [this]{ closeButtonPressed(); };
        desktop::addAppOwnedWindowToDesktop(*this, "Sequence controllers");
    }

    ~SequenceControllerWindow() override { clearContentComponent(); }
    SequenceControllerForm form;

private:
    void closeButtonPressed() override { exitModalState(0); }
    bool keyPressed(const juce::KeyPress& key) override {
        if (key == juce::KeyPress::returnKey) { form.onAccept(); return true; }
        if (key == juce::KeyPress::escapeKey) { closeButtonPressed(); return true; }
        return DialogWindow::keyPressed(key);
    }
};

struct TrackChoice {
    const char* name;
    std::optional<dm::TrackType> type;
    bool wave = false;
};
constexpr TrackChoice trackChoices[]{
    {"Band Track", dm::TrackType::bands}, {"Chord Track", dm::TrackType::chords},
    {"Chordmap Track", dm::TrackType::chordMaps}, {"Groove Track", dm::TrackType::commands},
    {"Lyric Track", dm::TrackType::lyrics}, {"Marker Track", dm::TrackType::markers},
    {"Mute Track", dm::TrackType::mutes}, {"Parameter Control Track", dm::TrackType::parameters},
    {"Pattern Track", dm::TrackType::patterns}, {"Script Track", dm::TrackType::scripts},
    {"Segment Trigger Track", dm::TrackType::segmentRefs}, {"Sequence Track", dm::TrackType::sequence},
    {"Signpost Track", dm::TrackType::signposts}, {"Style Track", dm::TrackType::styles},
    {"Tempo Track", dm::TrackType::tempo}, {"TimeSig Track", dm::TrackType::meter},
    {"Wave Track", {}, true}
};
bool available(int row) { return trackChoices[row].type.has_value() || trackChoices[row].wave; }

class PatternLengthWindow final : public juce::DialogWindow, private juce::KeyListener {
public:
    PatternLengthWindow(juce::Component& owner, unsigned initial)
        : DialogWindow("Set Pattern Length",juce::Colour(0xffefefef),false,false),
          maximum(std::max(999u,initial)) {
        form.setSize(270,68);
        for(auto* control:std::initializer_list<juce::Component*>{&label,&measures,&up,&down,&ok,&cancel})
            form.addAndMakeVisible(*control);
        label.setFont(juce::FontOptions(11.0f));
        label.setBorderSize({});
        label.setBounds(10,24,61,17);
        measures.setFont(juce::FontOptions(11.0f));
        measures.setTitle("Measures");
        measures.setIndents(3,1);
        measures.setColour(juce::TextEditor::highlightColourId,juce::Colour(0xff0066b8));
        measures.setColour(juce::TextEditor::highlightedTextColourId,juce::Colours::white);
        measures.setSelectAllWhenFocused(true);
        measures.setInputRestrictions(static_cast<int>(juce::String(maximum).length()),"0123456789");
        measures.setText(juce::String(initial),false);
        measures.setBounds(73,24,31,16);
        measures.setExplicitFocusOrder(1);
        measures.addKeyListener(this);
        measures.onTextChange=[this]{ok.setEnabled(value().has_value());};
        measures.onReturnKey=[this]{accept();};
        measures.onEscapeKey=[this]{closeButtonPressed();};
        up.setBounds(104,24,16,8);
        down.setBounds(104,32,16,8);
        up.setTitle("Increase Measures");
        down.setTitle("Decrease Measures");
        for(auto* spin:{&up,&down}){
            spin->setWantsKeyboardFocus(false);
            spin->setMouseClickGrabsKeyboardFocus(false);
            spin->setRepeatSpeed(400,100);
        }
        up.onClick=[this]{step(1);};
        down.onClick=[this]{step(-1);};
        ok.setBounds(188,9,70,21);
        cancel.setBounds(188,34,70,21);
        ok.setExplicitFocusOrder(2);
        cancel.setExplicitFocusOrder(3);
        ok.isDefault=[this]{return !cancel.hasKeyboardFocus(false);};
        cancel.isDefault=[this]{return cancel.hasKeyboardFocus(false);};
        ok.onClick=[this]{accept();};
        cancel.onClick=[this]{closeButtonPressed();};
        setAssociatedComponent(&owner);
        setLookAndFeel(&owner.getLookAndFeel());
        setUsingNativeTitleBar(true);
        setResizeLimits(270,96,270,32768);
        setContentNonOwned(&form,true);
        centreAroundComponent(&owner,getWidth(),getHeight());
        desktop::addAppOwnedWindowToDesktop(*this, "Pattern length");
    }
    ~PatternLengthWindow() override {clearContentComponent();}
    std::optional<unsigned> value() const {
        const auto number=measures.getText().getIntValue();
        if(number<1||static_cast<unsigned>(number)>maximum)return {};
        return static_cast<unsigned>(number);
    }
    void focusMeasures(){
        measures.grabKeyboardFocus();
        measures.selectAll();
    }
private:
    void closeButtonPressed() override {exitModalState(0);}
    void accept(){if(value())exitModalState(1);}
    void step(int delta){
        measures.setText(juce::String(std::clamp(measures.getText().getIntValue()+delta,1,static_cast<int>(maximum))),false);
        ok.setEnabled(true);
        focusMeasures();
    }
    bool keyPressed(const juce::KeyPress& key,juce::Component*) override {
        if(key==juce::KeyPress::upKey){step(1);return true;}
        if(key==juce::KeyPress::downKey){step(-1);return true;}
        return false;
    }
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::escapeKey){closeButtonPressed();return true;}
        if(key==juce::KeyPress::returnKey){
            if(cancel.hasKeyboardFocus(false))closeButtonPressed();else accept();
            return true;
        }
        return DialogWindow::keyPressed(key);
    }
    const unsigned maximum;
    juce::Component form;
    juce::Label label{"","Measures:"};
    ProducerInsetTextEditor measures;
    ProducerSpinButton up{true},down{false};
    ProducerDialogButton ok{"OK"},cancel{"Cancel"};
};

class TimeSignatureForm final : public juce::Component, private juce::KeyListener {
public:
    TimeSignatureForm(dm::StyleMeter meter,bool pattern)
        : maximumBeats(std::max(pattern?100u:255u,meter.beats)) {
        setSize(377,162);
        for(auto* child:std::initializer_list<juce::Component*>{&beatsLabel,&beatLabel,&divisionsLabel,&beats,&up,&down,&beat,&divisions,&ok,&cancel})
            addAndMakeVisible(*child);
        for(auto* label:{&beatsLabel,&beatLabel,&divisionsLabel}){
            label->setFont(juce::FontOptions(11.0f));
            label->setBorderSize({});
        }
        beats.setTitle("Beats Per Measure");
        beats.setFont(juce::FontOptions(11.0f));
        beats.setIndents(3,1);
        if(pattern){
            beats.setColour(juce::TextEditor::highlightColourId,juce::Colour(0xff0066b8));
            beats.setColour(juce::TextEditor::highlightedTextColourId,juce::Colours::white);
        }
        beats.setInputRestrictions(3,"0123456789");
        beats.setSelectAllWhenFocused(true);
        beats.setText(juce::String(meter.beats),false);
        beats.onTextChange=[this]{validate();};
        beats.addKeyListener(this);
        up.setTitle("Increase Beats Per Measure");down.setTitle("Decrease Beats Per Measure");
        for(auto* spin:{&up,&down}){
            spin->setWantsKeyboardFocus(false);
            spin->setMouseClickGrabsKeyboardFocus(false);
            spin->setRepeatSpeed(400,100);
        }
        up.onClick=[this]{step(1);};down.onClick=[this]{step(-1);};
        beat.setTitle("Beat");
        for(const auto denominator:{1,2,4,8,16,32})beat.addItem(juce::String(denominator),denominator);
        if(meter.denominator>32)beat.addItem(juce::String(meter.denominator),meter.denominator);
        beat.setSelectedId(meter.denominator,juce::dontSendNotification);
        beat.onChange=[this]{divisions.repaint();};
        divisions.setTitle("Divide Beat into");
        for(int count=1;count<=9;++count)divisions.addItem(juce::String(count),count);
        if(pattern&&meter.grids>9)divisions.addItem(juce::String(meter.grids),static_cast<int>(meter.grids));
        divisions.paintValue=[this](auto& g,auto area,const auto& text,auto ink){
            drawProducerBeatDivision(g,area,text.getIntValue(),beat.getSelectedId(),ink);
        };
        if(pattern){
            divisions.setSelectedId(static_cast<int>(meter.grids),juce::dontSendNotification);
        }else{
            divisions.setEditableText(true);
            for(auto* child:divisions.getChildren())if(auto* label=dynamic_cast<juce::Label*>(child)){
                label->setColour(juce::Label::textWhenEditingColourId,juce::Colours::black);
                label->setColour(juce::Label::backgroundWhenEditingColourId,juce::Colours::white);
            }
            divisions.setText(juce::String(meter.grids),juce::dontSendNotification);
        }
        divisions.onChange=[this]{validate();};
        ok.isDefault=[this]{return !cancel.hasKeyboardFocus(false);};
        cancel.isDefault=[this]{return cancel.hasKeyboardFocus(false);};
        ok.onClick=[this]{if(onAccept)onAccept();};
        cancel.onClick=[this]{if(onCancel)onCancel();};
        beats.setExplicitFocusOrder(1);beat.setExplicitFocusOrder(2);divisions.setExplicitFocusOrder(3);
        ok.setExplicitFocusOrder(4);cancel.setExplicitFocusOrder(5);
        validate();
    }
    std::optional<dm::StyleMeter> value() const {
        const auto text=divisions.getText().trim();
        if(text.isEmpty()||!text.containsOnly("0123456789")||text.length()>5)return {};
        const auto grids=text.getIntValue();
        const auto count=beats.getText().getIntValue();
        const auto denominator=beat.getSelectedId();
        if(grids<1||grids>65535||count<1||static_cast<unsigned>(count)>maximumBeats||denominator<1)return {};
        return dm::StyleMeter{static_cast<unsigned>(count),static_cast<unsigned>(denominator),static_cast<unsigned>(grids)};
    }
    void focusBeats(){beats.grabKeyboardFocus();beats.selectAll();}
    std::function<void()> onAccept,onCancel;
private:
    using juce::Component::keyPressed;
    bool keyPressed(const juce::KeyPress& key,juce::Component*) override {
        if(key==juce::KeyPress::upKey){step(1);return true;}
        if(key==juce::KeyPress::downKey){step(-1);return true;}
        if(key==juce::KeyPress::escapeKey){if(onCancel)onCancel();return true;}
        if(key==juce::KeyPress::returnKey){if(onAccept)onAccept();return true;}
        return false;
    }
    void validate(){ok.setEnabled(value().has_value());}
    void step(int delta){
        beats.setText(juce::String(std::clamp(beats.getText().getIntValue()+delta,1,static_cast<int>(maximumBeats))),false);
        focusBeats();
        validate();
    }
    void paint(juce::Graphics& output) override {
        paintClassicControl(output, getLocalBounds(), "Time signature dialog frames", [&](juce::Graphics& g) {
            const auto background = juce::Colour(0xffefefef);
            g.fillAll(background);
            const auto frame = [&](juce::Rectangle<int> area, const juce::String& caption) {
                g.setColour(juce::Colours::white);
                g.drawRect(area.translated(1, 1));
                g.setColour(juce::Colour(0xffa0a0a0));
                g.drawRect(area);
                const juce::Font font(juce::FontOptions(11.0f));
                const auto width = juce::GlyphArrangement::getStringWidthInt(font, caption) + 6;
                const juce::Rectangle<int> title(area.getX() + 7, area.getY() - 6, width, 12);
                g.setColour(background);
                g.fillRect(title);
                g.setColour(juce::Colours::black);
                g.setFont(font);
                g.drawText(caption, title.reduced(2, 0), juce::Justification::centredLeft);
            };
            frame({12, 14, 240, 67}, "Time Signature");
            frame({12, 106, 240, 43}, "Grid");
        });
    }
    void resized() override {
        beatsLabel.setBounds(47,32,110,16);beats.setBounds(162,32,38,16);
        up.setBounds(200,32,16,8);down.setBounds(200,40,16,8);
        beatLabel.setBounds(47,55,110,17);beat.setBounds(162,55,54,18);
        divisionsLabel.setBounds(47,123,110,17);divisions.setBounds(159,123,54,24);
        ok.setBounds(293,14,70,21);cancel.setBounds(293,40,70,21);
    }
    const unsigned maximumBeats;
    juce::Label beatsLabel{"","Beats Per Measure:"},beatLabel{"","Beat:"},divisionsLabel{"","Divide Beat into:"};
    ProducerInsetTextEditor beats;
    ProducerSpinButton up{true},down{false};
    ProducerClassicComboBox beat;
    ProducerListComboBox divisions{20,7,true};
    ProducerDialogButton ok{"OK"},cancel{"Cancel"};
};

class TimeSignatureWindow final : public juce::DialogWindow {
public:
    TimeSignatureWindow(juce::Component& owner,dm::StyleMeter meter,bool pattern)
        : DialogWindow(pattern?"Set Part Time Signature and Grid":"Change Time Signature",
                       juce::Colour(0xffefefef),false,false),form(meter,pattern){
        setAssociatedComponent(&owner);
        setLookAndFeel(&owner.getLookAndFeel());
        setUsingNativeTitleBar(true);
        setContentNonOwned(&form,true);
        centreAroundComponent(&owner,getWidth(),getHeight());
        form.onAccept=[this]{if(form.value())exitModalState(1);};
        form.onCancel=[this]{closeButtonPressed();};
        desktop::addAppOwnedWindowToDesktop(*this, "Time signature");
    }
    ~TimeSignatureWindow() override {clearContentComponent();}
    TimeSignatureForm form;
private:
    void closeButtonPressed() override {exitModalState(0);}
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::escapeKey){closeButtonPressed();return true;}
        if(key==juce::KeyPress::returnKey){form.onAccept();return true;}
        return DialogWindow::keyPressed(key);
    }
};

class SegmentTrackForm final : public juce::Component, private juce::ListBoxModel, private juce::KeyListener {
public:
    SegmentTrackForm() {
        setSize(310, 266);
        list_.setTitle(TRANS("Track types"));
        list_.setRowHeight(12);
        list_.setOutlineThickness(1);
        list_.setMultipleSelectionEnabled(true);
        list_.setColour(juce::ListBox::backgroundColourId, juce::Colours::white);
        list_.addKeyListener(this);
        list_.setExplicitFocusOrder(1);
        ok_.setExplicitFocusOrder(2);
        cancel_.setExplicitFocusOrder(3);
        addAndMakeVisible(list_);
        addAndMakeVisible(ok_);
        addAndMakeVisible(cancel_);
        ok_.isDefault = [this]{ return !cancel_.hasKeyboardFocus(false); };
        cancel_.isDefault = [this]{ return cancel_.hasKeyboardFocus(false); };
        ok_.onClick = [this]{ onAccept(); };
        cancel_.onClick = [this]{ onCancel(); };
        list_.selectRow(0);
    }

    std::function<void()> onAccept, onCancel;

    bool hasSelection() const { return list_.getNumSelectedRows() != 0; }
    std::vector<int> selected() const {
        std::vector<int> result;
        for (int i = 0; i < list_.getNumSelectedRows(); ++i) result.push_back(list_.getSelectedRow(i));
        return result;
    }
    void focusList() { list_.grabKeyboardFocus(); }

private:
    void resized() override {
        list_.setBounds(13, 9, 175, 246);
        ok_.setBounds(208, 9, 88, 21);
        cancel_.setBounds(208, 36, 88, 21);
    }
    int getNumRows() override { return static_cast<int>(std::size(trackChoices)); }
    void selectedRowsChanged(int) override {
        if (!selectingRange_) keyboardRange_.reset();
        for (int row = 0; row < getNumRows(); ++row)
            if (!available(row) && list_.isRowSelected(row)) list_.deselectRow(row);
        ok_.setEnabled(hasSelection());
        list_.repaint();
    }
    juce::String getNameForRow(int row) override {
        const auto name = TRANS(trackChoices[row].name);
        return available(row) ? name : name + " (" + TRANS("Unavailable") + ")";
    }
    void paintListBoxItem(int row, juce::Graphics& output, int width, int height, bool selected) override {
        const auto enabled = available(row);
        paintClassicControl(output, {0, 0, width, height}, "New track choice rows", [&](juce::Graphics& g) {
            if (selected && enabled) g.fillAll(juce::Colour(0xff0066b8));
            g.setColour(enabled ? (selected ? juce::Colours::white : juce::Colours::black) : juce::Colours::grey);
            g.setFont(juce::FontOptions(11.0f));
            g.drawText(getNameForRow(row), 2, 0, width - 4, height, juce::Justification::centredLeft);
        });
    }

    using juce::Component::keyPressed;
    bool keyPressed(const juce::KeyPress& key, juce::Component*) override {
        if (key == juce::KeyPress::returnKey) {
            onAccept();
            return true;
        }
        const bool up = key.isKeyCode(juce::KeyPress::upKey);
        const bool down = key.isKeyCode(juce::KeyPress::downKey);
        const int current = list_.getLastRowSelected();
        if (!(up || down) || !key.getModifiers().isShiftDown() || current < 0) return false;

        const int target = std::clamp(current + (up ? -1 : 1), 0, getNumRows() - 1);
        if (current == target) return true;
        if (!keyboardRange_) keyboardRange_ = KeyboardRange{current, list_.getSelectedRows()};

        const int anchor = keyboardRange_->anchor;
        auto rows = keyboardRange_->initialRows;
        rows.addRange({std::min(anchor, target), std::max(anchor, target) + 1});
        // Select the endpoint last so the list moves its keyboard focus to that row.
        rows.removeRange({target, target + 1});
        const juce::ScopedValueSetter selectingRange(selectingRange_, true);
        list_.setSelectedRows(rows, juce::dontSendNotification);
        list_.selectRow(target, false, false);
        return true;
    }

    struct KeyboardRange {
        int anchor;
        juce::SparseSet<int> initialRows;
    };
    std::optional<KeyboardRange> keyboardRange_;
    bool selectingRange_ = false;
    ProducerDialogButton ok_{"OK"}, cancel_{TRANS("Cancel")};
    ProducerChoiceList list_{TRANS("Track types"), this};
};

class SegmentTracksWindow final : public juce::DialogWindow {
public:
    SegmentTracksWindow(juce::Component& owner, const juce::String& name)
        : DialogWindow(TRANS("%s - Add New Tracks").replaceFirstOccurrenceOf("%s", name),
                       juce::Colour(0xffefefef), false, false) {
        setAssociatedComponent(&owner);
        setLookAndFeel(&owner.getLookAndFeel());
        setUsingNativeTitleBar(true);
        setContentNonOwned(&form_, true);
        centreAroundComponent(&owner, getWidth(), getHeight());
        form_.onAccept = [this]{ if (form_.hasSelection()) exitModalState(1); };
        form_.onCancel = [this]{ closeButtonPressed(); };
        desktop::addAppOwnedWindowToDesktop(*this, "Segment tracks");
    }
    ~SegmentTracksWindow() override { clearContentComponent(); }

    std::vector<int> selected() const { return form_.selected(); }
    void focusList() { form_.focusList(); }

private:
    void closeButtonPressed() override { exitModalState(0); }
    bool keyPressed(const juce::KeyPress& key) override {
        if (key == juce::KeyPress::escapeKey) { closeButtonPressed(); return true; }
        return DialogWindow::keyPressed(key);
    }
    SegmentTrackForm form_;
};

}

namespace {
std::unique_ptr<juce::DialogWindow> openLengthDialog(juce::Component& owner, const producer::formats::Chunk& segment,
    std::optional<dm::SequencePart> part,std::function<void(std::optional<dm::SegmentLengthChoice>)> finished,
    const dm::StylePart* patternPart=nullptr) {
    auto window = std::make_unique<SegmentLengthWindow>(owner,segment,dm::inspectSegment(segment),part,patternPart);
    window->enterModalState(true, juce::ModalCallbackFunction::create(
        [safe = juce::Component::SafePointer(window.get()), finished = std::move(finished)](int choice) {
            if (!safe) return;
            const auto result = choice == 1 ? safe->result : std::nullopt;
            safe->setVisible(false);
            finished(result);
        }), false);
    window->focusLength();
    return window;
}
}

std::unique_ptr<juce::DialogWindow> segmentLengthDialog(juce::Component& owner, const producer::formats::Chunk& segment,
    std::function<void(std::optional<dm::SegmentLengthChoice>)> finished) {
    return openLengthDialog(owner,segment,{},std::move(finished));
}

std::unique_ptr<juce::DialogWindow> sequenceExtraBarsDialog(juce::Component& owner, const producer::formats::Chunk& segment,
    const dm::SequencePart& part,std::function<void(std::optional<dm::SequenceExtraBarsChange>)> finished) {
    return openLengthDialog(owner,segment,part,[finished=std::move(finished)](auto choice){
        if(!choice){finished(std::nullopt);return;}
        finished(dm::SequenceExtraBarsChange{choice->extensionBars,choice->displayPickupBar});
    });
}
std::unique_ptr<juce::DialogWindow> patternPartLengthDialog(juce::Component& owner,const producer::formats::Chunk& segment,
    const dm::StylePart& part,std::function<void(std::optional<dm::SegmentLengthChoice>)> finished){
    return openLengthDialog(owner,segment,{},std::move(finished),&part);
}

std::unique_ptr<juce::DialogWindow> segmentTracksDialog(juce::Component& owner, const juce::String& name,
    std::function<void(std::optional<std::vector<int>>)> finished) {
    auto window = std::make_unique<SegmentTracksWindow>(owner, name);
    window->enterModalState(true, juce::ModalCallbackFunction::create(
        [safe = juce::Component::SafePointer(window.get()), finished = std::move(finished)](int choice) {
            if (!safe) return;
            auto selected = choice == 1 ? std::optional(safe->selected()) : std::nullopt;
            safe->setVisible(false);
            finished(std::move(selected));
        }), false);
    window->focusList();
    return window;
}

std::unique_ptr<juce::DialogWindow> sequenceControllerDialog(juce::Component& owner,
    const std::vector<music::Controller>& existing, std::function<void(std::optional<music::Controller>)> finished) {
    auto window = std::make_unique<SequenceControllerWindow>(owner, existing);
    window->enterModalState(true, juce::ModalCallbackFunction::create(
        [safe = juce::Component::SafePointer(window.get()), finished = std::move(finished)](int choice) {
            if (!safe) return;
            const auto selected = choice == 1 ? safe->form.selected() : std::nullopt;
            safe->setVisible(false);
            finished(selected);
        }), false);
    window->form.focusController();
    return window;
}

static std::unique_ptr<juce::DialogWindow> openTimeSignatureDialog(juce::Component& owner,dm::StyleMeter meter,bool pattern,
    std::function<void(std::optional<dm::StyleMeter>)> finished){
    auto window=std::make_unique<TimeSignatureWindow>(owner,meter,pattern);
    auto* dialog=window.get();
    dialog->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer(dialog),finished=std::move(finished)](int result){
            if(!safe)return;
            const auto value=result==1?safe->form.value():std::nullopt;
            safe->setVisible(false);
            finished(value);
        }),false);
    dialog->form.focusBeats();
    return window;
}

std::unique_ptr<juce::DialogWindow> timeSignatureDialog(juce::Component& owner,music::Meter meter,
    std::function<void(std::optional<music::Meter>)> finished){
    return openTimeSignatureDialog(owner,{meter.beats,meter.denominator,meter.grids},false,
        [time=meter.time,finished=std::move(finished)](const auto& value){
            if(!value){finished(std::nullopt);return;}
            finished(music::Meter{time,static_cast<std::uint8_t>(value->beats),
                static_cast<std::uint8_t>(value->denominator),static_cast<std::uint16_t>(value->grids)});
        });
}

std::unique_ptr<juce::DialogWindow> patternMeterDialog(juce::Component& owner,dm::StyleMeter meter,
    std::function<void(std::optional<dm::StyleMeter>)> finished){
    return openTimeSignatureDialog(owner,meter,true,std::move(finished));
}

std::unique_ptr<juce::DialogWindow> patternLengthDialog(juce::Component& owner,unsigned measures,
    std::function<void(std::optional<unsigned>)> finished){
    auto window=std::make_unique<PatternLengthWindow>(owner,measures);
    window->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer(window.get()),finished=std::move(finished)](int result){
            if(!safe)return;
            const auto value=result==1?safe->value():std::nullopt;
            safe->setVisible(false);
            finished(value);
        }),false);
    window->focusMeasures();
    return window;
}

void addSelectedSegmentTracks(producer::formats::Chunk& root, std::vector<int> rows, bool initial) {
    // Initial setup puts Chords before Bands when the two are selected together.
    if (initial && rows.size() >= 2 && trackChoices[rows[0]].type == dm::TrackType::bands
        && trackChoices[rows[1]].type == dm::TrackType::chords)
        std::swap(rows[0], rows[1]);
    for (const auto row : rows) {
        const auto& choice = trackChoices[row];
        if (choice.wave) dm::addWaveTrack(root,false);
        else if (choice.type) {
            const auto type = *choice.type;
            const bool allGroups = type == dm::TrackType::tempo || type == dm::TrackType::scripts;
            const auto track = dm::addTrack(root, type, allGroups ? UINT32_MAX : 1);
            if (*choice.type == dm::TrackType::bands) dm::deleteBandEvent(root, {track, 0});
            if (*choice.type == dm::TrackType::patterns) {
                auto& payload=dm::patternTrackAt(root,track);
                const auto style=dm::inspectStyle(payload);
                const auto& pattern=style.patterns.front();
                constexpr unsigned defaultMeasures=16;
                auto settings=pattern.settings;
                settings.measures=defaultMeasures;
                dm::changeStylePattern(payload,0,pattern.name,settings);
                dm::changeStylePart(payload,pattern.parts.front().part,
                    {pattern.name,settings.meter,defaultMeasures,dm::stylePlayChordScale});
                dm::setStyleVariationReset(payload,0,false);
            }
        }
    }
}
}
