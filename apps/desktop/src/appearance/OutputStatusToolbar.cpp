#include "ProducerLook.h"
#include "OutputStatusToolbar.h"
#include "ReskiaRaster.h"

#include <cmath>

namespace desktop {
namespace {
constexpr int rowHeight=30,buttonWidth=52,buttonHeight=22,leadingWidth=52,scrollbarHeight=11;

juce::String number(std::uint32_t channel){return juce::String(static_cast<juce::int64>(channel)+1);}
juce::String nameKey(std::uint32_t channel){return "output-pchannel-name."+number(channel);}

class ChannelNameLabel final : public juce::Label {
    void paint(juce::Graphics& output) override {
        paintClassicControl(output, getLocalBounds(), "Output Status rename caption", [this](juce::Graphics& g) {
            juce::Label::paint(g);
        });
    }
};

class ChannelNameDialog final : public juce::DialogWindow {
public:
    ChannelNameDialog(juce::Component& owner,std::uint32_t channel,const juce::String& name)
        : DialogWindow("Edit PChannel Name",juce::Colour(0xffefefef),false,false) {
        setAssociatedComponent(&owner);
        setUsingNativeTitleBar(true);
        caption_.setText(number(channel)+":",juce::dontSendNotification);
        caption_.setFont(juce::FontOptions(11.0f));
        caption_.setBorderSize({});
        caption_.setJustificationType(juce::Justification::centredRight);
        input_.setTitle("PChannel "+number(channel)+" name");
        input_.setFont(juce::FontOptions(11.0f));
        input_.setColour(juce::TextEditor::backgroundColourId,juce::Colours::white);
        input_.setColour(juce::TextEditor::textColourId,juce::Colours::black);
        input_.setBorder({1,2,1,2});
        input_.setIndents(2,1);
        input_.setEscapeAndReturnKeysConsumed(false);
        input_.setText(name,false);
        for(auto* component:std::initializer_list<juce::Component*>{&caption_,&input_,&ok_,&cancel_})
            form_.addAndMakeVisible(*component);
        input_.setExplicitFocusOrder(1);
        ok_.setExplicitFocusOrder(2);
        cancel_.setExplicitFocusOrder(3);
        ok_.isDefault=[this]{return !cancel_.hasKeyboardFocus(false);};
        cancel_.isDefault=[this]{return cancel_.hasKeyboardFocus(false);};
        ok_.onClick=[this]{exitModalState(1);};
        cancel_.onClick=[this]{closeButtonPressed();};
        caption_.setBounds(9,23,62,18);
        input_.setBounds(80,23,185,18);
        ok_.setBounds(285,9,88,21);
        cancel_.setBounds(285,34,88,21);
        form_.setSize(385,66);
        setContentNonOwned(&form_,true);
        centreAroundComponent(owner.getTopLevelComponent(),getWidth(),getHeight());
        desktop::addAppOwnedWindowToDesktop(*this, "Output channel name");
    }
    ~ChannelNameDialog() override {clearContentComponent();}
    juce::String name() const {return input_.getText().trim();}
    void focusName(){input_.grabKeyboardFocus();input_.selectAll();}
private:
    void closeButtonPressed() override {exitModalState(0);}
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::escapeKey){closeButtonPressed();return true;}
        if(key==juce::KeyPress::returnKey){exitModalState(cancel_.hasKeyboardFocus(false)?0:1);return true;}
        return DialogWindow::keyPressed(key);
    }
    juce::Component form_;
    ChannelNameLabel caption_;
    ProducerInsetTextEditor input_;
    ProducerDialogButton ok_{"OK"},cancel_{"Cancel"};
};
}

OutputStatusToolbar::AllNotesOffButton::AllNotesOffButton(OutputStatusToolbar& owner)
    : ProducerToolbarButton("All Notes Off",Icon::allNotesOff),owner_(owner) {
    setTooltip("All Notes Off. Right-click to remove all status buttons.");
    onClick=[this]{
        if(owner_.allNotesOff)owner_.allNotesOff();
        owner_.discardPeaks_=true;
        owner_.update();
    };
}
void OutputStatusToolbar::AllNotesOffButton::mouseDown(const juce::MouseEvent& event){
    if(!event.mods.isPopupMenu())ProducerToolbarButton::mouseDown(event);
}
void OutputStatusToolbar::AllNotesOffButton::mouseUp(const juce::MouseEvent& event){
    if(event.mods.isPopupMenu()){
        if(!event.mouseWasDraggedSinceMouseDown()&&getLocalBounds().contains(event.getPosition()))
            owner_.clear();
    }else ProducerToolbarButton::mouseUp(event);
}
bool OutputStatusToolbar::AllNotesOffButton::keyPressed(const juce::KeyPress& key){
    if(key==juce::KeyPress::deleteKey||key==juce::KeyPress::backspaceKey){owner_.clear();return true;}
    return ProducerToolbarButton::keyPressed(key);
}

class OutputStatusToolbar::ChannelButton final : public juce::Button,private juce::Timer {
public:
    ChannelButton(OutputStatusToolbar& owner,std::uint32_t channel)
        : Button(number(channel)),owner_(owner),channel_(channel) {
        setWantsKeyboardFocus(true);
        setTooltip("Click to mute. Double-click to solo. Right-click to rename. Alt+Space solos and F2 renames.");
        setChannelName(owner.channelName(channel));
    }
    std::uint32_t channel() const noexcept {return channel_;}
    const juce::String& channelName() const noexcept {return name_;}
    void setChannelName(juce::String name){
        name_=std::move(name);
        setButtonText(name_.isEmpty()?number(channel_):number(channel_)+" "+name_);
        updateTitle();
    }
    const producer::engine::OutputChannelStatus& status() const noexcept {return status_;}
    void setStatus(const producer::engine::OutputChannelStatus& status,bool discardPeak){
        status_=status;
        if(discardPeak)status_.peak=0;
        auto peak=status.blocked||discardPeak?0.f:std::max(status.peak,peak_*.72f);
        if(peak<.001f)peak=0;
        const bool stateChanged=blocked_!=status.blocked||solo_!=status.solo||getToggleState()!=status.muted;
        if(peak_==peak&&!stateChanged)return;
        peak_=peak;
        blocked_=status.blocked;
        solo_=status.solo;
        setToggleState(status.muted,juce::dontSendNotification);
        if(stateChanged)updateTitle();
        repaint();
    }
    void paintButton(juce::Graphics& output,bool over,bool down) override {
        paintClassicControl(output, getLocalBounds(), "Output Status channel meters", [&](juce::Graphics& g) {
            paintMeter(g, over, down);
        });
    }
    void paintMeter(juce::Graphics& g,bool over,bool down) {
        const auto bounds=getLocalBounds();
        const auto face=bounds.reduced(1);
        const bool pressed=down||blocked_;
        g.fillAll(juce::Colour(over||down?0xffc4ddf4:blocked_?0xffe4e4e4:0xffececec));
        g.setColour(juce::Colour(pressed?0xff737373:0xfffefefe));
        g.fillRect(bounds.withHeight(1));g.fillRect(bounds.withWidth(1));
        g.setColour(juce::Colour(pressed?0xfffefefe:0xff686868));
        g.fillRect(bounds.withTop(bounds.getBottom()-1));
        g.fillRect(bounds.withLeft(bounds.getRight()-1));

        g.setFont(juce::FontOptions("Times New Roman",12.0f,juce::Font::plain));
        const auto label=face.reduced(2,2);
        const auto numberText=number(channel_);
        const auto numberWidth=juce::GlyphArrangement::getStringWidthInt(g.getCurrentFont(),numberText)+6;
        auto textArea=label;
        const auto numberArea=textArea.removeFromLeft(std::min(numberWidth,textArea.getWidth()));
        const auto level=std::clamp((20.f*std::log10(std::max(peak_,0.001f))+60.f)/60.f,0.f,1.f);
        if(level>0){
            g.setColour(juce::Colour(0xffffff00));
            g.fillRect(numberArea.withWidth(std::max(1,juce::roundToInt(numberArea.getWidth()*level))));
        }
        g.setColour(blocked_?juce::Colour(0xfff5f5f5):juce::Colours::black);
        g.drawFittedText(numberText,numberArea,juce::Justification::centredLeft,1);
        if(name_.isNotEmpty()&&!textArea.isEmpty()){
            const juce::Graphics::ScopedSaveState state(g);
            g.reduceClipRegion(textArea);
            const auto textWidth=juce::GlyphArrangement::getStringWidthInt(g.getCurrentFont(),name_);
            g.drawText(name_,textArea.withWidth(std::max(textWidth+1,textArea.getWidth())),juce::Justification::centredLeft,false);
        }
        if(hasKeyboardFocus(false))drawProducerFocusDots(g,face.reduced(1));
    }
    void mouseDown(const juce::MouseEvent& event) override {
        pointerPress_=!event.mods.isPopupMenu();
        if(pointerPress_)Button::mouseDown(event);
        else {stopTimer();owner_.rename(*this);}
    }
    void mouseUp(const juce::MouseEvent& event) override {
        if(!pointerPress_)return;
        clicks_=event.getNumberOfClicks();
        Button::mouseUp(event);
        pointerPress_=false;
    }
    bool keyPressed(const juce::KeyPress& key) override {
        if(key.getKeyCode()==juce::KeyPress::F2Key){owner_.rename(*this);return true;}
        if(key.getKeyCode()!=juce::KeyPress::spaceKey&&key.getKeyCode()!=juce::KeyPress::returnKey)
            return Button::keyPressed(key);
        stopTimer();
        if(key.getModifiers().isAltDown())owner_.audio_.toggleOutputSolo(channel_);
        else owner_.audio_.toggleOutputMute(channel_);
        return true;
    }
    void clicked() override {
        if(!pointerPress_){owner_.audio_.toggleOutputMute(channel_);return;}
        if(isTimerRunning()){
            stopTimer();
            // JUCE counts clicks at a screen position even if the row moved.
            if(clicks_>1){owner_.audio_.toggleOutputSolo(channel_);return;}
            owner_.audio_.toggleOutputMute(channel_);
        }
        startTimer(juce::MouseEvent::getDoubleClickTimeout());
    }
private:
    void timerCallback() override {stopTimer();owner_.audio_.toggleOutputMute(channel_);}
    void updateTitle(){
        setTitle("PChannel "+number(channel_)+(name_.isEmpty()?juce::String{}:" "+name_)+
                 (solo_?", Solo":blocked_?", Muted":""));
    }
    OutputStatusToolbar& owner_;
    std::uint32_t channel_;
    juce::String name_;
    producer::engine::OutputChannelStatus status_;
    float peak_=0;
    bool blocked_=false,solo_=false,pointerPress_=false;
    int clicks_=0;
};

OutputStatusToolbar::OutputStatusToolbar(producer::engine::AudioPlayer& audio,juce::PropertiesFile& settings)
    : audio_(audio),settings_(settings),levels_(producer::engine::OutputStatus::capacity) {
    setTitle("Output Status");
    addAndMakeVisible(allNotesOff_);
    addAndMakeVisible(viewport_);
    viewport_.setViewedComponent(&strip_,false);
    viewport_.setScrollBarsShown(false,true);
    viewport_.setScrollBarThickness(scrollbarHeight);
}
OutputStatusToolbar::~OutputStatusToolbar(){
    renameDialog_.reset();
    viewport_.setViewedComponent(nullptr,false);
}
int OutputStatusToolbar::dockedWidth() const noexcept {
    return leadingWidth+static_cast<int>(channels_.size())*buttonWidth;
}
int OutputStatusToolbar::dockedHeight(int width) const noexcept {
    return rowHeight+(dockedWidth()>width?scrollbarHeight:0);
}
juce::String OutputStatusToolbar::hoverStatus() {
    if(!isShowing())return {};
    if(allNotesOff_.isMouseOver()||allNotesOff_.hasKeyboardFocus(false))
        return "Send an All Notes Off event. Right click to remove all status buttons.";
    return {};
}
void OutputStatusToolbar::resized(){
    allNotesOff_.setBounds(0,4,leadingWidth-1,buttonHeight);
    viewport_.setBounds(getLocalBounds().withTrimmedLeft(leadingWidth));
    strip_.setSize(static_cast<int>(channels_.size())*buttonWidth,rowHeight);
    int position=0;
    for(auto& [channel,button]:channels_){
        button->setBounds(position*buttonWidth,4,buttonWidth-1,buttonHeight);
        button->setExplicitFocusOrder(++position);
    }
}
void OutputStatusToolbar::visibilityChanged(){
    if(!isVisible())discardPeaks_=true;
}
void OutputStatusToolbar::update(){
    const auto count=audio_.readOutputStatus(levels_);
    const auto before=channels_.size();
    for(std::size_t i=before;i<count;++i){
        const auto channel=levels_[i].pchannel;
        auto button=std::make_unique<ChannelButton>(*this,channel);
        strip_.addAndMakeVisible(*button);
        channels_.emplace(channel,std::move(button));
    }
    for(std::size_t i=0;i<count;++i){
        const auto& level=levels_[i];
        channels_.at(level.pchannel)->setStatus(level,discardPeaks_);
    }
    discardPeaks_=false;
    if(count!=before){
        resized();
        repaint();
        if(layoutChanged)layoutChanged();
    }
}
void OutputStatusToolbar::clear(){
    audio_.clearOutputStatus();
    channels_.clear();
    viewport_.setViewPosition(0,0);
    resized();
    if(layoutChanged)layoutChanged();
}
juce::String OutputStatusToolbar::channelName(std::uint32_t channel) const {
    return settings_.getValue(nameKey(channel));
}
void OutputStatusToolbar::rename(ChannelButton& button){
    if(renameDialog_&&renameDialog_->isCurrentlyModal())return;
    const auto channel=button.channel();
    const auto previousFocus=juce::Component::SafePointer(juce::Component::getCurrentlyFocusedComponent());
    auto dialog=std::make_unique<ChannelNameDialog>(*this,channel,channelName(channel));
    auto* window=dialog.get();
    renameDialog_=std::move(dialog);
    window->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer<OutputStatusToolbar>(this),channel,previousFocus,
         window=juce::Component::SafePointer<ChannelNameDialog>(window)](int result){
            if(!window)return;
            window->setVisible(false);
            const juce::ScopeGuard restoreFocus{[previousFocus]{
                if(previousFocus&&previousFocus->isShowing()&&previousFocus->isEnabled())
                    previousFocus->grabKeyboardFocus();
            }};
            if(result!=1||!safe)return;
            const auto name=window->name();
            if(name==safe->channelName(channel))return;
            if(name.isEmpty())safe->settings_.removeValue(nameKey(channel));
            else safe->settings_.setValue(nameKey(channel),name);
            if(const auto found=safe->channels_.find(channel);found!=safe->channels_.end())
                found->second->setChannelName(name);
            if(safe->channelNameChanged)safe->channelNameChanged();
        }),false);
    window->focusName();
}
void OutputStatusToolbar::diagnostics(juce::DynamicObject& object) const {
    juce::Array<juce::var> channels;
    for(const auto& [channel,button]:channels_){
        const auto& level=button->status();
        auto* entry=new juce::DynamicObject;
        entry->setProperty("pchannel",static_cast<juce::int64>(channel)+1);
        entry->setProperty("name",button->channelName());
        entry->setProperty("peak",level.peak);
        entry->setProperty("muted",level.muted);
        entry->setProperty("solo",level.solo);
        entry->setProperty("blocked",level.blocked);
        channels.add(juce::var(entry));
    }
    object.setProperty("outputStatusVisible",isVisible());
    object.setProperty("outputChannels",std::move(channels));
}

}
