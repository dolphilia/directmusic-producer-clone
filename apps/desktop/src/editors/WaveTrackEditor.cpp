#include "WaveTrackEditor.h"
#include "../playback/WavePlayback.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <numeric>
#include <set>

namespace dm=producer::formats::directmusic;
namespace {
long long whole(const juce::String& text,long long low,long long high){const auto s=text.trim().toStdString();std::size_t n=0;long long v=0;try{v=std::stoll(s,&n);}catch(...){throw std::runtime_error("Enter a whole number");}if(n!=s.size()||v<low||v>high)throw std::runtime_error("Value outside allowed range");return v;}
using PlacementInput = desktop::wave_placement::Input;
using PlacementLabel = desktop::wave_placement::Label;

long long whole(const PlacementInput& field,long long low,long long high){return whole(field.getText(),low,high);}

template<class Page, class Control>
void addControl(Page& page, Control& control, bool visible = true) {
    page.add(control, visible);
}

void setCaptionHeight(PlacementLabel& label, float height) {
    label.setTextHeight(height);
}

void setCaptionBackground(PlacementLabel& label, std::uint32_t colour) {
    label.setBackground(colour);
}

void setCaptionInk(PlacementLabel& label, std::uint32_t colour) {
    label.setInk(colour);
}

constexpr std::int64_t referencePerSecond=10000000;
constexpr std::array timeColumns{"Bar","Beat","Grid","Tick"};
constexpr std::array clockColumns{"Min","Sec","Grid","Ms"};

std::int64_t roundedScale(std::int64_t value,std::uint32_t numerator,std::uint32_t denominator) {
    const auto whole=value/denominator;
    const auto fraction=((value%denominator)*numerator+denominator/2)/denominator;
    if(whole>(INT64_MAX-fraction)/numerator)throw std::runtime_error("Time exceeds the supported range");
    return whole*numerator+fraction;
}

juce::String clockText(std::int64_t reference){
    const auto seconds=reference/referencePerSecond;
    return juce::String(seconds/3600)+":"+juce::String(seconds/60%60).paddedLeft('0',2)
        +":"+juce::String(seconds%60).paddedLeft('0',2)+"."
        +juce::String(reference%referencePerSecond).paddedLeft('0',7);
}

std::int64_t parseClock(const juce::String& text){
    if(!text.containsChar(':'))return whole(text,0,INT64_MAX);
    const auto parts=juce::StringArray::fromTokens(text.trim(),":","");
    if(parts.size()!=3)throw std::runtime_error("Use hours:minutes:seconds for Clock Time");
    const auto hours=whole(parts[0],0,INT64_MAX/(3600*referencePerSecond));
    const auto minutes=whole(parts[1],0,59);
    const auto second=parts[2].upToFirstOccurrenceOf(".",false,false);
    const auto seconds=whole(second,0,59);
    const auto fraction=parts[2].fromFirstOccurrenceOf(".",false,false);
    if(parts[2].containsChar('.')&&(fraction.isEmpty()||fraction.length()>7||!fraction.containsOnly("0123456789")))
        throw std::runtime_error("Clock Time accepts up to seven fractional digits");
    const auto remainder=(minutes*60+seconds)*referencePerSecond
        +(fraction.isEmpty()?0:whole(fraction.paddedRight('0',7),0,referencePerSecond-1));
    const auto base=hours*3600*referencePerSecond;
    if(base>INT64_MAX-remainder)throw std::runtime_error("Clock Time exceeds the supported range");
    return base+remainder;
}

using TimeParts=std::array<juce::String,4>;
TimeParts compactClockText(std::int64_t reference){
    const auto ms=reference/10000;
    return {juce::String(ms/60000),juce::String(ms/1000%60),{},juce::String(ms%1000)};
}

std::int64_t parseCompactClock(const TimeParts& parts){
    constexpr auto perMinute=60*referencePerSecond;
    const auto minutes=whole(parts[0],0,INT64_MAX/perMinute);
    const auto seconds=whole(parts[1],0,59);
    const auto millis=whole(parts[3],0,999);
    const auto remainder=seconds*referencePerSecond+millis*10000;
    const auto base=minutes*perMinute;
    if(base>INT64_MAX-remainder)throw std::runtime_error("Clock Time exceeds the supported range");
    return base+remainder;
}


juce::String performanceText(std::int64_t value,int digits){
    return juce::String(static_cast<double>(value)/100.0,digits);
}

std::int64_t readPerformanceText(const juce::String& valueText,std::int64_t min,std::int64_t max){
    const auto text=valueText.trim().toStdString();
    std::size_t used=0;
    double value;
    try{value=std::stod(text,&used);}
    catch(const std::exception&){throw std::runtime_error("Enter a decimal value");}
    if(used!=text.size()||!std::isfinite(value)||value<min/100.0||value>max/100.0)
        throw std::runtime_error("Value outside allowed range");
    return std::llround(value*100.0);
}
std::int64_t readPerformance(const PlacementInput& field,std::int64_t min,std::int64_t max,bool decimal){
    return decimal ? readPerformanceText(field.getText(),min,max) : whole(field,min,max);
}
TimeParts musicalTimeText(const producer::music::MeterMap& meter,std::int64_t tick,bool distance){
    auto position=meter.gridPosition(tick);
    // Producer can express a position as a small signed offset from its grid.
    if(position.tick&&tick<INT64_MAX-3072){
        const auto next=meter.boundaryAtOrAfter(tick,producer::music::Pulse::grid);
        if(next>tick&&next-tick<position.tick){
            position=meter.gridPosition(next);
            position.tick=tick-next;
        }
    }
    const int zero=distance?1:0;
    return {juce::String(position.measure-zero),juce::String(position.beat-zero),
        juce::String(position.grid-zero),juce::String(position.tick)};
}
std::int64_t parseMusicalTime(const producer::music::MeterMap& meter,const TimeParts& parts,bool distance){
    const int zero=distance?1:0;
    const auto bar=whole(parts[0],distance?0:INT64_MIN,INT64_MAX-zero)+zero;
    const auto beat=static_cast<int>(whole(parts[1],1-zero,255-zero))+zero;
    const auto grid=static_cast<int>(whole(parts[2],1-zero,3072-zero))+zero;
    const auto anchor=meter.gridTime({bar,beat,grid,0});
    const auto tick=whole(parts[3],-3071,3071);
    if((tick<0&&anchor<INT64_MIN-tick)||(tick>0&&anchor>INT64_MAX-tick))
        throw std::runtime_error("Music Time exceeds the supported range");
    return anchor+tick;
}
juce::String timeText(const TimeParts& parts){
    return parts[0]+":"+parts[1]+":"+parts[2]+":"+parts[3];
}
std::uint32_t variationBits(const PlacementInput& field) {
    auto text=field.getText().trim().toStdString();
    if(text.starts_with("0x")||text.starts_with("0X"))text.erase(0,2);
    std::uint32_t mask=0;
    const auto result=std::from_chars(text.data(),text.data()+text.size(),mask,16);
    if(result.ec!=std::errc{}||result.ptr!=text.data()+text.size())
        throw std::runtime_error("Enter a hexadecimal variation mask (up to FFFFFFFF)");
    return mask;
}
template <class Page>
void field(Page& owner, PlacementLabel& label, PlacementInput& editor) {
    addControl(owner, label);
    addControl(owner, editor);
    setCaptionHeight(label, 12);
}
}
class WaveTrackEditor::TimeField final : public Page {
public:
    enum class Display { preciseClock,compactClock,music };
    explicit TimeField(juce::String title,bool beatOnly=false):title_(std::move(title)),beatOnly_(beatOnly){
        for(std::size_t i=0;i<edits_.size();++i){
            auto& edit=edits_[i];
            addControl(*this, edit);
            edit.onTab=[this](bool){applyPendingTabEdit();return false;};
            edit.onTextChange=[this]{if(edited)edited();};
            edit.onReturnKey=[this]{if(apply)apply();};
            edit.onEscapeKey=[this]{if(revert)revert();};
            auto& more=more_[i];auto& less=less_[i];
            for(auto* button:{&more,&less}){
                addControl(*this, *button, false);
            }
            more.onClick=[this,i]{step(i,1);};
            less.onClick=[this,i]{step(i,-1);};
        }
    }
    void show(std::int64_t native,TimeParts display,Display mode){
        native_=native;display_=std::move(display);mode_=mode;
        for(std::size_t i=0;i<edits_.size();++i){
            const auto column=mode_==Display::music?timeColumns[i]:clockColumns[i];
            edits_[i].setTitle(title_+(mode_==Display::preciseClock?" (h:mm:ss)":" "+juce::String(column)));
            edits_[i].setText(display_[i],false);
            edits_[i].setDescription(display_[i]);
            const bool visible=beatOnly_?i<2:mode_!=Display::preciseClock||i==0;
            edits_[i].setVisible(visible);
            more_[i].setTitle("Increase "+edits_[i].getTitle());
            less_[i].setTitle("Decrease "+edits_[i].getTitle());
            more_[i].setVisible(visible&&hasSpins());
            less_[i].setVisible(visible&&hasSpins());
        }
        updateEnablement();
        layout();
    }
    TimeParts input() const {
        TimeParts result;
        for(std::size_t i=0;i<edits_.size();++i)result[i]=edits_[i].getText();
        return result;
    }
    std::optional<std::int64_t> untouched(const TimeParts& input) const {
        // Several source frames can share one displayed music tick.
        if(input==display_)return native_;
        return std::nullopt;
    }
    void setBounds(float x, float y, float width, float height) {
        Page::setBounds(x, y, width, height);
        layout();
    }
    void layout() {
        const auto frame = getBounds();
        Geometry area{0, 0, frame.width, frame.height};
        if(mode_==Display::preciseClock){edits_[0].setBounds(area);return;}
        const auto count=beatOnly_?2:edits_.size();
        for(std::size_t i=0;i<count;++i){
            const auto width = static_cast<int>(area.width) / static_cast<int>(count - i);
            auto cell = area.removeFromLeft(width);
            cell.removeFromRight(i + 1 == count ? 0 : 4);
            if(hasSpins()){
                auto spins=cell.removeFromRight(12);
                more_[i].setBounds(spins.removeFromTop(static_cast<int>(spins.height) / 2));
                less_[i].setBounds(spins);
            }
            edits_[i].setBounds(cell);
        }
    }
    void updateEnablement() {
        for(std::size_t i=0;i<edits_.size();++i){
            auto& edit=edits_[i];
            edit.setEnabled(mode_!=Display::compactClock||i!=2);
            more_[i].setEnabled(mode_!=Display::compactClock||i!=2);
            less_[i].setEnabled(mode_!=Display::compactClock||i!=2);
        }
    }
    std::function<void()> edited,apply,revert;
    bool applyOnTab=false;
    std::function<TimeParts(const TimeParts&,std::size_t,int)> stepMusic;
private:
    using Reference = juce::WeakReference<TimeField>;
    JUCE_DECLARE_WEAK_REFERENCEABLE(TimeField)
    void applyPendingTabEdit() {
        if(applyOnTab&&mode_==Display::music&&input()!=display_){
            const Reference field(this);
            juce::MessageManager::callAsync([field]{if(field&&field->apply)field->apply();});
        }
    }
    bool hasSpins() const {
        return mode_==Display::compactClock||(mode_==Display::music&&bool(stepMusic));
    }
    void step(std::size_t i,int direction){
        try{
            TimeParts next;
            if(mode_==Display::music){
                next=stepMusic(input(),i,direction);
            }else{
                constexpr std::array<std::int64_t,4> units{600000000,10000000,0,10000};
                const auto visibleValue=parseCompactClock(input());
                const auto delta=units[i]*direction;
                if(delta>0&&visibleValue>INT64_MAX-delta)return;
                next=compactClockText(std::max<std::int64_t>(0,visibleValue+delta));
            }
            if(next==input())return;
            for(std::size_t j=0;j<edits_.size();++j){
                edits_[j].setText(next[j],false);
                edits_[j].setDescription(next[j]);
            }
            if(edited)edited();
            if(mode_==Display::music&&apply){
                const Reference field(this);
                apply();
                if(field)field->edits_[i].focusInView();
            }
        }catch(const std::exception&){}
    }
    juce::String title_;
    const bool beatOnly_;
    std::array<Input,4> edits_;
    std::array<Spin,4> more_{Spin{true},Spin{true},Spin{true},Spin{true}};
    std::array<Spin,4> less_{Spin{false},Spin{false},Spin{false},Spin{false}};
    TimeParts display_;
    std::int64_t native_=0;
    Display mode_=Display::preciseClock;
};


WaveTrackEditor::Page& WaveTrackEditor::body() {
    return body_;
}

WaveTrackEditor::~WaveTrackEditor(){
    nativePlacement_.reset();
}

WaveTrackEditor::WaveTrackEditor(std::shared_ptr<producer::project::Document> source,std::size_t at,bool propertiesOnly)
    :DocumentEditor(std::move(source)),track(at),propertiesOnly_(propertiesOnly)
{
    for(auto* c:std::initializer_list<Control*>{&parts_,&items_,&sources_,&notice_,&apply_,&revert_,&insert_,&remove_,&source_,&addPart_,&applyPart_,&removePart_})addControl(body(), *c);
    parts_.setTitle("Wave Part");items_.setTitle("Wave event");sources_.setTitle("Project Wave source");
    parts_.onChange=[this]{if(!updating_&&parts_.getSelectedId()>0)choosePart(static_cast<std::size_t>(parts_.getSelectedId()-1));};
    items_.onChange=[this]{if(!updating_){selected_=static_cast<std::size_t>(std::max(0,items_.getSelectedId()-1));configure();}};
    const std::array names{"Start","End","Length","Offset By","Start","End (inclusive)","Length",
        propertiesOnly_?"Attenuation (dB)":"Attenuation (0.01 dB)",
        propertiesOnly_?"Fine Tune (semitones)":"Fine Tune (cents)",
        propertiesOnly_?"Volume Range (dB)":"Volume Range (0.01 dB)",
        propertiesOnly_?"Pitch Range (semitones)":"Pitch Range (cents)","Belongs To"};
    for(std::size_t i=0;i<fields_.size();++i){
        const auto id=static_cast<Field>(i);
        auto& page=i<loopStart?wavePage_:i<attenuation?loopPage_:performancePage_;
        const bool loop=i>=loopStart&&i<=loopLength;
        if(i<attenuation||i==belongsTo){
            const auto title=loop?"Loop "+juce::String(names[i]):juce::String(names[i]);
            auto& time=*(times_[i]=std::make_unique<TimeField>(title,propertiesOnly_&&id==belongsTo));
            addControl(page, time);
            time.apply=[this]{change(false);};
            time.revert=[this]{configure();};
            time.applyOnTab=propertiesOnly_&&id==offset;
            if(propertiesOnly_&&(i<=loopLength||id==belongsTo))time.stepMusic=[this,id](const TimeParts& input,std::size_t column,int direction){
                return stepMusicalTime(id,input,column,direction);
            };
            if(loop)time.edited=[this,id]{updateLoopSamples(id);};
            else if(i<=length)time.edited=[this,id]{updateRange(id);};
            else if(i==offset)time.edited=[this]{
                if(selected_<values_.size()&&!values_[selected_].hasSource())updateEmptyRange();
                updateSourceLabels();
            };
        }
        if(i<loopStart||i==belongsTo){
            addControl(page, labels_[i]);
            setCaptionHeight(labels_[i], 12);
        }else{
            field(page,labels_[i],fields_[i]);
            fields_[i].setTitle(juce::String(names[i])+(loop?" (samples)":""));
            fields_[i].onReturnKey=[this]{change(false);};
            fields_[i].onEscapeKey=[this]{configure();};
            if(loop){
                fields_[i].onTextChange=[this,id]{if(!compactClock())updateLoopSampleText(id);};
                fields_[i].onTab=[this,id](bool backwards){return tabFromLoopSample(id,backwards);};
            }
            if(loop&&propertiesOnly_){
                const auto row=i-loopStart;
                auto& increase=increaseLoopSamples_[row];
                auto& decrease=decreaseLoopSamples_[row];
                increase.setTitle("Increase "+fields_[i].getTitle());
                decrease.setTitle("Decrease "+fields_[i].getTitle());
                for(auto* button:{&increase,&decrease}){
                    addControl(page, *button);
                }
                increase.onClick=[this,id]{stepLoopSamples(id,1);};
                decrease.onClick=[this,id]{stepLoopSamples(id,-1);};
            }
        }
        labels_[i].setText(names[i],juce::dontSendNotification);
    }
    for(auto* label:{&waveName_,&sourceEnd_,&sourceLength_,&waveTimeHeading_,&waveSamplesHeading_}){
        addControl(wavePage_, *label);
        setCaptionHeight(*label, 12);
    }
    for(auto* label:{&lengthSamples_,&offsetSamples_}){
        addControl(wavePage_, *label);
        setCaptionHeight(*label, 12);
        if(propertiesOnly_){
            label->inset=true;
            setCaptionBackground(*label, 0xffdedede);
        }
    }
    waveName_.setText("Wave",juce::dontSendNotification);
    waveSamplesHeading_.setText("Samples",juce::dontSendNotification);
    for(auto* label:{&sourceEndCaption_,&sourceLengthCaption_,&sourceSamples_}){
        addControl(wavePage_, *label, false);
        setCaptionHeight(*label, 12);
    }
    sourceEndCaption_.setText("Source",juce::dontSendNotification);
    sourceLengthCaption_.setText("Source",juce::dontSendNotification);
    for(auto* row:{&compactSourceEnd_,&compactSourceLength_})for(auto& label:*row){
        addControl(wavePage_, label, false);
        setCaptionHeight(label, 12);
    }
    addControl(wavePage_, placementSource_);
    placementSource_.setTitle("Placement Wave source");
    placementSource_.onChange=[this]{updatePlacementSource();};
    for(auto* label:{&loopTimeHeading_,&samplesHeading_}){
        addControl(loopPage_, *label);
        setCaptionHeight(*label, 12);
    }
    for(std::size_t i=0;i<timeColumns.size();++i){
        addControl(wavePage_, waveTimeColumns_[i]);
        addControl(loopPage_, loopTimeColumns_[i]);
        for(auto* label:{&waveTimeColumns_[i],&loopTimeColumns_[i]}){
            label->setText(timeColumns[i],juce::dontSendNotification);
            setCaptionHeight(*label, 12);
        }
    }
    samplesHeading_.setText("Samples",juce::dontSendNotification);
    addControl(wavePage_, endLock_);addControl(wavePage_, lengthLock_);
    if(propertiesOnly_)lengthLock_.setToggleState(true,juce::dontSendNotification);
    endLock_.onClick=[this]{
        if(endLock_.getToggleState())lengthLock_.setToggleState(false,juce::dontSendNotification);
        times_[end]->setEnabled(!endLock_.getToggleState());times_[length]->setEnabled(!lengthLock_.getToggleState());
    };
    lengthLock_.onClick=[this]{
        if(lengthLock_.getToggleState())endLock_.setToggleState(false,juce::dontSendNotification);
        times_[end]->setEnabled(!endLock_.getToggleState());times_[length]->setEnabled(!lengthLock_.getToggleState());
    };
    addControl(loopPage_, useLoop_);addControl(loopPage_, loopLengthLock_);
    if(propertiesOnly_){
        addControl(wavePage_, waveSamplesDivider_);
        addControl(loopPage_, loopSamplesDivider_);
        for(auto* divider:{&waveSamplesDivider_,&loopSamplesDivider_}){
            setCaptionBackground(*divider, 0xff404040);
        }
    }
    const auto addSourceLoopLabel=[this](Label& label){
        addControl(loopPage_, label, false);
        setCaptionHeight(label, 12);
        setCaptionInk(label, 0xff595959);
    };
    for(auto& row:sourceLoopTimes_)for(auto& label:row)addSourceLoopLabel(label);
    for(auto& label:sourceLoopSamples_)addSourceLoopLabel(label);
    useLoop_.setTooltip("Repeat the placement between its Start and End samples.");
    useLoop_.onClick=[this]{
        updateLoop();
        if(propertiesOnly_)change(false);
    };
    loopLengthLock_.onClick=[this]{updateLoop();};
    fields_[volumeRange].setTooltip(propertiesOnly_?"Maximum random volume offset in either direction, in dB":"Maximum random volume offset in either direction, in hundredths of a dB");
    fields_[pitchRange].setTooltip(propertiesOnly_?"Maximum random pitch offset in either direction, in semitones":"Maximum random pitch offset in either direction, in cents");
    addControl(performancePage_, ignoreLoops_);ignoreLoops_.setTooltip("Continue this Wave across a Segment loop");
    addControl(performancePage_, noInvalidate_);noInvalidate_.setTooltip("Continue this Wave across a Segment switch or live playback update");
    addControl(performancePage_, streamEvent_);streamEvent_.setTooltip("Use streaming for this placement even if the Wave source is set to Static");
    const std::array performanceFields{attenuation,volumeRange,fineTune,pitchRange};
    constexpr std::array lows{-9600,0,-12000,0};
    constexpr std::array highs{0,int(UINT16_MAX),12000,int(UINT16_MAX)};
    const std::array units{&volumeUnit_,&volumeRangeUnit_,&pitchUnit_,&pitchRangeUnit_};
    if(propertiesOnly_)for(std::size_t i=0;i<performanceFields.size();++i){
        addControl(performancePage_, *units[i]);
        setCaptionHeight(*units[i], 12);
        units[i]->setText(i<2?"dB":"S/Tones",juce::dontSendNotification);
        const auto id=performanceFields[i];
        auto& slider=performanceSliders_[i];
        addControl(performancePage_, slider);
        slider.setTitle(juce::String(names[id])+" slider");
        slider.setRange(lows[i]/100.0, highs[i]/100.0);
        slider.onValueChange=[this,id,&slider]{
            const auto value=std::llround(slider.getValue()*100.0);
            fields_[id].setText(performanceText(value,id==fineTune||value%10!=0?2:1),false);
            fields_[id].setDescription(fields_[id].getText());
        };
        fields_[id].onTextChange=[this,id,&slider]{
            try{
                const auto value=readPerformance(fields_[id],std::llround(slider.getMinimum()*100.0),
                    std::llround(slider.getMaximum()*100.0),true);
                slider.setValue(value/100.0,juce::dontSendNotification);
            }catch(const std::exception&){}
        };
        const auto setValue=[this,&slider](double value){
            slider.setValue(value,juce::dontSendNotification);
            slider.onValueChange();
            change(false);
        };
        if(id==attenuation||id==fineTune)slider.resetToDefault=[setValue]{setValue(0);};
        const auto step=id==fineTune?0.01:0.1;
        auto& up=increasePerformance_[i];
        auto& down=decreasePerformance_[i];
        up.setTitle("Increase "+fields_[id].getTitle());
        down.setTitle("Decrease "+fields_[id].getTitle());
        for(auto* button:{&up,&down}){
            addControl(performancePage_, *button);
        }
        up.onClick=[&slider,setValue,step]{setValue(slider.getValue()+step);};
        down.onClick=[&slider,setValue,step]{setValue(slider.getValue()-step);};
    }
    if(propertiesOnly_){
        for(auto* label:{&belongsBar_,&belongsBeat_}){
            addControl(performancePage_, *label);
            setCaptionHeight(*label, 12);
        }
        belongsBar_.setText("Bar",juce::dontSendNotification);
        belongsBeat_.setText("Beat",juce::dontSendNotification);
    }
    addControl(variationsPage_, variationName_);
    addControl(variationsPage_, variationCaption_);
    setCaptionHeight(variationName_, 12);
    setCaptionBackground(variationName_, 0xffdedede);
    variationName_.inset=propertiesOnly_;
    setCaptionHeight(variationCaption_, 12);
    variationCaption_.setText("belongs to the following variation(s)",juce::dontSendNotification);
    variationName_.setVisible(propertiesOnly_);variationCaption_.setVisible(propertiesOnly_);
    for(std::size_t i=0;i<variations_.size();++i){
        auto& button=variations_[i];
        button.setButtonText(juce::String(static_cast<int>(i)+1));
        button.setTitle("Variation "+button.getButtonText());
        addControl(variationsPage_, button);
        if(propertiesOnly_)button.onClick=[this,i]{changeVariations(i);};
    }
    const char* partNames[]{"Part PChannel","Part Volume (0.01 dB)","Part Variations (hex)"};
    for(std::size_t i=0;i<partFields_.size();++i){
        field(body(),partLabels_[i],partFields_[i]);partLabels_[i].setText(partNames[i],juce::dontSendNotification);partFields_[i].setTitle(partNames[i]);
        partFields_[i].onReturnKey=[this]{changePart(PartAction::apply);};partFields_[i].onEscapeKey=[this]{configure();};
    }
    field(body(),lockLabel_,variationLock_);
    lockLabel_.setText("Variation Lock",juce::dontSendNotification);variationLock_.setTitle("Variation Lock");
    variationLock_.setTooltip("Parts with the same nonzero lock select the same Variation in Auto");
    variationLock_.onReturnKey=[this]{changePart(PartAction::apply);};variationLock_.onEscapeKey=[this]{configure();};
    addControl(body(), modeLabel_);modeLabel_.setText("Variation Mode",juce::dontSendNotification);setCaptionHeight(modeLabel_, 12);
    addControl(body(), variationMode_);variationMode_.setTitle("Variation Mode");
    addControl(body(), persistVariations_);persistVariations_.setTooltip("Keep automatic selection history between plays of this Wave Track");
    addControl(body(), syncVariations_);syncVariations_.setTooltip("Use the active Pattern Variation on matching Track Groups and PChannel");
    addPart_.onClick=[this]{changePart(PartAction::add);};
    applyPart_.onClick=[this]{changePart(PartAction::apply);};
    removePart_.onClick=[this]{changePart(PartAction::remove);};
    apply_.onClick=[this]{change(false);};revert_.onClick=[this]{configure();};remove_.onClick=[this]{change(true);};
    source_.onClick=[this]{if(openSource&&selected_<values_.size())openSource(values_[selected_]);};
    insert_.onClick=[this]{const auto i=sources_.getSelectedId()-1;if(i>=0&&static_cast<std::size_t>(i)<sourcesList_.size()&&selectedPart_<partValues_.size()&&insertWave)insertWave(sourcesList_[static_cast<std::size_t>(i)],partValues_[selectedPart_].address);};
    if (propertiesOnly_) { width_ = 391; height_ = 246; }
    if(propertiesOnly_){
        for(auto* control:std::initializer_list<Control*>{&parts_,&items_,&sources_,&insert_,&remove_,
            &addPart_,&applyPart_,&removePart_,&lockLabel_,&variationLock_,&modeLabel_,&variationMode_,
            &persistVariations_,&syncVariations_,&notice_})control->setVisible(false);
    }
}

void WaveTrackEditor::choosePart(std::size_t index){
    selectedPart_=partValues_.empty()?0:std::min(index,partValues_.size()-1);
    const bool enabled=selectedPart_<partValues_.size();
    parts_.setSelectedId(enabled?static_cast<int>(selectedPart_)+1:0,juce::dontSendNotification);
    values_.clear();items_.clear(juce::dontSendNotification);
    if(enabled)for(const auto& event:dm::inspectWaveItems(document->root()))
        if(event.address.track==track&&event.address.part==partValues_[selectedPart_].address.part)values_.push_back(event);
    for(std::size_t i=0;i<values_.size();++i)
        items_.addItem("Event "+juce::String(static_cast<int>(i)+1)+" / PChannel "+juce::String(static_cast<juce::int64>(values_[i].pchannel)+1),static_cast<int>(i)+1);
    selected_=values_.empty()?0:std::min(selected_,values_.size()-1);
    items_.setSelectedId(values_.empty()?0:static_cast<int>(selected_)+1,juce::dontSendNotification);
    configure();
}

void WaveTrackEditor::selectEvent(dm::WaveAddress address){
    const auto part=std::find_if(partValues_.begin(),partValues_.end(),[&](const auto& p){return p.address==dm::WavePartAddress{address.track,address.part};});
    if(part==partValues_.end())return;
    selected_=0;choosePart(static_cast<std::size_t>(part-partValues_.begin()));
    const auto at=std::find_if(values_.begin(),values_.end(),[&](const auto& v){return v.address==address;});
    if(at==values_.end())return;
    selected_=static_cast<std::size_t>(at-values_.begin());
    items_.setSelectedId(static_cast<int>(selected_)+1,juce::dontSendNotification);configure();
}

void WaveTrackEditor::showMultipleSelection(dm::WavePartAddress part){
    multiplePart_=part;
    refreshDocument();
}

void WaveTrackEditor::refreshDocument(){
    updating_=true;const auto previous=sources_.getSelectedId();
    try{
        partValues_.clear();parts_.clear(juce::dontSendNotification);
        for(const auto& p:dm::inspectWaveParts(document->root()))if(p.address.track==track){
            partValues_.push_back(p);
            parts_.addItem("Part "+juce::String(static_cast<int>(p.address.part)+1)+" / PChannel "+juce::String(static_cast<juce::int64>(p.settings.pchannel)+1)
                +" ("+juce::String(static_cast<juce::int64>(p.eventCount))+" events)",static_cast<int>(partValues_.size()));
        }
        sourcesList_.clear();sources_.clear(juce::dontSendNotification);
        if(catalog)for(auto& d:catalog())if(d->kind()==dm::Kind::wave){
            sourcesList_.push_back(d);sources_.addItem(d->name(),static_cast<int>(sourcesList_.size()));
        }
        sources_.setSelectedId(sourcesList_.empty()?0:std::clamp(previous,1,static_cast<int>(sourcesList_.size())),juce::dontSendNotification);
        choosePart(selectedPart_);
    }catch(const std::exception& e){partValues_.clear();values_.clear();configure();notice_.setText(e.what(),juce::dontSendNotification);}
    updating_ = false;
}

void WaveTrackEditor::configure(){
    const juce::ScopeGuard updateNative{[this]{if(nativePlacement_)nativePlacement_->refresh();}};
    const bool hasPart=selectedPart_<partValues_.size(),hasEvent=selected_<values_.size();
    if(hasPart){
        const auto& p=partValues_[selectedPart_];
        partFields_[0].setText(juce::String(static_cast<juce::int64>(p.settings.pchannel)+1),juce::dontSendNotification);
        partFields_[1].setText(juce::String(p.settings.volume),juce::dontSendNotification);
        partFields_[2].setText(juce::String::toHexString(p.settings.variations).toUpperCase(),juce::dontSendNotification);
        variationLock_.setText(juce::String(static_cast<juce::int64>(p.variation.lock)),juce::dontSendNotification);
        variationMode_.clear(juce::dontSendNotification);
        variationMode_.addItemList({"Sequential","Random","Random Start","No Repeat","Random Row"},1);
        const auto modeId=static_cast<int>(p.variation.mode)+1;
        if(modeId>5)variationMode_.addItem("Unknown ("+juce::String(modeId-1)+")",modeId);
        variationMode_.setSelectedId(modeId,juce::dontSendNotification);
        persistVariations_.setToggleState((p.trackFlags&dm::waveTrackPersistControl)!=0,juce::dontSendNotification);
        syncVariations_.setToggleState((p.trackFlags&dm::waveTrackSyncVariations)!=0,juce::dontSendNotification);
    }
    for(std::size_t i=0;i<partFields_.size();++i){partFields_[i].setVisible(hasPart&&!propertiesOnly_);partLabels_[i].setVisible(hasPart&&!propertiesOnly_);}
    for(auto* c:std::initializer_list<Control*>{&lockLabel_,&variationLock_,&modeLabel_,&variationMode_,&persistVariations_,&syncVariations_})c->setVisible(hasPart&&!propertiesOnly_);
    applyPart_.setEnabled(hasPart);removePart_.setEnabled(hasPart&&partValues_[selectedPart_].canDelete);
    sourceInfo_.reset();
    tempo_.reset();
    meter_.reset();
    if(multiplePart_){
        const auto part=std::ranges::find(partValues_,*multiplePart_,&dm::WavePart::address);
        configureMultipleSelection(part!=partValues_.end()&&part->clockTime);
        return;
    }
    if(hasEvent){
        const auto& v=values_[selected_];const auto& p=v.placement;
        if(v.hasSource()&&describeSource)sourceInfo_=describeSource(v);
        if(!v.clockTime)tempo_.emplace(document->segment().tempos);
        meter_.emplace(dm::trackMeter(document->segment(),track));
        const auto sourceName=!v.hasSource()?juce::String("Empty"):sourceInfo_?sourceInfo_->name
            :v.reference.filename.empty()?juce::String("Unavailable"):juce::String(v.reference.filename);
        variationName_.setText(sourceName,juce::dontSendNotification);
        placementSource_.clear(juce::dontSendNotification);
        currentSourceId_=v.hasSource()?1:0;
        std::vector<std::size_t> sourceOrder;
        for(std::size_t i=0;i<sourcesList_.size();++i)sourceOrder.push_back(i);
        if(propertiesOnly_)std::stable_sort(sourceOrder.begin(),sourceOrder.end(),[this](auto a,auto b){
            return juce::String(sourcesList_[a]->name()).compareIgnoreCase(sourcesList_[b]->name())<0;
        });
        const auto project=propertiesOnly_&&projectName?projectName():juce::String{};
        for(const auto i:sourceOrder){
            const auto& candidate=*sourcesList_[i];
            const auto identity=dm::objectIdentity(candidate.root());
            if(!identity)continue;
            const auto choice=static_cast<int>(i)+2;
            const auto file=candidate.path().empty()?candidate.name()+".wvp":candidate.path().filename().string();
            placementSource_.addItem((project.isEmpty()?juce::String(file):project)+": "+candidate.name(),choice);
            if(identity==v.reference.identity)currentSourceId_=choice;
        }
        if(currentSourceId_==1)placementSource_.addItem("Current: "+sourceName,1);
        placementSource_.setSelectedId(currentSourceId_,juce::dontSendNotification);
        placementSource_.setEnabled(placementSource_.getNumItems()>(v.hasSource()?1:0));
        ignoreLoops_.setToggleState((v.flags&dm::waveItemIgnoreLoops)!=0,juce::dontSendNotification);
        noInvalidate_.setToggleState((v.flags&dm::waveItemNoInvalidate)!=0,juce::dontSendNotification);
        streamEvent_.setToggleState((v.flags&dm::waveItemStreaming)!=0,juce::dontSendNotification);
        setTimeHeadings(v.clockTime);
        const bool hasLoop=v.loopStart||v.loopEnd;
        const auto fallbackEnd=sourceInfo_&&sourceInfo_->pcm.frames>1
            ?static_cast<std::uint32_t>(std::min<std::size_t>(sourceInfo_->pcm.frames-1,UINT32_MAX)):1u;
        const bool restoreDesign=!v.clockTime||!hasSessionLoopRange||hasSessionLoopRange(v);
        auto range=hasLoop?dm::WaveLoopRange{v.loopStart,v.loopEnd}
                          :(restoreDesign?v.designLoop:std::nullopt).value_or(dm::WaveLoopRange{0,fallbackEnd});
        if(!hasLoop&&sourceInfo_&&sourceInfo_->loop&&(!v.clockTime||!restoreDesign||!v.designLoop))
            range=*sourceInfo_->loop;
        const auto shownEnd=tempo_?dm::waveDisplaySpan(v,*tempo_).second:p.time+p.duration;
        const std::array<std::int64_t,fieldCount> numbers{p.time,shownEnd,shownEnd-p.time,p.offset,
            0,0,0,
            p.volume,p.pitch,v.volumeRange,v.pitchRange,v.logicalTime};
        for(std::size_t i=0;i<fields_.size();++i){
            if(times_[i]&&(i<loopStart||i>loopLength))showTime(static_cast<Field>(i),numbers[i]);
            if(i>=attenuation&&i<belongsTo){
                const auto value=numbers[i];
                const auto display=propertiesOnly_?performanceText(value,i==fineTune||value%10!=0?2:1):juce::String(value);
                fields_[i].setText(display,false);
                fields_[i].setDescription(display);
            }
        }
        if(propertiesOnly_){
            performanceSliders_[0].setValue(p.volume/100.0,juce::dontSendNotification);
            performanceSliders_[1].setValue(v.volumeRange/100.0,juce::dontSendNotification);
            performanceSliders_[2].setValue(p.pitch/100.0,juce::dontSendNotification);
            performanceSliders_[3].setValue(v.pitchRange/100.0,juce::dontSendNotification);
        }
        if(!v.hasSource())updateEmptyRange();
        endLock_.setEnabled(v.hasSource());
        lengthLock_.setEnabled(v.hasSource());
        times_[end]->setEnabled(v.hasSource()&&!endLock_.getToggleState());
        times_[length]->setEnabled(v.hasSource()&&!lengthLock_.getToggleState());
        times_[belongsTo]->setEnabled(!v.clockTime);
        useLoop_.setToggleState(hasLoop,juce::dontSendNotification);
        useLoop_.setEnabled(v.hasSource());
        showLoopRange(range);
        updateLoop();
        updateSourceLabels();
        for(std::size_t i=0;i<variations_.size();++i){
            const auto bit=std::uint32_t{1}<<i;
            variations_[i].setEnabled((v.partVariations&bit)!=0);
            variations_[i].setToggleState((v.variations&bit)!=0,juce::dontSendNotification);
        }
        notice_.setText(v.clockTime?"Clock Time":"Music Time (768 ticks per quarter)",juce::dontSendNotification);
    }else notice_.setText(hasPart?"Choose a Project Wave and Insert at Cursor, or paste into this Part's Timeline lane.":"Add a Part to this Wave Track before inserting an event.",juce::dontSendNotification);
    apply_.setEnabled(hasEvent);revert_.setEnabled(hasEvent);remove_.setEnabled(hasEvent);source_.setEnabled(hasEvent&&values_[selected_].hasSource()&&bool(openSource));insert_.setEnabled(hasPart&&!sourcesList_.empty());resized();
}

void WaveTrackEditor::setTimeHeadings(bool clockTime){
    for(auto* heading:{&waveTimeHeading_,&loopTimeHeading_}){
        heading->setText("Clock Time (h:mm:ss)",juce::dontSendNotification);
        heading->setVisible(clockTime&&!compactClock());
    }
    for(std::size_t i=0;i<timeColumns.size();++i)
        for(auto* label:{&waveTimeColumns_[i],&loopTimeColumns_[i]}){
            label->setVisible(!clockTime||compactClock());
            label->setText(clockTime?clockColumns[i]:timeColumns[i],juce::dontSendNotification);
        }
}

void WaveTrackEditor::configureMultipleSelection(bool clockTime){
    setTimeHeadings(clockTime);
    placementSource_.clear(juce::dontSendNotification);
    useLoop_.setToggleState(true,juce::dontSendNotification);
    for(std::size_t i=0;i<times_.size();++i)if(times_[i]){
        const auto mode=!clockTime||i==belongsTo?TimeField::Display::music:TimeField::Display::compactClock;
        times_[i]->show(0,{},mode);
    }
    for(auto* caption:{&sourceEndCaption_,&sourceLengthCaption_})caption->setVisible(true);
    for(auto* component:{&wavePage_,&loopPage_,&performancePage_,&variationsPage_})component->setEnabled(false);
    for(auto* button:{&apply_,&revert_,&source_})button->setVisible(false);
    resized();
}

bool WaveTrackEditor::snapshotPlacementSourceChoices(const juce::File& file) const {
    return snapshotDocumentChoices(file);
}

bool WaveTrackEditor::snapshotDocumentChoices(const juce::File& file) const {
    return nativePlacement_ && nativePlacement_->attached() && file.getParentDirectory().createDirectory()
        && nativePlacement_->snapshotChoices(file.getFullPathName().toRawUTF8());
}

std::shared_ptr<producer::project::Document> WaveTrackEditor::pendingSource() const {
    const auto selected=placementSource_.getSelectedId();
    if(selected<2||selected==currentSourceId_)return {};
    const auto index=static_cast<std::size_t>(selected-2);
    return index<sourcesList_.size()?sourcesList_[index]:nullptr;
}

void WaveTrackEditor::updatePlacementSource(){
    if(selected_>=values_.size())return;
    const auto source=pendingSource();
    sourceInfo_.reset();
    try{
        if(source)sourceInfo_=SourceInfo{source->name(),dm::inspectPcm(source->root()),dm::waveSourceLoop(source->root())};
        else if(values_[selected_].hasSource()&&describeSource)sourceInfo_=describeSource(values_[selected_]);
    }catch(const std::exception&){}
    if(sourceInfo_)variationName_.setText(sourceInfo_->name,juce::dontSendNotification);
    const auto hasSource=values_[selected_].hasSource();
    source_.setEnabled(hasSource&&!source&&bool(openSource));
    if(!hasSource)updateEmptyRange();
    if(propertiesOnly_&&tempo_&&!hasSource&&source){
        change(false);
        return;
    }
    useLoop_.setEnabled(hasSource||sourceInfo_.has_value());
    if(!useLoop_.getToggleState()&&sourceInfo_&&sourceInfo_->loop)showLoopRange(*sourceInfo_->loop);
    else refreshLoopTimes();
    updateSourceLabels();
    updateLoop();
    resized();
}

TimeParts WaveTrackEditor::stepMusicalTime(Field field,const TimeParts& input,std::size_t column,int direction) const {
    using producer::music::Pulse;
    if(field==belongsTo){
        const auto current=parseMusicalTime(*meter_,{input[0],input[1],"1","0"},false);
        if(current<INT32_MIN||current>INT32_MAX)throw std::runtime_error("Belongs To is outside the supported range");
        const auto pulse=column==0?Pulse::measure:Pulse::beat;
        const auto boundary=meter_->boundaryAtOrBefore(current,pulse);
        const auto next=direction>0?meter_->boundaryAtOrAfter(boundary+1,pulse)
            :meter_->boundaryAtOrBefore(boundary-1,pulse);
        auto tick=next;
        if(column==0){
            const auto nextMeasure=meter_->boundaryAtOrAfter(next+1,Pulse::measure);
            const auto lastBeat=meter_->boundaryAtOrBefore(nextMeasure-1,Pulse::beat);
            const auto beat=meter_->position(current).beat;
            tick=std::min(next+(beat-1)*meter_->beatLength(next),lastBeat);
        }
        return tick<INT32_MIN||tick>INT32_MAX?input:musicalTimeText(*meter_,tick,false);
    }
    const bool distance=field==length||field==offset||field==loopLength;
    const auto current=parseMusicalTime(*meter_,input,distance);
    if(current<0||current>INT32_MAX)throw std::runtime_error("Wave time exceeds the supported range");
    if(column==3)return musicalTimeText(*meter_,std::clamp<std::int64_t>(current+direction,0,INT32_MAX),distance);
    const std::array pulses{Pulse::measure,Pulse::beat,Pulse::grid};
    const auto pulse=pulses[column];
    auto grid=input;
    grid[3]="0";
    const auto anchor=parseMusicalTime(*meter_,grid,distance);
    const auto boundary=meter_->boundaryAtOrBefore(anchor,pulse);
    const auto next=direction>0?meter_->boundaryAtOrAfter(boundary+1,pulse)
        :meter_->boundaryAtOrBefore(boundary-1,pulse);
    const auto following=meter_->boundaryAtOrAfter(next+1,pulse);
    const auto relative=std::min(anchor-boundary,following-next-1);
    const auto tick=next+relative+current-anchor;
    return musicalTimeText(*meter_,std::clamp<std::int64_t>(tick,0,INT32_MAX),distance);
}

void WaveTrackEditor::updateEmptyRange(){
    const auto mode=tempo_?TimeField::Display::music
        :compactClock()?TimeField::Display::compactClock:TimeField::Display::preciseClock;
    times_[end]->show(0,{},mode);
    times_[length]->show(0,{},mode);
    if(!sourceInfo_||!pendingSource())return;
    const auto& pcm=sourceInfo_->pcm;
    try{
        const auto startTime=readTime(start);
        const auto sourceLength=roundedScale(static_cast<std::int64_t>(pcm.frames),referencePerSecond,pcm.sampleRate);
        const auto audible=sourceLength-readTime(offset);
        if(audible<=0)return;
        if(startTime>(tempo_?INT32_MAX-1:INT64_MAX-audible))return;
        const auto endTime=tempo_?std::max(startTime+1,tempo_->ticks(tempo_->seconds(startTime)
            +static_cast<double>(audible)/referencePerSecond)):startTime+audible;
        showTime(end,endTime);
        showTime(length,endTime-startTime);
    }catch(const std::exception&){}
}

std::int64_t WaveTrackEditor::readTime(Field id) const {
    const auto input=times_[id]->input();
    if(const auto unchanged=times_[id]->untouched(input))return *unchanged;
    if(propertiesOnly_&&id==belongsTo)return parseMusicalTime(*meter_,{input[0],input[1],"1","0"},false);
    const bool loop=id>=loopStart&&id<=loopLength;
    const bool distance=id==length||id==offset||id==loopLength;
    const bool music=tempo_.has_value()||id==belongsTo;
    const auto value=music?parseMusicalTime(*meter_,input,distance)
        :compactClock()?parseCompactClock(input):parseClock(input[0]);
    if(value<0&&id!=belongsTo)throw std::runtime_error("Wave times and lengths must be nonnegative");
    if(!loop&&id!=offset)return value;
    const auto placement=loop&&music?readTime(start):0;
    const auto relative=loop&&id==loopLength;
    if(loop&&!relative&&value<placement)throw std::runtime_error("Wave loop point precedes the placement");
    auto anchor=placement;
    std::int64_t first=0;
    if(relative&&music){
        first=roundedScale(readTime(loopStart),referencePerSecond,sourceInfo_->pcm.sampleRate);
        anchor=tempo_->ticks(tempo_->seconds(placement)+static_cast<double>(first)/referencePerSecond);
        if(value>INT64_MAX-anchor)throw std::runtime_error("Wave loop length exceeds the supported range");
    }
    const auto reference=music?tempo_->sample(relative?anchor+value:value,referencePerSecond)-
        tempo_->sample(placement,referencePerSecond)-first:value;
    if(!loop)return reference;
    const auto samples=roundedScale(reference,sourceInfo_->pcm.sampleRate,referencePerSecond);
    return id==loopEnd&&(music||compactClock())?std::max<std::int64_t>(0,samples-1):samples;
}

std::array<juce::String,4> WaveTrackEditor::timeFields(Field id,std::int64_t native,std::int64_t loopFirstSample) const {
    const bool loop=id>=loopStart&&id<=loopLength;
    const bool distance=id==length||id==offset||id==loopLength;
    const bool music=tempo_.has_value()||id==belongsTo;
    if(loop&&!sourceInfo_)return {"—"};
    // Music Time Length is the distance between the displayed loop endpoints.
    // Keep the inclusive frame count exact in the paired Samples field.
    const auto sampleBoundary=native+(id==loopEnd&&(music||compactClock())?1:0)
        +(music&&id==loopLength?loopFirstSample:0);
    const auto value=loop?roundedScale(sampleBoundary,referencePerSecond,sourceInfo_->pcm.sampleRate):native;
    if(music){
        const auto placement=loop?readTime(start):0;
        auto tick=loop||id==offset?tempo_->ticks(tempo_->seconds(placement)+static_cast<double>(value)/referencePerSecond):value;
        if((id==loopEnd||id==loopLength)&&tempo_->sample(tick,referencePerSecond)-tempo_->sample(placement,referencePerSecond)<value)++tick;
        if(id==loopLength){
            const auto first=roundedScale(loopFirstSample,referencePerSecond,sourceInfo_->pcm.sampleRate);
            tick-=tempo_->ticks(tempo_->seconds(placement)+static_cast<double>(first)/referencePerSecond);
        }
        return musicalTimeText(*meter_,tick,distance);
    }
    return compactClock()?compactClockText(value):TimeParts{clockText(value)};
}

void WaveTrackEditor::showTime(Field id,std::int64_t native){
    const auto mode=tempo_||id==belongsTo?TimeField::Display::music
        :compactClock()?TimeField::Display::compactClock:TimeField::Display::preciseClock;
    if(propertiesOnly_&&id==belongsTo){
        TimeParts display;
        if(tempo_){
            const auto beat=meter_->boundaryAtOrBefore(native,producer::music::Pulse::beat);
            display=musicalTimeText(*meter_,beat,false);
        }
        times_[id]->show(native,std::move(display),mode);
    }else{
        const auto first=id==loopLength&&tempo_&&sourceInfo_?readTime(loopStart):0;
        times_[id]->show(native,timeFields(id,native,first),mode);
    }
}

void WaveTrackEditor::showLoopRange(dm::WaveLoopRange range){
    const std::array<std::int64_t,3> samples{range.start,range.end,static_cast<std::int64_t>(range.end)-range.start+1};
    for(std::size_t i=0;i<samples.size();++i){
        const auto id=static_cast<Field>(loopStart+i);
        showTime(id,samples[i]);
        fields_[id].setText(juce::String(samples[i]),false);
        fields_[id].setDescription(juce::String(samples[i]));
    }
}

std::int64_t WaveTrackEditor::readLoop(Field id) const {
    const auto limit=static_cast<std::int64_t>(UINT32_MAX)+(id==loopLength?1:0);
    const auto frames=whole(fields_[id],id==loopLength?1:0,limit);
    if(sourceInfo_&&readTime(id)!=frames)throw std::runtime_error("Loop time and samples must describe the same position");
    return frames;
}


bool WaveTrackEditor::tabFromLoopSample(Field id,bool backwards){
    if(!compactClock()||!useLoop_.getToggleState())return false;
    const auto next=static_cast<int>(id)+(backwards?-1:1);
    const bool nextSample=next>=loopStart&&next<=loopLength&&fields_[next].isEnabled();
    const Reference editor(this);
    const bool edited=fields_[id].getText()!=fields_[id].getDescription();
    juce::MessageManager::callAsync([editor,next,nextSample,edited]{
        if(edited&&editor)editor->change(false);
        if(editor&&nextSample)editor->fields_[next].focusInView();
    });
    return nextSample;
}

void WaveTrackEditor::updateLoopSampleText(Field id){
    try{showTime(id,whole(fields_[id],0,static_cast<std::int64_t>(UINT32_MAX)+1));}catch(const std::exception&){}
    updateRange(id);
}

void WaveTrackEditor::commitClockLoopSampleText(Field id){
    if(!sourceInfo_||sourceInfo_->pcm.frames<2||id==loopLength){
        updateLoopSampleText(id);
        return;
    }
    const auto maximum=static_cast<std::int64_t>(std::min<std::size_t>(sourceInfo_->pcm.frames-1,UINT32_MAX));
    const auto requested=whole(fields_[id],INT64_MIN,INT64_MAX);
    auto first=whole(fields_[loopStart],INT64_MIN,INT64_MAX);
    auto last=whole(fields_[loopEnd],INT64_MIN,INT64_MAX);
    if(loopLengthLock_.getToggleState()){
        const auto lengthMinusOne=std::min(maximum,readLoop(loopLength)-1);
        first=id==loopStart?std::clamp(requested,std::int64_t{0},maximum-lengthMinusOne)
                          :std::clamp(requested,lengthMinusOne,maximum)-lengthMinusOne;
        last=first+lengthMinusOne;
    }else if(first<0||last>maximum||first>=last){
        // Producer retains six samples when an endpoint falls outside the usable range.
        const auto minimumSpan=std::min<std::int64_t>(5,maximum);
        if(id==loopStart){
            first=std::clamp(requested,std::int64_t{0},maximum-minimumSpan);
            last=std::clamp(last,first+minimumSpan,maximum);
        }else{
            last=std::clamp(requested,minimumSpan,maximum);
            first=std::clamp(first,std::int64_t{0},last-minimumSpan);
        }
    }
    showLoopRange({static_cast<std::uint32_t>(first),static_cast<std::uint32_t>(last)});
}

void WaveTrackEditor::updateLoopSamples(Field id){
    if(!sourceInfo_)return;
    try{
        const auto samples=readTime(id);
        fields_[id].setText(juce::String(samples),false);
        fields_[id].setDescription(juce::String(samples));
        updateRange(id);
    }catch(const std::exception&){}
}

void WaveTrackEditor::stepLoopSamples(Field id,int direction){
    if(!sourceInfo_||sourceInfo_->pcm.frames<2||!fields_[id].isEnabled())return;
    try{
        const auto first=readLoop(loopStart);
        const auto last=readLoop(loopEnd);
        const auto count=readLoop(loopLength);
        const auto lastFrame=static_cast<std::int64_t>(std::min<std::size_t>(sourceInfo_->pcm.frames-1,UINT32_MAX));
        const bool locked=loopLengthLock_.getToggleState();
        const auto next=readLoop(id)+direction;
        if(id==loopStart&&(next<0||next>(locked?lastFrame-count+1:last-1)))return;
        if(id==loopEnd&&(next<(locked?count-1:first+1)||next>lastFrame))return;
        if(id==loopLength&&(next<2||next>lastFrame-first+1))return;
        fields_[id].setText(juce::String(next),false);
        fields_[id].setDescription(juce::String(next));
        showTime(id,next);
        updateRange(id);
        change(false);
    }catch(const std::exception&){}
}

void WaveTrackEditor::refreshLoopTimes(){
    for(const auto id:{loopStart,loopEnd,loopLength}){
        try{showTime(id,whole(fields_[id],0,static_cast<std::int64_t>(UINT32_MAX)+1));}catch(const std::exception&){}
    }
}

void WaveTrackEditor::updateRange(Field edited){
    const bool loop=edited>=loopStart;
    if(!loop&&selected_<values_.size()&&!values_[selected_].hasSource()){
        updateEmptyRange();
        refreshLoopTimes();
        updateLoop();
        updateSourceLabels();
        return;
    }
    const auto first=loop?loopStart:start,last=loop?loopEnd:end,span=loop?loopLength:length;
    const std::int64_t maximum=loop&&sourceInfo_&&sourceInfo_->pcm.frames?std::min<std::size_t>(sourceInfo_->pcm.frames-1,UINT32_MAX)
        :loop?UINT32_MAX:INT64_MAX;
    const std::int64_t inclusive=loop?1:0;
    const auto read=[&](Field i){
        const auto value=loop?readLoop(i):readTime(i);
        if(i==span&&value<1)throw std::runtime_error("Wave length must be positive");
        return value;
    };
    const auto set=[&](Field i,std::int64_t value){
        showTime(i,value);
        if(loop){
            fields_[i].setText(juce::String(value),false);
            fields_[i].setDescription(juce::String(value));
        }
    };
    const bool keepEnd=!loop&&endLock_.getToggleState();
    const bool keepLength=loop?loopLengthLock_.getToggleState():lengthLock_.getToggleState();
    try{
        if(edited==first&&keepEnd){
            const auto lo=read(first),hi=read(last);
            if(hi>lo)set(span,hi-lo);
        }else if(edited==span&&keepEnd){
            const auto hi=read(last),size=read(span);
            if(size<=hi)set(first,hi-size);
        }else if(edited==last&&keepLength){
            const auto hi=read(last),size=read(span)-inclusive;
            if(size<=hi)set(first,hi-size);
        }else if(edited==last||(loop&&edited==first&&!keepLength)){
            const auto lo=read(first),hi=read(last);
            if(hi>lo)set(span,hi-lo+inclusive);
        }else{
            const auto lo=read(first),size=read(span)-inclusive;
            if(lo<=maximum-size)set(last,lo+size);
        }
    }catch(const std::exception&){
        // An incomplete number can remain in the focused field until Apply or Escape.
    }
    if(loop)updateLoop();
    else{
        refreshLoopTimes();
        updateLoop();
        updateSourceLabels();
    }
}

void WaveTrackEditor::updateLoop(){
    const bool enabled=useLoop_.getToggleState();
    const auto sourceLoop=sourceInfo_?sourceInfo_->loop:std::nullopt;
    loopLengthLock_.setEnabled(enabled);
    for(const auto id:{loopStart,loopEnd,loopLength}){
        const bool editable=enabled&&(id!=loopLength||!loopLengthLock_.getToggleState());
        const auto i=static_cast<std::size_t>(id-loopStart);
        if(fields_[id].isEnabled()!=editable){
            fields_[id].setEnabled(editable);
        }
        times_[id]->setEnabled(editable&&sourceInfo_.has_value());
        increaseLoopSamples_[i].setEnabled(editable&&sourceInfo_.has_value());
        decreaseLoopSamples_[i].setEnabled(editable&&sourceInfo_.has_value());
        sourceLoopSamples_[i].setVisible(sourceLoop.has_value());
        TimeParts fields;
        if(sourceLoop){
            const auto count=static_cast<std::int64_t>(sourceLoop->end)-sourceLoop->start+1;
            const auto samples=id==loopStart?sourceLoop->start:id==loopEnd?sourceLoop->end:count;
            try{fields=timeFields(id,samples,sourceLoop->start);}catch(const std::exception&){}
            sourceLoopSamples_[i].setText(juce::String(samples),juce::dontSendNotification);
        }
        for(std::size_t column=0;column<fields.size();++column){
            auto& label=sourceLoopTimes_[i][column];
            label.setVisible(sourceLoop&&(column==0||tempo_||compactClock()));
            label.setText(fields[column],juce::dontSendNotification);
        }
    }
}

void WaveTrackEditor::updateSourceLabels(){
    const bool empty=selected_<values_.size()&&!values_[selected_].hasSource();
    juce::String naturalEnd=empty?"":"Source end: —",naturalLength=empty?"":"Source length: —",samples="Offset samples: —";
    juce::String placementSamples,offsetSampleCount,sourceSampleCount;
    TimeParts endColumns{},lengthColumns{};
    if(sourceInfo_){
        const auto& pcm=sourceInfo_->pcm;
        try{
            const auto duration=roundedScale(static_cast<std::int64_t>(pcm.frames),referencePerSecond,pcm.sampleRate);
            const auto time=readTime(start);
            const auto offsetTime=readTime(offset);
            if(tempo_){
                const auto seconds=tempo_->seconds(time);
                const auto fullSourceEnd=tempo_->ticks(seconds+static_cast<double>(duration)/referencePerSecond);
                endColumns=musicalTimeText(*meter_,fullSourceEnd,false);
                lengthColumns=musicalTimeText(*meter_,fullSourceEnd-time,true);
            }else{
                lengthColumns=compactClockText(duration);
                const auto remaining=std::max<std::int64_t>(0,duration-offsetTime);
                if(time<=INT64_MAX-remaining){
                    endColumns=compactClockText(time+remaining);
                    naturalEnd="Source end: "+clockText(time+remaining);
                }
            }
            const auto durationText=tempo_?timeText(lengthColumns):clockText(duration);
            naturalLength="Source length: "+durationText+" ("+juce::String(static_cast<juce::int64>(pcm.frames))+" samples)";
            sourceSampleCount=juce::String(static_cast<juce::int64>(pcm.frames));
            const auto offsetFrames=roundedScale(offsetTime,pcm.sampleRate,referencePerSecond);
            offsetSampleCount=juce::String(offsetFrames);
            samples="Offset samples: "+offsetSampleCount;
            const auto span=readTime(length);
            if(!tempo_)placementSamples=juce::String(roundedScale(span,pcm.sampleRate,referencePerSecond));
            else if(time<=INT64_MAX-span){
                const auto& saved=values_[selected_].placement;
                auto endTime=tempo_->seconds(time+span);
                if(time==saved.time&&time+span==dm::waveDisplaySpan(values_[selected_],*tempo_).second)
                    endTime=tempo_->seconds(saved.time+saved.duration)-static_cast<double>(offsetTime)/referencePerSecond;
                const auto seconds=std::max(0.0,endTime-tempo_->seconds(time));
                placementSamples=juce::String(std::llround(seconds*pcm.sampleRate));
            }
            if(tempo_)naturalEnd="Source end: "+timeText(endColumns);
        }catch(const std::exception&){}
    }
    sourceEnd_.setText(naturalEnd,juce::dontSendNotification);
    sourceLength_.setText(naturalLength,juce::dontSendNotification);
    const bool compact=propertiesOnly_;
    offsetSamples_.setText(compact?offsetSampleCount:samples,juce::dontSendNotification);
    offsetSamples_.setTitle(compact?"Offset samples":"");
    lengthSamples_.setText(placementSamples,juce::dontSendNotification);
    lengthSamples_.setTitle("Length samples");
    sourceSamples_.setText(sourceSampleCount,juce::dontSendNotification);
    sourceSamples_.setTitle("Source samples");
    sourceEndCaption_.setVisible(compact);
    sourceLengthCaption_.setVisible(compact);
    sourceSamples_.setVisible(compact);
    sourceEnd_.setVisible(!compact);
    sourceLength_.setVisible(!compact);
    lengthSamples_.setVisible(compact);
    waveSamplesHeading_.setVisible(compact);
    for(std::size_t i=0;i<endColumns.size();++i){
        compactSourceEnd_[i].setVisible(compact);
        compactSourceLength_[i].setVisible(compact);
        const auto column=tempo_?timeColumns[i]:clockColumns[i];
        compactSourceEnd_[i].setTitle("Source End "+juce::String(column));
        compactSourceLength_[i].setTitle("Source Length "+juce::String(column));
        compactSourceEnd_[i].setText(endColumns[i],juce::dontSendNotification);
        compactSourceLength_[i].setText(lengthColumns[i],juce::dontSendNotification);
    }
}

void WaveTrackEditor::changePart(PartAction action){
    if(action!=PartAction::add&&selectedPart_>=partValues_.size())return;
    try{
        dm::WavePartSettings settings=selectedPart_<partValues_.size()?partValues_[selectedPart_].settings:dm::WavePartSettings{};
        if(action==PartAction::apply){
            settings.pchannel=static_cast<std::uint32_t>(whole(partFields_[0],1,0xfffffffcu)-1);
            settings.volume=static_cast<std::int32_t>(whole(partFields_[1],-9600,0));
            settings.variations=variationBits(partFields_[2]);
            if(!settings.variations)throw std::runtime_error("Enable at least one Wave Part variation");
        }
        const bool edited=document->apply(action==PartAction::add?"Add Wave Part":action==PartAction::remove?"Delete Empty Wave Part":"Wave Part Settings",[&](auto& root){
            if(action==PartAction::add)dm::addWavePart(root,track,settings);
            else if(action==PartAction::remove)dm::deleteEmptyWavePart(root,partValues_[selectedPart_].address);
            else{
                const auto lock=static_cast<std::uint32_t>(whole(variationLock_,0,UINT32_MAX));
                const auto mode=static_cast<std::uint32_t>(variationMode_.getSelectedId()-1);
                dm::changeWavePart(root,partValues_[selectedPart_].address,settings,dm::WaveVariationSettings{lock,mode});
                dm::setWaveTrackPersistControl(root,track,persistVariations_.getToggleState());
                dm::setWaveTrackSyncVariations(root,track,syncVariations_.getToggleState());
                if(validateEdit)validateEdit(root);
            }
        });
        if(action==PartAction::add){selectedPart_=partValues_.size();selected_=0;}
        if(action==PartAction::remove&&edited&&partStructureChanged)partStructureChanged();
        refreshDocument();if(edited&&changed)changed();
    }catch(const std::exception& e){configure();if(failure)failure(e.what());}
}

void WaveTrackEditor::changeVariations(std::size_t index){
    if(multiplePart_||selected_>=values_.size())return;
    const auto& event=values_[selected_];
    const auto bit=std::uint32_t{1}<<index;
    const auto enabled=(event.variations&event.partVariations)^bit;
    if(!enabled){
        variations_[index].setToggleState(true,juce::dontSendNotification);
        return;
    }
    bool edited=false;
    try{
        edited=document->apply("Wave Variation",[&](auto& root){
            dm::setWaveItemVariations(root,event.address,enabled);
        });
    }catch(const std::exception& e){
        variations_[index].setToggleState((event.variations&bit)!=0,juce::dontSendNotification);
        if(failure)failure(e.what());
        return;
    }
    if(!edited)return;
    refreshDocument();
    // Refreshing the timeline can replace this sheet if the Wave is now hidden.
    const auto update=changed;
    if(update)update();
}

void WaveTrackEditor::change(bool remove){
    if(multiplePart_||selected_>=values_.size())return;
    try{
        const auto& event=values_[selected_];
        const auto at=event.address;
        const auto replacement=pendingSource();
        const bool edited=document->apply(remove?"Delete Wave Event":replacement?"Change Wave Source":"Wave Placement",[&](auto& root){
            if(remove)dm::deleteWaveItem(root,at);
            else{
                dm::WavePlacement p;
                p.time=readTime(start);
                p.offset=readTime(offset);
                p.duration=readTime(length);
                const auto stop=readTime(end);
                const bool offsetRange=tempo_&&event.hasSource()&&event.placement.offset>0;
                if((event.hasSource()||replacement)&&(stop<p.time||stop-p.time!=p.duration||(!offsetRange&&stop==p.time)))
                    throw std::runtime_error("Wave Start, End and Length must describe the same positive range");
                if(offsetRange){
                    const auto [previousStart,previousEnd]=dm::waveDisplaySpan(event,*tempo_);
                    if((p.time==previousStart&&stop==previousEnd)||(previousStart==previousEnd&&p.duration==0))
                        p.duration=event.placement.duration;
                    else p.duration=tempo_->ticks(tempo_->seconds(stop)+
                        static_cast<double>(event.placement.offset)/referencePerSecond)-p.time;
                }
                p.volume=static_cast<std::int32_t>(readPerformance(fields_[attenuation],-9600,0,propertiesOnly_));
                p.pitch=static_cast<std::int32_t>(readPerformance(fields_[fineTune],-12000,12000,propertiesOnly_));
                std::uint32_t first=0,last=0;
                if(useLoop_.getToggleState()){
                    if(compactClock())for(const auto id:{loopStart,loopEnd,loopLength}){
                        if(fields_[id].getText()==fields_[id].getDescription())continue;
                        commitClockLoopSampleText(id);
                        break;
                    }
                    first=static_cast<std::uint32_t>(readLoop(loopStart));
                    last=static_cast<std::uint32_t>(readLoop(loopEnd));
                    const auto count=readLoop(loopLength);
                    if(last<=first||static_cast<std::int64_t>(last)-first+1!=count)
                        throw std::runtime_error("Wave loop needs at least two samples and matching Start, End and Length");
                }
                std::uint32_t mask=0;
                for(std::size_t i=0;i<variations_.size();++i)
                    if(variations_[i].isEnabled()&&variations_[i].getToggleState())mask|=std::uint32_t{1}<<i;
                if(mask==(event.variations&event.partVariations))mask=event.variations;
                std::optional<std::int32_t> logicalTime;
                if(!event.clockTime){
                    const auto logical=readTime(belongsTo);
                    if(logical<INT32_MIN||logical>INT32_MAX)throw std::runtime_error("Belongs To is outside the supported range");
                    logicalTime=static_cast<std::int32_t>(logical);
                    if(logical==event.logicalTime&&p.time!=event.placement.time){
                        if(p.time>INT32_MAX)throw std::runtime_error("Wave placement exceeds the Segment length limit");
                        logicalTime=dm::waveLogicalTimeAfterMove(event,*meter_,p.time);
                    }
                }
                if(replacement){
                    auto candidate=event;
                    candidate.placement=p;
                    candidate.loopStart=first;candidate.loopEnd=last;
                    desktop::validateWavePlacements(replacement->root(),{&candidate,1});
                }
                dm::placeWaveOnTimeline(root,at,p.time,p.duration);
                if(replacement)dm::assignWaveItemSource(root,at,replacement->root());
                dm::changeWaveItem(root,at,p,first,last,mask,
                    dm::WaveRandomization{static_cast<std::uint16_t>(readPerformance(fields_[volumeRange],0,UINT16_MAX,propertiesOnly_)),
                        static_cast<std::uint16_t>(readPerformance(fields_[pitchRange],0,UINT16_MAX,propertiesOnly_))},logicalTime);
                if(first||last)dm::setWaveItemDesignLoop(root,at,{first,last});
                else if(!replacement&&event.clockTime&&(event.loopStart||event.loopEnd))
                    dm::setWaveItemDesignLoop(root,at,{event.loopStart,event.loopEnd});
                else if((replacement||!event.clockTime||!event.designLoop)&&sourceInfo_&&sourceInfo_->loop)
                    dm::setWaveItemDesignLoop(root,at,*sourceInfo_->loop);
                dm::setWaveItemInvalidation(root,at,ignoreLoops_.getToggleState(),noInvalidate_.getToggleState());
                dm::setWaveItemStreaming(root,at,streamEvent_.getToggleState());
                if(validateEdit)validateEdit(root);
            }
        });
        if(edited&&!remove&&!replacement&&event.clockTime&&(event.loopStart||event.loopEnd)
            &&!useLoop_.getToggleState()&&rememberSessionLoopRange)rememberSessionLoopRange(event);
        if(remove&&edited&&partStructureChanged)partStructureChanged();
        refreshDocument();if(edited&&changed)changed();
    }catch(const std::exception& e){configure();if(failure)failure(e.what());}
}

bool WaveTrackEditor::hasNativeSurface() const {
    return (nativePlacement_ && nativePlacement_->attached());
}
bool WaveTrackEditor::hasNativeInputFocus() const {
    return (nativePlacement_ && nativePlacement_->hasInputFocus());
}

void WaveTrackEditor::setDirectEditorView(void* view) {
    if (view == directEditorView_) return;
    bindNativePlacement(view);
}

void* WaveTrackEditor::bindNativePlacement(void* host) {
    if (host != directEditorView_) {
        if (nativePlacement_) nativePlacement_->detach();
        directEditorView_ = host;
    }
    return host ? attachNativePlacement(host) : nullptr;
}

bool WaveTrackEditor::focusDirectEditor() {
    return directEditorView_ && nativePlacement_ && nativePlacement_->focus();
}

namespace {
std::array<std::string,4> waveItemTabLabels() {
    return {TRANS("Wave").toStdString(),TRANS("Loop").toStdString(),
        TRANS("Performance").toStdString(),TRANS("Variations").toStdString()};
}

std::array<desktop::sequence::Rect,4> waveItemTabBounds(desktop::sequence::Rect bounds,bool document) {
    const int depth=document?26:23;
    const int overlap=8+(document?1+depth/3:0);
    std::array widths{49,46,79,66};
    if(document){
        const auto captions=waveItemTabLabels();
        const int indent=1+depth/3;
        for(std::size_t i=0;i<widths.size();++i){
            const auto text=desktop::sequence::measureText(captions[i],desktop::sequence::Font::caption,depth*0.6f);
            widths[i]=std::clamp(static_cast<int>(std::ceil(text))+2*indent,2*depth,8*depth);
        }
    }
    const int total=std::accumulate(widths.begin(),widths.end(),overlap)
        - overlap*static_cast<int>(widths.size());
    const auto scale=std::min(1.0,bounds.width/static_cast<double>(total));
    std::array<desktop::sequence::Rect,4> tabs{};
    auto x = bounds.x;
    for (std::size_t i = 0; i < tabs.size(); ++i) {
        const auto preferred = static_cast<float>(std::max(overlap + 1, juce::roundToInt(widths[i] * scale)));
        const auto length = std::max(0.0f, std::min(preferred, bounds.right() - x));
        tabs[i] = {x, bounds.y, length, static_cast<float>(depth)};
        x += std::max(0.0f, length - overlap);
    }
    return tabs;
}
}

void WaveTrackEditor::selectPage(int page) {
    if(!juce::isPositiveAndBelow(page,static_cast<int>(pages_.size()))||page==selectedPage_)return;
    selectedPage_=page;
    if(nativePlacement_)nativePlacement_->refresh();
}

void* WaveTrackEditor::attachProperties(void* host) {
    return bindNativePlacement(host);
}

void* WaveTrackEditor::attachNativePlacement(void* host) {
    using Pane = desktop::NativeWaveItemProperties;
    if (!nativePlacement_) {
        const auto refresh = [this] { if (nativePlacement_) nativePlacement_->refresh(); };
        const auto control = [](Pane::Id id) { return const_cast<Control*>(static_cast<const Control*>(id)); };
        nativePlacement_ = std::make_unique<Pane>(waveItemTabLabels(), Pane::Actions{
            .layout = [this](int width, int height) { return nativePlacementContent(width, height); },
            .selectPage = [this](int page) { selectedPage_ = page; },
            .activate = [safe = Reference(this), control](auto id) {
                juce::MessageManager::callAsync([safe, button = static_cast<Button*>(control(id))] {
                    if (!safe) return;
                    button->click();
                    if (safe && safe->nativePlacement_) safe->nativePlacement_->refresh();
                });
            },
            .choose = [safe = Reference(this), control](auto id, int value) {
                static_cast<Choice*>(control(id))->setSelectedId(value, juce::sendNotificationSync);
                if (safe && safe->nativePlacement_) safe->nativePlacement_->refresh();
            },
            .slide = [control, refresh](auto id, double value, bool) {
                static_cast<PerformanceSlider*>(control(id))->setValue(value, juce::sendNotificationSync);
                refresh();
            },
            .resetSlider = [safe = Reference(this), control](auto id) {
                auto* slider = static_cast<PerformanceSlider*>(control(id));
                if (!slider->resetToDefault) return false;
                juce::MessageManager::callAsync([safe, slider] {
                    if (safe) if (const auto reset = slider->resetToDefault) reset();
                });
                return true;
            },
            .attachField = [this, control, refresh](auto id, void* owner, auto bounds, bool enabled) {
                auto* field = static_cast<Input*>(control(id));
                field->focusChanged = nativeInputFocusChanged;
                return field->attach(owner, bounds, enabled, [this, id](bool backwards) {
                    if (nativePlacement_) nativePlacement_->moveFocus(id, backwards);
                }, refresh);
            },
            .detachField = [control](auto id) { static_cast<Input*>(control(id))->detach(); },
            .focusField = [control](auto id) { return static_cast<Input*>(control(id))->focusInView(); }
        }, !propertiesOnly_);
        nativePlacement_->commandKey = [this](auto key) {
            if (!propertiesOnly_ && key.character == 0x1b) return false;
            return propertiesCommandKey && propertiesCommandKey(key);
        };
    }
    return nativePlacement_->attach(host);
}

void WaveTrackEditor::detachProperties() { bindNativePlacement(nullptr); }

void WaveTrackEditor::resizeEditor(int width, int height) {
    width_ = width;
    height_ = height;
    if (nativePlacement_) nativePlacement_->refresh();
    else resized();
}

desktop::NativeWaveItemProperties::Content WaveTrackEditor::nativePlacementContent(int width, int height) {
    width_ = width;
    height_ = height;
    resized();
    desktop::NativeWaveItemProperties::Content state;
    state.page = selectedPage_;
    state.showTabs = propertiesOnly_ || selected_ < values_.size() || multiplePart_.has_value();
    const auto* page = state.showTabs ? pages_[static_cast<std::size_t>(state.page)] : nullptr;
    if (page) state.pageBounds = page->getBounds();
    state.tabBounds = waveItemTabBounds(tabsBounds_, !propertiesOnly_);
    if (!propertiesOnly_) {
        if (page) {
            const auto bounds = page->getBounds();
            state.pageBounds = {bounds.x - 1, bounds.y - 1, bounds.width + 2, bounds.height + 2};
        }
        state.pageColour = 0xffd4d0c8;
        state.pageOutline = 0xff777777;
        state.tabOutline = 0x80000000;
        state.selectedTabOutline = 0x90000000;
        state.tabSeparator = {tabsBounds_.x, tabsBounds_.y + 25, tabsBounds_.width, 1};
        body_.append(state.controls, {0, 0}, true, true);
    }
    if (page) page->append(state.controls, {0, 0}, true, !propertiesOnly_);
    if (propertiesOnly_)
        for (auto* control : {&apply_, &revert_, &source_}) control->append(state.controls, {0, 0}, true, false);
    return state;
}

void WaveTrackEditor::resized(){
    const auto w = width_, height = height_;
    parts_.setBounds(6,4,std::max(90,w-250),24);
    addPart_.setBounds(w-238,4,94,24);removePart_.setBounds(w-138,4,132,24);
    const int partWidth=std::max(80,(w-136)/3);
    for(std::size_t i=0;i<partFields_.size();++i){
        const int x=6+static_cast<int>(i)*(partWidth+4);
        partLabels_[i].setBounds(x,32,partWidth,20);partFields_[i].setBounds(x,54,partWidth,24);
    }
    applyPart_.setBounds(w-106,54,100,24);
    lockLabel_.setBounds(6,80,partWidth,20);variationLock_.setBounds(6,100,partWidth,24);
    modeLabel_.setBounds(10+partWidth,80,partWidth,20);variationMode_.setBounds(10+partWidth,100,partWidth,24);
    const auto togglesX=14+partWidth*2;
    persistVariations_.setBounds(togglesX,76,std::max(110,w-togglesX-6),24);
    syncVariations_.setBounds(togglesX,100,std::max(110,w-togglesX-6),24);
    items_.setBounds(6,128,std::max(100,w-116),24);source_.setBounds(w-104,128,98,24);
    sources_.setBounds(6,156,std::max(100,w-170),24);insert_.setBounds(w-158,156,152,24);
    apply_.setBounds(6,184,150,24);revert_.setBounds(162,184,140,24);remove_.setBounds(308,184,120,24);
    const auto noticeTop = height - 44;
    notice_.setBounds(6, noticeTop, w - 12, 42);
    if(propertiesOnly_){
        apply_.setBounds(6,height-30,112,24);
        revert_.setBounds(124,height-30,112,24);
        source_.setBounds(w-104,height-30,98,24);
    }
    const auto tabsHeight = propertiesOnly_ ? height - (multiplePart_ ? 10 : 40) : std::max(0, noticeTop - 218);
    const auto tabsTop = propertiesOnly_ ? 4 : 214;
    tabsBounds_ = {6, static_cast<float>(tabsTop), static_cast<float>(std::max(0, w - 12)),
        static_cast<float>(std::max(0, tabsHeight))};
    auto pageBounds = tabsBounds_;
    pageBounds.removeFromTop(propertiesOnly_ ? 23 : 26);
    pageBounds.removeFromLeft(1);
    pageBounds.removeFromRight(1);
    pageBounds.removeFromBottom(1);
    for (auto* page : pages_) page->setBounds(pageBounds);
    const int pageWidth = w - 14;
    if(propertiesOnly_){
        layoutFloatingPages(pageWidth);
        return;
    }
    const int timeWidth=std::clamp(pageWidth-235,120,288);
    const auto timeRow=[&](Field value,int y){
        labels_[value].setBounds(8,y,120,24);
        times_[value]->setBounds(128,y,timeWidth,24);
    };
    const int detailX=140+timeWidth;
    const int detailWidth=std::max(0,pageWidth-detailX-8);
    waveName_.setBounds(8,6,120,26);
    placementSource_.setBounds(128,6,std::max(0,pageWidth-136),26);
    waveTimeHeading_.setBounds(128,35,timeWidth,18);
    loopTimeHeading_.setBounds(128,35,timeWidth,18);
    for(std::size_t i=0;i<timeColumns.size();++i){
        const auto x=128+static_cast<int>(i)*timeWidth/4;
        waveTimeColumns_[i].setBounds(x,35,timeWidth/4,18);
        loopTimeColumns_[i].setBounds(x,35,timeWidth/4,18);
    }
    timeRow(start,55);timeRow(end,85);timeRow(length,115);timeRow(offset,145);
    endLock_.setBounds(detailX,85,94,24);
    lengthLock_.setBounds(detailX,115,112,24);
    sourceEnd_.setBounds(8,175,std::max(0,pageWidth-16),24);
    sourceLength_.setBounds(8,200,std::max(0,pageWidth-16),24);
    offsetSamples_.setBounds(detailX,145,detailWidth,24);
    useLoop_.setBounds(8,7,118,24);
    samplesHeading_.setBounds(detailX,35,100,18);
    for(const auto id:{loopStart,loopEnd,loopLength}){
        const auto i=static_cast<std::size_t>(id-loopStart);
        const int y=55+static_cast<int>(id-loopStart)*30;
        timeRow(id,y);
        const auto sampleWidth=std::min(100,detailWidth);
        if(sourceLoopSamples_[i].isVisible()){
            times_[id]->setBounds(128,y,timeWidth,18);
            Geometry sourceBounds{128, static_cast<float>(y + 17), static_cast<float>(timeWidth), 13};
            if(tempo_){
                for(std::size_t column=0;column<sourceLoopTimes_[i].size();++column){
                    const auto width=static_cast<int>(sourceBounds.width)/static_cast<int>(sourceLoopTimes_[i].size()-column);
                    sourceLoopTimes_[i][column].setBounds(sourceBounds.removeFromLeft(width));
                }
            }else sourceLoopTimes_[i][0].setBounds(sourceBounds);
            sourceLoopSamples_[i].setBounds(detailX,y+17,sampleWidth,13);
        }
        fields_[id].setBounds(detailX,y,sampleWidth,sourceLoopSamples_[i].isVisible()?18:24);
    }
    loopLengthLock_.setBounds(128,148,145,24);
    const int column=std::max(0,(pageWidth-24)/2);
    const std::array performanceFields{attenuation,fineTune,volumeRange,pitchRange,belongsTo};
    for(std::size_t i=0;i<performanceFields.size();++i){
        const int x=8+static_cast<int>(i%2)*(column+8),y=6+static_cast<int>(i/2)*42;
        labels_[performanceFields[i]].setBounds(x,y,column,18);
        if(performanceFields[i]==belongsTo)times_[belongsTo]->setBounds(x,y+18,column,23);
        else fields_[performanceFields[i]].setBounds(x,y+18,column,23);
    }
    ignoreLoops_.setBounds(column+16,90,column,24);
    noInvalidate_.setBounds(8,137,column,24);
    streamEvent_.setBounds(column+16,137,column,24);
    const int variationWidth=std::max(0,(pageWidth-16)/8);
    for(std::size_t i=0;i<variations_.size();++i)
        variations_[i].setBounds(8+static_cast<int>(i%8)*variationWidth,8+static_cast<int>(i/8)*28,variationWidth,26);
}

void WaveTrackEditor::layoutFloatingPages(int pageWidth){
    constexpr int timeX=63,timeWidth=202,columnWidth=timeWidth/4,samplesX=304;
    waveTimeHeading_.setBounds(timeX,25,timeWidth,15);
    loopTimeHeading_.setBounds(timeX,29,timeWidth,18);
    waveName_.setBounds(7,5,53,20);
    placementSource_.setBounds(timeX,5,pageWidth-timeX-9,19);
    for(std::size_t i=0;i<timeColumns.size();++i){
        const auto x=timeX+static_cast<int>(i)*columnWidth;
        waveTimeColumns_[i].setBounds(x,25,columnWidth,15);
        loopTimeColumns_[i].setBounds(x,29,columnWidth,18);
        compactSourceEnd_[i].setBounds(x,77,columnWidth,15);
        compactSourceLength_[i].setBounds(x,113,columnWidth,15);
    }
    constexpr std::array rows{41,60,96,132};
    for(std::size_t i=0;i<rows.size();++i){
        labels_[i].setBounds(7,rows[i],55,19);
        times_[i]->setBounds(timeX,rows[i],timeWidth,18);
    }
    endLock_.setBounds(272,59,22,20);
    lengthLock_.setBounds(272,95,22,20);
    waveSamplesDivider_.setBounds(samplesX-7,25,2,125);
    waveSamplesHeading_.setBounds(samplesX,25,70,15);
    lengthSamples_.setBounds(samplesX,96,70,18);
    offsetSamples_.setBounds(samplesX,132,70,18);
    sourceEnd_.setBounds(timeX,77,pageWidth-timeX-7,17);
    sourceLength_.setBounds(7,114,pageWidth-14,16);
    sourceEndCaption_.setBounds(16,77,45,15);
    sourceLengthCaption_.setBounds(16,113,45,15);
    sourceSamples_.setBounds(samplesX,113,70,15);
    useLoop_.setBounds(7,5,100,20);
    constexpr int loopTimeX=57,loopTimeWidth=211,loopSamplesX=309,loopSampleWidth=67;
    samplesHeading_.setBounds(loopSamplesX+7,29,62,18);
    loopSamplesDivider_.setBounds(loopSamplesX-7,30,2,122);
    for(std::size_t col=0;col<timeColumns.size();++col)
        loopTimeColumns_[col].setBounds(loopTimeX+static_cast<int>(col)*loopTimeWidth/4,29,loopTimeWidth/4,18);
    for(const auto id:{loopStart,loopEnd,loopLength}){
        const auto i=static_cast<std::size_t>(id-loopStart);
        const auto y=47+static_cast<int>(i)*36;
        labels_[id].setBounds(7,y,55,19);
        if(id==loopEnd)labels_[id].setText("End",juce::dontSendNotification);
        times_[id]->setBounds(loopTimeX,y,loopTimeWidth,18);
        fields_[id].setBounds(loopSamplesX,y,loopSampleWidth-13,18);
        increaseLoopSamples_[i].setBounds(loopSamplesX+loopSampleWidth-13,y,13,9);
        decreaseLoopSamples_[i].setBounds(loopSamplesX+loopSampleWidth-13,y+9,13,9);
        for(std::size_t col=0;col<timeColumns.size();++col)
            sourceLoopTimes_[i][col].setBounds(loopTimeX+static_cast<int>(col)*loopTimeWidth/4,y+18,loopTimeWidth/4,14);
        sourceLoopSamples_[i].setBounds(loopSamplesX,y+18,loopSampleWidth,14);
    }
    loopLengthLock_.setBounds(274,118,22,20);
    constexpr std::array performanceFields{attenuation,volumeRange,fineTune,pitchRange};
    const std::array labels{"Attenuation","Range","Fine Tune","Range"};
    const std::array units{&volumeUnit_,&volumeRangeUnit_,&pitchUnit_,&pitchRangeUnit_};
    for(std::size_t i=0;i<performanceFields.size();++i){
        const auto id=performanceFields[i];
        const auto y=5+static_cast<int>(i)*21;
        labels_[id].setText(labels[i],juce::dontSendNotification);
        labels_[id].setBounds(12,y,71,18);
        performanceSliders_[i].setBounds(83,y,164,18);
        fields_[id].setBounds(265,y,44,18);
        increasePerformance_[i].setBounds(309,y,14,9);
        decreasePerformance_[i].setBounds(309,y+9,14,9);
        units[i]->setBounds(327,y,48,18);
    }
    noInvalidate_.setBounds(13,96,96,19);
    ignoreLoops_.setBounds(108,96,223,19);
    labels_[belongsTo].setBounds(12,137,71,18);
    belongsBar_.setBounds(82,119,46,17);
    belongsBeat_.setBounds(131,119,46,17);
    times_[belongsTo]->setBounds(82,137,98,18);
    streamEvent_.setBounds(13,157,205,18);
    variationName_.setBounds(20,12,134,19);
    variationCaption_.setBounds(160,12,pageWidth-162,19);
    constexpr int cell=38;
    for(std::size_t i=0;i<variations_.size();++i)
        variations_[i].setBounds(17+static_cast<int>(i%8)*cell,59+static_cast<int>(i/8)*24,cell,19);
}

WaveTrackProperties::WaveTrackProperties(std::shared_ptr<producer::project::Document> source, dm::WavePartAddress address)
    : DocumentEditor(std::move(source)), address_(address),
      pane_({TRANS("Track Group Assignment").toStdString(), TRANS("Flags").toStdString(),
          TRANS("Wave Track").toStdString(), TRANS("Wave Part").toStdString()}, {
          .edit = [this](Field field, const auto& text, int delta) { edit(field, text, delta); },
          .choose = [this](Choice choice, int id) { choose(choice, id); },
          .gain = [this](bool part, auto value) { gain(part, value); },
          .toggle = [this](bool sync, bool checked) { toggle(sync, checked); },
          .focusChanged = [this] { if (nativeInputFocusChanged) nativeInputFocusChanged(); },
          .close = [this] { if (closeRequested) closeRequested(); },
          .key = [this](auto key) { return commandKey && commandKey(key); }}) {}

void WaveTrackProperties::selectPart(dm::WavePartAddress address) {
    if (address_ == address) return;
    address_ = address;
    refreshDocument();
}

bool WaveTrackProperties::snapshotChoices(const juce::File& file) const {
    return file.getParentDirectory().createDirectory() && pane_.snapshotChoices(file.getFullPathName().toRawUTF8());
}

void WaveTrackProperties::commit(const std::string& label, const std::function<void(producer::formats::Chunk&)>& edit) {
    try {
        const bool edited = document->apply(label, edit);
        refreshDocument();
        if (edited && changed) changed();
    } catch (const std::exception& e) {
        refreshDocument();
        if (failure) failure(e.what());
    }
}

void WaveTrackProperties::editPart(const std::string& label, const std::function<void(dm::WavePart&)>& edit) {
    commit(label, [&](auto& root) {
        auto parts = dm::inspectWaveParts(root);
        const auto part = std::ranges::find(parts, address_, &dm::WavePart::address);
        if (part == parts.end()) return;
        edit(*part);
        dm::changeWavePart(root, address_, part->settings, part->variation);
    });
}

void WaveTrackProperties::edit(Field field, const std::string& text, int delta) {
    try {
        switch (field) {
            case Field::partName:
                commit("Wave Part Name", [&](auto& root) { dm::setWavePartName(root, address_, text); });
                break;
            case Field::channel: {
                const auto value = whole(juce::String(text), 1, 0xfffffffcu) + delta;
                if (value < 1 || value > 0xfffffffcu) { refreshDocument(); break; }
                editPart("Wave Part PChannel", [&](auto& part) { part.settings.pchannel = static_cast<std::uint32_t>(value - 1); });
                break;
            }
            case Field::channelName: {
                const auto parts = dm::inspectWaveParts(document->root());
                const auto part = std::ranges::find(parts, address_, &dm::WavePart::address);
                if (renamePChannel && part != parts.end()) renamePChannel(part->settings.pchannel, juce::String(text));
                refreshDocument();
                break;
            }
            case Field::partGain:
            case Field::trackGain: {
                const auto value = readPerformanceText(juce::String(text), -9600, 0);
                gain(field == Field::partGain, static_cast<std::int32_t>(std::clamp<std::int64_t>(value + 10 * delta, -9600, 0)));
                break;
            }
        }
    } catch (const std::exception& e) {
        refreshDocument();
        if (failure) failure(e.what());
    }
}

void WaveTrackProperties::choose(Choice choice, int id) {
    switch (choice) {
        case Choice::group:
            if (id >= 1 && id <= 32)
                commit("Wave Track Group", [&](auto& root) { dm::setTrackGroups(root, address_.track, std::uint32_t{1} << (id - 1)); });
            break;
        case Choice::order:
            if (id >= 1 && id <= 5)
                editPart("Wave Part Play Order", [id](auto& part) { part.variation.mode = static_cast<std::uint32_t>(id - 1); });
            break;
        case Choice::lock:
            if (id >= 1 && id <= 256)
                editPart("Wave Part Lock ID", [id](auto& part) { part.variation.lock = static_cast<std::uint32_t>(id - 1); });
            break;
    }
}

void WaveTrackProperties::gain(bool part, std::int32_t value) {
    if (part)
        editPart("Wave Part Attenuation", [value](auto& wave) { wave.settings.volume = value; });
    else
        commit("Wave Track Attenuation", [&](auto& root) { dm::setWaveTrackAttenuation(root, address_.track, value); });
}

void WaveTrackProperties::toggle(bool sync, bool checked) {
    if (sync)
        commit("Lock Wave Variations", [&](auto& root) { dm::setWaveTrackSyncVariations(root, address_.track, checked); });
    else
        commit("Reset Wave Variation Order", [&](auto& root) { dm::setWaveTrackPersistControl(root, address_.track, !checked); });
}

void WaveTrackProperties::refreshDocument() {
    desktop::NativeWaveTrackProperties::State state;
    const auto parts = dm::inspectWaveParts(document->root());
    const auto part = std::ranges::find(parts, address_, &dm::WavePart::address);
    const auto& tracks = document->segment().tracks;
    const auto track = std::ranges::find(tracks, address_.track, &dm::TrackInfo::index);
    if (part == parts.end() || track == tracks.end() || track->classId != dm::waveTrackClass) {
        pane_.update(std::move(state));
        return;
    }
    state.available = true;
    state.channelNameEditable = static_cast<bool>(renamePChannel);
    state.sync = (part->trackFlags & dm::waveTrackSyncVariations) != 0;
    state.reset = (part->trackFlags & dm::waveTrackPersistControl) == 0;
    state.partGain = part->settings.volume;
    state.trackGain = dm::waveTrackAttenuation(document->root(), address_.track);
    state.text = {part->name.empty() ? "Wave" : part->name, std::to_string(std::uint64_t(part->settings.pchannel) + 1),
        pchannelName ? pchannelName(part->settings.pchannel).toStdString() : std::string{},
        performanceText(state.partGain, state.partGain % 10 ? 2 : 1).toStdString(),
        performanceText(state.trackGain, state.trackGain % 10 ? 2 : 1).toStdString()};

    auto& [groups, orders, locks] = state.options;
    for (int i = 1; i <= 32; ++i) groups.push_back({i, std::to_string(i)});
    orders = {{2, TRANS("in random order").toStdString()}, {1, TRANS("in order from first").toStdString()},
        {3, TRANS("in order from random").toStdString()}, {4, TRANS("with no repeats").toStdString()},
        {5, TRANS("by shuffling").toStdString()}};
    constexpr int unknownMode = 6;
    const auto knownMode = part->variation.mode <= 4;
    const auto mode = knownMode ? static_cast<int>(part->variation.mode) + 1 : unknownMode;
    if (!knownMode) orders.push_back({unknownMode, "Unknown (" + std::to_string(part->variation.mode) + ")"});
    std::set<unsigned> usedLocks;
    for (const auto& other : parts)
        if (other.variation.lock > 0 && other.variation.lock <= 255) usedLocks.insert(other.variation.lock);
    unsigned unused = 1;
    while (usedLocks.contains(unused)) ++unused;
    if (unused <= 255) usedLocks.insert(unused);
    locks.push_back({1, TRANS("<None>").toStdString()});
    for (const auto id : usedLocks)
        locks.push_back({static_cast<int>(id) + 1, std::to_string(id) + (id == unused ? " - create" : "")});
    const bool knownLock = part->variation.lock <= 255;
    state.selected = {std::has_single_bit(track->groups) ? std::countr_zero(track->groups) + 1 : 0,
        mode, knownLock ? static_cast<int>(part->variation.lock) + 1 : 0};
    if (!knownLock) state.unknownLock = std::to_string(part->variation.lock);
    const auto flags = dm::trackFlags(document->root(), address_.track);
    constexpr std::array<std::uint32_t, 5> playbackBits{
        dm::trackPlayEnabled, dm::trackControlEnabled, dm::trackNotificationEnabled, 0x40u, 0u};
    for (std::size_t i = 0; i < playbackBits.size(); ++i) state.playback[i] = (flags & playbackBits[i]) != 0;
    pane_.update(std::move(state));
}
