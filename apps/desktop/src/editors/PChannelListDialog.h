#pragma once
#include "../appearance/ProducerLook.h"
#include "../appearance/ReskiaRaster.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <cstdint>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

class PChannelListDialog final : public juce::DialogWindow,private juce::ListBoxModel {
public:
    enum class Layout { band, toolGraph, mute };

    PChannelListDialog(juce::Component& owner,std::vector<std::uint32_t> channels,
                       std::uint32_t limit,Layout layout=Layout::band,
                       std::function<juce::String(std::uint32_t)> channelName={},
                       std::vector<std::uint32_t> occupied={})
        : DialogWindow("Add/Remove PChannels",juce::Colour(0xffefefef),false,false),
          initial_(std::move(channels)),values_(initial_),occupied_(std::move(occupied)),
          limit_(limit),layout_(layout),nameFor_(std::move(channelName)) {
        std::ranges::sort(occupied_);
        setAssociatedComponent(&owner);
        setLookAndFeel(&owner.getLookAndFeel());
        setUsingNativeTitleBar(true);
        for(auto* c:std::initializer_list<juce::Component*>{&list_,&listLabel_,&addGroup_,&channelLabel_,&input_,
                &add_,&remove_,&ok_,&cancel_,&up_,&down_})
            form_.addAndMakeVisible(c);
        for(auto* label:{&listLabel_,&channelLabel_}){
            label->setFont(juce::FontOptions(11));
            label->setBorderSize({0,0,0,0});
        }
        addGroup_.setInterceptsMouseClicks(false,false);
        list_.setRowHeight(12);
        list_.setMultipleSelectionEnabled(true);
        list_.setColour(juce::ListBox::backgroundColourId,juce::Colours::white);
        list_.setOutlineThickness(1);
        list_.setColour(juce::ListBox::outlineColourId,juce::Colour(0xffb3b3b3));
        input_.setFont(juce::FontOptions(11));
        input_.setIndents(3,0);
        input_.setColour(juce::TextEditor::textColourId,juce::Colours::black);
        input_.setColour(juce::TextEditor::backgroundColourId,juce::Colours::white);
        input_.setTitle("PChannel to add");
        input_.setInputRestrictions(10,"0123456789");
        input_.setSelectAllWhenFocused(true);
        input_.step=[this](int direction){stepCandidate(direction);};
        for(auto* button:{&up_,&down_}){
            const int direction=button==&up_?1:-1;
            button->setTitle(direction>0?"Increase PChannel":"Decrease PChannel");
            button->setWantsKeyboardFocus(false);
            button->setMouseClickGrabsKeyboardFocus(false);
            button->onClick=[this,direction]{stepCandidate(direction);};
        }
        add_.onClick=[this]{
            addChannel();
            if(layout_==Layout::mute&&add_.isEnabled())add_.grabKeyboardFocus();
        };
        ok_.onClick=[this]{exitModalState(1);};
        cancel_.onClick=[this]{closeButtonPressed();};
        ok_.isDefault=[] {return true;};
        if(layout_!=Layout::band){
            form_.addAndMakeVisible(addBlock_);
            add_.setButtonText("Add >>");remove_.setButtonText("<< Remove");
            addBlock_.onClick=[this]{addNextBlock();};
        }
        if(layout_!=Layout::band){
            form_.setSize(448,199);
            listLabel_.setBounds(304,5,130,18);
            list_.setBounds(299,24,136,123);
            list_.setTitle("PChannels");
            list_.useCompactScrollbar("PChannel list position");
            addGroup_.setBounds(13,9,274,98);
            channelLabel_.setBounds(25,25,74,16);
            input_.setBounds(103,25,43,16);
            input_.setColour(juce::TextEditor::highlightColourId,juce::Colour(0xff0067b8));
            input_.setColour(juce::TextEditor::highlightedTextColourId,juce::Colours::white);
            up_.setBounds(146,25,16,8);
            down_.setBounds(146,33,16,8);
            form_.addAndMakeVisible(candidateName_);
            candidateName_.setBounds(24,50,139,17);
            candidateName_.setTitle("PChannel name");
            candidateName_.setFont(juce::FontOptions(11));
            candidateName_.setIndents(3,0);
            candidateName_.setColour(juce::TextEditor::backgroundColourId,juce::Colour(0xffefefef));
            candidateName_.setColour(juce::TextEditor::textColourId,juce::Colours::black);
            candidateName_.setReadOnly(true);
            candidateName_.setWantsKeyboardFocus(false);
            candidateName_.setMouseClickGrabsKeyboardFocus(false);
            add_.setBounds(176,24,102,21);
            addBlock_.setBounds(176,51,102,21);
            remove_.setBounds(176,78,102,21);
            ok_.setBounds(299,166,67,21);
            cancel_.setBounds(369,166,67,21);
            input_.setExplicitFocusOrder(1);
            add_.setExplicitFocusOrder(2);
            addBlock_.setExplicitFocusOrder(3);
            remove_.setExplicitFocusOrder(4);
            list_.setExplicitFocusOrder(5);
            ok_.setExplicitFocusOrder(6);
            cancel_.setExplicitFocusOrder(7);
        }else{
            form_.setSize(340,166);
            listLabel_.setBounds(13,7,136,17);
            list_.setBounds(13,24,136,104);
            remove_.setBounds(19,133,126,22);
            addGroup_.setBounds(161,9,165,77);
            channelLabel_.setBounds(177,27,67,20);
            input_.setBounds(246,28,33,19);
            up_.setBounds(279,28,16,9);
            down_.setBounds(279,37,16,10);
            add_.setBounds(215,57,61,22);
            ok_.setBounds(184,133,68,22);
            cancel_.setBounds(259,133,68,22);
        }
        input_.onReturnKey=[this]{addChannel();};
        input_.onEscapeKey=[this]{closeButtonPressed();};
        input_.onTextChange=[this]{updateButtons();};
        remove_.onClick=[this]{removeSelected();};
        list_.setModel(this);
        setCandidate(0);
        setContentNonOwned(&form_,true);
        centreAroundComponent(&owner,getWidth(),getHeight());
        desktop::addAppOwnedWindowToDesktop(*this, "PChannel list");
    }
    ~PChannelListDialog() override {clearContentComponent();list_.setModel(nullptr);}
    void focusCandidate(){input_.grabKeyboardFocus();input_.selectAll();}
    const std::vector<std::uint32_t>& initial() const noexcept{return initial_;}
    const std::vector<std::uint32_t>& channels() const noexcept{return values_;}

private:
    class ChannelInput final : public juce::TextEditor {
    public:
        std::function<void(int)> step;
    private:
        void paintOverChildren(juce::Graphics& g) override {
            drawProducerInsetTextFrame(g,getLocalBounds(),isEnabled());
        }
        bool keyPressed(const juce::KeyPress& key) override {
            if(key==juce::KeyPress::upKey||key==juce::KeyPress::downKey){
                if(step)step(key==juce::KeyPress::upKey?1:-1);
                return true;
            }
            return TextEditor::keyPressed(key);
        }
    };
    juce::Component form_;
    ProducerChoiceList list_{"PChannels",nullptr};
    juce::Label listLabel_{"","PChannels:"},channelLabel_{"","PChannel:"};
    ProducerGroupFrame addGroup_{"Add PChannel"};
    ChannelInput input_;
    ProducerInsetTextEditor candidateName_;
    ProducerDialogButton add_{"Add"},remove_{"Remove Selected"},addBlock_{"Add Next 16 >>"},ok_{"OK"},cancel_{"Cancel"};
    ProducerSpinButton up_{true},down_{false};
    std::vector<std::uint32_t> initial_,values_,occupied_;
    const std::uint32_t limit_;
    const Layout layout_;
    std::function<juce::String(std::uint32_t)> nameFor_;

    void closeButtonPressed() override {exitModalState(0);}
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::escapeKey){closeButtonPressed();return true;}
        if(key==juce::KeyPress::returnKey){exitModalState(1);return true;}
        return DialogWindow::keyPressed(key);
    }
    int getNumRows() override {return static_cast<int>(values_.size());}
    juce::String getNameForRow(int row) override {
        if(row<0||row>=getNumRows())return {};
        const auto value=values_[static_cast<std::size_t>(row)];
        const auto number=channelNumber(value);
        return layout_==Layout::band?number:number+" - "+channelName(value);
    }
    void paintListBoxItem(int row, juce::Graphics& output, int width, int height, bool selected) override {
        desktop::paintClassicControl(output, {0, 0, width, height}, "PChannel choice rows", [&](juce::Graphics& g) {
            if (selected) g.fillAll(juce::Colour(layout_ == Layout::mute ? 0xff0078d7 : 0xff0067b8));
            g.setColour(selected ? juce::Colours::white : juce::Colours::black);
            g.setFont(juce::FontOptions(11.0f));
            g.drawText(getNameForRow(row), 3, 0, width - 6, height, juce::Justification::centredLeft);
        });
    }
    void selectedRowsChanged(int) override {updateButtons();}
    static juce::String channelNumber(std::uint32_t value){return juce::String(static_cast<juce::int64>(value)+1);}
    juce::String channelName(std::uint32_t value) const {
        const auto name=nameFor_?nameFor_(value):juce::String{};
        return name.isNotEmpty()?name:channelNumber(value);
    }
    bool belongsToAnotherGroup(std::uint32_t value) const {
        return std::binary_search(occupied_.begin(),occupied_.end(),value);
    }
    bool canAddChannel(std::uint32_t value) const {
        return !belongsToAnotherGroup(value)&&!std::binary_search(values_.begin(),values_.end(),value);
    }
    std::optional<std::uint32_t> candidate() const {
        const auto channel=input_.getText().getLargeIntValue();
        if(channel<1||channel>limit_)return {};
        const auto index=static_cast<std::uint32_t>(channel-1);
        return canAddChannel(index)?std::optional(index):std::nullopt;
    }
    void updateButtons(){
        const bool canAdd=candidate().has_value();
        add_.setEnabled(canAdd);
        remove_.setEnabled(list_.getNumSelectedRows()>0);
        addBlock_.setEnabled(canAdd);
        if(layout_!=Layout::band){
            const auto number=input_.getText().getLargeIntValue();
            candidateName_.setText(number>=1&&number<=limit_?channelName(static_cast<std::uint32_t>(number-1)):juce::String{},false);
        }
    }
    void stepCandidate(int direction){
        const auto channel=std::clamp<juce::int64>(input_.getText().getLargeIntValue()+direction,1,limit_);
        input_.setText(juce::String(channel),false);
        updateButtons();
    }
    void setCandidate(std::uint32_t start){
        const auto next=[&](std::uint32_t at){
            while(at<limit_&&!canAddChannel(at))++at;
            return at;
        };
        auto available=next(start);
        if(available>=limit_&&start!=0)available=next(0);
        input_.setText(available<limit_?juce::String(static_cast<juce::int64>(available)+1):juce::String{},false);
        updateButtons();
    }
    void addChannel(){
        const auto value=candidate();
        if(!value)return;
        const auto where=std::lower_bound(values_.begin(),values_.end(),*value);
        const auto row=static_cast<int>(where-values_.begin());
        values_.insert(where,*value);
        list_.updateContent();
        list_.selectRow(row);
        setCandidate(*value+1);
    }
    void addNextBlock(){
        const auto first=candidate();
        if(!first)return;
        const auto end=*first+std::min(16u,limit_-*first);
        auto lastAdded=*first;
        for(auto channel=*first;channel<end;++channel){
            if(belongsToAnotherGroup(channel))continue;
            const auto position=std::lower_bound(values_.begin(),values_.end(),channel);
            if(position==values_.end()||*position!=channel){
                values_.insert(position,channel);
                lastAdded=channel;
            }
        }
        list_.updateContent();
        const auto selected=layout_==Layout::toolGraph?lastAdded:*first;
        list_.selectRow(static_cast<int>(std::lower_bound(values_.begin(),values_.end(),selected)-values_.begin()));
        setCandidate(end);
    }
    void removeSelected(){
        const auto selected=list_.getSelectedRows();
        for(int row=getNumRows();row-->0;)if(selected.contains(row))
            values_.erase(values_.begin()+row);
        list_.deselectAllRows();
        list_.updateContent();
        if(layout_==Layout::toolGraph)updateButtons();
        else setCandidate(0);
    }
};
