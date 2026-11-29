#include "DlsEditor.h"
#include "../appearance/ProducerLook.h"
#include "../appearance/ReskiaRaster.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <producer/formats/dls_edit.h>
#include <producer/formats/wave_edit.h>
#include <algorithm>
#include <bit>
#include <cmath>
#include <numbers>
namespace dm=producer::formats::directmusic;
namespace {
long long number(const juce::TextEditor& field,long long low,long long high){const auto text=field.getText().trim().toStdString();std::size_t used=0;long long value=0;try{value=std::stoll(text,&used);}catch(...){throw std::runtime_error("Enter a whole number");}if(used!=text.size()||value<low||value>high)throw std::runtime_error("Value outside allowed range");return value;}
double decimal(const juce::TextEditor& field,double low,double high){const auto text=field.getText().trim().toStdString();std::size_t used=0;double value=0;try{value=std::stod(text,&used);}catch(...){throw std::runtime_error("Enter a number");}if(used!=text.size()||!std::isfinite(value)||value<low||value>high)throw std::runtime_error("Value outside allowed range");return value;}
juce::String noteName(int note){return juce::MidiMessage::getMidiNoteName(note,true,true,5);}
int noteNumber(const juce::TextEditor& field){
    const auto text=field.getText().trim();
    for(int key=0;key<128;++key)if(text.equalsIgnoreCase(noteName(key)))return key;
    return static_cast<int>(number(field,0,127));
}
bool hasArticulation(const producer::formats::Chunk& owner){
    return owner.find("LIST","lart")||owner.find("LIST","lar2");
}
}
class DlsEditor::Canvas final:public juce::Component {
public:
    explicit Canvas(DlsEditor& editor):owner(editor){setTitle("DLS waveform and key range");setWantsKeyboardFocus(true);}
    void paint(juce::Graphics& output) override {
#if PRODUCER_DESKTOP_RESKIA
        desktop::paintWithOptionalReskia(output, getLocalBounds(), "PRODUCER_RESKIA_EDITORS", "DLS waveform",
            [this](juce::Graphics& g){paintWaveform(g);});
#else
        paintWaveform(output);
#endif
    }
    void paintWaveform(juce::Graphics& g) {
        if(owner.showPoolWave_){paintPoolWave(g);return;}
        g.fillAll(juce::Colour(0xffd4d0c8));const auto area=getLocalBounds().reduced(8);auto waveArea=area.withTrimmedBottom(64);g.setColour(juce::Colour(0xfff7f7f7));g.fillRect(waveArea);g.setColour(juce::Colour(0xff808080));g.drawRect(waveArea);g.drawHorizontalLine(waveArea.getCentreY(),static_cast<float>(waveArea.getX()),static_cast<float>(waveArea.getRight()));
        if(owner.wave_<owner.view_.waves.size()){const auto& pcm=owner.view_.waves[owner.wave_].mono;
            const bool edit=owner.page_.getSelectedId()==5&&!pcm.empty();
            if(edit){const auto a=std::clamp<juce::int64>(owner.fields_[0].getText().getLargeIntValue(),0,static_cast<juce::int64>(pcm.size())),b=std::clamp<juce::int64>(owner.fields_[1].getText().getLargeIntValue(),0,static_cast<juce::int64>(pcm.size()));if(b>a&&(a!=0||b!=static_cast<juce::int64>(pcm.size()))){g.setColour(juce::Colour(0xffc4d7ef));g.fillRect(waveArea.getX()+static_cast<float>(a)*waveArea.getWidth()/pcm.size(),static_cast<float>(waveArea.getY()),static_cast<float>(b-a)*waveArea.getWidth()/pcm.size(),static_cast<float>(waveArea.getHeight()));}}
            g.setColour(edit?juce::Colours::black:juce::Colour(0xff000080));
            const auto level=[&](float value){return waveArea.getCentreY()-value*std::max(0,waveArea.getHeight()/2-3);};
            const auto width=static_cast<std::size_t>(std::max(0,waveArea.getWidth()));
            if(!pcm.empty()&&pcm.size()<=width*2){
                juce::Path trace;
                trace.startNewSubPath(static_cast<float>(waveArea.getX()),level(pcm.front()));
                const auto step=static_cast<float>(width-1)/std::max<std::size_t>(1,pcm.size()-1);
                for(std::size_t i=1;i<pcm.size();++i)trace.lineTo(waveArea.getX()+i*step,level(pcm[i]));
                g.strokePath(trace,juce::PathStrokeType(1));
            }else for(std::size_t x=0;x<width&&!pcm.empty();++x){
                const auto start=x*pcm.size()/width,end=(x+1)*pcm.size()/width;
                const auto [lo,hi]=std::minmax_element(pcm.begin()+start,pcm.begin()+end);
                g.drawVerticalLine(waveArea.getX()+static_cast<int>(x),level(*hi),level(*lo)+1);
            }
            if(edit){
                const auto at=std::clamp<juce::int64>(owner.fields_[3].getText().getLargeIntValue(),0,static_cast<juce::int64>(pcm.size()));
                const auto marker=[&](std::size_t frame,juce::Colour colour){
                    const auto x=std::min(waveArea.getRight()-1,waveArea.getX()+static_cast<int>(frame*waveArea.getWidth()/pcm.size()));
                    g.setColour(colour);g.drawVerticalLine(x,static_cast<float>(waveArea.getY()),static_cast<float>(waveArea.getBottom()));
                };
                if(at>0)marker(static_cast<std::size_t>(at),juce::Colour(0xff666666));
                const auto [begin,end]=owner.waveformLoop_.value_or(std::pair{std::size_t{0},pcm.size()});
                marker(begin,juce::Colour(0xff00853f));
                marker(end,juce::Colour(0xff164680));
            }
        }
        const auto keys=area.withTop(area.getBottom()-52);const float width=keys.getWidth()/128.0f;
        for(int key=0;key<128;++key){const auto pc=key%12;const bool black=pc==1||pc==3||pc==6||pc==8||pc==10;bool range=false;for(const auto& r:owner.view_.regions)if(r.instrument==owner.instrument_&&(!owner.region_||r.index==*owner.region_)&&key>=r.keyLow&&key<=r.keyHigh)range=true;g.setColour(range?juce::Colour(black?0xff607ca4:0xffa8c2e8):(black?juce::Colours::black:juce::Colours::white));g.fillRect(keys.getX()+key*width,static_cast<float>(keys.getY()),std::max(1.0f,width-1),static_cast<float>(keys.getHeight()));}
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if(owner.showPoolWave_&&e.mods.isPopupMenu())return;
        if(!owner.showPoolWave_&&e.y>getHeight()-64){
            owner.play(std::clamp(static_cast<int>((e.x-8)*128.0/std::max(1,getWidth()-16)),0,127));
            return;
        }
        if(owner.page_.getSelectedId()==5&&waveArea().contains(e.getPosition())&&frames()){
            drag_=frame(e.x);select(e.x);
        }
    }
    void mouseDrag(const juce::MouseEvent& e) override {if(drag_&&owner.page_.getSelectedId()==5&&frames())select(e.x);}
    void mouseUp(const juce::MouseEvent&) override {drag_.reset();}
private:
    DlsEditor& owner;std::optional<std::size_t> drag_;
    juce::Rectangle<int> waveArea() const{
        if(!owner.showPoolWave_)return getLocalBounds().reduced(8).withTrimmedBottom(64);
        const auto remaining=frames()-std::min(owner.waveFirst_,frames());
        const auto width=std::min<double>(getWidth(),std::ceil(remaining/owner.waveFramesPerPoint_));
        return getLocalBounds().withWidth(static_cast<int>(width));
    }
    std::size_t frames() const{return owner.wave_<owner.view_.waves.size()?owner.view_.waves[owner.wave_].mono.size():0;}
    std::size_t frame(int x) const{
        if(owner.showPoolWave_){
            const auto offset=static_cast<std::size_t>(std::clamp(x,0,getWidth())*owner.waveFramesPerPoint_);
            return std::min(frames()-1,owner.waveFirst_+offset);
        }
        return std::min(frames()-1,static_cast<std::size_t>(std::clamp((x-waveArea().getX())/double(std::max(1,waveArea().getWidth())),0.0,1.0)*frames()));
    }
    void select(int x){const auto at=frame(x);owner.setPcmSelection(std::min(*drag_,at),std::max(*drag_,at)+1,*drag_);}
    void paintPoolWave(juce::Graphics& g){
        g.fillAll(juce::Colour(0xffefefef));
        const auto area=waveArea();
        if(area.isEmpty())return;
        g.setColour(juce::Colours::white);g.fillRect(area);
        const auto& pcm=owner.view_.waves[owner.wave_].mono;
        const auto first=owner.waveFirst_;
        const auto scale=owner.waveFramesPerPoint_;
        const auto centre=area.getCentreY();
        const auto level=[&](float value){return centre-value*std::max(0,area.getHeight()*2/5-2);};
        const auto xAt=[&](std::size_t at){return static_cast<float>((at-first)/scale);};
        const auto begin=static_cast<std::size_t>(std::clamp<juce::int64>(owner.fields_[0].getText().getLargeIntValue(),0,pcm.size()));
        const auto end=static_cast<std::size_t>(std::clamp<juce::int64>(owner.fields_[1].getText().getLargeIntValue(),0,pcm.size()));
        if(end>begin+1&&(begin!=0||end!=pcm.size())){
            const auto left=xAt(std::max(begin,first)),right=xAt(std::max(end,first));
            g.setColour(juce::Colour(0xffc4d7ef));
            g.fillRect(static_cast<float>(left),0.0f,static_cast<float>(right-left),static_cast<float>(area.getHeight()));
        }
        g.setColour(juce::Colour(0xffa0a0a0));g.drawHorizontalLine(centre,0.0f,static_cast<float>(area.getRight()));
        juce::Path trace;
        trace.startNewSubPath(0,level(pcm[first]));
        const auto stride=static_cast<std::size_t>(std::max(1.0,scale));
        for(auto sample=first+stride;sample<pcm.size()&&xAt(sample)<area.getWidth();sample+=stride)
            trace.lineTo(xAt(sample),level(pcm[sample]));
        g.setColour(juce::Colours::black);g.strokePath(trace,juce::PathStrokeType(1));
        const auto marker=[&](std::size_t at,juce::Colour colour,bool dashed){
            if(at<first||xAt(at)>area.getRight())return;
            g.setColour(colour);
            const auto x=std::min(getWidth()-1,static_cast<int>(xAt(at)));
            const auto bottom=static_cast<float>(area.getBottom());
            if(dashed){
                constexpr float dashes[]{2.0f,2.0f};
                g.drawDashedLine({x+0.5f,0.0f,x+0.5f,bottom},dashes,2);
            }else g.drawVerticalLine(x,0.0f,bottom);
        };
        if(owner.waveformLoop_){
            const auto [start,stop]=*owner.waveformLoop_;
            marker(start,juce::Colour(0xff00853f),false);
            marker(stop-1,juce::Colour(0xff193da2),false);
        }else{
            marker(0,juce::Colour(0xff19752d),true);
            marker(pcm.size(),juce::Colour(0xff193da2),true);
        }
    }
};
class DlsEditor::InstrumentPanel final : public juce::Component {
public:
    explicit InstrumentPanel(DlsEditor& editor):owner(editor),keyboard(*this),graph(*this){
        for(auto* component:std::initializer_list<juce::Component*>{&instrumentFrame,&regionFrame,&articulationFrame,
            &keyboard,&graph,&wave,&condition,&drums,&overlap,&useInstrument,&dls1,&details,&waveEdit,&stop})
            addAndMakeVisible(component);
        for(auto* frame:{&instrumentFrame,&regionFrame,&articulationFrame})frame->setInterceptsMouseClicks(false,false);
        for(auto* toggle:{&useInstrument,&dls1})toggle->setEnabled(false);
        condition.setTitle("Region Condition");
        condition.setJustificationType(juce::Justification::centredLeft);
        condition.setFont(juce::FontOptions(11));
        condition.setColour(juce::Label::backgroundColourId,juce::Colour(0xfff5f5f5));
        condition.setColour(juce::Label::outlineColourId,juce::Colour(0xff808080));
        wave.setTitle("Region Wave");
        wave.onChange=[this]{
            if(wave.getSelectedId()>0)
                editRegion([this](auto& r){r.wave=static_cast<std::size_t>(wave.getSelectedId()-1);});
        };
        details.onClick=[this]{owner.openCollection();};
        waveEdit.onClick=[this]{if(selected)owner.openPoolWave(selected->wave);};
        stop.onClick=[this]{if(owner.stopAudition)owner.stopAudition();};
        drums.onClick=[this]{editBank();};
        overlap.onClick=[this]{editRegion([this](auto& r){
            constexpr unsigned selfNonExclusive=1;
            r.options=static_cast<std::uint16_t>((r.options&~selfNonExclusive)|(overlap.getToggleState()?selfNonExclusive:0));
        });};
        for(auto* field:{&msb,&lsb,&patch,&root,&lowKey,&highKey,&lowVelocity,&highVelocity,&group,
            &attack,&decay,&sustain,&release}){
            addAndMakeVisible(field->label);addAndMakeVisible(field->value);
            field->label.setFont(juce::FontOptions(11));
            field->value.setFont(juce::FontOptions(11));
            field->value.setTitle(field->label.getText());
            field->value.setSelectAllWhenFocused(true);
            field->value.onEscapeKey=[this]{refresh();};
        }
        for(auto* field:{&msb,&lsb,&patch})field->value.onReturnKey=[this]{editBank();};
        bindRegion(root,[](auto& r,const auto& f){r.unityNote=static_cast<std::uint16_t>(noteNumber(f));});
        bindRegion(lowKey,[](auto& r,const auto& f){r.keyLow=static_cast<std::uint16_t>(noteNumber(f));});
        bindRegion(highKey,[](auto& r,const auto& f){r.keyHigh=static_cast<std::uint16_t>(noteNumber(f));});
        bindRegion(lowVelocity,[](auto& r,const auto& f){r.velocityLow=static_cast<std::uint16_t>(number(f,0,127));});
        bindRegion(highVelocity,[](auto& r,const auto& f){r.velocityHigh=static_cast<std::uint16_t>(number(f,0,127));});
        bindRegion(group,[](auto& r,const auto& f){
            r.keyGroup=f.getText().trim().equalsIgnoreCase("No Group")?0:static_cast<std::uint16_t>(number(f,0,15));
        });
        using Envelope=producer::music::Envelope;
        bindEnvelope(attack,&Envelope::attack,60);
        bindEnvelope(decay,&Envelope::decay,60);
        bindEnvelope(sustain,&Envelope::sustain,100);
        release.value.onReturnKey=[this]{
            const auto displayed=juce::String(envelope.release,3);
            if(release.value.getText().trim()==displayed){
                release.show(displayed);
                graph.grabKeyboardFocus();
                return;
            }
            if(owner.change("DLS Volume Release",[this](auto& document){
                dm::setDlsInstrumentRelease(document,owner.instrument_,decimal(release.value,0,60));
            }))graph.grabKeyboardFocus();
        };
        attack.label.setColour(juce::Label::textColourId,juce::Colours::red);
        decay.label.setColour(juce::Label::textColourId,juce::Colour(0xff338455));
        release.label.setColour(juce::Label::textColourId,juce::Colours::blue);
        for(auto& tab:articulationTabs){
            addAndMakeVisible(tab);
            tab.setEnabled(false);
        }
        volume.setFont(juce::FontOptions(11));
        volume.setJustificationType(juce::Justification::centred);
        volume.setColour(juce::Label::backgroundColourId,juce::Colour(0xfff5f5f5));
        volume.setColour(juce::Label::outlineColourId,juce::Colour(0xff808080));
        addAndMakeVisible(volume);
        highKey.value.setTitle("Note Range high");
        highVelocity.value.setTitle("Velocity Range high");
    }

    void refresh(){
        if(owner.instrument_>=owner.view_.instruments.size())return;
        const auto& i=owner.view_.instruments[owner.instrument_];
        const auto& instrument=dm::dlsInstrumentAt(owner.document->root(),owner.instrument_);
        msb.show((i.bank>>8)&127u);lsb.show(i.bank&127u);patch.show(i.program);
        drums.setToggleState((i.bank&0x80000000u)!=0,juce::dontSendNotification);
        selected=nullptr;
        for(const auto& r:owner.view_.regions)
            if(r.instrument==owner.instrument_&&owner.region_&&r.index==*owner.region_)selected=&r;
        const auto* region=selected?&dm::dlsRegionAt(owner.document->root(),owner.instrument_,selected->index):nullptr;
        wave.clear(juce::dontSendNotification);
        for(std::size_t index=0;index<owner.view_.waves.size();++index){
            const auto& name=owner.view_.waves[index].name;
            wave.addItem(name.empty()?"Wave "+juce::String(index+1):juce::String(name),static_cast<int>(index+1));
        }
        if(selected){
            wave.setSelectedId(static_cast<int>(selected->wave+1),juce::dontSendNotification);
            root.show(noteName(selected->unityNote));
            lowKey.show(noteName(selected->keyLow));highKey.show(noteName(selected->keyHigh));
            lowVelocity.show(selected->velocityLow);highVelocity.show(selected->velocityHigh);
            group.show(selected->keyGroup?juce::String(selected->keyGroup):juce::String("No Group"));
        }else for(auto* field:{&root,&lowKey,&highKey,&lowVelocity,&highVelocity,&group})field->show(juce::String{});
        condition.setText(region&&region->find("cdl ")?"Conditional":"<None>",juce::dontSendNotification);
        useInstrument.setToggleState(region&&!hasArticulation(*region),juce::dontSendNotification);
        overlap.setToggleState(selected&&(selected->options&1u),juce::dontSendNotification);
        for(auto* component:std::initializer_list<juce::Component*>{&wave,&waveEdit,&overlap,&root.value,
            &lowKey.value,&highKey.value,&lowVelocity.value,&highVelocity.value,&group.value})
            component->setEnabled(selected!=nullptr);
        dls1.setToggleState(instrument.find("LIST","lar2")==nullptr,juce::dontSendNotification);
        unsigned unsupported=0;
        envelope=dm::dlsEnvelope(instrument,nullptr,unsupported);
        attack.show(juce::String(envelope.attack,3));decay.show(juce::String(envelope.decay,3));
        sustain.show(juce::String(envelope.sustain*100,1));release.show(juce::String(envelope.release,3));
        keyboard.repaint();graph.repaint();
    }

    void resized() override{
        const int w=std::min(getWidth()-16,724);
        keyboard.setBounds(8,8,std::min(w,631),78);
        instrumentFrame.setBounds(8,87,w,53);
        msb.place(15,107,31,49);lsb.place(104,107,31,49);patch.place(194,107,38,49);
        drums.setBounds(288,107,75,21);stop.setBounds(w-60,107,60,21);
        regionFrame.setBounds(8,141,w,101);
        wave.setBounds(59,159,186,21);waveEdit.setBounds(251,159,46,21);
        root.place(311,159,31,61);condition.setBounds(485,159,w-493,21);
        lowKey.place(15,186,83,60);highKey.place(172,186,22,60);
        lowVelocity.place(257,186,96,57);highVelocity.place(425,186,22,57);
        overlap.setBounds(15,212,156,21);useInstrument.setBounds(179,212,173,21);
        group.place(365,212,67,70);
        articulationFrame.setBounds(8,243,w,268);
        volume.setBounds(20,263,68,21);
        int x=97;
        for(auto& tab:articulationTabs){tab.setBounds(x,263,68,21);x+=77;}
        dls1.setBounds(x+15,263,135,21);
        attack.place(24,333,72,52);decay.place(24,388,72,52);
        sustain.place(24,415,72,52);release.place(24,442,72,52);
        graph.setBounds(258,295,std::min(402,w-258),102);
        details.setBounds(20,478,112,23);
    }
    void paint(juce::Graphics& output) override{
        desktop::paintEditorRegion(output,getLocalBounds(),"DLS instrument panel",[](juce::Graphics& g){
            g.fillAll(juce::Colour(0xffececec));
            g.setColour(juce::Colours::black);g.setFont(juce::FontOptions(11));
            g.drawText("Wave",15,159,42,21,juce::Justification::centredLeft);
            g.drawText("Condition",426,159,56,21,juce::Justification::centredLeft);
            g.drawText("seconds",96,307,58,18,juce::Justification::centredLeft);
        });
    }

private:
    struct Field{
        explicit Field(const juce::String& title):label({},title){}
        juce::Label label;
        ProducerInsetTextEditor value;
        void show(unsigned n){show(juce::String(n));}
        void show(const juce::String& text){value.setText(text,juce::dontSendNotification);}
        void place(int x,int y,int labelWidth,int width){
            label.setBounds(x,y,labelWidth,21);value.setBounds(x+labelWidth,y,width,21);
        }
    };
    class Keyboard final : public juce::Component{
    public:
        explicit Keyboard(InstrumentPanel& panel):owner(panel){setTitle("DLS layers and audition keyboard");}
        void paint(juce::Graphics& output) override{
#if PRODUCER_DESKTOP_RESKIA
            desktop::paintWithOptionalReskia(output, getLocalBounds(), "PRODUCER_RESKIA_EDITORS", "DLS instrument keyboard",
                [this](juce::Graphics& g){paintKeyboard(g);});
#else
            paintKeyboard(output);
#endif
        }
        void paintKeyboard(juce::Graphics& g) const {
            const auto area=getLocalBounds().withTrimmedLeft(31);
            const auto keys=area.withTrimmedTop(42);
            g.setColour(juce::Colours::white);g.fillRect(area);
            g.setFont(juce::FontOptions(10));
            for(int layer=1;layer<=3;++layer){
                const int y=32-layer*10;
                g.setColour(juce::Colours::black);g.drawText(juce::String(layer),0,y-3,29,10,juce::Justification::centredRight);
                constexpr float dash[]{2,2};g.setColour(juce::Colour(0xff468e9e));
                g.drawDashedLine({float(area.getX()),float(y+8),float(area.getRight()),float(y+8)},dash,2);
            }
            g.setColour(juce::Colours::black);g.drawText("DLS1",0,31,29,11,juce::Justification::centredRight);
            g.setColour(juce::Colour(0xffffffab));g.fillRect(area.withY(32).withHeight(10));
            for(const auto& region:owner.owner.view_.regions)if(region.instrument==owner.owner.instrument_){
                auto bounds=regionBounds(region);
                g.setColour(&region==owner.selected?juce::Colour(0xffbdbdbd):juce::Colour(0xffe5e5e5));g.fillRect(bounds);
                g.setColour(juce::Colours::black);g.drawRect(bounds);
                g.setFont(juce::FontOptions(8));
                g.drawText(juce::String(owner.owner.view_.waves[region.wave].name).toUpperCase(),
                    bounds.reduced(2,0),juce::Justification::centredLeft,true);
            }
            for(int note=0;note<128;++note)if(!black(note)){
                const int x=keyX(note),right=whiteX(whiteIndex(note)+1);
                g.setColour(juce::Colour(0xff666666));g.drawVerticalLine(x,42,float(keys.getBottom()));
                if(note%12==0){
                    g.setColour(juce::Colour(0xff202383));g.setFont(juce::FontOptions(9));
                    g.drawText(juce::String(note/12),x+1,keys.getBottom()-12,std::max(13,right-x-1),
                        11,juce::Justification::centredLeft,false);
                }
            }
            g.setColour(juce::Colours::black);
            for(int note=0;note<128;++note)if(black(note))
                g.fillRect(keyX(note),42,blackWidth(),21);
            g.drawRect(keys);
        }
        void mouseDown(const juce::MouseEvent& e) override{
            if(e.x<31)return;
            if(e.mods.isPopupMenu()){
                if(const auto region=regionAt(e.getPosition()))showRegionMenu(*region,e.getScreenPosition());
                return;
            }
            if(!e.mods.isLeftButtonDown())return;
            if(e.y>=42){
                if(e.y<63)for(int note=0;note<128;++note)
                    if(black(note)&&e.x>=keyX(note)&&e.x<keyX(note)+blackWidth()){
                        owner.owner.play(note);return;
                    }
                for(int note=0;note<128;++note)if(!black(note)&&e.x<whiteX(whiteIndex(note)+1)){
                    owner.owner.play(note);return;
                }
            }else if(const auto region=regionAt(e.getPosition()))owner.owner.selectRegion(*region);
        }
    private:
        std::optional<std::size_t> regionAt(juce::Point<int> position) const{
            const auto& editor=owner.owner;
            const auto& regions=editor.view_.regions;
            const auto match=std::find_if(regions.rbegin(),regions.rend(),[&](const auto& region){
                return region.instrument==editor.instrument_&&regionBounds(region).contains(position);
            });
            if(match==regions.rend())return {};
            return match->index;
        }
        void showRegionMenu(std::size_t region,juce::Point<int> position){
            auto& editor=owner.owner;
            const auto instrument=editor.instrument_;
            const auto isInstrumentRegion=[instrument](const auto& item){return item.instrument==instrument;};
            const bool canDelete=std::count_if(editor.view_.regions.begin(),editor.view_.regions.end(),isInstrumentRegion)>1;
            editor.selectRegion(region);

            static ProducerMenuLook look{168,ProducerMenuLook::Scope::popupAndSubmenus};
            juce::PopupMenu menu;
            menu.setLookAndFeel(&look);
            menu.addItem(1,TRANS("Insert Region"));
            menu.addItem(2,TRANS("Insert Layer"),false);
            menu.addSeparator();
            menu.addItem(3,TRANS("Delete Region"),canDelete);
            menu.addItem(4,TRANS("Delete Layer"),false);
            menu.addSeparator();
            menu.addItem(5,TRANS("Properties"),editor.requestRegionProperties!=nullptr);
            const auto options=juce::PopupMenu::Options().withTargetComponent(this)
                .withTargetScreenArea({position.x,position.y,1,1})
                .withParentComponent(getTopLevelComponent()).withMaximumNumColumns(1);
            menu.showMenuAsync(options,[safe=juce::Component::SafePointer<DlsEditor>(&editor),instrument,region](int action){
                if(!safe||!action||!safe->showInstrumentPanel_||safe->instrument_!=instrument)return;
                if(!std::ranges::any_of(safe->view_.regions,[=](const auto& item){
                    return item.instrument==instrument&&item.index==region;
                }))return;
                safe->selectRegion(region);
                if(action==1)safe->addRegion_.onClick();
                else if(action==3)safe->deleteRegion_.onClick();
                else if(action==5&&safe->requestRegionProperties)safe->requestRegionProperties(instrument,region);
            });
        }
        static bool black(int note){
            const auto pc=note%12;
            return pc==1||pc==3||pc==6||pc==8||pc==10;
        }
        static int whiteIndex(int note){
            constexpr int positions[]{0,1,1,2,2,3,4,4,5,5,6,6};
            return (note/12)*7+positions[note%12];
        }
        int whiteX(int white) const{return 31+juce::roundToInt((getWidth()-31)*white/75.0);}
        int blackWidth() const{return std::max(2,(getWidth()-31)/122);}
        int keyX(int note) const{return whiteX(whiteIndex(note))-(black(note)?blackWidth()/2:0);}
        juce::Rectangle<int> regionBounds(const dm::Region& region) const{
            const auto left=keyX(region.keyLow);
            const auto right=region.keyHigh==127?getWidth():keyX(region.keyHigh+1);
            return {left,32,std::max(1,right-left),10};
        }
        InstrumentPanel& owner;
    };
    class Graph final : public juce::Component{
    public:
        explicit Graph(InstrumentPanel& panel):owner(panel){
            setTitle("Volume envelope");
            setWantsKeyboardFocus(true);
        }
        void paint(juce::Graphics& output) override{
#if PRODUCER_DESKTOP_RESKIA
            desktop::paintWithOptionalReskia(output, getLocalBounds(), "PRODUCER_RESKIA_EDITORS", "DLS volume envelope",
                [this](juce::Graphics& g){paintEnvelope(g);});
#else
            paintEnvelope(output);
#endif
        }
    private:
        void paintEnvelope(juce::Graphics& g) const {
            constexpr float top=4;
            g.setColour(juce::Colours::white);
            g.fillRect(getLocalBounds().withTrimmedTop(static_cast<int>(top)));
            const auto& env=owner.envelope;
            const float start=4,end=static_cast<float>(getWidth()-1),bottom=static_cast<float>(getHeight()-1);
            // Keep room for the sustain preview and match the observed 1.2 s
            // release at about one sixth of the default graph width.
            const auto total=std::max(7.2,1.25*(env.attack+env.decay+env.release));
            const auto width=end-start;
            const auto peak=start+static_cast<float>(env.attack/total)*width;
            const auto decayEnd=peak+static_cast<float>(env.decay/total)*width;
            const auto tail=end-std::max(2.0f,static_cast<float>(env.release/total)*width);
            const auto sustainY=bottom-static_cast<float>(env.sustain)*(bottom-top);
            g.setColour(juce::Colours::red);g.drawLine(start,bottom,peak,top,1);g.fillRect(peak-4,top-4,8.f,8.f);
            g.setColour(juce::Colour(0xff338455));g.drawLine(peak,top,decayEnd,sustainY,1);
            g.setColour(juce::Colours::black);g.drawLine(decayEnd,sustainY,tail,sustainY,1);
            g.setColour(juce::Colours::blue);g.drawLine(tail,sustainY,end,bottom,1);g.fillRect(tail-4,sustainY-4,8.f,8.f);
        }
        InstrumentPanel& owner;
    };
    void editBank(){
        owner.change("DLS Instrument",[this](auto& document){
            const auto bank=static_cast<std::uint32_t>((number(msb.value,0,127)<<8)|number(lsb.value,0,127))
                |(drums.getToggleState()?0x80000000u:0);
            dm::changeDlsInstrument(document,owner.instrument_,bank,static_cast<std::uint32_t>(number(patch.value,0,127)),
                owner.view_.instruments[owner.instrument_].name);
        });
    }
    void editRegion(const std::function<void(dm::Region&)>& edit){
        if(!selected)return;
        owner.change("DLS Region",[this,&edit](auto& document){
            auto region=*selected;edit(region);
            dm::changeDlsRegion(document,owner.instrument_,region.index,region);
        });
    }
    void bindRegion(Field& field,const std::function<void(dm::Region&,const juce::TextEditor&)>& edit){
        field.value.onReturnKey=[this,&field,edit]{editRegion([&](auto& r){edit(r,field.value);});};
    }
    void bindEnvelope(Field& field,double producer::music::Envelope::*member,int limit){
        field.value.onReturnKey=[this,&field,member,limit]{
            const auto isPercent=limit==100;
            const auto displayed=juce::String((envelope.*member)*(isPercent?100:1),isPercent?1:3);
            if(field.value.getText().trim()==displayed){field.show(displayed);return;}
            owner.change("DLS Volume Articulation",[this,&field,member,limit](auto& document){
                auto edited=envelope;
                const auto value=decimal(field.value,0,limit);
                edited.*member=limit==100?value/100:value;
                dm::setDlsEnvelope(document,owner.instrument_,std::nullopt,edited);
            });
        };
    }
    DlsEditor& owner;
    const dm::Region* selected=nullptr;
    producer::music::Envelope envelope;
    ProducerGroupFrame instrumentFrame{TRANS("Instrument")},regionFrame{TRANS("Region")},
        articulationFrame{TRANS("Instrument Articulation")};
    Keyboard keyboard;
    Graph graph;
    ProducerClassicComboBox wave;
    juce::Label condition,volume{{},TRANS("Volume")};
    ProducerCheckBox drums{TRANS("Drums")},overlap{TRANS("Note Overlap Allowed")},
        useInstrument{TRANS("Use Instrument Articulation")},dls1{TRANS("DLS1 Articulation")};
    ProducerDialogButton details{TRANS("Details...")},waveEdit{TRANS("Edit")},stop{TRANS("Stop")};
    std::array<ProducerDialogButton,4> articulationTabs{ProducerDialogButton{"Pitch"},ProducerDialogButton{"Mod LFO"},
        ProducerDialogButton{"Vib LFO"},ProducerDialogButton{"Filter"}};
    Field msb{"MSB"},lsb{"LSB"},patch{TRANS("Patch")},root{TRANS("Root")},lowKey{TRANS("Note Range")},highKey{TRANS("to")},
        lowVelocity{TRANS("Velocity Range")},highVelocity{TRANS("to")},group{TRANS("Key Group")},
        attack{TRANS("Attack")},decay{TRANS("Decay")},sustain{TRANS("Sustain (%)")},release{TRANS("Release")};
};
DlsEditor::DlsEditor(std::shared_ptr<producer::project::Document> source):DocumentEditor(std::move(source)),
    canvas_(std::make_unique<Canvas>(*this)),instrumentPanel_(std::make_unique<InstrumentPanel>(*this)){
    for(auto* c:std::initializer_list<juce::Component*>{&instruments_,&regions_,&waves_,&page_,&tone_,&import_,&add_,&preview_,&stop_,&inherit_,&addProjectWave_,&extractWave_,&addRegion_,&duplicateRegion_,&deleteRegion_,&trim_,&scale_,&notice_,canvas_.get()})addAndMakeVisible(c);
    for(auto& button:pcmButtons_)addChildComponent(button);
    addChildComponent(waveScroll_);
    addChildComponent(waveZoomIn_);
    addChildComponent(waveZoomOut_);
    waveScroll_.setTitle("Wave horizontal scroll");
    waveScroll_.setAutoHide(false);
    waveScroll_.addListener(this);
    waveZoomIn_.setTitle("Zoom waveform in");
    waveZoomOut_.setTitle("Zoom waveform out");
    waveZoomIn_.onClick=[this]{zoomWave(true);};
    waveZoomOut_.onClick=[this]{zoomWave(false);};
    addChildComponent(instrumentViewport_);
    instrumentViewport_.setViewedComponent(instrumentPanel_.get(),false);
    instrumentViewport_.setTitle("Instrument Editor scroll area");
    instruments_.setTitle("DLS Instrument");regions_.setTitle("DLS Region");waves_.setTitle("DLS Wave");page_.setTitle("DLS property page");page_.addItemList({"Instrument","Region","Sample / Loop","Envelope","PCM Edit"},1);page_.setSelectedId(1,juce::dontSendNotification);
    instruments_.onChange=[this]{if(updating_)return;instrument_=static_cast<std::size_t>(std::max(0,instruments_.getSelectedId()-1));region_.reset();refreshDocument();};
    regions_.onChange=[this]{
        if(updating_)return;
        const int index=regions_.getSelectedId()-2;
        selectRegion(index>=0?std::optional<std::size_t>(static_cast<std::size_t>(index)):std::nullopt);
    };
    waves_.onChange=[this]{if(!updating_&&waves_.getSelectedId()>0)selectWave(static_cast<std::size_t>(waves_.getSelectedId()-1));};page_.onChange=[this]{if(!updating_)configure();};
    for(std::size_t i=0;i<fields_.size();++i){addAndMakeVisible(labels_[i]);addAndMakeVisible(fields_[i]);labels_[i].setFont(juce::FontOptions(12));fields_[i].setFont(juce::FontOptions(12));fields_[i].setColour(juce::TextEditor::textColourId,juce::Colours::black);fields_[i].setSelectAllWhenFocused(true);fields_[i].onReturnKey=[this,i]{if(page_.getSelectedId()==5){if(i==2)scalePcm();else fields_[i].giveAwayKeyboardFocus();}else commit();};fields_[i].onEscapeKey=[this]{configure();};fields_[i].onTextChange=[this]{if(page_.getSelectedId()==5)canvas_->repaint();};}
    tone_.onClick=[this]{
        std::size_t added=0;
        if(change("Add DLS Tone",[&](auto& root){std::vector<float> pcm(4800);for(std::size_t i=0;i<pcm.size();++i)pcm[i]=static_cast<float>(std::sin(i*440*2*std::numbers::pi/48000)*.5);added=dm::appendDlsWave(root,dm::newPcmWave("Tone",48000,pcm));dm::Region p;p.unityNote=69;p.loopLength=4800;dm::setDlsWaveSample(root,added,p);}))selectWave(added);
    };
    import_.onClick=[this]{if(chooseWaveFile)chooseWaveFile();};
    addProjectWave_.onClick=[this]{if(chooseProjectWave)chooseProjectWave();};
    extractWave_.onClick=[this]{
        try{if(createWaveDocument)createWaveDocument(dm::extractDlsWave(document->root(),wave_));}
        catch(const std::exception& e){if(failure)failure(e.what());}
    };
    add_.onClick=[this]{change("Add DLS Instrument",[&](auto& root){instrument_=dm::appendDefaultDlsInstrument(root,wave_);region_=0;});};
    addRegion_.onClick=[this]{change("Add DLS Region",[&](auto& root){region_=dm::appendDlsRegion(root,instrument_,wave_);});};
    duplicateRegion_.onClick=[this]{if(region_)change("Duplicate DLS Region",[&](auto& root){region_=dm::duplicateDlsRegion(root,instrument_,*region_);});};
    deleteRegion_.onClick=[this]{if(region_)change("Delete DLS Region",[&](auto& root){const auto previous=*region_;dm::removeDlsRegion(root,instrument_,previous);region_=previous?previous-1:0;});};
    trim_.onClick=[this]{trimPcm();};scale_.onClick=[this]{scalePcm();};
    trim_.setTooltip("Keep the selected sample frames. Referencing loops are clipped and shifted. Undo restores PCM and loops together.");scale_.setTooltip("Scale all channels of this Wave, with integer clipping. Region attenuation stays unchanged.");
    preview_.onClick=[this]{const auto r=sampleValue();play(std::clamp<int>(r.unityNote,r.keyLow,r.keyHigh));};stop_.onClick=[this]{if(stopAudition)stopAudition();};inherit_.onClick=[this]{if(region_)change("Inherit DLS Wave sample",[&](auto& root){dm::inheritDlsRegionSample(root,instrument_,*region_);});};setSize(760,520);refreshDocument();
}
DlsEditor::~DlsEditor(){waveScroll_.removeListener(this);instrumentViewport_.setViewedComponent(nullptr,false);}
std::string DlsEditor::title() const{
    if(openedPoolWave())return (TRANS("Wave")+": "+view_.waves[wave_].name).toStdString();
    if(!showInstrumentPanel_||instrument_>=view_.instruments.size())return DocumentEditor::title();
    const auto& i=view_.instruments[instrument_];
    const auto prefix=TRANS("Instrument").toStdString()+": "+(i.name.empty()?std::string{}:i.name+": ");
    return prefix+std::to_string((i.bank>>8)&127u)+", "+
        std::to_string(i.bank&127u)+", "+std::to_string(i.program);
}
void DlsEditor::selectRegion(std::optional<std::size_t> index){
    region_=index;
    for(const auto& r:view_.regions)
        if(r.instrument==instrument_&&index&&r.index==*index)wave_=r.wave;
    regions_.setSelectedId(index?static_cast<int>(*index)+2:1,juce::dontSendNotification);
    waves_.setSelectedId(static_cast<int>(wave_)+1,juce::dontSendNotification);
    configure();
}
void DlsEditor::selectWave(std::size_t index){
    if(index>=view_.waves.size())return;
    wave_=index;
    region_.reset();
    waves_.setSelectedId(static_cast<int>(index)+1,juce::dontSendNotification);
    regions_.setSelectedId(1,juce::dontSendNotification);
    configure();
}
void DlsEditor::addWave(const producer::formats::Chunk& source,const std::string& fallbackName){
    std::size_t added=0;
    if(change("Add DLS Wave",[&](auto& root){added=dm::appendDlsWave(root,source,fallbackName);}))selectWave(added);
}
void DlsEditor::openPoolWave(std::size_t index){
    if(index>=view_.waves.size())return;
    if(!showPoolWave_||wave_!=index){
        waveFirst_=0;
        // Choose a power-of-two scale using a fixed initial width, so resizing does not change it.
        constexpr std::size_t initialWidth=1024;
        const auto frames=view_.waves[index].mono.size();
        const auto framesPerPoint=(frames+initialWidth-1)/initialWidth;
        waveFramesPerPoint_=static_cast<double>(std::bit_ceil(framesPerPoint));
    }
    showPoolWave_=true;
    showInstrumentPanel_=false;
    page_.setSelectedId(5,juce::dontSendNotification);
    selectWave(index);
    if(poolWaveViewChanged)poolWaveViewChanged(index);
}
std::optional<std::size_t> DlsEditor::openedPoolWave() const noexcept {
    return showPoolWave_&&valid_&&wave_<view_.waves.size()?std::optional(wave_):std::nullopt;
}
juce::String DlsEditor::waveZoomStatus() const {
    return waveFramesPerPoint_>=1.0?"Zoom 1:"+juce::String(static_cast<juce::int64>(waveFramesPerPoint_)):
        "Zoom "+juce::String(static_cast<int>(1.0/waveFramesPerPoint_))+":1";
}
juce::String DlsEditor::waveFormatStatus() const {return waveFormat_;}
bool DlsEditor::canZoomWave(bool in) const noexcept {
    return openedPoolWave()&&!view_.waves[wave_].mono.empty()&&
        (in?waveFramesPerPoint_>0.125:waveFramesPerPoint_<view_.waves[wave_].mono.size());
}
void DlsEditor::zoomWave(bool in){
    if(!canZoomWave(in))return;
    waveFramesPerPoint_*=in?0.5:2.0;
    updateWaveScroll();
}
void DlsEditor::scrollBarMoved(juce::ScrollBar*,double first){
    waveFirst_=static_cast<std::size_t>(std::llround(first));
    canvas_->repaint();
}
void DlsEditor::updateWaveScroll(){
    if(!openedPoolWave())return;
    const auto frames=view_.waves[wave_].mono.size();
    const auto capacity=static_cast<std::size_t>(std::ceil(std::max(1,canvas_->getWidth())*waveFramesPerPoint_));
    constexpr int trailingSpace=100;
    const auto paddedFrames=frames+static_cast<std::size_t>(std::ceil(trailingSpace*waveFramesPerPoint_));
    const auto limit=frames>0&&paddedFrames>capacity?std::min(frames-1,paddedFrames-capacity):0;
    waveFirst_=std::min(waveFirst_,limit);
    waveScroll_.setRangeLimits(0,static_cast<double>(capacity+limit),juce::dontSendNotification);
    waveScroll_.setCurrentRange(static_cast<double>(waveFirst_),static_cast<double>(capacity),juce::dontSendNotification);
    waveScroll_.setSingleStepSize(std::max(1.0,waveFramesPerPoint_));
    waveScroll_.setEnabled(limit!=0);
    waveZoomIn_.setEnabled(canZoomWave(true));waveZoomOut_.setEnabled(canZoomWave(false));
    canvas_->repaint();
    if(waveZoomChanged)waveZoomChanged();
}
void DlsEditor::openCollection(){
    if(!showInstrumentPanel_&&!showPoolWave_)return;
    const bool leavingWave=showPoolWave_;
    if(leavingWave)page_.setSelectedId(1,juce::dontSendNotification);
    showPoolWave_=false;
    showInstrumentPanel_=false;
    configure();
    if(leavingWave&&poolWaveViewChanged)poolWaveViewChanged(std::nullopt);
}
void DlsEditor::openInstrument(std::size_t index,std::size_t region){
    if(index>=view_.instruments.size())return;
    if(showInstrumentPanel_&&instrument_==index&&region_==region)return;
    const bool leavingWave=showPoolWave_;
    showPoolWave_=false;
    showInstrumentPanel_=true;
    page_.setSelectedId(1,juce::dontSendNotification);
    instrument_=index;
    region_=region;
    refreshDocument();
    if(leavingWave&&poolWaveViewChanged)poolWaveViewChanged(std::nullopt);
}
dm::Region DlsEditor::sampleValue() const{if(page_.getSelectedId()!=5)for(const auto& r:view_.regions)if(r.instrument==instrument_&&region_&&r.index==*region_)return r;if(wave_<view_.waves.size()){auto r=dm::waveParameters(dm::dlsWaveAt(document->root(),wave_));r.wave=wave_;return r;}return {};}
void DlsEditor::refreshDocument(){updating_=true;try{view_=dm::inspectDls(document->root());valid_=true;instrument_=view_.instruments.empty()?0:std::min(instrument_,view_.instruments.size()-1);wave_=view_.waves.empty()?0:std::min(wave_,view_.waves.size()-1);instruments_.clear(juce::dontSendNotification);for(const auto& i:view_.instruments)instruments_.addItem(juce::String(i.name.empty()?"Instrument "+std::to_string(i.program+1):i.name),static_cast<int>(i.index)+1);instruments_.setSelectedId(static_cast<int>(instrument_)+1,juce::dontSendNotification);regions_.clear(juce::dontSendNotification);regions_.addItem(TRANS("Instrument / Wave defaults"),1);bool found=false;for(const auto& r:view_.regions)if(r.instrument==instrument_){regions_.addItem("Region "+juce::String(static_cast<int>(r.index)+1)+"  Keys "+juce::String(r.keyLow)+"-"+juce::String(r.keyHigh),static_cast<int>(r.index)+2);if(region_&&*region_==r.index){found=true;wave_=r.wave;}}if(!found)region_.reset();regions_.setSelectedId(region_?static_cast<int>(*region_)+2:1,juce::dontSendNotification);waves_.clear(juce::dontSendNotification);for(std::size_t i=0;i<view_.waves.size();++i)waves_.addItem("Wave "+juce::String(static_cast<int>(i)+1)+" "+juce::String(view_.waves[i].name),static_cast<int>(i)+1);waves_.setSelectedId(static_cast<int>(wave_)+1,juce::dontSendNotification);}catch(const std::exception& e){valid_=false;view_={};notice_.setText(e.what(),juce::dontSendNotification);}updating_=false;setName(title());configure();}
void DlsEditor::configure(){fieldsUsed_=0;const auto add=[&](const char* label,const juce::String& value){auto n=static_cast<std::size_t>(fieldsUsed_++);labels_[n].setText(label,juce::dontSendNotification);fields_[n].setTitle(label);fields_[n].setText(value,juce::dontSendNotification);};const int page=page_.getSelectedId();const auto sample=sampleValue();
    waveformLoop_.reset();
    if(page==5&&sample.loopLength)waveformLoop_=std::pair{static_cast<std::size_t>(sample.loopStart),static_cast<std::size_t>(sample.loopStart)+sample.loopLength};
    if(valid_){if(page==1&&instrument_<view_.instruments.size()){const auto& i=view_.instruments[instrument_];add("Name",i.name);add("Program (1-128)",juce::String(i.program+1));add("Bank MSB",juce::String((i.bank>>8)&127));add("Bank LSB",juce::String(i.bank&127));add("Percussion (0/1)",i.bank&0x80000000u?"1":"0");}
        if(page==2&&region_){add("Key low",juce::String(sample.keyLow));add("Key high",juce::String(sample.keyHigh));add("Velocity low",juce::String(sample.velocityLow));add("Velocity high",juce::String(sample.velocityHigh));add("Wave (1-based)",juce::String(static_cast<int>(sample.wave)+1));add("Key group",juce::String(sample.keyGroup));}
        if(page==3&&!view_.waves.empty()){add("Root key",juce::String(sample.unityNote));add("Fine tune (cents)",juce::String(sample.fineTune));add("Attenuation (dB)",juce::String(sample.attenuation/(65536.0*10),4));add("Loop start (frames)",juce::String(sample.loopStart));add("Loop length (frames)",juce::String(sample.loopLength));add("Loop type (0/1)",juce::String(sample.loopType));}
        if(page==4&&instrument_<view_.instruments.size()){unsigned ignored=0;const auto e=dm::dlsEnvelope(dm::dlsInstrumentAt(document->root(),instrument_),region_?&dm::dlsRegionAt(document->root(),instrument_,*region_):nullptr,ignored);add("Attack (seconds)",juce::String(e.attack,6));add("Decay (seconds)",juce::String(e.decay,6));add("Sustain (%)",juce::String(e.sustain*100,4));add("Release (seconds)",juce::String(e.release,6));}
        if(page==5&&!view_.waves.empty()){add("Selection start (frame)","0");add("Selection end (exclusive)",juce::String(static_cast<juce::int64>(view_.waves[wave_].mono.size())));add("PCM volume (%)","100");add("Insert at (frame)","0");}
    }
    for(std::size_t i=0;i<fields_.size();++i){fields_[i].setVisible(i<static_cast<std::size_t>(fieldsUsed_));labels_[i].setVisible(i<static_cast<std::size_t>(fieldsUsed_));}add_.setEnabled(valid_&&!view_.waves.empty());preview_.setEnabled(valid_&&!view_.waves.empty()&&(page==3||page==5||!view_.instruments.empty()));inherit_.setEnabled(valid_&&region_.has_value());
    for(auto* button:{&addRegion_,&duplicateRegion_,&deleteRegion_})button->setVisible(page==2);
    addRegion_.setEnabled(valid_&&!view_.instruments.empty()&&!view_.waves.empty());duplicateRegion_.setEnabled(valid_&&region_.has_value());deleteRegion_.setEnabled(valid_&&region_.has_value());
    trim_.setVisible(page==5);scale_.setVisible(page==5);
    for(auto& button:pcmButtons_)button.setVisible(page==5);
    const bool hasPcm=valid_&&!view_.waves.empty()&&!view_.waves[wave_].mono.empty();
    trim_.setEnabled(hasPcm);scale_.setEnabled(hasPcm);
    addProjectWave_.setEnabled(valid_);
    extractWave_.setEnabled(valid_&&!view_.waves.empty());
    if(page==5)preview_.setEnabled(hasPcm);
    const bool showPanel=showInstrumentPanel_&&valid_&&instrument_<view_.instruments.size();
    for(auto* component:std::initializer_list<juce::Component*>{&instruments_,&regions_,&waves_,&page_,
        &tone_,&import_,&add_,&preview_,&stop_,&inherit_,&addProjectWave_,&extractWave_,canvas_.get()})
        component->setVisible(!showPanel&&!showPoolWave_);
    canvas_->setVisible(!showPanel);
    for(auto* component:std::initializer_list<juce::Component*>{&waveScroll_,&waveZoomIn_,&waveZoomOut_})
        component->setVisible(showPoolWave_);
    notice_.setVisible(!showPoolWave_);
    if(showPoolWave_){
        for(auto& field:fields_)field.setVisible(false);
        for(auto& label:labels_)label.setVisible(false);
        for(auto& button:pcmButtons_)button.setVisible(false);
        trim_.setVisible(false);scale_.setVisible(false);
    }
    if(showPanel){
        for(auto& field:fields_)field.setVisible(false);
        for(auto& label:labels_)label.setVisible(false);
        instrumentPanel_->refresh();
    }
    instrumentViewport_.setVisible(showPanel);
    setName(title());
    refreshAuditionNotice();canvas_->repaint();resized();}

bool DlsEditor::auditionUsesWave() const {
    const auto page=page_.getSelectedId();
    return (page==3&&!region_)||page==5;
}

void DlsEditor::refreshAuditionNotice() {
    if(!valid_)return;
    juce::String text;
    if(!showInstrumentPanel_)text=region_?"Region selected. Enter commits; Inherit Wave removes its sample override.":
        "Instrument / Wave defaults. Select a Region to edit its range or override.";
    if(page_.getSelectedId()==5&&!view_.waves.empty()){
        const auto info=dm::inspectPcm(dm::dlsWaveAt(document->root(),wave_));
        waveFormat_=juce::String(info.sampleRate)+" Hz "+juce::String(info.bits)+" bit "+
            (info.channels==1?"Mono":info.channels==2?"Stereo":juce::String(info.channels)+" channels")+
            ", "+juce::String(static_cast<juce::int64>(info.frames))+" samples";
        text=waveFormat_;
    }
    if(auditionQueries&&!auditionUsesWave()&&instrument_<view_.instruments.size()){
        const auto queries=auditionQueries();
        const auto& root=document->root();
        const auto& instrument=dm::dlsInstrumentAt(root,instrument_);
        const auto collection=dm::dlsCondition(root,queries);
        unsigned playable=0,matched=0,excluded=0,unresolved=0;
        bool unresolvedArticulation=false;
        const auto checkArticulations=[&](const auto& owner){
            for(const auto& list:owner.children)if(list.id=="LIST"&&(list.type=="lart"||list.type=="lar2"))
                if(dm::dlsConditionUnresolved(dm::dlsCondition(list,queries)))unresolvedArticulation=true;
        };
        std::size_t index=0;
        for(const auto& regionChunk:instrument.find("LIST","lrgn")->children){
            if(regionChunk.id!="LIST"||(regionChunk.type!="rgn "&&regionChunk.type!="rgn2"))continue;
            const auto current=index++;
            if(region_&&*region_!=current)continue;
            const auto result=dm::dlsConditionAllows(collection)?dm::dlsCondition(regionChunk,queries):collection;
            if(dm::dlsConditionAllows(result)){
                ++playable;
                if(result==dm::DlsCondition::match||collection==dm::DlsCondition::match)++matched;
                checkArticulations(regionChunk);
            }else if(dm::dlsConditionUnresolved(result))++unresolved;
            else ++excluded;
        }
        if(playable)checkArticulations(instrument);
        if(matched||excluded||unresolved||unresolvedArticulation){
            text="DLS audition: "+juce::String(playable)+" eligible, "+juce::String(excluded)+" condition false, "+
                juce::String(unresolved)+" unresolved";
            if(unresolvedArticulation)text+=". Unresolved articulation omitted";
        }
    }
    notice_.setText(text,juce::dontSendNotification);
    notice_.setTooltip(text);
}
void DlsEditor::trimPcm(){if(valid_&&!view_.waves.empty())change("Trim DLS PCM",[&](auto& root){const auto [begin,end]=pcmSelection();dm::trimDlsWave(root,wave_,begin,end);});}
void DlsEditor::scalePcm(){if(valid_&&!view_.waves.empty())change("Scale DLS PCM",[&](auto& root){dm::scaleDlsWave(root,wave_,static_cast<unsigned>(number(fields_[2],0,400)));});}
std::pair<std::size_t,std::size_t> DlsEditor::pcmSelection() const {
    const auto frames=static_cast<long long>(view_.waves.at(wave_).mono.size());
    return {static_cast<std::size_t>(number(fields_[0],0,frames)),static_cast<std::size_t>(number(fields_[1],0,frames))};
}
std::size_t DlsEditor::pcmInsertion() const{
    return static_cast<std::size_t>(number(fields_[3],0,static_cast<long long>(view_.waves.at(wave_).mono.size())));
}
void DlsEditor::setPcmSelection(std::size_t begin,std::size_t end,std::size_t insertion){
    fields_[0].setText(juce::String(static_cast<juce::int64>(begin)),juce::dontSendNotification);
    fields_[1].setText(juce::String(static_cast<juce::int64>(end)),juce::dontSendNotification);
    fields_[3].setText(juce::String(static_cast<juce::int64>(insertion)),juce::dontSendNotification);
    canvas_->repaint();
}
bool DlsEditor::change(const std::string& label,const std::function<void(producer::formats::Chunk&)>& edit){
    try{
        if(!document->apply(label,edit)){
            if(showInstrumentPanel_)instrumentPanel_->refresh();
            return false;
        }
        refreshDocument();if(changed)changed();return true;
    }catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());return false;}
}
void DlsEditor::bindPcmCommands(juce::ApplicationCommandManager& manager){
    const int commands[]{editCut,editCopy,editPaste,editDelete};
    for(std::size_t i=0;i<pcmButtons_.size();++i)pcmButtons_[i].setCommandToTrigger(&manager,commands[i],true);
}
bool DlsEditor::canPcmCommand(int id,const EditorClipboard& clipboard) const {
    if(!valid_||page_.getSelectedId()!=5||view_.waves.empty())return false;
    if(id==editSelectAll)return !view_.waves[wave_].mono.empty();
    try{
        if(id==editPaste){
            const auto* clip=std::get_if<CopiedPcm>(&clipboard);
            (void)pcmInsertion();
            return clip&&dm::matchingPcmFormats(dm::inspectPcm(dm::dlsWaveAt(document->root(),wave_)),dm::inspectPcm(clip->wave));
        }
        if(id==editCut||id==editCopy||id==editDelete){const auto [begin,end]=pcmSelection();return begin<end;}
    }catch(const std::exception&){}
    return false;
}
void DlsEditor::performPcmCommand(int id,EditorClipboard& clipboard){
    if(!canPcmCommand(id,clipboard))return;
    if(id==editSelectAll){setPcmSelection(0,view_.waves[wave_].mono.size(),0);return;}
    if(id==editPaste){
        const auto& clip=std::get<CopiedPcm>(clipboard).wave;
        const auto at=pcmInsertion(),frames=dm::inspectPcm(clip).frames;
        if(change("Paste DLS PCM",[&](auto& root){dm::insertDlsWaveFrames(root,wave_,at,clip);}))
            setPcmSelection(at,at+frames,at);
        return;
    }
    const auto [begin,end]=pcmSelection();
    const auto& source=dm::dlsWaveAt(document->root(),wave_);
    if(id==editCopy){clipboard=CopiedPcm{dm::copyPcmFrames(source,begin,end)};return;}
    std::optional<CopiedPcm> cut;
    if(id==editCut)cut=CopiedPcm{dm::copyPcmFrames(source,begin,end)};
    if(change(id==editCut?"Cut DLS PCM":"Delete DLS PCM",[&](auto& root){dm::eraseDlsWaveFrames(root,wave_,begin,end);})){
        if(cut)clipboard=std::move(*cut);
        setPcmSelection(begin,begin,begin);
    }
}
void DlsEditor::commit(){if(!valid_||!fieldsUsed_)return;change("DLS Properties",[&](auto& root){const auto page=page_.getSelectedId();if(page==1){const auto bank=static_cast<std::uint32_t>((number(fields_[2],0,127)<<8)|number(fields_[3],0,127))|(number(fields_[4],0,1)?0x80000000u:0);dm::changeDlsInstrument(root,instrument_,bank,static_cast<std::uint32_t>(number(fields_[1],1,128)-1),fields_[0].getText().toStdString());}
    else if(page==2&&region_){auto r=sampleValue();r.keyLow=static_cast<std::uint16_t>(number(fields_[0],0,127));r.keyHigh=static_cast<std::uint16_t>(number(fields_[1],0,127));r.velocityLow=static_cast<std::uint16_t>(number(fields_[2],0,127));r.velocityHigh=static_cast<std::uint16_t>(number(fields_[3],0,127));r.wave=static_cast<std::size_t>(number(fields_[4],1,static_cast<long long>(view_.waves.size()))-1);r.keyGroup=static_cast<std::uint16_t>(number(fields_[5],0,15));dm::changeDlsRegion(root,instrument_,*region_,r);wave_=r.wave;}
    else if(page==3){auto r=sampleValue();r.unityNote=static_cast<std::uint16_t>(number(fields_[0],0,127));r.fineTune=static_cast<std::int16_t>(number(fields_[1],-12000,12000));r.attenuation=static_cast<std::int32_t>(std::lround(decimal(fields_[2],-24,96)*10*65536));r.loopStart=static_cast<std::uint32_t>(number(fields_[3],0,UINT32_MAX));r.loopLength=static_cast<std::uint32_t>(number(fields_[4],0,UINT32_MAX));r.loopType=static_cast<std::uint32_t>(number(fields_[5],0,1));if(region_)dm::changeDlsRegion(root,instrument_,*region_,r);else dm::setDlsWaveSample(root,wave_,r);}
    else if(page==4)dm::setDlsEnvelope(root,instrument_,region_,{decimal(fields_[0],0,60),decimal(fields_[1],0,60),decimal(fields_[2],0,100)/100,decimal(fields_[3],0,60)});
});}
void DlsEditor::play(int key){
    if(!valid_||!audition)return;
    try{
        const auto queries=auditionQueries?auditionQueries():dm::DlsQueries{};
        auto samples=auditionUsesWave()?desktop::auditionDlsWave(document->root(),wave_):
            desktop::auditionDls(document->root(),instrument_,region_,&queries);
        const auto note=static_cast<unsigned>(key);
        if(!std::any_of(samples.begin(),samples.end(),[note](const auto& sample){
            return note>=sample.keyLow&&note<=sample.keyHigh&&96u>=sample.velocityLow&&96u<=sample.velocityHigh;
        })){
            if(stopAudition)stopAudition();
            return;
        }
        audition(std::move(samples),key);
    }catch(const std::exception& e){if(failure)failure(e.what());}
}
void DlsEditor::paint(juce::Graphics& output){
    desktop::paintEditorRegion(output,getLocalBounds(),"DLS editor background",[](juce::Graphics& g){
        g.fillAll(juce::Colour(0xffc0c0c0));
    });
}
void DlsEditor::resized(){
    if(showPoolWave_){
        auto area=getLocalBounds();
        auto controls=area.removeFromBottom(15);
        waveZoomOut_.setBounds(controls.removeFromRight(17));
        waveZoomIn_.setBounds(controls.removeFromRight(17));
        waveScroll_.setBounds(controls);
        canvas_->setBounds(area);
        updateWaveScroll();
        return;
    }
    if(instrumentViewport_.isVisible()){
        auto area=getLocalBounds();
        notice_.setBounds(area.removeFromBottom(28).reduced(6,0));
        instrumentViewport_.setBounds(area);
        const auto scrollbar=instrumentViewport_.getScrollBarThickness();
        const bool needsVertical=area.getHeight()<519||(area.getWidth()<652&&area.getHeight()<519+scrollbar);
        instrumentPanel_->setSize(std::max(652,area.getWidth()-(needsVertical?scrollbar:0)),519);
        return;
    }
    instruments_.setBounds(4,4,230,24);regions_.setBounds(240,4,std::max(100,getWidth()-244),24);waves_.setBounds(4,34,230,24);page_.setBounds(240,34,190,24);int x=4;for(auto* button:{&tone_,&import_,&add_,&preview_,&stop_,&inherit_}){const int w=button==&add_?112:button==&import_?110:button==&inherit_?105:76;button->setBounds(x,66,w,24);x+=w+4;}
    addProjectWave_.setBounds(4,98,155,24);extractWave_.setBounds(165,98,168,24);
    addRegion_.setBounds(4,130,112,24);duplicateRegion_.setBounds(122,130,132,24);deleteRegion_.setBounds(260,130,112,24);trim_.setBounds(4,130,140,24);scale_.setBounds(150,130,110,24);
    const bool wrap=page_.getSelectedId()==5&&getWidth()<540;
    x=wrap?4:266;
    for(auto& button:pcmButtons_){button.setBounds(x,wrap?162:130,64,24);x+=68;}
    const int top=wrap?198:page_.getSelectedId()==2||page_.getSelectedId()==5?166:132;
    for(int i=0;i<fieldsUsed_;++i){labels_[static_cast<std::size_t>(i)].setBounds(6,top+4+i*48,230,18);fields_[static_cast<std::size_t>(i)].setBounds(6,top+22+i*48,230,24);}canvas_->setBounds(245,top,std::max(1,getWidth()-249),std::max(1,getHeight()-top-36));notice_.setBounds(6,getHeight()-30,getWidth()-12,26);}
