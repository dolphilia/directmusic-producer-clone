#include "HarmonyKeyboard.h"
#include "../appearance/IconAssets.h"
#include "../appearance/ReskiaRaster.h"

namespace music=producer::music;
namespace {
constexpr bool blackKey(unsigned note) {
    constexpr bool black[]{false,true,false,true,false,false,true,false,true,false,true,false};
    return black[note%12];
}
}

class HarmonyKeyboard::Key final:public juce::Button {
public:
    Key(HarmonyKeyboard& keyboard,unsigned note):Button(juce::String{}),keyboard_(keyboard),note_(note) {
        setToggleable(true);
        setWantsKeyboardFocus(false);
        setMouseClickGrabsKeyboardFocus(false);
        onClick=[this]{keyboard_.activate(note_);};
    }
    void configure(bool selected,bool missing,bool root,bool flats) {
        missing_=missing;root_=root;
        setToggleState(selected,juce::dontSendNotification);
        auto name=HarmonyKeyboard::pitchName(note_,flats);
        if(keyboard_.octaves_>1)name+=juce::String(note_/12+1);
        auto description=keyboard_.getTitle()+" "+name;
        if(root)description+=" · root";
        if(missing)description+=" · chord tone outside scale";
        setTitle(description);setTooltip(description);
        repaint();
    }
private:
    HarmonyKeyboard& keyboard_;
    unsigned note_;
    bool missing_=false,root_=false;
    void paintButton(juce::Graphics& output,bool over,bool down) override {
        desktop::paintEditorRegion(output,getLocalBounds(),"Harmony keyboard keys",
            [&](juce::Graphics& g){paintKey(g,over,down);});
    }
    void paintKey(juce::Graphics& g,bool over,bool down) const {
        const bool black=blackKey(note_);
        const auto color=getToggleState()?keyboard_.selectedColour_:missing_?juce::Colour(0xff286abd)
            :black?juce::Colour(0xff252525):keyboard_.octaves_>1&&note_<24?juce::Colour(0xfff6e99a):juce::Colour(0xfffafafa);
        g.fillAll(!isEnabled()?juce::Colour(0xffb7b7b7):down?color.darker(0.2f):over?color.brighter(0.12f):color);
        const auto area=getLocalBounds();
        g.setColour(juce::Colour(0xff444444));g.drawRect(area,1);
        const bool light=getToggleState()||missing_||black;
        g.setColour(light?juce::Colours::white:juce::Colour(0xff292929));
        if(root_)desktop::drawControlIcon(g, "harmony-root", (getWidth()-4)*0.5f, getHeight()-8,
                                         light?juce::Colours::white:juce::Colour(0xff292929));
        else if(note_%12==0&&area.getWidth()>=6) {
            g.setFont(juce::FontOptions(8));
            g.drawText(keyboard_.octaves_==1?"C":juce::String(note_/12+1),area.withTop(area.getBottom()-12),juce::Justification::centred);
        }
        if(keyboard_.hasKeyboardFocus(false)&&keyboard_.caret_==note_){
            g.setColour(light?juce::Colours::white:juce::Colour(0xff000080));
            g.drawRect(getLocalBounds().reduced(1),1);
        }
    }
};

HarmonyKeyboard::HarmonyKeyboard(const juce::String& title,int octaves,juce::Colour selectedColour)
    :octaves_(octaves),selectedColour_(selectedColour) {
    setTitle(title);
    setWantsKeyboardFocus(true);
    for(unsigned note=0;note<static_cast<unsigned>(octaves_*12);++note) {
        auto key=std::make_unique<Key>(*this,note);
        addAndMakeVisible(*key);
        if(blackKey(note))key->setAlwaysOnTop(true);
        keys_.push_back(std::move(key));
    }
}
HarmonyKeyboard::~HarmonyKeyboard()=default;

juce::String HarmonyKeyboard::pitchName(unsigned note,bool flats) {
    constexpr const char* sharpNames[]{"C","C♯","D","D♯","E","F","F♯","G","G♯","A","A♯","B"};
    constexpr const char* flatNames[]{"C","D♭","D","E♭","E","F","G♭","G","A♭","A","B♭","B"};
    return juce::String::fromUTF8((flats?flatNames:sharpNames)[note%12]);
}
void HarmonyKeyboard::showChord(const music::SubChord& sub,bool enabled,bool flats) {
    const auto tones=music::chordTones(sub);
    show(tones.value_or(0),0,sub.root,enabled&&tones.has_value(),flats);
}
void HarmonyKeyboard::showScale(music::ChordKey key,std::uint64_t chord,bool enabled,bool flats) {
    const auto scale=music::scalePitchClasses(key);
    const auto pitchClasses=(chord|(chord>>12)|(chord>>24)|(chord>>36))&0xfff;
    show(scale.value_or(0),scale?(pitchClasses&~*scale):0,key.root%12,enabled&&scale.has_value(),flats);
}
void HarmonyKeyboard::show(std::uint64_t tones,std::uint64_t missing,int root,bool enabled,bool flats) {
    setEnabled(enabled);
    for(unsigned note=0;note<keys_.size();++note) {
        const auto bit=std::uint64_t{1}<<note;
        keys_[note]->configure((tones&bit)!=0,(missing&bit)!=0,static_cast<int>(note)==root,flats);
    }
}
void HarmonyKeyboard::resized() {
    const auto whites=octaves_*7;
    const auto blackWidth=std::max(3,getWidth()*2/(3*whites));
    int white=0;
    for(unsigned note=0;note<keys_.size();++note) {
        const auto x=white*getWidth()/whites;
        if(blackKey(note))keys_[note]->setBounds(x-blackWidth/2,0,blackWidth,getHeight()*3/5);
        else {
            ++white;
            keys_[note]->setBounds(x,0,white*getWidth()/whites-x,getHeight());
        }
    }
}
void HarmonyKeyboard::activate(unsigned note) {
    caret_=note;
    grabKeyboardFocus();
    repaint();
    if(toggle)toggle(note);
}
bool HarmonyKeyboard::keyPressed(const juce::KeyPress& key) {
    const auto previous=caret_;
    const auto code=key.getKeyCode();
    const auto last=static_cast<unsigned>(keys_.size()-1);
    if(code==juce::KeyPress::returnKey||code==juce::KeyPress::spaceKey)activate(caret_);
    else if(code==juce::KeyPress::leftKey&&caret_>0)--caret_;
    else if(code==juce::KeyPress::rightKey&&caret_<last)++caret_;
    else if(code==juce::KeyPress::homeKey)caret_=0;
    else if(code==juce::KeyPress::endKey)caret_=last;
    else return false;
    if(previous!=caret_)repaint();
    return true;
}
void HarmonyKeyboard::focusGained(FocusChangeType){repaint();}
void HarmonyKeyboard::focusLost(FocusChangeType){repaint();}

unsigned InversionKeyboard::firstWhiteKey(unsigned note) {
    return blackKey(note)?note+1:note;
}
unsigned InversionKeyboard::lastWhiteKey(unsigned note) {
    return blackKey(note)?note-1:note;
}

void InversionKeyboard::show(std::uint64_t tones,unsigned first,unsigned last,bool flats) {
    tones_=tones;
    first_=first;
    last_=last;
    juce::StringArray names;
    for(unsigned note=0;note<64;++note)
        if(tones&(std::uint64_t{1}<<note))
            names.add(HarmonyKeyboard::pitchName(note,flats)+juce::String(note/12+1));
    setText(names.isEmpty()?"—":names.joinIntoString(", "),juce::dontSendNotification);
    repaint();
}

void InversionKeyboard::paint(juce::Graphics& output) {
    desktop::paintEditorRegion(output,getLocalBounds(),"Inversion keyboard keys",
        [this](juce::Graphics& g){paintKeys(g);});
}

void InversionKeyboard::paintKeys(juce::Graphics& g) const {
    unsigned whiteKeys=0;
    for(auto note=first_;note<=last_;++note)
        if(!blackKey(note))++whiteKeys;
    const float keyWidth=static_cast<float>(getWidth())/static_cast<float>(whiteKeys);
    const auto key=[&](unsigned note,juce::Rectangle<float> area) {
        const bool selected=note<64&&(tones_&(std::uint64_t{1}<<note));
        g.setColour(selected?juce::Colours::red:blackKey(note)?juce::Colours::black:juce::Colours::white);
        g.fillRect(area);
        g.setColour(juce::Colours::black);
        g.drawRect(area,1.0f);
        if(note%12==0) {
            g.setFont(juce::FontOptions(8));
            g.drawText(juce::String(note/12+1),area.withTrimmedTop(area.getHeight()-10),juce::Justification::centred);
        }
    };
    float x=0;
    for(auto note=first_;note<=last_;++note)
        if(!blackKey(note)) {
            key(note,{x,0,keyWidth,static_cast<float>(getHeight())});
            x+=keyWidth;
        }
    x=0;
    for(auto note=first_-std::min(first_,1u);note<=last_;++note) {
        if(blackKey(note))key(note,{x-keyWidth*0.29f,0,keyWidth*0.58f,static_cast<float>(getHeight())*0.57f});
        else if(note>=first_)x+=keyWidth;
    }
}
