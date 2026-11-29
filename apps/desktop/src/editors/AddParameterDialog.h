#pragma once

#include "../appearance/ProducerLook.h"
#include "../appearance/ReskiaRaster.h"
#include <producer/formats/param_control.h>
#include <algorithm>
#include <array>
#include <optional>
#include <utility>
#include <vector>

class AddParameterDialog final : public juce::DialogWindow {
public:
    struct Object {
        juce::String name,channels;
        juce::StringArray parameters;
        std::size_t tool=0;
        std::uint32_t channel=0;
        bool canAdd=false;
        std::optional<producer::formats::directmusic::ParamTarget> effect;
    };
    struct Stage {
        juce::String name;
        std::uint32_t id;
        std::vector<Object> tools,effects;
    };
    struct Choice {
        const Object& object;
        std::uint32_t parameter;
    };

    AddParameterDialog(juce::Component& owner,std::array<Stage,3> stages,bool startWithTools)
        : DialogWindow("Add Parameter",juce::Colour(0xffefefef),false,false),stages_(std::move(stages)) {
        setAssociatedComponent(&owner);
        setLookAndFeel(&owner.getLookAndFeel());
        setUsingNativeTitleBar(true);
        form_.setSize(396,190);
        for(auto* component:std::initializer_list<juce::Component*>{&dmos_,&tools_,&stage_,&object_,&channels_,&parameter_,&ok_,&cancel_})
            form_.addAndMakeVisible(*component);
        dmos_.setRadioGroupId(1);
        tools_.setRadioGroupId(1);
        dmos_.setBounds(122,4,76,20);
        tools_.setBounds(223,4,76,20);
        dmos_.setExplicitFocusOrder(1);
        tools_.setExplicitFocusOrder(2);
        (startWithTools?tools_:dmos_).setToggleState(true,juce::dontSendNotification);
        dmos_.moveSelection=[this](int){tools_.triggerClick();tools_.grabKeyboardFocus();};
        tools_.moveSelection=[this](int){dmos_.triggerClick();dmos_.grabKeyboardFocus();};

        const auto field=[&](int row,const char* name,juce::Component& control){
            auto& label=labels_[static_cast<std::size_t>(row)];
            form_.addAndMakeVisible(label);
            label.setFont(juce::FontOptions(11.0f));
            label.setBorderSize({});
            label.setText(name,juce::dontSendNotification);
            label.setBounds(26,37+row*30,68,19);
            control.setTitle(name);
            control.setBounds(97,37+row*30,277,19);
            control.setExplicitFocusOrder(3+row);
        };
        field(0,"Stage",stage_);
        field(1,"Object",object_);
        field(2,"PChannels",channels_);
        field(3,"Parameter",parameter_);
        for(auto* box:std::array<ProducerClassicComboBox*,2>{&stage_,&parameter_}){
            box->highlightValueWhilePopupOpen=false;
            box->popupSelectionBackground=juce::Colour(0xff0078d7);
        }
        parameter_.embedPopupWhenFits=true;
        channels_.setBounds(100,97,274,18);
        channels_.setReadOnly(true);
        channels_.setWantsKeyboardFocus(false);
        channels_.setIndents(4,0);
        channels_.setFont(juce::FontOptions(11.0f));
        channels_.setColour(juce::TextEditor::textColourId,juce::Colours::black);
        channels_.setColour(juce::TextEditor::backgroundColourId,juce::Colour(0xffefefef));

        ok_.setBounds(188,160,86,22);
        cancel_.setBounds(297,160,86,22);
        ok_.setExplicitFocusOrder(7);
        cancel_.setExplicitFocusOrder(8);
        ok_.isDefault=[this]{return ok_.isEnabled()&&!cancel_.hasKeyboardFocus(false);};
        cancel_.isDefault=[this]{return cancel_.hasKeyboardFocus(false);};
        ok_.onClick=[this]{accept();};
        cancel_.onClick=[this]{closeButtonPressed();};
        dmos_.onClick=tools_.onClick=[this]{updateStages();};
        stage_.onChange=[this]{updateObjects();};
        object_.onChange=[this]{updateParameters();};
        updateStages();

        setContentNonOwned(&form_,true);
        centreAroundComponent(&owner,getWidth(),getHeight());
        desktop::addAppOwnedWindowToDesktop(*this, "Add parameter");
    }
    ~AddParameterDialog() override {clearContentComponent();}
    bool usesTools() const noexcept {return tools_.getToggleState();}
    std::uint32_t stage() const {return stages_[static_cast<std::size_t>(stage_.getSelectedId()-1)].id;}
    std::optional<Choice> selection() const {
        const auto* object=selectedObject();
        const auto parameter=parameter_.getSelectedItemIndex();
        if(!object||!object->canAdd||parameter<0)return std::nullopt;
        return Choice{*object,static_cast<std::uint32_t>(parameter)};
    }
    void focusInitial() {
        if(ok_.isEnabled())ok_.grabKeyboardFocus();
        else if(usesTools())tools_.grabKeyboardFocus();
        else stage_.grabKeyboardFocus();
    }

private:
    struct Form final : juce::Component {
        void paint(juce::Graphics& output) override {
            desktop::paintClassicControl(output, getLocalBounds(), "Add parameter dialog frames", [](juce::Graphics& g) {
                g.fillAll(juce::Colour(0xffefefef));
                const auto frame=[&](juce::Rectangle<int> area){
                    g.setColour(juce::Colours::white);
                    g.drawRect(area.translated(1,1));
                    g.setColour(juce::Colour(0xffa0a0a0));
                    g.drawRect(area);
                };
                frame({12,4,374,20});
                frame({12,29,374,124});
            });
        }
    } form_;
    ProducerRadioButton dmos_{"DMOs"},tools_{"Tools"};
    ProducerClassicComboBox stage_{13},object_;
    ProducerListComboBox parameter_{13,8};
    ProducerInsetTextEditor channels_;
    ProducerDialogButton ok_{"OK"},cancel_{"Cancel"};
    std::array<juce::Label,4> labels_;
    std::array<Stage,3> stages_;

    void accept() {
        if(selection())exitModalState(1);
    }
    void closeButtonPressed() override {exitModalState(0);}
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::escapeKey){closeButtonPressed();return true;}
        if(key==juce::KeyPress::returnKey){
            if(cancel_.hasKeyboardFocus(false))closeButtonPressed();
            else accept();
            return true;
        }
        return DialogWindow::keyPressed(key);
    }
    const std::vector<Object>& objects() const {
        const auto& stage=stages_[static_cast<std::size_t>(stage_.getSelectedId()-1)];
        return usesTools()?stage.tools:stage.effects;
    }
    const Object* selectedObject() const {
        const auto& list=objects();
        const auto index=static_cast<std::size_t>(object_.getSelectedItemIndex());
        return index<list.size()?&list[index]:nullptr;
    }
    void updateStages() {
        const std::size_t first=usesTools()?0:1;
        stage_.clear(juce::dontSendNotification);
        for(std::size_t i=first;i<stages_.size();++i){
            if(usesTools()&&i==2&&stages_[i].tools.empty())continue;
            const auto name=usesTools()&&i==1?"from toolgraph in this segment's audiopath":stages_[i].name;
            stage_.addItem(name,static_cast<int>(i)+1);
        }
        stage_.setSelectedId(static_cast<int>(first)+1,juce::dontSendNotification);
        updateObjects();
    }
    void updateObjects() {
        const auto& list=objects();
        object_.clear(juce::dontSendNotification);
        for(std::size_t i=0;i<list.size();++i)object_.addItem(list[i].name,static_cast<int>(i)+1);
        const auto available=std::find_if(list.begin(),list.end(),[](const auto& candidate){return candidate.canAdd;});
        if(!list.empty())object_.setSelectedId(available==list.end()?1:static_cast<int>(available-list.begin())+1,
            juce::dontSendNotification);
        object_.setEnabled(!list.empty());
        updateParameters();
    }
    void updateParameters() {
        const auto* value=selectedObject();
        channels_.setText(value?value->channels:juce::String{},false);
        channels_.setDescription(channels_.getText());
        parameter_.clear(juce::dontSendNotification);
        if(value&&!value->parameters.isEmpty()){
            parameter_.addItemList(value->parameters,1);
            parameter_.setSelectedId(1,juce::dontSendNotification);
        }
        const bool canAdd=value&&value->canAdd&&!value->parameters.isEmpty();
        parameter_.setEnabled(canAdd);
        ok_.setEnabled(canAdd);
    }
};
