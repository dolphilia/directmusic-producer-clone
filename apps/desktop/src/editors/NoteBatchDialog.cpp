#include "NoteBatchDialog.h"
#include "../appearance/ProducerLook.h"
#include <algorithm>
#include <array>

namespace desktop {
namespace {

class IntegerField final : public juce::Component {
public:
    IntegerField(const char* name, int minimum, int maximum)
        : low(minimum), high(maximum) {
        entry.setTitle(name);
        entry.setFont(juce::FontOptions(13.0f));
        entry.setColour(juce::TextEditor::textColourId,juce::Colours::black);
        entry.setColour(juce::TextEditor::backgroundColourId,juce::Colours::white);
        entry.setInputRestrictions(7,low<0?"0123456789+-":"0123456789");
        up.setTitle("Increase "+juce::String(name));
        down.setTitle("Decrease "+juce::String(name));
        up.setWantsKeyboardFocus(false);
        down.setWantsKeyboardFocus(false);
        for (auto* component : std::array<juce::Component*,3>{&entry,&up,&down})
            addAndMakeVisible(component);
        entry.onTextChange = [this]{ if (onChange) onChange(); };
        up.onClick = [this]{ step(1); };
        down.onClick = [this]{ step(-1); };
        setFocusContainerType(FocusContainerType::focusContainer);
    }

    void setValue(int value) {
        entry.setText((low<0&&value>=0?"+":"")+juce::String(value),false);
    }
    int value() const { return std::clamp(entry.getText().getIntValue(),low,high); }
    bool valid() const {
        const auto text=entry.getText();
        const auto digits=text.startsWithChar('+')||text.startsWithChar('-')?text.substring(1):text;
        return digits.isNotEmpty()&&digits.containsOnly("0123456789");
    }
    std::function<void()> onChange;

private:
    void step(int direction) {
        setValue(std::clamp(value()+direction,low,high));
        if (onChange) onChange();
    }
    void resized() override {
        auto area=getLocalBounds();
        auto spins=area.removeFromRight(16);
        entry.setBounds(area);
        up.setBounds(spins.removeFromTop(spins.getHeight()/2));
        down.setBounds(spins);
    }
    void enablementChanged() override { entry.invalidateAccessibilityHandler(); }
    ProducerInsetTextEditor entry;
    ProducerSpinButton up{true},down{false};
    const int low, high;
};

class NoteBatchWindow final : public juce::DialogWindow {
public:
    NoteBatchWindow(juce::Component& owner, NoteBatchAction action, bool hasSelection, const NoteBatchOptions& initial)
        : DialogWindow(action==NoteBatchAction::velocity?"Edit Velocity":"Quantize",juce::Colour(0xffefefef),false,false),
          velocity(action==NoteBatchAction::velocity),
          scopeBox(velocity?"Edit Velocity Target":"Quantize Target") {
        setAssociatedComponent(&owner);
        setLookAndFeel(&owner.getLookAndFeel());
        setUsingNativeTitleBar(true);
        form.setSize(436,velocity?185:194);
        form.addAndMakeVisible(scopeBox);
        scopeBox.setBounds(12,5,290,92);
        radio(selected,1,24,23,220);
        radio(part,1,24,46,220);
        radio(all,1,24,69,220);
        selected.setEnabled(hasSelection);
        switch(initial.target) {
            case NoteBatchTarget::selected: select(hasSelection?selected:part); break;
            case NoteBatchTarget::part: select(part); break;
            case NoteBatchTarget::allParts: select(all); break;
        }
        form.addAndMakeVisible(ok);
        form.addAndMakeVisible(cancel);
        ok.setBounds(326,20,97,25);
        cancel.setBounds(326,51,97,25);
        ok.isDefault = [this] { return !cancel.hasKeyboardFocus(false); };
        cancel.isDefault = [this] { return cancel.hasKeyboardFocus(false); };
        ok.onClick=[this]{ accept(); };
        cancel.onClick=[this]{ closeButtonPressed(); };
        if (velocity) initialiseVelocity(initial);
        else initialiseQuantize(initial);
        sync();
        setContentNonOwned(&form,true);
        centreAroundComponent(&owner,getWidth(),getHeight());
        desktop::addAppOwnedWindowToDesktop(*this, "Batch note edit");
    }

    ~NoteBatchWindow() override { clearContentComponent(); }
    void focusTarget() { (selected.getToggleState()?selected:all.getToggleState()?all:part).grabKeyboardFocus(); }

    NoteBatchOptions value() const {
        NoteBatchOptions result;
        result.target=all.getToggleState()?NoteBatchTarget::allParts:
            selected.getToggleState()?NoteBatchTarget::selected:NoteBatchTarget::part;
        if (velocity) {
            result.limit=limit.getToggleState();
            result.percent=percent.getToggleState();
            result.start=start.value();
            result.end=end.value();
            result.minimum=minimum.value();
            result.maximum=maximum.value();
        } else {
            result.starts=starts.getToggleState();
            result.durations=durations.getToggleState();
            result.divisions=divisions.getSelectedId();
            result.strength=strength.value();
        }
        return result;
    }

private:
    void closeButtonPressed() override { exitModalState(0); }
    void accept() { if (ok.isEnabled()) exitModalState(1); }
    bool keyPressed(const juce::KeyPress& key) override {
        if (key==juce::KeyPress::escapeKey) { closeButtonPressed(); return true; }
        if (key==juce::KeyPress::returnKey) {
            if (cancel.hasKeyboardFocus(false)) closeButtonPressed();
            else accept();
            return true;
        }
        return DialogWindow::keyPressed(key);
    }

    void radio(juce::ToggleButton& button, int group, int x, int y, int width) {
        form.addAndMakeVisible(button);
        button.setRadioGroupId(group);
        button.setBounds(x,y,width,22);
        button.onClick=[this]{ sync(); };
    }
    static void select(juce::ToggleButton& button) { button.setToggleState(true,juce::dontSendNotification); }
    void number(juce::Label& label, IntegerField& field, int x, int y, int labelWidth, int initial) {
        form.addAndMakeVisible(label);
        form.addAndMakeVisible(field);
        label.setBounds(x,y,labelWidth,23);
        field.setBounds(x+labelWidth,y,70,23);
        field.setValue(initial);
        field.onChange=[this]{ sync(); };
    }
    void initialiseVelocity(const NoteBatchOptions& initial) {
        radio(offset,2,12,109,103);
        radio(limit,2,12,150,103);
        radio(percent,3,345,104,77);
        radio(linear,3,345,126,77);
        select(offset);
        select(percent);
        number(startLabel,start,116,109,38,initial.start);
        number(endLabel,end,236,109,34,initial.end);
        number(minLabel,minimum,116,150,38,initial.minimum);
        number(maxLabel,maximum,236,150,34,initial.maximum);
    }
    void initialiseQuantize(const NoteBatchOptions& initial) {
        form.addAndMakeVisible(changeBox);
        changeBox.setBounds(12,101,290,49);
        form.addAndMakeVisible(starts);
        form.addAndMakeVisible(durations);
        starts.setBounds(24,121,115,22);
        durations.setBounds(152,121,120,22);
        starts.setToggleState(initial.starts,juce::dontSendNotification);
        durations.setToggleState(initial.durations,juce::dontSendNotification);
        form.addAndMakeVisible(divisionLabel);
        divisionLabel.setBounds(12,159,105,23);
        form.addAndMakeVisible(divisions);
        divisions.setBounds(118,159,88,23);
        divisions.setTitle("Divide Beat into");
        for (int count=1;count<=24;++count) {
            juce::String label(count);
            switch (count) {
                case 1: label+=juce::String::fromUTF8("   ♩"); break;
                case 2: case 3: label+=juce::String::fromUTF8("   ♪"); break;
                case 4: case 6: label+=juce::String::fromUTF8("   ♬"); break;
                default: break;
            }
            divisions.addItem(label,count);
        }
        divisions.setSelectedId(initial.divisions,juce::dontSendNotification);
        number(strengthLabel,strength,221,159,62,initial.strength);
    }
    void sync() {
        if (!velocity) { ok.setEnabled(strength.valid()); return; }
        const bool limiting=limit.getToggleState();
        for (auto* field : std::array<juce::Component*,6>{&start,&end,&startLabel,&endLabel,&percent,&linear})
            field->setEnabled(!limiting);
        for (auto* field : std::array<juce::Component*,4>{&minimum,&maximum,&minLabel,&maxLabel})
            field->setEnabled(limiting);
        ok.setEnabled(limiting?(minimum.valid()&&maximum.valid()&&minimum.value()<=maximum.value()):
                     (start.valid()&&end.valid()));
    }

    const bool velocity;
    juce::Component form;
    ProducerGroupFrame scopeBox, changeBox{"Change"};
    ProducerRadioButton selected{"Selected Notes"},part{"Part"},all{"All Parts in Sequence"};
    ProducerDialogButton ok{"OK"},cancel{"Cancel"};
    ProducerRadioButton offset{"Offset"},limit{"Limit Range"},percent{"%"},linear{"linear"};
    juce::Label startLabel{"","Start"},endLabel{"","End"},minLabel{"","Min"},maxLabel{"","Max"};
    IntegerField start{"Start Offset",-1000,1000},end{"End Offset",-1000,1000};
    IntegerField minimum{"Min Velocity",1,127},maximum{"Max Velocity",1,127};
    ProducerCheckBox starts{"Start Time(s)"},durations{"Duration(s)"};
    juce::Label divisionLabel{"","Divide Beat into"},strengthLabel{"","Strength"};
    juce::ComboBox divisions;
    IntegerField strength{"Strength",0,100};
};

}

std::unique_ptr<juce::DialogWindow> showNoteBatchDialog(juce::Component& owner, NoteBatchAction action,
    bool hasSelection, const NoteBatchOptions& initial, std::function<void(std::optional<NoteBatchOptions>)> finished) {
    auto window=std::make_unique<NoteBatchWindow>(owner,action,hasSelection,initial);
    window->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer(window.get()),finished=std::move(finished)](int result){
            if (!safe) return;
            const auto value=result==1?std::optional(safe->value()):std::nullopt;
            safe->setVisible(false);
            finished(value);
        }),false);
    window->focusTarget();
    return window;
}

}
