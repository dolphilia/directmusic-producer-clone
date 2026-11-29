#include "SecondaryToolbar.h"
#include "ProducerLook.h"
#include "ReskiaRaster.h"
#include <algorithm>

namespace desktop {
std::optional<producer::engine::LaunchInvalidation> SecondaryAuditionOptions::invalidation() const noexcept{
    using Invalidation=producer::engine::LaunchInvalidation;
    if(!controlling)return {};
    switch(cutOff){
        case CutOff::keep:return Invalidation::preserve;
        case CutOff::primary:return Invalidation::cutPrimary;
        case CutOff::regenerate:return Invalidation::cutAll;
    }
    return {};
}
namespace {
constexpr int rowWidth=200,rowHeight=30,controlsWidth=42;

void drawSeparator(juce::Graphics& g, juce::Rectangle<int> area, bool vertical) {
    g.setColour(juce::Colour(0xffadadad));
    g.fillRect(vertical ? area.removeFromLeft(1) : area.removeFromTop(1));
    g.setColour(juce::Colour(0xfffafafa));
    g.fillRect(area);
}

using Options=SecondaryAuditionOptions;
using Boundary=Options::Boundary;
using ValidStart=producer::engine::ValidStart;

constexpr std::array boundaryChoices{
    std::pair{Boundary::saved,"Segment's Default"},
    std::pair{Boundary::immediate,"Immediate"},
    std::pair{Boundary::grid,"Grid"},
    std::pair{Boundary::beat,"Beat"},
    std::pair{Boundary::barline,"Barline"},
    std::pair{Boundary::alignBeat,"Align to Beat"},
    std::pair{Boundary::alignBarline,"Align to Barline"},
    std::pair{Boundary::alignEnd,"Align to Segment"},
    std::pair{Boundary::end,"End of Segment"},
    std::pair{Boundary::queue,"End of Segment Queue"}
};

class SlotCountLook final : public juce::LookAndFeel_V2 {
    void drawLabel(juce::Graphics& output, juce::Label& label) override {
        paintClassicControl(output, label.getLocalBounds(), "Secondary slot count label", [&](juce::Graphics& g) {
            juce::LookAndFeel_V2::drawLabel(g, label);
        });
    }
    juce::Slider::SliderLayout getSliderLayout(juce::Slider& slider) override {
        auto inner=slider.getLocalBounds().reduced(1);
        auto text=inner.removeFromLeft(slider.getTextBoxWidth());
        // JUCE removes two horizontal pixels on each side of the spin buttons.
        return {inner.expanded(2,0),text};
    }
    juce::Label* createSliderTextBox(juce::Slider& slider) override {
        auto* label=LookAndFeel_V2::createSliderTextBox(slider);
        label->setFont(juce::FontOptions(12.0f));
        label->setJustificationType(juce::Justification::centredLeft);
        label->setBorderSize({0,3,0,1});
        label->onEditorShow = [label] {
            if (auto* editor = label->getCurrentTextEditor())
                useReskiaTextEditor(*editor, "Secondary slot count editor");
        };
        return label;
    }
    juce::Button* createSliderButton(juce::Slider&,bool increase) override {
        return new ProducerSpinButton(increase);
    }
};

class AuditionForm final : public juce::Component {
public:
    explicit AuditionForm(Options options) : entry_(options.validStart) {
        setSize(446,216);
        for(auto* group:{&performance_,&align_,&timing_}){
            group->setInterceptsMouseClicks(false,false);
            addAndMakeVisible(*group);
        }
        for(auto* control:std::initializer_list<juce::Component*>{&marker_,&boundary_,&controlling_,&alignMessage_,&ok,&cancel})
            addAndMakeVisible(control);
        alignMessage_.setFont(juce::FontOptions(11.0f));
        alignMessage_.setBorderSize({});
        boundary_.setTitle(TRANS("Performance Boundary"));
        for(const auto& [mode,label]:boundaryChoices)boundary_.addItem(TRANS(label),static_cast<int>(mode)+1);
        boundary_.setSelectedId(static_cast<int>(options.boundary)+1,juce::dontSendNotification);
        boundary_.onChange=[this]{
            if(isAligned()&&entry_==ValidStart::boundary)entry_=ValidStart::tick;
            updateAlignment();
        };
        marker_.setToggleState(options.marker,juce::dontSendNotification);
        controlling_.setToggleState(options.controlling,juce::dontSendNotification);

        setupRadios(entries_,1);
        for(std::size_t i=0;i<entries_.size();++i)
            entries_[i].onClick=[this,i]{entry_=validStarts[i];};
        const auto entry=std::ranges::find(validStarts,entry_);
        entries_[entry==validStarts.end()?0:static_cast<std::size_t>(entry-validStarts.begin())]
            .setToggleState(true,juce::dontSendNotification);
        updateAlignment();

        setupRadios(cut_,2);
        const auto cut=std::ranges::find(cuts,options.cutOff);
        cut_[cut==cuts.end()?2:static_cast<std::size_t>(cut-cuts.begin())].setToggleState(true,juce::dontSendNotification);
        setupRadios(timingChoices_,3);
        timingChoices_[options.prepare?1:0].setToggleState(true,juce::dontSendNotification);
        timingChoices_[1].setTooltip("Use the next eligible boundary after the preparation interval");
        ok.isDefault=[this]{return !cancel.hasKeyboardFocus(false);};
        cancel.isDefault=[this]{return cancel.hasKeyboardFocus(false);};
    }

    Options value() const {
        const auto cut=std::ranges::find_if(cut_,[](const auto& radio){return radio.getToggleState();});
        return {boundary(),entry_,marker_.getToggleState(),timingChoices_[1].getToggleState(),
            controlling_.getToggleState(),cut==cut_.end()?Options::CutOff::regenerate:cuts[cut-cut_.begin()]};
    }

    ProducerDialogButton ok{"OK"},cancel{TRANS("Cancel")};

private:
    static constexpr std::array validStarts{ValidStart::tick,ValidStart::grid,ValidStart::beat,ValidStart::measure};
    static constexpr std::array cuts{Options::CutOff::keep,Options::CutOff::primary,Options::CutOff::regenerate};

    Boundary boundary() const {return static_cast<Boundary>(boundary_.getSelectedId()-1);}
    bool isAligned() const {return boundary()>=Boundary::alignBeat&&boundary()<=Boundary::alignEnd;}

    void updateAlignment(){
        const bool aligned=isAligned();
        marker_.setEnabled(!aligned&&boundary()!=Boundary::queue);
        alignMessage_.setColour(juce::Label::textColourId,aligned?juce::Colours::black:juce::Colours::grey);
        for(auto& entry:entries_)entry.setEnabled(aligned);
    }

    void setupRadios(auto& group,int id){
        for(std::size_t i=0;i<group.size();++i){
            auto& radio=group[i];
            radio.setRadioGroupId(id,juce::dontSendNotification);
            radio.moveSelection=[&group,i](int direction){
                const auto size=static_cast<int>(group.size());
                auto& next=group[static_cast<std::size_t>((static_cast<int>(i)+direction+size)%size)];
                next.triggerClick();
                next.grabKeyboardFocus();
            };
            addAndMakeVisible(radio);
        }
    }

    void resized() override {
        performance_.setBounds(12,12,214,109);
        marker_.setBounds(21,30,194,17);
        boundary_.setBounds(25,75,194,18);
        align_.setBounds(238,12,195,109);
        alignMessage_.setBounds(248,26,176,28);
        placeRadios(entries_,260,57,166);
        controlling_.setBounds(8,132,218,17);
        placeRadios(cut_,11,150,220);
        timing_.setBounds(238,126,195,47);
        placeRadios(timingChoices_,248,140,177);
        ok.setBounds(238,183,88,21);
        cancel.setBounds(347,183,88,21);
    }

    static void placeRadios(auto& group,int x,int y,int width){
        for(auto& radio:group){
            radio.setBounds(x,y,width,15);
            y+=15;
        }
    }

    ValidStart entry_;
    ProducerGroupFrame performance_{TRANS("Performance Boundary")},align_{TRANS("Align Options")},timing_{TRANS("Timing")};
    ProducerClassicComboBox boundary_{12};
    ProducerCheckBox marker_{TRANS("Start at next marker")},controlling_{TRANS("Controlling Segment")};
    juce::Label alignMessage_{"",TRANS("If no enter switchpoints\n(destination), switch:")};
    std::array<ProducerRadioButton,4> entries_{ProducerRadioButton(TRANS("at any Time")),ProducerRadioButton(TRANS("on any Grid")),
        ProducerRadioButton(TRANS("on any Beat")),ProducerRadioButton(TRANS("on any Barline"))};
    std::array<ProducerRadioButton,3> cut_{ProducerRadioButton(TRANS("Don't Cut Off")),
        ProducerRadioButton(TRANS("Don't Cut Off Secondary Segs")),ProducerRadioButton(TRANS("Cut Off (Regenerate 2ndary Segs)"))};
    std::array<ProducerRadioButton,2> timingChoices_{ProducerRadioButton(TRANS("Quick Response")),ProducerRadioButton(TRANS("After Prepare Time"))};
};

class AuditionDialog final : public juce::DialogWindow {
public:
    AuditionDialog(SecondaryToolbar& owner,Options options)
        : DialogWindow(TRANS("Secondary Segment Audition Options"),juce::Colour(0xffefefef),false,false),form(options) {
        setAssociatedComponent(&owner);
        setUsingNativeTitleBar(true);
        setContentNonOwned(&form,true);
        centreAroundComponent(owner.getTopLevelComponent(),getWidth(),getHeight());
        form.ok.onClick=[this]{exitModalState(1);};
        form.cancel.onClick=[this]{closeButtonPressed();};
        desktop::addAppOwnedWindowToDesktop(*this, "Secondary slot settings");
    }

    ~AuditionDialog() override {clearContentComponent();}
    AuditionForm form;

private:
    void closeButtonPressed() override {exitModalState(0);}
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::escapeKey){closeButtonPressed();return true;}
        if(key==juce::KeyPress::returnKey){exitModalState(form.cancel.hasKeyboardFocus(false)?0:1);return true;}
        return DialogWindow::keyPressed(key);
    }
};

}

class SecondaryToolbar::Row final : public juce::Component {
    class SegmentChoice final : public ProducerClassicComboBox {
    public:
        SegmentChoice() : ProducerClassicComboBox(13) {}
    private:
        bool keyPressed(const juce::KeyPress& key) override {
            if(key.getModifiers().isAnyModifierKeyDown()||
               (!key.isKeyCode(juce::KeyPress::deleteKey)&&!key.isKeyCode(juce::KeyPress::backspaceKey)))
                return ProducerClassicComboBox::keyPressed(key);
            if(isEnabled())setSelectedId(0);
            return true;
        }
        void mouseDown(const juce::MouseEvent& event) override {
            if(!event.mods.isPopupMenu()){
                ComboBox::mouseDown(event);
                return;
            }
            if(!isEnabled()||getSelectedId()==0)return;
            juce::PopupMenu menu;
            menu.setLookAndFeel(&getParentComponent()->getLookAndFeel());
            menu.addItem(1,TRANS("Clear assignment"));
            menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                [safe=juce::Component::SafePointer(this)](int result){
                    if(result==1&&safe&&safe->isEnabled())safe->setSelectedId(0);
                });
        }
    };
    class SlotNumber final : public juce::TextButton {
    public:
        using TextButton::TextButton;
    private:
        void paintButton(juce::Graphics& output,bool over,bool down) override {
            const auto bounds=getLocalBounds();
            paintClassicControl(output, bounds, "Secondary slot number background", [&](juce::Graphics& g) {
                g.fillAll(juce::Colour(down?0xffd5d5d5:over?0xfff9f9f9:0xffeeeeee));
            });
            drawProducerInsetTextFrame(output,bounds,true);
            paintClassicControl(output, bounds, "Secondary slot number and focus", [&](juce::Graphics& g) {
                g.setColour(juce::Colours::black);
                g.setFont(juce::FontOptions(12.0f));
                g.drawText(getButtonText(),bounds,juce::Justification::centred);
                if(hasKeyboardFocus(false))drawProducerFocusDots(g,bounds.reduced(2));
            });
        }
    };
    class PlayButton final : public ProducerToolbarButton {
    public:
        PlayButton() : ProducerToolbarButton({},Icon::fromStart) {}
        std::function<void()> popup;
        std::function<void(bool)> activated;
        void clicked(const juce::ModifierKeys& mods) override {if(activated)activated(mods.isCtrlDown());}
        void mouseDown(const juce::MouseEvent& e) override {
            popupPress_=e.mods.isRightButtonDown();
            if(popupPress_){if(popup)popup();return;}
            TextButton::mouseDown(e);
        }
        void mouseUp(const juce::MouseEvent& e) override {if(!popupPress_)TextButton::mouseUp(e);}
    private:
        bool popupPress_=false;
    };
public:
    Row(SecondaryToolbar& owner,std::size_t row)
        : owner_(owner), index_(row), number(juce::String(static_cast<int>(row+1))) {
        const auto id=number.getButtonText();
        for(auto* control:std::initializer_list<juce::Component*>{&number,&choice,&play})addAndMakeVisible(control);
        number.setTitle(TRANS("Secondary slot %s options").replaceFirstOccurrenceOf("%s",id));
        number.setTooltip("Secondary Segment Audition Options");
        number.onClick=[&owner,row]{owner.showOptions(row);};
        choice.setTitle(TRANS("Secondary Segment")+" "+id);
        choice.onChange=[&owner,row,this]{
            choice.setTooltip(choice.getSelectedId()==0?"Select Segment":"Select Segment. Right-click or press Delete to clear the assignment.");
            choice.setTextWhenNothingSelected({});
            if(owner.selected)owner.selected(row,choice.getSelectedId());
        };
        play.popup=number.onClick;
        play.activated=[&owner,row](bool immediate){if(owner.pressed)owner.pressed(row,immediate);};
        setActivity(Activity::stopped,false);
    }
    void setChoices(const juce::StringArray& names,int selected,const juce::String& missing){
        if(names!=names_){names_=names;choice.clear(juce::dontSendNotification);choice.addItemList(names_,1);}
        choice.setTextWhenNothingSelected(missing);
        choice.setTooltip(missing.isNotEmpty()?missing:selected==0?"Select Segment":
            "Select Segment. Right-click or press Delete to clear the assignment.");
        choice.setSelectedId(selected,juce::dontSendNotification);
        updateChoiceEnabled();
    }
    void setActivity(Activity state,bool canStart){
        play.setEnabled(state!=Activity::stopped?state!=Activity::stopping:canStart);
        if(activity_==state)return;
        activity_=state;
        updateChoiceEnabled();
        const char* titles[]{"Play Secondary","Cancel Secondary launch","Stop Secondary at Boundary","Stopping Secondary"};
        const auto title=juce::String(titles[static_cast<std::size_t>(state)])+" "+number.getButtonText();
        play.setTitle(title);
        const char* tips[]{"Play.","Cancel launch.","Stop.","Stopping."};
        auto tip=juce::String(tips[static_cast<std::size_t>(state)]);
        if(state!=Activity::stopping&&number.getButtonText().getIntValue()<=SecondaryToolbar::shortcutRows)
            tip+=" (Ctrl+Alt+"+number.getButtonText()+")";
        play.setTooltip(tip+" Right click to set options.");
        using Icon=ProducerToolbarButton::Icon;
        play.setIcon(state==Activity::stopped?Icon::fromStart:state==Activity::waiting?Icon::none:Icon::stopAtBoundary);
        play.setButtonText(state==Activity::waiting?juce::String::fromUTF8("◷"):juce::String{});
    }
    void resized() override {
        auto area=getLocalBounds().reduced(3,5);
        number.setBounds(area.removeFromLeft(20));
        play.setBounds(area.removeFromRight(25));
        choice.setBounds(area);
    }
    void paint(juce::Graphics& output) override {
        if (index_+1 >= static_cast<std::size_t>(owner_.rowCount())) return;
        auto bounds = getLocalBounds();
        const auto separator = owner_.floating_ ? bounds.removeFromBottom(2).reduced(3, 0)
                                                : bounds.removeFromRight(2).reduced(0, 5);
        paintClassicControl(output, separator, "Secondary slot separators", [&](juce::Graphics& g) {
            drawSeparator(g, separator, !owner_.floating_);
        });
    }
    bool isPlayButton(const juce::Component& component) const {return &component==&play;}
    juce::String hoverStatus() const {
        if(!play.isShowing()||!play.isEnabled()||play.isCurrentlyBlockedByAnotherModalComponent())
            return {};
        const char* messages[]{"Trigger secondary segment ","Cancel secondary segment ","Stop secondary segment ","Stopping secondary segment "};
        auto message=juce::String(messages[static_cast<std::size_t>(*activity_)])+number.getButtonText();
        if(*activity_==Activity::stopped)message+=". Right click to set options.";
        return message;
    }
private:
    void updateChoiceEnabled(){
        choice.setEnabled(activity_==Activity::stopped&&!names_.isEmpty());
    }
    SecondaryToolbar& owner_;
    const std::size_t index_;
    SlotNumber number;
    SegmentChoice choice;
    PlayButton play;
    juce::StringArray names_;
    std::optional<Activity> activity_;
};

SecondaryToolbar::SecondaryToolbar() : countLook_(std::make_unique<SlotCountLook>()){
    addAndMakeVisible(count_);addAndMakeVisible(viewport_);
    viewport_.setViewedComponent(&strip_,false);
    viewport_.setScrollBarThickness(11);
    count_.setLookAndFeel(countLook_.get());
    count_.setSliderStyle(juce::Slider::IncDecButtons);
    count_.setTextBoxStyle(juce::Slider::TextBoxLeft,false,19,20);
    count_.setColour(juce::Slider::textBoxTextColourId,juce::Colours::black);
    count_.setColour(juce::Slider::textBoxBackgroundColourId,juce::Colours::white);
    count_.setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);
    count_.setRange(1,static_cast<double>(maximumRows),1);
    count_.setWantsKeyboardFocus(true);
    count_.setTitle(TRANS("Number of Secondary slots"));
    count_.setTooltip("Number of Secondary Segments");
    count_.onValueChange=[this]{setRowCount(rowCount());if(rowCountChanged)rowCountChanged(rowCount());};
    setRowCount(1);
}
SecondaryToolbar::~SecondaryToolbar(){dialog_.reset();viewport_.setViewedComponent(nullptr,false);}
int SecondaryToolbar::rowCount() const {return static_cast<int>(count_.getValue());}
void SecondaryToolbar::setRowCount(int count){
    count_.setValue(std::clamp(count,1,static_cast<int>(maximumRows)),juce::dontSendNotification);
    while(rows_.size()<static_cast<std::size_t>(rowCount())){
        const auto index=rows_.size();
        auto row=std::make_unique<Row>(*this,index);
        row->setChoices(choices_,selectedIds_[index],missing_[index]);
        strip_.addAndMakeVisible(*row);rows_.push_back(std::move(row));
    }
    resized();
}
void SecondaryToolbar::setFloating(bool floating){
    floating_=floating;
    resized();
    repaint();
}
int SecondaryToolbar::dockedWidth() const {return controlsWidth+rowCount()*rowWidth;}
int SecondaryToolbar::dockedHeight(int width) const {return rowHeight+(width<dockedWidth()?11:0);}
void SecondaryToolbar::setChoices(const juce::StringArray& names,const std::array<int,maximumRows>& selectedIds,
        const std::array<juce::String,maximumRows>& missing){
    choices_=names;selectedIds_=selectedIds;missing_=missing;
    for(std::size_t i=0;i<rows_.size();++i)rows_[i]->setChoices(names,selectedIds[i],missing[i]);
}
void SecondaryToolbar::setActivity(std::size_t row,Activity state,bool canStart){
    if(row<rows_.size())rows_[row]->setActivity(state,canStart);
}
juce::String SecondaryToolbar::hoverStatus() const {
    if(!isShowing())return {};
    const auto* component=juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse();
    const auto* row=component?dynamic_cast<const Row*>(component->getParentComponent()):nullptr;
    if(row&&isParentOf(row)&&row->isPlayButton(*component))return row->hoverStatus();
    return {};
}
void SecondaryToolbar::paint(juce::Graphics& output) {
    const auto countBounds = count_.getBounds();
    paintClassicControl(output, countBounds, "Secondary slot count frame", [&](juce::Graphics& g) {
        g.setColour(juce::Colour(0xff888888));
        g.drawRect(countBounds);
    });
    auto bounds = getLocalBounds();
    auto controls = floating_ ? bounds.removeFromTop(rowHeight) : bounds.removeFromLeft(controlsWidth).withHeight(rowHeight);
    const auto separator = floating_ ? controls.removeFromBottom(2).reduced(3, 0)
                                     : controls.removeFromRight(2).reduced(0, 5);
    paintClassicControl(output, separator, "Secondary toolbar separator", [&](juce::Graphics& g) {
        drawSeparator(g, separator, !floating_);
    });
}
void SecondaryToolbar::resized(){
    auto area=getLocalBounds();
    auto controls=floating_?area.removeFromTop(rowHeight):area.removeFromLeft(controlsWidth).withHeight(rowHeight);
    count_.setBounds(controls.removeFromLeft(39).reduced(2,5));
    viewport_.setBounds(area);
    viewport_.setScrollBarsShown(floating_,!floating_);
    const auto count=rowCount();
    const auto width=floating_?std::max(0,area.getWidth()-(count*rowHeight>area.getHeight()?11:0)):rowWidth;
    strip_.setSize(floating_?width:rowWidth*count,floating_?rowHeight*count:rowHeight);
    for(std::size_t i=0;i<rows_.size();++i){
        const auto n=static_cast<int>(i);
        rows_[i]->setVisible(n<count);
        rows_[i]->setBounds(floating_?0:n*rowWidth,floating_?n*rowHeight:0,width,rowHeight);
    }
    strip_.repaint();
}
void SecondaryToolbar::showOptions(std::size_t row){
    if(dialog_&&dialog_->isCurrentlyModal())return;
    auto dialog=std::make_unique<AuditionDialog>(*this,options_.at(row));
    auto* window=dialog.get();dialog_=std::move(dialog);
    window->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer<SecondaryToolbar>(this),row,
         dialog=juce::Component::SafePointer<AuditionDialog>(window)](int result){
            if(!safe||!dialog)return;
            dialog->setVisible(false);
            if(result==1)safe->options_[row]=dialog->form.value();
        }),false);
    window->form.ok.grabKeyboardFocus();
}
}
