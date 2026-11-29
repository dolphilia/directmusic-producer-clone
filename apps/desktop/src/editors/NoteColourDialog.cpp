#include "NoteColourDialog.h"
#include "../appearance/ProducerLook.h"
#include "../appearance/ReskiaRaster.h"
#include <juce_gui_extra/juce_gui_extra.h>
#include <algorithm>

namespace desktop {
namespace {
constexpr std::array<std::uint32_t,48> basicColours{
    0xff8080,0xffff80,0x80ff80,0x00ff80,0x80ffff,0x0080ff,0xff80c0,0xff80ff,
    0xff0000,0xffff00,0x80ff00,0x00ff40,0x00ffff,0x0080c0,0x8080c0,0xff00ff,
    0x804040,0xff8040,0x00ff00,0x008080,0x004080,0x8080ff,0x800040,0xff0080,
    0x800000,0xff8000,0x008000,0x008040,0x0000ff,0x0000a0,0x800080,0x8000ff,
    0x400000,0x804000,0x004000,0x004040,0x000080,0x000040,0x400040,0x400080,
    0x000000,0x808000,0x808040,0x808080,0x408080,0xc0c0c0,0x400040,0xffffff};
constexpr int compactWidth=260,expandedWidth=513,formHeight=344;

class ColourSliderLook final : public juce::LookAndFeel_V2 {
    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height, float value,
                          float, float, juce::Slider::SliderStyle, juce::Slider& slider) override {
        const juce::Rectangle<int> track{x, y, width, height};
        const juce::Rectangle<int> thumb{juce::roundToInt(value) - 3, track.getCentreY() - 7, 6, 15};
        drawProducerHorizontalSlider(g, track, thumb, slider.isEnabled());
        if (slider.hasKeyboardFocus(false)) drawProducerFocusDots(g, track.reduced(1));
    }
};

#if PRODUCER_DESKTOP_RESKIA
class NoteColourRaster final : public juce::CachedComponentImage {
public:
    explicit NoteColourRaster(juce::Component& form) : form_(form) {}

    void paint(juce::Graphics& output) override {
        paintClassicControl(output, form_.getLocalBounds(), "Note color dialog", [&](juce::Graphics& graphics) {
            form_.paintEntireComponent(graphics, false);
        });
    }

    bool invalidateAll() override { return true; }
    bool invalidate(const juce::Rectangle<int>&) override { return true; }
    void releaseResources() override {}

private:
    juce::Component& form_;
};
#endif

class ColourSwatch final : public juce::Button {
public:
    ColourSwatch():Button({}) {
        setClickingTogglesState(true);
        setWantsKeyboardFocus(false);
        setMouseClickGrabsKeyboardFocus(false);
    }
    void show(std::uint32_t rgb,const juce::String& label) {
        colour_=juce::Colour(0xff000000u|rgb);
        setTitle(label+" #"+juce::String::toHexString(static_cast<int>(rgb)).paddedLeft('0',6).toUpperCase());
        repaint();
    }
    bool focusFrame=false;
private:
    void paintButton(juce::Graphics& g,bool,bool) override {
        const auto bounds=getLocalBounds().reduced(3,2);
        g.setColour(colour_);
        g.fillRect(bounds);
        drawProducerInsetTextFrame(g,bounds,true);
        if(getToggleState()){
            g.setColour(juce::Colours::black);
            g.drawRect(bounds.expanded(1));
            if(focusFrame)drawProducerFocusDots(g,getLocalBounds());
        }
    }
    juce::Colour colour_;
};

template<std::size_t Size>
class ColourPalette final : public juce::Component {
public:
    ColourPalette(const juce::String& label,const std::array<std::uint32_t,Size>& colours):colours_(colours) {
        setTitle(label);
        setWantsKeyboardFocus(true);
        for(std::size_t i=0;i<Size;++i){
            auto& swatch=swatches_[i];
            swatch.setBounds(static_cast<int>(i%8)*30,static_cast<int>(i/8)*25,27,24);
            swatch.onClick=[this,i]{choose(static_cast<int>(i));grabKeyboardFocus();};
            setColour(i,colours_[i]);
            addAndMakeVisible(swatch);
        }
        setSize(237,static_cast<int>(Size/8)*25);
    }
    void setColour(std::size_t index,std::uint32_t rgb) {
        colours_[index]=rgb;
        const auto name=Size==basicColours.size()?getTitle():getTitle()+" "+juce::String(static_cast<int>(index+1));
        swatches_[index].show(rgb,name);
    }
    void select(int index) {
        selected_=index;
        for(std::size_t i=0;i<Size;++i)
            swatches_[i].setToggleState(static_cast<int>(i)==index,juce::dontSendNotification);
        updateFocus();
    }
    int selected() const {return selected_;}
    std::function<void(std::uint32_t)> apply;
private:
    void choose(int index) {
        select(index);
        if(apply)apply(colours_[static_cast<std::size_t>(index)]);
    }
    bool keyPressed(const juce::KeyPress& key) override {
        const int last=static_cast<int>(Size)-1;
        if(key==juce::KeyPress::homeKey){choose(0);return true;}
        if(key==juce::KeyPress::endKey){choose(last);return true;}
        const auto code=key.getKeyCode();
        int step=0;
        if(code==juce::KeyPress::leftKey)step=-1;
        else if(code==juce::KeyPress::rightKey)step=1;
        else if(code==juce::KeyPress::upKey)step=-8;
        else if(code==juce::KeyPress::downKey)step=8;
        else if(code!=juce::KeyPress::spaceKey)return false;
        choose(selected_<0?0:std::clamp(selected_+step,0,last));
        return true;
    }
    void focusGained(FocusChangeType) override {updateFocus();}
    void focusLost(FocusChangeType) override {updateFocus();}
    void updateFocus() {
        for(auto& swatch:swatches_){
            swatch.focusFrame=hasKeyboardFocus(false);
            swatch.repaint();
        }
    }
    std::array<std::uint32_t,Size> colours_;
    std::array<ColourSwatch,Size> swatches_;
    int selected_=-1;
};

class NoteColourWindow final : public juce::DialogWindow, private juce::ChangeListener {
public:
    NoteColourWindow(juce::Component& owner,std::uint32_t rgb,CustomNoteColours& custom)
        :DialogWindow("Color",juce::Colour(0xffefefef),false,false),
         colours_(custom),custom_("Custom color",custom),rgb_(rgb) {
        form_.setSize(compactWidth,formHeight);
        for(auto* c:std::initializer_list<juce::Component*>{&basicLabel_,&basic_,&customLabel_,&custom_,&define_,&ok_,&cancel_})
            form_.addAndMakeVisible(*c);
        for(auto* label:{&basicLabel_,&customLabel_}){
            label->setBorderSize({});
            label->setFont(juce::FontOptions(11.0f));
        }
        basicLabel_.setBounds(8,5,160,17);
        basic_.setTopLeftPosition(9,24);
        customLabel_.setBounds(8,196,160,17);
        custom_.setTopLeftPosition(9,216);
        define_.setBounds(8,278,242,25);
        ok_.setBounds(8,309,77,26);
        cancel_.setBounds(92,309,77,26);
        basic_.setExplicitFocusOrder(1);
        custom_.setExplicitFocusOrder(2);
        define_.setExplicitFocusOrder(3);
        ok_.setExplicitFocusOrder(8);
        cancel_.setExplicitFocusOrder(9);
        ok_.isDefault=[this]{return !cancel_.hasKeyboardFocus(false);};
        cancel_.isDefault=[this]{return cancel_.hasKeyboardFocus(false);};
        ok_.onClick=[this]{exitModalState(1);};
        cancel_.onClick=[this]{closeButtonPressed();};
        define_.onClick=[this]{showCustomControls();};
        basic_.apply=[this](auto colour){custom_.select(-1);showColour(colour);};
        custom_.apply=[this](auto colour){basic_.select(-1);showColour(colour);};
        if(const auto match=std::ranges::find(basicColours,rgb);match!=basicColours.end())
            basic_.select(static_cast<int>(match-basicColours.begin()));
        else if(const auto customMatch=std::ranges::find(colours_,rgb);customMatch!=colours_.end())
            custom_.select(static_cast<int>(customMatch-colours_.begin()));

        picker_.setTitle("Custom color spectrum");
        picker_.setColour(juce::ColourSelector::backgroundColourId,juce::Colour(0xffefefef));
        picker_.setColour(juce::ColourSelector::labelTextColourId,juce::Colours::black);
        for(auto* child:picker_.getChildren())if(auto* slider=dynamic_cast<juce::Slider*>(child)){
            slider->setLookAndFeel(&sliderLook_);
            slider->setTitle(slider->getName());
            slider->setColour(juce::Slider::textBoxTextColourId,juce::Colours::black);
            slider->setColour(juce::Slider::textBoxBackgroundColourId,juce::Colours::white);
        }
        picker_.setBounds(262,8,241,297);
        picker_.setExplicitFocusOrder(4);
        picker_.setCurrentColour(juce::Colour(0xff000000u|rgb_),juce::dontSendNotification);
        picker_.addChangeListener(this);
        add_.setBounds(262,309,241,26);
        add_.setExplicitFocusOrder(7);
        add_.onClick=[this]{addCustomColour();};
        form_.addChildComponent(picker_);
        form_.addChildComponent(add_);

#if PRODUCER_DESKTOP_RESKIA
        if (juce::SystemStats::getEnvironmentVariable("PRODUCER_RESKIA_CONTROLS", {}) == "1")
            form_.setCachedComponentImage(new NoteColourRaster(form_));
#endif

        setAssociatedComponent(&owner);
        setLookAndFeel(&owner.getLookAndFeel());
        setUsingNativeTitleBar(true);
        setContentNonOwned(&form_,true);
        const auto anchor=owner.getScreenBounds();
        setTopLeftPosition(anchor.getX()+7,anchor.getY());
        fitOnScreen();
        desktop::addAppOwnedWindowToDesktop(*this, "Note colours");
    }
    ~NoteColourWindow() override {
        picker_.removeChangeListener(this);
        clearContentComponent();
    }
    void focusPalette(){
        if(custom_.selected()>=0)custom_.grabKeyboardFocus();else basic_.grabKeyboardFocus();
    }
    std::uint32_t colour() const {return picker_.getCurrentColour().getARGB()&0xffffffu;}
private:
    void closeButtonPressed() override {exitModalState(0);}
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::escapeKey){closeButtonPressed();return true;}
        if(key==juce::KeyPress::returnKey){exitModalState(cancel_.hasKeyboardFocus(false)?0:1);return true;}
        return DialogWindow::keyPressed(key);
    }
    void fitOnScreen() {
        if(const auto* display=juce::Desktop::getInstance().getDisplays().getDisplayForRect(getBounds()))
            setBounds(getBounds().constrainedWithin(display->userBounds.toNearestInt()));
    }
    void showCustomControls(){
        define_.setEnabled(false);
        form_.setSize(expandedWidth,formHeight);
        picker_.setVisible(true);
        add_.setVisible(true);
        fitOnScreen();
        picker_.grabKeyboardFocus();
    }
    void showColour(std::uint32_t rgb) {
        rgb_=rgb;
        picker_.setCurrentColour(juce::Colour(0xff000000u|rgb),juce::dontSendNotification);
    }
    void addCustomColour(){
        const auto index=static_cast<std::size_t>(std::max(0,custom_.selected()));
        colours_[index]=colour();
        custom_.setColour(index,colours_[index]);
        basic_.select(-1);
        custom_.select(static_cast<int>(index));
        custom_.grabKeyboardFocus();
    }
    void changeListenerCallback(juce::ChangeBroadcaster*) override {
        if(colour()==rgb_)return;
        rgb_=colour();
        basic_.select(-1);
    }
    juce::Component form_;
    CustomNoteColours& colours_;
    juce::Label basicLabel_{{},"Basic colors:"},customLabel_{{},"Custom colors:"};
    ColourPalette<basicColours.size()> basic_{"Basic color",basicColours};
    ColourPalette<16> custom_;
    ProducerDialogButton define_{"Define Custom Colors >>"},ok_{"OK"},cancel_{"Cancel"},add_{"Add to Custom Colors"};
    ColourSliderLook sliderLook_;
    juce::ColourSelector picker_{juce::ColourSelector::showColourAtTop|juce::ColourSelector::editableColour|
                                 juce::ColourSelector::showSliders|juce::ColourSelector::showColourspace,4,5};
    std::uint32_t rgb_;
};
}

std::unique_ptr<juce::DialogWindow> noteColourDialog(juce::Component& owner,std::uint32_t rgb,CustomNoteColours& custom,
    std::function<void(std::optional<std::uint32_t>)> finished){
    auto dialog=std::make_unique<NoteColourWindow>(owner,rgb,custom);
    dialog->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer(dialog.get()),finished=std::move(finished)](int result){
            if(!safe)return;
            const auto selected=result==1?std::optional(safe->colour()):std::nullopt;
            safe->setVisible(false);
            finished(selected);
        }),false);
    dialog->focusPalette();
    return dialog;
}
}
