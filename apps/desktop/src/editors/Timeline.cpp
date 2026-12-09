#include "Timeline.h"
#include "../appearance/NativeSequenceToolbar.h"
#include "../appearance/KeyStroke.h"
#include "ProjectTreeDrag.h"
#include <producer/formats/audio_path.h>
#include <producer/formats/style.h>
#include "BandInstruments.h"
#include "PatternPartDisplayWindow.h"
#include "PatternRepeats.h"
#include "PatternRoll.h"
#include "SegmentCreation.h"
#include "../appearance/DrumKeyNames.h"
#include "../appearance/NativeIconAssets.h"
#include "../appearance/PianoRollPaint.h"
#include "../sequence/IntegerGeometry.h"
#include "PChannelListWindow.h"
#include "MuteRemapWindow.h"
#include "SequenceControllerWindow.h"
#include "SequenceArticulationWindow.h"
#include "SequenceNoteExpressionWindow.h"
#include "SequencePartWindow.h"
#include "../appearance/AppKitControlButtons.h"
#include "../appearance/AppKitHorizontalScrollbar.h"
#include "TimelineScrollBar.h"
#include "TimelineControlState.h"
#include "TimelineDisclosureButton.h"
#include "../appearance/AppKitProjectTreeDockControl.h"
#include "../appearance/AppKitZoomButtons.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/PartControlPaint.h"
#include "../appearance/ClassicContextMenu.h"
#include "../appearance/ClassicMessageWindow.h"
#include "../appearance/PropertyFrame.h"
#include "../appearance/TextChoiceContent.h"
#include "../sequence/SequenceView.h"
#include "../sequence/SequenceScene.h"
#include "../sequence/SequenceRegion.h"
#include "../appearance/NativeApplicationCommands.h"
#include "../appearance/ViewportWheel.h"
#include <mach/mach_time.h>
#include <cstdio>
#include <cstdlib>
#include <producer/formats/wave_track.h>
#include <producer/project/references.h>
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <concepts>
#include <limits>
#include <map>
#include <numeric>
#include <ranges>
#include <set>
#include <span>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

namespace dm=producer::formats::directmusic;
namespace music=producer::music;
using Tick=music::Tick;
namespace {
using desktop::sequence::IntPoint;
using desktop::sequence::IntRect;
namespace sequence=desktop::sequence;
using desktop::sequence::roundedBounds;
using desktop::sequence::roundedPoint;
using Cursor = desktop::AppKitEditorPointer::Cursor;

constexpr int defaultTrackHeaderWidth=86,pitchRail=PatternRoll::timelinePitchRailWidth;
constexpr int muteHeight=12,paramHeight=46,ccHeight=82,ccSummaryHeight=22;
constexpr int minimumControllerLaneHeight=ccSummaryHeight,maximumControllerLaneHeight=4096;
constexpr int trackSelectorWidth=8;
constexpr int trackHeaderLeft=trackSelectorWidth+desktop::timelineRuleWidth;
using desktop::timelineGridColour;
using desktop::timelineRuleWidth;
constexpr int stripCaptionHeight=16;
IntRect stripCaptionBounds(IntRect bounds,int rowTop) {
    return bounds.withY(rowTop).withHeight(stripCaptionHeight);
}
constexpr std::uint32_t stripCaptionColour=0xffe1e1ff;
constexpr int collapsedPartHeaderHeight=22;
using dm::echoParameterMaximum;
constexpr int defaultKeyHeight=11,defaultVisibleKeys=15,pianoStripHeight=defaultVisibleKeys*defaultKeyHeight;
constexpr int minimumPianoStripHeight=3*pitchRail;
constexpr std::size_t muteVisibleRows=4;
constexpr int muteChannelColumnWidth=18;
constexpr std::uint32_t pchannelLimit=0xfffffffcu;


using PatternPartChoice = desktop::PatternPartDisplayWindow::Choice;

class TimelineZoomProfile {
public:
    explicit TimelineZoomProfile(const char* direction)
        : direction_(direction), begin_(enabled() ? mach_absolute_time() : 0) {}
    ~TimelineZoomProfile() {
        if (begin_ == 0) return;
        std::fprintf(stderr, "Timeline zoom %s begin=%llu end=%llu\n", direction_,
            static_cast<unsigned long long>(begin_), static_cast<unsigned long long>(mach_absolute_time()));
    }

private:
    static bool enabled() { return std::getenv("PRODUCER_NATIVE_SEQUENCE_PROFILE") != nullptr; }
    const char* direction_;
    std::uint64_t begin_;
};


using PatternPartDisplayDialog = desktop::PatternPartDisplayWindow;


constexpr int instrumentHeight=pitchRail,bandActionsWidth=19;
constexpr int expandedPianoHeaderHeight=pitchRail+timelineRuleWidth/2;
constexpr int sequenceToggleWidth=17,sequenceToggleHeight=16,sequenceToggleRightInset=5;
constexpr int eventTrackHeight=22,markerLaneHeight=eventTrackHeight/2;
constexpr int waveHeaderHeight=22,waveVariationCell=16,waveVariationRow=16;
constexpr int defaultWaveLayerHeight=40,minimumWaveLayerHeight=7,maximumWaveLayerHeight=400;
constexpr int waveVariationHeight=2*waveVariationRow;
constexpr int waveVariationToggleWidth=6;
constexpr std::uint32_t musicWaveVisibleRows=2,clockWaveVisibleRows=4;
constexpr int rulerRowHeight=16,rulerHeight=2*rulerRowHeight;
constexpr int scrollHeight=desktop::classicScrollbarThickness;
constexpr int timingTrackHeight=22;
constexpr int bandTrackHeight=22;
constexpr double horizontalArrowStep=22.0;
constexpr std::uint32_t timingContextColour=0xff999999;
constexpr std::uint32_t selectedEventColour=0xffcc222c,eventColour=0xff0b09ff;
constexpr std::uint32_t tempoTrackClass=0xd2ac2885;
bool editableTrackRange(std::uint32_t type) {
    return type==dm::sequenceTrackClass||type==tempoTrackClass||type==dm::meterTrackClass||
        type==dm::markerTrackClass||type==dm::chordTrackClass;
}
struct TrackRangeSelection {
    std::size_t track;
    std::uint32_t type;
    std::vector<std::size_t> indices;
};
std::vector<const dm::TrackInfo*> orderedSelectedTracks(const dm::SegmentView& view,
    const std::set<std::size_t>& selected) {
    std::vector<const dm::TrackInfo*> result;
    for(const auto& track:view.tracks)
        if(selected.contains(track.index))result.push_back(&track);
    // Clipboard pairing is within each type, in the same group and track order as the Timeline.
    std::ranges::sort(result,{},[](const dm::TrackInfo* track){
        return std::pair{std::countr_zero(track->groups),track->index};
    });
    return result;
}
std::vector<TrackRangeSelection> selectedTrackEvents(const dm::SegmentView& view,const std::set<std::size_t>& tracks,
    Tick begin,Tick end) {
    std::vector<TrackRangeSelection> result;
    const auto within=[&](Tick time){return begin<=time&&time<end;};
    for(const auto* selected:orderedSelectedTracks(view,tracks)){
        const auto& track=*selected;
        TrackRangeSelection strip{track.index,track.classId,{}};
        switch(track.classId){
            case dm::sequenceTrackClass: {
                const bool notes=std::ranges::any_of(view.notes,[&](const auto& ref){
                    return ref.track==track.index&&within(ref.note.time);
                });
                const bool curves=std::ranges::any_of(view.curves,[&](const auto& ref){
                    return ref.track==track.index&&within(ref.curve.time);
                });
                if(notes||curves)result.push_back(std::move(strip));
                continue;
            }
            case tempoTrackClass:
                for(const auto& ref:view.tempoEvents)
                    if(ref.track==track.index&&within(ref.tempo.time))strip.indices.push_back(ref.index);
                break;
            case dm::meterTrackClass:
                for(const auto& ref:view.meterEvents)
                    if(ref.track==track.index&&within(ref.meter.time))strip.indices.push_back(ref.index);
                break;
            case dm::markerTrackClass: {
                const auto marker=std::ranges::find(view.markers,track.index,&dm::MarkerTrack::index);
                if(marker!=view.markers.end()&&marker->issue.empty()){
                    for(std::size_t i=0;i<marker->events.size();++i)
                        if(within(marker->events[i].time))strip.indices.push_back(i);
                    result.push_back(std::move(strip));
                }
                continue;
            }
            case dm::chordTrackClass: {
                const auto chords=std::ranges::find(view.chords,track.index,&dm::ChordTrack::index);
                if(chords!=view.chords.end())
                    for(std::size_t i=0;i<chords->events.size();++i)
                        if(within(chords->events[i].time))strip.indices.push_back(i);
                break;
            }
            default:break;
        }
        if(!strip.indices.empty())result.push_back(std::move(strip));
    }
    return result;
}
void removeTrackEvents(producer::formats::Chunk& root,const std::vector<TrackRangeSelection>& selection,Tick begin,Tick end) {
    for(const auto& strip:selection){
        if(strip.type==dm::sequenceTrackClass){
            dm::deleteSequenceRange(root,strip.track,begin,end);
            continue;
        }
        auto indices=strip.indices;
        std::ranges::sort(indices,std::greater<>{});
        for(const auto index:indices){
            if(strip.type==tempoTrackClass)dm::deleteTempoEvent(root,strip.track,index);
            else if(strip.type==dm::meterTrackClass)dm::deleteMeterEvent(root,strip.track,index);
            else if(strip.type==dm::chordTrackClass)dm::deleteChordEvent(root,strip.track,index);
            else dm::deleteMarkerEvent(root,strip.track,index);
        }
    }
}
CopiedTrackRange copyTrackEvents(const producer::formats::Chunk& root,const dm::SegmentView& view,
    const std::vector<TrackRangeSelection>& selection,Tick begin,Tick end) {
    CopiedTrackRange copy{end-begin,{}};
    for(const auto& strip:selection){
        if(strip.type==dm::sequenceTrackClass){
            copy.strips.push_back({strip.type,dm::copySequenceRange(root,strip.track,begin,end)});
        }else if(strip.type==dm::chordTrackClass){
            copy.strips.push_back({strip.type,dm::copyChordRange(root,strip.track,begin,end)});
        }else if(strip.type==tempoTrackClass){
            std::vector<music::Tempo> events;
            for(const auto& ref:view.tempoEvents)if(ref.track==strip.track&&ref.tempo.time>=begin&&ref.tempo.time<end)
                events.push_back({ref.tempo.time-begin,ref.tempo.bpm});
            copy.strips.push_back({strip.type,std::move(events)});
        }else if(strip.type==dm::meterTrackClass){
            std::vector<music::Meter> events;
            for(const auto& ref:view.meterEvents)if(ref.track==strip.track&&ref.meter.time>=begin&&ref.meter.time<end){
                auto value=ref.meter;
                value.time-=begin;
                events.push_back(value);
            }
            copy.strips.push_back({strip.type,std::move(events)});
        }else{
            std::vector<dm::MarkerEvent> events;
            const auto marker=std::ranges::find(view.markers,strip.track,&dm::MarkerTrack::index);
            for(const auto index:strip.indices){
                auto value=marker->events[index];
                value.time-=begin;
                events.push_back(value);
            }
            copy.strips.push_back({strip.type,std::move(events)});
        }
    }
    return copy;
}
struct TrackRangeDestination {
    const CopiedTrackRange::Strip* source;
    std::size_t track;
};
bool trackRangeFits(const dm::SegmentView& view,const CopiedTrackRange& copy,Tick cursor) {
    return cursor>=0&&cursor<view.length&&copy.length<=view.length-cursor;
}
std::vector<TrackRangeDestination> trackRangeDestinations(const dm::SegmentView& view,const CopiedTrackRange& copy,
    const std::set<std::size_t>& selected,const dm::MarkerTrack* focusedMarker,Tick cursor) {
    std::vector<TrackRangeDestination> result;
    if(!trackRangeFits(view,copy,cursor))return result;
    if(selected.empty()&&focusedMarker&&focusedMarker->issue.empty()){
        const auto first=std::ranges::find(copy.strips,dm::markerTrackClass,&CopiedTrackRange::Strip::type);
        if(first!=copy.strips.end())result.push_back({&*first,focusedMarker->index});
        return result;
    }
    std::map<std::uint32_t,std::size_t> next;
    for(const auto* destination:orderedSelectedTracks(view,selected)){
        const auto& track=*destination;
        if(track.classId==dm::markerTrackClass){
            const auto marker=std::ranges::find(view.markers,track.index,&dm::MarkerTrack::index);
            if(marker==view.markers.end()||!marker->issue.empty())continue;
        }
        auto skip=next[track.classId]++;
        for(const auto& strip:copy.strips)if(strip.type==track.classId){
            if(skip==0){result.push_back({&strip,track.index});break;}
            --skip;
        }
    }
    return result;
}
PastedTrackRange pasteTrackEvents(producer::formats::Chunk& root,const dm::SegmentView& view,const CopiedTrackRange& copy,
    const std::vector<TrackRangeDestination>& destinations,Tick at,bool overwrite) {
    if(overwrite){
        std::set<std::size_t> tracks;
        for(const auto& target:destinations)
            if(target.source->type!=dm::markerTrackClass)tracks.insert(target.track);
        removeTrackEvents(root,selectedTrackEvents(view,tracks,at,at+copy.length),at,at+copy.length);
    }
    PastedTrackRange pasted;
    for(const auto& target:destinations){
        const auto track=target.track;
        const auto& events=target.source->events;
        if(const auto* sequence=std::get_if<dm::SequenceClipboard>(&events)){
            // A single Part identifies the destination channel. A whole multi-Part track keeps its channels.
            const auto parts=dm::inspectSequenceParts(root,view);
            std::optional<std::uint32_t> channel;
            if(std::ranges::count(parts,track,&dm::SequencePart::track)==1)
                channel=std::ranges::find(parts,track,&dm::SequencePart::track)->channel;
            auto selected=dm::pasteSequence(root,track,*sequence,at,false,channel);
            if(!selected.notes.empty())pasted.notes.emplace(track,std::move(selected.notes));
        }else if(const auto* tempos=std::get_if<std::vector<music::Tempo>>(&events)){
            for(auto event:*tempos){
                event.time+=at;
                if(overwrite||std::ranges::none_of(view.tempoEvents,[&](const auto& ref){
                    return ref.track==track&&ref.tempo.time==event.time;
                }))dm::setTempoEvent(root,track,{},event);
            }
        }else if(const auto* meters=std::get_if<std::vector<music::Meter>>(&events)){
            for(auto event:*meters){
                event.time+=at;
                if(overwrite||std::ranges::none_of(view.meterEvents,[&](const auto& ref){
                    return ref.track==track&&ref.meter.time==event.time;
                }))dm::setMeterEvent(root,track,{},event);
            }
        }else if(const auto* markers=std::get_if<std::vector<dm::MarkerEvent>>(&events)){
            const auto halfGrid=dm::trackMeter(view,track).gridLength(at)/2;
            auto selected=dm::pasteMarkerRange(root,track,*markers,at,copy.length,halfGrid,overwrite);
            if(!selected.empty())pasted.markers.emplace(track,std::move(selected));
        }
    }
    // A Chord's measure and beat are derived from the resulting map, including pasted TimeSig events.
    for(const auto& target:destinations)
        if(const auto* chords=std::get_if<dm::ChordRangeClipboard>(&target.source->events))
            dm::pasteChordRange(root,target.track,*chords,at,at+copy.length);
    return pasted;
}
bool trackRangeEventSelected(const std::map<std::size_t,std::vector<std::size_t>>& selected,
    std::size_t track,std::size_t index) {
    const auto found=selected.find(track);
    return found!=selected.end()&&std::ranges::find(found->second,index)!=found->second.end();
}
constexpr int keyHeights[]{7,8,9,10,11,12,14,16,19,22,26,30};
// Defaults and limits correspond to 96 pt per measure, ten steps out and fourteen in.
constexpr double minimumZoom=0.0033554432*Timeline::ticksPerZoomPoint;
constexpr double maximumZoom=0.7105427357601007*Timeline::ticksPerZoomPoint;
struct SnapChoice {int id;const char* label;Tick interval;int shortcut=0;};
constexpr SnapChoice snapChoices[]{
    {1,"None",0,'E'},{2,"Grid",-1,'G'},{8,"Beat",-2,'T'},{9,"Barline",-3,'B'},
    {3,"1/4",768},{4,"1/8",384},{5,"1/16",192},{6,"1/32",96},{7,"1/8T",256}
};


std::optional<music::Pulse> snapPulse(Tick interval) {
    switch(interval){
        case -1:return music::Pulse::grid;
        case -2:return music::Pulse::beat;
        case -3:return music::Pulse::measure;
        default:return {};
    }
}
Tick snapPosition(const music::MeterMap& map,Tick time,Tick interval) {
    if(const auto pulse=snapPulse(interval))return map.boundaryAtOrBefore(time,*pulse);
    return music::snapTime(time,interval);
}
struct TimedStrip {std::uint32_t type;Timeline::Selection kind;const char* name;};
bool isCompactEventStrip(std::uint32_t type) {
    return type==dm::commandTrackClass||type==dm::lyricTrackClass||type==dm::markerTrackClass||
        type==dm::segmentTriggerClass;
}
bool hasPatternForChord(const dm::SegmentView& view,std::uint32_t groups){
    return std::ranges::any_of(view.tracks,[groups](const auto& track){
        return track.classId==dm::patternTrackClass&&(track.groups&groups)!=0;
    });
}
constexpr TimedStrip timedStrips[]{
    {dm::chordMapTrackClass,Timeline::Selection::chordMapRef,"Chordmap"},
    {dm::signpostTrackClass,Timeline::Selection::signpost,"Signposts"},
    {dm::chordTrackClass,Timeline::Selection::chord,"Chords"},
    {dm::segmentTriggerClass,Timeline::Selection::segmentRef,"Segment Trigger"},
    {dm::commandTrackClass,Timeline::Selection::command,"Grooves"},
    {dm::markerTrackClass,Timeline::Selection::marker,"Marker"},
    {dm::lyricTrackClass,Timeline::Selection::lyric,"Lyric"},
    {dm::scriptTrackClass,Timeline::Selection::scriptCall,"Script"},
    {dm::styleTrackClass,Timeline::Selection::styleRef,"Styles"}};
template<class V,class I>bool selectedContains(const V& v,I i){return std::find(v.begin(),v.end(),i)!=v.end();}
template<class V,class I>void toggle(V& v,I i){if(const auto at=std::find(v.begin(),v.end(),i);at!=v.end())v.erase(at);else v.push_back(i);}
bool isMuteRemap(const dm::MuteEvent& event){return event.target!=event.channel&&event.target!=music::mutedChannel;}
std::size_t muteEventAt(const dm::MuteTrack& track,std::uint32_t channel,Tick time){
    std::size_t index=SIZE_MAX;
    for(std::size_t i=0;i<track.events.size();++i){
        const auto& event=track.events[i];
        if(event.channel==channel&&event.time<=time&&(index==SIZE_MAX||track.events[index].time<event.time))index=i;
    }
    return index;
}
Tick nextBeat(const music::MeterMap& meter,Tick at){
    const auto begin=at-meter.position(at).tick;
    const auto end=begin+meter.beatLength(at);
    const auto next=std::upper_bound(meter.events().begin(),meter.events().end(),at,[](auto t,const auto& entry){return t<entry.time;});
    return next==meter.events().end()?end:std::min(end,next->time);
}
std::optional<std::size_t> commandInMeasure(const dm::CommandTrack& track,const music::MeterMap& meter,Tick at) {
    const auto begin=meter.measureStart(at);
    const auto end=meter.boundaryAtOrAfter(begin+1,music::Pulse::measure);
    std::optional<std::size_t> selected;
    for(std::size_t i=0;i<track.events.size();++i){
        const auto time=track.events[i].time;
        if(time<begin||time>=end)continue;
        if(!selected){selected=i;continue;}
        const auto current=track.events[*selected].time;
        if((time<=at&&(current>at||time>=current))||(time>at&&current>at&&time<current))selected=i;
    }
    return selected;
}
juce::String grooveLabel(const dm::CommandEvent& event) {
    juce::String label;
    if(event.command!=dm::StyleCommand::groove){
        const auto* name=dm::commandName(event.command);
        label=name?TRANS(name):TRANS("Type")+" "+juce::String(static_cast<unsigned>(event.command));
        if(event.command==dm::StyleCommand::end)label=juce::translate("Ending","End");
    }
    if(event.groove){
        if(label.isNotEmpty())label+=" ";
        if(const int halfRange=event.range/2;halfRange>0&&event.groove<=100&&event.range<=100){
            const auto low=std::max(1,event.groove-halfRange),high=std::min(100,event.groove+halfRange);
            label+="("+juce::String(low)+"-"+juce::String(high)+")";
        }else label+=juce::String(event.groove);
    }
    if(label.isEmpty())label=TRANS("None");
    constexpr const char* repeat[]{""," [Rep]"," [Seq]"," [Seq Rnd]"," [No Rep]"," [Shuffle]"};
    if(event.repeat<std::size(repeat))label+=repeat[event.repeat];
    return label;
}
const dm::ParamTrack* paramTrack(const dm::SegmentView& view,std::size_t index) {
    const auto found=std::lower_bound(view.parameters.begin(),view.parameters.end(),index,[](const auto& t,auto i){return t.index<i;});
    return found==view.parameters.end()||found->index!=index?nullptr:&*found;
}
juce::String groupLabel(std::uint32_t groups) {
    juce::StringArray labels;
    for(unsigned bit=0;bit<32;++bit)if(groups&(std::uint32_t{1}<<bit)){
        const auto first=bit;
        while(bit<31&&(groups&(std::uint32_t{1}<<(bit+1))))++bit;
        labels.add(first==bit?juce::String(first+1):juce::String(first+1)+"-"+juce::String(bit+1));
    }
    return labels.joinIntoString(", ");
}
const char* chordPitchName(unsigned pitch,bool useFlats) {
    constexpr const char* sharps[]{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    constexpr const char* flats[]{"C","Db","D","Eb","E","F","Gb","G","Ab","A","Bb","B"};
    return (useFlats?flats:sharps)[pitch%12];
}
int stripCaptionTextWidth(const juce::String& label) {
    const auto width = desktop::sequence::measureText(label.toRawUTF8(), desktop::sequence::Font::timingBold, 12);
    return static_cast<int>(std::ceil(width));
}
juce::String timelineDrumKeyLabel(int pitch) {
    juce::String name=desktop::drumKeyName(pitch);
    switch(pitch){
        case 58:name="Vibra-slap";break;
        case 65:name="Hi Timbale";break;
        case 67:name="Hi Agogo";break;
        default:break;
    }
    if(pitch%12!=0)return name;
    const auto octave="C"+juce::String(pitch/12);
    return name.isEmpty()?octave:octave+": "+name;
}
juce::String timelinePianoKeyLabel(int pitch,bool percussion,const desktop::BandDlsPatchDisplay& patch) {
    if(percussion)return timelineDrumKeyLabel(pitch);
    auto name=music::contains(patch.keys,static_cast<unsigned>(pitch))?patch.name:juce::String{};
    if(pitch%12==0)return "C"+juce::String(pitch/12)+(name.isNotEmpty()?": "+name:juce::String{});
    return name;
}
music::Controller controllerForChoice(int id) {
    const std::uint8_t data[]{7,10,11,64};
    if(id==5)return {3,0,0};
    if(id==6||id==7)return {static_cast<std::uint8_t>(id-1),0,0};
    if(id>=100&&id<=227)return {4,static_cast<std::uint8_t>(id-100),0};
    if(id>=1000&&id<1000+2*16384){
        const auto parameter=(id-1000)%16384;
        return {static_cast<std::uint8_t>(7+(id-1000)/16384),0,static_cast<std::uint16_t>((parameter/128)*256+parameter%128)};
    }
    return {4,data[std::clamp(id,1,4)-1],0};
}
int choiceForController(const music::Controller& controller) {
    if(controller.type==3)return 5;
    if(controller.type==5||controller.type==6)return controller.type+1;
    if(controller.type==7||controller.type==8)
        return 1000+(controller.type-7)*16384+(controller.parameter>>8)*128+(controller.parameter&127);
    if(controller.type!=4||controller.data>=128)return 0;
    switch(controller.data){
        case 7:return 1;
        case 10:return 2;
        case 11:return 3;
        case 64:return 4;
        default:return 100+controller.data;
    }
}
std::map<int,int> restoredControllerLaneHeights(std::span<const music::Controller> controllers,
                                               const std::map<int,int>& saved) {
    std::map<int,int> heights;
    for(const auto controller:controllers){
        const auto choice=choiceForController(controller);
        const auto height=saved.find(choice);
        if(height!=saved.end())
            heights.emplace(choice,std::clamp(height->second,minimumControllerLaneHeight,maximumControllerLaneHeight));
    }
    return heights;
}

}

juce::String Timeline::controllerName(music::Controller c,bool abbreviated) {
    switch(c.type){
        case 3:return abbreviated?"PB":TRANS("PBend");
        case 5:return TRANS("Mono AT");
        case 6:return TRANS("Poly AT");
        case 7:case 8:return juce::String(c.type==7?"RPN ":"NRPN ")+juce::String((c.parameter>>8)*128+(c.parameter&127));
        default:break;
    }
    switch(c.data){
        case 1:return abbreviated?"Mod":TRANS("1 Modulation");
        case 7:return abbreviated?"Vol":TRANS("7 Volume");
        case 10:return abbreviated?"Pan":TRANS("10 Pan");
        case 11:return abbreviated?"Expr":TRANS("11 Expression Controller");
        case 64:return abbreviated?"Sus":TRANS("64 Sustain");
        default:return "CC "+juce::String(c.data);
    }
}

using TimelineDropTarget = desktop::ProjectTreeDropTarget;

static IntPoint timelineDropPoint(const TimelineDropTarget::SourceDetails& details) {
    return {static_cast<int>(details.localPosition.x), static_cast<int>(details.localPosition.y)};
}

namespace {
constexpr char16_t escapeKey=u'\x1b', returnKey=u'\r', enterKey=u'\x03';
constexpr char16_t upKey=u'\uf700', downKey=u'\uf701', leftKey=u'\uf702', rightKey=u'\uf703';
constexpr char16_t f10Key=u'\uf70d', insertKey=u'\uf727', helpKey=u'\uf746';

bool isReturnKey(desktop::KeyStroke key) { return key.character==returnKey||key.character==enterKey; }
bool isInsertKey(desktop::KeyStroke key) { return key.character==insertKey||key.character==helpKey; }
bool isOptionReturn(desktop::KeyStroke key) { return isReturnKey(key)&&key.option&&!key.shift&&!key.control&&!key.command; }

desktop::sequence::Point screenPosition(IntPoint point) {
    return {static_cast<float>(point.x), static_cast<float>(point.y)};
}

}

#include "TimelineControlLayout.inc"

class Timeline::Canvas final :
    public TimelineDropTarget {
    JUCE_DECLARE_WEAK_REFERENCEABLE(Canvas)
    using Reference=juce::WeakReference<Canvas>;
    friend class Timeline::VerticalCanvas;
    using PartKey=std::pair<std::size_t,std::uint32_t>;
    using SequenceDisclosureButton=TimelineDisclosureButton;
    struct PointerInput {
        struct Modifiers {
            bool left, popup, shift, option, command, control;
            bool isLeftButtonDown() const { return left; }
            bool isPopupMenu() const { return popup; }
            bool isShiftDown() const { return shift; }
            bool isAltDown() const { return option; }
            bool isCommandDown() const { return command; }
            bool isCtrlDown() const { return control; }
            bool isAnyModifierKeyDown() const { return shift || option || command || control; }
        };


        PointerInput(desktop::AppKitEditorPointer::Event event, sequence::Point position)
            : PointerInput(position,roundedPoint({event.screen.x,event.screen.y}),
                roundedPoint({event.local.x-event.pressLocal.x,event.local.y-event.pressLocal.y}),
                {!event.rightButton,event.rightButton||event.control,event.shift,event.option,event.command,event.control},
                std::max(1,event.clicks),event.pressTravel>=4||event.pressSeconds>0.3) {
            if(dragged) clicks=1;
        }

        PointerInput(sequence::Point position,IntPoint screen,IntPoint offset,
                     Modifiers modifiers,int clicks,bool dragged)
            : position(position),x(juce::roundToInt(position.x)),y(juce::roundToInt(position.y)),mods(modifiers),
              screen(screen),offset(offset),clicks(clicks),dragged(dragged) {}

        IntPoint getPosition() const {return {x,y};}
        IntPoint getScreenPosition() const {return screen;}
        int getDistanceFromDragStartX() const {return offset.x;}
        int getDistanceFromDragStartY() const {return offset.y;}
        int getDistanceFromDragStart() const {return juce::roundToInt(offset.getDistanceFrom({}));}
        int getNumberOfClicks() const {return clicks;}
        bool mouseWasDraggedSinceMouseDown() const {return dragged;}
        bool mouseWasClicked() const {return !dragged;}

        sequence::Point position;
        int x,y;
        Modifiers mods;

    private:
        IntPoint screen,offset;
        int clicks;
        bool dragged;
    };

    TimelineControlState headerDivider;

    class TrackHeightDivider final :
        public TimelineControlState {
    public:
        TrackHeightDivider([[maybe_unused]] Canvas& owner,std::function<int()> readHeight,std::function<void(int)> changeHeight)
            :
              canvas(owner),
              readHeight(std::move(readHeight)),changeHeight(std::move(changeHeight)) {
        }
        void positionAt(int y,IntRect visibleTracks,bool expanded) {
            constexpr int margin=2;
            const IntRect bounds{trackSelectorWidth,y-margin,
                std::max(0,visibleTracks.getRight()-trackSelectorWidth),2*margin};
            const auto clipped=bounds.getIntersection(visibleTracks);
            setBounds(clipped.getX(),clipped.getY(),clipped.getWidth(),clipped.getHeight());
            setVisible(expanded&&!clipped.isEmpty());
        }

        void placeNativeInput(void* host,desktop::sequence::Rect frame,desktop::sequence::Rect clip) {
            const bool direct=host&&isVisible()&&!clip.empty();
            if(!direct){
                if(nativeInput&&nativeInput->nativeView())nativeInput->detach();
                return;
            }
            if(!nativeInput)nativeInput=std::make_unique<desktop::AppKitEditorPointer>("","",
                desktop::AppKitEditorPointer::Actions{
                    .press=[this](auto event){
                        if(event.contextMenu)return false;
                        beginDrag(juce::roundToInt(event.screen.y));
                        return true;
                    },
                    .drag=[this](auto event){moveDrag(juce::roundToInt(event.screen.y));},
                    .release=[this](auto){drag.reset();},
                    .cancel=[this]{drag.reset();},
                    .scrollAt=[this](auto point,float x,float y,bool shift){
                        const auto bounds=getBounds();
                        const auto local=desktop::sequence::roundedPoint(point);
                        return canvas.nativeTimelineWheel({bounds.x+local.x,bounds.y+local.y},x,y,shift);
                    },
                    .verticalResizeCursor=true
                });
            nativeInput->setButtonState(getTitle().toStdString(),false,false);
            nativeInput->configureButton(isEnabled(),false,"");
            nativeInput->attach(host,frame,clip);
        }

    private:
        void beginDrag(int screenY) {drag=Drag{screenY,readHeight()};}
        void moveDrag(int screenY) {if(drag)changeHeight(drag->height+screenY-drag->screenY);}


        struct Drag {int screenY,height;};
        Canvas& canvas;
        std::unique_ptr<desktop::AppKitEditorPointer> nativeInput;
        std::function<int()> readHeight;
        std::function<void(int)> changeHeight;
        std::optional<Drag> drag;
    };
    using TimelineButtonInput = TimelineButtonState;
    class RulerButton final :
        public TimelineButtonState {
    public:
        RulerButton([[maybe_unused]] Canvas& owner,bool clock) : clock_(clock) {
            redraw = owner.redrawNativeControl(*this);
            setTitle(clock?"Clock ruler":"Measure ruler");
            setToggleState(!clock,juce::dontSendNotification);
        }
        void paintNativeFace(desktop::sequence::Painter& painter,desktop::sequence::Rect face,bool down,bool focused) const {
            desktop::paintClassicButtonFace(painter,face,{{},10,isEnabled(),false,down||getToggleState()});
            static const auto clock=desktop::sequence::bundledControlSvg("ruler-clock");
            static const auto measure=desktop::sequence::bundledControlSvg("ruler-measure");
            const auto offset=down?1.0f:0.0f;
            painter.svg({face.x+std::floor(face.width/2)-6+offset,face.y+std::floor(face.height/2)-6+offset,12,12},
                clock_?clock:measure);
            if(focused)
                paintNativeFocusDots(painter,{face.x+2,face.y+2,face.width-4,face.height-4},0xff000000);
        }
    private:
        bool clock_;
    };
    static void paintNativeFocusDots(desktop::sequence::Painter& painter,desktop::sequence::Rect area,std::uint32_t colour) {
        for(auto x=area.x;x<area.right();x+=2){
            painter.fill({x,area.y,1,1},colour);
            painter.fill({x,area.bottom()-1,1,1},colour);
        }
        for(auto y=area.y+2;y<area.bottom()-1;y+=2){
            painter.fill({area.x,y,1,1},colour);
            painter.fill({area.right()-1,y,1,1},colour);
        }
    }
    class TrackSelectorButton final :
        public TimelineButtonState {
    public:
        explicit TrackSelectorButton(Canvas& canvas,std::optional<std::size_t> track={})
            : canvas(canvas),track(track) {
            redraw = canvas.redrawNativeControl(*this);
        }
        void paintNativeFace(desktop::sequence::Painter& painter,desktop::sequence::Rect face) const {
            painter.fill(face,getToggleState()?0xffe72c36:0xffb8b8b8);
            const bool pressed=nativeInput_&&nativeInput_->tracking();
            const bool focused=nativeInput_&&nativeInput_->focused();
            const auto edge=pressed?0xff62626a:0xfff3f3f3;
            painter.fill({face.x,face.y,1,face.height},edge);
            if(focused)
                paintNativeFocusDots(painter,{face.x+1,face.y+1,face.width-2,face.height-2},edge);
        }
        void setSelected(bool selected) {
            setToggleState(selected,juce::dontSendNotification);
            syncNativeSelection();
        }

        void placeNativeInput(void* host,desktop::sequence::Rect frame,desktop::sequence::Rect clip) {
            const bool native=host&&isVisible()&&!clip.empty();
            if(!native){
                if(nativeInput_&&nativeInput_->nativeView())nativeInput_->detach();
                return;
            }
            if(!nativeInput_){
                nativeInput_=std::make_unique<desktop::AppKitEditorPointer>("","",desktop::AppKitEditorPointer::Actions{
                    .press=[this](auto event){
                        if(event.contextMenu){
                            const auto bounds=getBounds();
                            canvas.pointerDown({event,{bounds.x+event.local.x,bounds.y+event.local.y}});
                            return false;
                        }
                        dragSelection=!isSelected();
                        applySelection(*dragSelection);
                        return true;
                    },
                    .drag=[this](auto event){
                        const auto position=desktop::sequence::roundedPoint(event.local)+getBounds().getPosition();
                        dragTo({position.x,position.y});
                    },
                    .release=[this](auto){dragSelection.reset();},
                    .cancel=[this]{dragSelection.reset();},
                    .activate=[this]{
                        if(!isEnabled())return false;
                        applySelection(!isSelected());
                        return true;
                    },
                    .focusChanged=[this]{if(redraw)redraw();},
                    .appearanceChanged=[this]{if(redraw)redraw();},
                    .cursorAsset=[](auto){return desktop::AppKitEditorPointer::CursorAsset{"track-select",16,12,13,6};},
                    .scrollAt=[this](auto point,float x,float y,bool shift){
                        const auto local=desktop::sequence::roundedPoint(point)+getBounds().getPosition();
                        return canvas.nativeTimelineWheel({local.x,local.y},x,y,shift);
                    }
                },true);
            }
            nativeInput_->attach(host,frame,clip);
            syncNativeSelection();
        }
    private:
        std::unique_ptr<desktop::AppKitEditorPointer> nativeInput_;

        void syncNativeSelection() {
            if(!nativeInput_||!nativeInput_->nativeView())return;
            nativeInput_->setButtonState(getTitle().toStdString(),getToggleState(),true);
            nativeInput_->configureButton(isEnabled(),false,"");
        }
        void dragTo(IntPoint position) {
            if(!dragSelection.has_value())return;
            const auto hit=[position](const TrackSelectorButton& button) {
                return button.isVisible()&&button.getBounds().contains({position.x,position.y});
            };
            if(hit(canvas.rulerSelector))canvas.rulerSelector.applySelection(*dragSelection);
            else for(const auto& target:std::views::values(canvas.trackSelectors))if(hit(*target)){
                target->applySelection(*dragSelection);
                break;
            }
        }
        bool isSelected() const {
            if(track)return canvas.editor.selectedStrips_.contains(*track);
            return canvas.entireRulerSelected(canvas.editor.document->segment().length);
        }
        void applySelection(bool selected) {
            if(!isEnabled()||selected==isSelected())return;
            if(!track){
                canvas.setRulerSelection(selected);
                return;
            }
            if(selected)canvas.editor.selectedStrips_.insert(*track);
            else canvas.editor.selectedStrips_.erase(*track);
            canvas.editor.notifySelection();
        }
        Canvas& canvas;
        const std::optional<std::size_t> track;
        std::optional<bool> dragSelection;
    };
    class NativeTrackButton {
    public:
        struct Options {
            std::function<void(desktop::AppKitEditorPointer::Event)> click,contextMenu;
            std::function<bool(desktop::sequence::Point)> hitTest;
            std::function<bool(unsigned)> shiftKey;
            bool reportsToggleValue;
        };

        NativeTrackButton(Canvas& canvas,TimelineButtonState& button,Options options={})
            : canvas_(canvas),button_(button),options_(std::move(options)) {}

        void place(void* host,desktop::sequence::Rect frame,desktop::sequence::Rect clip) {
            const bool direct=host&&button_.isVisible()&&!clip.empty();
            if(!direct){
                if(view())input_->detach();
                return;
            }
            if(!input_)input_=std::make_unique<desktop::AppKitEditorPointer>("","",
                desktop::AppKitEditorPointer::Actions{
                    .hitTest=options_.hitTest,
                    .activate=[this]{
                        const auto action=button_.onClick;
                        if(!button_.isEnabled()||!action)return false;
                        action();
                        return true;
                    },
                    .focusChanged=[this]{button_.repaint();},
                    .appearanceChanged=[this]{button_.repaint();},
                    .shiftKey=options_.shiftKey,
                    .scrollAt=[this](auto point,float x,float y,bool shift){
                        const auto local=desktop::sequence::roundedPoint(point)+button_.getBounds().getPosition();
                        return canvas_.nativeTimelineWheel({local.x,local.y},x,y,shift);
                    },
                    .activatesOnRelease=true,
                    .buttonClick=options_.click,
                    .buttonContextMenu=options_.contextMenu
                });
            sync();
            input_->attach(host,frame,clip);
        }

        void sync() {
            if(!input_)return;
            const bool reportsValue=options_.reportsToggleValue&&button_.isToggleable();
            const bool selected=reportsValue&&button_.getToggleState();
            const auto value=reportsValue?TRANS(selected?"On":"Off").toStdString():std::string{};
            input_->setButtonState(button_.getTitle().toStdString(),selected,true,value);
            const auto tooltip=button_.getTooltip().toStdString();
            const auto help=options_.reportsToggleValue?button_.getDescription().toStdString():tooltip;
            input_->configureButton(button_.isEnabled(),true,help,!options_.reportsToggleValue);
            if(options_.reportsToggleValue)input_->setTooltip(tooltip);
        }

        void* view() const {return input_?input_->nativeView():nullptr;}
        bool focus() const {return input_&&input_->focus();}
        bool hovered() const {return input_&&input_->hovered();}
        bool down() const {return input_&&input_->pressed();}
        bool focused() const {return input_&&input_->focused();}

    private:
        Canvas& canvas_;
        TimelineButtonState& button_;
        const Options options_;
        std::unique_ptr<desktop::AppKitEditorPointer> input_;
    };
    class StripVariationButton final : public TimelineButtonState {
    public:
        void connectNativeInput(Canvas& canvas,std::function<void()> redraw,
                std::function<void(desktop::AppKitEditorPointer::Event)> click={}) {
            NativeTrackButton::Options options{.click=std::move(click),.reportsToggleValue=true};
            if(showMenu){
                options.contextMenu=[this](auto event){
                    if(const auto show=showMenu)show(roundedPoint({event.screen.x,event.screen.y}));
                };
                options.shiftKey=[this](unsigned code){
                    if(code!=109||!isEnabled()||!showMenu)return false; // F10
                    const auto screen=desktop::NativeAppKitWindow::viewBoundsOnScreen(nativeInput_->view(),
                        {0,static_cast<float>(getHeight()),1,1});
                    showMenu(roundedPoint({screen.x,screen.y}));
                    return true;
                };
            }
            this->redraw=[this,redraw=std::move(redraw)]{
                if(nativeInput_)nativeInput_->sync();
                redraw();
            };
            nativeInput_.emplace(canvas,*this,std::move(options));
        }

        void placeNativeInput(void* host,desktop::sequence::Rect frame,desktop::sequence::Rect clip) {
            if(nativeInput_)nativeInput_->place(host,frame,clip);
        }

        void paintNativeFace(desktop::sequence::Painter& painter,desktop::sequence::Rect face) const {
            const auto ink=playing_?0xffb90000u:pattern&&!hasNotes_?0xffeeeeeeu:0xff000000u;
            desktop::paintVariationButton(painter,face,getButtonText().toRawUTF8(),ink,isEnabled(),pattern,hasNotes_,
                playbackDisabled_,getToggleState(),nativeInput_&&nativeInput_->hovered(),
                nativeInput_&&nativeInput_->down(),nativeInput_&&nativeInput_->focused());
        }
        void focusInput() {
            if(nativeInput_)nativeInput_->focus();
        }
        void setPatternContent(bool notes,bool disabled) {
            hasNotes_=notes;
            playbackDisabled_=disabled;
            updateDescription();
        }
        void setPlaying(bool playing) {
            if(playing_==playing)return;
            playing_=playing;
            updateDescription();
            repaint();
        }
        bool pattern=false;
        std::function<void(IntPoint)> showMenu;

    private:
        void updateDescription() {
            if(!pattern){setDescription(playing_?"Playing":juce::String{});return;}
            juce::String description=hasNotes_?"Contains notes":"Empty variation";
            if(playbackDisabled_)description+=". Playback disabled";
            if(playing_)description+=". Playing";
            setDescription(std::move(description));
        }
        std::optional<NativeTrackButton> nativeInput_;
        bool hasNotes_=false,playbackDisabled_=false,playing_=false;
    };
    class WaveLayerButton final : public TimelineButtonInput {
    public:
        std::function<void(IntPoint)> showMenu;
        bool populated=false;
        void connectNativeInput(Canvas& canvas) {
            nativeInput_.emplace(canvas,*this,NativeTrackButton::Options{
                .contextMenu=[this](auto event){
                    if(const auto menu=showMenu)menu(roundedPoint({event.screen.x,event.screen.y}));
                },
                .hitTest=[this](auto point){return containsHeight(juce::roundToInt(point.y));}
            });
        }

        void placeNativeInput(void* host,desktop::sequence::Rect frame,desktop::sequence::Rect clip) {
            if(nativeInput_)nativeInput_->place(host,frame,clip);
        }
        void paintNativeFace(desktop::sequence::Painter& painter,desktop::sequence::Rect face) const {
            const bool down=nativeInput_&&nativeInput_->down(),over=nativeInput_&&nativeInput_->hovered();
            const bool focused=nativeInput_&&nativeInput_->focused();
            const auto colour=populated?0xff000000u:0xfff8f8f8u;
            desktop::paintClassicButtonFace(painter,face,{{},10,isEnabled(),over,down||getToggleState()});
            const auto offset=down?1.0f:0.0f;
            painter.text({face.x+offset,face.y+offset,face.width,face.height},getButtonText().toRawUTF8(),
                desktop::sequence::Font::caption,10,colour,desktop::sequence::TextAlignment::centre);
            if(focused)
                paintNativeFocusDots(painter,{face.x+2,face.y+2,face.width-4,face.height-4},colour);
        }
    private:
        bool containsHeight(int y) const {return y>0&&y<getHeight()-1;}
        std::optional<NativeTrackButton> nativeInput_;
    };
    class TrackZoomButton final : public TimelineButtonState {
    public:
        enum class Face { standard, scrollBar };
        TrackZoomButton(Canvas& owner,bool in,Face face=Face::standard)
            : increase_(in),face_(face),nativeInput_(owner,*this) {}

        void paintNativeFace(desktop::sequence::Painter& painter,desktop::sequence::Rect face) const {
            desktop::paintZoomButton(painter,face,increase_,isEnabled(),nativeInput_.hovered(),nativeInput_.down(),
                face_==Face::scrollBar);
        }

        void placeNativeInput(void* host,desktop::sequence::Rect frame,desktop::sequence::Rect clip) {
            nativeInput_.place(host,frame,clip);
        }

    private:
        const bool increase_;
        const Face face_;
        NativeTrackButton nativeInput_;
    };
    class TrackActionButton final : public TimelineButtonState {
    public:
        TrackActionButton(Canvas& owner,const juce::String& title={})
            : TimelineButtonState(title),nativeInput_(owner,*this) {}

        void placeNativeInput(void* host,desktop::sequence::Rect frame,desktop::sequence::Rect clip) {
            nativeInput_.place(host,frame,clip);
        }

        bool inputPressed() const {return nativeInput_.down();}
        bool inputFocused() const {return nativeInput_.focused();}

    private:
        NativeTrackButton nativeInput_;
    };
    struct WaveLane {
        dm::WavePart info;
        bool expanded=false;
        std::optional<std::uint32_t> legacyVisible;
        std::optional<int> customLayerHeight;
        std::uint32_t firstLayer=0;
        int y=0;
        std::unique_ptr<SequenceDisclosureButton> toggle;
        std::unique_ptr<StripVariationButton> toggleVariations;
        std::unique_ptr<std::array<StripVariationButton,32>> variations;
        std::unique_ptr<std::array<WaveLayerButton,clockWaveVisibleRows>> layerHeaders;
        std::unique_ptr<TimelineScrollBar> scroll;
        std::unique_ptr<TrackZoomButton> zoomIn,zoomOut;
        std::uint32_t visible() const {
            return info.view.visibleVariations.value_or(legacyVisible.value_or(UINT32_MAX));
        }
        std::uint32_t rows() const {
            return std::min(info.layers+1,info.clockTime?clockWaveVisibleRows:musicWaveVisibleRows);
        }
        int layerHeight() const {
            return customLayerHeight.value_or(info.view.layerHeight.value_or(defaultWaveLayerHeight));
        }
        int height() const {return expanded?waveVariationHeight+static_cast<int>(rows())*layerHeight():waveHeaderHeight;}
    };
    struct WaveDrop {
        dm::WavePartAddress part;
        std::uint32_t layer,variations;
        Tick tick;
        IntRect lane;
        bool operator==(const WaveDrop&) const=default;
    };
    class InstrumentButton final : public TimelineButtonInput {
    public:
        explicit InstrumentButton([[maybe_unused]] Canvas& owner,bool showsKeyboard=false)
            : showsKeyboard_(showsKeyboard)
              ,nativeInput_(owner,*this)
        {}
        void paintNativeFace(desktop::sequence::Painter& painter,desktop::sequence::Rect face) const {
            const auto down=nativeInput_.down(),focused=nativeInput_.focused();
            const auto light=down?0xff777777u:0xffffffffu,dark=down?0xffffffffu:0xff777777u;
            painter.fill(face,showsKeyboard_?0xffd4d0c8:0xffeeeeee);
            painter.fill({face.x,face.y,face.width,1},light);
            painter.fill({face.x,face.y,1,face.height},light);
            painter.fill({face.x,face.bottom()-1,face.width,1},dark);
            painter.fill({face.right()-1,face.y,1,face.height},dark);
            if(showsKeyboard_){
                const auto shift=down?1.0f:0.0f;
                static const auto keyboard=desktop::sequence::bundledControlSvg("instrument-keyboard");
                painter.svg({face.x+3+shift,face.y+2+shift,13,12},keyboard);
            }else{
                painter.text({face.x+3,face.y,face.width-6,face.height},getButtonText().toRawUTF8(),
                    desktop::sequence::Font::timingBold,12,isEnabled()?0xff000000:0xff777777,
                    desktop::sequence::TextAlignment::left,1,true);
            }
            if(focused)
                paintNativeFocusDots(painter,{face.x+2,face.y+2,face.width-4,face.height-4},0xff000000);
        }
        using Reference=juce::WeakReference<InstrumentButton>;
        void* nativeView() const {return nativeInput_.view();}
        void syncNativeState() {nativeInput_.sync();}

        void placeNativeInput(void* host,desktop::sequence::Rect frame,desktop::sequence::Rect clip) {
            nativeInput_.place(host,frame,clip);
        }

    private:
        const bool showsKeyboard_;
        JUCE_DECLARE_WEAK_REFERENCEABLE(InstrumentButton)
        NativeTrackButton nativeInput_;

    };
    struct PianoHeaderControls {
        explicit PianoHeaderControls(Canvas& canvas):instrument(canvas),bandActions(canvas,true),
            zoomIn(canvas,true,TrackZoomButton::Face::scrollBar),zoomOut(canvas,false,TrackZoomButton::Face::scrollBar){}
        InstrumentButton instrument,bandActions;
        TrackZoomButton zoomIn,zoomOut;

        void position(int pitchX,int instrumentTop,IntRect clip,bool expanded) {
            const auto place=[&](auto& control,IntRect bounds){
                control.setVisible(expanded&&clip.containsRect(bounds));
                control.setBounds(bounds.getX(),bounds.getY(),bounds.getWidth(),bounds.getHeight());
            };
            IntRect instruments{trackHeaderLeft+1,instrumentTop,pitchX-trackHeaderLeft-2,instrumentHeight};
            place(bandActions,instruments.removeFromRight(bandActionsWidth));
            place(instrument,instruments);
            // Leave the top half of the track rule above the pitch controls.
            place(zoomIn,{pitchX,instrumentTop-pitchRail,pitchRail,pitchRail});
            place(zoomOut,{pitchX,instrumentTop,pitchRail,pitchRail});
        }
        void showInstrument(const juce::String& target,const juce::String& name,bool enabled) {
            const auto title=target+": "+name;
            if(instrument.getButtonText()==name&&instrument.getTitle()==title&&instrument.isEnabled()==enabled)return;
            instrument.setButtonText(name);
            instrument.setTitle(title);
            instrument.setTooltip(enabled?TRANS("Choose Instrument")+" · "+name:name);
            instrument.setEnabled(enabled);
            instrument.syncNativeState();
        }
    };
    class SequenceHeader final : public TimelineButtonInput {
    public:
        explicit SequenceHeader(Canvas& canvas)
            : nativeInput_(canvas,*this,{.click=[this](auto event) {
                const juce::WeakReference<SequenceHeader> safe(this);
                if(const auto select=onClick)select();
                if(!safe||event.clicks<2||event.contextMenu||event.dragged)return;
                if(const auto toggle=onDoubleClick)toggle();
            },.contextMenu=[this,&canvas](auto event) {
                if(const auto select=onClick)select();
                canvas.editor.contextMenu(event.screen,ContextMenuTarget::track);
            }})
        {}
        std::function<void()> onDoubleClick;
        void paintNativeFace(desktop::sequence::Painter& painter,desktop::sequence::Rect face) const {
            painter.text({face.x+2,face.y,face.width-2,stripCaptionHeight},getButtonText().toRawUTF8(),
                desktop::sequence::Font::timingBold,12,0xff000000);
            if(nativeInput_.focused())
                paintNativeFocusDots(painter,{face.x+1,face.y+1,face.width-2,face.height-3},0xff000000);
        }
        void placeNativeInput(void* host,desktop::sequence::Rect frame,desktop::sequence::Rect clip) {
            nativeInput_.place(host,frame,clip);
        }

    private:
        JUCE_DECLARE_WEAK_REFERENCEABLE(SequenceHeader)
        NativeTrackButton nativeInput_;
    };
    struct Part {
        Part(Canvas& canvas,const dm::SequencePart& source) : info(source),expanded(source.initiallyExpanded.value_or(false)),
            ccExpanded(source.nativeControllerLanesExpanded.value_or(false)),
            percussion(source.channel%16==9),
            header(canvas),
            controls(canvas),
            heightDivider(canvas,[this]{return visiblePianoHeight();},
                [this,&canvas](int height){canvas.setSequencePianoHeight(*this,height);}) {
            heightDivider.setTitle("Sequence track height, PChannel "+juce::String(source.channel+1));
            if(percussion)cursorPitch=36;
            showAroundPitch(cursorPitch);
        }
        dm::SequencePart info;
        Tick begin=0,eventEnd=0;
        int y=0,preferredPianoHeight=pianoStripHeight,topPitch=0,cursorPitch=60,keyHeight=defaultKeyHeight;
        bool expanded=false,ccExpanded=false;
        bool percussion;
        desktop::BandDlsPatchDisplay dlsPatch;
        const dm::BandInstrument* displayedInstrument=nullptr;
        music::Controller selectedController;
        std::optional<music::Controller> armedController;
        SequenceHeader header;
        PianoHeaderControls controls;
        SequenceDisclosureButton toggle;
        SequenceDisclosureButton ccToggle{"CC Tracks"};
        TimelineScrollBar pitch;
        TrackHeightDivider heightDivider;
        std::vector<std::unique_ptr<TrackHeightDivider>> controllerDividers;
        std::map<int,int> controllerLaneHeights;
        int headerHeight() const {return expanded?expandedPianoHeaderHeight:collapsedPartHeaderHeight;}
        int instrumentTop() const {return y+headerHeight();}
        int pianoTop() const {return instrumentTop()+(expanded?instrumentHeight:0);}
        int maximumPianoHeight() const {return 128*keyHeight-(pianoTop()-y);}
        int visiblePianoHeight() const {return expanded?std::min(preferredPianoHeight,maximumPianoHeight()):0;}
        int pianoBottom() const {return pianoTop()+visiblePianoHeight();}
        void showAroundPitch(int note) {topPitch=std::clamp(note+defaultVisibleKeys/2,defaultVisibleKeys-1,127);}
        int pitchY(int pitch) const {return pianoTop()+(topPitch-pitch)*keyHeight;}
        int pitchAt(int position) const {
            // The keyboard position also anchors the pitch rows above it.
            const int offset=position-pianoTop();
            if(offset<0)return topPitch+(-offset+keyHeight-1)/keyHeight;
            return topPitch-offset/keyHeight;
        }
        int rollTopPitch() const {return pitchAt(y);}
        void setRollTopPitch(int pitch) {topPitch+=pitch-rollTopPitch();}
        bool lanesOpen() const {return expanded&&ccExpanded&&!info.controllers.empty();}
        int controllerHeight(music::Controller controller) const {
            const auto custom=controllerLaneHeights.find(choiceForController(controller));
            if(custom!=controllerLaneHeights.end())return custom->second;
            for(const auto& [native,height]:info.controllerHeights)
                if(native==controller)return height;
            return ccHeight;
        }
        int laneHeight(std::size_t lane) const {return controllerHeight(info.controllers[lane]);}
        int ccAreaHeight() const {return lanesOpen()?laneTop(info.controllers.size())-pianoBottom():ccSummaryHeight;}
        int bottom() const {return pianoBottom()+(expanded?ccAreaHeight():0);}
        std::optional<std::size_t> laneAt(int y) const {
            if(!lanesOpen()||y<pianoBottom())return {};
            y-=pianoBottom();
            for(std::size_t lane=0;lane<info.controllers.size();++lane){
                y-=laneHeight(lane);
                if(y<0)return lane;
            }
            return {};
        }
        int laneTop(std::size_t lane) const {
            int y=pianoBottom();
            for(std::size_t i=0;i<lane;++i)y+=laneHeight(i);
            return y;
        }
        void selectController(music::Controller c) {
            if(selectedContains(info.controllers,c)||info.controllers.empty())selectedController=c;
            else selectedController=info.controllers.front();
        }
    };
    struct PatternKey {
        std::size_t track,reference,display=0;
        auto operator<=>(const PatternKey&) const=default;
    };
    using InstrumentPartKey=std::variant<PartKey,PatternKey>;
    struct InstrumentTarget {
        std::uint32_t groups,channel;
        PianoHeaderControls& controls;
    };
    struct PatternCC {
        PatternKey key;
        music::Controller controller;
        std::optional<std::size_t> curve;
    };
    struct PatternSwitchSelection {
        PatternKey key;
        std::int32_t grid;
        std::map<std::int32_t,std::uint32_t> masks;
    };
    struct PatternVariationClick {
        PatternKey key;
        std::size_t index;
        std::uint32_t previousMask;
        std::uint64_t revision,saveSerial;
        Tick previousCursor, clickedCursor;
    };
    struct PatternLane {
        static constexpr int defaultPianoHeight=170,switchHeight=18;
        static constexpr int maximumPianoHeight=128*PatternRoll::minimumPitchRowHeight;
        explicit PatternLane(Canvas& canvas)
            : heightDivider(canvas,[this]{return pianoHeight;},
                  [this,&canvas](int height){canvas.setPatternPianoHeight(*this,height);}),
              variationChoices(canvas),controls(canvas) {}
        juce::String name,instrumentName;
        desktop::BandDlsPatchDisplay dlsPatch;
        const dm::BandInstrument* displayedInstrument=nullptr;
        std::shared_ptr<const dm::StylePart> part;
        std::shared_ptr<const music::HarmonyTimeline> harmony;
        unsigned level=0;
        std::uint32_t channel=0,groups=0;
        bool percussion=false;
        dm::StyleNoteColours noteColours;
        std::uint32_t visibleVariations=UINT32_MAX,beforeSolo=UINT32_MAX,usedVariations=0;
        Tick patternLength=0;
        int y=0,pianoHeight=defaultPianoHeight;
        TrackHeightDivider heightDivider;
        SequenceDisclosureButton toggle;
        IntRect expandedClip;
        juce::String ccSummary;
        std::unique_ptr<PatternRoll> roll;
        std::array<StripVariationButton,32> variations;
        StripVariationButton all;
        TrackActionButton variationChoices;
        PianoHeaderControls controls;
        SequenceDisclosureButton ccToggle{"Pattern CC Tracks"};
        std::vector<music::Controller> controllers;
        std::vector<std::unique_ptr<SequenceDisclosureButton>> extraCCToggles;
        std::vector<std::unique_ptr<TrackHeightDivider>> controllerDividers;
        std::map<int,int> controllerLaneHeights;
        bool expanded=false,linked=false,ccExpanded=false;
        bool ccOpen() const {return ccExpanded&&!controllers.empty();}
        int controllerHeight(music::Controller controller) const {
            const auto custom=controllerLaneHeights.find(choiceForController(controller));
            return custom!=controllerLaneHeights.end()?custom->second:ccHeight;
        }
        int laneHeight(std::size_t lane) const {return controllerHeight(controllers[lane]);}
        int laneTop(std::size_t lane) const {
            int top=ccTop();
            for(std::size_t i=0;i<lane;++i)top+=laneHeight(i);
            return top;
        }
        int ccAreaHeight() const {return ccOpen()?laneTop(controllers.size())-ccTop():ccSummaryHeight;}
        int headerHeight() const {return expanded?expandedPianoHeaderHeight+instrumentHeight:collapsedPartHeaderHeight;}
        int instrumentTop() const {return y+expandedPianoHeaderHeight;}
        int height() const {return headerHeight()+(expanded?pianoHeight+switchHeight+ccAreaHeight():0);}
        int switchTop() const {return y+headerHeight()+pianoHeight;}
        int ccTop() const {return switchTop()+switchHeight;}
    };
public:
    explicit Canvas(Timeline& owner) : editor(owner) {
        rulerSelector.setTitle("Select entire ruler");
        connectScrollbar(horizontal);
        horizontal.setAutoHide(false);
        const auto snapChosen=[this](int choice){
            selectSnap(choice);
            if(editor.kind_==Selection::note&&!ccFocus)focusFromSequenceToolbar();
        };
        const auto partChosen=[this](int id){
            const auto i=id-1;
            if(i>=0&&i<static_cast<int>(partOrder.size())){
                selectPart(partOrder[static_cast<std::size_t>(i)],true);
                focusFromSequenceToolbar();
            }
        };
        const auto channelChosen=[this](const juce::String& text){
            const auto n=text.retainCharacters("0123456789").getLargeIntValue();
            if(n<1||n>0xfffffffcu){
                updatePartChoice();
                return;
            }
            const auto target=static_cast<std::uint32_t>(n-1);
            const PartKey key{editor.track_,target};
            if(parts.contains(key))selectPart(key,true);
            else {
                editor.newChannel_=target;
                updatePartChoice();
            }
        };
        sequenceToolbar.connect({partChosen,snapChosen,
            [channelChosen](auto text){channelChosen(juce::String(text));},[this]{focusFromSequenceToolbar();},
            [this](auto key){return handleTimelineKey(key);}},
            TRANS("Sequence Part").toStdString(),TRANS("Sequence Part and track group mask").toStdString(),
            TRANS("Snap").toStdString(),TRANS("PChannel for new events in the current Sequence track").toStdString());
        std::vector<desktop::NativeToolbarChoice::Item> choices;
        for(const auto& choice:snapChoices)
            choices.push_back({choice.id,TRANS("Snap: %s").replaceFirstOccurrenceOf("%s",TRANS(choice.label)).toStdString()});
        sequenceToolbar.setSnapChoices(std::move(choices));
        selectSnap(2);
    }
    bool sequenceToolbarAvailable() const {return hasSequence();}
    void attachSequenceToolbar(void* host, desktop::sequence::Rect frame, desktop::sequence::Rect clip, bool floating) {
        sequenceToolbar.attach(host,frame,clip,floating);
    }
    bool hasNativeSequenceToolbarDisplay() const {return sequenceToolbar.displayed();}
    bool appKitTimelineKey(desktop::NativeAppKitWindow::KeyStroke key) {
        if(handleTimelineKey(key))return true;
        const auto command=editor.nativeEditorCommand;
        return command&&command(key);
    }
    bool hasAppKitKeyboardFocus() const {return nativeSequence&&nativeSequence->scoreFocused();}
    void focusFromSequenceToolbar() {
        focusTimelineInput();
    }
    void focusTimelineInput() {
        focusAppKitScore();
    }
    bool focusAppKitScore() { return nativeSequence&&nativeSequence->focusScore(); }
    bool hasTimelineInputFocus() const {
        return hasAppKitKeyboardFocus();
    }
    int snapChoice() const {
        return sequenceToolbar.snap();
    }
    void selectSnap(int id) {
        const auto found=std::find_if(std::begin(snapChoices),std::end(snapChoices),[&](const auto& c){return c.id==id;});
        const auto& choice=found==std::end(snapChoices)?snapChoices[1]:*found;
        sequenceToolbar.setSnap(choice.id);
        editor.snap_=choice.interval;
        for(const auto& [key,lane]:patternLanes)if(lane->roll)lane->roll->setGridSnap(editor.snap_==-1);
        repaint();
    }
    PartKey activeKey() const {return {editor.track_,editor.partChannel_};}
    static PartKey keyOf(const Part& row){return {row.info.track,row.info.channel};}
    bool isPartRollActive(PartKey key) const {
        return key==activeKey()&&!ccFocus&&!noteDropLane
            &&(editor.header_==key.first||editor.kind_==Selection::note);
    }
    Part* activePart() const {
        const auto found=parts.find(activeKey());
        return found==parts.end()?nullptr:found->second.get();
    }
    Part* partAt(int y) const {
        for(const auto& key:partOrder){
            auto& row=*parts.at(key);
            if(y>=row.y&&y<row.bottom())return &row;
        }
        return nullptr;
    }
    void refreshParts() {
        if(editor.document->kind()!=dm::Kind::segment||revision==editor.document->revision())return;
        if(gesture==Gesture::keyboard)finishKeyboardAudition();
        const bool hadSequence=hasSequence();
        const auto* previous=activePart();
        const auto previousExpanded=previous&&previous->expanded;
        const auto previousPitch=previous?previous->topPitch:60+defaultVisibleKeys/2;
        const auto previousKeyHeight=previous?previous->keyHeight:defaultKeyHeight;
        const auto previousPianoHeight=previous?previous->preferredPianoHeight:pianoStripHeight;
        const auto previousController=previous?previous->selectedController:music::Controller{};
        const auto previousCCExpanded=previous&&previous->ccExpanded;
        const auto& view=editor.document->segment();
        std::map<PartKey,std::pair<Tick,Tick>> eventBounds;
        for(const auto& ref:view.notes){
            auto& [begin,end]=eventBounds[{ref.track,ref.note.channel}];
            begin=std::min(begin,ref.note.time);
            end=std::max(end,ref.note.time+ref.note.duration);
        }
        for(const auto& ref:view.curves){
            auto& [begin,end]=eventBounds[{ref.track,ref.curve.channel}];
            begin=std::min(begin,ref.curve.time);
            end=std::max(end,ref.curve.time+ref.curve.duration);
        }
        partOrder.clear();
        std::vector<desktop::NativeToolbarChoice::Item> toolbarParts;
        auto sequenceParts=dm::inspectSequenceParts(editor.document->root(),view);
        std::ranges::stable_sort(sequenceParts,{},[](const auto& info){return std::countr_zero(info.groups);});
        for(const auto& info:sequenceParts){
            const PartKey key{info.track,info.channel};
            partOrder.push_back(key);
            auto& row=parts[key];
            if(!row){
                row=std::make_unique<Part>(*this,info);
                const auto note=std::find_if(view.notes.begin(),view.notes.end(),[&](const auto& entry){
                    return entry.track==info.track&&entry.note.channel==info.channel;
                });
                if(note!=view.notes.end())row->showAroundPitch(note->note.pitch);
                const auto name="PChannel "+juce::String(info.channel+1);
                row->pitch.setTitle(name+" pitch scroll");
                row->pitch.setSingleStepSize(1);
                connectScrollbar(row->pitch);
                row->controls.zoomIn.setTitle(TRANS("Zoom Pitch In")+", "+name);row->controls.zoomIn.setTooltip(TRANS("Zoom Pitch In"));
                row->controls.zoomOut.setTitle(TRANS("Zoom Pitch Out")+", "+name);row->controls.zoomOut.setTooltip(TRANS("Zoom Pitch Out"));
                row->controls.zoomIn.onClick=[this,key]{zoomPitch(*parts.at(key),true);};
                row->controls.zoomOut.onClick=[this,key]{zoomPitch(*parts.at(key),false);};
                row->header.onClick=[this,key]{selectPart(key,false);};
                row->header.onDoubleClick=[this,key]{togglePart(key);};
                row->controls.instrument.onClick=[this,key]{showPartPatchMenu(key);};
                row->controls.bandActions.onClick=[this,key]{showPartInstruments(key);};
                row->controls.bandActions.setTitle(TRANS("Band actions")+", "+name);
                row->controls.bandActions.setTooltip(TRANS("Band actions"));
                row->toggle.onClick=[this,key]{togglePart(key);};
                row->header.redraw = redrawNativeControl(row->header);
                useTimelineDisclosureFace(row->toggle);
                useTimelineDisclosureFace(row->ccToggle);
                useTimelineHeaderFaces(row->controls);
                row->ccToggle.onClick=[this,key]{toggleCC(*parts.at(key));};
            }
            if(row->controllerDividers.size()!=info.controllers.size()||row->info.controllers!=info.controllers){
                row->controllerDividers.clear();
                for(const auto controller:info.controllers){
                    auto divider=std::make_unique<TrackHeightDivider>(*this,
                        [part=row.get(),controller]{return part->controllerHeight(controller);},
                        [this,part=row.get(),controller](int height){setSequenceControllerHeight(*part,controller,height);});
                    divider->setTitle("CC track height, "+Timeline::controllerName(controller)+
                        ", PChannel "+juce::String(key.second+1));
                    row->controllerDividers.push_back(std::move(divider));
                }
            }
            if(info.nativeControllerLanesExpanded&&row->info.nativeControllerLanesExpanded!=info.nativeControllerLanesExpanded)
                row->ccExpanded=*info.nativeControllerLanesExpanded;
            row->info=info;
            const auto [begin,end]=eventBounds[key];
            row->begin=info.pickupBars?std::min(begin,dm::trackMeter(view,info.track).time({1-Tick(info.pickupBars),1,0})):begin;
            row->eventEnd=end;
            row->selectController(row->selectedController);
            if(row->armedController&&!selectedContains(info.controllers,*row->armedController))row->armedController.reset();
            const auto pchannel=juce::String(info.channel+1);
            const auto ordinal=juce::String(static_cast<int>(partOrder.size()));
            const auto caption=TRANS("Part")+" "+ordinal+" ["+juce::String::toHexString(static_cast<int>(info.groups))+"] / PChannel "+pchannel;
            const auto id=static_cast<int>(partOrder.size());
            toolbarParts.push_back({id,caption.toStdString()});
        }
        sequenceToolbar.setParts(std::move(toolbarParts));
        refreshPChannelNames();
        std::erase_if(parts,[&](const auto& entry){return !selectedContains(partOrder,entry.first);});
        if(!activePart()){
            if(partOrder.empty())editor.track_=SIZE_MAX;
            else {
                auto candidate=std::find_if(partOrder.begin(),partOrder.end(),[&](const auto& key){return key.first==editor.track_;});
                if(candidate==partOrder.end())candidate=partOrder.begin();
                else if(previousExpanded){
                    auto& row=*parts.at(*candidate);
                    row.expanded=true;row.topPitch=previousPitch;
                    row.keyHeight=previousKeyHeight;
                    row.preferredPianoHeight=previousPianoHeight;
                    row.ccExpanded=row.info.nativeControllerLanesExpanded.value_or(previousCCExpanded);
                    row.selectController(previousController);
                }
                activate(*candidate);
                auto& row=*parts.at(*candidate);
                if(revision==UINT64_MAX&&!row.info.initiallyExpanded)row.expanded=true;
            }
        }
        const auto validNote=[&](std::size_t index){return std::any_of(view.notes.begin(),view.notes.end(),[&](const auto& n){
            return n.track==editor.track_&&n.note.channel==editor.partChannel_&&n.index==index;});};
        const auto validCurve=[&](std::size_t index){return std::any_of(view.curves.begin(),view.curves.end(),[&](const auto& n){
            return n.track==editor.track_&&n.curve.channel==editor.partChannel_&&n.index==index;});};
        std::erase_if(editor.selection_.notes,[&](auto i){return !validNote(i);});
        std::erase_if(editor.selection_.curves,[&](auto i){return !validCurve(i);});
        if(editor.header_&&std::none_of(view.tracks.begin(),view.tracks.end(),[&](const auto& t){return t.index==*editor.header_;})){
            editor.header_.reset();
            if(editor.kind_==Selection::trackHeader)editor.kind_=Selection::segment;
        }
        if(const auto address=editor.selectedBand()){
            const auto band=std::ranges::find(view.bands,*address,&dm::BandEvent::address);
            const auto meter=dm::trackMeter(view,address->track);
            bandCellStart=meter.boundaryAtOrBefore(band->logical,music::Pulse::beat);
        }
        if(auto* row=activePart())editor.controller_=row->selectedController;
        updatePartChoice();
        revision=editor.document->revision();
        if(hadSequence!=hasSequence()&&editor.sequenceToolbarAvailabilityChanged)
            editor.sequenceToolbarAvailabilityChanged();
    }
    void refreshPChannelNames() {
        int ordinal=0;
        for(const auto& key:partOrder){
            auto& row=*parts.at(key);
            const auto channel=juce::String(static_cast<juce::int64>(key.second)+1);
            const auto name=editor.pchannelName?editor.pchannelName(key.second):juce::String{};
            const auto partName=TRANS(row.info.name.empty()?juce::String("Sequence"):juce::String(row.info.name));
            const auto caption=groupLabel(row.info.groups)+": "+channel+" ("+(name.isEmpty()?channel:name)+"): "+partName;
            row.header.setButtonText(caption);
            row.header.setDescription(caption);
            row.header.setTitle("Select Part "+juce::String(++ordinal)+", PChannel "+channel+
                (name.isEmpty()?juce::String{}:" ("+name+")"));
        }
        repaint();
    }
    void activate(PartKey key) {
        if(activeKey()!=key){
            ccFocus=false;
            editor.clearSelection(false);
            editor.track_=key.first;editor.partChannel_=key.second;editor.newChannel_=key.second;
        }
        if(auto* row=activePart())editor.controller_=row->selectedController;
        updatePartChoice();
    }
    void updatePartChoice() {
        const auto found=std::find(partOrder.begin(),partOrder.end(),activeKey());
        const auto part=found==partOrder.end()?0:static_cast<int>(found-partOrder.begin())+1;
        sequenceToolbar.setPart(part);
        sequenceToolbar.setChannel(editor.newChannel_+1);
    }
    void selectHeader(std::size_t track,bool sequenceKeyboardSelected=false) {
        ccFocus=false;
        editor.clearSelection(false);
        editor.header_=track;editor.kind_=Selection::trackHeader;
        editor.sequenceKeyboardSelected_=sequenceKeyboardSelected;
        editor.notifySelection();
    }
    void selectPatternHeader(PatternKey key) {
        activePatternHeader=key;
        selectHeader(key.track);
    }
    std::optional<PatternKey> selectedPatternPart() const {
        if(activePatternHeader&&editor.header_==activePatternHeader->track&&patternLanes.contains(*activePatternHeader))
            return activePatternHeader;
        return {};
    }
    bool isPatternRollActive(PatternKey key) const {
        return selectedPatternPart()==key||
            (focusedPatternSwitch()&&patternSwitch->key==key)||
            (focusedPatternCC()&&patternCC->key==key);
    }
    bool canInsertPatternNote(PatternKey key) const {
        const auto& lane=*patternLanes.at(key);
        return lane.expanded&&lane.roll&&lane.roll->canInsertAtCursor(editor.cursor);
    }
    void insertPatternNote(PatternKey key) {
        if(canInsertPatternNote(key))patternLanes.at(key)->roll->insertAtCursor(editor.cursor);
    }
    static IntRect patternRollBounds(const PatternLane& lane) {
        const auto bounds=desktop::sequence::roundedBounds(lane.roll->presentationBounds());
        return {bounds.x,bounds.y,bounds.width,bounds.height};
    }
    bool pointerAtPatternNoteEdge() const {
        const auto key = selectedPatternPart();
        if (!key) return false;
        const auto& lane = *patternLanes.at(*key);
        if (!lane.expanded || !lane.roll) return false;
        const auto point = (getMouseXYRelative() - patternRollBounds(lane).getPosition()).toFloat();
        return lane.roll->hasResizeHandle({point.x, point.y});
    }
    std::optional<Tick> selectedPatternNoteTime() const {
        const auto key=selectedPatternPart();
        if(!key)return {};
        const auto& lane=*patternLanes.at(*key);
        if(!lane.roll||lane.roll->selection().empty())return {};
        const auto& note=lane.part->notes.at(*lane.roll->selection().begin());
        return dm::styleGridTime(lane.part->meter,note.grid)+note.offset;
    }
    std::optional<Timeline::PatternNoteSelection> selectedPatternNote() const {
        const auto key=selectedPatternPart();
        if(!key)return {};
        const auto& lane=*patternLanes.at(*key);
        return lane.roll?lane.roll->selectedNote():std::nullopt;
    }
    void editSelectedPatternNote(dm::StyleNote note,std::optional<std::uint8_t> pitch){
        const auto key=selectedPatternPart();
        if(!key||!selectedPatternNote())return;
        const auto& lane=*patternLanes.at(*key);
        const auto index=*lane.roll->selection().begin();
        if(pitch)lane.roll->setNotePitch(note,*pitch);
        editPatternPart(*key,"Pattern Note Properties",[&](auto& payload,auto part){
            dm::changeStyleNote(payload,part,index,note);
            dm::refreshAutomaticStylePartInversion(payload,part,lane.harmony.get(),lane.level);
        });
        if(const auto found=patternLanes.find(*key);found!=patternLanes.end()&&found->second->roll)
            found->second->roll->selectOnly(index);
    }
    bool showsSamePatternPart(PatternKey key,const PatternLane& lane,PatternKey other,const PatternLane& peer) const {
        return key!=other&&key.track==other.track&&lane.part&&peer.part&&lane.part->identity==peer.part->identity;
    }
    void clearPatternSelection(PatternKey key) {
        const auto& lane=*patternLanes.at(key);
        for(const auto& [other,peer]:patternLanes)
            if(peer->roll&&(key==other||showsSamePatternPart(key,lane,other,*peer)))peer->roll->mirrorSelection({});
    }
    template<class Edit>
    void editPatternPart(PatternKey key,const std::string& label,const Edit& change){
        safely([&]{editor.commit(label,[&](auto& root){
            auto& payload=dm::patternTrackAt(root,key.track);
            dm::editEmbeddedPatternPart(payload,key.reference,change);
        });});
    }
    void refreshPatternLanes(const dm::SegmentView& view) {
        std::set<PatternKey> live;
        const auto update=[&](PatternKey key,juce::String name,std::shared_ptr<const dm::StylePart> part,
                              const dm::StylePartRef* ref,std::uint32_t groups,
                              std::shared_ptr<const music::HarmonyTimeline> harmony={},
                              bool linked=false,Tick patternLength=0) {
            live.insert(key);
            auto& lane=patternLanes[key];
            if(!lane){
                lane=std::make_unique<PatternLane>(*this);
                useTimelineDisclosureFace(lane->toggle);
                lane->toggle.onClick=[this,key]{togglePattern(key);};
            }
            const auto identity=lane->part?std::optional(lane->part->identity):std::nullopt;
            const auto* display=ref&&key.display<ref->displays.size()?&ref->displays[key.display]:nullptr;
            const auto savedVariations=display?display->variations:UINT32_MAX;
            const auto channel=ref?ref->pchannel.value_or(ref->logicalPart):0;
            const auto level=ref?static_cast<unsigned>(ref->subChordLevel):0u;
            const bool changedPart=!part||identity!=part->identity;
            // Editing an unlinked reference can replace the Part under the same display.
            const bool keepView=changedPart&&part&&lane->part&&
                lane->channel==channel&&lane->level==level&&lane->name==name&&lane->visibleVariations==savedVariations&&
                lane->part->meter==part->meter&&lane->part->measures==part->measures;
            lane->expanded=display&&display->expanded;
            lane->ccExpanded=display&&display->controllerLanesExpanded;
            if(changedPart&&!keepView)lane->beforeSolo=savedVariations;
            lane->visibleVariations=savedVariations;
            lane->name=std::move(name);
            lane->part=std::move(part);
            lane->harmony=std::move(harmony);
            lane->level=level;
            lane->channel=channel;
            lane->heightDivider.setTitle("Pattern piano roll height, PChannel "+juce::String(channel+1));
            lane->controls.bandActions.setTitle("Pattern Band actions, PChannel "+juce::String(channel+1));
            lane->groups=groups;
            lane->linked=linked;
            lane->patternLength=patternLength;
            lane->noteColours=display?display->noteColours:dm::StyleNoteColours{};
            lane->usedVariations=0;
            if(lane->part)for(const auto& note:lane->part->notes)lane->usedVariations|=note.variations;
            auto controllers=lane->part?lane->part->controllers:std::vector<music::Controller>{};
            if(display)for(const auto controller:display->controllerLanes)
                if(std::ranges::find(controllers,controller)==controllers.end())controllers.push_back(controller);
            std::ranges::sort(controllers,{},[](const auto& c){return std::tuple{c.type==4,c.type,c.data,c.parameter};});
            if(lane->controllers!=controllers){
                lane->controllerDividers.clear();
                lane->controllers=std::move(controllers);
            }
            lane->ccSummary=patternControllerSummary(*lane);
            if(lane->expanded&&!lane->roll)initializePatternRoll(key,*lane);
            if(lane->roll)updatePatternCCControls(key,*lane);
            updatePatternVariationButtons(*lane,keepView);
        };
        for(const auto& track:view.tracks)if(track.classId==dm::patternTrackClass){
            try{
                auto style=dm::inspectStyle(dm::patternTrackAt(editor.document->root(),track.index));
                const auto& pattern=style.patterns.at(0);
                const auto patternLength=dm::stylePatternLength(pattern.settings.meter,pattern.settings.measures);
                const auto harmony=std::make_shared<const music::HarmonyTimeline>(dm::segmentHarmony(view,0,track.groups));
                std::vector<std::shared_ptr<const dm::StylePart>> parts;
                parts.reserve(style.parts.size());
                for(auto& part:style.parts)parts.push_back(std::make_shared<const dm::StylePart>(std::move(part)));
                for(std::size_t i=0;i<pattern.parts.size();++i){
                    const auto& ref=pattern.parts[i];
                    const auto& part=parts.at(ref.part);
                    const auto count=std::max(std::size_t{1},ref.displays.size());
                    for(std::size_t display=0;display<count;++display)
                        update({track.index,i,display},ref.name.value_or(part->name),part,&ref,track.groups,harmony,
                            ref.editLinked,patternLength);
                }
                if(pattern.parts.empty())update({track.index,0},pattern.name,nullptr,nullptr,track.groups);
            }catch(const std::exception&){
                update({track.index,0},"Invalid Pattern",nullptr,nullptr,track.groups);
            }
        }
        std::erase_if(patternLanes,[&](const auto& item){return !live.contains(item.first);});
        patternDisplayOrder.assign(live.begin(),live.end());
        // Later references and displays appear above earlier ones on the same PChannel.
        std::ranges::sort(patternDisplayOrder,{},[&](PatternKey key){
            return std::tuple{key.track,patternLanes.at(key)->channel,SIZE_MAX-key.reference,SIZE_MAX-key.display};
        });
    }
    void updatePatternVariationButtons(PatternLane& lane,bool keepView=false) {
        if(!lane.roll)return;
        for(std::size_t i=0;i<lane.variations.size();++i){
            const auto bit=std::uint32_t{1}<<i;
            auto& button=lane.variations[i];
            button.setPatternContent((lane.usedVariations&bit)!=0,lane.part&&(lane.part->disabledVariations&bit)!=0);
            button.setToggleState((lane.visibleVariations&bit)!=0,juce::dontSendNotification);
            button.repaint();
        }
        lane.roll->showPart(lane.part.get(),lane.level,lane.visibleVariations,lane.noteColours,keepView,lane.harmony);
    }
    void showPatternPlaybackVariations(const desktop::PreparedPatternAudition* selection,Tick tick,std::uint64_t loop){
        for(auto& [key,lane]:patternLanes){
            if(!lane->roll)continue;
            std::uint32_t mask=0;
            if(selection)if(const auto track=selection->variations.find(key.track);track!=selection->variations.end()){
                const auto& points=track->second;
                const auto next=std::ranges::upper_bound(points,tick,{},&desktop::PatternVariationPoint::time);
                if(next!=points.begin()&&key.reference<std::prev(next)->masks.size())
                    mask=std::prev(next)->masks[key.reference];
            }
            if(selection&&loop)if(const auto track=selection->loopDisplays.find(key.track);track!=selection->loopDisplays.end()&&
                key.reference<track->second.size()&&track->second[key.reference].mask)
                mask=track->second[key.reference].at(loop);
            for(std::size_t i=0;i<lane->variations.size();++i)
                lane->variations[i].setPlaying((mask&(std::uint32_t{1}<<i))!=0);
        }
    }
    void setPatternDisplayVariations(PatternKey key,std::uint32_t mask,std::optional<std::uint64_t> previousRevision={}) {
        const auto& lane=*patternLanes.at(key);
        if(mask==lane.visibleVariations)return;
        safely([&]{editor.commit("Display Pattern Variations",[&](auto& root){
            dm::setEmbeddedPatternDisplayVariations(dm::patternTrackAt(root,key.track),key.reference,mask);
        },previousRevision);});
    }
    void togglePatternVariation(PatternKey key,std::size_t index,int clickCount,IntPoint press) {
        auto& lane=*patternLanes.at(key);
        if(!isPatternRollActive(key))selectPatternHeader(key);
        auto& document=*editor.document;
        const auto revision=document.revision();
        const auto saveSerial=document.saveSerial();
        const auto lastClick=std::exchange(patternVariationClick,std::nullopt);
        const auto& button=lane.variations[index];
        const auto previousCursor=editor.cursor;
        if(clickCount==1&&!editor.playhead_){
            const auto point=press+button.getBounds().getPosition();
            editor.cursor=std::clamp<Tick>(time(point.x),0,document.segment().length);
        }
        const auto bit=std::uint32_t{1}<<index;
        const auto mask=lane.visibleVariations;
        auto result=mask^bit;
        std::optional<std::uint64_t> previousRevision;
        if(clickCount==2){
            // The first release already painted a toggle. Use its starting
            // mask and undo entry when the next release completes the gesture.
            auto beforeSolo=mask;
            if(lastClick&&lastClick->key==key&&lastClick->index==index&&
                lastClick->revision==revision&&lastClick->saveSerial==saveSerial){
                beforeSolo=lastClick->previousMask;
                previousRevision=revision;
                if(!editor.playhead_&&editor.cursor==lastClick->clickedCursor)
                    editor.cursor=lastClick->previousCursor;
            }
            if(beforeSolo==bit){
                result=lane.beforeSolo;
                // A saved single Variation has no preceding mask to restore.
                if(result==bit){
                    auto available=lane.usedVariations;
                    for(const auto& curve:lane.part->curves)available|=curve.variations;
                    for(const auto& point:lane.part->switchPoints)available|=point.variations();
                    available&=~(lane.part->disabledVariations|bit);
                    const auto later=available&~(bit-1);
                    const auto candidates=later?later:available;
                    if(candidates)result=std::uint32_t{1}<<std::countr_zero(candidates);
                }
            }else {
                lane.beforeSolo=beforeSolo;
                result=bit;
            }
        }
        setPatternDisplayVariations(key,result,previousRevision);
        if(result==mask&&editor.cursor!=previousCursor)editor.notifySelection();
        if(clickCount==1&&document.revision()!=revision)
            patternVariationClick=PatternVariationClick{key,index,mask,document.revision(),saveSerial,previousCursor,editor.cursor};
    }
    void showPatternVariationMenu(PatternKey key,std::size_t index,IntPoint point) {
        auto& button=patternLanes.at(key)->variations[index];
        button.focusInput();
        desktop::MenuModel menu;
        menu.addItem(1,TRANS("Enable"));
        menu.addItem(2,TRANS("Disable"));
        const auto perform=[safe=Reference(this),key,revision=editor.document->revision()](int result){
            if(!result||!safe||safe->editor.document->revision()!=revision||!safe->patternLanes.contains(key))return;
            const auto& lane=*safe->patternLanes.at(key);
            const auto mask=lane.visibleVariations;
            const bool enable=result==1;
            const auto disabled=lane.part->disabledVariations;
            if(enable?(mask&disabled)==0:(mask&~disabled)==0)return;
            safe->editPatternPart(key,enable?"Enable Pattern Variations":"Disable Pattern Variations",
                [&](auto& payload,auto part){
                    dm::setEmbeddedPatternVariationsEnabled(payload,part,mask,enable);
                    if(!enable){
                        const auto remaining=mask&~dm::inspectStyle(payload).parts.at(part).disabledVariations;
                        if(remaining!=mask)dm::setEmbeddedPatternDisplayVariations(payload,key.reference,remaining,key.display);
                    }
                });
        };
        openTrackContextMenu(point, menu, {.standard=true,.minimumWidth=132,.fontHeight=11}, perform);
    }
    void initializePatternRoll(PatternKey key,PatternLane& lane) {
        lane.roll=std::make_unique<PatternRoll>(true);
        lane.roll->repaintEmbeddedRoll = [this, &lane] {
            if (!lane.expandedClip.isEmpty()) repaint(lane.expandedClip);
        };
        lane.roll->scrollEmbeddedTimeline = [this, &lane](auto point, float x, float y, bool shift) {
            const auto local = patternRollBounds(lane).getPosition() + roundedPoint({point.x, point.y});
            return nativeTimelineWheel(local, x, y, shift);
        };
        lane.roll->setGridSnap(editor.snap_==-1);
        lane.roll->pianoKeyLabel=[&lane](int pitch){return timelinePianoKeyLabel(pitch,lane.percussion,lane.dlsPatch);};
        lane.controls.instrument.onClick=[this,key]{showPartPatchMenu(key);};
        lane.controls.bandActions.onClick=[this,key]{showPartInstruments(key);};
        lane.controls.bandActions.setTooltip("Band actions");
        for(std::size_t i=0;i<lane.variations.size();++i){
            auto& button=lane.variations[i];
            button.pattern=true;
            button.setButtonText(juce::String(i+1));
            button.setTitle("Pattern Variation "+juce::String(i+1));
            button.setToggleable(true);
            button.showMenu=[this,key,i](auto point){showPatternVariationMenu(key,i,point);};
            button.onClick=[this,key,i]{togglePatternVariation(key,i,1,{});};
            button.connectNativeInput(*this,redrawNativeControl(button),[this,key,i](auto event){
                togglePatternVariation(key,i,event.clicks,
                    roundedPoint({event.pressLocal.x,event.pressLocal.y}));
            });
        }
        lane.all.setTitle("Toggle All Pattern Variations");
        lane.all.onClick=[this,key]{
            const auto& lane=*patternLanes.at(key);
            const auto enabled=~lane.part->disabledVariations;
            const auto active=lane.visibleVariations;
            setPatternDisplayVariations(key,(active&enabled)==enabled?active&~enabled:active|enabled);
        };
        lane.all.connectNativeInput(*this,redrawNativeControl(lane.all));
        lane.variationChoices.setTitle("Variation Choices");
        lane.variationChoices.onClick=[this,key]{
            if(!isPatternRollActive(key))selectPatternHeader(key);
            if(editor.openPatternTrack)editor.openPatternTrack(key.track,key.reference,PatternEditorPage::variations);
        };
        lane.variationChoices.redraw = redrawNativeControl(lane.variationChoices);
        useTimelineHeaderFaces(lane.controls);
        initializePatternCCButton(key,lane.ccToggle);
        for(const auto in:{true,false}){
            auto& button=in?lane.controls.zoomIn:lane.controls.zoomOut;
            button.setTitle(in?"Zoom Pattern Pitch In":"Zoom Pattern Pitch Out");
            button.setTooltip(in?"Zoom Pitch In":"Zoom Pitch Out");
            button.onClick=[this,key,in]{
                patternLanes.at(key)->roll->zoomPitch(in);
                positionControls();
            };
        }
        updatePatternVariationButtons(lane);
        for(const auto& [other,peer]:patternLanes){
            if(peer->roll&&showsSamePatternPart(key,lane,other,*peer)&&!peer->roll->selection().empty()){
                lane.roll->mirrorSelection(peer->roll->selection());
                break;
            }
        }
        lane.roll->selectionChanged=[this,key](auto){
            const auto& current=*patternLanes.at(key);
            const auto& selection=current.roll->selection();
            for(const auto& [other,peer]:patternLanes){
                if(!peer->roll||key==other||key.track!=other.track)continue;
                if(showsSamePatternPart(key,current,other,*peer))peer->roll->mirrorSelection(selection);
                else if(!selection.empty())peer->roll->mirrorSelection({});
            }
            editor.notifySelection();
        };
        lane.roll->showTimelineMenu = [this, key](auto point) {
            showPatternMenu(key, roundedPoint({point.x, point.y}));
        };
        const auto edit=[this,key](const std::string& label,const auto& change){editPatternPart(key,label,change);};
        lane.roll->insert=[this,key,edit](auto note){
            auto& current=*patternLanes.at(key);
            note.variations=current.visibleVariations;
            note.velocity=100;
            const auto at=editor.cursor;
            std::optional<std::size_t> inserted;
            edit("Insert Pattern Note",[&](auto& payload,auto part){
                inserted=dm::insertStyleNote(payload,part,note);
                dm::refreshAutomaticStylePartInversion(payload,part,current.harmony.get(),current.level);
            });
            if(inserted){
                const auto meter=current.part->meter;
                const auto next=dm::styleGridTime(meter,note.grid+1);
                // The play position advances by one grid from the click.
                const auto cursor=editor.snap_==-1?at+next-dm::styleGridTime(meter,note.grid):next;
                editor.cursor=std::min(editor.document->segment().length,cursor);
                current.roll->selectOnly(*inserted);
            }
        };
        lane.roll->edit=[this,key,edit](const auto& notes,bool resize){
            const auto& current=*patternLanes.at(key);
            edit(resize?"Resize Pattern Notes":"Move Pattern Notes",[&](auto& payload,auto part){
                for(const auto& [index,note]:notes)dm::changeStyleNote(payload,part,index,note);
                if(!resize)dm::refreshAutomaticStylePartInversion(payload,part,current.harmony.get(),current.level);
            });
        };
        lane.roll->deleteSelected=[this,key,edit]{
            const auto& current=*patternLanes.at(key);
            auto selected=current.roll->selection();
            edit("Delete Pattern Notes",[&](auto& payload,auto part){
                for(auto note=selected.rbegin();note!=selected.rend();++note)dm::deleteStyleNote(payload,part,*note);
                dm::refreshAutomaticStylePartInversion(payload,part,current.harmony.get(),current.level);
            });
        };
        lane.roll->failure=[this](const auto& message){if(editor.failure)editor.failure(message);};
        lane.roll->openProperties=[this]{if(editor.requestProperties)editor.requestProperties();};
        lane.roll->moveTimelineCursor=[this,key](Tick tick){
            const auto& part=*patternLanes.at(key)->part;
            const auto bar=dm::stylePatternLength(part.meter,1);
            editor.cursor=std::clamp<Tick>(tick,part.extraBars.pickup?-bar:0,
                editor.document->segment().length+bar*part.extraBars.extension);
            selectPatternHeader(key);
        };
        lane.roll->timelineActive=[this,key]{return isPatternRollActive(key);};
        lane.roll->insertionMarker=[this,key]()->std::optional<Tick>{
            if(editor.playhead_||selectedPatternPart()!=key)return {};
            return editor.cursor;
        };
    }
    void togglePattern(PatternKey key) {
        auto& lane=*patternLanes.at(key);
        if(!lane.part)return;
        safely([&]{
            const bool expanded=!lane.expanded;
            if(!editor.document->setPatternDisplayExpanded(key.track,key.reference,key.display,expanded))return;
            editor.refreshDocument();
            if(editor.changed)editor.changed();
            if(expanded)revealPatternLane(*patternLanes.at(key));
        });
    }
    void revealPatternLane(const PatternLane& lane) {
        const auto top=editor.getViewPositionY();
        if(lane.y<top+trackAreaTop()||lane.y+lane.height()>top+editor.getViewHeight()-scrollHeight)
            editor.setVerticalPosition(std::max(0,lane.y-trackAreaTop()));
    }
    static juce::String patternControllerName(music::Controller controller){
        if(controller.type==4&&controller.data==1)return "1 Mod Wh";
        return Timeline::controllerName(controller);
    }
    void initializePatternCCButton(PatternKey key,SequenceDisclosureButton& button){
        button.setWantsKeyboardFocus(true);
        button.setMouseClickGrabsKeyboardFocus(true);
        useTimelineDisclosureFace(button);
        button.onClick=[this,key]{togglePatternCC(key);};
    }
    void updatePatternCCControls(PatternKey key,PatternLane& lane){
        const auto count=lane.controllers.empty()?0:lane.controllers.size()-1;
        lane.extraCCToggles.erase(lane.extraCCToggles.begin()+std::min(count,lane.extraCCToggles.size()),lane.extraCCToggles.end());
        while(lane.extraCCToggles.size()<count){
            auto button=std::make_unique<SequenceDisclosureButton>("Collapse Pattern CC Tracks");
            initializePatternCCButton(key,*button);
            lane.extraCCToggles.push_back(std::move(button));
        }
        const auto location=", PChannel "+juce::String(lane.channel+1)+", Display "+juce::String(key.display+1);
        while(lane.controllerDividers.size()<lane.controllers.size()){
            const auto controller=lane.controllers[lane.controllerDividers.size()];
            auto divider=std::make_unique<TrackHeightDivider>(*this,
                [&lane,controller]{return lane.controllerHeight(controller);},
                [this,&lane,controller](int height){setPatternControllerHeight(lane,controller,height);});
            lane.controllerDividers.push_back(std::move(divider));
        }
        for(std::size_t i=0;i<lane.controllerDividers.size();++i)
            lane.controllerDividers[i]->setTitle("Pattern CC track height, "+patternControllerName(lane.controllers[i])+location);
        const auto title=lane.controllers.empty()?"No Pattern CC Tracks":lane.ccOpen()?"Collapse Pattern CC Tracks":"Expand Pattern CC Tracks";
        lane.ccToggle.setTitle(title+location);
        lane.ccToggle.setDescription(lane.ccOpen()?patternControllerName(lane.controllers.front()):lane.ccSummary);
        lane.ccToggle.setEnabled(!lane.controllers.empty());
        lane.ccToggle.setToggleState(lane.ccOpen(),juce::dontSendNotification);
        for(std::size_t i=0;i<lane.extraCCToggles.size();++i){
            auto& button=*lane.extraCCToggles[i];
            button.setTitle("Collapse Pattern CC Tracks"+location);
            button.setDescription(patternControllerName(lane.controllers[i+1]));
            button.setToggleState(true,juce::dontSendNotification);
        }
    }
    void togglePatternCC(PatternKey key){
        auto& lane=*patternLanes.at(key);
        if(lane.controllers.empty())return;
        safely([&]{
            const auto expanded=!lane.ccOpen();
            if(!editor.document->setPatternControllerLanesExpanded(key.track,key.reference,key.display,expanded))return;
            if(!expanded&&patternCC&&patternCC->key==key)editor.clearSelection(false);
            editor.refreshDocument();
            auto& updated=*patternLanes.at(key);
            if(!expanded){
                const auto y=editor.getViewPositionY();
                const auto highest=std::max(0,updated.ccTop()-trackAreaTop());
                const auto lowest=std::min(highest,std::max(0,updated.ccTop()+ccSummaryHeight+scrollHeight-editor.getViewHeight()));
                editor.setVerticalPosition(std::clamp(y,lowest,highest));
            }
            if(editor.changed)editor.changed();
            const auto focus=SequenceDisclosureButton::Reference(&updated.ccToggle);
            juce::MessageManager::callAsync([focus]{
                if(focus)focus->focusNativeInput();
            });
        });
    }
    const PatternLane* focusedPatternCC() const {
        if(!patternCC||editor.kind_!=Selection::curve)return nullptr;
        const auto lane=patternLanes.find(patternCC->key);
        if(lane==patternLanes.end()||!lane->second->expanded||!lane->second->ccOpen())return nullptr;
        return lane->second.get();
    }
    const dm::StyleCurve* selectedPatternCurve() const {
        const auto* lane=focusedPatternCC();
        if(!lane||!patternCC->curve||*patternCC->curve>=lane->part->curves.size())return nullptr;
        return &lane->part->curves[*patternCC->curve];
    }
    std::optional<dm::CurveRef> patternCurveRef() const {
        const auto* item=selectedPatternCurve();
        if(!item)return {};
        auto curve=item->curve;
        curve.channel=focusedPatternCC()->channel;
        return dm::CurveRef{curve,patternCC->key.track,*patternCC->curve,music::supportedCurve(curve)};
    }
    std::optional<music::Controller> patternCCController() const {
        return focusedPatternCC()?std::optional(patternCC->controller):std::nullopt;
    }
    void clearPatternCC(){
        patternCC.reset();patternCurveArmed=false;
        if(gesture==Gesture::drawPatternCurve){gesture=Gesture::none;previewCurve.reset();}
    }
    void editPatternCurve(dm::StyleCurve value){
        if(!selectedPatternCurve())return;
        const auto key=patternCC->key;
        const auto index=*patternCC->curve;
        editPatternPart(key,"Pattern Controller Curve",[&](auto& payload,auto part){
            dm::changeStyleCurve(payload,part,index,value);
        });
    }
    std::optional<PatternCC> patternCCAt(int y) const {
        for(const auto& [key,lane]:patternLanes){
            if(!lane->expanded||!lane->ccOpen()||y<lane->ccTop())continue;
            auto bottom=lane->ccTop();
            for(const auto controller:lane->controllers){
                bottom+=lane->controllerHeight(controller);
                if(y<bottom)return PatternCC{key,controller,{}};
            }
        }
        return {};
    }
    int patternControllerTop(const PatternLane& lane,music::Controller controller) const {
        return lane.laneTop(static_cast<std::size_t>(std::ranges::find(lane.controllers,controller)-lane.controllers.begin()));
    }
    bool canDrawPatternCurve() const {
        const auto* lane=focusedPatternCC();
        return lane&&lane->visibleVariations&&music::supportedController(patternCC->controller);
    }
    void armPatternCurve(){
        if(!canDrawPatternCurve())return;
        patternCC->curve.reset();
        patternCurveArmed=true;
        focusTimelineInput();
        editor.notifySelection();
    }
    void showPatternCCMenu(IntPoint point) {
        constexpr int draw=1,properties=2;
        desktop::MenuModel menu;
        const auto add=[&](int id,const char* text,const char* shortcut,bool enabled=false){
            desktop::MenuModel::Item item(TRANS(text));
            item.itemID=id;item.shortcutKeyDescription=shortcut;item.isEnabled=enabled;
            menu.addItem(std::move(item));
        };
        add(3,"Cut","Ctrl+X");add(4,"Copy","Ctrl+C");add(5,"Paste","Ctrl+V");
        add(6,"Select All","Ctrl+A");
        menu.addSeparator();
        add(7,"Add New CC Track...","");add(8,"Delete CC Track","");add(9,"Merge Variations","");
        menu.addSeparator();
        add(draw,"Draw Curve","⌥↩",canDrawPatternCurve());
        add(10,"Delete","Del");add(11,"Convert to Single Curve","");
        menu.addSeparator();
        add(properties,"Properties","",bool(editor.requestProperties));
        const auto perform=[safe=Reference(this)](int id){
            if(!safe||!safe->focusedPatternCC())return;
            if(id==draw)safe->armPatternCurve();
            if(id==properties&&safe->editor.requestProperties)safe->editor.requestProperties();
        };
        openTrackContextMenu(point, menu, {.standard=true,.minimumWidth=255,.fontHeight=13}, perform);
    }
    void selectPatternCC(PatternCC target,const PointerInput& e){
        const bool armed=patternCurveArmed&&patternCC&&patternCC->key==target.key&&patternCC->controller==target.controller;
        editor.clearSelection(false);
        patternCC=target;
        editor.kind_=Selection::curve;
        const auto& lane=*patternLanes.at(target.key);
        const auto top=patternControllerTop(lane,target.controller);
        const auto height=lane.controllerHeight(target.controller);
        const auto length=editor.document->segment().length;
        const auto tick=time(e.position.x);
        const bool inScore=e.x>=headerWidth()&&tick>=0&&tick<length;
        if(inScore){
            editor.cursor=tick;
            if(armed&&!e.mods.isPopupMenu()){
                originalCurve={};
                originalCurve.controller=target.controller;
                originalCurve.channel=lane.channel;
                originalCurve.time=tick;
                originalCurve.duration=1;
                originalCurve.shape=4;
                originalCurve.flags=1;
                originalCurve.reset=0;
                originalCurve.start=originalCurve.end=static_cast<std::int16_t>(curveValueAt(top,target.controller,e.position.y,height));
                curveTop=top;
                curveLaneHeight=height;
                gesture=Gesture::drawPatternCurve;
                patternCurveArmed=true;
            }else{
                const auto& curves=lane.part->curves;
                for(std::size_t i=curves.size();i>0;--i){
                    const auto& item=curves[i-1];
                    const auto& curve=item.curve;
                    if(curve.controller!=target.controller||!(item.variations&lane.visibleVariations)||
                        e.position.x<x(curve.time)-2||e.position.x>x(curve.time+curve.duration)+2)continue;
                    const auto fraction=curve.duration>0?(tick-curve.time)/static_cast<double>(curve.duration):1.0;
                    const auto value=curveY(top,target.controller,juce::roundToInt(music::curveValue(curve,fraction)),height);
                    const auto zero=curveY(top,target.controller,0,height);
                    if(e.position.y<std::min(value,zero)-3||e.position.y>std::max(value,zero)+3)continue;
                    patternCC->curve=i-1;
                    break;
                }
            }
        }
        editor.notifySelection();
        if(e.mods.isPopupMenu())showPatternCCMenu(e.getScreenPosition());
    }
    std::optional<PatternKey> patternSwitchAt(int y) const {
        for(const auto& [key,lane]:patternLanes)
            if(lane->expanded&&lane->part&&y>=lane->switchTop()&&y<lane->ccTop())return key;
        return {};
    }
    const PatternLane* focusedPatternSwitch() const {
        if(!patternSwitch||editor.kind_!=Selection::patternSwitch)return nullptr;
        const auto found=patternLanes.find(patternSwitch->key);
        return found!=patternLanes.end()&&found->second->expanded&&found->second->part?found->second.get():nullptr;
    }
    const dm::StyleSwitchPoint* patternSwitchAtGrid(const PatternLane& lane,std::int32_t grid) const {
        const auto& items=lane.part->switchPoints;
        const auto found=std::ranges::lower_bound(items,grid,{},&dm::StyleSwitchPoint::grid);
        return found!=items.end()&&found->grid==grid?&*found:nullptr;
    }
    std::uint32_t patternSwitchMask(std::int32_t grid) const {
        const auto found=patternSwitch->masks.find(grid);
        return found==patternSwitch->masks.end()?0:found->second;
    }
    std::vector<dm::StyleSwitchPoint> selectedPatternSwitches() const {
        std::vector<dm::StyleSwitchPoint> result;
        const auto* lane=focusedPatternSwitch();
        if(!lane)return result;
        for(const auto& point:lane->part->switchPoints){
            const auto mask=patternSwitchMask(point.grid);
            if(point.variations()&mask)
                result.push_back({point.grid,point.enter&mask,point.exit&mask,point.enterChord&mask,point.exitChord&mask});
        }
        return result;
    }
    std::optional<Tick> patternSwitchStatusTime() const {
        if(const auto* lane=focusedPatternSwitch())
            for(const auto& point:lane->part->switchPoints)
                if(point.variations()&patternSwitchMask(point.grid))return dm::styleGridTime(lane->part->meter,point.grid);
        return {};
    }
    void setPatternSwitches(const std::vector<dm::StyleSwitchPoint>& values) {
        const auto* lane=focusedPatternSwitch();
        if(!lane||values.empty())return;
        const auto key=patternSwitch->key;
        std::vector<dm::StyleSwitchPoint> updated;
        updated.reserve(values.size());
        for(const auto& value:values){
            const auto* existing=patternSwitchAtGrid(*lane,value.grid);
            const auto current=existing?*existing:dm::StyleSwitchPoint{value.grid};
            const auto keep=~patternSwitchMask(value.grid);
            updated.push_back({value.grid,(current.enter&keep)|value.enter,(current.exit&keep)|value.exit,
                (current.enterChord&keep&~value.enter)|value.enterChord,(current.exitChord&keep&~value.exit)|value.exitChord});
        }
        editPatternPart(key,"Pattern Variation Switch Point",[&](auto& payload,auto part){
            for(const auto& point:updated)dm::setStyleSwitchPoint(payload,part,point);
        });
        if(patternSwitch&&patternSwitch->key==key){
            for(const auto& value:values){
                if(value.variations())patternSwitch->masks[value.grid]=value.variations();
                else patternSwitch->masks.erase(value.grid);
            }
            editor.notifySelection();
        }
    }
    void deleteSelectedPatternSwitches(){
        auto points=selectedPatternSwitches();
        for(auto& point:points)point=dm::StyleSwitchPoint{point.grid};
        setPatternSwitches(points);
    }
    bool patternSwitchInSelectionRange(const PatternLane& lane,const dm::StyleSwitchPoint& point) const {
        if(!(point.variations()&lane.visibleVariations))return false;
        const auto tick=dm::styleGridTime(lane.part->meter,point.grid);
        return tick>=0&&tick<editor.document->segment().length;
    }
    bool canSelectAllPatternSwitches() const {
        const auto* lane=focusedPatternSwitch();
        return lane&&std::ranges::any_of(lane->part->switchPoints,[&](const auto& point){
            return patternSwitchInSelectionRange(*lane,point);
        });
    }
    void selectAllPatternSwitches(){
        const auto* lane=focusedPatternSwitch();
        if(!lane)return;
        patternSwitch->masks.clear();
        for(const auto& point:lane->part->switchPoints)
            if(patternSwitchInSelectionRange(*lane,point))patternSwitch->masks.emplace(point.grid,point.variations());
        editor.notifySelection();
    }
    bool canInsertPatternSwitch() const {
        const auto* lane=focusedPatternSwitch();
        if(!lane||!lane->visibleVariations)return false;
        const auto time=dm::styleGridTime(lane->part->meter,patternSwitch->grid);
        return time>=0&&time<editor.document->segment().length;
    }
    void insertPatternSwitch(int type) {
        if(!canInsertPatternSwitch())return;
        const auto& lane=*focusedPatternSwitch();
        const auto mask=lane.visibleVariations;
        const auto enter=type%3!=2?mask:0u;
        const auto exit=type%3!=1?mask:0u;
        const auto chord=type>=3;
        const auto grid=patternSwitch->grid;
        patternSwitch->masks.clear();
        if(const auto* point=patternSwitchAtGrid(lane,grid))patternSwitch->masks.emplace(grid,point->variations()&mask);
        editor.cursor=dm::styleGridTime(lane.part->meter,grid);
        setPatternSwitches({{grid,enter,exit,chord?enter:0u,chord?exit:0u}});
    }
    void showPatternSwitchMenu(IntPoint position) {
        desktop::MenuModel menu,insert;
        const auto add=[](desktop::MenuModel& target,int id,const char* title,bool enabled,const char* shortcut=""){
            desktop::MenuModel::Item item(TRANS(title));
            item.itemID=id;item.isEnabled=enabled;item.shortcutKeyDescription=shortcut;target.addItem(std::move(item));
        };
        constexpr const char* choices[]{"Enter and Exit","Enter","Exit",
            "Enter and Exit (Chord Trigger)","Enter (Chord Trigger)","Exit (Chord Trigger)"};
        for(int i=0;i<6;++i)add(insert,1+i,choices[i],true,i==0?"Ins":i==3?"Ctrl+Ins":"");
        add(menu,9,"Cut",false,"Ctrl+X");add(menu,10,"Copy",false,"Ctrl+C");add(menu,11,"Paste",false,"Ctrl+V");
        add(menu,12,"Select All",canSelectAllPatternSwitches(),"Ctrl+A");
        menu.addSeparator();
        menu.addSubMenu(TRANS("Insert Switch Point"),insert,canInsertPatternSwitch());
        add(menu,7,"Delete Switch Point(s)",patternSwitchStatusTime().has_value(),"Del");
        menu.addSeparator();
        add(menu,13,"Mark All",false);add(menu,14,"Mark Range",false);
        add(menu,15,"Unmark All",false);add(menu,16,"Unmark Range",false);
        menu.addSeparator();
        add(menu,17,"Merge Variations",false);
        menu.addSeparator();
        add(menu,8,"Properties",bool(editor.requestProperties));
        const auto perform=[safe=Reference(this)](int id){
            if(!safe||!safe->focusedPatternSwitch())return;
            if(id>=1&&id<=6)safe->insertPatternSwitch(id-1);
            if(id==7)safe->deleteSelectedPatternSwitches();
            if(id==8&&safe->editor.requestProperties)safe->editor.requestProperties();
            if(id==12)safe->selectAllPatternSwitches();
        };
        openTrackContextMenu(position, menu,
            {.standard=true,.minimumWidth=247,.fontHeight=13,.escapeClosesMenu=true}, perform);
    }
    int patternSwitchWidth(const PatternLane& lane,std::int32_t grid) const {
        const auto meter=lane.part->meter;
        if(grid==INT32_MAX)return 3;
        const auto width=(dm::styleGridTime(meter,grid+1)-dm::styleGridTime(meter,grid))/ticksPerPixel();
        return std::clamp(juce::roundToInt(width),3,12);
    }
    void selectPatternSwitch(PatternKey key,const PointerInput& e) {
        const auto& lane=*patternLanes.at(key);
        const auto meter=lane.part->meter;
        const auto length=editor.document->segment().length;
        const auto tick=e.x>=headerWidth()?time(e.position.x):editor.cursor;
        auto grid=dm::nearestStyleGrid(meter,tick);
        std::uint32_t mask=0;
        if(e.x>=headerWidth()&&tick>=0&&tick<length){
            for(const auto& point:lane.part->switchPoints){
                const auto column=gridX(dm::styleGridTime(meter,point.grid));
                const auto visible=point.variations()&lane.visibleVariations;
                if(visible&&e.x>=column&&e.x<column+patternSwitchWidth(lane,point.grid)){
                    grid=point.grid;mask=visible;break;
                }
            }
            editor.cursor=mask?dm::styleGridTime(meter,grid):tick;
        }
        if(e.mods.isPopupMenu()&&mask&&focusedPatternSwitch()&&patternSwitch->key==key&&patternSwitchMask(grid)){
            patternSwitch->grid=grid;
        }else{
            editor.clearSelection(false);
            editor.kind_=Selection::patternSwitch;
            patternSwitch=PatternSwitchSelection{key,grid,{}};
            if(mask)patternSwitch->masks.emplace(grid,mask);
        }
        editor.notifySelection();
        if(e.mods.isPopupMenu())showPatternSwitchMenu(e.getScreenPosition());
    }
    void clearPatternSwitch(){patternSwitch.reset();}
    void showPatternNoteDialog(PatternKey key,bool velocity){
        const auto* title=velocity?"Edit Velocity":"Quantize";
        const auto* message=velocity?"Scale the selected Pattern notes.":
            "Move the selected Pattern notes to the nearest grid point.";
        const auto apply=[safe=Reference(this),
                          key,velocity,revision=editor.document->revision(),title](int percent){
            if(!safe||safe->editor.document->revision()!=revision||!safe->patternLanes.contains(key))return;
            const auto& lane=*safe->patternLanes.at(key);
            if(percent<1||percent>400){
                if(safe->editor.failure)safe->editor.failure("Velocity scale must be 1–400%.");
                return;
            }
            if(!lane.part||!lane.roll||lane.roll->selection().empty())return;
            const auto selected=lane.roll->selection();
            auto notes=lane.part->notes;
            safe->editPatternPart(key,title,[&](auto& payload,auto part){
                for(const auto index:selected){
                    auto& note=notes.at(index);
                    if(velocity)note.velocity=static_cast<std::uint8_t>(
                        std::clamp(static_cast<int>(std::lround(note.velocity*percent/100.0)),1,127));
                    else {
                        note.grid=dm::nearestStyleGrid(lane.part->meter,
                            dm::styleGridTime(lane.part->meter,note.grid)+note.offset);
                        note.offset=0;
                    }
                    dm::changeStyleNote(payload,part,index,note);
                }
            });
        };
        if(velocity){
            desktop::TextChoiceContent::Form form{350,200,{101,150,60,40},{177,150,84,40},title,message,"OK","Cancel",
                "Edit Velocity display unavailable","PRODUCER_PATTERN_VELOCITY_SURFACE_FAILURE","Pattern Velocity",false,true};
            std::vector<desktop::TextChoiceContent::Field> fields{{{35,104,280,22},"Velocity (%)",std::string("100")}};
            patternVelocitySheet_.show(editor.directEditorView(),title,true,
                [safe=Timeline::Reference(&editor),apply](std::optional<desktop::TextChoiceContent::Value> value){
                    if(safe)safe->focusEditor();
                    if(value)apply(juce::String(std::get<std::string>(value->front())).getIntValue());
                },std::move(form),std::move(fields));
        }else{
            if(auto dismiss=std::exchange(dismissPatternConfirmation_,{}))dismiss();
            desktop::ClassicMessageOptions options{title,message,desktop::MessageBoxIcon::none,{{"OK",1},{"Cancel",0}},0,0};
            desktop::showMessageWindow(editor.directEditorView(),std::move(options),
                [safe=Timeline::Reference(&editor),apply](int result){
                    if(safe)safe->focusEditor();
                    if(result==1)apply(100);
                },&dismissPatternConfirmation_);
        }
    }
    enum class PatternPartAction { add, deletePart, deleteTrack };
    bool openSelectedPatternPartDisplay() {
        const auto key=selectedPatternPart();
        if(!key)return false;
        showPatternPartDisplay(*key);
        return true;
    }
    void showPatternPartDisplay(PatternKey key) {
        using Action=PatternPartDisplayDialog::Action;
        if (patternDisplayDialog && patternDisplayDialog->active()) return;
        std::uint32_t first=0;
        bool hasRefs=false;
        for(const auto& [address,lane]:patternLanes)if(address.track==key.track&&lane->part){
            hasRefs=true;
            if(lane->channel<pchannelLimit)first=std::max(first,lane->channel+1);
        }
        auto safe=Reference(this);
        const auto matches=[track=key.track](const auto& entry,std::uint32_t channel){
            return entry.first.track==track&&entry.first.display==0&&entry.second->part&&entry.second->channel==channel;
        };
        patternDisplayDialog=std::make_unique<PatternPartDisplayDialog>(
            first,pchannelLimit,hasRefs,
            [safe](std::uint32_t channel){
                const auto number=juce::String(static_cast<juce::int64>(channel)+1);
                const auto name=safe&&safe->editor.pchannelName?safe->editor.pchannelName(channel):juce::String{};
                return (name.isNotEmpty()?name:number).toStdString();
            },
            [safe,matches](std::uint32_t channel){
                return safe?static_cast<std::size_t>(std::ranges::count_if(safe->patternLanes,
                    [&](const auto& entry){return matches(entry,channel);})):0;
            },
            [safe,key,matches,revision=editor.document->revision()](std::uint32_t channel,Action action,std::size_t reference) mutable {
                if(!safe||safe->editor.document->revision()!=revision)return false;
                const auto existing=safe->patternLanes.find({key.track,reference});
                if(action==Action::display&&(existing==safe->patternLanes.end()||!matches(*existing,channel)))return false;
                bool applied=false;
                safe->safely([&]{
                    std::optional<std::size_t> created;
                    const auto label=action==Action::create?"Add Pattern Part":action==Action::link?
                        "Link Pattern Part":"Add Pattern Part Display";
                    safe->editor.commit(label,[&](auto& root){
                        auto& payload=dm::patternTrackAt(root,key.track);
                        if(action==Action::create){
                            created=dm::addEmbeddedPatternPart(payload,channel);
                            return;
                        }
                        if(action==Action::link){
                            created=dm::linkEmbeddedPatternPart(payload,reference,channel);
                            return;
                        }
                        dm::addEmbeddedPatternDisplay(payload,reference,existing->second->visibleVariations);
                    });
                    revision=safe->editor.document->revision();
                    if(created){
                        const PatternKey added{key.track,*created};
                        if(const auto lane=safe->patternLanes.find(added);lane!=safe->patternLanes.end()){
                            safe->selectPatternHeader(added);
                            safe->revealPatternLane(*lane->second);
                        }
                    }
                    applied=true;
                });
                return applied;
            },
            [safe,key,matches](Action action,std::uint32_t channel){
                std::vector<PatternPartChoice> choices;
                if(!safe)return choices;
                if(action==Action::display){
                    for(const auto& entry:safe->patternLanes)if(matches(entry,channel)){
                        const auto& lane=*entry.second;
                        choices.push_back({entry.first.reference,lane.name.isEmpty()?"Unnamed":lane.name.toStdString()});
                    }
                    return choices;
                }
                safe->safely([&]{
                    const auto view=dm::inspectStyle(dm::patternTrackAt(safe->editor.document->root(),key.track));
                    const auto& patternName=view.patterns.at(0).name;
                    for(const auto address:safe->patternDisplayOrder){
                        if(address.track!=key.track||address.display!=0)continue;
                        const auto& lane=*safe->patternLanes.at(address);
                        if(!lane.part)continue;
                        choices.push_back({address.reference,(juce::String(patternName.empty()?"Pattern":patternName)+
                            ": "+lane.name+"("+juce::String(static_cast<juce::int64>(lane.channel)+1)+")").toStdString()});
                    }
                });
                return choices;
            });
        patternDisplayDialog->show(editor.directEditorView(),
            centredEditorDialog(PatternPartDisplayDialog::width,PatternPartDisplayDialog::height),
            [safe]{if(safe)safe->editor.focusEditor();});
    }
    void showPatternPartDialog(PatternKey key,PatternPartAction action){
        if(action==PatternPartAction::add){showPatternPartDisplay(key);return;}
        const bool track=action==PatternPartAction::deleteTrack;
        const bool sharedDisplay=patternLanes.contains({key.track,key.reference,1});
        const auto* title=track?"Delete Track(s)":"Delete Pattern Part(s)";
        const auto* message=track?"Delete the selected Pattern Track?":sharedDisplay?
            "Delete the selected Pattern Part display?":"Delete the selected Pattern Part reference?";
        const auto finish=[safe=Reference(this),
                           key,track,revision=editor.document->revision()](int result){
            if(!safe||result!=1||safe->editor.document->revision()!=revision)return;
            safe->safely([&]{
                if(track){
                    if(safe->editor.deletePatternTrack)safe->editor.deletePatternTrack(key.track);
                    return;
                }
                safe->editor.commit("Delete Pattern Part",[&](auto& root){
                    auto& payload=dm::patternTrackAt(root,key.track);
                    dm::deleteEmbeddedPatternDisplay(payload,key.reference,key.display);
                });
            });
        };
        if(auto dismiss=std::exchange(dismissPatternConfirmation_,{}))dismiss();
        desktop::ClassicMessageOptions options{title,message,desktop::MessageBoxIcon::none,{{"Delete",1},{"Cancel",0}},0,0};
        desktop::showMessageWindow(editor.directEditorView(),std::move(options),
            finish,&dismissPatternConfirmation_);
    }
    void showPatternMenu(PatternKey key,IntPoint point){
        enum { insert=1,merge,expanded,collapsed,zoomIn,zoomOut,properties,unlink,addPart,deletePart,deleteTracks,snapBase=10000 };
        const auto& lane=*patternLanes.at(key);
        const bool hasSelection=lane.roll&&!lane.roll->selection().empty(),editable=bool(lane.part);
        desktop::MenuModel menu;
        const auto add=[&](int id,const char* label,const char* shortcut,bool enabled=true){
            desktop::MenuModel::Item item(TRANS(label));
            item.itemID=id;
            item.isEnabled=enabled;
            item.shortcutKeyDescription=shortcut;
            menu.addItem(std::move(item));
        };
        add(editCut,"Cut","Ctrl+X",false);
        add(editCopy,"Copy","Ctrl+C",false);
        editor.addPasteMenu(menu,EditorClipboard{},"Ctrl+V");
        add(editSelectAll,"Select All","Ctrl+A",lane.roll&&lane.roll->hasVisibleNotes());
        menu.addSeparator();
        add(insert,"Insert Note","Ins",editable&&lane.visibleVariations!=0);
        add(editDelete,"Delete Note(s)","Del",hasSelection);
        menu.addSeparator();
        add(editQuantize,"Quantize...","Ctrl+Q",editable);
        add(editVelocity,"Edit Velocity...","Ctrl+L",editable);
        desktop::MenuModel snapMenu;
        for(const auto& choice:snapChoices)if(choice.shortcut)
            snapMenu.addItem(snapBase+choice.id,TRANS(choice.label),true,choice.id==snapChoice());
        menu.addSubMenu(TRANS("Snap To"),snapMenu);
        add(merge,"Merge Variations","",editable&&std::popcount(lane.visibleVariations)>1);
        menu.addSeparator();
        desktop::MenuModel views;
        views.addItem(expanded,TRANS("Expanded"),editable,lane.expanded);
        views.addItem(collapsed,TRANS("Collapsed"),editable,!lane.expanded);
        auto viewsItem=desktop::MenuModel::Item("Views");
        viewsItem.subMenu=std::make_unique<desktop::MenuModel>(std::move(views));
        viewsItem.shortcutKeyDescription="H";
        menu.addItem(std::move(viewsItem));
        add(zoomIn,"Zoom In","A",editable&&(!lane.roll||lane.roll->canZoomPitch(true)));
        add(zoomOut,"Zoom Out","Z",editable&&(!lane.roll||lane.roll->canZoomPitch(false)));
        menu.addSeparator();
        add(addPart,"Add Pattern Part(s)...","Ctrl+Shift+Ins");
        add(deletePart,"Delete Pattern Part(s)","Ctrl+Shift+Del",editable);
        add(unlink,"Unlink Part Reference","",lane.linked);
        menu.addSeparator();
        add(editAddTracks,"Add Track(s)...","Ctrl+Ins",bool(editor.invokeCommand));
        add(deleteTracks,"Delete Track(s)","Ctrl+Del",bool(editor.deletePatternTrack));
        menu.addSeparator();
        add(properties,"Properties","",bool(editor.requestProperties));
        const auto perform=[safe=Reference(this),key,revision=editor.document->revision()](int id){
            if(!safe||!id||safe->editor.document->revision()!=revision||!safe->patternLanes.contains(key))return;
            auto& lane=*safe->patternLanes.at(key);
            auto& editor=safe->editor;
            if(id==properties&&editor.requestProperties)editor.requestProperties();
            else if(id==editAddTracks&&editor.invokeCommand)editor.invokeCommand(id);
            else if(id==editSelectAll&&lane.roll)lane.roll->selectAll();
            else if(id==editDelete&&lane.roll)lane.roll->deleteSelected();
            else if(id==editQuantize||id==editVelocity)safe->showPatternNoteDialog(key,id==editVelocity);
            else if(id==addPart)safe->showPatternPartDialog(key,PatternPartAction::add);
            else if(id==deletePart)safe->showPatternPartDialog(key,PatternPartAction::deletePart);
            else if(id==deleteTracks)safe->showPatternPartDialog(key,PatternPartAction::deleteTrack);
            else if(id==unlink)safe->safely([&]{
                editor.commit("Unlink Pattern Part",[&](auto& root){
                    dm::unlinkEmbeddedPatternPart(dm::patternTrackAt(root,key.track),key.reference);
                });
            });
            else if(id==merge&&lane.part){
                const auto mask=lane.visibleVariations;
                const auto notes=lane.part->notes;
                safe->editPatternPart(key,"Merge Pattern Variations",[&](auto& payload,auto part){
                    for(std::size_t i=0;i<notes.size();++i){
                        auto note=notes[i];
                        if((note.variations&mask)==0||(note.variations&mask)==mask)continue;
                        note.variations|=mask;
                        dm::changeStyleNote(payload,part,i,note);
                    }
                });
            }
            else if(id==expanded||id==collapsed){
                if(lane.expanded!=(id==expanded))safe->togglePattern(key);
            }
            else if(id==insert||id==zoomIn||id==zoomOut){
                if(!lane.expanded)safe->togglePattern(key);
                if(!lane.roll)return;
                if(id==insert)safe->insertPatternNote(key);
                else {
                    lane.roll->zoomPitch(id==zoomIn);
                    safe->positionControls();
                }
            }
            else if(id>=snapBase)safe->selectSnap(id-snapBase);
        };
        openTrackContextMenu(point, menu,
            {.standard=true,.minimumWidth=286,.fontHeight=11,.escapeClosesMenu=true}, perform);
    }
    void selectPart(PartKey key,bool reveal) {
        if(!parts.contains(key))return;
        activate(key);selectHeader(key.first);
        if(reveal){
            parts.at(key)->expanded=true;
            editor.resized();
            revealPart(*parts.at(key));
        }
        focusTimelineInput();
    }
    struct PartInstrumentChanges {
        bool sequenceNames=false;
        bool pianoKeys=false;
    };
    PartInstrumentChanges updatePartInstruments() {
        if(editor.document->kind()!=dm::Kind::segment)return {};
        const auto at=editor.playhead_.value_or(editor.cursor);
        const auto revision=editor.document->revision();
        const bool revisionChanged=bandDisplayRevision!=revision;
        if(!revisionChanged&&bandDisplayTime==at)return {};
        bandDisplayRevision=revision;bandDisplayTime=at;
        const auto& bands=editor.document->segment().bands;
        const auto instrumentAt=[&](std::uint32_t groups,std::uint32_t channel)->const dm::BandInstrument*{
            const auto* band=dm::activeBand(bands,at,groups,channel);
            if(!band)return nullptr;
            const auto instrument=std::ranges::find(band->band.instruments,channel,&dm::BandInstrument::pchannel);
            return &*instrument;
        };
        const auto dlsPatch=[&](const dm::BandInstrument& instrument){
            return instrument.collection&&editor.dlsPatchDisplay?editor.dlsPatchDisplay(instrument):desktop::BandDlsPatchDisplay{};
        };
        const auto displayName=[&](const dm::BandInstrument& instrument,const desktop::BandDlsPatchDisplay& dls){
            if(dls.name.isNotEmpty())return dls.name;
            if(editor.bandGmSounds){
                const auto name=desktop::bandGmSoundName(instrument,editor.bandGmSounds(instrument.pchannel));
                if(name.isNotEmpty())return name;
            }
            return desktop::bandPatchName(instrument);
        };
        PartInstrumentChanges changes;
        for(const auto& [key,row]:parts){
            const auto* instrument=instrumentAt(row->info.groups,key.second);
            auto name=TRANS("No Instrument");
            auto percussion=key.second%16==9;
            if(instrument){
                if(revisionChanged||row->displayedInstrument!=instrument){
                    changes.pianoKeys=true;
                    row->dlsPatch=dlsPatch(*instrument);
                    row->displayedInstrument=instrument;
                }
                name=displayName(*instrument,row->dlsPatch);
                percussion=(instrument->patch&0x80000000u)!=0;
            }else{
                changes.pianoKeys|=row->displayedInstrument!=nullptr;
                row->displayedInstrument=nullptr;
                row->dlsPatch={};
            }
            row->percussion=percussion;
            changes.sequenceNames|=row->controls.instrument.getButtonText()!=name;
            row->controls.showInstrument(TRANS("Choose Instrument")+", PChannel "+juce::String(key.second+1),name,
                instrument||(editor.canChooseHalionProgram&&editor.canChooseHalionProgram(key.second)));
        }
        for(auto& [key,lane]:patternLanes){
            const auto* instrument=lane->part?instrumentAt(lane->groups,lane->channel):nullptr;
            if(revisionChanged||lane->displayedInstrument!=instrument){
                changes.pianoKeys=true;
                lane->displayedInstrument=instrument;
                lane->dlsPatch=instrument?dlsPatch(*instrument):desktop::BandDlsPatchDisplay{};
                lane->instrumentName=instrument?displayName(*instrument,lane->dlsPatch):juce::String{};
                lane->percussion=instrument?(instrument->patch&0x80000000u)!=0:lane->channel%16==9;
            }
            lane->controls.showInstrument(TRANS("Choose Pattern Instrument")+", PChannel "+juce::String(lane->channel+1),
                instrument?lane->instrumentName:TRANS("No Instrument"),
                lane->part&&(instrument||(editor.canChooseHalionProgram&&editor.canChooseHalionProgram(lane->channel))));
        }
        return changes;
    }
    void invalidatePartInstruments(){
        bandDisplayRevision=UINT64_MAX;
        for(auto& [key,row]:parts)row->displayedInstrument=nullptr;
        for(auto& [key,lane]:patternLanes){
            lane->displayedInstrument=nullptr;
            lane->instrumentName={};
        }
    }
    std::optional<InstrumentTarget> instrumentTarget(const InstrumentPartKey& key) {
        if(const auto* sequence=std::get_if<PartKey>(&key)){
            const auto found=parts.find(*sequence);
            if(found==parts.end())return {};
            return InstrumentTarget{found->second->info.groups,sequence->second,found->second->controls};
        }
        const auto found=patternLanes.find(std::get<PatternKey>(key));
        if(found==patternLanes.end()||!found->second->part)return {};
        return InstrumentTarget{found->second->groups,found->second->channel,found->second->controls};
    }
    void selectInstrumentPart(const InstrumentPartKey& key) {
        if(const auto* sequence=std::get_if<PartKey>(&key))selectPart(*sequence,false);
        else selectPatternHeader(std::get<PatternKey>(key));
    }
    void showPartPatchMenu(InstrumentPartKey key,std::optional<IntPoint> anchor={}){
        const auto target=instrumentTarget(key);
        if(!target)return;
        const auto channel=target->channel;
        const auto at=editor.playhead_.value_or(editor.cursor);
        const auto revision=editor.document->revision();
        const auto* band=dm::activeBand(editor.document->segment().bands,at,target->groups,channel);
        const bool defaultPercussion=channel%16==9;
        auto current=dm::BandInstrument{};
        current.patch=defaultPercussion?0x80000000u:0u;
        current.pchannel=channel;
        if(band)current=*std::ranges::find(band->band.instruments,channel,&dm::BandInstrument::pchannel);
        const auto patch=current.patch;
        const bool percussion=(patch&0x80000000u)!=0;
        auto& instrument=target->controls.instrument;
        std::vector<std::uint32_t> patches;
        auto menu=desktop::bandPatchMenu(percussion,patches,editor.bandGmSounds?editor.bandGmSounds(channel):desktop::BandSoundNames{},
            editor.canChooseHalionProgram&&editor.canChooseHalionProgram(channel));
        const auto apply=[safe=Reference(this),key,at,revision](const char* label,
                const auto& assign){
            if(!safe)return;
            const auto target=safe->instrumentTarget(key);
            if(!target)return;
            safe->safely([&]{
                if(safe->editor.document->revision()!=revision)
                    throw std::runtime_error("The Segment changed. Reopen the instrument menu.");
                safe->selectInstrumentPart(key);
                safe->editPartInstrument(target->groups,target->channel,at,label,assign);
            });
        };
        const auto perform=[safe=Reference(this),apply,current=std::move(current),patches=std::move(patches)](int id){
            if(!safe||id<=0)return;
            if(id==desktop::bandHalionProgram){
                if(safe->editor.chooseHalionProgram)safe->editor.chooseHalionProgram(current,[apply](auto reference,int gmNumber){
                    apply("Choose HALion Program",[&](auto& target,std::size_t row){
                        auto value=dm::inspectBand(target).instruments.at(row);
                        desktop::setHalionBandProgram(value,std::move(reference),gmNumber);
                        dm::changeBandInstrument(target,row,value);
                    });
                });
                return;
            }
            if(id==desktop::bandOtherDls){
                if(safe->editor.chooseDlsInstrument)safe->safely([&]{
                    safe->editor.chooseDlsInstrument(current.patch,[apply](const auto& collection,std::size_t instrument){
                        apply("Assign DLS Instrument",[&](auto& target,std::size_t row){
                            dm::assignBandCollection(target,row,collection,instrument);
                        });
                    });
                });
                return;
            }
            if(static_cast<std::size_t>(id)>patches.size())return;
            const auto selected=patches[static_cast<std::size_t>(id-1)];
            apply("Choose Band Instrument",[selected](auto& target,std::size_t row){
                auto value=dm::inspectBand(target).instruments.at(row);
                desktop::setStandardBandPatch(value,selected);
                dm::changeBandInstrument(target,row,value);
            });
        };
        if(!editor.nativeContextMenu_)editor.nativeContextMenu_=std::make_unique<desktop::ClassicContextMenu>();
        if(auto* view=instrument.nativeView();!anchor&&view){
            desktop::openBandPatchMenu(*editor.nativeContextMenu_,view,
                {0,0,static_cast<float>(instrument.getWidth()),static_cast<float>(instrument.getHeight())},menu,percussion,perform);
            return;
        }
        auto* host = editor.directEditorView();
        if (!host) return;
        auto area=instrument.getBounds().translated(0,-editor.getViewPositionY()).toFloat();
        if (anchor) {
            const auto local = desktop::NativeAppKitWindow::viewPointFromScreen(host,
                {static_cast<float>(anchor->x), static_cast<float>(anchor->y)});
            area = {local.x, local.y, 1, 1};
        }
        desktop::openBandPatchMenu(*editor.nativeContextMenu_, host, area, menu, percussion, perform);
    }
    void showPartInstruments(InstrumentPartKey key,std::optional<IntPoint> anchor={}){
        const auto target=instrumentTarget(key);
        if(!target)return;
        const auto& bands=editor.document->segment().bands;
        const auto* event=dm::activeBand(bands,editor.playhead_.value_or(editor.cursor),target->groups,target->channel);
        const auto address=event?std::optional(event->address):std::nullopt;
        auto& button=target->controls.bandActions;
        desktop::MenuModel menu;
        menu.addItem(1,TRANS("Open Band Editor"),address.has_value());
        menu.addItem(2,TRANS("Insert New Instrument"),editor.document->segment().length>0);
        menu.addItem(3,TRANS("Locate Band"),address.has_value());
        if(const auto* part=std::get_if<PartKey>(&key)){
            const auto& tracks=editor.document->segment().articulations;
            const auto lane=std::ranges::find(tracks,part->first,&dm::SequenceArticulationTrack::track);
            const bool registered=lane!=tracks.end()&&std::ranges::any_of(lane->articulations.definitions,[&](const auto& item){
                return item.pchannel==part->second;
            });
            if(registered||(editor.canChooseHalionProgram&&editor.canChooseHalionProgram(part->second))){
                menu.addSeparator();
                menu.addItem(4,TRANS("Sequence Articulations..."));
            }
        }
        const auto perform=[safe=Reference(this),key,address](int id){
            if(!safe||!id)return;
            const auto target=safe->instrumentTarget(key);
            if(!target)return;
            safe->safely([&]{
                safe->selectInstrumentPart(key);
                if(id==1&&address&&safe->editor.openBand)safe->editor.openBand(*address,target->channel);
                else if(id==2)safe->insertPartInstrument(target->groups,target->channel);
                else if(id==3&&address)safe->locateBand(*address);
                else if(id==4)if(const auto* part=std::get_if<PartKey>(&key))safe->editArticulations(*part,target->groups);
            });
        };
        constexpr desktop::ClassicContextMenu::Style style{.standard=true,.minimumWidth=214,.fontHeight=13};
        constexpr auto name="Part Band actions menu";
        constexpr auto failure="PRODUCER_BAND_CONTEXT_MENU_SURFACE_FAILURE";
        if(anchor)
            openTrackContextMenu(*anchor, menu, style, perform, name, failure);
        else{
            if(!editor.nativeContextMenu_)editor.nativeContextMenu_=std::make_unique<desktop::ClassicContextMenu>();
            if(auto* view=button.nativeView())
                editor.nativeContextMenu_->openNative(view,{0,0,static_cast<float>(button.getWidth()),static_cast<float>(button.getHeight())},
                    menu,name,failure,style,[safe=InstrumentButton::Reference(&button)]{return safe&&safe->nativeView();},perform);
            else if (auto* host = editor.directEditorView()) {
                const auto area=button.getBounds().translated(0,-editor.getViewPositionY()).toFloat();
                editor.nativeContextMenu_->openNative(host,
                    area,menu,name,failure,style,
                    [safe=InstrumentButton::Reference(&button)] {return safe!=nullptr;},perform);
            }
        }
    }
    const dm::BandInstrument* articulationProgramAt(std::uint32_t pchannel,std::uint32_t groups,double position,
            const music::TempoMap& tempo) const {
        const dm::BandInstrument* selected=nullptr;
        auto latest=-std::numeric_limits<double>::infinity();
        for(const auto& band:editor.document->segment().bands){
            const auto seconds=band.milliseconds?band.physical/1000.0:tempo.seconds(band.physical);
            if(!(band.groups&groups)||seconds>position||seconds<latest)continue;
            const auto instrument=std::ranges::find(band.band.instruments,pchannel,&dm::BandInstrument::pchannel);
            if(instrument==band.band.instruments.end()||!(instrument->flags&1u))continue;
            selected=&*instrument;
            latest=seconds;
        }
        return selected&&selected->collection?nullptr:selected;
    }
    void editArticulations(PartKey part,std::uint32_t groups){
        if(articulationDialog&&articulationDialog->active())return;
        const auto& view=editor.document->segment();
        const auto lane=std::ranges::find(view.articulations,part.first,&dm::SequenceArticulationTrack::track);
        const auto milliseconds=(dm::trackFlags(editor.document->root(),part.first)&dm::trackClockTime)!=0;
        const music::TempoMap tempo(view.tempos);
        const auto at=std::clamp<Tick>(editor.cursor,0,std::max<Tick>(0,view.length-1));
        const auto inMilliseconds=[&](Tick tick){
            return static_cast<Tick>(std::llround(std::clamp(tempo.seconds(tick)*1000.0,0.0,double(INT32_MAX))));
        };
        using Window=desktop::SequenceArticulationWindow;
        Window::Context context{.pchannel=part.second,.programName=TRANS("No active HALion Program").toStdString(),
            .position=milliseconds?inMilliseconds(at):at,.limit=milliseconds?inMilliseconds(view.length):view.length,
            .milliseconds=milliseconds,.matchesProgram=[safe=Reference(this),part,groups,milliseconds,tempo]
            (const auto& definition,Tick point){
                if(!safe)return false;
                const auto* program=safe->articulationProgramAt(part.second,groups,
                    milliseconds?point/1000.0:tempo.seconds(point),tempo);
                return program&&dm::bandProgramKey(*program)==dm::bandProgramKey(definition.patch,
                    definition.program?&*definition.program:nullptr);
            }};
        if(editor.canChooseHalionProgram&&editor.canChooseHalionProgram(part.second))
            if(const auto* program=articulationProgramAt(part.second,groups,tempo.seconds(at),tempo)){
                context.currentProgram=Window::Definition{.pchannel=part.second,.patch=program->patch,
                    .program=program->halionProgram};
                const auto gm=editor.bandGmSounds?editor.bandGmSounds(part.second):desktop::BandSoundNames{};
                context.programName=desktop::bandPatchName(*program).toStdString();
                if(const auto name=desktop::bandGmSoundName(*program,gm);name.isNotEmpty())
                    context.programName=name.toStdString();
            }
        articulationDialog=std::make_unique<Window>(lane==view.articulations.end()?Window::Articulations{}:lane->articulations,
            std::move(context));
        if(!articulationDialog->show(editor.directEditorView(),[safe=Reference(this),track=part.first,
                revision=editor.document->revision()](auto edited){
            if(!safe)return;
            safe->safely([&]{
                if(safe->editor.document->revision()!=revision)
                    throw std::runtime_error("The Segment changed. Reopen Sequence Articulations.");
                safe->editor.commit("Edit Sequence Articulations",[&](auto& root){
                    dm::setSequenceArticulations(root,track,edited);
                });
            });
            safe->editor.focusEditor();
        }))articulationDialog.reset();
    }
    bool canEditNoteExpression(const dm::NoteRef& ref) const {
        if(editor.canChooseHalionProgram&&editor.canChooseHalionProgram(ref.note.channel))return true;
        return std::ranges::any_of(editor.document->segment().noteExpressions,[&](const auto& expression){
            return expression.track==ref.track&&expression.index==ref.index;
        });
    }
    void editNoteExpression(const dm::NoteRef& ref) {
        if((noteExpressionDialog&&noteExpressionDialog->active())||!canEditNoteExpression(ref))return;
        using Window=desktop::SequenceNoteExpressionWindow;
        const auto& view=editor.document->segment();
        std::vector<Window::Note> notes;
        const auto key=[](const auto& item){return std::pair{item.track,item.index};};
        for(const auto& candidate:view.notes){
            const auto& note=candidate.note;
            if(candidate.track!=ref.track||note.channel!=ref.note.channel||note.pitch!=ref.note.pitch||
                note.time>=ref.note.time+ref.note.duration||ref.note.time>=note.time+note.duration)continue;
            auto& item=notes.emplace_back(Window::Note{candidate.index,note,{}});
            const auto at=std::ranges::lower_bound(view.noteExpressions,key(candidate),{},key);
            if(at!=view.noteExpressions.end()&&key(*at)==key(candidate))item.points=at->points;
        }
        if(notes.empty())return;
        noteExpressionDialog=std::make_unique<Window>(std::move(notes),ref.index);
        if(!noteExpressionDialog->show(editor.directEditorView(),[safe=Reference(this),track=ref.track,
                revision=editor.document->revision()](auto edited){
            if(!safe)return;
            safe->safely([&]{
                if(safe->editor.document->revision()!=revision)
                    throw std::runtime_error("The Segment changed. Reopen Note Expression.");
                if(std::ranges::none_of(edited,&Window::Note::changed))return;
                safe->editor.commit("Edit Note Expression",[&](auto& root){
                    for(const auto& note:edited)if(note.changed)
                        dm::setSequenceNoteExpression(root,track,note.index,note.points);
                },revision);
            });
            safe->editor.focusEditor();
        }))noteExpressionDialog.reset();
    }
    void insertPartInstrument(std::uint32_t groups,std::uint32_t channel){
        const auto& view=editor.document->segment();
        if(view.length<=0)return;
        const auto at=std::clamp<Tick>(editor.cursor,0,view.length-1);
        if(const auto* event=dm::activeBand(view.bands,at,groups,channel)){
            if(editor.openBand)editor.openBand(event->address,channel);
            return;
        }
        const auto address=editPartInstrument(groups,channel,at,"Insert New Instrument",[](auto& band,std::size_t row){
            auto value=dm::inspectBand(band).instruments.at(row);
            value.flags|=3u;
            dm::changeBandInstrument(band,row,value);
        });
        if(address&&editor.openBand)editor.openBand(*address,channel);
    }
    std::optional<dm::BandAddress> editPartInstrument(std::uint32_t groups,std::uint32_t channel,Tick at,const char* label,
            const std::function<void(producer::formats::Chunk&,std::size_t)>& assign){
        const auto& view=editor.document->segment();
        const auto* existing=dm::activeBand(view.bands,at,groups,channel);
        if(!existing&&view.length<=0)return {};
        const auto position=std::clamp<Tick>(at,0,std::max<Tick>(0,view.length-1));
        if(!existing)existing=dm::activeBand(view.bands,position,groups);
        auto address=existing?existing->address:dm::BandAddress{};
        if(!existing){
            const auto track=std::find_if(view.tracks.begin(),view.tracks.end(),[groups](const auto& t){
                return t.classId==dm::bandTrackClass&&(t.groups&groups);
            });
            if(track!=view.tracks.end())address.track=track->index;
        }
        const auto createBand=!existing;
        const auto name=juce::String("Band")+juce::String(static_cast<int>(view.bands.size()));
        editor.commit(label,[&](auto& root){
            auto local=createBand?std::optional(dm::newBand(name.toStdString(),false)):std::nullopt;
            auto& band=local?*local:dm::bandAt(root,address);
            const auto instruments=dm::inspectBand(band).instruments;
            const auto found=std::ranges::find(instruments,channel,&dm::BandInstrument::pchannel);
            auto row=static_cast<std::size_t>(found-instruments.begin());
            if(found==instruments.end()){
                dm::BandInstrument instrument;
                instrument.pchannel=channel;
                instrument.patch=channel%16==9?0x80000000u:0u;
                instrument.volume=64;
                instrument.flags=0x1163;
                row=dm::insertBandInstrument(band,instrument);
            }
            assign(band,row);
            if(local){
                const bool newTrack=address.track==SIZE_MAX;
                if(newTrack)address.track=dm::addTrack(root,dm::TrackType::bands,groups);
                const auto meter=dm::trackMeter(dm::inspectSegment(root),address.track);
                const auto logical=meter.boundaryAtOrBefore(position,music::Pulse::beat);
                address.event=dm::setBandEvent(root,address.track,newTrack?std::optional<std::size_t>(0):std::nullopt,
                    logical,position,band);
            }
        });
        return address;
    }
    void locateBand(dm::BandAddress address){
        const auto& bands=editor.document->segment().bands;
        const auto event=std::find_if(bands.begin(),bands.end(),[&](const auto& item){return item.address==address;});
        if(event==bands.end())return;
        selectHeader(address.track);
        if(editor.isVertical()){
            editor.revealVerticalBand(address.track,event->logical);
            return;
        }
        const auto left=horizontal.getCurrentRangeStart();
        if(event->logical<editor.left_||event->logical>=left+horizontal.getCurrentRangeSize())
            revealTime(event->logical);
        const int y=rowY(address.track,dm::bandTrackClass);
        if(y<editor.getViewPositionY()+trackAreaTop()||y+bandTrackHeight>editor.getViewPositionY()+editor.getViewHeight()-scrollHeight)
            editor.setVerticalPosition(std::max(0,y-trackAreaTop()));
        repaint();
    }
    std::vector<dm::BandAddress> bandsInCell(std::size_t track,Tick begin,Tick end) const {
        std::vector<dm::BandAddress> result;
        for(const auto& band:editor.document->segment().bands)
            if(band.address.track==track&&band.logical>=begin&&band.logical<end)result.push_back(band.address);
        return result;
    }
    void selectBandCell(std::size_t track,Tick at){
        const auto& view=editor.document->segment();
        const auto [begin,end]=timingCell(dm::trackMeter(view,track),at,music::Pulse::beat);
        const auto choices=bandsInCell(track,begin,end);
        const auto previous=editor.selectedBand();
        const auto address=previous&&selectedContains(choices,*previous)?previous:
            (choices.empty()?std::nullopt:std::optional(choices.back()));
        editor.clearSelection(false);
        editor.header_=track;
        editor.kind_=Selection::band;
        editor.event_=std::pair(track,address?address->event:SIZE_MAX);
        bandCellStart=begin;
        editor.cursor=std::clamp<Tick>(at,0,view.length);
        editor.notifySelection();
    }
    void showBandCellMenu(std::size_t track,IntPoint screenPosition){
        const auto& view=editor.document->segment();
        const auto [begin,end]=timingCell(dm::trackMeter(view,track),bandCellStart,music::Pulse::beat);
        const auto choices=bandsInCell(track,begin,end);
        const auto selected=editor.selectedBand();
        constexpr int insert=1,cycle=2,properties=3,deleteTracks=4;
        const EditorClipboard empty;
        const auto& data=editor.clipboard?editor.clipboard():empty;
        desktop::MenuModel menu;
        const auto add=[&](int id,const char* title,juce::String shortcut,bool enabled){
            desktop::MenuModel::Item item(TRANS(title));
            item.itemID=id;
            item.shortcutKeyDescription=std::move(shortcut);
            item.isEnabled=enabled;
            menu.addItem(std::move(item));
        };
        const auto commandKey=[](char16_t key){
            return desktop::NativeApplicationCommands::shortcutForKey({.character=key,.command=true}).captionWithIcons;
        };
        add(editCut,"Cut",commandKey('X'),editor.canCommand(editCut,data));
        add(editCopy,"Copy",commandKey('C'),editor.canCommand(editCopy,data));
        editor.addPasteMenu(menu,data,commandKey('V'));
        add(editSelectAll,"Select All",commandKey('A'),editor.canCommand(editSelectAll,data));
        menu.addSeparator();
        add(insert,"Insert","Ins",choices.empty()&&begin>=0&&begin<view.length);
        add(editDelete,"Delete","Del",selected.has_value());
        menu.addSeparator();
        menu.addItem(cycle,TRANS("Cycle Bands"),choices.size()>1);
        menu.addSeparator();
        add(editAddTracks,"Add Track(s)...","Ctrl+Ins",bool(editor.invokeCommand));
        add(deleteTracks,"Delete Track(s)","Ctrl+Del",false);
        menu.addSeparator();
        add(properties,"Properties","F11",selected.has_value()&&bool(editor.requestProperties));
        const auto perform=[safe=Reference(this),track,begin,choices,selected](int id){
            if(!safe||!id)return;
            safe->safely([&]{
                if(id==insert){
                    auto address=dm::BandAddress{track,0};
                    const auto name="Band"+std::to_string(safe->editor.document->segment().bands.size());
                    safe->editor.commit("Insert Band",[&](auto& root){
                        address.event=dm::setBandEvent(root,track,{},begin,begin,dm::newBand(name,false));
                    });
                    safe->selectBandCell(track,begin);
                    if(safe->editor.openBand)safe->editor.openBand(address,{});
                }else if(id==cycle&&selected&&choices.size()>1){
                    auto at=std::find(choices.begin(),choices.end(),*selected);
                    if(at==choices.end())return;
                    if(++at==choices.end())at=choices.begin();
                    safe->editor.event_=std::pair(at->track,at->event);
                    const auto& bands=safe->editor.document->segment().bands;
                    const auto found=std::find_if(bands.begin(),bands.end(),[&](const auto& band){return band.address==*at;});
                    if(found!=bands.end())safe->editor.cursor=found->physical;
                    safe->editor.notifySelection();
                }else if(id==properties){
                    if(safe->editor.requestProperties)safe->editor.requestProperties();
                }else if(safe->editor.invokeCommand)safe->editor.invokeCommand(id);
            });
        };
        openTrackContextMenu(screenPosition, menu, {.standard=true,.minimumWidth=217,.fontHeight=13}, perform,
            "Band event menu", "PRODUCER_BAND_CONTEXT_MENU_SURFACE_FAILURE");
    }
    void togglePart(PartKey key) {
        auto& row=*parts.at(key);
        row.expanded=!row.expanded;
        if(!row.expanded&&key==activeKey())ccFocus=false;
        editor.resized();
        if(row.expanded)revealPart(row);
        if(!row.toggle.inputHasFocus())focusTimelineInput();
    }
    void toggleCC(Part& row) {
        if(row.info.controllers.empty())return;
        const bool expanded=!row.ccExpanded;
        const auto key=keyOf(row);
        bool saved=false;
        if(row.info.nativeControllerLanesExpanded)
            saved=editor.document->setSequenceControllerLanesExpanded(key.first,key.second,expanded);
        row.ccExpanded=expanded;
        if(keyOf(row)==activeKey()){
            ccFocus=false;
            if(!row.ccExpanded&&editor.kind_==Selection::curve)editor.clearSelection(false);
        }
        if(saved){
            editor.refreshDocument();
            if(editor.changed)editor.changed();
        }else editor.resized();
        editor.notifySelection();
        if(const auto found=parts.find(key);found!=parts.end()&&!found->second->ccToggle.inputHasFocus())
            focusTimelineInput();
    }
    void zoomPitch(Part& row,bool in) {
        const auto index=std::find(std::begin(keyHeights),std::end(keyHeights),row.keyHeight)-std::begin(keyHeights);
        row.keyHeight=keyHeights[std::clamp<std::ptrdiff_t>(index+(in?1:-1),0,std::size(keyHeights)-1)];
        positionControls();
        focusTimelineInput();
    }
    void showCurve(music::Controller controller) {
        if(auto* row=activePart()){
            row->selectController(controller);
            editor.controller_=row->selectedController;
            if(!row->ccExpanded){
                row->ccExpanded=true;
                editor.resized();
            }
        }
    }
    bool focusedCC() const {return ccFocus&&activePart()&&activePart()->lanesOpen();}
    void clearCCFocus() {ccFocus=false;}
    juce::String curveDrawStatus() const {
        if(gesture==Gesture::curve&&previewCurve)
            return "Start "+juce::String(previewCurve->start)+", End "+juce::String(previewCurve->end);
        if(gesture==Gesture::curve&&!previewCurveGroup.empty())
            return juce::String(static_cast<int>(previewCurveGroup.size()))+" curves";
        if((gesture==Gesture::drawParameter&&paramDrawMaximum==echoParameterMaximum)||gesture==Gesture::editParameter){
            if(gesture==Gesture::editParameter&&paramEdit.mode==ParamDrag::moveGroup)
                return juce::String(static_cast<int>(editor.paramCurveSelection().size()))+" curves";
            const auto curve=paramPreview.value_or(paramStart);
            return "Start "+juce::String(curve.from,3)+", End"+(paramPreview||gesture==Gesture::editParameter
                ?" "+juce::String(curve.to,3):juce::String{});
        }
        if(parameterDrawActive())return "Start, End";
        if(patternCurveArmed&&focusedPatternCC())return "Start, End";
        if(!focusedCC())return {};
        const auto& row=*activePart();
        if(row.armedController!=row.selectedController)return {};
        if(row.selectedController.type==4&&start.x>=headerWidth()){
            if(const auto lane=row.laneAt(static_cast<int>(start.y));lane&&row.info.controllers[*lane]==row.selectedController)
                return "Start "+juce::String(curveValueAt(row.laneTop(*lane),row.selectedController,start.y,row.laneHeight(*lane)))+", End";
        }
        return "Start, End";
    }
    void revealPart(const Part& row) {
        if(row.y<editor.getViewPositionY()+trackAreaTop()||row.pianoTop()>editor.getViewPositionY()+editor.getViewHeight()-scrollHeight)
            editor.setVerticalPosition(std::max(0,row.y-trackAreaTop()));
    }
    void adoptEventChannel(std::uint32_t channelNumber) {
        if(editor.partChannel_==channelNumber)return;
        const auto track=editor.track_;
        const auto* old=activePart();
        const bool expanded=old&&old->expanded;
        refreshParts();
        const PartKey key{track,channelNumber};
        if(parts.contains(key)){
            activate(key);
            if(expanded)parts.at(key)->expanded=true;
            editor.resized();
            if(expanded)revealPart(*parts.at(key));
        }
    }
    enum class NoteInsert { advance, keepPosition, fromStart };
    void insertNote(NoteInsert placement=NoteInsert::advance) {
        const auto* row=activePart();
        if(!row)return;
        const auto track=row->info.track;
        const auto pitch=static_cast<std::uint8_t>(row->cursorPitch);
        const auto pchannel=editor.newChannel_;
        const auto& view=editor.document->segment();
        if(view.length<=0)return;
        const auto map=dm::trackMeter(view,track);
        const auto at=placement==NoteInsert::fromStart?0:editor.cursor;
        const auto [physical,duration,cursorStep]=sequenceInsertion(*row,view,map,at);
        const auto grid=map.boundaryAtOrBefore(physical,music::Pulse::grid);
        music::Note note{physical,duration,pchannel,pitch,100};
        if(physical<0)
            note.offset=static_cast<std::int16_t>(std::max<Tick>(INT16_MIN,physical));
        else if(editor.snap_==0)
            note.offset=static_cast<std::int16_t>(physical-grid);
        // Advance from the raw input position by one unit of the active musical Snap.
        const auto nextCursor=placement==NoteInsert::fromStart?
            std::min(view.length,map.boundaryAtOrAfter(1,music::Pulse::grid)):
            std::min(sequenceEnd(*row,view,map),at+cursorStep);
        std::size_t index=0;
        editor.commit("Insert Note",[&](auto& root){index=dm::insertNote(root,track,note);});
        if(placement!=NoteInsert::keepPosition){
            editor.cursor=nextCursor;
            if(!editor.playhead_)revealEditCursor();
        }
        adoptEventChannel(pchannel);
        editor.clearSelection();
        editor.kind_=Selection::note;editor.selection_.notes={index};editor.notifySelection();
    }
    void deleteClickedNote(const dm::NoteRef& note) {
        editor.commit("Delete Sequence",[&](auto& root){
            dm::deleteSequenceSelection(root,note.track,{{note.index},{}});
        });
        editor.clearSelection();
    }
    void saveParts(Timeline::ViewState& state) const {
        if(const auto* row=activePart()){
            state.channel=row->info.channel;
            state.topPitch=row->topPitch;
            state.controller=choiceForController(row->selectedController);
        }
        for(const auto& key:partOrder){
            const auto& row=*parts.at(key);
            state.parts.push_back({static_cast<int>(key.first),key.second,row.expanded,row.topPitch,
                choiceForController(row.selectedController),row.ccExpanded,row.keyHeight,
                row.preferredPianoHeight==pianoStripHeight?std::nullopt:std::optional(row.preferredPianoHeight),
                row.controllerLaneHeights});
        }
        for(const auto& [key,lane]:patternLanes)
            if(lane->pianoHeight!=PatternLane::defaultPianoHeight||!lane->controllerLaneHeights.empty())
                state.patternParts.push_back({static_cast<int>(key.track),static_cast<int>(key.reference),
                    static_cast<int>(key.display),lane->pianoHeight,lane->controllerLaneHeights});
        for(const auto& lane:waveLanes)if(lane.toggle)
            state.waveParts.push_back({static_cast<int>(lane.info.address.track),lane.info.settings.pchannel,
                lane.info.index,lane.legacyVisible,lane.info.clockTime?lane.firstLayer:0,lane.expanded,
                lane.customLayerHeight});
        for(const auto& [index,lane]:muteLanes)
            state.muteTracks.push_back({static_cast<int>(index),lane.firstChannel(),lane.expanded});
    }
    void restoreParts(const Timeline::ViewState& state) {
        if(state.track>=0){
            const auto found=std::find_if(partOrder.begin(),partOrder.end(),[&](const auto& key){
                return key.first==static_cast<std::size_t>(state.track)&&(!state.channel||key.second==*state.channel);
            });
            if(found!=partOrder.end())activate(*found);
        }
        if(state.parts.empty()){
            for(auto& entry:parts)entry.second->expanded=entry.second->info.initiallyExpanded.value_or(false);
            if(auto* row=activePart()){
                row->expanded=state.track>=0||row->info.initiallyExpanded.value_or(true);
                if(state.track>=0){
                    row->topPitch=std::clamp(state.topPitch,0,127);
                    row->selectController(controllerForChoice(state.controller));
                }
                row->ccExpanded=row->info.nativeControllerLanesExpanded.value_or(!row->info.controllers.empty());
            }
        }else for(const auto& saved:state.parts)if(saved.track>=0){
            const auto found=parts.find({static_cast<std::size_t>(saved.track),saved.channel});
            if(found==parts.end())continue;
            auto& row=*found->second;row.expanded=saved.expanded;row.topPitch=std::clamp(saved.pitch,0,127);
            row.selectController(controllerForChoice(saved.controller));
            row.ccExpanded=row.info.nativeControllerLanesExpanded.value_or(saved.ccExpanded);
            if(selectedContains(std::span(keyHeights),saved.keyHeight))row.keyHeight=saved.keyHeight;
            row.preferredPianoHeight=std::clamp(saved.pianoHeight.value_or(pianoStripHeight),
                minimumPianoStripHeight,128*keyHeights[std::size(keyHeights)-1]);
            row.controllerLaneHeights=restoredControllerLaneHeights(row.info.controllers,saved.controllerLaneHeights);
        }
        if(const auto* row=activePart())editor.controller_=row->selectedController;
        for(const auto& saved:state.patternParts){
            if(saved.track<0||saved.reference<0||saved.display<0)continue;
            const auto found=patternLanes.find({static_cast<std::size_t>(saved.track),
                static_cast<std::size_t>(saved.reference),static_cast<std::size_t>(saved.display)});
            if(found!=patternLanes.end()){
                found->second->pianoHeight=std::clamp(saved.pianoHeight,minimumPianoStripHeight,PatternLane::maximumPianoHeight);
                found->second->controllerLaneHeights=restoredControllerLaneHeights(
                    found->second->controllers,saved.controllerLaneHeights);
            }
        }
        for(auto& lane:waveLanes)if(lane.toggle){
            const auto saved=std::find_if(state.waveParts.begin(),state.waveParts.end(),[&](const auto& entry){
                return entry.track==static_cast<int>(lane.info.address.track)&&entry.channel==lane.info.settings.pchannel&&entry.index==lane.info.index;
            });
            if(saved==state.waveParts.end())continue;
            lane.legacyVisible=saved->legacyVisible;
            lane.firstLayer=lane.info.clockTime?saved->firstLayer:0;
            lane.expanded=saved->expanded;
            if(saved->layerHeight)
                lane.customLayerHeight=std::clamp(*saved->layerHeight,minimumWaveLayerHeight,maximumWaveLayerHeight);
            if(lane.expanded)createWaveControls(lane);
        }
        clampWaveLayers();
        for(const auto& saved:state.muteTracks)if(saved.track>=0){
            const auto found=muteLanes.find(static_cast<std::size_t>(saved.track));
            if(found==muteLanes.end())continue;
            auto& lane=found->second;
            lane.expanded=saved.expanded;
            lane.reveal(saved.firstChannel,true);
        }
    }
    void refreshWaveLanes() {
        if(editor.document->kind()!=dm::Kind::segment||waveRevision==editor.document->revision())return;
        waveItems=dm::inspectWaveItems(editor.document->root());
        segmentTempo=music::TempoMap(editor.document->segment().tempos);
        const auto parts=dm::inspectWaveParts(editor.document->root());
        auto previous=std::move(waveLanes);
        waveLanes.clear();laneIndices.clear();
        auto next=parts.begin();
        for(const auto& t:editor.document->segment().tracks)if(t.classId==dm::waveTrackClass){
            if(next==parts.end()||next->address.track!=t.index)
                waveLanes.emplace_back().info.address={t.index,SIZE_MAX};
            else while(next!=parts.end()&&next->address.track==t.index){
                laneIndices.emplace(std::pair{t.index,next->address.part},waveLanes.size());
                const auto prior=std::find_if(previous.begin(),previous.end(),[&](const auto& lane){
                    return lane.toggle&&lane.info.address.track==t.index&&lane.info.settings.pchannel==next->settings.pchannel&&lane.info.index==next->index;
                });
                auto& lane=waveLanes.emplace_back(prior!=previous.end()?std::move(*prior):WaveLane{});
                lane.info=*next++;
                if(!lane.toggle){
                    lane.expanded=lane.info.view.expanded.value_or(!lane.info.clockTime&&lane.info.address.part==0);
                    lane.toggle=std::make_unique<SequenceDisclosureButton>("Wave Part");
                    auto* button=lane.toggle.get();
                    useTimelineDisclosureFace(*button);
                    button->onClick=[this,button]{
                        const auto row=std::find_if(waveLanes.begin(),waveLanes.end(),[button](const auto& current){return current.toggle.get()==button;});
                        if(row==waveLanes.end())return;
                        row->expanded=!row->expanded;
                        if(row->expanded)createWaveControls(*row);
                        const auto index=static_cast<std::size_t>(row-waveLanes.begin());
                        const auto expanded=row->expanded;
                        clampWaveLayers();editor.resized();
                        if(expanded&&index<waveLanes.size()&&waveY(index)+waveLanes[index].height()>editor.getViewPositionY()+editor.getViewHeight()-scrollHeight)
                            editor.setVerticalPosition(std::max(0,waveY(index)-trackAreaTop()));
                        focusTimelineInput();
                    };
                    if(lane.expanded)createWaveControls(lane);
                }
            }
        }
        clampWaveLayers();
        if(gesture==Gesture::wave){gesture=Gesture::none;originalWaves.clear();previewWaves.clear();}
        std::erase_if(editor.waves_,[&](auto at){
            const auto row=laneIndices.find({at.track,at.part});
            if(row==laneIndices.end())return true;
            const auto& lane=waveLanes[row->second];
            return std::none_of(waveItems.begin(),waveItems.end(),[&](const auto& w){
                return w.address==at&&(w.variations&lane.visible()&lane.info.settings.variations)!=0;
            });
        });
        if(editor.wavePart_&&!laneIndices.contains({editor.wavePart_->track,editor.wavePart_->part})){
            editor.wavePart_.reset();editor.waves_.clear();editor.kind_=Selection::segment;
        }
        waveRevision=editor.document->revision();
    }
    void createWaveControls(WaveLane& lane){
        if(lane.variations)return;
        lane.variations=std::make_unique<std::array<StripVariationButton,32>>();
        auto* variations=lane.variations.get();
        lane.toggleVariations=std::make_unique<StripVariationButton>();
        lane.toggleVariations->connectNativeInput(*this,redrawNativeControl(*lane.toggleVariations));
        lane.toggleVariations->onClick=[this,variations]{
            const auto row=std::find_if(waveLanes.begin(),waveLanes.end(),[variations](const auto& current){
                return current.variations.get()==variations;
            });
            if(row==waveLanes.end())return;
            const auto enabled=row->info.settings.variations;
            setWaveVisibility(*row,(row->visible()&enabled)==enabled?0:enabled);
        };
        for(unsigned i=0;i<variations->size();++i){
            auto& button=(*variations)[i];
            button.setButtonText(juce::String(i+1));
            button.setTooltip("Show this variation and use it when inserting Waves. Double-click to show it alone.");
            const auto change=[this,variations,i](bool solo){
                const auto row=std::find_if(waveLanes.begin(),waveLanes.end(),[variations](const auto& current){return current.variations.get()==variations;});
                if(row==waveLanes.end())return;
                const auto bit=std::uint32_t{1}<<i;
                setWaveVisibility(*row,solo?bit:(row->visible()^bit));
            };
            button.setToggleable(true);
            button.onClick=[change]{change(false);};
            button.connectNativeInput(*this,redrawNativeControl(button),[change](auto event){change(event.clicks==2);});
        }
        lane.zoomIn=std::make_unique<TrackZoomButton>(*this,true);
        lane.zoomOut=std::make_unique<TrackZoomButton>(*this,false);
        lane.layerHeaders=std::make_unique<std::array<WaveLayerButton,clockWaveVisibleRows>>();
        const auto* headers=lane.layerHeaders.get();
        const auto findLane=[this,headers]{
            return std::find_if(waveLanes.begin(),waveLanes.end(),[headers](const auto& candidate){
                return candidate.layerHeaders.get()==headers;
            });
        };
        for(const auto& [button,in]:{std::pair{lane.zoomIn.get(),true},std::pair{lane.zoomOut.get(),false}}){
            button->redraw = redrawNativeControl(*button);
            button->setTooltip(in?"Increase Wave layer height":"Decrease Wave layer height");
            button->onClick=[this,findLane,in]{
                if(const auto part=findLane();part!=waveLanes.end())zoomWaveLayers(*part,in);
            };
        }
        for(std::size_t i=0;i<headers->size();++i){
            auto& button=(*lane.layerHeaders)[i];
            button.redraw = redrawNativeControl(button);
            button.connectNativeInput(*this);
            button.onClick=[this,findLane,i]{
                const auto part=findLane();
                if(part==waveLanes.end())return;
                const auto layer=part->firstLayer+i;
                editor.clearSelection(false);
                editor.kind_=Selection::wave;
                editor.wavePart_=part->info.address;
                for(const auto& item:waveItems)
                    if(waveInLayer(*part,item,layer)&&waveVisible(*part,item))editor.waves_.push_back(item.address);
                editor.notifySelection();
            };
            button.showMenu=[this,findLane,i](auto point){
                const auto part=findLane();
                if(part!=waveLanes.end())showWaveLayerMenu(*part,part->firstLayer+i,point);
            };
        }
        lane.scroll=std::make_unique<TimelineScrollBar>();
        connectScrollbar(*lane.scroll);
        lane.scroll->setAutoHide(false);
        lane.scroll->setSingleStepSize(1);
    }
    void zoomWaveLayers(WaveLane& lane,bool in){
        if(!lane.expanded)return;
        lane.customLayerHeight=std::clamp(lane.layerHeight()+(in?1:-1),minimumWaveLayerHeight,maximumWaveLayerHeight);
        clampWaveLayers();
        editor.resized();
    }
    void setWaveVisibility(WaveLane& lane,std::uint32_t visible){
        if(visible==lane.visible()){
            positionControls();
            return;
        }
        const dm::WavePartVisibility display{lane.info.address,visible,lane.expanded};
        auto selected=editor.waves_;
        std::erase_if(selected,[&](auto address){
            if(dm::WavePartAddress{address.track,address.part}!=display.part)return false;
            const auto item=std::ranges::find(waveItems,address,&dm::WaveItem::address);
            return item!=waveItems.end()&&!waveVisible(lane,*item,visible,!editor.isVertical());
        });
        safely([&]{
            if(editor.document->setWavePartVisibility({&display,1})){
                editor.waves_=std::move(selected);
                editor.refreshDocument();
                if(editor.changed)editor.changed();
                editor.notifySelection();
            }
        });
    }
    void showWavePlaybackVariations(const desktop::WaveVariations* selection,std::uint64_t loop){
        for(auto& lane:waveLanes){
            if(!lane.variations)continue;
            const auto playing=selection&&!(lane.info.trackFlags&dm::waveTrackSyncVariations)
                ?selection->displayedForPart(lane.info,lane.visible(),loop):0u;
            for(std::size_t i=0;i<lane.variations->size();++i)
                (*lane.variations)[i].setPlaying((playing&(std::uint32_t{1}<<i))!=0);
        }
    }
    std::optional<desktop::WavePartAudition> wavePartAudition(dm::WavePartAddress part) const {
        const auto lane=laneIndices.find({part.track,part.part});
        if(lane==laneIndices.end())return std::nullopt;
        return desktop::WavePartAudition{part,waveLanes[lane->second].visible()};
    }
    void clampWaveLayers(){
        for(auto& lane:waveLanes)
            lane.firstLayer=std::min(lane.firstLayer,lane.info.layers+1-lane.rows());
    }
    struct MuteLane {
        std::vector<std::uint32_t> channels;
        std::set<std::uint32_t> temporaryChannels;
        std::unique_ptr<SequenceDisclosureButton> toggle;
        std::unique_ptr<TimelineScrollBar> scroll;
        std::size_t first=0;
        bool expanded=true;
        std::size_t rows() const {return expanded?std::min(muteVisibleRows,channels.size()):0;}
        int height() const {return std::max(eventTrackHeight,muteHeight*static_cast<int>(rows())+2);}
        std::size_t lastStart() const {return channels.size()>muteVisibleRows?channels.size()-muteVisibleRows:0;}
        std::uint32_t firstChannel() const {return channels.empty()?0:channels[first];}
        void reveal(std::uint32_t channel,bool alignFirst=false) {
            const auto at=static_cast<std::size_t>(std::lower_bound(channels.begin(),channels.end(),channel)-channels.begin());
            if(alignFirst||at<first||at>=first+muteVisibleRows)
                first=std::min(at,lastStart());
        }
    };
    void refreshMuteLanes() {
        if(editor.document->kind()!=dm::Kind::segment||muteRevision==editor.document->revision())return;
        const auto& tracks=editor.document->segment().mutes;
        std::erase_if(muteLanes,[&](const auto& lane){
            return std::none_of(tracks.begin(),tracks.end(),[&](const auto& track){return track.index==lane.first;});
        });
        for(const auto& track:tracks){
            auto& lane=muteLanes[track.index];
            if(!lane.toggle){
                lane.toggle=std::make_unique<SequenceDisclosureButton>("Mute PChannels");
                useTimelineDisclosureFace(*lane.toggle);
                lane.toggle->nativeMouseDown=[this]{focusTimelineInput();};
                lane.scroll=std::make_unique<TimelineScrollBar>(6);
                connectScrollbar(*lane.scroll);
                lane.scroll->setTitle("Mute PChannel position");
                lane.scroll->setAutoHide(false);
                lane.scroll->setSingleStepSize(1);
                lane.toggle->onClick=[this,index=track.index]{
                    auto& current=muteLanes.at(index);
                    current.expanded=!current.expanded;
                    editor.resized();
                };
            }
            const auto first=lane.firstChannel();
            lane.channels=track.channels;
            for(const auto channel:lane.temporaryChannels){
                const auto at=std::lower_bound(lane.channels.begin(),lane.channels.end(),channel);
                if(at==lane.channels.end()||*at!=channel)lane.channels.insert(at,channel);
            }
            lane.reveal(first,true);
        }
        if(const auto* track=editor.selectedMuteTrack())editor.event_->second=muteEventAt(*track,editor.muteChannel_,editor.cursor);
        muteRevision=editor.document->revision();
    }
    void refreshParamRows() {
        if(editor.document->kind()!=dm::Kind::segment||paramRevision==editor.document->revision())return;
        if(armedParam)cancelParameterDraw();
        paramRows.clear();
        const auto& tracks=editor.document->segment().parameters;
        std::optional<dm::AudioPathView> path;
        if(!tracks.empty())try{
            if(const auto* embedded=dm::enabledEmbeddedAudioPath(editor.document->root()))path=dm::inspectAudioPath(*embedded);
        }catch(const std::runtime_error&){}
        for(const auto& track:tracks){
            bool clockTime=false;
            try{clockTime=(dm::trackFlags(editor.document->root(),track.index)&dm::trackClockTime)!=0;}
            catch(const std::runtime_error&){}
            if(track.objects.empty())paramRows.push_back({{track.index},track.issue.empty()});
            for(std::size_t i=0;i<track.objects.size();++i){
                const auto& object=track.objects[i];
                const bool echoTarget=object.target.objectClass==dm::echoEffectClass&&object.target.stage==dm::paramBufferDmo;
                const auto* echo=path&&echoTarget?dm::parameterBufferEffect(*path,object.target):nullptr;
                const auto echoName=echo?(echo->name.empty()?juce::String("Echo"):juce::String(echo->name)):juce::String{};
                if(object.parameters.empty())paramRows.push_back({{track.index,i}});
                const auto first=paramRows.size();
                for(std::size_t j=0;j<object.parameters.size();++j){
                    auto& row=paramRows.emplace_back(ParamRow{{track.index,i,j}});
                    const auto parameter=object.parameters[j].index;
                    if(!echoTarget||parameter>1)continue;
                    row.echo=ParamRow::Echo{object.target,parameter,echoName};
                    row.clockTime=clockTime;
                    row.expanded=object.expanded;
                }
                if(!echoTarget)continue;
                auto rows=std::span(paramRows).subspan(first);
                std::stable_sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){
                    if(a.echo&&b.echo)return a.echo->parameter>b.echo->parameter;
                    return a.echo.has_value()&&!b.echo.has_value();
                });
                const auto echoEnd=std::ranges::find_if(rows,[](const auto& row){return !row.echo;});
                if(echoEnd==rows.begin())continue;
                juce::StringArray names;
                for(auto at=rows.begin();at!=echoEnd;++at)names.add(echoParameterName(*at->echo));
                rows.front().echo->summary=names.joinIntoString(",");
            }
        }
        paramRevision=editor.document->revision();
    }
    void revealMuteChannel(std::size_t track,std::uint32_t channel) {
        auto& lane=muteLanes.at(track);
        if(!std::binary_search(lane.channels.begin(),lane.channels.end(),channel))lane.temporaryChannels.insert(channel);
        lane.expanded=true;
        muteRevision=UINT64_MAX;
        editor.refreshDocument();
        lane.reveal(channel);
        const auto y=rowY(track,dm::muteTrackClass);
        if(y<editor.getViewPositionY()+trackAreaTop()||y+lane.height()>editor.getViewPositionY()+editor.getViewHeight())
            editor.setVerticalPosition(std::max(0,y-muteHeight));
        positionControls();
    }
    bool atHorizontalEnd() const {
        const auto end=horizontal.getMaximumRangeLimit(),size=horizontal.getCurrentRangeSize();
        return end-horizontal.getMinimumRangeLimit()>size+1&&editor.left_+size>=end-1;
    }
    void zoomTime(bool in) {
        const TimelineZoomProfile profile("horizontal");
        const auto atEnd=atHorizontalEnd();
        const auto anchor=editor.playhead_.value_or(editor.cursor);
        const auto oldPixelsFromLeft=(anchor-editor.left_)/ticksPerPixel();
        const auto visible=oldPixelsFromLeft>=0&&oldPixelsFromLeft<getWidth()-headerWidth();
        const auto minimum=horizontal.getMinimumRangeLimit();
        const auto previousZoom=editor.zoom;
        const auto scaled=editor.zoom*(in?1.25:0.8);
        editor.zoom=scaled>=maximumZoom*(1-1e-12)?maximumZoom:
            scaled<=minimumZoom*(1+1e-12)?minimumZoom:scaled;
        if(editor.zoom!=previousZoom){
            thinClockMarks=false;
            if(visible||(in&&oldPixelsFromLeft>=getWidth()-headerWidth()))
                editor.left_=anchor-static_cast<Tick>(std::llround(oldPixelsFromLeft*ticksPerPixel()));
            else if(oldPixelsFromLeft<0&&anchor>minimum)
                editor.left_=static_cast<Tick>(std::llround(minimum));
            // At the right edge an untouched cursor at the beginning leaves the end in view.
            sync(atEnd&&anchor<=minimum&&!visible);
        }
        focusTimelineInput();
    }
    void setHorizontalStart(double start) {
        horizontal.setCurrentRangeStart(start,juce::dontSendNotification);
        const auto left=static_cast<Tick>(std::llround(horizontal.getCurrentRangeStart()));
        if(left!=editor.left_){
            editor.left_=left;
            positionControls();
        }
    }
    void updateScrollbarPresentation() {
        syncNativeDocumentScrollbars();
    }
    void revealSequenceStart() { setHorizontalStart(sequenceStart); }
    void revealTime(Tick tick) {
        const auto left=horizontal.getCurrentRangeStart();
        const auto visible=horizontal.getCurrentRangeSize();
        if(tick<left||tick>=left+visible*0.9)setHorizontalStart(tick-visible*0.25);
    }
    void revealEditCursor() {
        const auto column=editCursorColumn();
        if(column>=headerWidth()&&column<getWidth())return;
        // Keep room to continue in the direction of travel, and leave the page fixed on reversal.
        const auto inset=column<headerWidth()?0.8:0.2;
        setHorizontalStart(editor.cursor-horizontal.getCurrentRangeSize()*inset);
    }
    static Tick sequenceEnd(const Part& row,const dm::SegmentView& view,const music::MeterMap& meter) {
        auto end=view.length;
        if(row.info.extensionBars){
            const auto boundary=meter.boundaryAtOrAfter(end,music::Pulse::measure);
            const auto position=meter.position(boundary);
            end=meter.time({position.measure+row.info.extensionBars,1,0})-(boundary-end);
        }
        return std::max(end,row.eventEnd);
    }
    const Part* sequenceInsertionPart() const {
        const bool editingNotes=editor.kind_==Selection::note||
            (editor.kind_==Selection::trackHeader&&editor.sequenceKeyboardSelected_)||
            (editor.kind_==Selection::segment&&editor.cutNoteStart_);
        const auto* row=activePart();
        return editingNotes&&!ccFocus&&row&&row->expanded?row:nullptr;
    }
    Tick sequenceInsertPosition(const Part& row,const dm::SegmentView& view,const music::MeterMap& meter,Tick at) const {
        if(view.length<=0)return 0;
        const auto end=sequenceEnd(row,view,meter);
        if(at>=row.begin&&at<end)
            return std::clamp(snapPosition(meter,at,editor.snap_),row.begin,end-1);
        const auto last=view.length-1;
        return std::clamp<Tick>(snapPosition(meter,std::min(at,last),editor.snap_),0,last);
    }
    struct SequenceInsertion {Tick start,duration,cursorStep;};
    SequenceInsertion sequenceInsertion(const Part& row,const dm::SegmentView& view,
                                        const music::MeterMap& meter,Tick at) const {
        const auto start=sequenceInsertPosition(row,view,meter,at);
        const auto snap=snapPulse(editor.snap_);
        const auto pulse=snap.value_or(music::Pulse::grid);
        const auto span=meter.boundaryAtOrAfter(start+1,pulse)-meter.boundaryAtOrBefore(start,pulse);
        // Producer saves snapped notes one tick short of the next boundary.
        const auto duration=editor.snap_>0?std::max<Tick>(192,editor.snap_):
            editor.snap_==0?std::max<Tick>(1,span/2):std::max<Tick>(1,span-1);
        return {start,duration,snap?span:meter.gridLength(at)};
    }
    void sync(bool keepRight=false) {
        const bool segment=editor.document->kind()==dm::Kind::segment;
        horizontal.setVisible(segment);
        if(!segment){repaint();return;}
        refreshWaveLanes();
        const auto& view=editor.document->segment();
        Tick firstSequence=0,maximum=view.length;
        for(const auto& [key,row]:parts)firstSequence=std::min(firstSequence,row->begin);
        for(const auto& [key,lane]:patternLanes)if(lane->expanded&&lane->part){
            const auto& part=*lane->part;
            const auto bar=dm::stylePatternLength(part.meter,1);
            if(part.extraBars.pickup)firstSequence=std::min(firstSequence,-bar);
            if(part.extraBars.extension)maximum=std::max(maximum,view.length+bar*part.extraBars.extension);
        }
        auto left=editor.left_;
        if(firstSequence!=sequenceStart&&left==sequenceStart)left=firstSequence;
        sequenceStart=firstSequence;
        Tick minimum=firstSequence;
        for(const auto& n:view.notes){minimum=std::min(minimum,n.note.time);maximum=std::max(maximum,n.note.time+n.note.duration);}
        for(const auto& c:view.curves){minimum=std::min(minimum,c.curve.time);maximum=std::max(maximum,c.curve.time+c.curve.duration);}
        for(const auto& [key,row]:parts)if(row->info.extensionBars)
            maximum=std::max(maximum,sequenceEnd(*row,view,dm::trackMeter(view,key.first)));
        for(const auto& track:view.commands)for(const auto& event:track.events){
            minimum=std::min(minimum,event.time);maximum=std::max(maximum,event.time+1);
        }
        for(const auto& track:view.markers)for(const auto& event:track.events)minimum=std::min(minimum,event.time);
        for(const auto& track:view.lyrics)for(const auto& event:track.events)minimum=std::min(minimum,event.time);
        for(const auto& track:view.parameters)for(const auto& object:track.objects)for(const auto& lane:object.parameters)
            for(const auto& curve:lane.curves){minimum=std::min(minimum,curve.start);maximum=std::max(maximum,curve.end);}
        const auto visible=std::max(1.0,(getWidth()-headerWidth())*ticksPerPixel());
        const auto end=std::max(static_cast<double>(maximum),minimum+visible);
        horizontal.setSingleStepSize(horizontalArrowStep*ticksPerPixel());
        horizontal.setRangeLimits(static_cast<double>(minimum),end,juce::dontSendNotification);
        horizontal.setCurrentRange(keepRight?end-visible:static_cast<double>(left),visible,juce::dontSendNotification);
        editor.left_=static_cast<Tick>(std::llround(horizontal.getCurrentRangeStart()));
        resized();repaint();
    }
    void resized()
    {
        positionControls();
        syncNativeSequence();
    }
    ~Canvas() override {
        if(dismissPatternConfirmation_)dismissPatternConfirmation_();
        nativeTimeZoom.detach();
        if(nativeSequence)nativeSequence->detach();
    }

    void setSize(int width,int height) {
        if(width==size_.x&&height==size_.y)return;
        size_={width,height};
        editor.controlLayout_->setContentSize(width,height);
        resized();
    }
    int getWidth() const {return size_.x;}
    int getHeight() const {return size_.y;}
    bool isShowing() const {return !editor.isVertical()&&editor.isShowing();}
    IntRect getLocalBounds() const {return {size_.x,size_.y};}

    void repaint() { repaint(getLocalBounds()); }
    void repaint(IntRect area) {
        syncNativeSequence();
        if (nativeSequenceActive()) nativeSequence->invalidateCanvasArea(area);
    }
    IntRect ccDisclosureBounds(int laneTop) const {
        const auto end=std::clamp(gridX(editor.document->segment().length),headerWidth(),headerWidth()+std::max(0,getWidth()-headerWidth()));
        return {std::max(headerWidth(),end-sequenceToggleRightInset-sequenceToggleWidth),laneTop+2,
            sequenceToggleWidth,sequenceToggleHeight};
    }
    void positionControls() {
        updatePartInstruments();
        const auto width=getWidth(),top=editor.getViewPositionY();
        const auto page=editor.getViewHeight()>0?editor.getViewHeight():getHeight();
        const auto bottom=std::max(top+trackAreaTop(),top+page-scrollHeight);
        auto scrollRow=IntRect{editor.getWidth(),editor.getHeight()}.removeFromBottom(scrollHeight);
        scrollRow.removeFromRight(2*scrollHeight);
        horizontal.setBounds(scrollRow.getX(),scrollRow.getY(),scrollRow.getWidth(),scrollRow.getHeight());
        const bool segment=editor.document->kind()==dm::Kind::segment;
        const auto rulerTop=rulerY();
        const auto dividerBottom=std::clamp(trackBottom,rulerTop+rulerHeight,bottom);
        headerDivider.setBounds(trackHeaderRight(),rulerTop,desktop::timelineHeaderRuleWidth,dividerBottom-rulerTop);
        headerDivider.setVisible(segment);
        rulerSelector.setVisible(segment);
        rulerSelector.setBounds(0,rulerY(),trackSelectorWidth,rulerHeight-1);
        updateRulerSelector();
        clockRuler.setVisible(segment);
        measureRuler.setVisible(segment);
        clockRuler.setBounds(trackHeaderRight()-rulerRowHeight,rulerY(),rulerRowHeight,rulerRowHeight);
        measureRuler.setBounds(trackHeaderRight()-rulerRowHeight,rulerY()+rulerRowHeight,rulerRowHeight,rulerRowHeight);
        const auto segmentRight=segment?std::clamp(gridX(editor.document->segment().length),headerWidth(),std::max(headerWidth(),width)):width;
        const auto trackToggleX=std::max(headerWidth(),segmentRight-sequenceToggleRightInset-sequenceToggleWidth);
        for(const auto& [index,lane]:muteLanes){
            const auto y=rowY(index,dm::muteTrackClass);
            const auto toggleX=std::max(headerWidth(),segmentRight-23);
            lane.toggle->setVisible(y>=top+trackAreaTop()&&y+eventTrackHeight<=bottom&&toggleX+18<=width);
            lane.toggle->setBounds(toggleX,y+1,18,16);
            lane.toggle->setToggleState(lane.expanded,juce::dontSendNotification);
            lane.toggle->setTitle(lane.expanded?"Collapse Mute PChannels":"Expand Mute PChannels");
            const auto railTop=std::max(y+1,top+trackAreaTop());
            const auto railBottom=std::min(y+lane.height()-1,bottom);
            const auto railHeight=std::max(0,railBottom-railTop);
            lane.scroll->setVisible(lane.expanded&&!lane.channels.empty()&&railHeight>2*pitchRail);
            lane.scroll->setBounds(headerWidth()-muteChannelColumnWidth-pitchRail,railTop,pitchRail,railHeight);
            lane.scroll->setRangeLimits(0,static_cast<double>(lane.channels.size()),juce::dontSendNotification);
            lane.scroll->setCurrentRange(static_cast<double>(lane.first),static_cast<double>(lane.rows()),juce::dontSendNotification);
        }
        if(segment){
            const auto& signposts=editor.document->segment().signposts;
            std::erase_if(composeButtons,[&](const auto& item){
                return std::none_of(signposts.begin(),signposts.end(),[&](const auto& lane){return lane.index==item.first;});
            });
            for(const auto& lane:signposts){
                auto& button=composeButtons[lane.index];
                if(!button){
                    const auto title=TRANS("Compose Chords");
                    button=std::make_unique<TrackActionButton>(*this,title);
                    button->setTitle(title);
                    button->setTooltip(title);
                    button->redraw = redrawNativeControl(*button);
                    button->onClick=[this,track=lane.index]{if(editor.composeChords)editor.composeChords(track);};
                }
                const auto y=rowY(lane.index,dm::signpostTrackClass);
                button->setVisible(y>=top+trackAreaTop()&&y+23<=bottom);
                button->setBounds(trackHeaderRight()-21,y+2,19,19);
            }
        }
        const IntRect visibleTracks{0,top+trackAreaTop(),width,bottom-top-trackAreaTop()};
        positionPatternControls(visibleTracks,trackToggleX);
        int ordinal=0;
        for(const auto& key:partOrder){
            ++ordinal;
            auto& row=*parts.at(key);
            const bool headerVisible=row.y>=top+trackAreaTop()&&row.y+row.headerHeight()<=bottom;
            row.header.setVisible(headerVisible);
            row.toggle.setVisible(headerVisible);
            const int leftHeaderWidth=trackHeaderRight()-trackHeaderLeft-(row.expanded?pitchRail:0);
            row.header.setBounds(trackHeaderLeft,row.y,leftHeaderWidth,row.headerHeight());
            row.toggle.setBounds(trackToggleX,
                row.y+(row.headerHeight()-sequenceToggleHeight)/2,sequenceToggleWidth,sequenceToggleHeight);
            row.toggle.setToggleState(row.expanded,juce::dontSendNotification);
            row.toggle.setTitle(TRANS(row.expanded?"Collapse Part %s":"Expand Part %s")
                .replaceFirstOccurrenceOf("%s",juce::String(ordinal))+", PChannel "+juce::String(key.second+1));
            const auto pitchX=trackHeaderRight()-pitchRail;
            row.controls.position(pitchX,row.instrumentTop(),visibleTracks,row.expanded);
            row.controls.zoomIn.setEnabled(row.keyHeight<keyHeights[std::size(keyHeights)-1]);
            row.controls.zoomOut.setEnabled(row.keyHeight>keyHeights[0]);
            const int pitchTop=std::max(row.pianoTop(),top+trackAreaTop());
            const int pitchBottom=std::min(row.pianoBottom(),bottom);
            row.pitch.setVisible(row.expanded&&pitchTop<pitchBottom);
            row.pitch.setBounds(pitchX,pitchTop,pitchRail,std::max(0,pitchBottom-pitchTop));
            if(row.expanded){
                const int keys=row.rollTopPitch()-row.pitchAt(row.pianoBottom()-1)+1;
                row.pitch.setRangeLimits(0,128,juce::dontSendNotification);
                row.pitch.setCurrentRange(127-row.rollTopPitch(),keys,juce::dontSendNotification);
                row.setRollTopPitch(127-static_cast<int>(row.pitch.getCurrentRangeStart()));
            }
            const auto ccBounds=ccDisclosureBounds(row.pianoBottom());
            row.ccToggle.setVisible(row.expanded&&ccBounds.getY()>=top+trackAreaTop()&&ccBounds.getBottom()<=bottom);
            const bool hasCCTracks=!row.info.controllers.empty();
            row.ccToggle.setEnabled(hasCCTracks);
            row.ccToggle.setToggleState(row.lanesOpen(),juce::dontSendNotification);
            const auto ccTitle=!hasCCTracks?"No CC Tracks":row.lanesOpen()?"Collapse CC Tracks":"Expand CC Tracks";
            row.ccToggle.setTitle(TRANS(ccTitle)+", PChannel "+juce::String(key.second+1));
            row.ccToggle.setBounds(ccBounds.getX(),ccBounds.getY(),ccBounds.getWidth(),ccBounds.getHeight());
            row.heightDivider.positionAt(row.pianoBottom(),visibleTracks,row.expanded);
            auto laneBottom=row.pianoBottom();
            for(std::size_t lane=0;lane<row.controllerDividers.size();++lane){
                laneBottom+=row.laneHeight(lane);
                row.controllerDividers[lane]->positionAt(laneBottom,visibleTracks,row.lanesOpen());
            }
        }
        for(std::size_t i=0;i<waveLanes.size();++i){
            auto& lane=waveLanes[i];
            if(!lane.toggle)continue;
            const int y=waveY(i);
            const auto partName="Wave Part "+juce::String(static_cast<int>(lane.info.address.part)+1)+
                ", PChannel "+juce::String(static_cast<juce::int64>(lane.info.settings.pchannel)+1);
            const auto inView=[&](int at,int height){return at>=top+trackAreaTop()&&at+height<=bottom;};
            const auto end=gridX(editor.document->segment().length);
            lane.toggle->setVisible(trackToggleX+sequenceToggleWidth<=width&&inView(y,waveHeaderHeight));
            lane.toggle->setBounds(trackToggleX,y+1,sequenceToggleWidth,sequenceToggleHeight);
            lane.toggle->setToggleState(lane.expanded,juce::dontSendNotification);
            lane.toggle->setTitle((lane.expanded?"Collapse ":"Expand ")+partName);
            if(!lane.variations)continue;
            auto& zoomIn=*lane.zoomIn;
            auto& zoomOut=*lane.zoomOut;
            zoomIn.setTitle("Zoom Wave Layers In, "+partName);
            zoomOut.setTitle("Zoom Wave Layers Out, "+partName);
            zoomIn.setBounds(trackHeaderRight()-pitchRail,y,pitchRail,waveVariationRow);
            zoomOut.setBounds(trackHeaderRight()-pitchRail,y+waveVariationRow,pitchRail,waveVariationRow);
            zoomIn.setVisible(lane.expanded&&inView(y,waveVariationRow));
            zoomOut.setVisible(lane.expanded&&inView(y+waveVariationRow,waveVariationRow));
            zoomIn.setEnabled(lane.layerHeight()<maximumWaveLayerHeight);
            zoomOut.setEnabled(lane.layerHeight()>minimumWaveLayerHeight);
            const auto allVisible=(lane.visible()&lane.info.settings.variations)==lane.info.settings.variations;
            auto& all=*lane.toggleVariations;
            all.setVisible(lane.expanded&&inView(y,waveVariationHeight));
            all.setBounds(headerWidth(),y,waveVariationToggleWidth,waveVariationHeight);
            all.setTitle((allVisible?"Hide All Variations, ":"Show All Variations, ")+partName);
            all.setTooltip(all.getTitle());
            all.setToggleState(allVisible,juce::dontSendNotification);
            for(unsigned v=0;v<lane.variations->size();++v){
                auto& button=(*lane.variations)[v];
                const auto x=headerWidth()+waveVariationToggleWidth+static_cast<int>(v%16)*waveVariationCell;
                const auto yy=y+static_cast<int>(v/16)*waveVariationRow;
                const auto limit=v<16?trackToggleX:end;
                const auto bit=std::uint32_t{1}<<v;
                button.setVisible(lane.expanded&&x+waveVariationCell<=limit&&inView(yy,waveVariationRow));
                button.setBounds(x,yy,waveVariationCell,waveVariationRow);
                button.setTitle(partName+", Variation "+juce::String(v+1));
                button.setEnabled((lane.info.settings.variations&bit)!=0);
                button.setToggleState((lane.visible()&lane.info.settings.variations&bit)!=0,juce::dontSendNotification);
            }
            const auto layersY=std::max(y+waveVariationHeight,top+trackAreaTop());
            const auto layersBottom=std::min(y+lane.height(),bottom);
            const auto railTop=std::max(y,top+trackAreaTop());
            lane.scroll->setVisible(lane.expanded&&railTop<layersBottom);
            lane.scroll->setTitle(partName+" layers");
            lane.scroll->setBounds(headerWidth()-2*pitchRail,railTop,pitchRail,std::max(0,layersBottom-railTop));
            lane.scroll->setRangeLimits(0,lane.info.layers+1,juce::dontSendNotification);
            lane.scroll->setCurrentRange(lane.firstLayer,lane.rows(),juce::dontSendNotification);
            for(std::size_t n=0;n<lane.layerHeaders->size();++n){
                auto& header=(*lane.layerHeaders)[n];
                const auto layer=lane.firstLayer+n;
                const int at=y+waveVariationHeight+static_cast<int>(n)*lane.layerHeight();
                const auto clippedTop=std::max(at,layersY);
                const auto clippedBottom=std::min(at+lane.layerHeight(),layersBottom);
                const bool visible=lane.expanded&&n<lane.rows()&&clippedTop<clippedBottom;
                header.setVisible(visible);
                if(!visible)continue;
                header.populated=std::ranges::any_of(waveItems,[&](const auto& item){return waveInLayer(lane,item,layer);});
                const auto name=layerName(static_cast<std::uint32_t>(layer));
                header.setButtonText(layer<lane.info.layers?name:juce::String{});
                header.setTitle(partName+(header.populated?", Layer "+name:", Empty Layer "+name));
                header.repaint();
                header.setBounds(trackHeaderRight()-pitchRail,clippedTop,pitchRail,clippedBottom-clippedTop);
            }
        }
        if(segment)positionTrackSelectors(top+trackAreaTop(),bottom);
        updateWaveLayerSelection();
        syncNativeDocumentScrollbars();
        repaint();
    }
    void positionPatternControls(IntRect visibleTracks,int toggleX){
        if(patternLanes.empty())return;
        constexpr int cellWidth=17,cellHeight=pitchRail,barWidth=7;
        const auto width=getWidth();
        const auto top=visibleTracks.getY(),bottom=visibleTracks.getBottom();
        for(auto& [key,lane]:patternLanes){
            const auto y=lane->y;
            lane->toggle.setVisible(bool(lane->part)&&y>=top&&y+sequenceToggleHeight<=bottom);
            lane->toggle.setBounds(toggleX,y+1,sequenceToggleWidth,sequenceToggleHeight);
            lane->toggle.setToggleState(lane->expanded,juce::dontSendNotification);
            lane->toggle.setTitle(TRANS(lane->expanded?"Collapse Pattern Track":"Expand Pattern Track")+", PChannel "+
                juce::String(static_cast<juce::int64>(lane->channel)+1));
            lane->toggle.setDescription(lane->linked?"L"+juce::String(static_cast<juce::int64>(lane->channel)+1)+
                " "+lane->name:lane->name);
            lane->heightDivider.positionAt(lane->switchTop(),visibleTracks,lane->expanded&&lane->roll!=nullptr);
            auto laneBottom=lane->ccTop();
            for(std::size_t i=0;i<lane->controllerDividers.size();++i){
                laneBottom+=lane->laneHeight(i);
                lane->controllerDividers[i]->positionAt(laneBottom,visibleTracks,lane->expanded&&lane->ccOpen());
            }
            if(!lane->roll)continue;
            const IntRect panel(0,y,width,lane->height());
            const auto clip=panel.getIntersection(visibleTracks);
            lane->expandedClip=lane->expanded?clip:IntRect{};
            const bool controlsVisible=lane->expanded&&!clip.isEmpty();
            lane->all.setVisible(controlsVisible);
            for(auto& button:lane->variations)button.setVisible(controlsVisible);
            lane->variationChoices.setVisible(controlsVisible);
            lane->controls.position(trackHeaderRight()-pitchRail,lane->instrumentTop(),clip,controlsVisible);
            if(!controlsVisible){
                lane->ccToggle.setVisible(false);
                for(const auto& button:lane->extraCCToggles)button->setVisible(false);
            }
            if(!lane->expanded)continue;
            const auto controlsTop=y;
            lane->all.setBounds(headerWidth(),controlsTop+1,barWidth,2*cellHeight);
            for(int i=0;i<32;++i)
                lane->variations[static_cast<std::size_t>(i)].setBounds(headerWidth()+barWidth+i%16*cellWidth,
                    controlsTop+1+i/16*cellHeight,cellWidth,cellHeight);
            lane->variationChoices.setBounds(headerWidth()+barWidth+16*cellWidth+1,controlsTop+1,27,2*cellHeight);
            lane->controls.zoomIn.setEnabled(lane->roll->canZoomPitch(true));
            lane->controls.zoomOut.setEnabled(lane->roll->canZoomPitch(false));
            const auto length=editor.document->segment().length;
            const auto extension=lane->part?dm::stylePatternLength(lane->part->meter,1)*lane->part->extraBars.extension:0;
            const auto rollEnd=std::clamp(gridX(length+extension),headerWidth(),width);
            lane->roll->setBounds(trackHeaderLeft,controlsTop+lane->headerHeight(),rollEnd-trackHeaderLeft,lane->pianoHeight);
            lane->roll->followTimeline(editor.left_,ticksPerPixel(),headerWidth()-trackHeaderLeft,length,lane->patternLength);
            const auto placeCC=[&](SequenceDisclosureButton& button,int laneTop,bool visible){
                const auto y=laneTop+2;
                button.setVisible(visible&&y>=top&&y+sequenceToggleHeight<=bottom);
                button.setBounds(toggleX,y,sequenceToggleWidth,sequenceToggleHeight);
            };
            auto ccTop=lane->ccTop();
            placeCC(lane->ccToggle,ccTop,true);
            for(std::size_t i=0;i<lane->extraCCToggles.size();++i){
                ccTop+=lane->laneHeight(i);
                placeCC(*lane->extraCCToggles[i],ccTop,lane->ccOpen());
            }
        }
    }
    void positionTrackSelectors(int top,int bottom) {
        const auto& view=editor.document->segment();
        std::vector<std::tuple<std::uint32_t,std::uint32_t,std::size_t>> layout;
        for(const auto& track:view.tracks)layout.emplace_back(track.classId,track.position,track.index);
        if(layout!=stripLayout){
            editor.selectedStrips_.clear();
            stripLayout=std::move(layout);
        }
        std::set<std::pair<std::size_t,int>> placed;
        const auto place=[&](std::size_t track,int part,int y,int height,const juce::String& title){
            const auto key=std::pair(track,part);
            placed.insert(key);
            auto& button=trackSelectors[key];
            if(!button){
                button=std::make_unique<TrackSelectorButton>(*this,track);
            }
            const auto visibleTop=std::max(y,top);
            const auto visibleBottom=std::min(y+height-1,bottom);
            button->setBounds(0,visibleTop,trackSelectorWidth,std::max(0,visibleBottom-visibleTop));
            button->setVisible(visibleTop<visibleBottom);
            button->setTitle(TRANS("Select track: %s").replaceFirstOccurrenceOf("%s",title));
            button->setSelected(editor.selectedStrips_.contains(track));
        };
        for(const auto& track:view.tracks){
            const auto type=track.classId;
            if(type==dm::muteTrackClass){
                if(const auto lane=muteLanes.find(track.index);lane!=muteLanes.end())
                    place(track.index,0,rowY(track.index,type),lane->second.height(),groupLabel(track.groups)+": "+TRANS("Mute"));
            }else if(type==tempoTrackClass||type==dm::meterTrackClass||type==dm::bandTrackClass||
                std::ranges::any_of(timedStrips,[&](const auto& strip){return strip.type==type;})){
                const auto name=TRANS(type==dm::meterTrackClass?juce::String("TimeSig"):juce::String(track.name));
                place(track.index,0,rowY(track.index,type),rowHeight(type),groupLabel(track.groups)+": "+name);
            }
        }
        for(std::size_t i=0;i<partOrder.size();++i){
            const auto& row=*parts.at(partOrder[i]);
            place(row.info.track,static_cast<int>(i),row.y,row.bottom()-row.y,
                TRANS("Sequence")+", PChannel "+juce::String(static_cast<juce::int64>(row.info.channel)+1));
        }
        for(std::size_t i=0;i<patternDisplayOrder.size();++i){
            const auto& key=patternDisplayOrder[i];
            const auto& lane=*patternLanes.at(key);
            place(key.track,static_cast<int>(i),lane.y,lane.height(),TRANS("Pattern")+", "+lane.name);
        }
        for(std::size_t i=0;i<waveLanes.size();++i){
            const auto& lane=waveLanes[i];
            place(lane.info.address.track,static_cast<int>(i),lane.y,lane.height(),waveHeader(view,lane));
        }
        for(std::size_t i=0;i<paramRows.size();++i){
            const auto& row=paramRows[i];
            if(row.height()>0)
                place(row.address.track,static_cast<int>(i),row.y,row.height(),paramHeader(view,row));
        }
        std::erase_if(trackSelectors,[&](const auto& entry){return !placed.contains(entry.first);});
    }
    void updateTrackSelectors() {
        updateRulerSelector();
        for(const auto& [key,button]:trackSelectors)
            button->setSelected(editor.selectedStrips_.contains(key.first));
    }
    static juce::String patternControllerSummary(const PatternLane& lane) {
        if(lane.controllers.empty())return TRANS(lane.part&&lane.part->hasCurves?"CC Tracks":"No CC Tracks");
        juce::StringArray labels;
        for(const auto& c:lane.controllers){
            if(c.type==5)labels.add("AT(M)");
            else if(c.type==6)labels.add("AT(P)");
            else if(c.type==4&&c.data==1)labels.add("ModWh");
            else labels.add(Timeline::controllerName(c,true));
        }
        return labels.joinIntoString(", ");
    }
    void updateWaveLayerSelection(){
        for(auto& lane:waveLanes)if(lane.layerHeaders)
            for(std::size_t n=0;n<lane.layerHeaders->size();++n){
                const auto layer=lane.firstLayer+n;
                bool any=false,all=true;
                for(const auto& item:waveItems)if(waveInLayer(lane,item,layer)&&waveVisible(lane,item)){
                    any=true;
                    all&=selectedContains(editor.waves_,item.address);
                }
                (*lane.layerHeaders)[n].setToggleState(any&&all,juce::dontSendNotification);
            }
    }
    void revealWavePart(dm::WavePartAddress address){
        const auto entry=laneIndices.find({address.track,address.part});
        if(entry==laneIndices.end())return;
        auto& lane=waveLanes[entry->second];
        editor.clearSelection(false);
        editor.wavePart_=address;
        editor.kind_=Selection::wave;
        if(!lane.info.clockTime){
            lane.expanded=true;
            createWaveControls(lane);
            clampWaveLayers();
            editor.resized();
            const auto bottom=editor.getViewPositionY()+editor.getViewHeight()-scrollHeight;
            if(waveY(entry->second)+lane.height()>bottom)
                editor.setVerticalPosition(std::max(0,waveY(entry->second)-trackAreaTop()));
        }
        editor.notifySelection();
    }
    int rowCount(std::uint32_t type) const {
        if(editor.document->kind()!=dm::Kind::segment)return 1;
        return static_cast<int>(std::count_if(editor.document->segment().tracks.begin(),editor.document->segment().tracks.end(),[&](const auto& t){return t.classId==type;}));
    }
    std::optional<PatternKey> patternHeaderAt(int y) const {
        for(const auto& [key,lane]:patternLanes)
            if(y>=lane->y&&y<lane->y+lane->headerHeight())return key;
        return {};
    }
    struct ParamRow {
        struct Echo {
            dm::ParamTarget target;
            std::uint32_t parameter;
            juce::String name;
            juce::String summary={};
        };
        dm::ParamAddress address;
        bool emptyTrack=false;
        int y=0;
        std::optional<Echo> echo={};
        bool expanded=false;
        bool clockTime=false;
        bool hasSummary() const {return emptyTrack||echo.has_value();}
        bool sharesEchoGroup(dm::ParamAddress other) const {
            return echo&&address.track==other.track&&address.object==other.object;
        }
        int height() const {
            if(!echo)return emptyTrack?eventTrackHeight:paramHeight;
            if(expanded)return 82;
            return echo->summary.isNotEmpty()?eventTrackHeight:0;
        }
    };
    const ParamRow* paramRowAt(int y) const {
        const auto found=std::ranges::find_if(paramRows,[y](const auto& row){
            return y>=row.y&&y<row.y+row.height();
        });
        return found==paramRows.end()?nullptr:&*found;
    }
    std::optional<std::size_t> muteTrackAt(int y) const {
        for(const auto& [index,lane]:muteLanes){
            const auto top=rowY(index,dm::muteTrackClass);
            if(y>=top&&y<top+lane.height())return index;
        }
        return {};
    }
    struct MuteCell { std::size_t track; std::uint32_t channel; Tick begin,end; };
    struct MuteStroke { MuteCell first; Tick startCursor; std::optional<MuteCell> last; std::uint64_t revision; };
    std::optional<MuteCell> muteCellAt(sequence::Point point) const {
        if(point.x<headerWidth()||point.x>=getWidth())return {};
        const auto pointY=static_cast<int>(std::floor(point.y));
        const auto track=muteTrackAt(pointY);
        if(!track)return {};
        const auto& lane=muteLanes.at(*track);
        const auto row=static_cast<std::size_t>((pointY-rowY(*track,dm::muteTrackClass))/muteHeight);
        if(row>=lane.rows())return {};
        const auto& view=editor.document->segment();
        const auto at=time(point.x);
        if(at<0||at>=view.length)return {};
        const auto meter=dm::trackMeter(view,*track);
        const auto begin=meter.boundaryAtOrBefore(at,music::Pulse::beat);
        return MuteCell{*track,lane.channels[lane.first+row],begin,std::min(view.length,nextBeat(meter,begin))};
    }
    std::optional<MuteCell> muteStrokeEnd(sequence::Point point) const {
        const auto end=muteCellAt(point);
        if(end&&end->track==muteStroke->first.track&&end->channel==muteStroke->first.channel)return end;
        return {};
    }
    bool hasSequence() const {return !partOrder.empty();}
    sequence::Rect nativeRect(sequence::Rect rect) const {
        rect.y -= rulerY();
        return rect;
    }
    desktop::sequence::Rect nativeRect(desktop::sequence::IntRect rect) const {
        return nativeRect(rect.toFloat());
    }
    std::function<void()> redrawNativeControl(const auto& control) {
        return [this, &control] {
            if (nativeSequenceActive())
                nativeSequence->invalidateCanvasArea(control.getBounds());
        };
    }
    void useTimelineDisclosureFace(SequenceDisclosureButton& button) {
        button.redraw = redrawNativeControl(button);
        button.nativeScroll = [this, &button](auto point, float x, float y, bool shift) {
            const auto local=desktop::sequence::roundedPoint(point)+button.getBounds().getPosition();
            return nativeTimelineWheel({local.x,local.y},x,y,shift);
        };
    }
    void useTimelineHeaderFaces(PianoHeaderControls& controls) {
        controls.instrument.redraw = redrawNativeControl(controls.instrument);
        controls.bandActions.redraw = redrawNativeControl(controls.bandActions);
        controls.zoomIn.redraw = redrawNativeControl(controls.zoomIn);
        controls.zoomOut.redraw = redrawNativeControl(controls.zoomOut);
    }
    desktop::sequence::Rect centredEditorDialog(int width,int height) const {
        return desktop::NativeAppKitWindow::centredContentBounds(editor.directEditorView(),
            {static_cast<float>(width),static_cast<float>(height)});
    }
    void syncNativeDocumentScrollbars() {
        const bool horizontalTimeline=!editor.isVertical()&&editor.document->kind()==dm::Kind::segment;
        auto* anchor=horizontalTimeline&&editor.isShowing()?editor.directEditorView():nullptr;
        const desktop::sequence::IntRect viewport{editor.getWidth(),editor.getHeight()};
        const auto sync=[&](auto& native,const TimelineScrollBar& bar,double pageFraction) {
            const auto bounds=bar.getBounds();
            const auto clip=bounds.getIntersection(viewport);
            if(anchor&&bar.isVisible()&&!clip.isEmpty()) {
                native.attachRange(anchor,bounds.toFloat(),bar.nativeRange(pageFraction),clip.toFloat());
            } else if(native.attached()) native.detach();
        };
        sync(nativeHorizontal,horizontal,horizontalPageFraction);
        sync(nativeVertical,editor.controlLayout_->verticalBar(),1);
    }
    void syncNativeSequence() {
        const auto segment=editor.document->kind()==dm::Kind::segment;
        const auto visible=isShowing();
        const auto zoomFrame=desktop::sequence::IntRect{editor.getWidth(),editor.getHeight()}
            .removeFromBottom(scrollHeight).removeFromRight(2*scrollHeight);
        nativeTimeZoom.place(visible&&segment?editor.directEditorView():nullptr,zoomFrame,
            {editor.isEnabled()&&editor.zoom<maximumZoom,editor.isEnabled()&&editor.zoom>minimumZoom});
        const auto viewport=getLocalBounds().withY(rulerY()).withHeight(editor.getViewHeight()-(segment?scrollHeight:0));
        if(!visible||viewport.isEmpty()){
            if(nativeSequence)nativeSequence->detach();
            return;
        }
        if(!nativeSequence)nativeSequence=std::make_unique<SequenceFace>(*this);
        nativeSequence->place(editor.directEditorView(),viewport,
            {0,editor.getViewPositionY(),editor.getViewWidth(),editor.getViewHeight()});
    }
    template<class Draw>
    void visitNativeSequenceAreas(Draw draw) const {
        const auto top=rulerY();
        const auto width=getWidth();
        const auto gridTop=top+trackAreaTop();
        const auto bottom=top+editor.getViewHeight()-scrollHeight;
        const IntRect trackClip{0,gridTop,width,std::max(0,bottom-gridTop)};
        draw(IntRect{headerWidth(),top,std::max(0,width-headerWidth()),trackAreaTop()},nullptr,false);
        for(const auto& key:partOrder){
            const auto& row=*parts.at(key);
            if(const auto keyboard=keyboardArea(row).getIntersection(trackClip);row.expanded&&!keyboard.isEmpty())
                draw(keyboard,&row,true);
            if(const auto score=pianoNoteArea(row,width).getIntersection(trackClip);!score.isEmpty())
                draw(score,&row,false);
        }
    }
    template<class Draw>
    void visitNativeCompactPatternAreas(Draw draw) const {
        const auto top=rulerY()+trackAreaTop(),bottom=rulerY()+editor.getViewHeight()-scrollHeight;
        const IntRect viewport{headerWidth(),top,getWidth()-headerWidth(),std::max(0,bottom-top)};
        for(const auto& [key,lane]:patternLanes)if(!lane->expanded){
            const auto area=viewport.withY(lane->y).withHeight(lane->headerHeight());
            const auto clip=area.getIntersection(viewport);
            if(!clip.isEmpty())draw(key,*lane,area,clip);
        }
    }
    template<class Draw>
    void visitNativeExpandedPatternEventAreas(Draw draw) const {
        const auto top=rulerY()+trackAreaTop(),bottom=rulerY()+editor.getViewHeight()-scrollHeight;
        const IntRect viewport{0,top,getWidth(),std::max(0,bottom-top)};
        for(const auto& [key,lane]:patternLanes)if(lane->expanded&&lane->part){
            const auto y=lane->switchTop();
            const auto area=viewport.withY(y).withHeight(lane->y+lane->height()-y);
            const auto clip=area.getIntersection(viewport);
            if(!clip.isEmpty())draw(key,*lane,area,clip);
        }
    }
    template<class Draw>
    void visitNativeExpandedPatternFrameAreas(Draw draw) const {
        const auto top=rulerY()+trackAreaTop(),bottom=rulerY()+editor.getViewHeight()-scrollHeight;
        const IntRect viewport{0,top,getWidth(),std::max(0,bottom-top)};
        for(const auto& [key,lane]:patternLanes)if(lane->expanded&&lane->part){
            const auto area=viewport.withY(lane->y).withHeight(lane->switchTop()-lane->y);
            const auto clip=area.getIntersection(viewport);
            if(!clip.isEmpty())draw(key,*lane,area,clip);
        }
    }
    template<class Draw>
    void visitNativePatternRolls(Draw draw) const {
        for (const auto key : patternDisplayOrder) {
            const auto entry = patternLanes.find(key);
            if (entry == patternLanes.end()) continue;
            const auto& lane = *entry->second;
            if (!lane.expanded || !lane.roll || lane.expandedClip.isEmpty()) continue;
            const auto area = patternRollBounds(lane);
            const auto visible=area.getIntersection(lane.expandedClip);
            if(visible.isEmpty())continue;
            desktop::sequence::Region clip{nativeRect(visible)};
            const auto bar=desktop::sequence::roundedBounds(lane.roll->pitchScrollbarBounds());
            const IntRect rail{bar.x+area.getX(),bar.y+area.getY(),bar.width,bar.height};
            desktop::sequence::subtract(clip,nativeRect(rail));
            for (const auto region : clip) draw(*lane.roll, area, region);
        }
    }
    template<class Draw>
    void visitNativeControllerAreas(Draw draw) const {
        if(!nativeSequenceActive())return;
        const auto top=rulerY()+trackAreaTop();
        const auto bottom=rulerY()+editor.getViewHeight()-scrollHeight;
        const IntRect visible{headerWidth(),top,getWidth()-headerWidth(),std::max(0,bottom-top)};
        for(const auto& key:partOrder){
            const auto& row=*parts.at(key);
            if(!row.expanded||!row.lanesOpen())continue;
            for(std::size_t lane=0;lane<row.info.controllers.size();++lane){
                const auto area=visible.withY(row.laneTop(lane)).withHeight(row.laneHeight(lane));
                if(const auto clip=area.getIntersection(visible);!clip.isEmpty())draw(row,lane,area,clip);
            }
        }
    }
    template<class Draw>
    void visitNativeControllerSummaries(Draw draw) const {
        if(!nativeSequenceActive())return;
        const auto top=rulerY()+trackAreaTop();
        const auto bottom=rulerY()+editor.getViewHeight()-scrollHeight;
        const IntRect visible{headerWidth(),top,getWidth()-headerWidth(),std::max(0,bottom-top)};
        for(const auto& key:partOrder){
            const auto& row=*parts.at(key);
            if(!row.expanded||row.lanesOpen())continue;
            const auto area=visible.withY(row.pianoBottom()).withHeight(ccSummaryHeight);
            if(const auto clip=area.getIntersection(visible);!clip.isEmpty())draw(row,area,clip);
        }
    }
    template<class Draw>
    void visitNativeTimingAreas(Draw draw) const {
        if(!nativeSequenceActive())return;
        const auto top=rulerY()+trackAreaTop();
        const auto bottom=rulerY()+editor.getViewHeight()-scrollHeight;
        const IntRect visible{headerWidth(),top,getWidth()-headerWidth(),std::max(0,bottom-top)};
        for(const auto& track:editor.document->segment().tracks)if(nativeTimingRowEnabled(track.classId)){
            if(track.classId==dm::waveTrackClass)continue;
            if(track.classId==dm::paramTrackClass){
                for(const auto& row:paramRows)if(row.address.track==track.index&&row.height()>0){
                    const auto area=visible.withY(row.y).withHeight(row.height());
                    if(const auto clip=area.getIntersection(visible);!clip.isEmpty())draw(track,area,clip);
                }
                continue;
            }
            if(track.classId==dm::muteTrackClass){
                const auto lane=muteLanes.find(track.index);
                if(lane==muteLanes.end())continue;
                const auto area=visible.withY(rowY(track.index,track.classId)).withHeight(lane->second.height());
                if(const auto clip=area.getIntersection(visible);!clip.isEmpty())draw(track,area,clip);
                continue;
            }
            const auto area=visible.withY(rowY(track.index,track.classId)).withHeight(rowHeight(track.classId));
            if(const auto clip=area.getIntersection(visible);!clip.isEmpty())draw(track,area,clip);
        }
    }
    template<class Draw>
    void visitNativeWaveAreas(Draw draw) const {
        if(!nativeTimingRowActive(dm::waveTrackClass))return;
        const auto top=rulerY()+trackAreaTop(),bottom=rulerY()+editor.getViewHeight()-scrollHeight;
        const IntRect viewport{headerWidth(),top,getWidth()-headerWidth(),std::max(0,bottom-top)};
        for(const auto& lane:waveLanes){
            const auto area=viewport.withY(lane.y).withHeight(lane.height());
            const auto clip=(lane.expanded?area.withTrimmedTop(waveVariationHeight):area).getIntersection(viewport);
            if(!clip.isEmpty())draw(lane,area,clip);
        }
    }
    template<class Draw>
    void visitNativeWaveVariationRows(Draw draw) const {
        if(!nativeTimingRowActive(dm::waveTrackClass))return;
        const auto top=rulerY()+trackAreaTop(),bottom=rulerY()+editor.getViewHeight()-scrollHeight;
        const IntRect viewport{headerWidth(),top,getWidth()-headerWidth(),std::max(0,bottom-top)};
        for(const auto& lane:waveLanes)if(lane.expanded){
            const auto area=viewport.withY(lane.y).withHeight(lane.height()-1);
            const auto clip=area.withHeight(waveVariationHeight).getIntersection(viewport);
            if(!clip.isEmpty())draw(lane,area,clip);
        }
    }
    bool snapshotNativeSequence(const juce::File& path) const {
        return nativeSequence && nativeSequence->snapshotNative(path);
    }
    void paintNativeRulerHeader(desktop::sequence::Painter& painter) const {
        constexpr auto black=0xff000000u;
        const auto band=nativeRect(IntRect{0,rulerY(),headerWidth(),rulerHeight});
        if(band.intersect(painter.dirty()).empty())return;
        painter.fill(band,0xffc0c0c0);
        const auto header=band.intersect({static_cast<float>(trackSelectorWidth),band.y,band.width,band.height});
        painter.verticalGradient(header,editor.rulerActive_?0xffffffc0:0xffc0c0c0,0xffffffff);
        painter.fill({header.x,header.y,header.width,static_cast<float>(stripCaptionHeight)},stripCaptionColour);
        painter.fill({header.x,header.y,static_cast<float>(timelineRuleWidth),header.height},black);
        painter.fill({static_cast<float>(trackHeaderRight()),band.y,
            static_cast<float>(desktop::timelineHeaderRuleWidth),band.height},black);
        painter.fill({header.x,header.bottom()-1,header.width,1},black);
        const std::array buttons{&clockRuler,&measureRuler};
        for(std::size_t index=0;index<buttons.size();++index){
            const auto* button=buttons[index];
            const auto bounds=nativeRect(button->getBounds());
            if(!button->isVisible()||bounds.intersect(painter.dirty()).empty())continue;
            bool pressed=false,focused=false;
            if(nativeSequence)nativeSequence->rulerButtonState(index,pressed,focused);
            button->paintNativeFace(painter,bounds,pressed,focused);
        }
    }
    void paintNativeControllerHeaders(desktop::sequence::Painter& painter,int gridTop,int gridBottom) const {
        const auto headerClip=nativeRect(IntRect{0,gridTop,headerWidth(),gridBottom-gridTop});
        painter.clip(headerClip,[&]{
            for(const auto& key:partOrder){
                const auto& row=*parts.at(key);
                if(!row.expanded||row.pianoBottom()>=gridBottom||row.bottom()<=gridTop)continue;
                const auto caption=[&](int top,int height,int width,const juce::String& text,bool focused){
                    paintNativeStripHeader(painter,nativeRect(IntRect{0,top,headerWidth()-1,height}),focused);
                    const auto bounds=nativeRect(IntRect{trackSelectorWidth+4,top,width,stripCaptionHeight});
                    if(!bounds.intersect(painter.dirty()).empty())
                        painter.text(bounds,text.toRawUTF8(),desktop::sequence::Font::caption,12,0xff000000);
                };
                const auto active=key==activeKey();
                if(!row.lanesOpen()){
                    caption(row.pianoBottom(),ccSummaryHeight-1,headerWidth()-trackSelectorWidth-8,"CC",active&&ccFocus);
                    continue;
                }
                for(std::size_t lane=0;lane<row.info.controllers.size();++lane){
                    const auto controller=row.info.controllers[lane];
                    const auto focused=active&&((ccFocus&&row.selectedController==controller)||noteDropLane==controller);
                    caption(row.laneTop(lane),row.laneHeight(lane),headerWidth()-trackSelectorWidth-5,
                            "CC: "+Timeline::controllerName(controller),focused);
                }
            }
        });
    }

    void paintNativeSequencePartHeaders(desktop::sequence::Painter& painter,int top,int bottom) const {
        const auto clip=nativeRect(IntRect{0,top,headerWidth(),bottom-top});
        painter.clip(clip,[&]{
            for(const auto& key:partOrder){
                const auto& row=*parts.at(key);
                paintNativeStripHeader(painter,nativeRect(IntRect{trackSelectorWidth,row.y,
                    headerWidth()-trackSelectorWidth,row.headerHeight()-1}),isPartRollActive(key));
            }
        });
    }

    void paintNativeSequencePartControls(desktop::sequence::Painter& painter) const {
        const auto control=[&](const auto& button){
            const auto bounds=nativeRect(button.getBounds());
            if(button.isVisible()&&!bounds.intersect(painter.dirty()).empty())
                painter.clip(bounds,[&]{button.paintNativeFace(painter,bounds);});
        };
        for(const auto& key:partOrder){
            const auto& row=*parts.at(key);
            control(row.header);
            control(row.toggle);
            control(row.ccToggle);
            control(row.controls.instrument);
            control(row.controls.bandActions);
            control(row.controls.zoomIn);
            control(row.controls.zoomOut);
        }
    }
    bool snapshotSequenceController(const juce::File& path) const {
        const auto choices = path.getSiblingFile(path.getFileNameWithoutExtension() + "-choices.png");
        return ccDialog && ccDialog->snapshot(path.getFullPathName().toRawUTF8(), choices.getFullPathName().toRawUTF8());
    }
    bool snapshotMuteRemap(const juce::File& path) const {
        return muteDialog && path.getParentDirectory().createDirectory() && muteDialog->snapshot(path.getFullPathName().toRawUTF8());
    }
    bool snapshotPChannelChoices(const juce::File& path) const {
        return muteChannelsDialog&&muteChannelsDialog->active()&&path.getParentDirectory().createDirectory()
            &&muteChannelsDialog->snapshot(path.getFullPathName().toRawUTF8());
    }
    void paintNativeSequence(desktop::sequence::Painter& painter) {
        painter.fill(painter.dirty(),0xffc0c0c0);
        if(editor.document->kind()!=dm::Kind::segment){
            const auto text=juce::String(dm::kindName(editor.document->kind()))+": "+editor.document->name()+
                "\n\nThe document data is retained. This editor is being reconstructed.";
            painter.paragraph({16,16,static_cast<float>(getWidth()-32),static_cast<float>(editor.getViewHeight()-32)},
                text.toRawUTF8(),desktop::sequence::Font::caption,12,0xff000000);
            return;
        }
        const auto& view=editor.document->segment();
        const auto gridTop=rulerY()+trackAreaTop();
        const auto viewportBottom=std::max(gridTop,rulerY()+editor.getViewHeight()-scrollHeight);
        const auto gridBottom=std::clamp(trackBottom,gridTop,viewportBottom);
        const auto column=currentPositionColumn();
        const IntRect blank{0,gridBottom,getWidth(),viewportBottom-gridBottom};
        painter.fill(nativeRect(blank),0xffffffff);
        desktop::sequence::Scene scene;
        scene.insertion=nativeRect(sequenceInsertPreview(column,gridTop,gridBottom));
        const Part* current=nullptr;
        visitNativeSequenceAreas([&](IntRect region,const Part* row,bool keyboard){
            const auto visible=nativeRect(region);
            if(visible.intersect(painter.dirty()).empty())return;
            if(!row){
                scene.ruler=nativeRuler(view,region);
                return;
            }
            if(row!=current){
                current=row;
                scene.parts.emplace_back();
            }
            auto& part=scene.parts.back();
            if(keyboard){
                part.keyboard=nativeRect(keyboardArea(*row));
                part.keyboardClip=visible;
                const bool namedKeys=row->percussion||row->dlsPatch.name.isNotEmpty();
                visitNativePitches(*row,[&](int pitch,int top,int bottom,bool sharp){
                    if(top<row->pianoTop())return;
                    const auto key=keyboardArea(*row).withY(top).withHeight(bottom-top);
                    const auto height=bottom-top;
                    std::string label;
                    if(height>=7&&(namedKeys||pitch%12==0))
                        label=timelinePianoKeyLabel(pitch,row->percussion,row->dlsPatch).toStdString();
                    part.keys.push_back({{nativeRect(key),sharp},pressedKey==std::pair(keyOf(*row),pitch),
                                         static_cast<float>(std::min(defaultKeyHeight,height)),std::move(label)});
                });
            }else{
                if(!part.score)part.score=nativeScore(*row,view);
                part.score->visibleRegions.push_back(visible);
            }
        });
        visitNativeControllerAreas([&](const Part& row,std::size_t lane,auto area,auto clip){
            if(!nativeRect(clip).intersect(painter.dirty()).empty())
                scene.controllers.push_back(nativeControllerLane(row,lane,area,clip,view));
        });
        visitNativeControllerSummaries([&](const Part& row,auto area,auto clip){
            const auto clipBounds=nativeRect(clip);
            if(clipBounds.intersect(painter.dirty()).empty())return;
            const auto map=dm::trackMeter(view,row.info.track);
            const auto end=std::clamp(gridX(sequenceEnd(row,view,map)),headerWidth(),getWidth());
            const auto begin=std::clamp(gridX(row.begin),headerWidth(),end);
            const auto range=stripRange(row.info.track,{begin,row.y,end-begin,row.bottom()-row.y-1});
            const auto labelX=std::max(headerWidth(),gridX(row.begin))+4;
            const IntRect caption{labelX,area.getY(),std::max(0,getWidth()-labelX-4),stripCaptionHeight};
            scene.controllerSummaries.push_back({nativeRect(area),clipBounds,nativeRect(area.withRight(begin).withTrimmedBottom(1)),
                nativeRect(area.withLeft(begin).withRight(end).withTrimmedBottom(1)),nativeRect(range),nativeRect(caption),
                controllerSummary(row).toStdString(),keyOf(row)==activeKey()&&ccFocus,row.bottom()==trackBottom?2.0f:1.0f});
        });
        visitNativeTimingAreas([&](const dm::TrackInfo& track,auto area,auto clip){
            if(!nativeRect(clip).intersect(painter.dirty()).empty()){
                if(track.classId==dm::meterTrackClass)scene.timing.push_back(nativeTimeSignatureRow(track,area,clip,view));
                else if(track.classId==tempoTrackClass)scene.timing.push_back(nativeTempoRow(track,area,clip,view));
                else if(track.classId==dm::markerTrackClass)scene.timing.push_back(nativeMarkerRow(track,area,clip,view));
                else if(track.classId==dm::lyricTrackClass)scene.timing.push_back(nativeLyricRow(track,area,clip,view));
                else if(track.classId==dm::commandTrackClass)scene.timing.push_back(nativeCommandRow(track,area,clip,view));
                else if(track.classId==dm::muteTrackClass)scene.timing.push_back(nativeMuteRow(track,area,clip,view));
                else if(track.classId==dm::bandTrackClass)scene.timing.push_back(nativeBandRow(track,area,clip,view));
                else if(track.classId==dm::styleTrackClass)scene.timing.push_back(nativeStyleRow(track,area,clip,view));
                else if(track.classId==dm::segmentTriggerClass)scene.timing.push_back(nativeTriggerRow(track,area,clip,view));
                else if(track.classId==dm::scriptTrackClass)scene.timing.push_back(nativeScriptRow(track,area,clip,view));
                else if(track.classId==dm::paramTrackClass)scene.timing.push_back(nativeParameterControl(track,area,clip,view));
                else scene.timing.push_back(nativeHarmonyRow(track,area,clip,view));
            }
        });
        std::map<const WaveLane*,std::size_t> waveRows;
        visitNativeWaveAreas([&](const WaveLane& lane,auto area,auto clip){
            if(nativeRect(clip).intersect(painter.dirty()).empty())return;
            const auto info=std::ranges::find(view.tracks,lane.info.address.track,&dm::TrackInfo::index);
            if(info==view.tracks.end())return;
            auto row=nativeWaveRow(lane,*info,area,clip,view);
            if(row.waveDrop&&!row.waveDrop->bounds.intersect(painter.dirty()).empty())
                ++waveDropPreviewPaints;
            waveRows.emplace(&lane,scene.timing.size());
            scene.timing.push_back(std::move(row));
        });
        if(!waveRows.empty())visitVisibleWaves([&](const auto& wave,bool showCaption,auto outline){
            if(const auto row=waveRows.find(wave.lane);row!=waveRows.end()&&
                !nativeRect(wave.bounds).intersect(painter.dirty()).empty()){
                scene.timing[row->second].waves.push_back(nativeWaveItem(*wave.item,*wave.lane,
                    wave.raw,wave.bounds,wave.selected,wave.preview,showCaption,outline));
            }
        });
        const IntRect visibleControls{0,gridTop,getWidth(),gridBottom-gridTop};
        for(const auto& key:partOrder){
            const auto& row=*parts.at(key);
            if(!row.expanded||!row.lanesOpen())continue;
            for(std::size_t lane=1;lane<row.info.controllers.size();++lane){
                const auto face=ccDisclosureBounds(row.laneTop(lane));
                const auto clipBounds=nativeRect(face.getIntersection(visibleControls));
                if(!clipBounds.intersect(painter.dirty()).empty())
                    scene.disclosures.push_back({nativeRect(face),true,false,false,clipBounds});
            }
        }
        desktop::sequence::paintScene(painter,scene);
        paintNativeRulerHeader(painter);
        paintNativeTimingHeaders(painter,view,gridTop,gridBottom);
        paintNativeControllerHeaders(painter,gridTop,gridBottom);
        paintNativeSequencePartHeaders(painter,gridTop,gridBottom);
        paintNativeParameterHeaders(painter,view,gridTop,gridBottom);
        paintNativeMuteHeaders(painter,view,gridTop,gridBottom);
        paintNativeWaveFrames(painter,view,gridTop,gridBottom);
        paintNativeCompactPatterns(painter,view,gridTop,gridBottom);
        paintNativeExpandedPatternFrames(painter,view,gridTop,gridBottom);
        paintNativeExpandedPatternEvents(painter,view,gridTop,gridBottom);
        painter.clip(nativeRect(IntRect{0,gridTop,headerWidth(),gridBottom-gridTop}),[&]{
            visitTrackRules(gridTop,gridBottom,getWidth(),[&](auto rule){painter.fill(nativeRect(rule),0xff000000);});
            painter.fill(nativeRect(IntRect{trackSelectorWidth,gridTop-1,
                headerWidth()-trackSelectorWidth,timelineRuleWidth}),0xff000000);
        });
        const auto paintSelector=[&](const TrackSelectorButton& selector){
            const auto bounds=nativeRect(selector.getBounds());
            if(selector.isVisible()&&!bounds.intersect(painter.dirty()).empty())selector.paintNativeFace(painter,bounds);
        };
        paintSelector(rulerSelector);
        for(const auto& [key,selector]:trackSelectors)paintSelector(*selector);
        paintNativeSequencePartControls(painter);
        for(const auto& [index,button]:composeButtons){
            const auto face=nativeRect(button->getBounds());
            if(!button->isVisible()||face.intersect(painter.dirty()).empty())continue;
            painter.clip(face,[&]{
                const auto down=button->inputPressed();
                desktop::paintClassicButtonFace(painter,face,{{},10,button->isEnabled(),false,down});
                static const auto compose=desktop::sequence::bundledControlSvg("compose-chords");
                const auto offset=down?1.0f:0.0f;
                painter.svg({face.x+offset,face.y+offset,19,19},compose);
                if(button->inputFocused())
                    paintNativeFocusDots(painter,{face.x+4,face.y+3,face.width-8,face.height-6},0xff000000);
            });
        }
        for(const auto& [index,lane]:muteLanes){
            const auto& button=*lane.toggle;
            const auto bounds=nativeRect(button.getBounds());
            if(button.isVisible()&&!bounds.intersect(painter.dirty()).empty())painter.clip(bounds,[&]{
                button.paintNativeFace(painter,bounds);
            });
        }
        paintNativeWaveControls(painter);
        paintNativePatternControls(painter);
        visitNativePatternRolls([&](const PatternRoll& roll, auto area, auto clip) {
            if (clip.intersect(painter.dirty()).empty()) return;
            const auto origin = (area.getPosition() - IntPoint{0, rulerY()}).toFloat();
            painter.clip(clip, [&] { roll.paintNativeRoll(painter, {origin.x, origin.y}); });
        });
        visitPatternRollBorders([&](auto border){painter.fill(nativeRect(border),0xff000000);});
        if(stripDrag||triggerDrop||scriptGroupPreview)paintNativeStripDrag(painter);
        if(gesture==Gesture::lasso||gesture==Gesture::curveRectangle)
            painter.clip(nativeRect(IntRect{0,gridTop,getWidth(),gridBottom-gridTop}),[&]{
                const auto selection=nativeRect(lasso);
                painter.fill(selection,0x303366cc,true);
                painter.outline(selection,0xff000080);
            });
        painter.positionLine(nativeRect(positionLine(column)));
        if(waveDropPointer_){
            static const auto allowed=desktop::sequence::bundledControlSvg("wave-drop-allowed");
            static const auto blocked=desktop::sequence::bundledControlSvg("wave-drop-blocked");
            painter.svg(nativeRect(waveDropBadgeBounds(viewportBottom)),waveDrop_?allowed:blocked);
        }
    }
    desktop::sequence::TimingRow nativeTimingBackground(const dm::TrackInfo& track,IntRect area,
        IntRect clip,Tick length,const music::MeterMap& meter) const {
        const auto beginX=std::clamp(gridX(0),area.getX(),area.getRight());
        const auto endX=std::clamp(gridX(length),beginX,area.getRight());
        const auto strip=area.withLeft(beginX).withRight(endX);
        const auto range=stripRange(track.index,strip.withTrimmedBottom(1));
        const auto first=std::max<Tick>(0,editor.left_);
        const auto last=std::min(time(static_cast<float>(area.getRight())),length-1);
        desktop::sequence::TimingRow row;
        row.area=nativeRect(area);
        row.clip=nativeRect(clip);
        row.grid=nativeRect(strip);
        row.range=nativeRect(range);
        row.focused=editor.header_==track.index||editor.selectedTimingTrack()==track.index;
        row.bottomRule=area.getBottom()==trackBottom?2.0f:1.0f;
        visitBeatLines(meter,first,last,[&](int px,const auto& pos){
            row.beats.push_back({static_cast<float>(px),pos.beat==1&&pos.tick==0,range.containsX(px)});
        });
        return row;
    }
    desktop::sequence::TimingRow nativeTimeSignatureRow(const dm::TrackInfo& track,
        IntRect area,IntRect clip,const dm::SegmentView& view) const {
        const auto meter=dm::trackMeter(view,track.index);
        auto row=nativeTimingBackground(track,area,clip,view.length,meter);
        const auto beginX=static_cast<int>(row.grid.x),endX=static_cast<int>(row.grid.right());
        const auto first=std::max<Tick>(0,editor.left_);
        const auto last=std::min(time(static_cast<float>(area.getRight())),view.length-1);
        if(editor.kind_==Selection::meter&&editor.event_&&editor.event_->first==track.index){
            const auto at=editor.selectedMeter();
            const auto cell=timingCell(meter,at?at->meter.time:editor.cursor,music::Pulse::measure);
            const auto left=std::max(beginX,gridX(cell.first));
            const auto right=std::min(endX,gridX(cell.second));
            if(right>left){
                row.selectedCell=nativeRect(IntRect{left,area.getY()+1,right-left,timingTrackHeight-2});
                visitBeatLines(meter,std::max(cell.first,first),cell.first+meter.measureLength(cell.first)-1,
                    [&](int px,const auto& pos){row.selectedBeats.push_back({static_cast<float>(px),pos.beat==1&&pos.tick==0,true});});
            }
        }
        const auto pinned=meterCaptionSources.find(track.index);
        std::string retained;
        Tick previous=std::numeric_limits<Tick>::min(),next=view.length;
        for(const auto& ref:view.meterEvents)if(ref.track==track.index){
            const auto tick=ref.meter.time;
            const auto label=std::to_string(ref.meter.beats)+"/"+std::to_string(ref.meter.denominator);
            const auto px=captionX(tick)+3;
            const bool selected=editor.kind_==Selection::meter&&editor.event_==std::pair(ref.track,ref.index);
            const bool style=std::ranges::any_of(editor.styles_,[&](const auto& event){
                return event.time==tick&&(event.groups&track.groups)&&event.source.assigned();
            });
            const auto colour=selected||insideStripRange(ref.track,tick)?0xffffffff:style?timingContextColour:0xff000000;
            desktop::sequence::TimingLabel entry{nativeRect(IntRect{px,area.getY(),
                std::max(0,endX-px),stripCaptionHeight}),label,colour};
            if(tick>=editor.left_)next=std::min(next,tick);
            else{
                if(tick>=previous){previous=tick;row.previous=entry;}
                if(pinned!=meterCaptionSources.end()&&tick==pinned->second)retained=label;
            }
            if(tick<=last)row.labels.push_back(std::move(entry));
        }
        const auto boundary=meter.boundaryAtOrAfter(first,music::Pulse::measure);
        if(row.previous&&boundary<next){
            const auto left=gridX(boundary)+1;
            row.inherited=desktop::sequence::TimingLabel{nativeRect(IntRect{left,area.getY(),
                std::max(0,gridX(next)-left),stripCaptionHeight}),retained.empty()?row.previous->text:std::move(retained),timingContextColour};
        }
        return row;
    }
    desktop::sequence::TimingRow nativeTempoRow(const dm::TrackInfo& track,IntRect area,
        IntRect clip,const dm::SegmentView& view) const {
        using desktop::sequence::Font;
        using desktop::sequence::TimingLabel;
        auto row=nativeTimingBackground(track,area,clip,view.length,music::MeterMap(view.meters));
        row.selectionTop=0xff000000;
        const auto meter=dm::trackMeter(view,track.index);
        const auto endX=static_cast<int>(row.grid.right());
        const auto last=std::min(time(static_cast<float>(area.getRight())),view.length-1);
        const bool active=editor.kind_==Selection::tempo&&editor.event_&&editor.event_->first==track.index;
        const auto selection=active?editor.selectedTempo():std::nullopt;
        const auto selected=active?std::optional(timingCell(meter,selection?selection->tempo.time:editor.cursor,music::Pulse::beat)):std::nullopt;
        if(selected){
            const auto left=gridX(selected->first);
            row.selectedCell=nativeRect(IntRect{left,area.getY()+1,
                std::max(1,gridX(selected->second)-left),timingTrackHeight-2}).intersect(row.grid);
            if(selected->first>=editor.left_){
                const auto pos=meter.position(selected->first);
                row.selectedBeats.push_back({static_cast<float>(left),pos.beat==1&&pos.tick==0,true});
            }
        }
        std::map<Tick,std::vector<const dm::TempoRef*>> cells;
        for(const auto& ref:view.tempoEvents)if(ref.track==track.index){
            const auto cell=timingCell(meter,ref.tempo.time,music::Pulse::beat);
            if(cell.first<=last)cells[cell.first].push_back(&ref);
        }
        Tick nextCaption=view.length;
        std::string priorCaption;
        for(auto cell=cells.begin();cell!=cells.end();++cell){
            auto& [at,items]=*cell;
            std::stable_sort(items.begin(),items.end(),[](const auto* a,const auto* b){return a->tempo.time<b->tempo.time;});
            const auto* displayed=displayedTempo(track.index,at,items);
            const bool inSelectedBeat=selected&&selected->first==at;
            auto right=endX;
            if(inSelectedBeat)right=std::min(right,captionX(selected->second));
            else{
                if(const auto next=std::next(cell);next!=cells.end())right=std::min(right,captionX(next->first));
                if(selected&&at<selected->first)right=std::min(right,captionX(selected->first));
            }
            const auto left=captionX(at);
            const auto colour=inSelectedBeat||insideStripRange(track.index,displayed->tempo.time)?0xffffffff:0xff000000;
            const auto font=items.size()>1?Font::timingItalic:Font::timingBold;
            TimingLabel label{nativeRect(IntRect{left+1,area.getY(),std::max(1,right-left-2),stripCaptionHeight}),
                juce::String(displayed->tempo.bpm,2).toStdString(),colour,font,0.55f};
            if(at>=editor.left_)nextCaption=std::min(nextCaption,at);
            else{
                row.previous=label;
                const bool cycled=tempoLabels.contains({track.index,at});
                const auto* previous=cycled&&!showActiveTimingContext()?displayed:items.back();
                priorCaption=juce::String(previous->tempo.bpm,2).toStdString();
            }
            row.labels.push_back(std::move(label));
        }
        const auto boundary=meter.boundaryAtOrAfter(std::max<Tick>(0,editor.left_),music::Pulse::beat);
        if(row.previous&&boundary<nextCaption){
            const auto left=gridX(boundary)+1;
            row.inherited=TimingLabel{nativeRect(IntRect{left,area.getY(),
                std::max(0,gridX(nextCaption)-left),stripCaptionHeight}),std::move(priorCaption),timingContextColour,row.previous->font};
        }
        return row;
    }
    desktop::sequence::TimingRow nativeMarkerRow(const dm::TrackInfo& info,IntRect area,
        IntRect clip,const dm::SegmentView& view) const {
        auto row=nativeTimingBackground(info,area,clip,view.length,music::MeterMap(view.meters));
        const bool selectedTrack=editor.kind_==Selection::marker&&editor.event_&&editor.event_->first==info.index;
        row.focused=editor.header_==info.index||selectedTrack;
        const auto track=std::ranges::find_if(view.markers,[&](const auto& marker){return marker.index==info.index;});
        if(track==view.markers.end())return row;
        if(!track->issue.empty()){
            row.labels.push_back({nativeRect(area.withTrimmedLeft(4).withHeight(stripCaptionHeight)),track->issue,
                0xff6b3434,desktop::sequence::Font::caption});
            return row;
        }
        const auto meter=dm::trackMeter(view,info.index);
        const auto end=std::min(view.length,time(static_cast<float>(area.getRight())));
        if(meter.gridLength(editor.left_)/ticksPerPixel()>=3)
            for(auto at=meter.boundaryAtOrAfter(std::max<Tick>(0,editor.left_),music::Pulse::grid);at<end;
                at=meter.boundaryAtOrAfter(at+1,music::Pulse::grid))
                if(meter.position(at).tick!=0) row.snapLines.push_back(static_cast<float>(gridX(at)));
        for(std::size_t i=0;i<track->events.size();++i){
            const auto& event=track->events[i];
            if(event.time<editor.left_||event.time>=end)continue;
            const auto cell=timingCell(meter,event.time,music::Pulse::grid);
            const auto left=gridX(event.time);
            const bool enter=event.kind==dm::MarkerKind::enter;
            const bool selected=(selectedTrack&&editor.event_->second==i)||insideStripRange(info.index,event.time)||
                trackRangeEventSelected(editor.pastedTrackRange_.markers,info.index,i);
            const IntRect box(left,area.getY()+(enter?markerLaneHeight:0)+1,
                std::clamp(gridX(cell.second)-left,3,12),markerLaneHeight-1);
            row.markers.push_back({nativeRect(box),selected?0xffff0000u:enter?0xff00f02fu:0xff0066ffu});
        }
        return row;
    }
    desktop::sequence::TimingRow nativeLyricRow(const dm::TrackInfo& info,IntRect area,
        IntRect clip,const dm::SegmentView& view) const {
        auto row=nativeTimingBackground(info,area,clip,view.length,music::MeterMap(view.meters));
        const bool active=editor.kind_==Selection::lyric&&editor.event_&&editor.event_->first==info.index;
        row.focused=editor.header_==info.index||active;
        row.selectionTop=0xff000000;
        const auto track=std::ranges::find_if(view.lyrics,[&](const auto& lyric){return lyric.index==info.index;});
        if(track==view.lyrics.end())return row;
        if(!track->issue.empty()){
            row.labels.push_back({nativeRect(area.withTrimmedLeft(4).withHeight(stripCaptionHeight)),track->issue,
                0xff6b3434,desktop::sequence::Font::caption});
            return row;
        }
        const auto meter=dm::trackMeter(view,info.index);
        const auto* event=active?editor.selectedLyric():nullptr;
        const auto activeTime=event?event->time:editor.cursor;
        const auto selected=active?std::optional(timingCell(meter,activeTime,music::Pulse::beat)):std::nullopt;
        if(selected&&!event){
            const auto left=gridX(selected->first),right=gridX(std::min(selected->second,view.length));
            if(right>left)row.selectedCell=nativeRect(IntRect{left,area.getY()+1,right-left,eventTrackHeight-2});
        }
        struct LyricLabel {std::size_t index;Tick time;std::size_t count=1;};
        std::map<Tick,LyricLabel> labels;
        const auto end=time(static_cast<float>(area.getRight()));
        for(std::size_t i=0;i<track->events.size();++i){
            const bool chosen=event&&editor.event_->second==i;
            const auto at=chosen?activeTime:track->events[i].time;
            if(at>end||at>=view.length)continue;
            const auto cell=timingCell(meter,at,music::Pulse::beat);
            const auto [entry,inserted]=labels.try_emplace(cell.first,LyricLabel{i,at});
            if(inserted)continue;
            auto& label=entry->second;
            ++label.count;
            if(chosen||((!event||editor.event_->second!=label.index)&&at<label.time)){
                label.index=i;
                label.time=at;
            }
        }
        const auto endX=static_cast<int>(row.grid.right());
        for(auto position=labels.begin();position!=labels.end();++position){
            const auto& [at,label]=*position;
            const auto left=captionX(at);
            const auto next=std::next(position);
            const auto limit=next==labels.end()?endX:std::min(endX,captionX(next->first));
            if(limit<=left)continue;
            const auto& text=track->events[label.index].text;
            const auto beatEnd=captionX(std::min(view.length,nextBeat(meter,at)));
            const IntRect box(left,area.getY()+1,limit-left,eventTrackHeight-2);
            row.lyrics.push_back({nativeRect(box),text.empty()?"Empty":text,static_cast<float>(beatEnd),
                selected&&selected->first==at,label.count>1});
        }
        return row;
    }
    desktop::sequence::TimingRow nativeCommandRow(const dm::TrackInfo& info,IntRect area,
        IntRect clip,const dm::SegmentView& view) const {
        using desktop::sequence::Font;
        using desktop::sequence::TimingLabel;
        auto row=nativeTimingBackground(info,area,clip,view.length,music::MeterMap(view.meters));
        const bool active=editor.kind_==Selection::command&&editor.event_&&editor.event_->first==info.index;
        row.focused=editor.header_==info.index||active;
        const auto track=std::ranges::find_if(view.commands,[&](const auto& command){return command.index==info.index;});
        if(track==view.commands.end())return row;
        if(!track->issue.empty()){
            row.labels.push_back({nativeRect(area.withTrimmedLeft(4).withHeight(stripCaptionHeight)),"Command data unavailable",
                0xff6b3434,Font::caption});
            return row;
        }
        const auto meter=dm::trackMeter(view,info.index);
        const auto selected=active?std::optional(timingCell(meter,editor.cursor,music::Pulse::measure)):std::nullopt;
        if(selected){
            const auto left=gridX(selected->first),right=gridX(std::min(selected->second,view.length));
            if(right>left){
                row.selectedCell=nativeRect(IntRect{left,area.getY()+1,right-left,eventTrackHeight-2});
                row.selectionOutline=static_cast<bool>(editor.selectedCommand());
                row.selectionTop=row.selectionOutline?0xff000035:0xff000000;
                if(row.selectionOutline)
                    visitBeatLines(meter,std::max(selected->first,editor.left_),selected->second-1,[&](int px,const auto& pos){
                        row.selectedBeats.push_back({static_cast<float>(px),pos.beat==1&&pos.tick==0,true});
                    });
            }
        }
        const auto firstMeasure=meter.boundaryAtOrAfter(std::max<Tick>(0,editor.left_),music::Pulse::measure);
        const dm::CommandEvent* previousGroove=nullptr;
        Tick previous=std::numeric_limits<Tick>::min(),next=view.length;
        for(const auto& event:track->events){
            const auto at=event.time;
            if(at>=view.length)continue;
            const auto end=timingCell(meter,at,music::Pulse::measure).second;
            const auto left=captionX(at),right=captionX(std::min(end,view.length));
            const auto colour=selected&&at>=selected->first&&at<selected->second?0xffffffff:0xff000000;
            TimingLabel label{nativeRect(IntRect{left+1,area.getY(),std::max(0,right-left-1),stripCaptionHeight}),
                grooveLabel(event).toStdString(),colour,Font::timingBold,0.65f};
            if(at<editor.left_&&event.groove&&(!previousGroove||at>=previousGroove->time))previousGroove=&event;
            if(at==firstMeasure&&!event.groove)row.labelsBesideInherited.push_back(label.text);
            else if(at>=editor.left_)next=std::min(next,at);
            else if(at>=previous){previous=at;row.previous=label;}
            row.labels.push_back(std::move(label));
        }
        if(previousGroove&&row.previous&&firstMeasure<next){
            auto groove=*previousGroove;
            groove.command=dm::StyleCommand::groove;
            groove.repeat=0;
            auto label=grooveLabel(groove).toStdString();
            if(!label.starts_with('('))label="("+label+")";
            const auto left=gridX(firstMeasure)+1;
            row.inherited=TimingLabel{nativeRect(IntRect{left,area.getY(),
                std::max(0,gridX(next)-left),stripCaptionHeight}),std::move(label),timingContextColour};
        }
        return row;
    }
    desktop::sequence::ControllerLane nativeControllerLane(const Part& row,std::size_t index,
        IntRect area,IntRect clip,const dm::SegmentView& view) const {
        const auto controller=row.info.controllers[index];
        const auto top=area.getY();
        const auto height=area.getHeight();
        const auto meter=dm::trackMeter(view,row.info.track);
        const auto end=sequenceEnd(row,view,meter);
        const auto endX=std::clamp(gridX(end),area.getX(),area.getRight());
        const auto beginX=std::clamp(gridX(row.begin),area.getX(),endX);
        const auto range=stripRange(row.info.track,{beginX,row.y,endX-beginX,row.bottom()-row.y-1});
        const bool active=keyOf(row)==activeKey();
        desktop::sequence::ControllerLane lane;
        lane.area=nativeRect(area);
        lane.clip=nativeRect(clip);
        lane.grid=nativeRect(area.withLeft(beginX).withRight(endX));
        lane.selection=nativeRect(range);
        lane.focused=active&&((ccFocus&&row.selectedController==controller)||noteDropLane==controller);
        lane.bottomRule=area.getBottom()==trackBottom?2.0f:1.0f;
        if(controller.type==3)lane.zeroLine=juce::roundToInt(curveY(top,controller,0,height))-rulerY();
        const auto first=std::max(row.begin,editor.left_);
        const auto last=std::min(time(static_cast<float>(area.getRight())),end-1);
        visitSequenceGridLines(row,meter,first,last,[&](Tick tick){
            const auto pixel=gridX(tick);
            if(pixel>=beginX&&pixel<endX)lane.snapLines.push_back(static_cast<float>(pixel));
        });
        visitBeatLines(meter,first,last,[&](int px,const auto& pos){
            lane.beats.push_back({static_cast<float>(px),pos.beat==1&&pos.tick==0,range.containsX(px)});
        });
        const auto addCurve=[&](const music::Curve& curve,bool selected,bool supported,bool preview){
            if(x(curve.time+curve.duration)<clip.getX()-2||x(curve.time)>clip.getRight()+2)return;
            desktop::sequence::ControllerCurve drawing;
            drawing.selected=selected;
            drawing.colour=!supported?0xff808080u:selected?0xffff0000:eventColour;
            drawing.outlineFollowsBaseline=selected&&controller.type!=4;
            drawing.preview=preview;
            const auto origin=rulerY();
            drawing.baseline=curveY(top,controller,0,height)-origin;
            visitCurveEdge(top,height,curve,[&](float u,float v){drawing.edge.push_back({u,v-origin});});
            if(!preview&&curve.shape==1&&curve.duration<=ticksPerPixel()){
                const auto value=curveY(top,controller,curve.end,height)-origin;
                drawing.instant={static_cast<float>(gridX(curve.time)),std::min(value,drawing.baseline)-0.5f,
                    1,std::abs(value-drawing.baseline)+1};
            }
            lane.curves.push_back(std::move(drawing));
        };
        for(const auto& ref:view.curves)if(visibleCurve(row,controller,ref)){
            const bool selected=active&&row.selectedController==controller&&selectedContains(editor.selection_.curves,ref.index);
            addCurve(ref.curve,selected||insideStripRange(ref.track,ref.curve.time),ref.supported,false);
        }
        if(active&&gesture==Gesture::curve&&row.selectedController==controller){
            if(previewCurve)lane.movingCurves.push_back(nativeRect(curveSelectionBounds(top,height,*previewCurve)));
            for(const auto& change:previewCurveGroup)
                lane.movingCurves.push_back(nativeRect(curveSelectionBounds(top,height,change.curve)));
        }
        if(active&&gesture==Gesture::drawCurve&&previewCurve&&previewCurve->controller==controller)
            addCurve(*previewCurve,true,true,true);
        return lane;
    }
    template<class Draw>
    void visitNativePitches(const Part& row,Draw draw) const {
        for(int pitch=row.rollTopPitch(),top=row.pitchY(pitch);top<row.pianoBottom()&&pitch>=0;top+=row.keyHeight,--pitch){
            const auto pc=pitch%12;
            draw(pitch,top,std::min(top+row.keyHeight,row.pianoBottom()),pc==1||pc==3||pc==6||pc==8||pc==10);
        }
    }
    desktop::sequence::Score nativeScore(const Part& row,const dm::SegmentView& view) const {
        const auto area=pianoNoteArea(row,getWidth());
        const auto map=dm::trackMeter(view,row.info.track);
        const auto end=sequenceEnd(row,view,map);
        const auto endX=std::clamp(gridX(end),headerWidth(),getWidth());
        const auto begin=std::clamp(gridX(row.begin),headerWidth(),endX);
        const auto span=area.withLeft(begin).withRight(endX);
        const auto range=stripRange(row.info.track,span.withBottom(row.bottom()-1));
        desktop::sequence::Score score{
            nativeRect(area),nativeRect(span),nativeRect(range),static_cast<float>(std::clamp(gridX(0),begin,endX)),
            static_cast<float>(std::clamp(gridX(view.length),begin,endX)),isPartRollActive(keyOf(row)),{},{},{},{},{}
        };
        score.compact=!row.expanded;
        if(score.compact&&row.bottom()==trackBottom)score.bottomRule=timelineRuleWidth;
        if(row.expanded)
            visitNativePitches(row,[&](int,int top,int bottom,bool sharp){
                score.pitches.push_back({nativeRect(span.withTop(std::max(top,row.y)).withBottom(bottom)),sharp});
            });
        const auto first=std::max(row.begin,editor.left_);
        const auto last=std::min(time(static_cast<float>(getWidth())),end-1);
        visitSequenceGridLines(row,map,first,last,[&](Tick tick){
            const auto px=gridX(tick);
            if(px>=begin&&px<endX)score.snapLines.push_back(static_cast<float>(px));
        });
        visitBeatLines(map,first,last,[&](int px,const auto& pos){
            score.beats.push_back({static_cast<float>(px),pos.beat==1&&pos.tick==0,range.containsX(px)});
        });
        visitSequenceNotes(row,view,area.toFloat(),[&](auto rectangle,bool selected){
            score.notes.push_back({nativeRect(rectangle),selected});
        });
        return score;
    }
    desktop::sequence::Ruler nativeRuler(const dm::SegmentView& view,IntRect area) const {
        const auto begin=std::clamp(gridX(0),headerWidth(),getWidth());
        const auto end=std::clamp(gridX(view.length),begin,getWidth());
        const auto rangeLeft=editor.range_?std::max(begin,gridX(editor.range_->first)):0;
        const auto rangeRight=editor.range_?std::min(end,gridX(editor.range_->second)):0;
        const auto last=std::min(time(static_cast<float>(getWidth())),view.length-1);
        desktop::sequence::Ruler ruler{
            nativeRect(area),nativeRect(area.withLeft(begin).withRight(end)),
            nativeRect(area.withLeft(rangeLeft).withRight(rangeRight).withTrimmedBottom(1)),
            editor.rulerActive_,measureRuler.getToggleState(),{},{}
        };
        const music::MeterMap meter(view.meters);
        const auto selected=[&](int px){return px>=rangeLeft&&px<rangeRight;};
        visitBeatLines(meter,std::max<Tick>(0,editor.left_),last,[&](int px,const auto& position){
            const bool measure=position.beat==1&&position.tick==0;
            ruler.measures.push_back({{static_cast<float>(px),measure,selected(px)},
                                      measure?std::to_string(position.measure):std::string{}});
        });
        if(clockRuler.getToggleState())
            visitClockRulerMarks(last,begin,end,[&](int px,std::int64_t second,bool major){
                auto label=std::to_string(second);
                if(label.size()<2)label.insert(label.begin(),'0');
                ruler.seconds.push_back({{static_cast<float>(px),major,selected(px)},std::move(label)});
            });
        return ruler;
    }
    bool nativeSequenceActive() const {
        return nativeSequence&&nativeSequence->nativeActive();
    }
    bool nativeTimingRowActive(std::uint32_t trackClass) const {
        return nativeSequenceActive()&&nativeTimingRowEnabled(trackClass);
    }
    static bool nativeTimingRowEnabled(std::uint32_t trackClass) {
        switch(trackClass){
            case dm::meterTrackClass:
            case tempoTrackClass:
            case dm::markerTrackClass:
            case dm::lyricTrackClass:
            case dm::commandTrackClass:
            case dm::bandTrackClass:
            case dm::muteTrackClass:
            case dm::styleTrackClass:
            case dm::segmentTriggerClass:
            case dm::scriptTrackClass:
            case dm::paramTrackClass:
            case dm::waveTrackClass:
            case dm::chordTrackClass:
            case dm::chordMapTrackClass:
            case dm::signpostTrackClass:
                return true;
            default: return false;
        }
    }
    int trackAreaTop() const {return rulerHeight;}
    int waveY(std::size_t lane) const {return waveLanes[lane].y;}
    std::optional<std::size_t> waveRowAt(int y) const {
        for(std::size_t lane=0;lane<waveLanes.size();++lane)
            if(y>=waveY(lane)&&y<waveY(lane)+waveLanes[lane].height())return lane;
        return {};
    }
    std::optional<std::uint32_t> waveLayerAt(std::size_t row,int y) const {
        const auto& lane=waveLanes[row];
        const int dy=y-waveY(row)-waveVariationHeight;
        if(!lane.expanded||dy<0||dy>=static_cast<int>(lane.rows())*lane.layerHeight())return {};
        return lane.firstLayer+static_cast<std::uint32_t>(dy/lane.layerHeight());
    }
    bool waveOccupies(const dm::WaveItem& item,Tick rawTime,Tick snappedTime) const {
        const auto [begin,end]=dm::waveTimelineSpan(item,segmentTempo);
        const auto contains=[&](Tick tick){return tick==begin||(tick>begin&&tick<end);};
        return contains(rawTime)||contains(snappedTime);
    }
    std::optional<WaveDrop> waveDropAt(IntPoint point) const {
        const int visible=editor.getViewPositionY();
        if(point.x<headerWidth()||point.x>=getWidth()||point.y<visible+trackAreaTop()
            ||point.y>=visible+editor.getViewHeight()-scrollHeight)return {};
        const auto row=waveRowAt(point.y);
        if(!row)return {};
        const auto& lane=waveLanes[*row];
        const auto variations=lane.visible()&lane.info.settings.variations;
        if(lane.info.address.part==SIZE_MAX||!variations)return {};
        const auto layer=waveLayerAt(*row,point.y);
        if(lane.expanded&&(!layer||*layer>=dm::waveLayerLimit))return {};
        const auto length=editor.document->segment().length;
        const auto rawTime=time(static_cast<float>(point.x));
        if(rawTime>length)return {};
        const auto tick=std::clamp<Tick>(editor.snapped(rawTime,lane.info.address.track),0,length);
        const auto top=waveY(*row)+(layer?waveVariationHeight
            +static_cast<int>(*layer-lane.firstLayer)*lane.layerHeight():0);
        const auto height=layer?lane.layerHeight():waveHeaderHeight;
        return WaveDrop{lane.info.address,layer.value_or(0),variations,tick,{headerWidth(),top,getWidth()-headerWidth(),height}};
    }
    bool isInterestedInDragSource(const SourceDetails& details) override {
        const auto* source=dynamic_cast<ProjectTreeDrag*>(details.description.getObject());
        const auto document=source?source->document.lock():nullptr;
        return document&&((editor.dropWaveSource&&document->kind()==dm::Kind::wave)
            ||(source->fileRow&&document->kind()==dm::Kind::script));
    }
    void itemDragMove(const SourceDetails& details) override {
        const auto* source=dynamic_cast<ProjectTreeDrag*>(details.description.getObject());
        const auto document=source?source->document.lock():nullptr;
        if(!document||document->kind()!=dm::Kind::wave)return;
        const auto position=timelineDropPoint(details);
        const auto target=waveDropAt(position);
        ++waveDropMoves;
        if(target)++waveDropValidMoves;
        if(target==waveDrop_&&waveDropPointer_==position)return;
        waveDrop_=target;
        waveDropPointer_=position;
        repaint();
    }
    void itemDragExit(const SourceDetails&) override {
        if(!waveDropPointer_)return;
        waveDrop_.reset();
        waveDropPointer_.reset();
        repaint();
    }
    void appendWaveDropDiagnostics(juce::DynamicObject& output) const {
        output.setProperty("waveDropMoves", static_cast<juce::int64>(waveDropMoves));
        output.setProperty("waveDropValidMoves", static_cast<juce::int64>(waveDropValidMoves));
        output.setProperty("waveDropPreviewPaints", static_cast<juce::int64>(waveDropPreviewPaints));
    }
    void itemDropped(const SourceDetails& details) override {
        itemDragExit(details);
        const auto* source=dynamic_cast<ProjectTreeDrag*>(details.description.getObject());
        const auto document=source?source->document.lock():nullptr;
        if(!document)return;
        if(document->kind()!=dm::Kind::wave)return;
        const auto target=waveDropAt(timelineDropPoint(details));
        if(!target)return;
        // Insertion rebuilds the Project Tree. Finish the mouse-up on
        // the source row before any of its components can be replaced.
        juce::MessageManager::callAsync([safe=Reference(this),
            wave=source->document,at=*target,revision=editor.document->revision()]{
            if(auto document=wave.lock();safe&&document&&document->kind()==dm::Kind::wave&&safe->editor.dropWaveSource
                &&safe->editor.document->revision()==revision)
                safe->editor.dropWaveSource(document,at.part,at.layer,at.variations,at.tick);
        });
    }
    IntRect waveDropBadgeBounds(int bottom) const {
        const auto top=editor.getViewPositionY();
        const auto visible=getLocalBounds().withY(top).withHeight(std::max(0,bottom-top));
        const auto position=visible.reduced(8).constrainedPoint(*waveDropPointer_+IntPoint{9,14});
        return {position.x-7,position.y-7,14,14};
    }
    template<class Draw>
    void visitPatternRollBorders(Draw draw) const {
        if(patternLanes.empty())return;
        // The border covers the bottom of the child piano roll on the timeline side.
        const auto left=headerWidth(),width=getWidth()-left;
        const auto visibleScore=IntRect{left,editor.getViewPositionY()+trackAreaTop(),
            width,std::max(0,editor.getViewHeight()-trackAreaTop()-scrollHeight)};
        for(const auto& [key,lane]:patternLanes)if(lane->expanded){
            const IntRect border{left,lane->switchTop()-timelineRuleWidth,width,timelineRuleWidth};
            const auto line=border.getIntersection(visibleScore);
            if(!line.isEmpty())draw(line);
        }
    }
    IntRect positionLine(int column) const {
        const auto top=rulerY();
        const auto gridTop=top+trackAreaTop();
        const auto bottom=std::max(gridTop,top+editor.getViewHeight()-scrollHeight);
        if(column<headerWidth()||column>=getWidth())return {};
        return {column,top,1,bottom-top};
    }
    void repaintPlaybackLine(Tick previous,Tick current) {
        const auto oldLine=positionLine(gridX(previous));
        const auto newLine=positionLine(gridX(current));
        if(oldLine==newLine)return;
        if(nativeSequenceActive()){
            if(!oldLine.isEmpty())nativeSequence->invalidateCanvasArea(oldLine);
            if(!newLine.isEmpty())nativeSequence->invalidateCanvasArea(newLine);
            return;
        }
        if(!oldLine.isEmpty())repaint(oldLine);
        if(!newLine.isEmpty())repaint(newLine);
    }
    int currentPositionColumn() const {
        return editor.playhead_ ? gridX(*editor.playhead_) : editCursorColumn();
    }
    IntRect sequenceInsertPreview(int column,int gridTop,int gridBottom) {
        if(editor.playhead_||!hasTimelineInputFocus())return {};
        const auto* row=sequenceInsertionPart();
        if(!row)return {};
        const auto y=row->pitchY(row->cursorPitch);
        if(y+row->keyHeight<=row->y||y>=row->pianoBottom())return {};
        const auto& view=editor.document->segment();
        if(view.length<=0)return {};
        const auto meter=dm::trackMeter(view,row->info.track);
        const auto insertion=sequenceInsertion(*row,view,meter,editor.cursor);
        auto left=gridX(insertion.start);
        auto width=std::max(1,gridX(insertion.start+insertion.duration)-left);
        if(editor.snap_==0&&insertion.start==editor.cursor&&column>=headerWidth()){
            left=column+1;
            width=std::max(1,juce::roundToInt(insertion.duration/ticksPerPixel()));
        }
        const IntRect preview(left,y+(row->keyHeight-5)/2,width,5);
        return preview.getIntersection(pianoNoteArea(*row,getWidth()).getIntersection(
            {headerWidth(),gridTop,getWidth()-headerWidth(),gridBottom-gridTop}));
    }
    static bool waveVisible(const WaveLane& lane,const dm::WaveItem& item){
        return waveVisible(lane,item,lane.visible());
    }
    static bool waveVisible(const WaveLane& lane,const dm::WaveItem& item,std::uint32_t visible,bool limitToRows=true){
        return (item.variations&visible&lane.info.settings.variations)!=0&&
            (!limitToRows||!lane.expanded||(item.layer>=lane.firstLayer&&item.layer<lane.firstLayer+lane.rows()));
    }
    static bool waveInLayer(const WaveLane& lane,const dm::WaveItem& item,std::size_t layer){
        return dm::WavePartAddress{item.address.track,item.address.part}==lane.info.address&&item.layer==layer;
    }
    static juce::String layerName(std::uint32_t layer){
        juce::String result;
        do{
            result=juce::String::charToString(static_cast<juce::juce_wchar>('a'+layer%26))+result;
            if(layer<26)break;
            layer=layer/26-1;
        }while(true);
        return result;
    }
    struct TrackRow {
        std::size_t index;
        std::uint32_t type;
        int top,height;
    };
    void layoutTracks() {
        trackRows.clear();
        trackBottom=trackAreaTop();
        if(editor.document->kind()!=dm::Kind::segment)return;

        constexpr std::uint32_t typeOrder[]{
            tempoTrackClass,dm::meterTrackClass,dm::chordMapTrackClass,dm::signpostTrackClass,
            dm::chordTrackClass,dm::segmentTriggerClass,dm::commandTrackClass,dm::styleTrackClass,
            dm::patternTrackClass,dm::sequenceTrackClass,dm::bandTrackClass,dm::waveTrackClass,
            dm::scriptTrackClass,dm::paramTrackClass,dm::muteTrackClass,dm::lyricTrackClass,dm::markerTrackClass,
        };
        const auto& tracks=editor.document->segment().tracks;
        std::vector<const dm::TrackInfo*> ordered;
        ordered.reserve(tracks.size());
        for(const auto& track:tracks)
            if(std::ranges::find(typeOrder,track.classId)!=std::end(typeOrder))ordered.push_back(&track);
        std::ranges::sort(ordered,{},[&](const dm::TrackInfo* track){
            const auto type=std::ranges::find(typeOrder,track->classId)-std::begin(typeOrder);
            // Sort by first assigned group. Newer Script Tracks still precede older ones within a group.
            const auto index=track->classId==dm::scriptTrackClass?SIZE_MAX-track->index:track->index;
            return std::tuple{std::countr_zero(track->groups),type,index};
        });
        for(const auto* track:ordered){
            const int top=trackBottom;
            switch(track->classId){
                case dm::sequenceTrackClass:
                    for(const auto& key:partOrder)if(key.first==track->index){
                        auto& row=*parts.at(key);
                        row.y=trackBottom;
                        trackBottom=row.bottom();
                    }
                    break;
                case dm::patternTrackClass:
                    for(const auto& key:patternDisplayOrder)if(key.track==track->index){
                        auto& lane=*patternLanes.at(key);
                        lane.y=trackBottom;
                        trackBottom+=lane.height();
                    }
                    break;
                case dm::waveTrackClass:
                    for(auto& lane:waveLanes)if(lane.info.address.track==track->index){
                        lane.y=trackBottom;
                        trackBottom+=lane.height();
                    }
                    break;
                case dm::paramTrackClass:
                    for(auto& row:paramRows)if(row.address.track==track->index){
                        row.y=trackBottom;
                        trackBottom+=row.height();
                    }
                    break;
                case dm::muteTrackClass:
                    if(const auto lane=muteLanes.find(track->index);lane!=muteLanes.end())
                        trackBottom+=lane->second.height();
                    break;
                default:
                    trackBottom+=rowHeight(track->classId);
                    break;
            }
            if(trackBottom>top)trackRows.push_back({track->index,track->classId,top,trackBottom-top});
        }
    }
    int minimumHeight() const {return std::max(360,trackBottom+scrollHeight);}
    static int rowHeight(std::uint32_t type){
        if(type==tempoTrackClass||type==dm::meterTrackClass)return timingTrackHeight;
        if(type==dm::bandTrackClass)return bandTrackHeight;
        return isCompactEventStrip(type)?eventTrackHeight:24;
    }
    int rowY(std::size_t track,std::uint32_t type) const {
        const auto row=std::ranges::find_if(trackRows,[=](const auto& entry){
            return entry.index==track&&entry.type==type;
        });
        return row==trackRows.end()?trackAreaTop():row->top;
    }
    std::optional<std::size_t> rowAt(int y,std::uint32_t type) const {
        const auto row=std::ranges::find_if(trackRows,[=](const auto& entry){
            return entry.type==type&&y>=entry.top&&y<entry.top+entry.height;
        });
        return row==trackRows.end()?std::nullopt:std::optional(row->index);
    }
    bool isScoreBodyAt(sequence::Point position) const {
        // Keep fractional positions on the header divider out of the score's input view.
        const auto score = position.x >= headerWidth();
        if (!score && position.x >= trackHeaderRight()) return false;
        const auto point=roundedPoint(position);
        const auto y=point.y;
        const auto row=std::ranges::find_if(trackRows,[y](const auto& entry){
            return y>=entry.top&&y<entry.top+entry.height;
        });
        if(row==trackRows.end())return false;
        if(row->type==dm::sequenceTrackClass){
            const auto* part=partAt(y);
            if(!part)return false;
            return score||(part->expanded&&(keyboardArea(*part).contains(point)||y>=part->pianoBottom()));
        }
        if(row->type==dm::patternTrackClass)return patternHeaderAt(y)||patternSwitchAt(y)||patternCCAt(y);
        return nativeTimingRowEnabled(row->type);
    }
    int beatWidth(Tick tick,const music::MeterMap& map) const {
        return std::clamp(static_cast<int>(map.beatLength(tick)/ticksPerPixel()),4,96);
    }
    int timedWidth(Selection kind,Tick tick,const music::MeterMap& map) const {
        if(kind==Selection::signpost||kind==Selection::styleRef)
            return std::max(1,gridX(tick+map.measureLength(tick))-gridX(tick));
        if(kind==Selection::marker)return std::min(20,beatWidth(tick,map));
        if(kind==Selection::segmentRef||kind==Selection::scriptCall)
            return std::clamp(gridX(map.boundaryAtOrAfter(tick+1,music::Pulse::beat))-gridX(tick),1,96);
        return beatWidth(tick,map);
    }
    Tick timedPosition(Tick tick,Selection kind,const music::MeterMap& map) const {
        if(kind==Selection::styleRef)return map.measureStart(tick);
        if(kind==Selection::marker||kind==Selection::lyric||kind==Selection::parameter||kind==Selection::segmentRef||kind==Selection::scriptCall)
            return std::clamp<Tick>(snapPosition(map,tick,editor.snap_),
                0,editor.document->segment().length-1);
        return tick-map.position(tick).tick;
    }
    struct StripItem {
        std::size_t index;
        Tick time,anchor;
        juce::String label;
        bool lower=false;
        std::optional<Tick> relatedTime;
    };
    struct StripItemHit {
        TrackRow row;
        Selection kind;
        StripItem item;
    };
    struct StripPlacement {
        Tick time;
        std::optional<StripItem> occupant;
    };
    struct StripDrag {
        StripItemHit source;
        std::uint64_t revision;
        std::optional<StripPlacement> destination;
    };
    std::optional<StripDrag> stripDrag;
    bool copyStripDrag=false;

    static music::Pulse stripPulse(Selection kind) {
        switch(kind){
            case Selection::meter:case Selection::signpost:case Selection::command:case Selection::styleRef:
                return music::Pulse::measure;
            case Selection::marker:return music::Pulse::grid;
            default:return music::Pulse::beat;
        }
    }
    static std::optional<Selection> movableStrip(std::uint32_t type) {
        switch(type){
            case tempoTrackClass:return Selection::tempo;
            case dm::meterTrackClass:return Selection::meter;
            case dm::bandTrackClass:return Selection::band;
            case dm::chordTrackClass:return Selection::chord;
            case dm::signpostTrackClass:return Selection::signpost;
            case dm::commandTrackClass:return Selection::command;
            case dm::lyricTrackClass:return Selection::lyric;
            case dm::markerTrackClass:return Selection::marker;
            case dm::segmentTriggerClass:return Selection::segmentRef;
            case dm::styleTrackClass:return Selection::styleRef;
            case dm::scriptTrackClass:return Selection::scriptCall;
            default:return {};
        }
    }
    juce::String chordCaption(const dm::ChordEvent& chord) const {
        juce::String label;
        if(const auto level=music::subChordForLevel(chord.harmony,0)){
            const auto root=chord.harmony.subChords[*level].root;
            label=juce::String(root/12+1)+chordPitchName(root,editor.chordFlats_);
        }
        label+=juce::String(chord.name);
        if(chord.hiddenFromChordRhythm)label="("+label+")";
        if(chord.harmony.flags&music::silentChord)label+=" (silent)";
        return label;
    }
    juce::String triggerCaption(const dm::SegmentTrigger& event) const {
        juce::String label="Empty";
        if(event.reference){
            if(editor.segmentRefName)label=editor.segmentRefName(event);
            else label=juce::String(event.reference->name.empty()?event.reference->filename:event.reference->name);
        }
        if(event.itemFlags&dm::triggerMotif){
            const auto motif=event.motif.empty()?juce::String("<None>"):juce::String::fromUTF8(event.motif.c_str());
            label=motif+" ("+label+")";
        }
        return label;
    }
    std::vector<StripItem> stripItems(std::size_t track,Selection kind,const music::MeterMap& meter) const {
        const auto& view=editor.document->segment();
        std::vector<StripItem> items;
        const auto add=[&](std::size_t index,Tick time,juce::String label,bool lower=false,std::optional<Tick> related={}){
            items.push_back({index,time,meter.boundaryAtOrBefore(time,stripPulse(kind)),std::move(label),lower,related});
        };
        const auto visit=[&](const auto& tracks,const auto& callback){
            const auto lane=std::ranges::find(tracks,track,&std::remove_cvref_t<decltype(tracks.front())>::index);
            if(lane==tracks.end())return;
            if constexpr(requires{lane->issue;})
                if(!lane->issue.empty())return;
            for(std::size_t index=0;index<lane->events.size();++index)callback(index,lane->events[index]);
        };
        switch(kind){
            case Selection::tempo:
                for(const auto& ref:view.tempoEvents)if(ref.track==track)
                    add(ref.index,ref.tempo.time,juce::String(ref.tempo.bpm,2));
                break;
            case Selection::meter:
                for(const auto& ref:view.meterEvents)if(ref.track==track)
                    add(ref.index,ref.meter.time,juce::String(ref.meter.beats)+"/"+juce::String(ref.meter.denominator));
                break;
            case Selection::band:
                for(const auto& band:view.bands)if(band.address.track==track&&!band.milliseconds)
                    add(band.address.event,band.logical,band.band.name,false,band.physical);
                break;
            case Selection::chord:
                visit(view.chords,[&](auto index,const auto& value){add(index,value.time,chordCaption(value));});
                break;
            case Selection::signpost:
                visit(view.signposts,[&](auto index,const auto& value){
                    auto label=juce::String(dm::signpostGroups(value.chords));
                    add(index,value.time,value.chords&dm::signpostCadence?"^"+label:label);
                });
                break;
            case Selection::command:
                visit(view.commands,[&](auto index,const auto& value){add(index,value.time,grooveLabel(value));});
                break;
            case Selection::lyric:
                visit(view.lyrics,[&](auto index,const auto& value){
                    add(index,value.time,value.text.empty()?"Empty":juce::String::fromUTF8(value.text.c_str()),false,value.logical);
                });
                break;
            case Selection::marker:
                visit(view.markers,[&](auto index,const auto& value){
                    const bool enter=value.kind==dm::MarkerKind::enter;
                    add(index,value.time,enter?"Enter":"Play",enter);
                    items.back().anchor=value.time;
                });
                break;
            case Selection::segmentRef:
                visit(view.triggers,[&](auto index,const auto& value){
                    if(value.issue.empty())add(index,value.logical,triggerCaption(value),false,value.time);
                });
                break;
            case Selection::styleRef:
                if(!editor.document->root().find("LIST","sply"))
                    for(const auto& ref:editor.styles_)if(ref.track==track)
                        add(ref.index,ref.time,!ref.source.assigned()?"Empty":ref.source.name.empty()?ref.source.filename:ref.source.name);
                break;
            case Selection::scriptCall:{
                const auto lane=std::ranges::find(view.scripts,track,&dm::ScriptTrack::index);
                if(lane==view.scripts.end()||lane->referenceTime||!lane->issue.empty())break;
                for(std::size_t i=0;i<lane->events.size();++i){
                    const auto& entry=lane->events[i];
                    if(!entry.issue.empty())continue;
                    add(i,entry.time,entry.routine.empty()?"Empty":juce::String::fromUTF8(entry.routine.c_str()),false,entry.logical);
                    items.back().anchor=dm::scriptStartBeat(meter,entry.time,view.length);
                }
                break;
            }
            default:break;
        }
        return items;
    }
    bool inEventArea(IntPoint point) const {
        return point.x>=headerWidth()&&point.x<editor.getViewWidth()&&point.y>=rulerY()+rulerHeight&&
            point.y<editor.getViewPositionY()+editor.getViewHeight()-scrollHeight;
    }
    std::optional<StripItemHit> hitStripItem(IntPoint point) const {
        if(!inEventArea(point))return {};
        const auto& view=editor.document->segment();
        if(const auto at=time(static_cast<float>(point.x));at<0||at>=view.length)return {};
        const auto row=std::ranges::find_if(trackRows,[&](const auto& r){
            return point.y>=r.top&&point.y<r.top+r.height;
        });
        if(row==trackRows.end())return {};
        const auto kind=movableStrip(row->type);
        if(!kind||(*kind!=Selection::marker&&point.y>=row->top+stripCaptionHeight))return {};
        const auto map=dm::trackMeter(view,row->index);
        auto items=stripItems(row->index,*kind,map);
        const bool lower=*kind==Selection::marker&&point.y>=row->top+markerLaneHeight;
        const StripItem* chosen=nullptr;
        const auto preferred=[&](const StripItem& item){
            if(*kind==Selection::tempo){
                const auto selected=tempoLabels.find({row->index,item.anchor});
                if(selected!=tempoLabels.end())return selected->second==item.index;
            }
            if(*kind==Selection::scriptCall)
                if(const auto front=editor.scriptRoutineFront(row->index,item.anchor))return *front==item.index;
            if(*kind==Selection::segmentRef)
                if(const auto front=editor.segmentTriggerFront(row->index,item.anchor))return *front==item.index;
            return editor.kind_==*kind&&editor.event_==std::pair(row->index,item.index);
        };
        for(const auto& item:items){
            if(item.lower!=lower||item.anchor<0||captionX(item.anchor)>point.x||
                (*kind==Selection::marker&&item.anchor<editor.left_))continue;
            if(!chosen||item.anchor>chosen->anchor||(item.anchor==chosen->anchor&&
                (preferred(item)||(!preferred(*chosen)&&(*kind==Selection::band||item.time<chosen->time)))))
                chosen=&item;
        }
        if(!chosen)return {};
        const auto left=captionX(chosen->anchor);
        const auto width=*kind==Selection::marker?
            std::clamp(gridX(map.boundaryAtOrAfter(chosen->time+1,music::Pulse::grid))-left,3,12):
            std::clamp(stripCaptionTextWidth(chosen->label)+5,10,200);
        if(point.x>=left+width)return {};
        return StripItemHit{*row,*kind,*chosen};
    }
    void armStripDrag(const StripItemHit& hit) {
        stripDrag=StripDrag{hit,editor.document->revision(),{}};
        gesture=Gesture::timedEvent;
    }
    std::optional<StripPlacement> stripDestination(const PointerInput& e) const {
        if(!stripDrag||!inEventArea(e.getPosition())||
           (e.getDistanceFromDragStartX()==0&&editor.left_==startLeft))return {};
        if(rowAt(e.y,stripDrag->source.row.type)!=stripDrag->source.row.index)return {};
        return stripDestination(*stripDrag,time(e.position.x));
    }
    std::optional<StripPlacement> stripDestination(const StripDrag& drag,Tick pointer) const {
        if(drag.revision!=editor.document->revision())return {};
        const auto& [row,kind,item]=drag.source;
        const auto& view=editor.document->segment();
        if(pointer<0||pointer>=view.length)return {};
        const auto map=dm::trackMeter(view,row.index);
        const auto pulse=stripPulse(kind);
        const auto before=map.boundaryAtOrBefore(pointer,pulse),after=map.boundaryAtOrAfter(pointer,pulse);
        const auto at=after<view.length&&pointer-before>after-pointer?after:before;
        if(at==item.anchor||at<0||at>=view.length)return {};
        const auto items=stripItems(row.index,kind,map);
        const auto occupied=std::ranges::find_if(items,[&](const auto& other){
            return other.index!=item.index&&other.lower==item.lower&&other.anchor==at;
        });
        if(kind==Selection::lyric&&item.relatedTime){
            const auto logical=*item.relatedTime+(occupied==items.end()?at-item.anchor:occupied->time-item.time);
            if(logical<0||logical>=view.length)return {};
            if(occupied!=items.end()&&occupied->relatedTime){
                const auto otherLogical=*occupied->relatedTime+item.time-occupied->time;
                if(otherLogical<0||otherLogical>=view.length)return {};
            }
        }
        return StripPlacement{at,occupied==items.end()?std::nullopt:std::optional(*occupied)};
    }
    std::size_t exchangeStripItems(producer::formats::Chunk& root,const StripItemHit& source,const StripItem& other) {
        const auto& [row,kind,item]=source;
        const auto track=row.index;
        switch(kind){
            case Selection::tempo:case Selection::meter:case Selection::signpost:case Selection::command:
                dm::exchangeTimingEvents(root,track,item.index,other.index);
                return other.index;
            case Selection::chord:
                dm::exchangeChordEvents(root,track,item.index,other.index);
                return other.index;
            case Selection::marker:
                return dm::exchangeMarkerEvents(root,track,item.index,other.index);
            case Selection::lyric:
                dm::exchangeLyricEvents(root,track,item.index,other.index);
                return other.index;
            case Selection::styleRef:
                dm::exchangeStyleReferences(root,track,item.index,other.index);
                return item.index;
            case Selection::band:{
                const auto move=[&](const StripItem& event,Tick at){
                    auto band=dm::bandAt(root,{track,event.index});
                    dm::setBandEvent(root,track,event.index,at,event.relatedTime.value_or(event.time)+at-event.time,band);
                };
                move(item,other.time);
                move(other,item.time);
                return item.index;
            }
            default:return item.index;
        }
    }
    std::size_t writeStripPlacement(producer::formats::Chunk& root,const StripItemHit& source,Tick at,bool copy) {
        const auto& [row,kind,item]=source;
        const auto track=row.index;
        const auto index=copy?std::nullopt:std::optional(item.index);
        switch(kind){
            case Selection::tempo:{
                auto value=editor.selectedTempo()->tempo;value.time=at;
                return dm::setTempoEvent(root,track,index,value);
            }
            case Selection::meter:{
                auto value=editor.selectedMeter()->meter;value.time=at;
                dm::changeMeterAtMeasure(root,track,index,value);
                const auto edited=dm::inspectSegment(root);
                const auto result=std::ranges::find_if(edited.meterEvents,[&](const auto& ref){
                    return ref.track==track&&ref.meter.time==at;
                });
                return result==edited.meterEvents.end()?SIZE_MAX:result->index;
            }
            case Selection::band:{
                auto payload=dm::bandAt(root,{track,item.index});
                if(copy){
                    const auto id=dm::newGuid();
                    if(auto* guid=payload.find("guid"))guid->data.assign(id.begin(),id.end());
                    else payload.children.push_back(producer::formats::leaf("guid",{id.begin(),id.end()}));
                }
                return dm::setBandEvent(root,track,index,at,item.relatedTime.value_or(item.time)+at-item.time,payload);
            }
            case Selection::chord:{
                auto value=*editor.selectedChord();value.time=at;
                return dm::setChordEvent(root,track,index,std::move(value));
            }
            case Selection::signpost:{
                auto value=*editor.selectedSignpost();value.time=at;
                return dm::setSignpost(root,track,index,value);
            }
            case Selection::command:{
                auto value=*editor.selectedCommand();value.time=at;
                return dm::setCommandEvent(root,track,index,value);
            }
            case Selection::marker:{
                auto value=*editor.selectedMarker();value.time=at;
                return dm::setMarkerEvent(root,track,index,value);
            }
            case Selection::lyric:{
                auto value=*editor.selectedLyric();
                const auto meter=dm::trackMeter(editor.document->segment(),track);
                value.logical+=at-meter.boundaryAtOrBefore(value.time,music::Pulse::beat);
                value.time=at;
                return dm::setLyricEvent(root,track,index,std::move(value));
            }
            case Selection::styleRef:
                if(copy)return dm::copyStyleReference(root,track,item.index,at);
                dm::moveStyleReference(root,track,item.index,at);
                return item.index;
            default:return SIZE_MAX;
        }
    }
    void finishStripDrag(const PointerInput& e) {
        const auto destination=e.mouseWasDraggedSinceMouseDown()?stripDestination(e):std::nullopt;
        const auto drag=std::exchange(stripDrag,std::nullopt);
        gesture=Gesture::none;
        if(!drag||!destination)return;
        commitStripDrag(*drag,*destination,e.mods.isAltDown());
    }
    void commitStripDrag(const StripDrag& drag,const StripPlacement& destination,bool copy) {
        const auto& source=drag.source;
        const auto track=source.row.index;
        if(editor.kind_!=source.kind||editor.event_!=std::pair(track,source.item.index))return;
        if(copy&&destination.occupant)return;
        std::size_t index=source.item.index;
        const bool changed=editor.document->apply(copy?"Copy Track Event":"Move Track Event",[&](auto& root){
            index=destination.occupant?exchangeStripItems(root,source,*destination.occupant):
                writeStripPlacement(root,source,destination.time,copy);
        },producer::project::Document::HistoryOnSave::retain,drag.revision);
        if(!changed)return;
        editor.event_=std::pair(track,index);
        editor.cursor=destination.time;
        if(source.kind==Selection::band)bandCellStart=destination.time;
        editor.refreshDocument();
        if(source.kind==Selection::tempo)
            selectTimingCell(source.kind,track,destination.time,destination.time,index);
        if(editor.changed)editor.changed();
    }
    struct StripGroupPlacement {
        StripItem item;
        Tick offset,destination;
    };
    std::vector<StripGroupPlacement> positionStripGroup(std::size_t track,Selection kind,
            const std::vector<std::size_t>& selected,Tick delta,bool copy) const {
        const auto& view=editor.document->segment();
        const auto meter=dm::trackMeter(view,track);
        const auto items=stripItems(track,kind,meter);
        const auto anchor=[&](Tick time){
            return kind==Selection::scriptCall?dm::scriptStartBeat(meter,time,view.length):
                meter.boundaryAtOrBefore(time,music::Pulse::beat);
        };
        std::vector<StripGroupPlacement> positions;
        for(const auto& item:items)if(selectedContains(selected,item.index))
            positions.push_back({item,delta,anchor(item.time+delta)});
        if(positions.size()!=selected.size())return {};
        const auto moved=positions.size();
        std::map<Tick,Tick> from;
        for(const auto& placement:positions)from.try_emplace(placement.destination,placement.item.anchor);
        std::set<Tick> exchangedCells;
        for(std::size_t i=0;i<moved;++i){
            const auto destination=positions[i].destination;
            const auto displayed=kind==Selection::scriptCall?editor.scriptRoutineFront(track,destination):
                editor.segmentTriggerFront(track,destination);
            const StripItem* occupant=nullptr;
            for(const auto& item:items){
                if(item.anchor!=destination||(!copy&&selectedContains(selected,item.index)))continue;
                if(!occupant||displayed==item.index||(displayed!=occupant->index&&item.time<occupant->time))
                    occupant=&item;
            }
            if(!occupant)continue;
            if(copy)return {};
            if(!exchangedCells.insert(destination).second)continue;
            auto start=positions[i].item.anchor;
            // Follow overlapping selected cells back to the position vacated by the group.
            for(std::size_t depth=0;from.contains(start);++depth){
                if(depth>=moved)return {};
                start=from.at(start);
            }
            const auto offset=start-occupant->anchor;
            const auto fits=[&](Tick time){return time+offset>=0&&time+offset<view.length;};
            if(!fits(occupant->time)||(occupant->relatedTime&&!fits(*occupant->relatedTime)))return {};
            positions.push_back({*occupant,offset,anchor(occupant->time+offset)});
        }
        return positions;
    }
    std::vector<std::size_t> commitStripGroup(std::size_t track,Selection kind,
            const std::vector<std::size_t>& selected,Tick delta,bool copy,std::uint64_t revision) {
        const auto group=positionStripGroup(track,kind,selected,delta,copy);
        if(group.empty())return {};
        std::vector<dm::TimedTrackPlacement> placements;
        for(const auto& position:group)placements.push_back({position.item.index,position.offset});
        std::vector<std::size_t> placed;
        const auto title=kind==Selection::scriptCall?(copy?"Copy Routine(s)":"Move Routine(s)"):
            (copy?"Copy Segment Trigger(s)":"Move Segment Trigger(s)");
        editor.commit(title,[&](auto& root){placed=dm::placeTimedTrackEvents(root,track,placements,copy);},revision);
        placed.resize(std::min(placed.size(),selected.size()));
        std::ranges::sort(placed);
        return placed;
    }
    struct StripDragBounds {
        IntRect source,target;
    };
    StripDragBounds stripDragBounds(const TrackRow& row,Selection kind,const StripItem& item,
                                    Tick destination,int captionWidth) const {
        const bool marker=kind==Selection::marker;
        const auto top=row.top+(marker&&item.lower?markerLaneHeight:0)+1;
        const auto height=(marker?markerLaneHeight:std::min(stripCaptionHeight+3,row.height))-2;
        if(marker){
            const auto meter=dm::trackMeter(editor.document->segment(),row.index);
            captionWidth=std::clamp(gridX(meter.boundaryAtOrAfter(destination+1,music::Pulse::grid))-gridX(destination),3,12);
        }
        return {{gridX(item.anchor),top,captionWidth,height},{gridX(destination),top,captionWidth,height}};
    }
    template<class Draw>
    void visitStripDragCaptions(Draw draw) const {
        if(stripDrag&&stripDrag->destination&&stripDrag->revision==editor.document->revision()){
            const auto& [row,kind,item]=stripDrag->source;
            const auto& [destination,occupant]=*stripDrag->destination;
            if(occupant&&copyStripDrag)return;
            draw(row,kind,item,destination,!occupant);
            if(occupant)draw(row,kind,*occupant,item.anchor,false);
            return;
        }
        const bool trigger=gesture==Gesture::triggerSelection&&triggerDrop.has_value();
        if(!trigger&&(gesture!=Gesture::scriptGroupMove||!scriptGroupPreview))return;
        if((trigger?triggerDrag.revision:scriptDrag.revision)!=editor.document->revision())return;
        const auto track=trigger?triggerDrag.track:scriptDrag.track;
        const auto row=std::ranges::find(trackRows,track,&TrackRow::index);
        if(row==trackRows.end())return;
        const auto kind=trigger?Selection::segmentRef:Selection::scriptCall;
        const auto& indices=trigger?triggerDrag.items:scriptDrag.items;
        const auto delta=trigger?*triggerDrop-triggerDrag.beat:scriptGroupPreview;
        const auto placements=positionStripGroup(track,kind,indices,delta,copyStripDrag);
        for(const auto& position:placements)
            draw(*row,kind,position.item,position.destination,placements.size()==indices.size());
    }
    void paintNativeStripDrag(desktop::sequence::Painter& painter) const {
        using desktop::sequence::Font;
        const IntRect plot{headerWidth(),rulerY()+trackAreaTop(),std::max(0,editor.getViewWidth()-headerWidth()),
            std::max(0,editor.getViewHeight()-trackAreaTop()-scrollHeight)};
        painter.clip(nativeRect(plot),[&]{
            visitStripDragCaptions([&](const auto& row,auto kind,const auto& item,Tick destination,bool showSource){
                const auto text=item.label.toRawUTF8();
                const auto width=std::clamp(stripCaptionTextWidth(item.label)+9,16,186);
                const auto [source,target]=stripDragBounds(row,kind,item,destination,width);
                if(showSource){
                    if(!copyStripDrag)painter.fill(nativeRect(source),0x85ffffff);
                    painter.outline(nativeRect(source),0xffbfcddd);
                }
                if(kind==Selection::marker)painter.fill(nativeRect(target),item.lower?0xff00f02f:0xff0066ff);
                else{
                    painter.fill(nativeRect(target),0xffe2f0ff);
                    painter.text(nativeRect(target.reduced(3,0)),text,Font::timingBold,12,0xff14365b,
                        desktop::sequence::TextAlignment::left,.6f,true);
                }
                painter.outline(nativeRect(target),0xff225aa3);
                painter.fill(nativeRect(target.withWidth(2)),0xff225aa3);
            });
        });
    }
    using TimingCell=std::pair<Tick,Tick>;
    static TimingCell timingCell(const music::MeterMap& map,Tick at,music::Pulse pulse){
        const auto begin=map.boundaryAtOrBefore(at,pulse);
        return {begin,map.boundaryAtOrAfter(begin+1,pulse)};
    }
    static std::vector<std::size_t> segmentTriggersIn(const dm::SegmentTriggerTrack& track,TimingCell cell) {
        std::vector<std::size_t> choices;
        for(std::size_t i=0;i<track.events.size();++i){
            const auto logical=track.events[i].logical;
            if(logical>=cell.first&&logical<cell.second)choices.push_back(i);
        }
        std::ranges::sort(choices,[&](auto a,auto b){
            return std::pair{track.events[a].time,a}<std::pair{track.events[b].time,b};
        });
        return choices;
    }
    static std::vector<std::size_t> scriptRoutinesIn(const dm::ScriptTrack& track,const music::MeterMap& meter,
        Tick beat,Tick length) {
        std::vector<std::size_t> choices;
        for(std::size_t i=0;i<track.events.size();++i){
            if(dm::scriptStartBeat(meter,track.events[i].time,length)==beat)choices.push_back(i);
        }
        std::ranges::sort(choices,[&](auto a,auto b){
            return std::pair{track.events[a].time,a}<std::pair{track.events[b].time,b};
        });
        return choices;
    }
    std::size_t scriptCaptionIndex(std::size_t track,Tick beat,const std::vector<std::size_t>& choices) const {
        const auto front=editor.scriptRoutineFront(track,beat);
        const bool frontInCell=front&&selectedContains(choices,*front);
        if(const auto* group=editor.selectedScriptRoutineGroup()){
            const auto firstSelected=std::ranges::find_if(choices,[&](auto index){
                return std::ranges::binary_search(group->events,index);
            });
            if(firstSelected!=choices.end())
                return frontInCell&&std::ranges::binary_search(group->events,*front)?*front:*firstSelected;
        }
        return frontInCell?*front:choices.front();
    }
    static std::vector<std::size_t> lyricsIn(const dm::LyricTrack& track,TimingCell cell) {
        std::vector<std::size_t> choices;
        for(std::size_t i=0;i<track.events.size();++i){
            const auto time=track.events[i].time;
            if(time>=cell.first&&time<cell.second)choices.push_back(i);
        }
        std::sort(choices.begin(),choices.end(),[&](auto a,auto b){
            return std::pair(track.events[a].time,a)<std::pair(track.events[b].time,b);
        });
        return choices;
    }
    static std::vector<std::size_t> markersIn(const dm::MarkerTrack& track,dm::MarkerKind kind,TimingCell cell) {
        std::vector<std::size_t> choices;
        for(std::size_t i=0;i<track.events.size();++i){
            const auto& event=track.events[i];
            if(event.kind==kind&&event.time>=cell.first&&event.time<cell.second)choices.push_back(i);
        }
        return choices;
    }
    std::vector<const dm::TempoRef*> temposIn(std::size_t track,TimingCell cell) const {
        std::vector<const dm::TempoRef*> result;
        for(const auto& ref:editor.document->segment().tempoEvents)
            if(ref.track==track&&ref.tempo.time>=cell.first&&ref.tempo.time<cell.second)result.push_back(&ref);
        std::stable_sort(result.begin(),result.end(),[](const auto* a,const auto* b){return a->tempo.time<b->tempo.time;});
        return result;
    }
    const dm::TempoRef* displayedTempo(std::size_t track,Tick beat,const std::vector<const dm::TempoRef*>& choices) const {
        const auto preferred=tempoLabels.find({track,beat});
        if(preferred!=tempoLabels.end()){
            const auto found=std::find_if(choices.begin(),choices.end(),[&](const auto* event){return event->index==preferred->second;});
            if(found!=choices.end())return *found;
        }
        return choices.empty()?nullptr:choices.front();
    }
    void selectTimingCell(Selection kind,std::size_t track,Tick at,std::optional<Tick> exact={},std::optional<std::size_t> tempoIndex={}){
        const auto& view=editor.document->segment();
        const auto map=dm::trackMeter(view,track);
        const auto cell=timingCell(map,exact.value_or(at),kind==Selection::tempo?music::Pulse::beat:music::Pulse::measure);
        ccFocus=false;
        editor.clearSelection(false);
        editor.kind_=kind;
        editor.event_=std::pair(track,SIZE_MAX);
        editor.cursor=at;
        if(kind==Selection::tempo){
            const auto choices=temposIn(track,cell);
            auto* selected=displayedTempo(track,cell.first,choices);
            if(exact)for(const auto* item:choices)
                if(item->tempo.time==*exact&&(!tempoIndex||item->index==*tempoIndex)){selected=item;break;}
            if(selected){
                editor.event_->second=selected->index;
                if(choices.size()>1)tempoLabels[{track,cell.first}]=selected->index;
            }
        }else{
            for(const auto& ref:view.meterEvents)if(ref.track==track&&ref.meter.time==cell.first){
                editor.event_->second=ref.index;break;
            }
            // Selecting an empty measure can retain the last visible signature as a caption.
            const auto source=map.at(at).time;
            if(!exact&&editor.event_->second==SIZE_MAX&&source>=editor.left_)
                meterCaptionSources[track]=source;
        }
        editor.notifySelection();
    }
    music::Meter meterForInsert(std::size_t track,const music::MeterMap& map,Tick cursor) const {
        const auto pinned=meterCaptionSources.find(track);
        return map.at(pinned!=meterCaptionSources.end()&&pinned->second<editor.left_?pinned->second:cursor);
    }
    void refreshMeterCaptions(const dm::SegmentView& view) {
        const auto key=[](const dm::MeterRef& ref){
            return std::tuple(ref.track,ref.meter.time,ref.meter.beats,ref.meter.denominator,ref.meter.grids);
        };
        if(std::ranges::equal(meterCaptionEvents,view.meterEvents,{},key,key))return;
        meterCaptionEvents=view.meterEvents;
        meterCaptionSources.clear();
    }
    void refreshTempoCaptions(const dm::SegmentView& view) {
        const auto key=[](const dm::TempoRef& ref){return std::tuple(ref.track,ref.index,ref.tempo.time,ref.tempo.bpm);};
        if(std::ranges::equal(tempoCaptionEvents,view.tempoEvents,{},key,key))return;
        tempoCaptionEvents=view.tempoEvents;
        tempoLabels.clear();
    }
    bool hasMultipleTempos() const {
        const auto ref=editor.selectedTempo();
        if(!ref)return false;
        const auto map=dm::trackMeter(editor.document->segment(),ref->track);
        return temposIn(ref->track,timingCell(map,ref->tempo.time,music::Pulse::beat)).size()>1;
    }
    void cycleTempo(){
        const auto ref=editor.selectedTempo();
        if(!ref)return;
        const auto map=dm::trackMeter(editor.document->segment(),ref->track);
        const auto choices=temposIn(ref->track,timingCell(map,ref->tempo.time,music::Pulse::beat));
        if(choices.size()<2)return;
        const auto current=std::ranges::find_if(choices,[&](const auto* item){return item->index==ref->index;});
        const auto* selected=current==choices.end()||std::next(current)==choices.end()?choices.front():*std::next(current);
        selectTimingCell(Selection::tempo,ref->track,editor.cursor,selected->tempo.time,selected->index);
    }
    void openTrackContextMenu(IntPoint point, const desktop::MenuModel& menu, desktop::ClassicContextMenu::Style style,
                              std::function<void(int)> perform, const char* name = "Timeline menu",
                              const char* failure = "PRODUCER_TIMELINE_MENU_SURFACE_FAILURE") {
        if (!editor.nativeContextMenu_) editor.nativeContextMenu_ = std::make_unique<desktop::ClassicContextMenu>();
        editor.nativeContextMenu_->openOnScreen(editor.directEditorView(),
            {static_cast<float>(point.x), static_cast<float>(point.y), 1, 1}, menu, name, failure, style,
            [safe = Timeline::Reference(&editor)] { return safe != nullptr; }, std::move(perform));
    }

    void openTimedCellMenu(IntPoint point, const desktop::MenuModel& menu, int width, std::function<void(int)> perform) {
        openTrackContextMenu(point, menu, {.standard=true,.minimumWidth=width,.fontHeight=13,.padding=3},
            std::move(perform), "Timed track cell menu", "PRODUCER_TIMED_CELL_MENU_SURFACE_FAILURE");
    }
    void timingMenu(Selection kind,IntPoint screenPosition){
        constexpr int cycle=1,properties=2,deleteTracks=3;
        const EditorClipboard empty;
        const bool lyric=kind==Selection::lyric;
        const bool tempo=kind==Selection::tempo;
        const bool hasCycleItem=lyric||tempo;
        const int insert=lyric?editInsertLyric:tempo?editInsertTempo:editInsertMeter;
        desktop::MenuModel menu;
        const auto add=[&](int id,const char* text,const char* shortcut,bool enabled=true){
            desktop::MenuModel::Item item(TRANS(text));
            item.itemID=id;
            item.shortcutKeyDescription=shortcut;
            item.isEnabled=enabled;
            menu.addItem(std::move(item));
        };
        if(hasCycleItem){
            add(editCut,"Cut","Ctrl+X",false);
            add(editCopy,"Copy","Ctrl+C",false);
            editor.addPasteMenu(menu,empty,"Ctrl+V");
            add(editSelectAll,"Select All","Ctrl+A",false);
            menu.addSeparator();
        }
        add(insert,"Insert","Ins",editor.canCommand(insert,empty));
        add(editDelete,"Delete","Del",editor.canCommand(editDelete,empty));
        if(hasCycleItem){
            menu.addSeparator();
            menu.addItem(cycle,TRANS(lyric?"Cycle Lyrics":"Cycle Tempos"),
                lyric?selectedLyricChoices().size()>1:hasMultipleTempos());
        }
        menu.addSeparator();
        add(editAddTracks,"Add Track(s)...","Ctrl+Ins");
        if(hasCycleItem)add(deleteTracks,"Delete Track(s)","Ctrl+Del",false);
        menu.addSeparator();
        add(properties,"Properties","F11",bool(editor.requestProperties));
        const auto perform = [safe=Reference(this),lyric](int id){
            if(!safe||!id||(lyric&&safe->editor.kind_!=Selection::lyric))return;
            if(id==cycle){
                if(lyric)safe->cycleLyrics();
                else safe->cycleTempo();
            }else if(id==properties){
                if(safe->editor.requestProperties)safe->editor.requestProperties();
            }else if(safe->editor.invokeCommand)safe->editor.invokeCommand(id);
        };
        openTimedCellMenu(screenPosition, menu, lyric ? 215 : tempo ? 217 : 255, perform);
    }
    std::vector<std::size_t> selectedLyricChoices() const {
        const auto* event=editor.selectedLyric();
        if(!event)return {};
        const auto* track=editor.selectedLyricTrack();
        const auto meter=dm::trackMeter(editor.document->segment(),track->index);
        return lyricsIn(*track,timingCell(meter,event->time,music::Pulse::beat));
    }
    void cycleLyrics() {
        const auto choices=selectedLyricChoices();
        if(choices.size()<2)return;
        const auto current=std::find(choices.begin(),choices.end(),editor.event_->second);
        const auto next=std::next(current);
        editor.event_->second=next==choices.end()?choices.front():*next;
        editor.notifySelection();
    }
    void timedTrackCellMenu(IntPoint point,Selection kind,bool canInsert,bool occupied){
        enum { insert=1,deleteTracks,properties,horizIn,horizOut };
        desktop::MenuModel menu;
        const auto add=[&](int id,const char* label,const char* shortcut,bool enabled){
            desktop::MenuModel::Item item(TRANS(label));
            item.itemID=id;
            item.isEnabled=enabled;
            item.shortcutKeyDescription=shortcut;
            menu.addItem(std::move(item));
        };
        add(editCut,"Cut","Ctrl+X",false);
        add(editCopy,"Copy","Ctrl+C",false);
        editor.addPasteMenu(menu,EditorClipboard{},"Ctrl+V");
        add(editSelectAll,"Select All","Ctrl+A",false);
        menu.addSeparator();
        add(insert,"Insert","Ins",canInsert);
        add(editDelete,"Delete","Del",occupied);
        menu.addSeparator();
        add(editAddTracks,"Add Track(s)...","Ctrl+Ins",bool(editor.invokeCommand));
        add(deleteTracks,"Delete Track(s)","Ctrl+Del",false);
        menu.addSeparator();
        add(horizIn,editor.isVertical()?"Time Zoom In":"Horiz Zoom In","I",editor.zoom<maximumZoom);
        add(horizOut,editor.isVertical()?"Time Zoom Out":"Horiz Zoom Out","O",editor.zoom>minimumZoom);
        menu.addSeparator();
        add(properties,"Properties","F11",bool(editor.requestProperties));
        const auto perform = [safe=Reference(this),kind](int id){
            if(!safe||!id||safe->editor.kind_!=kind)return;
            safe->safely([&]{
                if(id==insert){
                    if(kind==Selection::signpost)safe->editor.insertSignpost();
                    else if(kind==Selection::chordMapRef)safe->editor.insertChordMapReference();
                    else if(safe->editor.invokeCommand)safe->editor.invokeCommand(editInsertCommand);
                }else if(id==properties&&safe->editor.requestProperties)safe->editor.requestProperties();
                else if((id==editDelete||id==editAddTracks)&&safe->editor.invokeCommand)safe->editor.invokeCommand(id);
                else if(id==horizIn||id==horizOut)safe->editor.zoomTime(id==horizIn);
            });
        };
        openTimedCellMenu(point, menu, kind == Selection::command ? 222 : 226, perform);
    }
    void segmentTriggerMenu(IntPoint point) {
        const auto* track=editor.selectedSegmentRefTrack();
        if(!track)return;
        const auto* selected=editor.selectedSegmentRef();
        std::vector<std::size_t> choices;
        if(selected){
            const auto meter=dm::trackMeter(editor.document->segment(),track->index);
            choices=segmentTriggersIn(*track,timingCell(meter,selected->logical,music::Pulse::beat));
        }
        constexpr int cycle=1,deleteTrack=2,properties=3;
        const EditorClipboard empty;
        const auto& data=editor.clipboard?editor.clipboard():empty;
        desktop::MenuModel menu;
        const auto add=[&](int id,const char* label,const char* shortcut,bool enabled){
            desktop::MenuModel::Item item(TRANS(label));
            item.itemID=id;
            item.shortcutKeyDescription=shortcut;
            item.isEnabled=enabled;
            menu.addItem(std::move(item));
        };
        add(editCut,"Cut","Ctrl+X",editor.invokeCommand&&editor.canCommand(editCut,data));
        add(editCopy,"Copy","Ctrl+C",editor.invokeCommand&&editor.canCommand(editCopy,data));
        editor.addPasteMenu(menu,data,"Ctrl+V");
        add(editSelectAll,"Select All","Ctrl+A",editor.invokeCommand&&editor.canCommand(editSelectAll,data));
        menu.addSeparator();
        add(editInsertSegmentRef,"Insert","Ins",!editor.header_&&!selected&&editor.canCommand(editInsertSegmentRef,empty));
        add(editDelete,"Delete","Del",editor.invokeCommand&&editor.canCommand(editDelete,data));
        menu.addSeparator();
        menu.addItem(cycle,TRANS("Cycle Items"),choices.size()>1);
        menu.addSeparator();
        add(editAddTracks,"Add Track(s)...","Ctrl+Ins",bool(editor.invokeCommand));
        add(deleteTrack,"Delete Track(s)","Ctrl+Del",true);
        menu.addSeparator();
        add(properties,"Properties","F11",bool(editor.requestProperties));
        const auto perform = [safe=Reference(this),address=*editor.event_,
                revision=editor.document->revision(),choices=std::move(choices)](int id){
            if(!safe)return;
            auto& editor=safe->editor;
            if(editor.kind_!=Selection::segmentRef||editor.event_!=address||
                editor.document->revision()!=revision)return;
            safe->safely([&]{
                if(id==0&&safe->isShowing())safe->focusTimelineInput();
                else if(id==editInsertSegmentRef)editor.insertSegmentRef(true);
                else if(id==cycle&&choices.size()>1){
                    auto next=std::ranges::find(choices,address.second);
                    if(next!=choices.end())++next;
                    editor.event_->second=next==choices.end()?choices.front():*next;
                    editor.notifySelection();
                }
                else if((id==editDelete||id==editAddTracks||id==editSelectAll||id==editCut||id==editCopy||
                    id==editPaste||id==editPasteOverwrite)&&
                    editor.invokeCommand)editor.invokeCommand(id);
                else if(id==properties&&editor.requestProperties)editor.requestProperties();
                else if(id==deleteTrack){
                    editor.clearSelection(false);
                    editor.commit("Delete Segment Trigger Track",[index=address.first](auto& root){
                        dm::deleteSegmentTriggerTrack(root,index);
                    },revision);
                }
            });
        };
        openTrackPasteMenu(point, menu, perform);
    }
    void openTrackPasteMenu(IntPoint point, const desktop::MenuModel& menu, std::function<void(int)> perform) {
        openTrackContextMenu(point, menu,
            {.standard=true,.minimumWidth=217,.fontHeight=12,.submenuMinimumWidth=144,.submenuChevron=true,
             .padding=3,.submenuPadding=3,.muteParentHighlight=true}, std::move(perform));
    }

    void scriptCellMenu(IntPoint point,Tick at) {
        const auto* scripts=editor.selectedScriptTrack();
        if(!scripts||!editor.event_)return;
        const auto* selected=editor.selectedScriptCall();
        const auto* group=editor.selectedScriptRoutineGroup();
        const bool multiple=editor.multipleScriptRoutinesSelected();
        const bool editable=scripts->issue.empty()&&!scripts->referenceTime;
        const auto& segment=editor.document->segment();
        const auto meter=dm::trackMeter(segment,scripts->index);
        const auto beat=selected&&editable?dm::scriptStartBeat(meter,selected->time,segment.length)
                                         :meter.boundaryAtOrBefore(at,music::Pulse::beat);
        const auto choices=editable&&(selected||multiple)?scriptRoutinesIn(*scripts,meter,beat,segment.length)
                                                   :std::vector<std::size_t>{};
        constexpr int insert=1,properties=2,cycle=3,call=4;
        const auto assigned=[](const dm::ScriptTrackEvent& event){
            return event.issue.empty()&&event.reference&&!event.routine.empty();
        };
        const bool canCall=editable&&editor.callScriptRoutine&&
            (multiple?std::ranges::any_of(group->events,[&](auto index){return assigned(scripts->events[index]);})
                  :selected&&assigned(*selected));
        desktop::MenuModel menu;
        const auto add=[&](int id,const char* label,const char* shortcut,bool enabled){
            desktop::MenuModel::Item item(TRANS(label));
            item.itemID=id;
            item.shortcutKeyDescription=shortcut;
            item.isEnabled=enabled;
            menu.addItem(std::move(item));
        };
        const EditorClipboard empty;
        const auto& clipboard=editor.clipboard?editor.clipboard():empty;
        add(editCopy,"Copy","Ctrl+C",editor.invokeCommand&&editor.canCommand(editCopy,clipboard));
        editor.addPasteMenu(menu,clipboard,"Ctrl+V");
        add(editSelectAll,"Select All","Ctrl+A",editable&&editor.invokeCommand&&!scripts->events.empty());
        menu.addSeparator();
        const auto editTime=editor.scriptEditTime();
        add(insert,"Insert","Ins",editable&&!multiple&&!selected&&editTime>=0&&editTime<segment.length);
        add(editDelete,"Delete","Del",selected!=nullptr);
        menu.addSeparator();
        add(call,"Call Routine(s)","Ctrl+R",canCall);
        menu.addItem(cycle,TRANS("Cycle Routines"),editable&&choices.size()>1);
        menu.addSeparator();
        menu.addItem(properties,TRANS("Properties"),editable&&(multiple?bool(editor.requestProperties):selected!=nullptr));
        const auto perform = [safe=Reference(this),address=*editor.event_,
             revision=editor.document->revision(),editTime,choices,beat,canCall,multiple,assigned](int id){
            if(!safe)return;
            auto& editor=safe->editor;
            if(editor.kind_!=Selection::scriptCall||editor.event_!=address||editor.scriptEditTime()!=editTime||
                editor.multipleScriptRoutinesSelected()!=multiple||editor.document->revision()!=revision)return;
            safe->safely([&]{
                if(safe->isShowing())safe->focusTimelineInput();
                if(id==insert)editor.insertScriptCall(true);
                else if(id==properties){
                    if(multiple)editor.requestProperties();
                    else editor.insertScriptCall();
                }
                else if(id==call&&canCall&&editor.callScriptRoutine){
                    if(!multiple){
                        const auto event=*editor.selectedScriptCall();
                        editor.callScriptRoutine(event);
                        return;
                    }
                    std::vector<dm::ScriptTrackEvent> events;
                    const auto& track=*editor.selectedScriptTrack();
                    for(auto index:editor.selectedScriptRoutineGroup()->events)
                        if(assigned(track.events[index]))events.push_back(track.events[index]);
                    std::stable_sort(events.begin(),events.end(),[](const auto& a,const auto& b){return a.time<b.time;});
                    for(const auto& event:events)editor.callScriptRoutine(event);
                }
                else if(id==cycle&&choices.size()>1){
                    const auto current=multiple?safe->scriptCaptionIndex(address.first,beat,choices):address.second;
                    const auto& events=editor.selectedScriptTrack()->events;
                    const auto order=[&](auto index){return std::pair(events[index].time,index);};
                    const auto next=std::ranges::upper_bound(choices,order(current),{},order);
                    editor.scriptRoutineGroup_.reset();
                    editor.event_->second=next==choices.end()?choices.front():*next;
                    editor.cursor=editor.selectedScriptCall()->time;
                    editor.notifySelection();
                }else if((id==editCopy||id==editPaste||id==editPasteOverwrite||id==editDelete||id==editSelectAll)&&editor.invokeCommand)
                    editor.invokeCommand(id);
            });
        };
        openTrackPasteMenu(point, menu, perform);
    }
    void markerMenu(IntPoint screenPosition){
        const auto* track=editor.selectedMarkerTrack();
        if(!track)return;
        constexpr int cycle=1,properties=2,deleteTracks=3,firstBulk=10;
        static constexpr music::Pulse pulses[]{music::Pulse::measure,music::Pulse::beat,music::Pulse::grid};
        constexpr const char* labels[]{"Measures","Beats","Grids"};
        static constexpr const char* operations[]{"Mark All","Mark Range","Unmark All","Unmark Range"};
        const auto index=track->index;
        const auto kind=editor.markerKind_;
        const auto& view=editor.document->segment();
        const auto meter=dm::trackMeter(view,index);
        const auto measure=timingCell(meter,editor.cursor,music::Pulse::measure);
        const auto range=editor.range_.value_or(measure);
        const auto* selected=editor.selectedMarker();
        const auto choices=selected?markersIn(*track,kind,timingCell(meter,selected->time,music::Pulse::grid)):std::vector<std::size_t>{};
        const bool editable=track->issue.empty()&&view.length>0;
        const EditorClipboard empty;
        desktop::MenuModel menu;
        const auto add=[&](int id,const char* text,const juce::String& shortcut,bool enabled){
            desktop::MenuModel::Item item(TRANS(text));
            item.itemID=id;
            item.shortcutKeyDescription=shortcut;
            item.isEnabled=enabled;
            menu.addItem(std::move(item));
        };
        add(editCut,"Cut","Ctrl+X",false);
        add(editCopy,"Copy","Ctrl+C",false);
        editor.addPasteMenu(menu,editor.clipboard?editor.clipboard():empty,"Ctrl+V");
        add(editSelectAll,"Select All","Ctrl+A",false);
        menu.addSeparator();
        const auto insertShortcut=desktop::NativeApplicationCommands::shortcutForKey({.character=returnKey,.option=true}).captionWithIcons;
        add(editInsertMarker,kind==dm::MarkerKind::play?"Insert Marker":"Insert Enter Switch Point",
            insertShortcut,editor.canCommand(editInsertMarker,empty));
        add(editDelete,"Delete","Del",editor.canCommand(editDelete,empty));
        menu.addSeparator();
        for(int operation=0;operation<4;++operation){
            desktop::MenuModel units;
            for(int unit=0;unit<3;++unit)units.addItem(firstBulk+operation*3+unit,labels[unit]);
            menu.addSubMenu(TRANS(operations[operation]),units,editable);
        }
        menu.addSeparator();
        menu.addItem(cycle,TRANS("Cycle Markers"),choices.size()>1);
        menu.addSeparator();
        add(editAddTracks,"Add Track(s)...","Ctrl+Ins",bool(editor.invokeCommand));
        add(deleteTracks,"Delete Track(s)","Ctrl+Del",false);
        menu.addSeparator();
        add(properties,"Properties","F11",bool(editor.requestProperties));
        const auto perform = [safe=Reference(this),index,kind,range,choices](int id){
            if(!safe||!id)return;
            auto& editor=safe->editor;
            if(id==properties){
                if(editor.requestProperties)editor.requestProperties();
            }else if(id==cycle&&editor.event_){
                const auto current=std::find(choices.begin(),choices.end(),editor.event_->second);
                if(current!=choices.end()){
                    const auto next=std::next(current);
                    editor.event_->second=next==choices.end()?choices.front():*next;
                    editor.notifySelection();
                }
            }else if(id>=firstBulk&&id<firstBulk+12){
                const auto operation=(id-firstBulk)/3;
                const auto pulse=pulses[(id-firstBulk)%3];
                const auto length=editor.document->segment().length;
                const auto begin=operation%2?std::max<Tick>(0,range.first):0;
                const auto end=operation%2?std::min(length,range.second):length;
                if(end<=begin)return;
                safe->safely([&]{
                    const bool changed=editor.document->apply(operations[operation],[&](auto& root){
                        dm::setMarkerRange(root,index,kind,begin,end,pulse,operation<2);
                    });
                    if(changed){
                        editor.event_=std::pair(index,SIZE_MAX);
                        editor.refreshDocument();
                        if(editor.changed)editor.changed();
                        editor.notifySelection();
                    }
                });
            }else if(editor.invokeCommand)editor.invokeCommand(id);
        };
        openTrackContextMenu(screenPosition, menu,
            {.standard=true,.minimumWidth=218,.fontHeight=12,.submenuMinimumWidth=148,.submenuChevron=true,
             .submenuPadding=3}, perform);
    }
    const dm::MuteTrack* muteTrackData(std::size_t index) const {
        const auto& tracks=editor.document->segment().mutes;
        const auto found=std::ranges::find(tracks,index,&dm::MuteTrack::index);
        return found==tracks.end()?nullptr:&*found;
    }
    bool muteRemapActive() const {
        return muteDialog && muteDialog->active();
    }
    void editMuteChannels(std::size_t index){
        const auto* track=muteTrackData(index);
        if(!track||!track->channelIssue.empty()||muteRemapActive()||
            (muteChannelsDialog&&muteChannelsDialog->active()))return;
        const auto complete=[safe=Reference(this),index](const auto& initial,const auto& channels){
                if(!safe)return;
                if(safe->isShowing())safe->focusTimelineInput();
                if(initial==channels)return;
                safe->safely([&]{
                    const auto* current=safe->muteTrackData(index);
                    if(!current||current->channels!=initial)throw std::runtime_error("PChannels changed while the dialog was open");
                    if(auto lane=safe->muteLanes.find(index);lane!=safe->muteLanes.end())lane->second.temporaryChannels.clear();
                    safe->editor.commit("Add/Remove Mute PChannels",[&](auto& root){
                        dm::setMuteChannels(root,index,channels);
                    });
                });
            };
        using Window=desktop::NativeAppKitWindow;
        auto* host=editor.directEditorView();
        if(!host)return;
        const auto centre=screenPosition(pointOnScreen(getLocalBounds().getCentre()));
        muteChannelsDialog=std::make_unique<desktop::PChannelListWindow>(track->channels,pchannelLimit,
            desktop::PChannelListWindow::Layout::mute,[name=editor.pchannelName](std::uint32_t channel){
                return name?name(channel).toStdString():std::string{};
            });
        if(!muteChannelsDialog->show(host,centre,Window::visibleScreenBoundsAt(centre),"Add/Remove PChannels",complete))
            muteChannelsDialog.reset();
    }
    void remapMute(std::size_t index,std::uint32_t channel,Tick begin,std::uint32_t target,const char* label) {
        const auto* track=muteTrackData(index);
        if(!track||!track->issue.empty())return;
        auto end=editor.document->segment().length;
        for(const auto& event:track->events)if(event.channel==channel&&event.time>begin)end=std::min(end,event.time);
        if(begin<0||begin>=end)return;
        editor.commit(label,[&](auto& root){dm::setMuteInterval(root,index,channel,begin,end,target);});
    }
    void editMuteRemap(std::size_t index,std::uint32_t channel,Tick begin,Tick clickTime) {
        if(muteRemapActive()||(muteChannelsDialog&&muteChannelsDialog->active()))return;
        const auto position=dm::trackMeter(editor.document->segment(),index).position(begin);
        const auto message="Starting at Measure "+juce::String(static_cast<juce::int64>(position.measure))+
            ", Beat "+juce::String(position.beat)+".";
        const auto complete=[safe=Reference(this),index,channel,begin,clickTime]
            (std::optional<std::int64_t> value){
                if(!safe)return;
                safe->editor.focusEditor();
                if(!value)return;
                safe->safely([&]{
                    if(*value<1||*value>pchannelLimit)throw std::runtime_error("Choose a valid destination PChannel");
                    safe->remapMute(index,channel,begin,static_cast<std::uint32_t>(*value-1),"Remap PChannel");
                    safe->editor.selectMute(index,channel,clickTime);
                });
            };
        muteDialog=std::make_unique<desktop::MuteRemapWindow>(channel,pchannelLimit,message.toStdString(),
            [lookup=editor.pchannelName](std::uint32_t value){return lookup?lookup(value).toStdString():std::string{};});
        const auto bounds=centredEditorDialog(desktop::MuteRemapWindow::width,desktop::MuteRemapWindow::height);
        if(!muteDialog->show(editor.directEditorView(),bounds,complete))muteDialog.reset();
    }
    void muteMenu(bool onCell,IntPoint screenPosition,Tick remapTime,Tick clickTime) {
        const auto* track=editor.selectedMuteTrack();
        if(!track)return;
        constexpr int channels=1,remap=2,clearRemap=3,mute=4,unmute=5,clear=6,properties=7,deleteTracks=8;
        const auto index=track->index;
        const auto channel=editor.muteChannel_;
        const auto* event=editor.selectedMute();
        const auto remapStart=event&&isMuteRemap(*event)?std::optional(event->time):std::nullopt;
        const bool editable=onCell&&track->issue.empty();
        const auto label=" PChannel "+juce::String(channel+1);
        desktop::MenuModel menu;
        const auto add=[&](int id,const char* title,const char* shortcut,bool enabled){
            desktop::MenuModel::Item item(TRANS(title));
            item.itemID=id;
            item.shortcutKeyDescription=shortcut;
            item.isEnabled=enabled;
            menu.addItem(std::move(item));
        };
        menu.addItem(channels,TRANS("Add/Remove PChannels..."),track->channelIssue.empty());
        if(onCell){
            menu.addSeparator();
            add(editCut,"Cut","Ctrl+X",false);
            add(editCopy,"Copy","Ctrl+C",false);
            editor.addPasteMenu(menu,EditorClipboard{},"Ctrl+V");
            add(editSelectAll,"Select All","Ctrl+A",false);
            menu.addSeparator();
            add(editDelete,"Delete","Del",editable&&event&&event->time==editor.cursor&&editor.invokeCommand);
            menu.addSeparator();
        }
        menu.addItem(remap,TRANS("Remap PChannel..."),editable);
        menu.addItem(clearRemap,TRANS("Clear Remap"),editable&&remapStart.has_value());
        menu.addSeparator();
        menu.addItem(mute,TRANS("Mute %s").replaceFirstOccurrenceOf("%s",label.trim()),editable);
        menu.addItem(unmute,TRANS("Unmute %s").replaceFirstOccurrenceOf("%s",label.trim()),editable);
        menu.addItem(clear,TRANS("Clear %s").replaceFirstOccurrenceOf("%s",label.trim()),editable);
        menu.addSeparator();
        if(onCell){
            add(editAddTracks,"Add Track(s)...","Ctrl+Ins",bool(editor.invokeCommand));
            add(deleteTracks,"Delete Track(s)","Ctrl+Del",false);
        }else
            menu.addItem(properties,TRANS("Properties"),bool(editor.requestProperties));
        const auto perform=[safe=Reference(this),index,channel,remapTime,remapStart,clickTime](int id){
            if(!safe||!id)return;
            if(id==channels)safe->editMuteChannels(index);
            else if(id==remap)safe->editMuteRemap(index,channel,remapTime,clickTime);
            else if(id==editAddTracks||id==editDelete){
                if(safe->editor.invokeCommand)safe->editor.invokeCommand(id);
            }else if(id==properties){
                if(safe->editor.requestProperties)safe->editor.requestProperties();
            }else safe->safely([&]{
                if(id==clearRemap&&remapStart)safe->remapMute(index,channel,*remapStart,channel,"Clear Remap");
                else if(id>=mute&&id<=clear){
                    constexpr dm::MuteChannelAction actions[]{dm::MuteChannelAction::mute,dm::MuteChannelAction::unmute,dm::MuteChannelAction::clear};
                    constexpr const char* names[]{"Mute PChannel","Unmute PChannel","Clear PChannel"};
                    safe->editor.commit(names[id-mute],[&](auto& root){
                        dm::changeMuteChannel(root,index,channel,actions[id-mute]);
                    });
                    safe->editor.selectMute(index,channel,clickTime);
                }
            });
        };
        const auto style=onCell
            ? desktop::ClassicContextMenu::Style{.standard=true,.minimumWidth=277,.padding=3}
            : desktop::ClassicContextMenu::Style{};
        openTrackContextMenu(screenPosition, menu, style, perform, onCell?"Mute cell menu":"Mute header menu",
            "PRODUCER_MUTE_CONTEXT_MENU_SURFACE_FAILURE");
    }
    int rulerY() const {return editor.getViewPositionY();}
    bool entireRulerSelected(Tick length) const {
        return editor.rulerSelected_&&editor.range_==std::pair<Tick,Tick>{0,length};
    }
    void updateRulerSelector() {
        if(!rulerSelector.isVisible())return;
        const auto length=editor.document->segment().length;
        rulerSelector.setEnabled(length>0);
        rulerSelector.setSelected(length>0&&entireRulerSelected(length));
    }
    void setRulerSelection(bool select) {
        const auto length=editor.document->segment().length;
        if(length<=0)return;
        if(armedParam)cancelParameterDraw();
        ccFocus=false;
        paramDisclosureFocused=false;
        const bool rulerWasActive=editor.rulerActive_;
        editor.clearSelection(false);
        editor.rulerActive_=rulerWasActive;
        if(select){
            editor.rulerSelected_=true;
            editor.range_.emplace(0,length);
        }
        editor.focusEditor();
        editor.notifySelection();
    }
    void toggleRuler(RulerButton& button,const RulerButton& other) {
        const bool wasVisible=button.getToggleState();
        if(wasVisible&&!other.getToggleState())return;
        button.setToggleState(!wasVisible,juce::dontSendNotification);
        // The wider spacing for major second marks survives showing both rows again.
        if(&button==&measureRuler&&wasVisible)thinClockMarks=true;
        repaint();
    }
    bool showActiveTimingContext() const {return clockRuler.getToggleState()||editor.followingPlayhead_;}
    double ticksPerPixel() const {return Timeline::ticksPerZoomPoint/editor.zoom;}
    float x(Tick tick) const {return static_cast<float>(headerWidth()+(tick-editor.left_)/ticksPerPixel());}
    Tick time(float position) const {return editor.left_+static_cast<Tick>(std::llround((position-headerWidth())*ticksPerPixel()));}
    int gridX(Tick tick) const {
        if(tick<editor.left_)return headerWidth()-1;
        // Use the first pixel whose time() rounds to this boundary or later.
        const auto pixel=headerWidth()+std::ceil((tick-editor.left_-0.5)/ticksPerPixel());
        return static_cast<int>(std::min(pixel,static_cast<double>(getWidth())));
    }
    int captionX(Tick tick) const {
        // A visible suffix stays at the event's position as it passes behind the header.
        return tick<editor.left_?juce::roundToInt(x(tick)):gridX(tick);
    }
    int editCursorColumn() const {
        if(editor.cursor<editor.left_)return headerWidth()-1;
        return juce::roundToInt(std::min(x(editor.cursor),static_cast<float>(getWidth())));
    }
    template<class Draw> void visitBeatLines(const music::MeterMap& meter,Tick first,Tick last,Draw draw) const {
        int column=-1;
        music::MusicalPosition mark{};
        for(auto tick=meter.boundaryAtOrAfter(first,music::Pulse::beat);tick<=last;tick=nextBeat(meter,tick)){
            const auto pixel=gridX(tick);
            if(pixel>=getWidth())break;
            const auto position=meter.position(tick);
            if(pixel!=column){
                if(column>=headerWidth())draw(column,mark);
                column=pixel;
                mark=position;
            }else if(position.beat==1&&position.tick==0&&mark.beat!=1)mark=position;
        }
        if(column>=headerWidth())draw(column,mark);
    }
    void paintNativeBeatLine(desktop::sequence::Painter& painter,int x,int top,int bottom,
                             const music::MusicalPosition& position,bool selected) const {
        const bool measure=position.beat==1&&position.tick==0;
        if(x==headerWidth()&&measure&&!selected)return;
        const auto width=measure?timelineRuleWidth:1;
        const auto colour=measure?(selected?0xffffffffu:0xff000000u):
            (selected?desktop::timelineSelectedBeatColour:desktop::timelineBeatColour);
        painter.fill(nativeRect(IntRect{x-width/2,top,width,bottom-top}),colour);
    }
    template<class Draw>
    void visitClockRulerMarks(Tick last,int begin,int end,Draw draw) const {
        const auto first=std::max<Tick>(0,editor.left_);
        if(end<=begin||last<first)return;
        const auto from=segmentTempo.seconds(first),to=segmentTempo.seconds(last);
        if(!std::isfinite(to)||to>=static_cast<double>(INT64_MAX))return;
        const auto secondsPerPixel=(to-from)/(end-begin);
        const auto precision=std::nextafter(to,std::numeric_limits<double>::infinity())-to;
        const auto stepForSpacing=[&](int pixels){
            const auto intervals=std::max(secondsPerPixel*pixels,precision);
            return intervals>1?std::exp2(std::ceil(std::log2(intervals))):1.0;
        };
        const auto step=stepForSpacing(24);
        const auto majorStep=stepForSpacing(thinClockMarks?80:64);
        for(auto second=std::ceil(from/step)*step;second<=to;second+=step){
            const auto tick=segmentTempo.ticks(second);
            const auto px=gridX(tick);
            if(px<begin||px>=end)continue;
            const bool major=std::fmod(second,majorStep)==0;
            draw(px,static_cast<std::int64_t>(second),major);
        }
    }
    bool canSelectAllParamCurves() const {
        const auto* lane=editor.selectedParamLane();
        if(!lane||lane->curves.empty())return false;
        const auto row=std::ranges::find(paramRows,*editor.param_,&ParamRow::address);
        return row!=paramRows.end()&&row->echo&&(row->expanded||editor.isVertical());
    }
    void parameterMenu(const ParamRow& row,bool inValueArea,IntPoint point,Tick clickTime) {
        enum { addParameter=1,deleteParameters,drawCurve,deleteTrack,properties,recordKnob,snapBase=10000 };
        const auto address=row.address;
        const auto* track=editor.selectedParamTrack();
        const auto* object=editor.selectedParamObject();
        const auto* lane=editor.selectedParamLane();
        const bool editable=track&&track->issue.empty();
        const bool echo=row.echo&&row.echo->name.isNotEmpty()&&(row.expanded||editor.isVertical())&&inValueArea&&object&&lane&&
            dm::echoParameter(object->target,*lane);
        const bool draw=editable&&object&&lane&&(echo||dm::velocityParameter(object->target,*lane)||
            dm::instrumentParameter(object->target,*lane))&&
            editor.document->segment().length>0;
        desktop::MenuModel menu;
        const auto add=[&](int id,const char* label,const char* shortcut,bool enabled){
            desktop::MenuModel::Item item(TRANS(label));
            item.itemID=id;
            item.shortcutKeyDescription=shortcut;
            item.isEnabled=enabled;
            menu.addItem(std::move(item));
        };
        add(editCut,"Cut","Ctrl+X",false);
        add(editCopy,"Copy","Ctrl+C",false);
        editor.addPasteMenu(menu,EditorClipboard{},"Ctrl+V");
        add(editSelectAll,"Select All","Ctrl+A",bool(editor.invokeCommand)&&canSelectAllParamCurves());
        menu.addSeparator();
        menu.addItem(addParameter,TRANS("Add New Parameter..."),editable&&bool(editor.addParameter));
        menu.addItem(deleteParameters,TRANS("Delete Parameter(s)"),editable&&lane);
        menu.addSeparator();
        add(drawCurve,"Draw Curve","Ins",draw);
        if(object&&lane&&dm::instrumentParameter(object->target,*lane)&&editor.toggleKnobRecording){
            const bool armed=editor.knobRecordingArmed&&editor.knobRecordingArmed(address);
            menu.addItem(recordKnob,TRANS(armed?"Cancel Knob Recording":"Arm Knob Recording"),editable,armed);
        }
        add(editDelete,"Delete","Del",(editor.selectedParamCurve()||editor.hasParamCurveGroup())&&bool(editor.invokeCommand));
        menu.addSeparator();
        desktop::MenuModel snap;
        for(const auto& choice:snapChoices){
            if(choice.shortcut) snap.addItem(snapBase+choice.id,TRANS(choice.label),true,choice.id==snapChoice());
        }
        menu.addSubMenu(TRANS("Snap To"),snap);
        menu.addSeparator();
        add(editAddTracks,"Add Track(s)...","Ctrl+Ins",bool(editor.invokeCommand));
        add(deleteTrack,"Delete Track(s)","Ctrl+Del",track!=nullptr);
        menu.addSeparator();
        add(properties,"Properties","F11",bool(editor.requestProperties));
        const auto perform=[safe=Reference(this),address,echo,clickTime,
             revision=editor.document->revision()](int id){
                if(!safe||!id||safe->editor.param_!=address||safe->editor.document->revision()!=revision)return;
                auto& editor=safe->editor;
                if(id==addParameter&&editor.addParameter)editor.addParameter(address.track);
                else if(id==drawCurve){
                    if(echo)editor.cursor=std::clamp<Tick>(clickTime,0,editor.document->segment().length-1);
                    safe->armedParam=address;
                    editor.focusEditor();
                    safe->notePointer_.reset();
                    safe->repaint();
                }else if(id==recordKnob&&editor.toggleKnobRecording)editor.toggleKnobRecording(address);
                else if(id==deleteParameters)safe->safely([&]{
                    safe->cancelParameterDraw();
                    editor.clearSelection(false);
                    editor.commit("Delete Parameter(s)",[&](auto& root){dm::deleteParamLane(root,address);},revision);
                    editor.selectParamLane({address.track},false);
                });
                else if(id==properties&&editor.requestProperties)editor.requestProperties();
                else if((id==editAddTracks||id==editDelete||id==editSelectAll)&&editor.invokeCommand)editor.invokeCommand(id);
                else if(id>snapBase)safe->selectSnap(id-snapBase);
                else if(id==deleteTrack)safe->safely([&]{
                    safe->cancelParameterDraw();
                    editor.clearSelection(false);
                    editor.commit("Delete Parameter Control Track",[&](auto& root){
                        dm::deleteParamTrack(root,address.track);
                    },revision);
                });
            };
        openTrackContextMenu(point, menu,
            {.standard=true,.minimumWidth=257,.fontHeight=12,.submenuChevron=true,.padding=3,.submenuPadding=3},perform);
    }
    static int echoValueSpan(int height) {
        // The 82 pt strip has an 80 pt value range between its edges.
        return height-2;
    }
    static float paramValueAt(int top,int height,float y,float maximum) {
        if(maximum==echoParameterMaximum)
            return maximum*std::clamp((top+height-1-y)/echoValueSpan(height),0.0f,1.0f);
        return maximum*std::clamp((top+height-5-y)/(height-10),0.0f,1.0f);
    }
    static float echoValueY(int top,int height,double value) {
        return static_cast<float>(top+height-1-echoValueSpan(height)*std::clamp(value/echoParameterMaximum,0.,1.));
    }
    sequence::Rect echoParameterExtent(const music::ParameterCurve& curve,int top,int height) const {
        const auto left=x(curve.start),right=std::max(left+1.0f,x(curve.end));
        const auto first=echoValueY(top,height,curve.start==curve.end?curve.to:music::parameterValue(curve,0.0));
        const auto last=echoValueY(top,height,curve.to);
        return {left,std::min(first,last),right-left,std::max(1.0f,std::abs(last-first))};
    }
    IntRect paramSummaryBody(int y,Tick length) const {
        const auto begin=std::max(headerWidth(),gridX(0));
        return {begin,y,std::max(0,gridX(length)-begin),eventTrackHeight-1};
    }
    static IntRect paramDisclosure(IntRect body) {
        if(body.getWidth()<sequenceToggleWidth)return {};
        return {body.getRight()-sequenceToggleWidth,body.getY()+2,sequenceToggleWidth,sequenceToggleHeight};
    }
    bool hitParamDisclosure(const ParamRow& row,IntPoint point,Tick length) const {
        return row.hasSummary()&&paramDisclosure(paramSummaryBody(row.y,length)).contains(point);
    }
    bool parameterDrawActive() const {
        return editor.param_&&(armedParam==editor.param_||gesture==Gesture::drawParameter);
    }
    void cancelParameterDraw() {
        armedParam.reset();
        paramPreview.reset();
        if(gesture==Gesture::drawParameter)gesture=Gesture::none;
        notePointer_.reset();
        repaint();
    }
    bool paramValueAreaContains(const ParamRow& row,IntPoint point,Tick length) const {
        const auto body=paramSummaryBody(row.y,length).withHeight(row.height()-1);
        return body.contains(point)&&!hitParamDisclosure(row,point,length);
    }
    bool parameterCrosshairAt(IntPoint point) const {
        if(!parameterDrawActive()||point.x<headerWidth()||point.y<rulerY()+rulerHeight)return false;
        const auto* row=paramRowAt(point.y);
        return row&&row->address==*editor.param_&&!row->echo;
    }
    enum class ParamDrag {move,moveGroup,start,end};
    static bool isFlatReferenceEcho(const ParamRow& row,const music::ParameterCurve& curve) noexcept {
        return row.echo->target.timeFormat==dm::paramTimeReference&&curve.shape==music::ParameterShape::linear&&
            curve.flags==0&&curve.from==curve.to;
    }
    bool echoParamFillContains(const music::ParameterCurve& curve,int top,int height,sequence::Point point) const {
        const auto left=x(curve.start),right=std::max(left+4,x(curve.end));
        if(point.x<left||point.x>=right)return false;
        if(!music::knownParameterShape(curve.shape))return true;
        const auto width=std::max(1.0f,x(curve.end)-left);
        const auto value=curve.start==curve.end?curve.to:music::parameterValue(curve,(point.x-left)/width);
        return point.y+2>=echoValueY(top,height,value);
    }
    std::optional<ParamDrag> echoParamEndpointAt(const ParamRow& row,sequence::Point point) const {
        if(!row.echo||!row.expanded||editor.param_!=row.address||
            !paramValueAreaContains(row,roundedPoint(point),editor.document->segment().length))return {};
        const auto* curve=editor.selectedParamCurve();
        if(!curve||!music::knownParameterShape(curve->shape)||isFlatReferenceEcho(row,*curve))return {};
        const auto top=row.y;
        const auto height=row.height();
        const auto left=x(curve->start);
        const auto right=std::max(left+1.0f,x(curve->end));
        const auto endDistance=point.distanceTo({right,echoValueY(top,height,curve->to)});
        constexpr float hitRadius=4.0f;
        if(curve->start!=curve->end){
            const auto startDistance=point.distanceTo({left,echoValueY(top,height,curve->from)});
            if(startDistance<endDistance&&startDistance<=hitRadius)return ParamDrag::start;
        }
        if(endDistance<=hitRadius)return ParamDrag::end;
        return {};
    }
    static Cursor paramDragCursor(ParamDrag mode) {
        return mode==ParamDrag::start||mode==ParamDrag::end ? Cursor::resizeTopRightBottomLeft : Cursor::move;
    }
    void beginParamEdit(ParamDrag mode,int top,int height,std::optional<std::size_t> toggle={}) {
        editor.paramProperties_=ParamProperties::selection;
        if(mode!=ParamDrag::moveGroup)paramStart=*editor.selectedParamCurve();
        paramEdit={mode,top,height,*editor.param_,editor.event_->second,editor.document->revision(),time(start.x),toggle};
        gesture=Gesture::editParameter;
        notePointer_.reset();
    }
    struct EchoCurveHit {std::size_t index;bool inFrame;};
    std::optional<EchoCurveHit> hitEchoParameterCurve(const ParamRow& row,const dm::ParamLane& lane,
        sequence::Point point,std::span<const std::size_t> previous={}) const {
        std::optional<EchoCurveHit> hit;
        for(std::size_t i=0;i<lane.curves.size();++i){
            const auto& curve=lane.curves[i];
            if(isFlatReferenceEcho(row,curve))continue;
            const bool inFrame=music::knownParameterShape(curve.shape)&&
                echoParameterExtent(curve,row.y,row.height()).contains(point);
            if(!echoParamFillContains(curve,row.y,row.height(),point)&&!(inFrame&&selectedContains(previous,i)))continue;
            if(hit&&(hit->inFrame>inFrame||(hit->inFrame==inFrame&&lane.curves[hit->index].start>curve.start)))continue;
            hit=EchoCurveHit{i,inFrame};
        }
        return hit;
    }
    void pressEchoParameter(const ParamRow& row,const dm::ParamObject& object,const PointerInput& e,Tick length) {
        const auto& lane=object.parameters[row.address.parameter];
        const bool same=editor.param_==row.address;
        const bool command=e.mods.isCommandDown();
        auto indices=same?editor.paramCurveSelection():std::vector<std::size_t>{};
        const auto hit=hitEchoParameterCurve(row,lane,e.position,indices);
        if(!hit&&same&&!command&&e.mods.isShiftDown())return;
        const bool keepCurveProperties=same&&editor.selectedEchoParameterName().isNotEmpty();
        editor.clearSelection(false);
        editor.kind_=Selection::parameter;
        editor.param_=row.address;
        editor.cursor=std::clamp<Tick>(time(e.position.x),0,length-1);
        if(!hit){
            editor.setParamCurveSelection({});
            if(keepCurveProperties||std::ranges::any_of(lane.curves,[&](const auto& curve){return isFlatReferenceEcho(row,curve);}))
                editor.paramProperties_=ParamProperties::clearedCurve;
        }else{
            const bool wasSelected=selectedContains(indices,hit->index);
            if(command){
                if(!wasSelected)indices.push_back(hit->index);
            }else if(!wasSelected)indices={hit->index};
            const bool group=indices.size()>1;
            const bool canTranslate=dm::canEditEchoParamCurveGroup(object.target,lane,indices);
            const bool canDrag=hit->inFrame&&(canTranslate||(!group&&!command));
            if(command&&wasSelected&&!canDrag)std::erase(indices,hit->index);
            editor.setParamCurveSelection(std::move(indices));
            if(canDrag)beginParamEdit(group?ParamDrag::moveGroup:ParamDrag::move,row.y,row.height(),
                command&&wasSelected?std::optional(hit->index):std::nullopt);
        }
        editor.notifySelection();
    }
    static const char* echoParameterName(const ParamRow::Echo& echo) {
        return echo.parameter==0?"WetDryMix":"Feedback";
    }
    juce::String echoParameterNameFor(dm::ParamAddress address) const {
        const auto row=std::ranges::find(paramRows,address,&ParamRow::address);
        if(row==paramRows.end()||!row->echo)return {};
        return row->echo->name+"-"+echoParameterName(*row->echo);
    }
    static bool isWavesInGain(const dm::ParamObject& object,const dm::ParamLane& lane) {
        return object.target.objectClass==dm::wavesReverbClass&&object.target.stage==dm::paramBufferDmo&&lane.index==0;
    }
    static juce::String paramHeader(const dm::SegmentView& view,const ParamRow& row) {
        if(!row.hasSummary()){
            if(const auto* track=paramTrack(view,row.address.track);track&&row.address.object<track->objects.size()){
                const auto& object=track->objects[row.address.object];
                if(row.address.parameter<object.parameters.size()){
                    const auto& lane=object.parameters[row.address.parameter];
                    if(dm::velocityParameter(object.target,lane))
                        return (object.target.channel==dm::paramAllChannels?juce::String("All"):
                            juce::String(object.target.channel+1))+": Velocity";
                    if(dm::instrumentParameter(object.target,lane))return juce::String::fromUTF8(lane.name.c_str());
                    if(isWavesInGain(object,lane))return "WavesReverb";
                    return "Parameter "+juce::String(lane.index);
                }
            }
            return "Parameter";
        }
        const auto info=std::ranges::find(view.tracks,row.address.track,&dm::TrackInfo::index);
        const auto group=info==view.tracks.end()?juce::String{}:groupLabel(info->groups)+": ";
        if(!row.echo)return group+TRANS("Parameter Control Track");
        auto header=group+juce::String(row.echo->target.channel+1)+": "+row.echo->name;
        if(row.expanded){
            if(row.echo->name.isNotEmpty())header+=":";
            header+=echoParameterName(*row.echo);
        }
        return header;
    }
    void describeEchoParameterGrid(desktop::sequence::TimingRow& row,const ParamRow& param,
                                  const dm::SegmentView& view,IntRect body) const {
        row.beats.clear();
        const auto range=stripRange(param.address.track,body);
        if(body.isEmpty())return;
        const auto first=std::max<Tick>(0,editor.left_);
        const auto last=std::min(view.length-1,time(static_cast<float>(body.getRight())));
        if(param.clockTime){
            row.skipHeaderBeat=false;
            const auto initial=static_cast<std::int64_t>(std::ceil(segmentTempo.seconds(first)));
            const auto final=static_cast<std::int64_t>(std::floor(segmentTempo.seconds(last)));
            const auto step=std::max<std::int64_t>(1,(final-initial)*28/body.getWidth());
            const auto disclosure=paramDisclosure(body);
            const auto labelRight=disclosure.isEmpty()?body.getRight():disclosure.getX()-1;
            for(auto second=((initial+step-1)/step)*step;second<=final;second+=step){
                const auto pixel=gridX(segmentTempo.ticks(static_cast<double>(second)));
                if(!body.containsX(pixel))continue;
                const auto inRange=range.containsX(pixel);
                row.beats.push_back({static_cast<float>(pixel),true,inRange});
                auto caption=std::to_string(second);
                if(caption.size()<2)caption.insert(caption.begin(),'0');
                row.clockLabels.push_back({static_cast<float>(pixel),static_cast<float>(labelRight),
                    std::move(caption),inRange?0xffffffffu:0xff000000u});
            }
            return;
        }
        const auto meter=dm::trackMeter(view,param.address.track);
        const auto& meters=meter.events();
        for(std::size_t i=0;i<meters.size();++i){
            const auto begin=std::max(first,meters[i].time);
            const auto end=i+1<meters.size()?std::min(last,meters[i+1].time-1):last;
            if(begin>end||meter.gridLength(begin)/ticksPerPixel()<3)continue;
            for(auto at=meter.boundaryAtOrAfter(begin,music::Pulse::grid);at<=end;
                at=meter.boundaryAtOrAfter(at+1,music::Pulse::grid)){
                const auto pixel=gridX(at);
                if(body.containsX(pixel))row.snapLines.push_back(static_cast<float>(pixel));
            }
        }
        visitBeatLines(meter,first,last,[&](int px,const auto& pos){
            if(body.containsX(px))
                row.beats.push_back({static_cast<float>(px),pos.beat==1&&pos.tick==0,range.containsX(px)});
        });
    }
    void describeEchoParameterCurve(desktop::sequence::TimingRow& row,const music::ParameterCurve& curve,
                                   int y,int height,bool active,bool available,IntRect body) const {
        const auto extent=echoParameterExtent(curve,y,height);
        const auto left=extent.x,right=extent.right();
        const auto begin=std::max(left,static_cast<float>(body.getX())),end=std::min(right,static_cast<float>(body.getRight()));
        if(begin>=end)return;
        const auto origin=rulerY();
        const auto valueAt=[&](float px){
            const auto value=curve.start==curve.end?curve.to:music::parameterValue(curve,(px-left)/(right-left));
            return echoValueY(y,height,value)-origin;
        };
        const auto colour=active?0xffff0000u:available?eventColour:0xffa0a0a0u;
        desktop::sequence::ParameterCurve drawing{{},0,colour,echoValueY(y,height,0)-origin,{},{},nativeRect(extent),active};
        for(auto px=begin;px<end;px+=3)drawing.edge.push_back({px,valueAt(px)});
        drawing.edge.push_back({end,valueAt(end)});
        if(active){
            const auto bounds=*drawing.echoExtent;
            const float columns[]{bounds.x,bounds.x+bounds.width/2,bounds.right()};
            const float rows[]{bounds.y,bounds.y+bounds.height/2,bounds.bottom()};
            for(std::size_t iy=0;iy<3;++iy)for(std::size_t ix=0;ix<3;++ix)
                if(ix!=1||iy!=1)drawing.handles.push_back({columns[ix]-1.25f,rows[iy]-1.25f,2.5f,2.5f});
        }
        row.parameters.push_back(std::move(drawing));
    }
    desktop::sequence::TimingRow nativeParameterControl(const dm::TrackInfo& info,IntRect area,
        IntRect clip,const dm::SegmentView& view) const {
        using desktop::sequence::Font;
        auto row=nativeTimingBackground(info,area,clip,view.length,music::MeterMap(view.meters));
        const auto* param=paramRowAt(area.getY());
        if(!param)return row;
        const auto address=param->address;
        const bool selected=editor.param_==address;
        const bool group=selected&&editor.hasParamCurveGroup();
        row.focused=selected;
        const auto y=area.getY(),height=area.getHeight();
        const auto body=paramSummaryBody(y,view.length).withHeight(height-1);
        if(param->hasSummary()){
            if(const auto disclosure=paramDisclosure(body);!disclosure.isEmpty())
                row.parameterDisclosure=desktop::sequence::Disclosure{nativeRect(disclosure),param->expanded,false,false};
            if(!param->expanded){
                row.focused=editor.param_&&(selected||param->sharesEchoGroup(*editor.param_));
                row.beats.clear();
                const auto labelEnd=row.parameterDisclosure?static_cast<int>(row.parameterDisclosure->bounds.x):body.getRight();
                const auto caption=stripCaptionBounds(body.withRight(labelEnd)
                    .withTrimmedLeft(std::min(3,labelEnd-body.getX())),y);
                row.labels.push_back({nativeRect(caption),param->echo?param->echo->summary.toStdString():"No Parameter Tracks",
                    0xff000000,Font::caption,param->echo?0.85f:1.0f,10,0xffffffffu});
                return row;
            }
            row.focused=selected&&(!paramDisclosureFocused||parameterDrawActive());
            row.parameterClip=nativeRect(body);
            describeEchoParameterGrid(row,*param,view,body);
        }
        const auto* track=paramTrack(view,info.index);
        if(!track)return row;
        const auto* object=address.object<track->objects.size()?&track->objects[address.object]:nullptr;
        const auto* lane=object&&address.parameter<object->parameters.size()?&object->parameters[address.parameter]:nullptr;
        row.labelClip=nativeRect(area);
        if(!param->echo&&lane&&isWavesInGain(*object,*lane)){
            const auto left=area.getX()+4;
            const auto colour=insideStripRange(info.index,time(static_cast<float>(left)))?0xffffffffu:0xff000000u;
            row.labels.push_back({nativeRect(IntRect{left,y,
                std::max(1,static_cast<int>(row.grid.right())-left),stripCaptionHeight}),"InGain",colour,Font::caption});
        }
        if(!track->issue.empty())
            row.labels.push_back({nativeRect(area.withTrimmedLeft(5).withTrimmedRight(13).withHeight(stripCaptionHeight)),
                track->issue,0xff800000,Font::caption});
        if(!lane)return row;
        const auto maximum=param->echo?echoParameterMaximum:1.0f;
        const auto valueY=[y,height,maximum](double value){
            return static_cast<float>(y+height-5-std::clamp(value/maximum,0.,1.)*(height-10));
        };
        if(!param->echo&&selected&&paramPreview&&gesture==Gesture::drawParameter){
            const auto left=x(paramPreview->start),right=x(paramPreview->end);
            const auto from=valueY(paramPreview->from),to=valueY(paramPreview->to);
            row.markers.push_back({nativeRect(sequence::Rect{left,std::min(from,to),
                std::max(1.0f,right-left),std::max(1.0f,std::abs(from-to))}),0x804884d2});
        }
        std::vector<bool> inGroup;
        if(group){
            inGroup.resize(lane->curves.size());
            for(const auto index:editor.paramCurveGroup_->indices)inGroup[index]=true;
        }
        const auto limit=static_cast<float>(getWidth()),first=static_cast<float>(headerWidth());
        const auto origin=rulerY();
        std::optional<music::ParameterCurve> focusedEcho;
        for(std::size_t i=0;i<lane->curves.size();++i){
            auto curve=lane->curves[i];
            const bool active=group?inGroup[i]:selected&&editor.event_&&editor.event_->second==i;
            if(active&&previewTimedPosition){curve.end+=*previewTimedPosition-curve.start;curve.start=*previewTimedPosition;}
            if(param->echo&&isFlatReferenceEcho(*param,curve)){
                const auto column=gridX(curve.start);
                if(body.containsX(column)){
                    const auto top=echoValueY(y,height,curve.from);
                    const auto bottom=echoValueY(y,height,0);
                    const auto colour=active?0xffff0000u:param->echo->name.isNotEmpty()?eventColour:0xffa0a0a0u;
                    const sequence::Rect line{static_cast<float>(column),top,1,bottom-top};
                    row.parameters.push_back({nativeRect(line),colour,0,0,{},{}});
                }
                continue;
            }
            if(param->echo&&music::knownParameterShape(curve.shape)){
                if(active&&!group)focusedEcho=curve;
                else describeEchoParameterCurve(row,curve,y,height,active,param->echo->name.isNotEmpty(),body);
                continue;
            }
            const auto left=x(curve.start),right=std::max(left+4,x(curve.end));
            if(right<=first||left>=limit)continue;
            const auto clippedLeft=std::max(first,left),clippedRight=std::min(limit,right);
            desktop::sequence::ParameterCurve drawing{nativeRect(sequence::Rect{clippedLeft,
                static_cast<float>(y+2),clippedRight-clippedLeft,static_cast<float>(height-4)}),
                active?0xff8daed1u:0xffd7dfebu,active?0xff000080u:0xff22549du,valueY(0)-origin,{},{}};
            if(music::knownParameterShape(curve.shape)){
                const auto valueAt=[&](float px){
                    return valueY(curve.start==curve.end?curve.to:music::parameterValue(curve,(px-left)/(right-left)))-origin;
                };
                for(auto px=clippedLeft;px<clippedRight;px+=4)drawing.edge.push_back({px,valueAt(px)});
                drawing.edge.push_back({clippedRight,valueAt(clippedRight)});
                if(left>=first)drawing.handles.push_back({left-1,valueAt(left)-2,4,4});
                if(right<limit)drawing.handles.push_back({right-2,valueAt(right)-2,4,4});
            }
            row.parameters.push_back(std::move(drawing));
        }
        if(focusedEcho)describeEchoParameterCurve(row,*focusedEcho,y,height,true,true,body);
        if(param->echo&&selected){
            if(paramPreview&&(gesture==Gesture::editParameter||gesture==Gesture::drawParameter))
                row.parameterPreviews.push_back(nativeRect(echoParameterExtent(*paramPreview,y,height)));
            if(group&&gesture==Gesture::editParameter&&(paramGroupMove.ticks||paramGroupMove.value))
                for(const auto i:editor.paramCurveGroup_->indices)
                    row.parameterPreviews.push_back(nativeRect(echoParameterExtent(dm::shiftedParamCurve(lane->curves[i],paramGroupMove),y,height)));
        }
        return row;
    }
    void paintNativeParameterHeaders(desktop::sequence::Painter& painter,const dm::SegmentView& view,
                                     int top,int bottom) const {
        using desktop::sequence::Font;
        painter.clip(nativeRect(IntRect{0,top,headerWidth(),bottom-top}),[&]{
            for(const auto& row:paramRows){
                if(row.height()==0)continue;
                const auto bounds=nativeRect(IntRect{trackSelectorWidth+4,row.y,
                    headerWidth()-trackSelectorWidth-8,stripCaptionHeight});
                if(bounds.intersect(painter.dirty()).empty())continue;
                painter.text(bounds,paramHeader(view,row).toRawUTF8(),row.hasSummary()?Font::timingBold:Font::caption,
                    12,0xff000000);
            }
        });
    }
    static std::string muteSummary(const MuteLane& lane) {
        if(lane.channels.empty())return "No PChannels";
        std::string summary="PChannel(s): ";
        for(std::size_t i=0;i<lane.channels.size();){
            if(i!=0)summary+=", ";
            const auto first=lane.channels[i++];
            auto last=first;
            while(i<lane.channels.size()&&lane.channels[i]==last+1)last=lane.channels[i++];
            summary+=std::to_string(first+1);
            if(last!=first)summary+="-"+std::to_string(last+1);
        }
        return summary+".";
    }
    template<class Caption,class Selected>
    void visitMuteCaptions(const dm::MuteTrack& track,std::uint32_t channel,const music::MeterMap& meter,
                           Tick segmentLength,std::optional<std::uint32_t> selectedChannel,Caption caption,Selected selected) const {
        std::vector<const dm::MuteEvent*> events;
        for(const auto& event:track.events)if(event.channel==channel)events.push_back(&event);
        std::sort(events.begin(),events.end(),[](auto* a,auto* b){return a->time<b->time;});
        for(std::size_t i=0;i<events.size();++i){
            const auto& event=*events[i];
            const auto end=std::min(segmentLength,i+1<events.size()?events[i+1]->time:segmentLength);
            const auto left=std::max(static_cast<float>(headerWidth()),x(event.time));
            const auto right=std::min(static_cast<float>(getWidth()),x(end));
            if(right>left&&event.target!=channel){
                const auto visibleTick=std::max(event.time,editor.left_);
                auto tick=std::max(event.time,visibleTick-meter.position(visibleTick).tick);
                for(int labels=0;tick<end&&x(tick)<right&&labels<500;++labels){
                    const auto next=nextBeat(meter,tick);
                    const auto beatLeft=x(tick),beatRight=x(std::min(next,end));
                    if(beatRight-beatLeft>=10.0f)caption(beatLeft,beatRight,event.target);
                    if(next<=tick)break;
                    tick=next;
                }
            }
            if(selectedChannel==channel&&editor.selectedMute()==&event)selected(static_cast<int>(x(event.time)));
        }
    }
    template<class Draw>
    void visitMuteStroke(std::size_t track,std::uint32_t channel,int y,Draw draw) const {
        if(!muteStroke||muteStroke->first.track!=track||muteStroke->first.channel!=channel)return;
        const auto outline=[&](const MuteCell& cell){
            const auto left=x(cell.begin),right=x(cell.end);
            draw(sequence::Rect{left,static_cast<float>(y+1),right-left,static_cast<float>(muteHeight-2)});
        };
        outline(muteStroke->first);
        if(muteStroke->last&&muteStroke->last->begin!=muteStroke->first.begin)outline(*muteStroke->last);
    }
    desktop::sequence::TimingRow nativeMuteRow(const dm::TrackInfo& info,IntRect area,
        IntRect clip,const dm::SegmentView& view) const {
        const auto& lane=muteLanes.at(info.index);
        const auto meter=dm::trackMeter(view,info.index);
        auto row=nativeTimingBackground(info,area,clip,view.length,meter);
        const bool selectedTrack=editor.kind_==Selection::mute&&editor.event_&&editor.event_->first==info.index;
        const auto selectedChannel=selectedTrack?std::optional(editor.muteChannel_):std::nullopt;
        row.focused=editor.header_==info.index||selectedTrack;
        row.mute.emplace();
        auto& body=*row.mute;
        body.channelHeight=muteHeight;
        if(!lane.expanded||lane.channels.empty()){
            row.beats.clear();
            body.summary=muteSummary(lane);
            return row;
        }
        const auto track=std::ranges::find(view.mutes,info.index,&dm::MuteTrack::index);
        if(track==view.mutes.end())return row;
        body.issue=track->issue;
        const auto top=area.getY();
        const auto rangeX=row.range.x,rangeEnd=row.range.right();
        for(std::size_t i=0;i<lane.rows();++i){
            const auto y=top+muteHeight*static_cast<int>(i);
            const auto channel=lane.channels[lane.first+i];
            if(i+1<lane.rows())body.rules.push_back(static_cast<float>(y-rulerY()+muteHeight-1));
            visitMuteCaptions(*track,channel,meter,view.length,selectedChannel,
                [&](float left,float right,std::uint32_t target){
                    const auto centre=static_cast<float>(juce::roundToInt((left+right)*0.5f));
                    const auto colour=rangeX<=centre&&centre<rangeEnd?0xffffffffu:0xff000000u;
                    const sequence::Rect beat{left,static_cast<float>(y),right-left,static_cast<float>(muteHeight)};
                    body.captions.push_back({nativeRect(beat),colour,
                        target==music::mutedChannel?std::nullopt:std::optional(target+1)});
                },
                [&](int at){body.selected.push_back(nativeRect(IntRect{at,y,1,muteHeight-1}));});
            visitMuteStroke(info.index,channel,y,[&](auto outline){body.drag.push_back(nativeRect(outline));});
        }
        return row;
    }

    void paintNativeMuteHeaders(desktop::sequence::Painter& painter,const dm::SegmentView& view,
                                int top,int bottom) const {
        using namespace desktop::sequence;
        const auto channelColumn=headerWidth()-muteChannelColumnWidth;
        painter.clip(nativeRect(IntRect{0,top,headerWidth(),bottom-top}),[&]{
            for(const auto& [index,lane]:muteLanes){
                const auto y=rowY(index,dm::muteTrackClass);
                const auto height=lane.height()-1;
                const auto area=nativeRect(IntRect{0,y,headerWidth()-1,height});
                if(area.intersect(painter.dirty()).empty())continue;
                const auto info=std::ranges::find(view.tracks,index,&dm::TrackInfo::index);
                const auto title=info==view.tracks.end()?TRANS("Mute"):groupLabel(info->groups)+": "+TRANS("Mute");
                const auto selected=editor.kind_==Selection::mute&&editor.event_&&editor.event_->first==index;
                const auto captionX=trackSelectorWidth+4;
                const auto captionRight=lane.rows()?channelColumn-pitchRail:trackHeaderRight();
                paintNativeTimingHeader(painter,{{0,y,headerWidth()-1,height},
                    {captionX,y,std::max(1,captionRight-captionX-1),stripCaptionHeight},
                    title,editor.header_==index||selected,true,false,.65f});
                if(!lane.rows())continue;
                const auto channels=nativeRect(IntRect{channelColumn,y,muteChannelColumnWidth,height});
                painter.verticalGradient(channels,0xffc0c0c0,0xffd4d4d4);
                painter.fill({channels.x,channels.y,1,channels.height},0xff000000);
                for(std::size_t row=0;row<lane.rows();++row){
                    const auto label=nativeRect(IntRect{channelColumn+1,
                        y+muteHeight*static_cast<int>(row),muteChannelColumnWidth-1,muteHeight});
                    painter.text(label,std::to_string(lane.channels[lane.first+row]+1),Font::caption,10,0xff000000,
                        TextAlignment::centre,.55f,true);
                    if(row+1<lane.rows())painter.fill({channels.x,label.bottom()-1,channels.width,1},0xff000000);
                }
            }
        });
    }
    sequence::Rect waveBounds(const dm::WaveItem& item) const {
        const auto [begin,end]=dm::waveDisplaySpan(item,segmentTempo);
        const auto row=laneIndices.at({item.address.track,item.address.part});
        const auto& lane=waveLanes[row];
        const auto y=waveY(row)+(lane.expanded?waveVariationHeight+
            (static_cast<int>(item.layer)-static_cast<int>(lane.firstLayer))*lane.layerHeight():0);
        return {x(begin),static_cast<float>(y+1),std::max(item.hasSource()?8.0f:38.0f,x(end)-x(begin)),
            static_cast<float>((lane.expanded?lane.layerHeight():waveHeaderHeight)-2)};
    }
    const dm::WaveItem* hitWave(sequence::Point at,std::size_t row) const {
        if(at.x<headerWidth()||at.x>=getWidth())return nullptr;
        const auto& lane=waveLanes[row];
        const auto visible=lane.visible()&lane.info.settings.variations;
        const dm::WaveItem* hit=nullptr;
        const dm::WaveItem* displayedEnd=nullptr;
        for(auto i=waveItems.rbegin();i!=waveItems.rend();++i){
            if(dm::WavePartAddress{i->address.track,i->address.part}!=lane.info.address||!waveVisible(lane,*i))continue;
            const auto bounds=waveBounds(*i);
            if(bounds.contains(at)){
                if(!hit){
                    hit=&*i;
                    if(!lane.expanded||hit->clockTime||!hit->hasSource())return hit;
                }
                // On the same displayed variation, select the earlier Music Time item.
                // Equal starts are resolved by the order of the records in the Wave Part.
                if(i->hasSource()&&(i->variations&visible)==(hit->variations&visible)
                    &&i->placement.time<=hit->placement.time)
                    hit=&*i;
                continue;
            }
            // Rounding the visible endpoint can leave it just outside the time span.
            const auto end=bounds.right();
            if(!displayedEnd&&lane.expanded&&!i->clockTime&&i->hasSource()
                &&at.y>=bounds.y&&at.y<bounds.bottom()&&at.x>=end&&at.x<=std::round(end))
                displayedEnd=&*i;
        }
        return hit?hit:displayedEnd;
    }
    std::uint32_t waveInsertMask(const WaveLane& lane,std::optional<std::uint32_t> layer,Tick tick) const {
        if(!layer||*layer>=dm::waveLayerLimit||tick<0||tick>=editor.document->segment().length
            ||lane.info.address.part==SIZE_MAX||!editor.insertEmptyWave)return 0;
        return lane.visible()&lane.info.settings.variations;
    }
    void showWaveLayerMenu(const WaveLane& lane,std::uint32_t layer,IntPoint point){
        desktop::MenuModel menu;
        menu.addItem(1,TRANS("Insert Layer"),lane.info.layers<dm::waveLayerLimit);
        menu.addItem(2,TRANS("Delete Layer(s)"),false);
        const auto perform=[safe=Reference(this),at=lane.info.address,layer,
             revision=editor.document->revision()](int id){
            if(!safe||id!=1||safe->editor.document->revision()!=revision)return;
            safe->safely([&]{
                safe->editor.commit("Insert Wave Layer",[&](auto& root){dm::insertWaveLayer(root,at,layer);});
            });
        };
        openTrackContextMenu(point, menu, {.standard=true,.minimumWidth=175,.fontHeight=13}, perform,
            "Wave layer menu", "PRODUCER_WAVE_LAYER_MENU_SURFACE_FAILURE");
    }
    desktop::MenuModel waveVariationMenu(const WaveLane& lane){
        desktop::MenuModel menu;
        const auto address=lane.info.address;
        const auto enabled=lane.info.settings.variations;
        const auto visible=lane.visible()&enabled;
        const auto apply=[safe=Reference(this),address,
            revision=editor.document->revision()](std::uint32_t mask){
            if(!safe||safe->editor.document->revision()!=revision)return;
            const auto row=safe->laneIndices.find({address.track,address.part});
            if(row!=safe->laneIndices.end())safe->setWaveVisibility(safe->waveLanes[row->second],mask);
        };
        menu.addItem(TRANS("Show All Variations"),visible!=enabled,false,[apply,enabled]{apply(enabled);});
        menu.addItem(TRANS("Hide All Variations"),visible!=0,false,[apply]{apply(0);});
        menu.addSeparator();
        for(unsigned i=0;i<32;++i){
            const auto bit=std::uint32_t{1}<<i;
            if(!(enabled&bit))continue;
            menu.addItem("Variation "+juce::String(i+1),true,(visible&bit)!=0,[apply,visible,bit]{apply(visible^bit);});
        }
        return menu;
    }
    void showWaveRowMenu(const PointerInput& event,std::size_t row,const dm::WaveItem* item){
        showWaveRowMenu(waveLanes[row],waveLayerAt(row,event.y),item,time(event.position.x),
            event.getScreenPosition(),event.x<headerWidth());
    }
    void showWaveRowMenu(const WaveLane& lane,std::optional<std::uint32_t> layer,const dm::WaveItem* item,
            Tick tick,IntPoint point,bool header){
        const auto at=lane.info.address;
        const auto selected=item?std::optional(*item):std::nullopt;
        const auto insertAt=std::max<Tick>(0,editor.snapped(tick,at.track));
        const auto canInsert=!header&&waveInsertMask(lane,layer,tick)!=0
            &&insertAt<editor.document->segment().length;
        const auto canMerge=at.part!=SIZE_MAX&&std::popcount(lane.visible()&lane.info.settings.variations)>1;
        enum { insert=1,insertLayer,addPart,openSource,properties,removePart,deleteTracks,merge,zoomIn,zoomOut,snapBase=10000 };
        const EditorClipboard empty;
        const auto& data=editor.clipboard?editor.clipboard():empty;
        desktop::MenuModel menu;
        const auto add=[&](int id,const char* name,const char* shortcut,bool enabled){
            desktop::MenuModel::Item entry(TRANS(name));
            entry.itemID=id;
            entry.shortcutKeyDescription=shortcut;
            entry.isEnabled=enabled;
            menu.addItem(std::move(entry));
        };
        add(editCut,"Cut","Ctrl+X",editor.canCommand(editCut,data));
        add(editCopy,"Copy","Ctrl+C",editor.canCommand(editCopy,data));
        editor.addPasteMenu(menu,data,"Ctrl+V");
        add(editSelectAll,"Select All","Ctrl+A",editor.canCommand(editSelectAll,data));
        menu.addSeparator();
        add(insert,"Insert","Option+Return",canInsert);
        add(editDelete,"Delete","Del",editor.canCommand(editDelete,data));
        menu.addSeparator();
        desktop::MenuModel snap;
        for(const auto& choice:snapChoices){
            if(!choice.shortcut)continue;
            desktop::MenuModel::Item entry(choice.label);
            entry.itemID=snapBase+choice.id;
            entry.isTicked=choice.id==snapChoice();
            snap.addItem(std::move(entry));
        }
        menu.addSubMenu(TRANS("Snap To"),snap);
        if(editor.isVertical()&&at.part!=SIZE_MAX)menu.addSubMenu(TRANS("Wave Variations"),waveVariationMenu(lane));
        menu.addItem(merge,TRANS("Merge Variations"),canMerge);
        menu.addSeparator();
        add(zoomIn,"Zoom In","A",lane.expanded&&lane.layerHeight()<maximumWaveLayerHeight);
        add(zoomOut,"Zoom Out","Z",lane.expanded&&lane.layerHeight()>minimumWaveLayerHeight);
        menu.addSeparator();
        add(addPart,"Add Wave Part(s)...","Shift+Option+Return",bool(editor.addWavePart));
        add(removePart,"Delete Wave Part(s)","Ctrl+Shift+Del",at.part!=SIZE_MAX&&lane.info.canDelete);
        menu.addSeparator();
        add(editAddTracks,"Add Track(s)...","Ctrl+Ins",bool(editor.invokeCommand));
        add(deleteTracks,"Delete Track(s)","Ctrl+Del",false);
        if((editor.isVertical()||lane.info.clockTime)&&header&&layer&&(*layer==lane.info.layers||lane.info.eventCount))
            menu.addItem(insertLayer,TRANS("Insert Layer"),lane.info.layers<dm::waveLayerLimit);
        if(selected&&selected->hasSource())menu.addItem(openSource,TRANS("Open Wave"),bool(editor.openWaveSource));
        menu.addSeparator();
        add(properties,"Properties","F11",at.part!=SIZE_MAX&&bool(editor.requestProperties));
        const auto perform=[safe=Reference(this),at,layer,selected,insertAt,
             revision=editor.document->revision()](int id){
                if(!safe||!id)return;
                safe->safely([&]{
                    auto& editor=safe->editor;
                    if(id==insert){
                        if(!layer||editor.document->revision()!=revision)return;
                        const auto current=safe->laneIndices.find({at.track,at.part});
                        if(current==safe->laneIndices.end())return;
                        const auto mask=safe->waveInsertMask(safe->waveLanes[current->second],layer,insertAt);
                        if(mask)editor.insertEmptyWave(at,*layer,mask,insertAt);
                    }else if(id==merge){
                        const auto current=safe->laneIndices.find({at.track,at.part});
                        if(current==safe->laneIndices.end())return;
                        const auto& lane=safe->waveLanes[current->second];
                        const auto mask=lane.visible()&lane.info.settings.variations;
                        if(std::popcount(mask)>1)editor.commit("Merge Wave Variations",[&](auto& root){
                            dm::mergeWaveVariations(root,at,mask);
                        });
                    }
                    else if(id==insertLayer)editor.commit("Insert Wave Layer",[&](auto& root){
                        dm::insertWaveLayer(root,at,layer.value_or(0));
                    });
                    else if(id==addPart&&editor.addWavePart)editor.addWavePart(at.track);
                    else if(id==removePart){
                        editor.commit("Delete Empty Wave Part",[&](auto& root){dm::deleteEmptyWavePart(root,at);});
                        editor.clearSelection();
                    }
                    else if(id==openSource&&selected&&editor.openWaveSource)editor.openWaveSource(*selected);
                    else if(id==properties&&editor.requestProperties)editor.requestProperties();
                    else if(id==zoomIn||id==zoomOut){
                        if(const auto row=safe->laneIndices.find({at.track,at.part});row!=safe->laneIndices.end())
                            safe->zoomWaveLayers(safe->waveLanes[row->second],id==zoomIn);
                    }
                    else if(id>snapBase)safe->selectSnap(id-snapBase);
                    else if(editor.invokeCommand)editor.invokeCommand(id);
                });
            };
        openTrackContextMenu(point, menu,
            {.standard=true,.minimumWidth=275,.fontHeight=11,.submenuChevron=true},perform);
    }
    bool atWaveHandle(sequence::Point at,const dm::WaveItem& item) const {
        if(!item.clockTime||!item.hasSource())return false;
        const auto b=waveBounds(item);
        return b.right()<=getWidth()&&at.x>=b.right()-std::min(6.0f,b.width/2);
    }
    bool atWaveMoveEdge(sequence::Point at,const dm::WaveItem& item) const {
        const auto bounds=waveBounds(item);
        const auto edge=std::min(6.0f,bounds.width/3);
        return at.x<bounds.x+edge||at.x>=bounds.right()-edge;
    }
    template<class Paint>
    void visitVisibleWaves(Paint paint) const {
        struct VisibleWave {
            const dm::WaveItem* item;
            const WaveLane* lane;
            sequence::Rect raw,bounds;
            bool selected,preview;
        };
        using WaveStart=std::tuple<std::size_t,std::size_t,std::uint32_t,std::int64_t>;
        const auto waveStart=[](const dm::WaveItem& item){
            return WaveStart{item.address.track,item.address.part,item.layer,item.placement.time};
        };
        struct WaveCaption {
            std::size_t count=0,index=0;
            bool selected=false;
            float left=0,right=0,overlapEnd=0;
        };
        // Coincident Music Time items share a caption, while every waveform is painted.
        std::vector<VisibleWave> visibleWaves;
        std::map<WaveStart,WaveCaption> captions;
        for(const auto& item:waveItems){
            const bool selected=selectedContains(editor.waves_,item.address);
            const auto moved=std::find_if(previewWaves.begin(),previewWaves.end(),[&](const auto& w){return w.address==item.address;});
            const bool preview=moved!=previewWaves.end();
            const auto& drawn=preview?*moved:item;
            const auto& lane=waveLanes[laneIndices.at({item.address.track,item.address.part})];
            if(!waveVisible(lane,drawn))continue;
            const auto raw=waveBounds(drawn);
            const auto bounds=raw.intersect({static_cast<float>(headerWidth()),raw.y,static_cast<float>(std::max(0,getWidth()-headerWidth())),raw.height});
            if(bounds.empty())continue;
            if(lane.expanded&&!drawn.clockTime&&drawn.hasSource()){
                auto& caption=captions[waveStart(drawn)];
                ++caption.count;
                caption.left=raw.x;
                caption.right=std::max(caption.right,raw.right());
                if(selected||!caption.selected){
                    caption.index=visibleWaves.size();
                    caption.selected=selected;
                }
            }
            visibleWaves.push_back({&drawn,&lane,raw,bounds,selected,preview});
        }
        std::optional<std::tuple<std::size_t,std::size_t,std::uint32_t>> previousLayer;
        float latestEnd=0;
        for(auto& [start,caption]:captions){
            const auto& [track,part,layer,time]=start;
            const auto address=std::tuple{track,part,layer};
            if(previousLayer!=address)latestEnd=caption.left;
            caption.overlapEnd=std::min(caption.right,latestEnd);
            latestEnd=std::max(latestEnd,caption.right);
            previousLayer=address;
        }
        const auto paintVisibleWave=[&](std::size_t i){
            const auto* item=visibleWaves[i].item;
            const auto raw=visibleWaves[i].raw;
            const auto caption=!item->clockTime&&item->hasSource()?captions.find(waveStart(*item)):captions.end();
            const bool front=caption!=captions.end()&&caption->second.index==i;
            sequence::Rect outline;
            if(front){
                if(caption->second.count>1)outline=raw;
                else if(caption->second.overlapEnd>raw.x+1)
                    outline={raw.x,raw.y,caption->second.overlapEnd-raw.x,raw.height};
            }
            paint(visibleWaves[i],front||caption==captions.end(),outline);
        };
        const auto selectedMusicTime=[](const VisibleWave& wave){
            return wave.selected&&wave.lane->expanded&&!wave.item->clockTime&&wave.item->hasSource();
        };
        for(std::size_t i=0;i<visibleWaves.size();++i){
            if(!selectedMusicTime(visibleWaves[i]))paintVisibleWave(i);
        }
        for(std::size_t i=0;i<visibleWaves.size();++i){
            if(selectedMusicTime(visibleWaves[i]))paintVisibleWave(i);
        }
    }
    template<class Draw>
    void visitWavePeaks(const dm::WaveItem& item,const Timeline::WaveThumbnail* thumbnail,
                        sequence::Rect graph,sequence::Rect bounds,Draw draw) const {
        if(!thumbnail||thumbnail->peaks.empty()||graph.empty())return;
        const auto rate=static_cast<double>(thumbnail->rate);
        const auto offset=rate*item.placement.offset/10000000.0;
        const auto seconds=item.clockTime?item.placement.duration/10000000.0:
            std::max(0.0,segmentTempo.seconds(item.placement.time+item.placement.duration)
                -segmentTempo.seconds(item.placement.time)-item.placement.offset/10000000.0);
        const auto length=rate*seconds*std::exp2(item.placement.pitch/1200.0);
        if(!std::isfinite(length))return;
        for(int px=std::max(bounds.x,graph.x);px<std::min(bounds.right(),graph.right());++px){
            auto frame=offset+length*(px-graph.x)/graph.width;
            if((item.loopStart||item.loopEnd)&&frame>=item.loopEnd+1.0)
                frame=item.loopStart+std::fmod(frame-item.loopStart,item.loopEnd-item.loopStart+1.0);
            if(frame<0||frame>=thumbnail->frames)continue;
            const auto column=std::min(thumbnail->peaks.size()-1,
                static_cast<std::size_t>(frame*thumbnail->peaks.size()/thumbnail->frames));
            const auto [lo,hi]=thumbnail->peaks[column];
            draw(px,(graph.y+graph.height/2)-hi*graph.height/2,(graph.y+graph.height/2)-lo*graph.height/2+1);
        }
    }
    static juce::String waveItemName(const dm::WaveItem& item,const Timeline::WaveThumbnail* thumbnail) {
        const auto name=thumbnail?thumbnail->name:juce::String(item.reference.filename).fromLastOccurrenceOf("\\",false,false)
            .fromLastOccurrenceOf("/",false,false);
        return name.isEmpty()?juce::String("Wave"):name;
    }
    desktop::sequence::TimingRow nativeWaveRow(const WaveLane& lane,const dm::TrackInfo& track,IntRect area,
        IntRect clip,const dm::SegmentView& view) const {
        auto row=nativeTimingBackground(track,area,clip,view.length,music::MeterMap(view.meters));
        row.focused=editor.wavePart_==lane.info.address;
        const auto origin=rulerY();
        if(lane.expanded){
            const auto layerTop=area.getY()+waveVariationHeight;
            for(std::uint32_t n=0;n<lane.rows();++n)
                row.waveLayerRules.push_back(static_cast<float>(layerTop-origin+static_cast<int>(n)*lane.layerHeight()));
        }
        if(lane.expanded&&!lane.info.clockTime&&!row.grid.empty()){
            const auto meter=dm::trackMeter(view,track.index);
            const auto last=std::min(view.length-1,time(static_cast<float>(area.getRight())));
            const auto& events=meter.events();
            for(std::size_t i=0;i<events.size();++i){
                const auto begin=std::max(editor.left_,events[i].time);
                const auto end=i+1<events.size()?std::min(last,events[i+1].time-1):last;
                if(meter.gridLength(begin)/ticksPerPixel()<3)continue;
                for(auto tick=meter.boundaryAtOrAfter(begin,music::Pulse::grid);tick<=end;
                    tick=meter.boundaryAtOrAfter(tick+1,music::Pulse::grid))
                    if(meter.gridPosition(tick).grid>1)row.snapLines.push_back(static_cast<float>(gridX(tick)));
            }
        }
        if(waveDrop_&&waveDrop_->lane.intersects(clip)){
            const auto bounds=waveDrop_->lane;
            const auto x=std::clamp(juce::roundToInt(this->x(waveDrop_->tick)),bounds.x,bounds.getRight()-1);
            row.waveDrop=desktop::sequence::WaveDrop{nativeRect(bounds),static_cast<float>(x)};
        }
        return row;
    }
    desktop::sequence::WaveItem nativeWaveItem(const dm::WaveItem& item,const WaveLane& lane,
        sequence::Rect raw,sequence::Rect bounds,bool selected,bool preview,bool showCaption,
        sequence::Rect outline) const {
        using desktop::sequence::Font;
        desktop::sequence::WaveItem drawing{};
        drawing.clip=nativeRect(roundedBounds(bounds));
        drawing.colour=selected?selectedEventColour:eventColour;
        if(preview)drawing.preview=nativeRect(bounds);
        if(!item.hasSource()){
            if(selected)drawing.focus=nativeRect(roundedBounds(raw));
            drawing.label={nativeRect(roundedBounds({raw.x+2,raw.y,std::max(0.0f,raw.width-2),13})),"Empty",0xffb80000};
            return drawing;
        }
        if(item.clockTime&&lane.expanded&&selected&&editor.waves_.size()==1
            &&raw.right()==bounds.right()&&bounds.width>12){
            const sequence::Rect handle{static_cast<float>(static_cast<int>(raw.right()-5)),
                raw.y+2,1,raw.height-4};
            drawing.resizeHandle=nativeRect(handle);
        }
        if(bounds.width<=1)return drawing;
        const auto* thumbnail=editor.waveThumbnail?editor.waveThumbnail(item.reference):nullptr;
        const bool showName=lane.expanded&&raw.height>=19;
        if(showName&&showCaption)
            drawing.label={nativeRect(roundedBounds({raw.x+2,raw.y,std::max(0.0f,raw.width-4),13})),waveItemName(item,thumbnail).toStdString(),
                selected||item.clockTime?drawing.colour:0xff000000u,
                item.clockTime?Font::caption:Font::timingBold,1,item.clockTime?11.0f:12.0f};
        if(!outline.empty())drawing.outline=nativeRect(outline.reduced(0.5f));
        const auto captionHeight=showName?13.0f:0.0f;
        const sequence::Rect graph{raw.x+1,raw.y+captionHeight+2,std::max(0.0f,raw.width-2),
            std::max(0.0f,raw.height-captionHeight-4)};
        visitWavePeaks(item,thumbnail,graph,bounds,[&](int px,float top,float bottom){
            drawing.peaks.push_back(nativeRect(sequence::Rect{static_cast<float>(px),top,1,bottom-top}));
        });
        return drawing;
    }
    void paintNativeWaveFrames(desktop::sequence::Painter& painter,const dm::SegmentView& view,
                               int top,int bottom) const {
        painter.clip(nativeRect(IntRect{0,top,headerWidth(),bottom-top}),[&]{
            for(const auto& lane:waveLanes){
                const auto y=lane.y;
                const auto width=headerWidth()-trackSelectorWidth-8-(lane.expanded?2*pitchRail:0);
                paintNativeTimingHeader(painter,{{0,y,headerWidth()-1,lane.height()-1},
                    {trackSelectorWidth+4,y,width,stripCaptionHeight},waveHeader(view,lane),editor.wavePart_==lane.info.address});
            }
        });
        const auto segmentBegin=std::clamp(gridX(0),headerWidth(),getWidth());
        const auto segmentEnd=std::clamp(gridX(view.length),segmentBegin,getWidth());
        const music::MeterMap meter(view.meters);
        const auto last=std::min(view.length-1,time(static_cast<float>(getWidth())));
        visitNativeWaveVariationRows([&](const WaveLane& lane,auto area,auto clip){
            painter.clip(nativeRect(clip),[&]{
                const auto grid=area.withLeft(segmentBegin).withRight(segmentEnd);
                const auto range=stripRange(lane.info.address.track,grid);
                painter.fill(nativeRect(area),0xffffffff);
                painter.verticalGradient(nativeRect(area.withRight(segmentBegin)),0xffc0c0c0,0xffffffff);
                painter.verticalGradient(nativeRect(grid),editor.wavePart_==lane.info.address?0xffffffc0:0xffc0c0c0,0xffffffff);
                painter.verticalGradient(nativeRect(range),0xff080820,0xff000000);
                visitBeatLines(meter,std::max<Tick>(0,editor.left_),last,[&](int x,const auto& beat){
                    paintNativeBeatLine(painter,x,area.getY(),area.getBottom(),beat,range.containsX(x));
                });
                visitTrackRules(top,bottom,segmentEnd,[&](auto rule){painter.fill(nativeRect(rule),0xff000000);});
                painter.fill(nativeRect(IntRect{headerWidth(),top,getWidth()-headerWidth(),timelineRuleWidth-1}),0xff000000);
            });
        });
    }
    void paintNativeWaveControls(desktop::sequence::Painter& painter) const {
        const auto control=[&](const auto& button){
            const auto bounds=nativeRect(button.getBounds());
            if(button.isVisible()&&!bounds.intersect(painter.dirty()).empty())painter.clip(bounds,[&]{
                button.paintNativeFace(painter,bounds);
            });
        };
        for(const auto& lane:waveLanes){
            if(lane.toggle)control(*lane.toggle);
            if(!lane.expanded||!lane.variations)continue;
            control(*lane.toggleVariations);
            for(const auto& button:*lane.variations)control(button);
            for(const auto& button:*lane.layerHeaders)control(button);
            control(*lane.zoomIn);
            control(*lane.zoomOut);
        }
    }
    std::optional<dm::WaveItem> selectedWave() const {
        if(editor.waves_.size()!=1)return {};
        const auto at=std::find_if(waveItems.begin(),waveItems.end(),[&](const auto& item){return item.address==editor.waves_.front();});
        return at==waveItems.end()?std::nullopt:std::optional(*at);
    }
    std::vector<dm::WaveAddress> selectVisibleWaves(dm::WavePartAddress address) const {
        std::vector<dm::WaveAddress> result;
        const auto row=laneIndices.find({address.track,address.part});
        if(row==laneIndices.end())return result;
        const auto& lane=waveLanes[row->second];
        const auto mask=lane.visible()&lane.info.settings.variations;
        for(const auto& item:waveItems)
            if(dm::WavePartAddress{item.address.track,item.address.part}==address&&(item.variations&mask))
                result.push_back(item.address);
        return result;
    }
    sequence::Rect bounds(const Part& row,const music::Note& n) const {
        const auto width=static_cast<float>(n.duration/ticksPerPixel());
        if(!row.expanded)
            return {x(n.time),static_cast<float>(row.y+3+std::clamp((127-n.pitch)/7,0,17)),std::max(3.0f,width),2.0f};

        const auto rowBottom=row.pitchY(n.pitch)+row.keyHeight;
        // Leave the pitch grid line visible and keep even the quietest note selectable.
        const auto height=std::clamp((n.velocity*row.keyHeight+63)/127,1,row.keyHeight-1);
        return {x(n.time),static_cast<float>(rowBottom-height),std::max(1.0f,width),static_cast<float>(height)};
    }
    enum class NoteHandle {move,start,end,velocity};
    struct NoteHit {const dm::NoteRef* note;NoteHandle handle;};
    static std::optional<NoteHandle> noteHandle(sequence::Rect rect,sequence::Point point) {
        const auto width=std::max(2.0f,rect.width);
        const auto right=rect.x+width;
        const auto bottom=rect.bottom()+(rect.height==1.0f?1.0f:0.0f);
        if(point.x<rect.x||point.x>std::ceil(right)||point.y<rect.y||point.y>=bottom)return {};
        if(point.y>=rect.bottom())return NoteHandle::move;

        // Reserve a centre column for a short note and give the two corners to the time handles.
        const auto edge=std::min({5.0f,width/3,(width-1.0f)/2});
        if(point.x<rect.x+edge)return NoteHandle::start;
        if(point.x>=right-edge)return NoteHandle::end;
        const auto velocityEdge=rect.width<3.0f?4.0f:3.0f;
        if(point.y<rect.y+velocityEdge)return NoteHandle::velocity;
        return NoteHandle::move;
    }
    std::optional<NoteHit> hitNote(const Part& row,sequence::Point point) const {
        if(!inNoteDragArea(row,point))return {};
        const auto& notes=editor.document->segment().notes;
        std::optional<NoteHit> edgeHit;
        for(auto it=notes.rbegin();it!=notes.rend();++it){
            if(it->track!=row.info.track||it->note.channel!=row.info.channel)continue;
            const auto rect=bounds(row,it->note);
            if(const auto handle=noteHandle(rect,point)){
                const NoteHit hit{&*it,*handle};
                if(rect.contains(point))return hit;
                if(!edgeHit)edgeHit=hit;
            }
        }
        // An adjacent note's painted area takes precedence over an extended edge.
        return edgeHit;
    }
    std::optional<NoteHandle> displayedNotePointer() const { return notePointer_; }

    static desktop::AppKitEditorPointer::CursorAsset noteCursorAsset(NoteHandle handle) {
        return {handle==NoteHandle::start?"note-resize-start":handle==NoteHandle::end?"note-resize-end":"note-move",
            22,22,11,11};
    }
    void setNotePointer(NoteHandle handle) {
        notePointer_ = handle;
    }
    std::optional<NoteHandle> notePointer_;

    enum class CurveHandle {move,start,end};
    CurveHandle curveHandle(int top,int height,const music::Curve& curve,sequence::Point point) const {
        const auto startDistance=point.distanceTo({x(curve.time),curveY(top,curve.controller,curve.start,height)});
        const auto endDistance=point.distanceTo({x(curve.time+curve.duration),curveY(top,curve.controller,curve.end,height)});
        if(std::min(startDistance,endDistance)>7.0f)return CurveHandle::move;
        return startDistance<endDistance?CurveHandle::start:CurveHandle::end;
    }
    sequence::Rect curveSelectionBounds(int top,int height,const music::Curve& curve) const {
        const auto begin=curveY(top,curve.controller,curve.start,height);
        const auto end=curveY(top,curve.controller,curve.end,height);
        auto low=std::min(begin,end),high=std::max(begin,end);
        if(curve.controller.type!=4||(curve.shape==1&&curve.duration<=ticksPerPixel())){
            const auto base=curveY(top,curve.controller,0,height);
            low=std::min(low,base);high=std::max(high,base);
        }
        const auto left=x(curve.time),right=x(curve.time+curve.duration);
        const auto width=std::max(1.0f,right-left),extent=std::max(1.0f,high-low);
        return {left+(right-left-width)/2,low+(high-low-extent)/2,width,extent};
    }
    std::optional<CurveHandle> curveMotionHandle(int top,int height,const music::Curve& curve,sequence::Point point) const {
        const auto handle=curveHandle(top,height,curve,point);
        if(handle!=CurveHandle::move||curveSelectionBounds(top,height,curve).expanded(1.0f).contains(point))return handle;
        return {};
    }
    static Cursor curveCursor(CurveHandle handle){
        switch(handle){
            case CurveHandle::move:return Cursor::move;
            case CurveHandle::end:return Cursor::resizeTopLeftBottomRight;
            case CurveHandle::start:return Cursor::crosshair;
        }
        return Cursor::arrow;
    }
    static bool visibleCurve(const Part& row,music::Controller controller,const dm::CurveRef& c) {
        return c.track==row.info.track&&c.curve.channel==row.info.channel&&c.curve.controller==controller;
    }
    std::optional<dm::CurveRef> hitCurve(const Part& row,std::size_t lane,sequence::Point point) const {
        const auto controller=row.info.controllers[lane];
        const auto top=row.laneTop(lane);
        const auto height=row.laneHeight(lane);
        float best=7;std::optional<dm::CurveRef> result;
        for(const auto& ref:editor.document->segment().curves)if(visibleCurve(row,controller,ref)&&ref.supported) {
            const auto& curve=ref.curve;
            const auto firstX=x(curve.time),lastX=x(curve.time+curve.duration);
            const auto base=curveY(top,controller,0,height);
            if(point.x<firstX-7||point.x>lastX+7)continue;
            if(keyOf(row)==activeKey()&&selectedContains(editor.selection_.curves,ref.index)
               &&curveHandle(top,height,curve,point)!=CurveHandle::move)return ref;
            auto previous=sequence::Point(firstX,curveY(top,controller,curve.start,height));
            float distance=point.distanceTo(previous);
            if(curve.shape==1&&curve.duration<=ticksPerPixel()){
                const auto value=curveY(top,controller,curve.end,height);
                const auto y=std::clamp(point.y,std::min(value,base),std::max(value,base));
                distance=std::min(distance,point.distanceTo({static_cast<float>(gridX(curve.time)),y}));
            }
            for(int i=1;i<=24;++i){
                const sequence::Point next{x(curve.time+curve.duration*i/24),
                    curveY(top,controller,static_cast<int>(std::lround(music::curveValue(curve,i/24.0))),height)};
                const auto segment=next-previous, offset=point-previous;
                const auto lengthSquared=segment.x*segment.x+segment.y*segment.y;
                const auto fraction=lengthSquared>0
                    ? std::clamp((offset.x*segment.x+offset.y*segment.y)/lengthSquared,0.0f,1.0f) : 0.0f;
                const sequence::Point nearest{previous.x+segment.x*fraction,previous.y+segment.y*fraction};
                distance=std::min(distance,point.distanceTo(nearest));
                previous=next;
            }
            if(point.x>=firstX&&point.x<=lastX){
                const auto fraction=curve.duration?std::clamp((time(point.x)-curve.time)/static_cast<double>(curve.duration),0.0,1.0):1.0;
                const auto y=curveY(top,controller,static_cast<int>(std::lround(music::curveValue(curve,fraction))),height);
                if(point.y>=std::min(y,base)&&point.y<=std::max(y,base))distance=std::min(distance,6.0f);
                if(curveSelectionBounds(top,height,curve).contains(point))distance=std::min(distance,6.0f);
            }
            if(distance<best||(distance==best&&selectedContains(editor.selection_.curves,ref.index))){best=distance;result=ref;}
        }
        return result;
    }
    static int curveInset(music::Controller controller) {return controller.type==3||controller.type==4?1:4;}
    static float curveY(int top,music::Controller controller,int value,int height=ccHeight) {
        const auto low=music::controllerMinimum(controller),high=music::controllerMaximum(controller);
        const auto inset=curveInset(controller);
        return static_cast<float>(top+height-inset-(value-low)*(height-2*inset)/static_cast<double>(high-low));
    }
    static int curveValueAt(int top,music::Controller controller,float y,int height=ccHeight) {
        const auto low=music::controllerMinimum(controller),high=music::controllerMaximum(controller);
        if(controller.type==3&&std::abs(y-curveY(top,controller,0,height))<=0.5f)return 0;
        const auto inset=curveInset(controller);
        const auto value=low+(top+height-inset-y)*(high-low)/(height-2*inset);
        return std::clamp(static_cast<int>(controller.type==4?std::floor(value):std::round(value)),low,high);
    }
    bool insideStripRange(std::size_t track,Tick at) const {
        return editor.rulerSelected_&&editor.range_&&editor.selectedStrips_.contains(track)&&
            at>=editor.range_->first&&at<editor.range_->second;
    }
    IntRect stripRange(std::size_t track,IntRect bounds) const {
        if(!editor.range_||!insideStripRange(track,editor.range_->first))return {};
        const auto left=std::max(bounds.getX(),gridX(editor.range_->first));
        const auto right=std::min(bounds.getRight(),gridX(editor.range_->second));
        return {left,bounds.getY(),std::max(0,right-left),bounds.getHeight()};
    }
    juce::String waveHeader(const dm::SegmentView& view,const WaveLane& lane) const {
        const auto at=lane.info.address;
        const auto track=std::ranges::find(view.tracks,at.track,&dm::TrackInfo::index);
        auto label=track==view.tracks.end()?juce::String{}:groupLabel(track->groups)+": ";
        if(at.part!=SIZE_MAX){
            const auto channel=lane.info.settings.pchannel;
            label+=juce::String(static_cast<juce::int64>(channel)+1);
            const auto name=editor.pchannelName?editor.pchannelName(channel):juce::String{};
            if(name.isNotEmpty())label+=" ("+name+")";
            label+=": ";
        }
        return label+(lane.info.name.empty()?TRANS("Wave"):juce::String(lane.info.name));
    }
    template<class Draw>
    void visitCurveEdge(int top,int height,const music::Curve& curve,Draw draw) const {
        draw(x(curve.time),curveY(top,curve.controller,curve.start,height));
        if(curve.shape==0){
            draw(x(curve.time+curve.duration),curveY(top,curve.controller,curve.end,height));
            return;
        }
        for(int i=1;i<=24;++i)
            draw(x(curve.time+curve.duration*i/24),curveY(top,curve.controller,
                static_cast<int>(std::lround(music::curveValue(curve,i/24.0))),height));
    }
    template<class Draw>
    void visitSequenceNotes(const Part& row,const dm::SegmentView& view,sequence::Rect visible,Draw draw) const {
        const bool active=keyOf(row)==activeKey();
        for(const auto& ref:view.notes)if(ref.track==row.info.track&&ref.note.channel==row.info.channel){
            const auto preview=active?previewNotes.find(ref.index):previewNotes.end();
            const auto& note=preview!=previewNotes.end()?preview->second:ref.note;
            const auto rectangle=bounds(row,note);
            if(rectangle.intersect(visible).empty())continue;
            const bool selected=(active&&!noteDropLane&&selectedContains(editor.selection_.notes,ref.index))||
                insideStripRange(ref.track,ref.note.time)||
                trackRangeEventSelected(editor.pastedTrackRange_.notes,ref.track,ref.index);
            draw(rectangle,selected);
        }
    }
    static juce::String controllerSummary(const Part& row) {
        juce::StringArray labels;
        for(const auto controller:row.info.controllers)labels.add(Timeline::controllerName(controller,true));
        return labels.isEmpty()?TRANS("No CC Tracks"):labels.joinIntoString(", ");
    }
    template<class Draw>
    void visitSequenceGridLines(const Part& row,const music::MeterMap& meter,Tick first,Tick last,Draw draw) const {
        for(std::size_t i=0;row.expanded&&i<meter.events().size();++i){
            const auto& m=meter.events()[i];
            const auto begin=i==0?first:std::max(first,m.time);
            const auto end=i+1<meter.events().size()?std::min(last,meter.events()[i+1].time):last;
            const auto step=editor.snap_>0?editor.snap_:meter.gridLength(m.time);
            if(end<begin||step/ticksPerPixel()<5)continue;
            const auto next=[&](Tick at){
                if(editor.snap_<=0)return meter.boundaryAtOrAfter(at,music::Pulse::grid);
                const auto nearest=music::snapTime(at,step);
                return nearest<at?nearest+step:nearest;
            };
            for(Tick at=next(begin);at<=end;at=next(at+1))draw(at);
        }
    }
    struct TimingHeader {
        IntRect strip;
        IntRect caption;
        juce::String title;
        bool active;
        bool fit = false;
        bool auditionOnly = false;
        float minimumHorizontalScale = .75f;
    };

    TimingHeader timingHeader(const dm::TrackInfo& track,int y,int height) const {
        const bool band=track.classId==dm::bandTrackClass;
        const bool selected=band?(editor.kind_==Selection::band&&editor.event_&&editor.event_->first==track.index)
                                :editor.selectedTimingTrack()==track.index;
        const auto* name=band?"Bands":track.classId==dm::meterTrackClass?"TimeSig":"Tempo";
        return {{0,y,headerWidth()-1,height},
            {trackSelectorWidth+4,y,headerWidth()-trackSelectorWidth-8,stripCaptionHeight},
            groupLabel(track.groups)+": "+TRANS(name),editor.header_==track.index||selected};
    }

    static void paintNativeStripHeader(desktop::sequence::Painter& painter,desktop::sequence::Rect area,bool active) {
        if(area.intersect(painter.dirty()).empty())return;
        painter.verticalGradient(area,active?0xffffffc0:0xffc0c0c0,0xffffffff);
        painter.fill({area.x,area.y,area.width,std::min(area.height,static_cast<float>(stripCaptionHeight))},stripCaptionColour);
    }

    void paintNativeTimingHeader(desktop::sequence::Painter& painter,const TimingHeader& header) const {
        const auto area=nativeRect(header.strip);
        if(area.intersect(painter.dirty()).empty())return;
        paintNativeStripHeader(painter,area,header.active);
        if(header.auditionOnly)painter.clip(area,[&]{
            for(auto x=-area.height;x<area.width+area.height+1;x+=8){
                const desktop::sequence::Point down[]{{x,area.y},{x+area.height,area.bottom()}};
                const desktop::sequence::Point up[]{{x,area.y},{x-area.height,area.bottom()}};
                painter.stroke(down,1,0xff9b9b9b);
                painter.stroke(up,1,0xff9b9b9b);
            }
        });
        painter.text(nativeRect(header.caption),header.title.toRawUTF8(),desktop::sequence::Font::timingBold,12,
            0xff000000,desktop::sequence::TextAlignment::left,header.fit?header.minimumHorizontalScale:1.0f,header.fit);
    }

    void paintNativeTimingHeaders(desktop::sequence::Painter& painter,const dm::SegmentView& view,
                                  int top,int bottom) const {
        painter.clip(nativeRect(IntRect{0,top,headerWidth(),bottom-top}),[&]{
            for(const auto& track:view.tracks){
                const auto type=track.classId;
                if(type==tempoTrackClass||type==dm::meterTrackClass||type==dm::bandTrackClass)
                    paintNativeTimingHeader(painter,timingHeader(track,rowY(track.index,type),rowHeight(type)-1));
                else if(const auto strip=std::ranges::find(timedStrips,type,&TimedStrip::type);strip!=std::end(timedStrips))
                    paintNativeTimingHeader(painter,timedStripHeader(*strip,track,view,rowY(track.index,type),rowHeight(type)-1));
            }
        });
    }

    juce::String patternLaneTitle(const PatternLane& lane,std::uint32_t groups) const {
        auto label=groupLabel(groups)+": ";
        if(lane.part){
            const auto number=juce::String(static_cast<juce::int64>(lane.channel)+1);
            const auto channelName=editor.pchannelName?editor.pchannelName(lane.channel):juce::String{};
            if(lane.linked)label+="L";
            label+=number+" ("+(channelName.isNotEmpty()?channelName:number)+"): ";
        }
        return label+lane.name;
    }

    template<class Snap,class Beat>
    void visitPatternGrid(const dm::StyleMeter& meter,Tick first,Tick last,Snap snap,Beat mark) const {
        const auto beat=static_cast<Tick>(music::clocksPerQuarter)*4/meter.denominator;
        if(beat/static_cast<double>(meter.grids)/ticksPerPixel()>=3){
            const auto beginGrid=dm::nearestStyleGrid(meter,first),endGrid=dm::nearestStyleGrid(meter,last);
            for(auto grid=static_cast<Tick>(beginGrid);grid<=endGrid;++grid){
                const auto at=dm::styleGridTime(meter,static_cast<std::int32_t>(grid));
                snap(gridX(at));
            }
        }
        for(auto at=(first+beat-1)/beat*beat;at<=last;at+=beat)
            mark(gridX(at),at%(beat*meter.beats)==0);
    }

    template<class Draw>
    void visitPatternPreviewNotes(const PatternLane& lane,Tick first,Tick last,
                                  const desktop::PatternRepeats& repeats,Draw draw) const {
        const auto& part=*lane.part;
        const auto& meter=part.meter;
        const auto segmentEnd=repeats.segmentEnd;
        const auto included=[&](const auto& note,Tick start){
            return (lane.visibleVariations==UINT32_MAX||(note.variations&lane.visibleVariations)!=0)
                &&note.duration>0&&start<segmentEnd&&start+note.duration>0;
        };
        int lowest=127,highest=0;
        for(const auto& note:part.notes){
            const auto at=dm::styleGridTime(meter,note.grid)+note.offset;
            if(!included(note,at))continue;
            if(const auto pitch=dm::styleNotePitch(part,note,lane.level,*lane.harmony)){
                lowest=std::min(lowest,static_cast<int>(*pitch));
                highest=std::max(highest,static_cast<int>(*pitch));
            }
        }
        if(highest<lowest)return;
        const auto height=lane.headerHeight();
        for(std::size_t i=0;i<part.notes.size();++i){
            const auto& note=part.notes[i];
            const auto grid=dm::styleGridTime(meter,note.grid);
            const auto at=grid+note.offset;
            if(!included(note,at))continue;
            if(const auto pitch=dm::styleNotePitch(part,note,lane.level,*lane.harmony)){
                const auto colour=desktop::pianoRollNoteInk(lane.roll&&lane.roll->selection().contains(i),lane.noteColours);
                const auto y=lane.y+(highest==lowest?height/2:1+(highest-*pitch)*(height-5)/(highest-lowest));
                const auto occurrence=[&](Tick onset,Tick limit){
                    const auto left=x(onset);
                    draw(sequence::Rect{left,static_cast<float>(y),
                        std::max(1.0f,x(std::min(onset+note.duration,limit))-left),1.0f},colour);
                };
                if(at<=last&&at+note.duration>first)occurrence(at,segmentEnd);
                repeats.visit(grid,at,note.duration,first,last,[&](Tick base,Tick limit){occurrence(base+at,limit);});
            }
        }
    }

    void paintNativePatternGrid(desktop::sequence::Painter& painter,desktop::sequence::Rect graph,
                                const dm::StyleMeter& meter,Tick first,Tick last,int repeat) const {
        const desktop::sequence::Rect repeated[]{ {static_cast<float>(repeat),graph.y,graph.right()-repeat,graph.height} };
        painter.fillDiagonalHatch(repeated,{0,static_cast<float>(-rulerY())},0x00000000,0x34555560,true);
        visitPatternGrid(meter,first,last,
            [&](int x){painter.fill({static_cast<float>(x),graph.y,1,graph.height},timelineGridColour);},
            [&](int x,bool measure){
                const auto width=measure?timelineRuleWidth:1;
                painter.fill({static_cast<float>(x-width/2),graph.y,static_cast<float>(width),graph.height},
                    measure?0xff000000:desktop::timelineBeatColour);
            });
    }

    void paintNativeCompactPatterns(desktop::sequence::Painter& painter,const dm::SegmentView& view,
                                    int top,int bottom) const {
        const auto begin=std::clamp(gridX(0),headerWidth(),getWidth());
        const auto end=std::clamp(gridX(view.length),begin,getWidth());
        const auto first=std::max<Tick>(0,editor.left_);
        const auto last=std::min(time(static_cast<float>(getWidth())),view.length-1);
        visitNativeCompactPatternAreas([&](PatternKey key,const PatternLane& lane,auto area,auto visible){
            const auto selected=activePatternHeader==key&&editor.header_==key.track;
            const auto y=lane.y;
            const auto height=lane.headerHeight();
            const auto header=IntRect{0,y,headerWidth()-1,height-1};
            const auto caption=IntRect{trackSelectorWidth+4,y,
                trackHeaderRight()-trackSelectorWidth-4,stripCaptionHeight};
            painter.clip(nativeRect(header.withY(std::max(y,top)).withBottom(std::min(y+height-1,bottom))),[&]{
                paintNativeTimingHeader(painter,{header,caption,patternLaneTitle(lane,lane.groups),selected});
            });
            painter.clip(nativeRect(visible),[&]{
                painter.fill(nativeRect(area),0xffffffff);
                if(lane.part){
                    const auto& meter=lane.part->meter;
                    const desktop::PatternRepeats repeats{lane.patternLength,dm::stylePatternLength(meter,lane.part->measures),
                        view.length};
                    const auto graph=nativeRect(area.withLeft(begin).withRight(end).withTrimmedBottom(1));
                    painter.clip(graph,[&]{
                        painter.verticalGradient(graph,selected?0xffffffc0:0xffc0c0c0,0xffffffff);
                        const auto repeat=std::clamp(gridX(std::min(repeats.patternLength,repeats.partLength)),begin,end);
                        paintNativePatternGrid(painter,graph,meter,first,last,repeat);
                        visitPatternPreviewNotes(lane,first,last,repeats,[&](auto rectangle,auto colour){
                            painter.fill(nativeRect(rectangle),colour,true);
                        });
                    });
                }
                visitTrackRules(top,bottom,end,[&](auto rule){painter.fill(nativeRect(rule),0xff000000);});
                painter.fill(nativeRect(IntRect{headerWidth(),top,getWidth()-headerWidth(),timelineRuleWidth-1}),0xff000000);
            });
        });
    }

    void paintNativeExpandedPatternEvents(desktop::sequence::Painter& painter,const dm::SegmentView& view,
                                          int top,int bottom) const {
        using desktop::sequence::Font;
        const auto begin=std::clamp(gridX(0),headerWidth(),getWidth());
        const auto end=std::clamp(gridX(view.length),begin,getWidth());
        const auto first=std::max<Tick>(0,editor.left_);
        const auto last=std::min(time(static_cast<float>(getWidth())),view.length-1);
        visitNativeExpandedPatternEventAreas([&](PatternKey key,const PatternLane& lane,auto area,auto visible){
            painter.clip(nativeRect(visible),[&]{
                constexpr auto black=0xff000000u;
                const auto& meter=lane.part->meter;
                const desktop::PatternRepeats repeats{lane.patternLength,dm::stylePatternLength(meter,lane.part->measures),view.length};
                const auto switchActive=focusedPatternSwitch()==&lane;
                painter.fill(nativeRect(area),0xffc0c0c0);
                painter.fill(nativeRect(area.withLeft(end)),0xffffffff);
                const auto row=[&](int y,int height,bool active){
                    paintNativeStripHeader(painter,nativeRect(IntRect{0,y,headerWidth()-1,height}),active);
                    painter.verticalGradient(nativeRect(IntRect{begin,y,end-begin,height}),
                        active?0xffffffc0:0xffc0c0c0,0xffffffff);
                };
                const auto switchTop=lane.switchTop();
                row(switchTop,PatternLane::switchHeight-1,switchActive);
                const auto switchLabel=nativeRect(IntRect{trackHeaderLeft+2,switchTop,
                    trackHeaderRight()-trackHeaderLeft-2,stripCaptionHeight});
                painter.text(switchLabel,TRANS("Var Switch Point").toRawUTF8(),
                    Font::timingBold,12,black,desktop::sequence::TextAlignment::left,.9f);
                if(lane.ccOpen()){
                    auto y=lane.ccTop();
                    for(const auto controller:lane.controllers){
                        const auto height=lane.controllerHeight(controller);
                        const auto active=patternCC&&patternCC->key==key&&patternCC->controller==controller;
                        row(y,height-1,active);
                        const auto caption=nativeRect(IntRect{trackHeaderLeft+2,y,
                            trackHeaderRight()-trackHeaderLeft-3,stripCaptionHeight});
                        painter.text(caption,("CC: "+patternControllerName(controller)).toRawUTF8(),Font::timingBold,12,black);
                        y+=height;
                    }
                }
                const auto grid=nativeRect(IntRect{begin,switchTop,end-begin,
                    PatternLane::switchHeight+(lane.ccOpen()?lane.ccAreaHeight():0)-1});
                painter.clip(grid,[&]{
                    const auto repeat=std::clamp(gridX(std::min(repeats.patternLength,repeats.partLength)),begin,end);
                    paintNativePatternGrid(painter,grid,meter,first,last,repeat);
                    paintNativePatternSwitches(painter,key,lane,end,first,last,repeats);
                    if(lane.ccOpen())paintNativePatternCurves(painter,key,lane,first,last,repeats);
                });
                if(!lane.ccOpen()){
                    const auto y=lane.ccTop();
                    row(y,ccSummaryHeight-1,false);
                    const auto caption=nativeRect(IntRect{trackHeaderLeft+2,y,
                        trackHeaderRight()-trackHeaderLeft-4,stripCaptionHeight});
                    painter.text(caption,"CC",Font::timingBold,12,black);
                    const auto summary=nativeRect(IntRect{headerWidth()+2,y,
                        std::max(0,lane.ccToggle.getBounds().x-headerWidth()-2),stripCaptionHeight}.reduced(5,1));
                    painter.text(summary,lane.ccSummary.toRawUTF8(),Font::caption,10,black);
                }
                visitTrackRules(top,bottom,end,[&](auto rule){painter.fill(nativeRect(rule),black);});
            });
        });
    }

    void paintNativeExpandedPatternFrames(desktop::sequence::Painter& painter,const dm::SegmentView& view,
                                          int top,int bottom) const {
        const auto begin=std::clamp(gridX(0),headerWidth(),getWidth());
        const auto end=std::clamp(gridX(view.length),begin,getWidth());
        visitNativeExpandedPatternFrameAreas([&](PatternKey key,const PatternLane& lane,auto area,auto visible){
            painter.clip(nativeRect(visible),[&]{
                const auto y=lane.y;
                const auto active=isPatternRollActive(key);
                const auto selected=activePatternHeader==key&&editor.header_==key.track;
                painter.fill(nativeRect(area),0xffc0c0c0);
                const auto header=IntRect{0,y,headerWidth()-1,expandedPianoHeaderHeight-1};
                const auto caption=IntRect{trackSelectorWidth+4,y,
                    trackHeaderRight()-trackSelectorWidth-pitchRail-4,stripCaptionHeight};
                paintNativeTimingHeader(painter,{header,caption,patternLaneTitle(lane,lane.groups),selected||active});
                const auto palette=area.withLeft(headerWidth()).withHeight(lane.headerHeight());
                painter.fill(nativeRect(palette),0xffffffff);
                painter.verticalGradient(nativeRect(palette.withLeft(begin).withRight(end)),
                    active?0xffffffc0:0xffc0c0c0,0xffffffff);
                painter.fill(nativeRect(area.withLeft(end).withTop(palette.getBottom())),0xffffffff);
                visitTrackRules(top,bottom,end,[&](auto rule){painter.fill(nativeRect(rule),0xff000000);});
                painter.fill(nativeRect(IntRect{headerWidth(),top,getWidth()-headerWidth(),timelineRuleWidth-1}),0xff000000);
            });
        });
    }

    void paintNativePatternControls(desktop::sequence::Painter& painter) const {
        for(const auto& [key,lane]:patternLanes){
            const auto& toggle=lane->toggle;
            const auto face=nativeRect(toggle.getBounds());
            if(toggle.isVisible()&&!face.intersect(painter.dirty()).empty())
                painter.clip(face,[&]{toggle.paintNativeFace(painter,face);});
            if(!lane->expanded||lane->expandedClip.isEmpty())continue;
            const auto childClip=lane->expandedClip;
            const auto control=[&](const auto& button){
                if(!button.isVisible())return;
                const auto local=button.getBounds();
                painter.clip(nativeRect(local.getIntersection(childClip)),[&]{button.paintNativeFace(painter,nativeRect(local));});
            };
            control(lane->ccToggle);
            for(const auto& button:lane->extraCCToggles)control(*button);
            control(lane->all);
            for(const auto& button:lane->variations)control(button);
            control(lane->controls.instrument);
            control(lane->controls.bandActions);
            control(lane->controls.zoomIn);
            control(lane->controls.zoomOut);
            const auto& choices=lane->variationChoices;
            if(choices.isVisible()){
                const auto local=choices.getBounds();
                const auto face=nativeRect(local);
                painter.clip(nativeRect(local.getIntersection(childClip)),[&]{
                    const auto down=choices.inputPressed();
                    desktop::paintClassicButtonFace(painter,face,{{},15,choices.isEnabled(),false,down});
                    const auto shift=down?1.0f:0.0f;
                    painter.text({face.x+shift,face.y+shift,face.width,face.height},"♫?",
                        desktop::sequence::Font::caption,15,0xff19197c,desktop::sequence::TextAlignment::centre);
                    if(choices.inputFocused())
                        paintNativeFocusDots(painter,{face.x+4,face.y+3,face.width-8,face.height-6},0xff19197c);
                });
            }
        }
    }

    template<class Draw>
    void visitPatternSwitchPoints(PatternKey key,const PatternLane& lane,Tick first,Tick last,
                                  const desktop::PatternRepeats& repeats,Draw draw) const {
        const auto* focus=focusedPatternSwitch();
        const bool samePart=focus&&(key==patternSwitch->key||showsSamePatternPart(key,lane,patternSwitch->key,*focus));
        const auto size=(PatternLane::switchHeight-2)/2;
        for(const auto& point:lane.part->switchPoints){
            const auto at=dm::styleGridTime(lane.part->meter,point.grid);
            const auto width=patternSwitchWidth(lane,point.grid);
            const auto placement=[&](int column,std::uint32_t bits,std::uint32_t chords,int top,std::uint32_t colour,std::uint32_t selected){
                const auto visible=bits&lane.visibleVariations;
                if(!visible)return;
                const IntRect box(column,top,width,size);
                const bool active=samePart&&(visible&patternSwitchMask(point.grid));
                draw(box,active?selected:colour,std::popcount(bits)>1,(visible&chords)!=0);
            };
            const auto drawPoint=[&](Tick time){
                const auto column=gridX(time);
                placement(column,point.enter,point.enterChord,lane.switchTop()+1,0xff009c00,0xff006b00);
                placement(column,point.exit,point.exitChord,lane.switchTop()+1+size,0xffeb1818,0xffa71919);
            };
            if(at>=editor.left_&&at<=last)drawPoint(at);
            repeats.visit(at,at,0,first,last,[&](Tick base,Tick){drawPoint(base+at);});
        }
    }
    void paintNativePatternSwitches(desktop::sequence::Painter& painter,PatternKey key,const PatternLane& lane,
                                    int end,Tick first,Tick last,const desktop::PatternRepeats& repeats) const {
        const auto track=nativeRect(IntRect{headerWidth(),lane.switchTop(),end-headerWidth(),PatternLane::switchHeight-1});
        painter.clip(track,[&]{
            visitPatternSwitchPoints(key,lane,first,last,repeats,[&](auto area,std::uint32_t colour,bool striped,bool chord){
                using desktop::sequence::Point;
                const auto box=nativeRect(area);
                painter.fill(box,colour);
                if(striped)painter.clip(box,[&]{
                    for(auto x=box.x-box.height;x<box.right();x+=5){
                        const sequence::Point stripe[]{ {x,box.bottom()}, {x+box.height,box.y} };
                        painter.stroke(stripe,1,0xb3ffffff);
                    }
                });
                if(chord){
                    constexpr auto outline=0xff302f35u;
                    painter.fill({box.x,box.y,1,box.height},outline);
                    painter.fill({box.right()-1,box.y,1,box.height},outline);
                    painter.fill({box.x,box.bottom()-1,box.width,1},outline);
                }
            });
        });
    }
    template<class Draw>
    void visitPatternCurves(PatternKey key,const PatternLane& lane,music::Controller controller,
                            Tick first,Tick last,const desktop::PatternRepeats& repeats,Draw draw) const {
        const auto* focused=focusedPatternCC();
        const auto selected=focused&&(key==patternCC->key||showsSamePatternPart(key,lane,patternCC->key,*focused))?
            patternCC->curve:std::nullopt;
        for(std::size_t index=0;index<lane.part->curves.size();++index){
            const auto& item=lane.part->curves[index];
            const auto& curve=item.curve;
            if(curve.controller!=controller||(item.variations&lane.visibleVariations)==0||curve.duration<0)continue;
            const bool picked=selected==index,supported=music::supportedCurve(curve);
            if(curve.time<=last&&curve.time+curve.duration>=first)draw(curve,picked,supported,false);
            repeats.visit(curve.time-curve.offset,curve.time,curve.duration,first,last,[&](Tick base,Tick){
                auto occurrence=curve;
                occurrence.time+=base;
                draw(occurrence,picked,supported,false);
            });
        }
        if(focused==&lane&&gesture==Gesture::drawPatternCurve&&previewCurve&&previewCurve->controller==controller)
            draw(*previewCurve,true,true,true);
    }
    template<class Draw>
    void visitPatternInstantCurve(const music::Curve& curve,int top,int height,Draw draw) const {
        const auto base=juce::roundToInt(curveY(top,curve.controller,0,height));
        const auto value=juce::roundToInt(curveY(top,curve.controller,curve.shape==1?curve.end:curve.start,height));
        const auto column=gridX(curve.time);
        const auto extent=std::abs(base-value);
        const auto cap=std::clamp(extent,1,4);
        const auto towardsValue=value<base?-1:1;
        // Match the reference step display at widths below one pixel.
        for(int offset=3;offset<extent-cap;offset+=6){
            const auto count=std::min(3,extent-cap-offset);
            const auto from=base+towardsValue*offset;
            const auto to=from+towardsValue*count;
            draw(IntRect{column,std::min(from,to),1,count},false);
        }
        draw(IntRect{column,value<base?value:value-cap+1,1,cap},true);
    }
    void paintNativePatternCurves(desktop::sequence::Painter& painter,PatternKey key,const PatternLane& lane,
                                  Tick first,Tick last,const desktop::PatternRepeats& repeats) const {
        auto top=lane.ccTop();
        for(const auto controller:lane.controllers){
            const auto height=lane.controllerHeight(controller);
            const auto clip=nativeRect(IntRect{headerWidth(),top,getWidth()-headerWidth(),height-1});
            painter.clip(clip,[&]{
                const auto origin=rulerY();
                const auto baseline=curveY(top,controller,0,height);
                if(controller.type==3)
                    painter.fill({clip.x,static_cast<float>(juce::roundToInt(baseline)-origin),clip.width,1},0xff000000);
                visitPatternCurves(key,lane,controller,first,last,repeats,[&](const auto& curve,bool picked,bool supported,bool preview){
                    const auto dirty=painter.dirty();
                    if(x(curve.time+curve.duration)<dirty.x-3||x(curve.time)>dirty.right()+3)return;
                    const auto ink=!supported?0xff808080u:picked?0xffff0000u:eventColour;
                    if(!picked&&curve.duration<=ticksPerPixel()){
                        visitPatternInstantCurve(curve,top,height,[&](auto bounds,bool cap){
                            painter.fill(nativeRect(bounds),cap?0xff44454b:ink);
                        });
                        return;
                    }
                    desktop::sequence::ControllerCurve drawing;
                    drawing.baseline=baseline-origin;
                    drawing.colour=ink;
                    drawing.selected=picked;
                    drawing.outlineFollowsBaseline=picked&&controller.type!=4;
                    drawing.preview=preview;
                    visitCurveEdge(top,height,curve,[&](float x,float y){drawing.edge.push_back({x,y-origin});});
                    desktop::sequence::paintControllerCurve(painter,drawing);
                });
            });
            top+=height;
        }
    }
    TimingHeader timedStripHeader(const TimedStrip& strip,const dm::TrackInfo& track,
                                  const dm::SegmentView& view,int y,int height) const {
        const bool patternChord=strip.kind==Selection::chord&&hasPatternForChord(view,track.groups);
        const bool activeEvent=editor.kind_==strip.kind&&editor.event_&&editor.event_->first==track.index;
        const bool composedSignpost=strip.kind==Selection::signpost&&editor.kind_==Selection::segment&&
            editor.composedSignpostTrack_==track.index;
        const bool active=editor.header_==track.index||activeEvent||composedSignpost;
        const auto prefix=patternChord?(editor.chordFunctionality_.contains(track.index)?": (F) ":": (M) "):": ";
        auto title=groupLabel(track.groups)+prefix+TRANS(strip.name);
        const bool chordName=strip.kind==Selection::chord&&!patternChord;
        if(chordName){
            const auto chord=std::ranges::find(view.chords,track.index,&dm::ChordTrack::index);
            if(chord!=view.chords.end())title=title+" (Key of "+chordPitchName(chord->key.root,editor.chordFlats_)+")";
        }
        const bool trigger=strip.kind==Selection::segmentRef;
        const auto inset=trigger?5:strip.kind==Selection::signpost?26:8;
        const auto caption=chordName?IntRect{trackHeaderLeft+2,y,trackHeaderRight()-trackHeaderLeft-3,stripCaptionHeight}:
            IntRect{trackSelectorWidth+4,y,headerWidth()-trackSelectorWidth-inset,stripCaptionHeight};
        bool auditionOnly=false;
        try{auditionOnly=(dm::trackProducerFlags(editor.document->root(),track.index)&dm::trackAuditionOnly)!=0;}
        catch(const std::exception&){}
        return {{0,y,headerWidth()-1,height},caption,std::move(title),active,!chordName&&!trigger,auditionOnly};
    }
    struct BandCell {
        const dm::BandEvent* label=nullptr;
        unsigned count=0;
    };
    template<class Paint>
    void visitBandCells(const dm::SegmentView& view,std::size_t track,const music::MeterMap& meter,
                        bool selected,int y,int stripEnd,Paint paint) const {
        const auto current=selected?editor.selectedBand():std::nullopt;
        std::map<Tick,BandCell> cells;
        for(const auto& band:view.bands)if(band.address.track==track){
            const auto begin=meter.boundaryAtOrBefore(band.logical,music::Pulse::beat);
            auto& cell=cells[begin];
            if(!cell.label||cell.label->address!=current)cell.label=&band;
            ++cell.count;
        }
        if(selected)cells.try_emplace(bandCellStart);
        const auto leadingBeat=meter.boundaryAtOrBefore(editor.left_,music::Pulse::beat);
        const auto leading=cells.lower_bound(leadingBeat);
        // At the segment start, show a pickup Band in the first visible beat.
        const auto pickup=editor.left_==0&&leading!=cells.begin()?std::prev(leading):cells.end();
        for(auto it=cells.begin();it!=cells.end();++it){
            const auto& [tick,cell]=*it;
            const auto at=it==pickup?editor.left_:tick;
            const auto left=captionX(at),right=captionX(meter.boundaryAtOrAfter(tick+1,music::Pulse::beat));
            const IntRect area(left,y+1,std::max(1,right-left),bandTrackHeight-2);
            const auto next=std::next(it);
            const auto labelLimit=next==cells.end()?stripEnd:std::min(stripEnd,captionX(next->first));
            paint(at,cell,area,labelLimit,selected&&tick==bandCellStart);
        }
    }
    static std::string bandCellName(const BandCell& cell) {
        return cell.label->band.name+(cell.count>1?" ["+std::to_string(cell.count)+"]":"");
    }
    static std::string styleCaption(const dm::TimedStyleReference& ref) {
        const auto& name=ref.source.name.empty()?ref.source.filename:ref.source.name;
        return !ref.source.assigned()?"Empty":name.empty()?"Style":name;
    }
    struct TriggerCaptionChoice {std::size_t index;bool stacked=false;};
    template<class IsSelected>
    std::map<Tick,TriggerCaptionChoice> triggerCaptions(const dm::SegmentTriggerTrack& track,
        const music::MeterMap& meter,Tick last,Tick length,IsSelected isSelected) const {
        std::map<Tick,TriggerCaptionChoice> captions;
        for(std::size_t i=0;i<track.events.size();++i){
            const auto& event=track.events[i];
            const auto at=meter.boundaryAtOrBefore(event.logical,music::Pulse::beat);
            if(at>last||at>=length)continue;
            const auto [entry,inserted]=captions.try_emplace(at,TriggerCaptionChoice{i});
            if(!inserted){
                entry->second.stacked=true;
                const auto front=editor.segmentTriggerFront(track.index,at);
                const auto previous=entry->second.index;
                if(!isSelected(previous)&&(isSelected(i)||front==i||(!front&&event.time<track.events[previous].time)))
                    entry->second.index=i;
            }
        }
        return captions;
    }
    struct ScriptCaptionChoice {std::size_t index;Tick time;bool stacked=false;};
    template<class Chosen>
    std::map<std::pair<Tick,std::size_t>,ScriptCaptionChoice> scriptCaptions(const dm::ScriptTrack& track,
        const music::MeterMap& meter,Tick length,Chosen chosen) const {
        std::map<std::pair<Tick,std::size_t>,ScriptCaptionChoice> captions;
        for(std::size_t i=0;i<track.events.size();++i){
            const auto time=track.events[i].time;
            const auto beat=track.referenceTime?time:dm::scriptStartBeat(meter,time,length);
            const auto [entry,inserted]=captions.try_emplace({beat,track.referenceTime?i:0},
                ScriptCaptionChoice{i,std::max(beat,time)});
            if(!inserted){
                auto& displayed=entry->second;
                displayed.stacked=true;
                displayed.time=beat;
                const auto front=editor.scriptRoutineFront(track.index,beat);
                const bool preferred=front?*front==i:time<track.events[displayed.index].time;
                if(chosen(i)!=chosen(displayed.index)?chosen(i):preferred)
                    displayed.index=i;
            }
        }
        return captions;
    }
    static std::string scriptCaptionLabel(const dm::ScriptTrackEvent& event) {
        return !event.issue.empty()?"Invalid routine":event.routine.empty()?"<None>":event.routine;
    }
    void nativeMeasureSelection(desktop::sequence::TimingRow& row,IntRect box,
                                const music::MeterMap& meter,Tick begin,std::uint32_t colour) const {
        row.selectedCell=nativeRect(box);
        row.selectionTop=colour;
        visitBeatLines(meter,std::max(begin,editor.left_),begin+meter.measureLength(begin)-1,
            [&](int px,const auto& pos){
                row.selectedBeats.push_back({static_cast<float>(px),pos.beat==1&&pos.tick==0,true});
            });
    }
    void nativeChordCaptions(desktop::sequence::TimingRow& row,const dm::TrackInfo& info,int y,
                             const music::MeterMap& meter,const dm::SegmentView& view) const {
        const auto track=std::ranges::find(view.chords,info.index,&dm::ChordTrack::index);
        if(track==view.chords.end())return;
        const auto beginX=static_cast<int>(row.grid.x),endX=static_cast<int>(row.grid.right());
        const auto height=rowHeight(info.classId)-2;
        const bool patternChord=hasPatternForChord(view,info.groups);
        row.selectionTop=0xff000000;
        if(!patternChord&&editor.kind_==Selection::chord&&editor.event_==std::pair(info.index,SIZE_MAX)){
            const auto [begin,end]=timingCell(meter,editor.cursor,music::Pulse::beat);
            const auto left=std::max(beginX,gridX(begin)),right=std::min(endX,gridX(end));
            row.selectedCell=nativeRect(IntRect{left,y+1,std::max(0,right-left),height});
        }
        Tick previous=std::numeric_limits<Tick>::min(),next=view.length;
        for(std::size_t i=0;i<track->events.size();++i){
            const auto& chord=track->events[i];
            const bool selected=editor.kind_==Selection::chord&&editor.event_==std::pair(info.index,i);
            const bool rangeSelected=insideStripRange(info.index,chord.time);
            const auto at=chord.time-meter.position(chord.time).tick;
            const auto left=patternChord&&at>=editor.left_?static_cast<int>(x(at)):captionX(at);
            const IntRect box{left,y+1,beatWidth(at,meter),height};
            auto text=stripCaptionBounds(box.reduced(1,0),y);
            if(!selected&&!rangeSelected){
                const auto labelLimit=i+1<track->events.size()
                    ?std::min(endX,captionX(meter.boundaryAtOrBefore(track->events[i+1].time,music::Pulse::beat)))
                    :endX;
                text.setWidth(std::max(0,labelLimit-text.getX()));
            }
            if(selected){
                row.selectedCell=nativeRect(box);
                row.selectionTop=patternChord?0xff0a0a47:0xff000000;
            }
            using desktop::sequence::Font;
            desktop::sequence::TimingLabel label{nativeRect(text),chordCaption(chord).toStdString(),
                selected||rangeSelected?0xffffffffu:0xff000000u,Font::timingBold,
                selected||rangeSelected?(patternChord?0.52f:0.35f):1.0f};
            if(at>=editor.left_)next=std::min(next,at);
            else if(at>=previous){previous=at;row.previous=label;}
            row.labels.push_back(std::move(label));
        }
        setNativeScrollCaption(row,meter,music::Pulse::beat,next,y);
    }
    void nativeSignpostCaptions(desktop::sequence::TimingRow& row,std::size_t index,int y,
                                const music::MeterMap& meter,const dm::SegmentView& view) const {
        const auto track=std::ranges::find(view.signposts,index,&dm::SignpostTrack::index);
        if(track==view.signposts.end())return;
        Tick previous=std::numeric_limits<Tick>::min(),next=view.length;
        for(std::size_t i=0;i<track->events.size();++i){
            const auto& sign=track->events[i];
            const bool selected=editor.kind_==Selection::signpost&&editor.event_==std::pair(index,i);
            const auto left=captionX(sign.time),right=captionX(sign.time+meter.measureLength(sign.time));
            const IntRect box{left,y+1,std::max(0,right-left),eventTrackHeight-2};
            if(selected)nativeMeasureSelection(row,box,meter,sign.time,0xff0a0a47);
            const auto groups=dm::signpostGroups(sign.chords);
            desktop::sequence::TimingLabel label{nativeRect(stripCaptionBounds(box.withTrimmedLeft(1),y)),
                sign.chords&dm::signpostCadence?"^"+groups:groups,selected?0xffffffffu:0xff000000u};
            if(sign.time>=editor.left_)next=std::min(next,sign.time);
            else if(sign.time>=previous){previous=sign.time;row.previous=label;}
            row.labels.push_back(std::move(label));
        }
        setNativeScrollCaption(row,meter,music::Pulse::measure,next,y);
    }
    void setNativeScrollCaption(desktop::sequence::TimingRow& row,const music::MeterMap& meter,
                                music::Pulse pulse,Tick next,int y) const {
        const auto first=meter.boundaryAtOrAfter(std::max<Tick>(0,editor.left_),pulse);
        if(row.previous&&first<next){
            const auto left=gridX(first)+1;
            row.inherited=desktop::sequence::TimingLabel{nativeRect(IntRect{left,y,
                std::max(0,gridX(next)-left),stripCaptionHeight}),row.previous->text,timingContextColour,
                row.previous->font,1,row.previous->size};
        }
    }
    desktop::sequence::TimingRow nativeTriggerRow(const dm::TrackInfo& info,IntRect area,
        IntRect clip,const dm::SegmentView& view) const {
        using desktop::sequence::Font;
        auto row=nativeTimingBackground(info,area,clip,view.length,music::MeterMap(view.meters));
        const auto track=std::ranges::find(view.triggers,info.index,&dm::SegmentTriggerTrack::index);
        const bool active=editor.kind_==Selection::segmentRef&&editor.event_&&editor.event_->first==info.index;
        row.focused=editor.header_==info.index||active;
        if(track==view.triggers.end())return row;
        const auto meter=dm::trackMeter(view,info.index);
        const auto y=area.getY();
        const auto firstX=static_cast<int>(row.grid.x),endX=static_cast<int>(row.grid.right());
        const auto highlight=editor.segmentTriggerCell_?editor.segmentTriggerCell_->highlight:TriggerCellHighlight::measure;
        if(active&&!editor.header_&&!editor.selectedSegmentRef()&&highlight!=TriggerCellHighlight::none){
            const bool beat=highlight==TriggerCellHighlight::beat;
            const auto [begin,end]=timingCell(meter,beat?editor.segmentTriggerCell_->position:editor.cursor,
                beat?music::Pulse::beat:music::Pulse::measure);
            const auto left=std::max(firstX,gridX(begin)),right=std::min(endX,gridX(end));
            row.selectedCell=nativeRect(IntRect{left,y+1,std::max(0,right-left),eventTrackHeight-2});
            row.selectionTop=row.selectionBottom=beat?0xff000018:0xff000000;
            row.invertTriggerCaption=beat;
        }
        if(!track->issue.empty()){
            row.labelClip=nativeRect(area);
            row.labels.push_back({nativeRect(area.withTrimmedLeft(4).withHeight(stripCaptionHeight)),
                track->issue,0xff6b3434,Font::caption});
            return row;
        }
        const auto selected=active?editor.event_->second:SIZE_MAX;
        const auto header=active&&editor.header_==info.index?editor.segmentTriggerHeaderCaption_:std::nullopt;
        const auto chosen=[&](std::size_t index){
            return index==selected||(active&&std::ranges::binary_search(editor.selectedSegmentTriggers_,index))||
                (header&&*header==std::pair(info.index,index));
        };
        const auto last=time(static_cast<float>(area.getRight()));
        const auto captions=triggerCaptions(*track,meter,last,view.length,chosen);
        Tick nextVisible=view.length;
        for(auto it=captions.begin();it!=captions.end();++it){
            const auto [at,entry]=*it;
            const auto& event=track->events[entry.index];
            const auto left=captionX(at);
            const auto next=std::next(it);
            const auto limit=next==captions.end()?endX:std::min(endX,captionX(next->first));
            const auto pulse=event.reference||entry.stacked?music::Pulse::beat:music::Pulse::measure;
            const auto pulseEnd=captionX(std::min(view.length,meter.boundaryAtOrAfter(at+1,pulse)));
            const IntRect beat{left,y+1,std::max(0,pulseEnd-left),eventTrackHeight-2};
            const auto invalid=!event.issue.empty();
            std::string label=invalid?"Invalid reference":triggerCaption(event).toStdString();
            const auto font=entry.stacked?Font::timingItalic:Font::timingBold;
            const auto size=entry.stacked?13.0f:12.0f;
            if(at>=editor.left_)nextVisible=std::min(nextVisible,at);
            else row.previous=desktop::sequence::TimingLabel{nativeRect(IntRect{left,y,
                std::max(0,limit-left),stripCaptionHeight}),label,0xff000000,font,1,size};
            if(limit<=firstX||left>=endX)continue;
            desktop::sequence::TriggerCaption caption{nativeRect(beat),static_cast<float>(limit),std::move(label),
                chosen(entry.index),entry.stacked,invalid,{}};
            if(caption.selected&&caption.stacked&&!invalid){
                const auto stop=std::min(last,time(static_cast<float>(limit-1)));
                visitBeatLines(meter,nextBeat(meter,at),stop,
                    [&](int px,const auto&){caption.beatEnds.push_back(static_cast<float>(px));});
            }
            row.triggers.push_back(std::move(caption));
        }
        setNativeScrollCaption(row,meter,music::Pulse::beat,nextVisible,y);
        return row;
    }
    desktop::sequence::TimingRow nativeScriptRow(const dm::TrackInfo& info,IntRect area,
        IntRect clip,const dm::SegmentView& view) const {
        using desktop::sequence::Font;
        using desktop::sequence::TimingLabel;
        auto row=nativeTimingBackground(info,area,clip,view.length,music::MeterMap(view.meters));
        const auto track=std::ranges::find(view.scripts,info.index,&dm::ScriptTrack::index);
        const bool activeTrack=editor.kind_==Selection::scriptCall&&editor.event_&&editor.event_->first==info.index;
        row.focused=editor.header_==info.index||activeTrack;
        if(track==view.scripts.end())return row;
        const auto y=area.getY();
        if(!track->issue.empty()){
            row.labelClip=nativeRect(area);
            row.labels.push_back({nativeRect(area.withTrimmedLeft(4).withHeight(stripCaptionHeight)),
                track->issue,0xff6b3434});
            return row;
        }
        const auto meter=dm::trackMeter(view,info.index);
        const auto firstX=static_cast<int>(row.grid.x),endX=static_cast<int>(row.grid.right());
        const auto last=time(static_cast<float>(area.getRight()));
        const bool active=activeTrack&&!editor.header_;
        const auto* group=active?editor.selectedScriptRoutineGroup():nullptr;
        const bool all=group&&group->wholeRow&&group->toggledBeats.empty();
        const auto selected=active?editor.event_->second:SIZE_MAX;
        const auto chosen=[&](std::size_t index){
            return all||index==selected||(group&&std::ranges::binary_search(group->events,index));
        };
        const auto height=area.getHeight()-2;
        const auto highlightBeat=[&](Tick at){
            const auto [begin,end]=timingCell(meter,at,music::Pulse::beat);
            const auto left=std::max(firstX,gridX(begin)),right=std::min(endX,gridX(end));
            if(right>left)
                row.selectedScriptBeats.push_back(nativeRect(IntRect{left,y+1,right-left,height}));
            return right;
        };
        if(all){
            row.selectedCell=nativeRect(IntRect{firstX,y+1,endX-firstX,height});
            row.selectionTop=0xff000034;
            for(auto beat:row.beats)if(beat.x>firstX&&beat.x<endX){
                beat.selected=true;
                row.selectedBeats.push_back(beat);
            }
        }else if(group&&(group->wholeRow||group->range||!group->toggledBeats.empty())){
            for(auto at=meter.boundaryAtOrBefore(editor.left_,music::Pulse::beat);
                at<=last&&at<view.length;at=nextBeat(meter,at)){
                const bool inRange=group->wholeRow||(group->range&&at>=group->range->first&&at<group->range->second);
                if(inRange!=std::ranges::binary_search(group->toggledBeats,at))highlightBeat(at);
            }
        }else if(const auto at=editor.scriptEditTime();
            active&&!group&&selected==SIZE_MAX&&!track->referenceTime&&at>=0&&at<view.length)
            highlightBeat(at);
        const auto captions=scriptCaptions(*track,meter,view.length,chosen);
        auto first=captions.begin();
        if(track->referenceTime){
            first=captions.lower_bound({editor.left_,0});
            const auto end=first==captions.end()?endX:std::min(endX,static_cast<int>(x(first->second.time)));
            if(first!=captions.begin()&&end>firstX+44){
                const auto& preceding=std::prev(first)->second;
                row.labels.push_back({nativeRect(IntRect{firstX+10,y,end-firstX-12,stripCaptionHeight}),
                    scriptCaptionLabel(track->events[preceding.index]),timingContextColour,
                    preceding.stacked?Font::timingItalic:Font::timingBold});
            }
        }
        Tick previous=std::numeric_limits<Tick>::min(),nextVisible=view.length;
        for(auto it=first;it!=captions.end();++it){
            const auto [index,at,stacked]=it->second;
            const bool selectedCaption=chosen(index);
            const auto left=track->referenceTime?static_cast<int>(x(at)):captionX(at);
            const auto next=std::next(it);
            const auto right=next==captions.end()?endX:track->referenceTime?
                static_cast<int>(x(next->second.time)):captionX(next->second.time);
            auto limit=std::min(right,endX);
            if(selectedCaption&&!all)limit=std::min(limit,highlightBeat(at));
            std::string label=scriptCaptionLabel(track->events[index]);
            if(!track->referenceTime){
                if(at>=editor.left_)nextVisible=std::min(nextVisible,at);
                else if(at>=previous){
                    previous=at;
                    row.previous=TimingLabel{nativeRect(IntRect{left,y,
                        std::max(0,std::min(180,limit-left)),stripCaptionHeight}),label,0xff000000,
                        stacked?Font::timingItalic:Font::timingBold};
                }
            }
            if(limit<=firstX||limit<=left||left>=endX)continue;
            const IntRect beat{left,y+1,timedWidth(Selection::scriptCall,at,meter),height};
            row.scripts.push_back({nativeRect(beat),static_cast<float>(limit),std::move(label),selectedCaption,stacked,
                track->referenceTime||selectedCaption});
        }
        if(!track->referenceTime)setNativeScrollCaption(row,meter,music::Pulse::beat,nextVisible,y);
        return row;
    }
    desktop::sequence::TimingRow nativeStyleRow(const dm::TrackInfo& info,IntRect area,
        IntRect clip,const dm::SegmentView& view) const {
        auto row=nativeTimingBackground(info,area,clip,view.length,music::MeterMap(view.meters));
        const auto meter=dm::trackMeter(view,info.index);
        const bool active=editor.kind_==Selection::styleRef&&editor.event_&&editor.event_->first==info.index;
        row.focused=editor.header_==info.index||active;
        const auto y=area.getY();
        const auto endX=static_cast<int>(row.grid.right());
        std::vector<const dm::TimedStyleReference*> refs;
        for(const auto& ref:editor.styles_)if(ref.track==info.index)refs.push_back(&ref);
        std::ranges::sort(refs,{},[](const auto* ref){return std::pair(ref->time,ref->index);});
        Tick previous=std::numeric_limits<Tick>::min(),next=view.length;
        for(std::size_t i=0;i<refs.size();++i){
            const auto& ref=*refs[i];
            const bool selected=active&&editor.event_->second==ref.index;
            const auto left=captionX(ref.time),right=captionX(ref.time+meter.measureLength(ref.time));
            const IntRect box{left,y+1,std::max(0,right-left),22};
            if(selected){
                row.selectedCell=nativeRect(box);
                row.selectionTop=row.selectionBottom=0xff080820;
            }
            const auto clipRight=selected?box.getRight():i+1<refs.size()?std::min(endX,captionX(refs[i+1]->time)):endX;
            const auto text=stripCaptionBounds(box.reduced(2,0),y);
            desktop::sequence::TimingLabel label{nativeRect(text.withWidth(std::max(0,clipRight-text.getX()))),
                styleCaption(ref),selected?0xffffffffu:0xff000000u};
            if(ref.time>=editor.left_)next=std::min(next,ref.time);
            else if(ref.time>=previous){previous=ref.time;row.previous=label;}
            row.labels.push_back(std::move(label));
        }
        setNativeScrollCaption(row,meter,music::Pulse::measure,next,y);
        if(!editor.styleIssue_.empty()){
            const auto first=std::ranges::find(trackRows,dm::styleTrackClass,&TrackRow::type);
            if(first!=trackRows.end()&&first->index==info.index)
                row.labels.push_back({nativeRect(area.withTrimmedLeft(4).withTrimmedRight(14).withHeight(stripCaptionHeight)),
                    editor.styleIssue_,0xff6b3434});
        }
        return row;
    }
    desktop::sequence::TimingRow nativeHarmonyRow(const dm::TrackInfo& info,IntRect area,
        IntRect clip,const dm::SegmentView& view) const {
        auto row=nativeTimingBackground(info,area,clip,view.length,music::MeterMap(view.meters));
        const auto meter=dm::trackMeter(view,info.index);
        const auto kind=info.classId==dm::chordTrackClass?Selection::chord:
            info.classId==dm::chordMapTrackClass?Selection::chordMapRef:Selection::signpost;
        row.focused=editor.header_==info.index||(editor.kind_==kind&&editor.event_&&editor.event_->first==info.index)||
            (kind==Selection::signpost&&editor.kind_==Selection::segment&&editor.composedSignpostTrack_==info.index);
        const auto y=area.getY();
        if(kind==Selection::chordMapRef){
            const auto firstEnd=gridX(meter.measureLength(0));
            const auto start=std::max(static_cast<int>(row.grid.x),firstEnd);
            const auto end=static_cast<int>(row.grid.right());
            if(end>start)row.hatch=desktop::sequence::TimingHatch{
                nativeRect(IntRect{start,y+1,end-start,22}),static_cast<float>(firstEnd)};
            for(const auto& ref:editor.chordMaps_)if(ref.track==info.index){
                const auto at=meter.measureStart(ref.time);
                const auto left=gridX(at),right=gridX(at+meter.measureLength(at));
                const IntRect box{left,y+1,std::max(1,right-left),22};
                const bool selected=editor.kind_==kind&&editor.event_==std::pair(ref.track,ref.index);
                if(selected)nativeMeasureSelection(row,box,meter,at,0xff080826);
                const auto label=!ref.source.assigned()?"Empty":ref.source.name.empty()?ref.source.filename:ref.source.name;
                row.labels.push_back({nativeRect(stripCaptionBounds(box.withTrimmedLeft(1),y)),
                    label,selected?0xffffffffu:0xff000000u});
            }
            if(!editor.chordMapIssue_.empty())
                row.labels.push_back({nativeRect(area.withTrimmedLeft(4).withHeight(stripCaptionHeight)),
                    editor.chordMapIssue_,0xff6b3434});
        }else{
            row.labelClip=nativeRect(area);
            if(kind==Selection::chord)nativeChordCaptions(row,info,y,meter,view);
            else nativeSignpostCaptions(row,info.index,y,meter,view);
        }
        return row;
    }
    desktop::sequence::TimingRow nativeBandRow(const dm::TrackInfo& track,IntRect area,
        IntRect clip,const dm::SegmentView& view) const {
        using desktop::sequence::TimingLabel;
        auto row=nativeTimingBackground(track,area,clip,view.length,music::MeterMap(view.meters));
        const auto meter=dm::trackMeter(view,track.index);
        const bool selected=editor.kind_==Selection::band&&editor.header_==track.index;
        row.focused=editor.header_==track.index||
            (editor.kind_==Selection::band&&editor.event_&&editor.event_->first==track.index);
        row.selectionTop=0xff000000;
        Tick previous=std::numeric_limits<Tick>::min(),next=view.length;
        visitBandCells(view,track.index,meter,selected,area.getY(),static_cast<int>(row.grid.right()),
            [&](Tick at,const BandCell& cell,IntRect bounds,int labelLimit,bool active){
                if(!cell.label){
                    if(active)row.selectedCell=nativeRect(bounds);
                    return;
                }
                const auto label=stripCaptionBounds(bounds.reduced(2,0),area.getY());
                auto name=bandCellName(cell);
                const auto text=nativeRect(label.withWidth(std::max(0,labelLimit-label.getX())));
                if(at>=editor.left_)next=std::min(next,at);
                else if(at>=previous){
                    previous=at;
                    row.previous=TimingLabel{text,name};
                }
                if(bounds.intersects(clip)||!text.intersect(row.clip).empty())
                    row.bands.push_back({nativeRect(bounds),text,std::move(name),active});
            });
        setNativeScrollCaption(row,meter,music::Pulse::beat,next,area.getY());
        return row;
    }
    template<class Draw>
    void visitTrackRules(int top,int bottom,int segmentEnd,Draw draw) const {
        draw(IntRect{trackHeaderRight(),top,desktop::timelineHeaderRuleWidth,bottom-top});
        draw(IntRect{getWidth()-timelineRuleWidth,top,timelineRuleWidth,bottom-top});
        const auto edge=[&](int y,int left=trackSelectorWidth){
            draw(IntRect{left,y-(y==trackBottom?timelineRuleWidth:timelineRuleWidth/2),
                getWidth()-left,timelineRuleWidth});
        };
        for(std::size_t i=0;i<trackRows.size();++i){
            const auto& row=trackRows[i];
            const auto selector=trackSelectors.lower_bound({row.index,0});
            if(selector!=trackSelectors.end()&&selector->first.first==row.index)
                draw(IntRect{trackSelectorWidth,row.top,timelineRuleWidth,row.height});
            if(row.type!=dm::sequenceTrackClass&&segmentEnd>headerWidth()&&segmentEnd<getWidth())
                draw(IntRect{segmentEnd,row.top,timelineRuleWidth,row.height});
            const bool betweenSequences=row.type==dm::sequenceTrackClass&&i+1<trackRows.size()&&
                trackRows[i+1].type==dm::sequenceTrackClass;
            edge(row.top+row.height,betweenSequences?trackHeaderRight():trackSelectorWidth);
        }
        for(const auto& key:partOrder){
            const auto& row=*parts.at(key);
            edge(row.bottom(),trackHeaderRight());
            if(!row.expanded)continue;
            edge(row.pianoBottom());
            if(row.lanesOpen())for(std::size_t lane=1;lane<row.info.controllers.size();++lane)edge(row.laneTop(lane));
        }
        for(const auto& [key,lane]:patternLanes){
            edge(lane->y+lane->height());
            if(!lane->expanded)continue;
            edge(lane->ccTop(),trackHeaderRight());
            if(lane->ccOpen()){
                auto boundary=lane->ccTop();
                for(std::size_t i=0;i+1<lane->controllers.size();++i){
                    boundary+=lane->laneHeight(i);
                    edge(boundary);
                }
            }
        }
        for(const auto& lane:waveLanes)
            if(lane.y!=rowY(lane.info.address.track,dm::waveTrackClass))edge(lane.y,trackHeaderRight());
        for(const auto& row:paramRows)
            if(row.height()>0&&row.y!=rowY(row.address.track,dm::paramTrackClass))edge(row.y,trackHeaderRight());
    }
    template<class F>void safely(F action){try{action();}catch(const std::exception& e){if(editor.failure)editor.failure(e.what());editor.refreshDocument();}}
    void addControllerLane(PartKey key) {
        const auto found=parts.find(key);
        if(found==parts.end())return;
        const auto& row=*found->second;
        auto complete=[safe=Reference(this),key,keepController=row.lanesOpen()]
            (std::optional<music::Controller> controller){
                if(!safe)return;
                if(controller&&safe->parts.contains(key))safe->safely([&]{
                    safe->editor.commit("Add CC Track",[&](auto& root){
                        dm::addSequenceControllerLane(root,key.first,key.second,*controller);
                    });
                    safe->activate(key);
                    if(auto* row=safe->activePart()){
                        if(!keepController)row->selectController(*controller);
                        safe->editor.controller_=row->selectedController;
                        safe->ccFocus=true;
                        safe->repaint();
                    }
                });
                safe->editor.focusEditor();
            };
        if(ccDialog&&ccDialog->active())return;
        ccDialog=std::make_unique<desktop::SequenceControllerWindow>(row.info.controllers);
        const auto bounds=centredEditorDialog(desktop::SequenceControllerWindow::width,desktop::SequenceControllerWindow::height);
        if(!ccDialog->show(editor.directEditorView(),bounds,complete)){
            ccDialog.reset();
            complete(std::nullopt);
        }
    }
    void armCurve(Part& row) {
        row.armedController=row.selectedController;
        if(!editor.isVertical()&&row.selectedController.type==4&&start.x>=headerWidth()){
            if(const auto lane=row.laneAt(static_cast<int>(start.y));lane&&row.info.controllers[*lane]==row.selectedController)
                editor.cursor=std::clamp<Tick>(time(start.x),0,editor.document->segment().length);
        }
        ccFocus=true;
        editor.focusEditor();
        repaint();
    }
    void ccMenu(Part& row,bool laneOpen,IntPoint screenPosition) {
        const auto key=keyOf(row);
        const auto controller=row.selectedController;
        const EditorClipboard empty;
        const auto& data=laneOpen&&editor.clipboard?editor.clipboard():empty;
        constexpr int addLane=1,draw=2,properties=3,deleteLane=4,convert=5;
        desktop::MenuModel menu;
        const auto item=[&](int id,const char* label,const char* shortcut,bool enabled){
            desktop::MenuModel::Item entry(TRANS(label));
            entry.itemID=id;entry.isEnabled=enabled;entry.shortcutKeyDescription=shortcut;
            menu.addItem(std::move(entry));
        };
        item(editCut,"Cut","Ctrl+X",laneOpen&&editor.canCommand(editCut,data));
        item(editCopy,"Copy","Ctrl+C",laneOpen&&editor.canCommand(editCopy,data));
        editor.addPasteMenu(menu,data,"Ctrl+V");
        item(editSelectAll,"Select All","Ctrl+A",laneOpen);
        menu.addSeparator();
        menu.addItem(addLane,TRANS("Add New CC Track..."));
        menu.addItem(deleteLane,TRANS("Delete CC Track"),laneOpen&&dm::canDeleteEmptySequenceControllerLane(
            editor.document->root(),editor.document->segment(),key.first,key.second,controller));
        menu.addSeparator();
        item(draw,"Draw Curve","⌥↩",laneOpen);
        item(editDelete,"Delete","Del",laneOpen&&editor.canCommand(editDelete,data));
        menu.addItem(convert,TRANS("Convert to Single Curve"),false);
        menu.addSeparator();
        item(properties,"Properties","F11",laneOpen&&bool(editor.requestProperties));
        const auto perform=[safe=Reference(this),key,controller](int id){
            if(!safe||!safe->parts.contains(key))return;
            if(id==addLane)safe->addControllerLane(key);
            else if(id==draw)safe->armCurve(*safe->parts.at(key));
            else if(id==properties&&safe->editor.requestProperties)safe->editor.requestProperties();
            else if(id==deleteLane)safe->safely([&]{
                safe->editor.commit("Delete CC Track",[&](auto& root){
                    dm::deleteEmptySequenceControllerLane(root,key.first,key.second,controller);
                });
            });
            else if(id>=editCut&&safe->editor.invokeCommand)safe->editor.invokeCommand(id);
        };
        openTrackContextMenu(screenPosition, menu, {.standard=true,.minimumWidth=255,.fontHeight=13}, perform,
            "Sequence CC menu", "PRODUCER_SEQUENCE_CC_MENU_SURFACE_FAILURE");
    }
    void selectCC(Part& row,const PointerInput& e) {
        const auto lane=row.laneAt(e.y);
        if(lane&&ccDisclosureBounds(row.laneTop(*lane)).contains(e.getPosition())&&!e.mods.isPopupMenu()){
            toggleCC(row);return;
        }
        const auto hit=lane&&e.x>=headerWidth()?hitCurve(row,*lane,e.position):std::nullopt;
        const auto handle=hit?curveMotionHandle(row.laneTop(*lane),row.laneHeight(*lane),hit->curve,e.position):std::nullopt;
        std::vector<dm::CurveRef> group;
        if(hit&&editor.selection_.curves.size()>1&&selectedContains(editor.selection_.curves,hit->index)&&
           (handle==CurveHandle::move||e.mods.isPopupMenu())){
            group=editor.selectedCurves();
            if(!std::ranges::all_of(group,[&](const auto& ref){
                return ref.supported&&ref.curve.controller==hit->curve.controller;
            }))group.clear();
        }
        editor.clearSelection();
        ccFocus=true;
        if(e.x>=headerWidth())editor.cursor=std::clamp<Tick>(editor.snapped(time(e.position.x),row.info.track),0,editor.document->segment().length);
        if(lane){
            editor.kind_=Selection::curve;
            const auto controller=row.info.controllers[*lane];
            row.selectController(controller);
            editor.controller_=controller;
            curveTop=row.laneTop(*lane);
            curveLaneHeight=row.laneHeight(*lane);
            if(!e.mods.isPopupMenu()&&e.x>=headerWidth()&&row.armedController==controller&&editor.cursor<editor.document->segment().length){
                music::Curve curve;
                curve.controller=controller;curve.channel=row.info.channel;
                curve.time=editor.cursor;curve.duration=1;curve.shape=4;curve.flags=1;curve.reset=0;
                curve.start=curve.end=static_cast<std::int16_t>(curveValueAt(curveTop,controller,e.position.y,curveLaneHeight));
                if(controller.type==4)editor.cursor=std::clamp<Tick>(time(e.position.x),0,editor.document->segment().length);
                originalCurve=curve;
                gesture=Gesture::drawCurve;
                editor.notifySelection();
                return;
            }
            if(hit){
                editor.selection_.curves={hit->index};
                if(group.size()>1){
                    editor.selection_.curves.clear();
                    for(const auto& ref:group)editor.selection_.curves.push_back(ref.index);
                }
                originalCurve=hit->curve;
                if(handle&&!e.mods.isPopupMenu()){
                    curveDragHandle=*handle;
                    if(group.size()>1){
                        originalCurveGroup=std::move(group);
                        curvePressIndex=hit->index;
                    }
                    notePointer_.reset();
                    gesture=Gesture::curve;
                }
            }else if(!e.mods.isPopupMenu()&&e.x>=headerWidth()&&e.x<editor.getViewWidth()){
                lasso={};
                gesture=Gesture::curveRectangle;
            }
        }
        editor.notifySelection();
        if(e.mods.isPopupMenu())ccMenu(row,lane.has_value(),e.getScreenPosition());
    }
    void resetPointerGesture(sequence::Point position) {
        if(gesture==Gesture::keyboard)finishKeyboardAudition();
        previewNotes.clear();previewCurve.reset();originalNotes.clear();
        originalCurveGroup.clear();previewCurveGroup.clear();curvePressIndex.reset();
        gesture=Gesture::none;start=position;startLeft=editor.left_;
        stripDrag.reset();copyStripDrag=false;stripPointerDragging=false;
        triggerDrop.reset();triggerDrag={};
        scriptGroupPreview=0;scriptDrag={};
        ccFocus=false;
        waveInsertLayer.reset();
        originalWaves.clear();previewWaves.clear();previewTimedPosition.reset();
        paramPreview.reset();
        paramGroupMove={};
        paramDisclosureFocused=false;
        muteStroke.reset();
    }
    void beginRulerRange(float x,bool extend) {
        const auto length=editor.document->segment().length;
        const auto at=std::clamp<Tick>(time(x),0,length);
        const auto snapped=std::clamp<Tick>(editor.snapped(at),0,length);
        const auto anchor=extend?std::clamp<Tick>(editor.snapped(editor.cursor),0,length):snapped;
        editor.clearSelection();
        editor.rulerSelected_=true;
        editor.rulerActive_=true;
        rangeAnchor=anchor;
        if(extend&&snapped!=anchor)editor.range_=std::minmax(anchor,snapped);
        editor.cursor=extend?std::min(snapped,anchor):at;
        gesture=Gesture::range;
        repaint();
    }
    void updateRulerRange(float x) {
        const auto at=std::clamp<Tick>(editor.snapped(time(x)),0,editor.document->segment().length);
        if(at==rangeAnchor)editor.range_.reset();else editor.range_=std::minmax(rangeAnchor,at);
        editor.cursor=std::min(rangeAnchor,at);
    }
    void beginNativeRulerGesture(sequence::Point position,bool extend,std::optional<IntPoint> menuPosition) {
        cancelNoteDrag();
        focusTimelineInput();
        if(editor.selectSegmentTransport)editor.selectSegmentTransport(false);
        resetPointerGesture(position);
        if(armedParam)cancelParameterDraw();
        if(menuPosition)editor.contextMenu(screenPosition(*menuPosition),ContextMenuTarget::ruler);
        else beginRulerRange(position.x,extend);
    }
    void endNativeRulerGesture() {
        if(gesture!=Gesture::range)return;
        pressedKey.reset();
        gesture=Gesture::none;
        editor.notifySelection();
        repaint();
    }
    void pointerDown(const PointerInput& e) {
        if(editor.document->kind()!=dm::Kind::segment)return;
        const auto showTrackMenu=[&] {
            if(e.mods.isPopupMenu())editor.contextMenu(screenPosition(e.getScreenPosition()),ContextMenuTarget::track);
        };
        cancelNoteDrag();
        focusTimelineInput();
        if(editor.selectSegmentTransport){
            const bool triggerRowClick=e.x>=headerWidth()&&e.mods.isLeftButtonDown()&&
                !e.mods.isAnyModifierKeyDown()&&rowAt(e.y,dm::segmentTriggerClass).has_value();
            editor.selectSegmentTransport(triggerRowClick);
        }
        resetPointerGesture(e.position);
        const auto& view=editor.document->segment();
        const auto itemHit=e.mods.isLeftButtonDown()&&!e.mods.isPopupMenu()?hitStripItem(e.getPosition()):std::nullopt;
        auto* parameterRow=e.y>=rulerY()+rulerHeight?paramRowAt(e.y):nullptr;
        if(armedParam&&(!parameterRow||parameterRow->address!=*armedParam||editor.param_!=armedParam))
            cancelParameterDraw();
        if(e.y<rulerY()+rulerHeight){
            if(e.mods.isPopupMenu()){
                editor.contextMenu(screenPosition(e.getScreenPosition()),ContextMenuTarget::ruler);
                return;
            }
            if(e.y>=rulerY()&&e.x>=headerWidth())beginRulerRange(e.position.x,e.mods.isShiftDown());
            return;
        }
        if(auto* row=parameterRow){
            const auto top=row->y;
            if(e.mods.isLeftButtonDown()&&!e.mods.isPopupMenu()&&hitParamDisclosure(*row,e.getPosition(),view.length)){
                if(row->echo)safely([&]{
                    if(row->expanded&&armedParam)cancelParameterDraw();
                    paramDisclosureFocused=true;
                    const bool expanded=!row->expanded;
                    const auto address=row->address;
                    if(!editor.document->setParamObjectExpanded(address.track,address.object,expanded))return;
                    editor.refreshDocument();
                    if(editor.changed)editor.changed();
                });
                return;
            }
            const auto address=row->address;
            const bool inValueArea=paramValueAreaContains(*row,e.getPosition(),view.length);
            if(row->echo&&row->expanded&&inValueArea&&view.length>0&&armedParam!=address){
                const auto& object=paramTrack(view,address.track)->objects[address.object];
                if(e.mods.isLeftButtonDown()&&!e.mods.isPopupMenu()){
                    if(const auto endpoint=echoParamEndpointAt(*row,e.position))beginParamEdit(*endpoint,top,row->height());
                    else pressEchoParameter(*row,object,e,view.length);
                    return;
                }
                if(e.mods.isPopupMenu()&&editor.param_==address&&editor.hasParamCurveGroup()){
                    const auto& indices=editor.paramCurveGroup_->indices;
                    const auto hit=hitEchoParameterCurve(*row,object.parameters[address.parameter],e.position,indices);
                    if(hit&&selectedContains(indices,hit->index)){
                        parameterMenu(*row,true,e.getScreenPosition(),time(e.position.x));
                        return;
                    }
                }
            }
            editor.clearSelection(false);editor.kind_=Selection::parameter;editor.param_=address;editor.event_=std::pair(address.track,SIZE_MAX);
            if(e.x>=headerWidth()&&view.length>0){
                const auto at=std::clamp<Tick>(time(e.position.x),0,view.length-1);
                editor.cursor=timedPosition(at,Selection::parameter,dm::trackMeter(view,address.track));
                if(const auto* lane=editor.selectedParamLane();lane&&(!row->echo||row->expanded)){
                    if(!e.mods.isPopupMenu()&&armedParam==address&&(!row->echo||inValueArea)){
                        armedParam.reset();
                        paramDrawTop=top;
                        paramDrawHeight=row->height();
                        paramDrawMaximum=row->echo?echoParameterMaximum:1.0f;
                        const auto value=paramValueAt(paramDrawTop,paramDrawHeight,e.position.y,paramDrawMaximum);
                        const auto shape=row->echo?music::ParameterShape::sine:music::ParameterShape::linear;
                        paramStart={editor.cursor,editor.cursor,value,value,shape};
                        gesture=Gesture::drawParameter;
                        editor.notifySelection();
                        return;
                    }
                    if(row->echo){
                        if(const auto hit=hitEchoParameterCurve(*row,*lane,e.position)){
                            editor.event_->second=hit->index;
                            editor.cursor=lane->curves[hit->index].start;
                        }
                    }else{
                        Tick latest=INT64_MIN;
                        for(std::size_t i=0;i<lane->curves.size();++i){
                            const auto& curve=lane->curves[i];
                            const auto left=x(curve.start),right=std::max(left+4,x(curve.end));
                            if(e.position.x<left||e.position.x>=right||curve.start<latest)continue;
                            editor.event_->second=i;latest=curve.start;
                        }
                        if(latest!=INT64_MIN){
                            editor.cursor=latest;
                            if(!e.mods.isPopupMenu()){
                                originalTimedPosition=latest;
                                gesture=Gesture::timedEvent;
                            }
                        }
                    }
                }
            }
            editor.notifySelection();
            if(e.mods.isPopupMenu())parameterMenu(*row,inValueArea,e.getScreenPosition(),time(e.position.x));
            return;
        }
        if(const auto index=muteTrackAt(e.y)){
            const auto track=*index;
            const auto& lane=muteLanes.at(track);
            const auto row=static_cast<std::size_t>((e.y-rowY(track,dm::muteTrackClass))/muteHeight);
            const bool channelRow=row<lane.rows();
            const auto channel=channelRow?lane.channels[lane.first+row]:lane.firstChannel();
            const auto& view=editor.document->segment();
            const auto at=e.x>=headerWidth()?time(e.position.x):editor.cursor;
            const auto meter=dm::trackMeter(view,track);
            const auto clamped=std::clamp<Tick>(at,0,view.length);
            const auto begin=meter.boundaryAtOrBefore(clamped,music::Pulse::beat);
            const bool inTime=at>=0&&at<view.length;
            const auto popup=e.mods.isPopupMenu();
            const auto option=e.mods.isAltDown();
            const auto cell=!popup&&!option&&e.getNumberOfClicks()==1?muteCellAt(e.position):std::nullopt;
            const bool onCell=channelRow&&inTime;
            const auto* menuTrack=popup&&onCell?muteTrackData(track):nullptr;
            const auto menuEvent=menuTrack?muteEventAt(*menuTrack,channel,clamped):SIZE_MAX;
            const bool remappedCell=menuEvent!=SIZE_MAX&&isMuteRemap(menuTrack->events[menuEvent]);
            editor.clearSelection(false);editor.selectMute(track,channel,(option||cell||remappedCell)?clamped:begin);
            if(popup)muteMenu(onCell,e.getScreenPosition(),option?clamped:begin,clamped);
            else if(cell){
                muteStroke=MuteStroke{*cell,clamped,{},editor.document->revision()};
                repaint();
            }
            return;
        }
        if(const auto track=rowAt(e.y,dm::bandTrackClass)){
            if(e.x<headerWidth()){
                selectHeader(*track);
                showTrackMenu();
            }else{
                selectBandCell(*track,time(e.position.x));
                if(itemHit&&itemHit->kind==Selection::band){
                    editor.event_=std::pair(*track,itemHit->item.index);
                    bandCellStart=itemHit->item.anchor;
                    editor.notifySelection();
                    armStripDrag(*itemHit);
                }
                if(e.mods.isPopupMenu())showBandCellMenu(*track,e.getScreenPosition());
            }
            return;
        }
        if(const auto row=waveRowAt(e.y)){
            const auto popup=e.mods.isPopupMenu();
            const auto* item=hitWave(e.position,*row);
            const auto address=waveLanes[*row].info.address;
            if(e.x<headerWidth()&&!popup
                &&((*row>0&&e.y==waveY(*row))
                    ||(*row+1<waveLanes.size()&&e.y+1==waveY(*row+1))))
                gesture=Gesture::wavePartDivider;
            waveInsertLayer=e.x>=headerWidth()?waveLayerAt(*row,e.y):std::nullopt;
            editor.selection_={};editor.event_.reset();editor.range_.reset();editor.header_.reset();
            editor.rulerSelected_=false;editor.rulerActive_=false;
            editor.statusNoteIndex_.reset();editor.cutNoteStart_.reset();
            const bool extend=e.mods.isShiftDown()||e.mods.isCommandDown()||e.mods.isCtrlDown();
            if(!item)editor.waves_.clear();
            else if(extend&&!popup)toggle(editor.waves_,item->address);
            else if(!selectedContains(editor.waves_,item->address))editor.waves_={item->address};
            editor.wavePart_=address.part!=SIZE_MAX?std::optional(address):std::nullopt;
            editor.kind_=editor.wavePart_?Selection::wave:Selection::segment;
            const bool musicWave=item&&item->hasSource()&&!item->clockTime&&waveLanes[*row].expanded&&editor.waves_.size()==1;
            if((popup&&waveInsertLayer)||(musicWave&&!extend&&!popup))
                editor.cursor=std::clamp<Tick>(time(e.position.x),0,view.length);
            else if(!item&&e.x>=headerWidth())
                editor.cursor=std::clamp<Tick>(editor.snapped(time(e.position.x)),0,view.length);
            if(item&&!extend&&!popup&&waveBounds(*item).contains(e.position)
                &&(!musicWave||atWaveMoveEdge(e.position,*item))){
                originalWaves.push_back(*item);
                for(const auto& wave:waveItems)if(wave.address!=item->address&&selectedContains(editor.waves_,wave.address))
                    originalWaves.push_back(wave);
                resizeWave=originalWaves.size()==1&&atWaveHandle(e.position,*item);
                moveWaveToDrop=musicWave;
                gesture=Gesture::wave;
            }
            editor.notifySelection();repaint();
            if(popup){
                if(e.x>=headerWidth()-pitchRail&&e.x<headerWidth()&&waveLanes[*row].layerHeaders){
                    if(const auto layer=waveLayerAt(*row,e.y)){
                        showWaveLayerMenu(waveLanes[*row],*layer,e.getScreenPosition());
                        return;
                    }
                }
                showWaveRowMenu(e,*row,item);
            }
            return;
        }
        if(const auto key=patternHeaderAt(e.y)){
            const auto& lane=*patternLanes.at(*key);
            if(lane.part)clearPatternSelection(*key);
            selectPatternHeader(*key);
            if(e.mods.isPopupMenu())showPatternMenu(*key,e.getScreenPosition());
            else if(e.mods.isLeftButtonDown()&&e.x>=0&&e.x<headerWidth()&&lane.part&&!lane.expanded)
                gesture=Gesture::patternHeader;
            return;
        }
        if(const auto target=patternCCAt(e.y)){
            selectPatternCC(*target,e);
            return;
        }
        if(const auto key=patternSwitchAt(e.y)){
            selectPatternSwitch(*key,e);
            return;
        }
        if(const auto track=rowAt(e.y,dm::chordMapTrackClass)){
            editor.clearSelection(false);
            if(e.x<headerWidth()){
                editor.kind_=Selection::chordMapHeader;
                editor.header_=*track;
                editor.notifySelection();
                showTrackMenu();
                return;
            }
            editor.kind_=Selection::chordMapRef;
            editor.event_=std::pair(*track,SIZE_MAX);
            editor.cursor=std::clamp<Tick>(time(e.position.x),0,view.length);
            const auto meter=dm::trackMeter(view,*track);
            const auto measure=meter.measureStart(editor.cursor);
            for(const auto& ref:editor.chordMaps_)if(ref.track==*track&&meter.measureStart(ref.time)==measure){
                editor.event_->second=ref.index;
                break;
            }
            editor.notifySelection();
            const bool occupied=editor.selectedChordMapRef()!=nullptr;
            if(e.mods.isPopupMenu()&&(measure==0||occupied))
                timedTrackCellMenu(e.getScreenPosition(),Selection::chordMapRef,
                    !occupied&&editor.chordMapIssue_.empty()&&view.length>0,occupied);
            return;
        }
        for(const auto& strip:timedStrips)if(const auto row=rowAt(e.y,strip.type)) {
            const auto& view=editor.document->segment();
            const auto clicked=time(e.position.x);
            if(strip.kind==Selection::segmentRef&&e.x>=headerWidth()&&clicked>=0&&clicked<view.length&&
                e.mods.isLeftButtonDown()&&!e.mods.isPopupMenu()){
                beginTriggerSelection(e.mods,*row,clicked,itemHit);
                return;
            }
            if(e.x>=headerWidth()&&clicked>=0&&clicked<view.length&&strip.kind==Selection::scriptCall){
                if(e.mods.isPopupMenu()&&editor.selectedScriptRoutineGroup()&&editor.event_->first==*row){
                    scriptCellMenu(e.getScreenPosition(),clicked);
                    return;
                }
                const auto script=std::ranges::find(view.scripts,*row,&dm::ScriptTrack::index);
                if(e.mods.isLeftButtonDown()&&!e.mods.isPopupMenu()&&script!=view.scripts.end()&&
                    script->issue.empty()&&!script->referenceTime){
                    beginScriptSelection(e.mods,*script,clicked,itemHit);
                    return;
                }
            }
            if(e.mods.isPopupMenu()&&e.x>=headerWidth()&&clicked>=0&&clicked<view.length&&
                strip.kind==Selection::segmentRef&&!editor.selectedSegmentTriggers_.empty()){
                const auto* track=editor.selectedSegmentRefTrack();
                if(track&&track->index==*row){
                    const auto meter=dm::trackMeter(view,*row);
                    const auto choices=segmentTriggersIn(*track,timingCell(meter,clicked,music::Pulse::beat));
                    if(std::ranges::any_of(choices,[&](auto index){
                        return std::ranges::binary_search(editor.selectedSegmentTriggers_,index);
                    })){
                        editor.cursor=clicked;
                        editor.segmentTriggerCell_->position=clicked;
                        editor.notifySelection();
                        segmentTriggerMenu(e.getScreenPosition());
                        return;
                    }
                }
            }
            if(strip.kind==Selection::marker&&e.x>=headerWidth()&&e.mods.isLeftButtonDown()&&
                !e.mods.isAnyModifierKeyDown()&&editor.multipleMarkersSelected()){
                const auto marker=std::ranges::find(view.markers,*row,&dm::MarkerTrack::index);
                if(marker!=view.markers.end()){
                    const auto map=dm::trackMeter(view,*row);
                    const auto kind=e.y-rowY(*row,strip.type)>=markerLaneHeight?dm::MarkerKind::enter:dm::MarkerKind::play;
                    const auto candidates=markersIn(*marker,kind,timingCell(map,clicked,music::Pulse::grid));
                    if(std::ranges::any_of(candidates,[&](std::size_t index){
                        return trackRangeEventSelected(editor.pastedTrackRange_.markers,*row,index);
                    }))return;
                }
            }
            const auto previousLyric=editor.kind_==Selection::lyric?editor.event_:std::nullopt;
            const auto previousMarker=editor.kind_==Selection::marker?editor.event_:std::nullopt;
            const auto previousTrigger=editor.kind_==Selection::segmentRef?editor.event_:std::nullopt;
            const auto triggerHeaderCaption=strip.kind==Selection::segmentRef&&e.x<headerWidth()?
                (editor.selectedSegmentRef()?previousTrigger:editor.segmentTriggerHeaderCaption_):std::nullopt;
            const auto markerRange=strip.kind==Selection::marker&&e.mods.isPopupMenu()?editor.range_:std::nullopt;
            editor.clearSelection(false);
            editor.kind_=strip.kind;editor.event_=std::pair(*row,SIZE_MAX);
            if(e.x<headerWidth()&&(strip.kind==Selection::marker||strip.kind==Selection::signpost||strip.kind==Selection::chord||
                strip.kind==Selection::segmentRef||strip.kind==Selection::scriptCall))editor.header_=*row;
            if(triggerHeaderCaption&&triggerHeaderCaption->first==*row)
                editor.segmentTriggerHeaderCaption_=triggerHeaderCaption;
            if(strip.kind==Selection::marker){
                editor.markerKind_=e.y-rowY(*row,strip.type)>=markerLaneHeight?dm::MarkerKind::enter:dm::MarkerKind::play;
                editor.range_=markerRange;editor.rulerSelected_=markerRange.has_value();
            }
            if(e.x>=headerWidth()&&view.length>0) {
                const auto map=dm::trackMeter(view,*row);
                const auto at=std::clamp<Tick>(clicked,0,view.length-1);
                const auto* script=editor.selectedScriptTrack();
                if(strip.kind==Selection::command)editor.cursor=map.measureStart(at);
                else if(strip.kind==Selection::lyric)editor.cursor=map.boundaryAtOrBefore(at,music::Pulse::beat);
                else if(strip.kind==Selection::marker||strip.kind==Selection::signpost||strip.kind==Selection::styleRef)
                    editor.cursor=at;
                else editor.cursor=timedPosition(at,strip.kind,map);
                Tick hitTime=INT64_MIN;
                const auto select=[&](const auto& events,auto matches){
                    for(std::size_t i=0;i<events.size();++i) {
                        const auto tick=events[i].time;
                        const auto width=timedWidth(strip.kind,tick,map);
                        if(matches(events[i])&&tick>=hitTime&&e.x>=static_cast<int>(x(tick))&&e.x<static_cast<int>(x(tick))+width) {
                            editor.event_=std::pair(*row,i);hitTime=tick;
                        }
                    }
                };
                const auto any=[](const auto&){return true;};
                if(const auto* track=editor.selectedChordTrack()){
                    const auto [begin,end]=timingCell(map,at,music::Pulse::beat);
                    for(std::size_t i=0;i<track->events.size();++i){
                        const auto tick=track->events[i].time;
                        if(tick>=begin&&tick<end&&tick>=hitTime){
                            editor.event_->second=i;
                            hitTime=tick;
                        }
                    }
                }
                else if(const auto* track=editor.selectedSignpostTrack()){
                    const auto measure=map.measureStart(at);
                    const auto event=std::ranges::find_if(track->events,[&](const auto& sign){
                        return map.measureStart(sign.time)==measure;
                    });
                    if(event!=track->events.end())
                        editor.event_->second=static_cast<std::size_t>(event-track->events.begin());
                }
                else if(const auto* track=editor.selectedCommandTrack()){
                    if(const auto chosen=commandInMeasure(*track,map,at)){
                        editor.event_->second=*chosen;
                        hitTime=track->events[*chosen].time;
                        editor.cursor=at;
                    }
                }
                else if(const auto* track=editor.selectedMarkerTrack()){
                    const auto choices=markersIn(*track,editor.markerKind_,timingCell(map,at,music::Pulse::grid));
                    if(!choices.empty()){
                        const auto index=previousMarker&&previousMarker->first==*row&&selectedContains(choices,previousMarker->second)
                            ?previousMarker->second:choices.front();
                        editor.event_->second=index;
                        hitTime=track->events[index].time;
                    }
                }
                else if(const auto* track=editor.selectedLyricTrack()){
                    const auto choices=lyricsIn(*track,timingCell(map,at,music::Pulse::beat));
                    if(!choices.empty()){
                        const auto index=previousLyric&&previousLyric->first==*row&&selectedContains(choices,previousLyric->second)
                            ?previousLyric->second:choices.front();
                        editor.event_->second=index;
                        hitTime=track->events[index].time;
                        editor.cursor=at;
                    }
                }
                else if(const auto* track=editor.selectedSegmentRefTrack()){
                    const auto cell=timingCell(map,at,music::Pulse::beat);
                    const auto choices=segmentTriggersIn(*track,cell);
                    if(!choices.empty()){
                        const auto front=editor.segmentTriggerFront(track->index,cell.first);
                        const auto displayed=front&&selectedContains(choices,*front)?*front:choices.front();
                        const auto index=previousTrigger&&previousTrigger->first==*row&&selectedContains(choices,previousTrigger->second)
                            ?previousTrigger->second:displayed;
                        editor.event_->second=index;
                        hitTime=track->events[index].time;
                    }
                }
                else if(const auto* track=editor.selectedScriptTrack()){
                    if(track->referenceTime)select(track->events,any);
                    else if(const auto routine=scriptRoutineInCell(*track,map,at,view.length)){
                        editor.event_->second=*routine;
                        hitTime=track->events[*routine].time;
                    }
                }
                else if(strip.kind==Selection::styleRef)for(const auto& ref:editor.styles_){
                    if(ref.track!=*row||ref.time<hitTime)continue;
                    const auto left=static_cast<int>(x(ref.time));
                    if(e.x>=left&&e.x<left+timedWidth(strip.kind,ref.time,map)){
                        editor.event_=std::pair(*row,ref.index);hitTime=ref.time;
                    }
                }
                if(hitTime!=INT64_MIN) {
                    // The edit cursor follows the pointer when selecting a trigger or opening its menu.
                    const bool selectsTrigger=strip.kind==Selection::segmentRef;
                    if(selectsTrigger){
                        editor.cursor=at;
                    }else if(const auto* style=editor.selectedStyleRef();
                            strip.kind!=Selection::command&&strip.kind!=Selection::lyric&&strip.kind!=Selection::marker&&
                            (!style||style->source.assigned()))
                        editor.cursor=hitTime;
                }
                if(itemHit&&itemHit->kind==strip.kind&&!script&&!e.mods.isCommandDown()){
                    editor.event_=std::pair(*row,itemHit->item.index);
                }
                if(script&&!script->referenceTime&&script->issue.empty()&&editor.event_->second==SIZE_MAX)
                    editor.emptyScriptCell_=editor.cursor;
            }
            const bool emptyTriggerCell=strip.kind==Selection::segmentRef&&e.x>=headerWidth()&&
                clicked>=0&&clicked<view.length&&editor.event_->second==SIZE_MAX;
            if(emptyTriggerCell&&e.mods.isPopupMenu()){
                editor.segmentTriggerCell_=Timeline::SegmentTriggerCell{clicked,TriggerCellHighlight::measure};
                editor.cursor=std::max<Tick>(0,dm::trackMeter(view,*row).measureStart(clicked));
            }
            // Rebind the floating Script editor after the Timeline releases its mouse gesture.
            if(strip.kind!=Selection::scriptCall||e.mods.isPopupMenu()||!e.mods.isLeftButtonDown())
                editor.notifySelection();
            if(itemHit&&itemHit->kind==strip.kind&&strip.kind!=Selection::scriptCall&&!e.mods.isCommandDown())
                armStripDrag(*itemHit);
            if(e.mods.isPopupMenu()){
                if(strip.kind==Selection::command)
                    timedTrackCellMenu(e.getScreenPosition(),Selection::command,
                        editor.canCommand(editInsertCommand,{}),editor.selectedCommand()!=nullptr);
                else if(strip.kind==Selection::lyric)timingMenu(strip.kind,e.getScreenPosition());
                else if(strip.kind==Selection::chord)editor.showChordMenu(screenPosition(e.getScreenPosition()));
                else if(strip.kind==Selection::marker)markerMenu(e.getScreenPosition());
                else if(e.x>=headerWidth()&&strip.kind==Selection::signpost){
                    const auto at=time(e.position.x);
                    const bool occupied=editor.selectedSignpost()!=nullptr;
                    timedTrackCellMenu(e.getScreenPosition(),Selection::signpost,at>=0&&at<view.length&&!occupied,occupied);
                }
                else if(strip.kind==Selection::segmentRef&&(e.x<headerWidth()||(clicked>=0&&clicked<view.length)))
                    segmentTriggerMenu(e.getScreenPosition());
                else if(e.x>=headerWidth()&&strip.kind==Selection::scriptCall)scriptCellMenu(e.getScreenPosition(),editor.cursor);
                else showTrackMenu();
            }
            return;
        }
        const bool extend=e.mods.isShiftDown()||e.mods.isCommandDown()||e.mods.isCtrlDown();
        const auto tempo=rowAt(e.y,tempoTrackClass);
        if(const auto track=tempo?tempo:rowAt(e.y,dm::meterTrackClass)){
            const auto kind=tempo?Selection::tempo:Selection::meter;
            if(e.x<headerWidth()||view.length==0){
                selectHeader(*track);
                if(e.mods.isPopupMenu())editor.contextMenu(screenPosition(e.getScreenPosition()));
                return;
            }
            const auto position=std::clamp<Tick>(time(e.position.x),0,view.length-1);
            if(itemHit&&itemHit->kind==kind){
                selectTimingCell(kind,*track,position,itemHit->item.time,itemHit->item.index);
                editor.event_=std::pair(*track,itemHit->item.index);
                armStripDrag(*itemHit);
            }else selectTimingCell(kind,*track,position);
            if(e.mods.isPopupMenu())timingMenu(kind,e.getScreenPosition());
            return;
        }
        auto* row=partAt(e.y);
        if(!row){showTrackMenu();return;}
        activate(keyOf(*row));
        if(row->expanded&&e.y>=row->pianoBottom()){
            selectCC(*row,e);return;
        }
        if(!row->expanded||(e.x<headerWidth()&&e.y<row->pianoTop())){
            selectHeader(row->info.track);
            showTrackMenu();
            return;
        }
        if(e.y<row->pianoBottom()) {
            const auto pitch=row->pitchAt(e.y);
            if(pitch<0||pitch>127)return;
            const auto at=time(e.position.x);
            const auto end=sequenceEnd(*row,view,dm::trackMeter(view,row->info.track));
            if(e.mods.isPopupMenu()&&e.x>=headerWidth()&&at>=end){
                if(editor.kind_!=Selection::note){
                    editor.clearSelection(false);
                    editor.header_=row->info.track;
                    editor.kind_=Selection::note;
                }
                editor.notifySelection();
                editor.contextMenu(screenPosition(e.getScreenPosition()),ContextMenuTarget::afterSequenceEnd);
                return;
            }
            if(e.x<headerWidth()){
                row->cursorPitch=pitch;
                const bool onKeyboard=keyboardArea(*row).contains(e.getPosition());
                const bool popup=e.mods.isPopupMenu();
                selectHeader(row->info.track,onKeyboard&&e.mods.isLeftButtonDown()&&!popup);
                if(popup){editor.contextMenu(screenPosition(e.getScreenPosition()));return;}
                if(onKeyboard&&e.mods.isLeftButtonDown()){
                    gesture=Gesture::keyboard;
                    updateKeyboardAudition(*row,e.getPosition());
                }
                return;
            }
            const auto position=at>=row->begin&&at<end?at:std::clamp<Tick>(at,0,std::max<Tick>(0,view.length-1));
            if(const auto hit=hitNote(*row,e.position)){
                const auto* ref=hit->note;
                if(extend&&!e.mods.isPopupMenu())toggle(editor.selection_.notes,ref->index);
                else if(!selectedContains(editor.selection_.notes,ref->index))editor.selection_.notes={ref->index};
                editor.statusNoteIndex_=ref->index;
                editor.cutNoteStart_.reset();
                editor.selection_.curves.clear();editor.event_.reset();editor.header_.reset();editor.range_.reset();editor.kind_=Selection::note;
                editor.rulerSelected_=false;
                editor.rulerActive_=false;
                if(e.mods.isPopupMenu()){
                    row->cursorPitch=pitch;
                    editor.cursor=position;
                    editor.notifySelection();editor.contextMenu(screenPosition(e.getScreenPosition()));return;
                }
                for(const auto& selected:view.notes)if(selected.track==row->info.track&&selected.note.channel==row->info.channel&&
                    selectedContains(editor.selection_.notes,selected.index))originalNotes.push_back({selected.index,selected.note,{}});
                noteDragHandle=hit->handle;
                noteDragAnchor=ref->note.time+(noteDragHandle==NoteHandle::end?ref->note.duration:0);
                setNotePointer(noteDragHandle);
                gesture=Gesture::notes;
                if(e.mods.isLeftButtonDown()&&editor.auditionPointerNote(ref->note,row->info.groups))
                    noteAudition=NoteAudition{ref->index,ref->note.pitch,ref->note.velocity};
                editor.notifySelection();return;
            }
            const auto beforeSelection=editor.selection_.notes;
            lassoPreviousNoteIndex=editor.statusNoteIndex_;
            if(!extend||e.mods.isPopupMenu())editor.clearSelection(false);
            else {
                editor.selection_.curves.clear();editor.range_.reset();editor.event_.reset();
                editor.rulerSelected_=false;editor.rulerActive_=false;
            }
            editor.header_=row->info.track;
            editor.kind_=Selection::note;
            row->cursorPitch=pitch;
            // The edit line tracks the clicked time. Insert Note applies Snap to its event.
            editor.cursor=position;
            if(e.mods.isPopupMenu()){editor.notifySelection();editor.contextMenu(screenPosition(e.getScreenPosition()));return;}
            lassoPreviousSelection=beforeSelection;
            initialSelection=editor.selection_.notes;gesture=Gesture::lasso;lasso={e.position.x,e.position.y,0,0};editor.notifySelection();return;
        }
    }
    void pointerDoubleClick(const PointerInput& e) {safely([&]{
        if(editor.document->kind()!=dm::Kind::segment)return;
        if(e.y<rulerY()+rulerHeight)return;
        // Both presses already auditioned the key in mouseDown.
        if(const auto* row=partAt(e.y);row&&keyboardArea(*row).contains(e.getPosition()))return;
        if(const auto* row=paramRowAt(e.y)){
            if(hitParamDisclosure(*row,e.getPosition(),editor.document->segment().length))return;
            gesture=Gesture::none;
            const EditorClipboard empty;
            if(e.x>=headerWidth()&&(!row->echo||row->expanded)&&
                !editor.selectedParamCurve()&&editor.canCommand(editInsertParam,empty))editor.insertParamCurve();
            else if(editor.requestProperties)editor.requestProperties();
            return;
        }
        if(muteTrackAt(e.y)){if(editor.requestProperties)editor.requestProperties();return;}
        if(rowAt(e.y,dm::bandTrackClass)){
            if(e.x>=headerWidth()){
                if(const auto chosen=editor.selectedBand();chosen&&editor.openBand)editor.openBand(*chosen,{});
            }
            return;
        }
        if(const auto row=waveRowAt(e.y)){
            const auto* item=hitWave(e.position,*row);
            const auto address=waveLanes[*row].info.address;
            if(editor.openWaveTrack)editor.openWaveTrack(address.track,item?item->address:dm::WaveAddress{address.track,address.part,SIZE_MAX});
            gesture=Gesture::none;originalWaves.clear();previewWaves.clear();return;
        }
        if(const auto track=rowAt(e.y,dm::chordMapTrackClass)){
            const auto* ref=editor.selectedChordMapRef();
            if(ref&&ref->source.assigned())return;
            if(editor.kind_==Selection::chordMapHeader||ref){
                if(editor.requestProperties)editor.requestProperties();
            }else if(editor.event_&&editor.event_->first==*track)editor.insertChordMapReference();
            return;
        }
        if(rowAt(e.y,dm::chordTrackClass)){
            gesture=Gesture::none;
            if(e.x>=headerWidth()&&!editor.selectedChord())editor.insertChord();
            else if(editor.requestProperties)editor.requestProperties();
            return;
        }
        if(rowAt(e.y,dm::signpostTrackClass)){
            gesture=Gesture::none;
            if(e.x>=headerWidth()&&!editor.selectedSignpost())editor.insertSignpost();
            else if(editor.requestProperties)editor.requestProperties();
            return;
        }
        if(rowAt(e.y,dm::commandTrackClass)){
            gesture=Gesture::none;
            const auto* track=editor.selectedCommandTrack();
            if(e.x>=headerWidth()&&track&&editor.canCommand(editInsertCommand,{}))editor.insertCommand();
            else if(editor.requestProperties)editor.requestProperties();
            return;
        }
        if(const auto* track=editor.selectedMarkerTrack()){
            gesture=Gesture::none;
            if(e.x>=headerWidth()&&track->issue.empty()&&!editor.selectedMarker())editor.insertMarker();
            else if(editor.requestProperties)editor.requestProperties();
            return;
        }
        if(const auto* track=editor.selectedLyricTrack()){
            gesture=Gesture::none;
            if(e.x>=headerWidth()&&track->issue.empty()&&editor.canCommand(editInsertLyric,{}))editor.insertLyric();
            else if(editor.requestProperties)editor.requestProperties();
            return;
        }
        if(const auto* track=editor.selectedSegmentRefTrack()){
            gesture=Gesture::none;
            if(e.x>=headerWidth()&&track->issue.empty())editor.insertSegmentRef();
            else if(editor.requestProperties)editor.requestProperties();
            return;
        }
        if(const auto* track=editor.selectedScriptTrack()){
            gesture=Gesture::none;
            if(e.x>=headerWidth()&&track->issue.empty()&&!track->referenceTime)editor.insertScriptCall();
            else if(editor.requestProperties)editor.requestProperties();
            return;
        }
        if(rowAt(e.y,dm::styleTrackClass)){
            gesture=Gesture::none;
            if(const auto* style=editor.selectedStyleRef();style&&!style->source.assigned())return;
            if(editor.requestProperties)editor.requestProperties();
            return;
        }
        if(const auto key=patternHeaderAt(e.y)){
            if(editor.openPatternTrack)editor.openPatternTrack(key->track,key->reference,PatternEditorPage::roll);
            return;
        }
        if(auto* row=partAt(e.y);row&&row->expanded&&e.y>=row->pianoBottom()&&!row->lanesOpen()){
            if(e.x>=headerWidth()&&!row->info.controllers.empty())
                editor.cursor=std::clamp<Tick>(time(e.position.x),0,editor.document->segment().length);
            toggleCC(*row);return;
        }
        if(editor.kind_==Selection::tempo||editor.kind_==Selection::meter){
            const bool tempo=editor.kind_==Selection::tempo;
            const auto id=tempo?editInsertTempo:editInsertMeter;
            if(editor.canCommand(id,{})){
                if(tempo)editor.insertTempo(editor.selectedTimingTrack());else editor.insertMeter(editor.selectedTimingTrack());
            }else if(tempo&&editor.requestProperties)editor.requestProperties();
            return;
        }
        if(const auto* row=partAt(e.y);row&&inNoteDragArea(*row,e.position)){
            if(e.getNumberOfClicks()!=2||!e.mods.isLeftButtonDown()||e.mods.isPopupMenu())return;
            if(const auto hit=hitNote(*row,e.position)){
                deleteClickedNote(*hit->note);
                return;
            }
        }
        if(editor.kind_==Selection::curve||(editor.kind_==Selection::note&&!editor.selection_.notes.empty())){
            if(editor.requestProperties)editor.requestProperties();
            gesture=Gesture::none;
            return;
        }
        if(gesture==Gesture::drawCurve)return;
        if(e.x<headerWidth()){
            if(editor.header_&&editor.requestProperties)editor.requestProperties();
            return;
        }
        const auto& view=editor.document->segment();
        const auto at=time(e.position.x);
        editor.cursor=std::clamp<Tick>(editor.snapped(at),0,view.length);
        if(auto* row=partAt(e.y);row&&row->expanded){
            activate(keyOf(*row));
            if(e.y<row->pianoBottom()){
                if(const auto pitch=row->pitchAt(e.y);pitch>=0&&pitch<=127){
                    row->cursorPitch=pitch;
                    editor.cursor=sequenceInsertPosition(*row,view,dm::trackMeter(view,row->info.track),at);
                    insertNote(NoteInsert::keepPosition);
                }
            }else if(const auto lane=row->laneAt(e.y)){
                editor.insertCurve(editor.cursor,curveValueAt(row->laneTop(*lane),row->selectedController,e.position.y,row->laneHeight(*lane)));
            }
        }
        gesture=Gesture::none;
    });}
    std::map<std::size_t,music::Note> sequenceDragChanges(
        std::span<const dm::NoteChange> originals,NoteHandle handle,Tick anchor,
        std::size_t track,Tick pointerStart,Tick pointerEnd,int pitchDelta,Tick velocityDelta,bool fine) const {
        Tick minimum=INT64_MIN,maximum=INT64_MAX;
        int lowPitch=127,highPitch=0;
        for(const auto& change:originals){
            const auto& note=change.note;
            if(handle!=NoteHandle::end){
                minimum=std::max(minimum,INT32_MIN-note.logicalTime);
                maximum=std::min(maximum,INT32_MAX-note.logicalTime);
            }
            if(handle==NoteHandle::move)
                minimum=std::max(minimum,std::min<Tick>(0,note.logicalTime)-note.logicalTime);
            if(handle==NoteHandle::start){
                minimum=std::max(minimum,note.duration-INT32_MAX);
                maximum=std::min(maximum,note.duration-1);
            }else if(handle==NoteHandle::end){
                minimum=std::max(minimum,1-note.duration);
                maximum=std::min(maximum,INT32_MAX-note.duration);
            }
            lowPitch=std::min<int>(lowPitch,note.pitch);highPitch=std::max<int>(highPitch,note.pitch);
        }
        const auto delta=pointerEnd-pointerStart;
        const auto pulse=snapPulse(editor.snap_);
        auto snappedDelta=delta;
        if(delta&&!fine){
            if(handle==NoteHandle::move&&pulse){
                // Move by the boundaries crossed by the pointer, preserving the note's phase.
                const auto meter=dm::trackMeter(editor.document->segment(),track);
                snappedDelta=meter.boundaryAtOrBefore(pointerEnd,*pulse)-meter.boundaryAtOrBefore(pointerStart,*pulse);
            }else if(handle!=NoteHandle::end||pulse!=music::Pulse::grid){
                snappedDelta=editor.snapped(anchor+delta,track)-anchor;
            }
        }
        const auto shift=std::clamp(snappedDelta,minimum,maximum);
        const auto transpose=std::clamp(pitchDelta,-lowPitch,127-highPitch);
        std::map<std::size_t,music::Note> result;
        for(const auto& change:originals){
            auto note=change.note;
            switch(handle){
                case NoteHandle::move:
                    note.time+=shift;note.pitch=static_cast<std::uint8_t>(note.pitch+transpose);break;
                case NoteHandle::start:note.time+=shift;note.duration-=shift;break;
                case NoteHandle::end:note.duration+=shift;break;
                case NoteHandle::velocity:
                    note.velocity=static_cast<std::uint8_t>(std::clamp<Tick>(note.velocity+velocityDelta,1,127));break;
            }
            if(note.time!=change.note.time||note.duration!=change.note.duration||note.pitch!=change.note.pitch||
               note.velocity!=change.note.velocity)
                result.emplace(change.index,note);
        }
        return result;
    }
    void previewNoteDrag(const Part& row,Tick pointerStart,Tick pointerEnd,int vertical,bool fine) {
        // The reference at a 12-point key row changes by nine velocity units in two points of travel.
        previewNotes=sequenceDragChanges(originalNotes,noteDragHandle,noteDragAnchor,row.info.track,
            pointerStart,pointerEnd,-vertical/row.keyHeight,-Tick{vertical}*128/(row.keyHeight+16),fine);
        if(!noteAudition)return;
        const auto original=std::ranges::find(originalNotes,noteAudition->index,&dm::NoteChange::index);
        if(original==originalNotes.end())return;
        const auto preview=previewNotes.find(noteAudition->index);
        const auto& note=preview==previewNotes.end()?original->note:preview->second;
        if(noteAudition->pitch==note.pitch&&noteAudition->velocity==note.velocity)return;
        noteAudition->pitch=note.pitch;
        noteAudition->velocity=note.velocity;
        editor.auditionPointerNote(note,row.info.groups);
    }
    void updateKeyboardAudition(Part& row,IntPoint point) {
        const auto pitch=row.pitchAt(point.y);
        const auto area=keyboardArea(row);
        const auto key=area.contains(point)&&pitch>=0&&pitch<128
            ?std::optional(std::pair(keyOf(row),pitch)):std::nullopt;
        if(key==pressedKey)return;
        pressedKey=key;
        if(key){
            row.cursorPitch=pitch;
            editor.auditionPointerNote({editor.cursor,1,row.info.channel,static_cast<std::uint8_t>(pitch)},row.info.groups);
        }else editor.finishPointerAudition();
        repaint(area);
    }
    void finishKeyboardAudition() {
        gesture=Gesture::none;
        editor.finishPointerAudition();
        if(const auto key=std::exchange(pressedKey,{})){
            const auto part=parts.find(key->first);
            if(part!=parts.end())repaint(keyboardArea(*part->second));
        }
    }
    void cancelNoteDrag() {
        if(gesture!=Gesture::notes)return;
        gesture=Gesture::none;
        originalNotes.clear();
        previewNotes.clear();
        noteDropLane.reset();
        noteAudition.reset();
        editor.finishPointerAudition();
        notePointer_.reset();
        repaint();
    }
    void cancelCurveDrag() {
        if(gesture!=Gesture::curve&&gesture!=Gesture::drawCurve&&gesture!=Gesture::curveRectangle)return;
        const bool rectangle=gesture==Gesture::curveRectangle;
        gesture=Gesture::none;
        previewCurve.reset();previewCurveGroup.clear();originalCurveGroup.clear();curvePressIndex.reset();
        if(rectangle){editor.selection_.curves.clear();editor.notifySelection();}
        if(auto* row=activePart())row->armedController.reset();
        notePointer_.reset();
        repaint();
    }
    bool inNoteDragArea(const Part& row,sequence::Point point) const {
        return row.expanded&&pianoNoteArea(row,editor.getViewWidth()).toFloat().contains(point);
    }
    std::optional<music::Controller> ccAtNoteDrop(const Part& row,sequence::Point point) const {
        if(point.x<headerWidth()||point.x>=editor.getViewWidth())return {};
        if(const auto lane=row.laneAt(static_cast<int>(point.y)))return row.info.controllers[*lane];
        return {};
    }
    void timelineInputFocusChanged() {
        if(!hasTimelineInputFocus()){
            cancelNoteDrag();cancelCurveDrag();cancelTriggerDrag();cancelScriptDrag();
            if(stripDrag)cancelStripDrag();
        }
        repaint();
    }
    std::optional<std::size_t> scriptRoutineInCell(const dm::ScriptTrack& track,const music::MeterMap& meter,
                                                   Tick at,Tick length) const {
        const auto beat=meter.boundaryAtOrBefore(at,music::Pulse::beat);
        const auto choices=scriptRoutinesIn(track,meter,beat,length);
        if(choices.empty())return {};
        return scriptCaptionIndex(track.index,beat,choices);
    }
    Tick scriptSelectionDragPosition() const {
        return std::clamp<Tick>(time(start.x)-editor.left_+startLeft,0,editor.document->segment().length-1);
    }
    void selectScriptDragDestination(const PointerInput& e) {
        if(!editor.selectedScriptCall()||e.x<headerWidth()||e.x>=editor.getViewWidth()||
            e.y<rulerY()+rulerHeight||e.y>=editor.getViewPositionY()+editor.getViewHeight()-scrollHeight)return;
        const auto row=rowAt(e.y,dm::scriptTrackClass);
        if(!row||*row==editor.event_->first)return;
        const auto& view=editor.document->segment();
        const auto track=std::ranges::find(view.scripts,*row,&dm::ScriptTrack::index);
        const auto release=time(e.position.x);
        if(track==view.scripts.end()||track->referenceTime||!track->issue.empty()||release<0||release>=view.length)return;

        // A row change keeps the edit cursor at the press position. An empty drop selects that beat on the destination.
        editor.cursor=scriptSelectionDragPosition();
        const auto meter=dm::trackMeter(view,*row);
        auto routine=scriptRoutineInCell(*track,meter,release,view.length);
        if(!routine)routine=scriptRoutineInCell(*track,meter,editor.cursor,view.length);
        editor.event_=std::pair(*row,routine.value_or(SIZE_MAX));
        editor.scriptRoutineAnchor_=routine?dm::scriptStartBeat(meter,track->events[*routine].time,view.length)
            :meter.boundaryAtOrBefore(editor.cursor,music::Pulse::beat);
        if(!routine)editor.emptyScriptCell_=editor.cursor;
    }
    Tick scriptGroupDragDelta(const PointerInput& e) const {
        const auto* track=editor.selectedScriptTrack();
        if(!track||track->index!=scriptDrag.track||scriptDrag.items.empty()||scriptDrag.revision!=editor.document->revision()||
            e.x<headerWidth()||e.x>=editor.getViewWidth()||e.y<rulerY()+rulerHeight||
            e.y>=editor.getViewPositionY()+editor.getViewHeight()-scrollHeight||
            rowAt(e.y,dm::scriptTrackClass)!=track->index)return 0;
        const auto& view=editor.document->segment();
        const auto target=time(e.position.x);
        if(target<0||target>=view.length)return 0;
        const auto meter=dm::trackMeter(view,track->index);
        const auto pulse=music::Pulse::beat;
        const auto delta=meter.boundaryAtOrBefore(target,pulse)-scriptDrag.beat;
        const auto fits=[&](Tick tick){return tick+delta>=0&&tick+delta<view.length;};
        return std::ranges::all_of(scriptDrag.items,[&](auto index){
            const auto& event=track->events[index];
            return event.issue.empty()&&fits(event.time)&&fits(event.logical);
        })?delta:0;
    }
    void setScriptSelection(std::size_t track,std::optional<std::size_t> current,Tick position,Tick anchor,
            std::optional<ScriptRoutineGroup> group={},bool emptyCell=false){
        editor.clearSelection(false);
        editor.kind_=Selection::scriptCall;
        editor.event_=std::pair(track,current.value_or(SIZE_MAX));
        editor.cursor=position;
        editor.scriptRoutineAnchor_=anchor;
        editor.scriptRoutineGroup_=std::move(group);
        if(emptyCell)editor.emptyScriptCell_=position;
        editor.notifySelection();
    }
    void selectScriptRange(const dm::ScriptTrack& track,Tick at){
        const auto& view=editor.document->segment();
        const auto meter=dm::trackMeter(view,track.index);
        const auto beat=meter.boundaryAtOrBefore(at,music::Pulse::beat);
        const auto anchor=editor.selectedScriptTrack()==&track?editor.scriptRoutineAnchor_.value_or(beat):beat;
        const auto [first,last]=std::minmax(anchor,beat);
        ScriptRoutineGroup selection{{},editor.document->revision(),false,std::pair{first,nextBeat(meter,last)}};
        for(std::size_t i=0;i<track.events.size();++i){
            const auto cell=dm::scriptStartBeat(meter,track.events[i].time,view.length);
            if(cell>=selection.range->first&&cell<selection.range->second)selection.events.push_back(i);
        }
        setScriptSelection(track.index,{},at,anchor,std::move(selection));
    }
    void beginScriptSelection(PointerInput::Modifiers modifiers,const dm::ScriptTrack& track,Tick at,
            const std::optional<StripItemHit>& hit){
        const auto& view=editor.document->segment();
        const auto meter=dm::trackMeter(view,track.index);
        const auto beat=hit?hit->item.anchor:meter.boundaryAtOrBefore(at,music::Pulse::beat);
        const auto item=hit?std::optional(hit->item.index):scriptRoutineInCell(track,meter,at,view.length);
        const bool same=editor.selectedScriptTrack()==&track;
        const auto revision=editor.document->revision();
        const auto* previous=same?editor.selectedScriptRoutineGroup():nullptr;
        const auto previousItem=same&&editor.selectedScriptCall()?std::optional(editor.event_->second):std::nullopt;
        const auto arm=[&](std::vector<std::size_t> items,bool collapse){
            scriptDrag={track.index,revision,at,std::move(items),collapse?item:std::nullopt,false,beat};
            gesture=Gesture::scriptGroupMove;
        };
        if(modifiers.isShiftDown()){
            if(item){
                selectScriptRange(track,at);
                arm(editor.selectedScriptRoutineGroup()->events,false);
            }else{
                scriptDrag={track.index,revision,at,{},std::nullopt,true};
                gesture=Gesture::scriptSelection;
            }
            return;
        }
        if(modifiers.isCommandDown()){
            auto selection=previous?*previous:ScriptRoutineGroup{{},revision,false};
            if(!previous&&previousItem)selection.events.push_back(*previousItem);
            const bool inRange=selection.wholeRow||(selection.range&&beat>=selection.range->first&&beat<selection.range->second);
            auto marker=std::ranges::lower_bound(selection.toggledBeats,beat);
            const bool marked=marker!=selection.toggledBeats.end()&&*marker==beat;
            const auto choices=scriptRoutinesIn(track,meter,beat,view.length);
            const bool chosen=std::ranges::any_of(choices,[&](auto index){return selectedContains(selection.events,index);});
            const bool remove=(inRange!=marked)||chosen;
            if(remove)std::erase_if(selection.events,[&](auto index){return selectedContains(choices,index);});
            else if(item)selection.events.insert(std::ranges::lower_bound(selection.events,*item),*item);
            const bool mark=(remove?false:!item||inRange)!=inRange;
            if(mark&&!marked)selection.toggledBeats.insert(marker,beat);
            else if(!mark&&marked)selection.toggledBeats.erase(marker);
            const auto single=selection.events.size()==1?std::optional(selection.events.front()):std::nullopt;
            const auto anchor=same?editor.scriptRoutineAnchor_.value_or(beat):beat;
            setScriptSelection(track.index,single,at,anchor,std::move(selection));
            return;
        }
        if(item&&previous&&selectedContains(previous->events,*item)){
            arm(previous->events,!modifiers.isAltDown());
            return;
        }
        setScriptSelection(track.index,item,item?track.events[*item].time:timedPosition(at,Selection::scriptCall,meter),beat,{},!item);
        if(item&&(hit||item==previousItem||modifiers.isAltDown()))arm({*item},false);
        else gesture=Gesture::scriptSelection;
    }
    void cancelScriptDrag(){
        if(gesture!=Gesture::scriptGroupMove&&gesture!=Gesture::scriptSelection)return;
        scriptGroupPreview=0;
        scriptDrag={};
        gesture=Gesture::none;
        stripPointerDragging=false;
        notePointer_.reset();
    }
    void setTriggerSelection(std::size_t track,std::vector<std::size_t> items,Tick position,Tick anchor){
        editor.clearSelection(false);
        editor.kind_=Selection::segmentRef;
        editor.cursor=position;
        editor.event_=std::pair(track,items.size()==1?items.front():SIZE_MAX);
        if(items.size()!=1){
            const auto highlight=items.empty()?TriggerCellHighlight::beat:TriggerCellHighlight::none;
            editor.segmentTriggerCell_=Timeline::SegmentTriggerCell{position,highlight};
            editor.selectedSegmentTriggers_=std::move(items);
        }
        editor.segmentTriggerRangeAnchor_=anchor;
        editor.notifySelection();
    }
    void beginTriggerSelection(PointerInput::Modifiers modifiers,std::size_t index,Tick clicked,
            const std::optional<StripItemHit>& hit){
        const auto& view=editor.document->segment();
        const auto found=std::ranges::find(view.triggers,index,&dm::SegmentTriggerTrack::index);
        if(found==view.triggers.end())return;
        const auto& track=*found;
        const auto map=dm::trackMeter(view,index);
        const auto cell=timingCell(map,hit?hit->item.anchor:clicked,music::Pulse::beat);
        const auto choices=segmentTriggersIn(track,cell);
        const bool same=editor.selectedSegmentRefTrack()==&track;
        std::vector<std::size_t> previous;
        if(same){
            previous=editor.selectedSegmentTriggers_;
            if(editor.selectedSegmentRef())previous.push_back(editor.event_->second);
        }
        const auto selected=std::ranges::find_if(choices,[&](auto item){return selectedContains(previous,item);});
        const auto front=editor.segmentTriggerFront(index,cell.first);
        const auto current=hit?hit->item.index:selected!=choices.end()?*selected:
            front&&selectedContains(choices,*front)?*front:choices.empty()?SIZE_MAX:choices.front();
        auto anchor=cell.first;
        std::optional<std::size_t> clickSelection;
        std::vector<std::size_t> items;
        if(modifiers.isShiftDown()){
            anchor=same?editor.segmentTriggerRangeAnchor_.value_or(0):0;
            const auto [first,last]=std::minmax(anchor,cell.first);
            const auto end=timingCell(map,last,music::Pulse::beat).second;
            for(std::size_t i=0;i<track.events.size();++i)
                if(track.events[i].logical>=first&&track.events[i].logical<end)items.push_back(i);
        }else if(modifiers.isCommandDown()){
            items=std::move(previous);
            if(current!=SIZE_MAX){
                const auto at=std::ranges::lower_bound(items,current);
                if(at!=items.end()&&*at==current)items.erase(at);
                else items.insert(at,current);
            }
        }else if(selected!=choices.end()&&previous.size()>1){
            items=std::move(previous);
            if(!modifiers.isAltDown())clickSelection=current;
        }else if(current!=SIZE_MAX)items.push_back(current);
        if(!items.empty()){
            gesture=Gesture::triggerSelection;
            if(current!=SIZE_MAX&&track.issue.empty()&&!modifiers.isCommandDown()&&
                (hit||selected!=choices.end()||modifiers.isShiftDown()||modifiers.isAltDown()))
                triggerDrag={index,editor.document->revision(),cell.first,items,clickSelection};
        }
        setTriggerSelection(index,std::move(items),clicked,anchor);
    }
    std::optional<Tick> triggerDestination(const PointerInput& e) const {
        if(triggerDrag.items.empty()||triggerDrag.revision!=editor.document->revision()||
            e.x<headerWidth()||e.x>=editor.getViewWidth()||e.y<rulerY()+rulerHeight||
            e.y>=editor.getViewPositionY()+editor.getViewHeight()-scrollHeight||
            rowAt(e.y,dm::segmentTriggerClass)!=triggerDrag.track)return {};
        const auto* track=editor.selectedSegmentRefTrack();
        if(!track||track->index!=triggerDrag.track)return {};
        const auto& view=editor.document->segment();
        const auto position=time(e.position.x);
        if(position<0||position>=view.length)return {};
        const auto map=dm::trackMeter(view,track->index);
        const auto beat=map.boundaryAtOrBefore(position,music::Pulse::beat);
        const auto delta=beat-triggerDrag.beat;
        const auto fits=[&](Tick at){return at+delta>=0&&at+delta<view.length;};
        if(!delta||!std::ranges::all_of(triggerDrag.items,[&](auto index){
            const auto& item=track->events[index];
            return item.issue.empty()&&fits(item.time)&&fits(item.logical);
        }))return {};
        return beat;
    }
    void cancelTriggerDrag(){
        if(gesture!=Gesture::triggerSelection)return;
        gesture=Gesture::none;
        triggerDrop.reset();triggerDrag={};
        stripPointerDragging=false;
        notePointer_.reset();
    }
    void showStripDragCursor(bool copy) {
        copyStripDrag=copy;
        notePointer_.reset();
    }
    void cancelStripDrag() {
        stripDrag.reset();stripPointerDragging=false;
        gesture=Gesture::none;
        notePointer_.reset();
    }
    void pointerDrag(const PointerInput& e) {
        if(editor.document->kind()!=dm::Kind::segment)return;
        if(gesture==Gesture::keyboard){
            if(auto* part=activePart();part&&part->expanded)updateKeyboardAudition(*part,e.getPosition());
            else finishKeyboardAudition();
            return;
        }
        if(gesture==Gesture::patternHeader)return;
        if(gesture==Gesture::triggerSelection){
            triggerDrop=triggerDestination(e);
            if(!triggerDrag.items.empty()&&e.mouseWasDraggedSinceMouseDown()){
                stripPointerDragging=true;
                showStripDragCursor(e.mods.isAltDown());
            }
            repaint();
            return;
        }
        if(gesture==Gesture::scriptGroupMove){
            scriptGroupPreview=scriptGroupDragDelta(e);
            if(e.mouseWasDraggedSinceMouseDown()){
                stripPointerDragging=true;
                showStripDragCursor(e.mods.isAltDown());
            }
            repaint();
            return;
        }
        if(gesture==Gesture::scriptSelection){
            if(scriptDrag.rangeOnRelease)return;
            // Keep the selected beat and use the unsnapped press position for the edit cursor.
            editor.cursor=scriptSelectionDragPosition();
            if(editor.emptyScriptCell_)editor.emptyScriptCell_=editor.cursor;
            repaint();
            return;
        }
        if(stripDrag){
            if(e.mouseWasDraggedSinceMouseDown()){
                stripDrag->destination=stripDestination(e);
                stripPointerDragging=true;
                showStripDragCursor(e.mods.isAltDown());
                repaint();
            }
            return;
        }
        if(muteStroke){
            muteStroke->last=muteStrokeEnd(e.position);
            repaint();
            return;
        }
        const auto delta=static_cast<Tick>(std::llround(e.getDistanceFromDragStartX()*ticksPerPixel()))+editor.left_-startLeft;
        if(gesture==Gesture::wave&&!originalWaves.empty()) {
            previewWaves.clear();
            const auto& original=originalWaves.front();
            const auto row=waveRowAt(e.y);
            const auto part=dm::WavePartAddress{original.address.track,original.address.part};
            const auto* lane=row&&waveLanes[*row].info.address==part?&waveLanes[*row]:nullptr;
            const auto layer=lane?waveLayerAt(*row,e.y):std::nullopt;
            if(moveWaveToDrop){
                // Only rows with a Wave have a layer name and accept a moved Music Time Wave.
                if(e.x<headerWidth()||!layer||(*layer!=original.layer
                    &&std::ranges::none_of(waveItems,[&](const auto& wave){return waveInLayer(*lane,wave,*layer);}))){
                    repaint();
                    return;
                }
            }
            std::optional<std::uint32_t> movedLayer;
            if(!resizeWave&&originalWaves.size()==1&&std::abs(e.getDistanceFromDragStartY())>=3
                &&layer&&*layer<dm::waveLayerLimit&&*layer!=original.layer)movedLayer=layer;
            if(delta||movedLayer){
                const auto span=dm::waveTimelineSpan(original,segmentTempo);
                const auto anchor=resizeWave?span.second:span.first;
                const bool unsnapped=editor.snap_==0||e.mods.isAltDown();
                const auto drop=moveWaveToDrop?time(e.position.x):anchor+delta;
                const auto target=!delta?anchor:unsnapped?drop:editor.snapped(drop,original.address.track);
                if(moveWaveToDrop&&delta&&std::ranges::any_of(waveItems,[&](const auto& item){
                    return item.address!=original.address&&waveInLayer(*lane,item,*layer)&&waveVisible(*lane,item)
                        &&waveOccupies(item,drop,target);
                })){
                    repaint();
                    return;
                }
                try {
                    auto shift=target-anchor;
                    if(!resizeWave) {
                        Tick first=INT64_MAX,last=0;
                        for(const auto& wave:originalWaves){const auto tick=dm::waveTimelineSpan(wave,segmentTempo).first;first=std::min(first,tick);last=std::max(last,tick);}
                        shift=std::min(std::max(shift,-first),std::max<Tick>(0,INT32_MAX-last));
                    }
                    if(shift||movedLayer)for(auto wave:originalWaves) {
                        const auto [begin,end]=dm::waveTimelineSpan(wave,segmentTempo);
                        if(shift)wave.placement=dm::wavePlacementAt(wave,segmentTempo,(resizeWave?end:begin)+shift,resizeWave,unsnapped);
                        if(movedLayer)wave.layer=*movedLayer;
                        previewWaves.push_back(std::move(wave));
                    }
                }catch(const std::exception&){previewWaves.clear();}
            }
        } else if(gesture==Gesture::drawParameter&&editor.param_) {
            const auto& view=editor.document->segment();
            const auto meter=dm::trackMeter(view,editor.param_->track);
            const auto pointerTime=paramDrawMaximum==echoParameterMaximum?time(e.position.x):paramStart.start+delta;
            const auto at=timedPosition(std::clamp<Tick>(pointerTime,0,view.length),Selection::parameter,meter);
            const auto value=paramValueAt(paramDrawTop,paramDrawHeight,e.position.y,paramDrawMaximum);
            if(at<paramStart.start)paramPreview=music::ParameterCurve{at,paramStart.start,value,paramStart.from,paramStart.shape};
            else if(at>paramStart.start)paramPreview=music::ParameterCurve{paramStart.start,at,paramStart.from,value,paramStart.shape};
            else paramPreview.reset();
        } else if(gesture==Gesture::editParameter&&paramEdit.mode==ParamDrag::moveGroup) {
            const auto distance=std::llround((e.position.x-start.x)*ticksPerPixel())+editor.left_-startLeft;
            const auto horizontal=std::min<Tick>(distance,editor.document->segment().length-1-paramEdit.anchor);
            const auto vertical=-double(e.position.y-start.y)*echoParameterMaximum/echoValueSpan(paramEdit.height);
            paramGroupMove=dm::clampEchoParamMove(editor.selectedParamCurveGroup(),{horizontal,vertical});
        } else if(gesture==Gesture::editParameter) {
            auto curve=paramStart;
            const auto length=static_cast<Tick>(editor.document->segment().length);
            const auto dy=e.getDistanceFromDragStartY();
            const auto endpointValue=[&](float original){
                if(dy==0)return original;
                const auto y=echoValueY(paramEdit.top,paramEdit.height,original)+dy;
                return paramValueAt(paramEdit.top,paramEdit.height,y,echoParameterMaximum);
            };
            // Retain the endpoint's offset from the pointer's grab position.
            if(paramEdit.mode==ParamDrag::start){
                if(delta&&curve.end>=0)curve.start=std::clamp<Tick>(curve.start+delta,0,std::min(curve.end,length));
                curve.from=endpointValue(curve.from);
            }else if(paramEdit.mode==ParamDrag::end){
                if(delta&&curve.start<=length)curve.end=std::clamp<Tick>(curve.end+delta,std::max<Tick>(0,curve.start),length);
                curve.to=endpointValue(curve.to);
            }else{
                const auto duration=curve.end-curve.start;
                if(delta&&duration<=length){
                    curve.start=std::clamp<Tick>(curve.start+delta,0,length-duration);
                    curve.end=curve.start+duration;
                }
                const auto minValue=std::min(curve.from,curve.to),maxValue=std::max(curve.from,curve.to);
                // One offset keeps the curve's value span at the limits and lets imported values move toward the range.
                const auto shift=std::clamp(-double(dy)*echoParameterMaximum/echoValueSpan(paramEdit.height),
                    std::min(0.0,-double(minValue)),std::max(0.0,double(echoParameterMaximum)-maxValue));
                curve.from=static_cast<float>(curve.from+shift);
                curve.to=static_cast<float>(curve.to+shift);
                paramGroupMove={curve.start-paramStart.start,shift};
            }
            if(curve==paramStart)paramPreview.reset();
            else paramPreview=curve;
        } else if(gesture==Gesture::timedEvent&&editor.event_&&editor.document->segment().length>0) {
            const auto& view=editor.document->segment();
            const auto map=dm::trackMeter(view,editor.event_->first);
            const auto at=std::clamp<Tick>(originalTimedPosition+delta,0,view.length-1);
            previewTimedPosition=timedPosition(at,editor.kind_,map);
            if(const auto* curve=editor.selectedParamCurve()){
                const auto duration=curve->end-curve->start;
                if(duration>view.length)previewTimedPosition.reset();
                else previewTimedPosition=std::min(*previewTimedPosition,view.length-duration);
            }
        } else if(gesture==Gesture::notes&&!originalNotes.empty()) {
            const auto* row=activePart();
            if(!row)return;
            noteDropLane=ccAtNoteDrop(*row,e.position);
            if(inNoteDragArea(*row,e.position)){
                const auto pointerStart=time(start.x)-editor.left_+startLeft;
                previewNoteDrag(*row,pointerStart,time(e.position.x),juce::roundToInt(e.position.y-start.y),e.mods.isAltDown());
            }else previewNotes.clear();
        } else if(gesture==Gesture::drawCurve||gesture==Gesture::drawPatternCurve) {
            auto c=originalCurve;
            const auto length=editor.document->segment().length;
            // Keep the dragged width when Snap moves the curve's starting point.
            const auto draggedTicks=editor.snap_==0||gesture==Gesture::drawPatternCurve?time(e.position.x)-c.time:
                static_cast<Tick>(std::llround((e.position.x-start.x)*ticksPerPixel()))+editor.left_-startLeft;
            c.duration=std::clamp<Tick>(draggedTicks,1,std::min<Tick>(INT32_MAX,length-c.time));
            c.end=static_cast<std::int16_t>(curveValueAt(curveTop,c.controller,e.position.y,curveLaneHeight));
            c.resetDuration=std::clamp<Tick>(length-c.time-(c.controller.type==3?0:c.duration),0,INT32_MAX);
            previewCurve=c;
        } else if(gesture==Gesture::curve) {
            auto c=originalCurve;
            // The horizontal gutter participates in the drag. The body's vertical margins cancel it.
            const auto inset=curveDragHandle==CurveHandle::move?curveInset(c.controller):0;
            const auto y=e.position.y-curveTop;
            if(y<0||(inset>0&&y<=inset)||y>=curveLaneHeight-inset){
                previewCurve.reset();previewCurveGroup.clear();repaint();return;
            }
            const auto minimumTime=std::max<Tick>(INT32_MIN,Tick(INT32_MIN)+c.offset);
            const auto maximumTime=std::min<Tick>(INT32_MAX,Tick(INT32_MAX)+c.offset);
            const Tick minimumDuration=c.shape==1?0:1;
            const auto endpointValue=[&](std::int16_t value){
                const auto dy=e.getDistanceFromDragStartY();
                return dy==0?value:static_cast<std::int16_t>(curveValueAt(curveTop,c.controller,curveY(curveTop,c.controller,value,curveLaneHeight)+dy,curveLaneHeight));
            };
            if(curveDragHandle==CurveHandle::start){
                const auto end=c.time+c.duration;
                c.time=std::clamp(c.time+delta,std::max(minimumTime,end-INT32_MAX),std::min(maximumTime,end-minimumDuration));
                c.duration=end-c.time;
                c.start=endpointValue(c.start);
            }else if(curveDragHandle==CurveHandle::end){
                auto end=c.time+c.duration+delta;
                if(c.controller.type==3&&delta){
                    // Match the observed PBend resize by converting the displayed rectangle's edges to ticks.
                    const auto step=ticksPerPixel();
                    const auto pixelTime=[&](Tick tick,int movement){
                        const auto pixel=std::round((tick-startLeft)/step)+movement;
                        return startLeft+static_cast<Tick>(std::llround(pixel*step));
                    };
                    end=pixelTime(c.time+c.duration,e.getDistanceFromDragStartX())+editor.left_-startLeft;
                    c.time=std::clamp(pixelTime(c.time,0),minimumTime,maximumTime);
                }
                c.duration=std::clamp<Tick>(end-c.time,minimumDuration,INT32_MAX);
                c.end=endpointValue(c.end);
            }else{
                auto shift=delta==0||e.mods.isAltDown()?delta:editor.snapped(c.time+delta,editor.track_)-c.time;
                auto minShift=minimumTime-c.time,maxShift=maximumTime-c.time;
                for(const auto& ref:originalCurveGroup){
                    const auto& curve=ref.curve;
                    minShift=std::max(minShift,std::max<Tick>(INT32_MIN,Tick(INT32_MIN)+curve.offset)-curve.time);
                    maxShift=std::min(maxShift,std::min<Tick>(INT32_MAX,Tick(INT32_MAX)+curve.offset)-curve.time);
                }
                if(shift)shift=minShift<=maxShift?std::clamp(shift,minShift,maxShift):0;
                const auto diff=curveValueAt(curveTop,c.controller,e.position.y,curveLaneHeight)-
                    curveValueAt(curveTop,c.controller,start.y,curveLaneHeight);
                const auto low=music::controllerMinimum(c.controller),high=music::controllerMaximum(c.controller);
                const auto translated=[&](music::Curve curve){
                    curve.time+=shift;
                    if(diff){
                        curve.start=static_cast<std::int16_t>(std::clamp(curve.start+diff,low,high));
                        curve.end=static_cast<std::int16_t>(std::clamp(curve.end+diff,low,high));
                    }
                    return curve;
                };
                previewCurveGroup.clear();
                if(!originalCurveGroup.empty()){
                    if(shift||diff)
                        for(const auto& ref:originalCurveGroup)previewCurveGroup.push_back({ref.index,translated(ref.curve)});
                    repaint();
                    return;
                }
                c=translated(c);
            }
            if(c.time!=originalCurve.time||c.duration!=originalCurve.duration||c.start!=originalCurve.start||c.end!=originalCurve.end)
                previewCurve=c;
            else previewCurve.reset();
        } else if(gesture==Gesture::curveRectangle) {
            if(const auto* row=activePart()){
                const IntRect lane(headerWidth(),curveTop,std::max(0,editor.getViewWidth()-headerWidth()),curveLaneHeight);
                lasso=boundsBetween(start,e.position).intersect(lane.toFloat());
                editor.selection_.curves.clear();
                for(const auto& ref:editor.document->segment().curves)
                    if(ref.supported&&visibleCurve(*row,editor.controller_,ref)&&
                       !curveSelectionBounds(curveTop,curveLaneHeight,ref.curve).intersect(lasso).empty())
                        editor.selection_.curves.push_back(ref.index);
            }
        } else if(gesture==Gesture::lasso) {
            editor.selection_.notes=initialSelection;
            if(const auto* row=activePart()){
                lasso=boundsBetween(start,e.position).intersect(pianoNoteArea(*row,getWidth()).toFloat());
                for(const auto& ref:editor.document->segment().notes)
                if(ref.track==row->info.track&&ref.note.channel==row->info.channel&&!bounds(*row,ref.note).intersect(lasso).empty()&&
                   !selectedContains(editor.selection_.notes,ref.index))editor.selection_.notes.push_back(ref.index);
            }
            editor.kind_=Selection::note;
        } else if(gesture==Gesture::range) {
            notePointer_.reset();
            updateRulerRange(e.position.x);
        }
        repaint();
    }
    void pointerUp(const PointerInput& e) {safely([&]{
        if(gesture==Gesture::keyboard){finishKeyboardAudition();return;}
        if(std::exchange(noteAudition,{}))editor.finishPointerAudition();
        if(stripDrag){
            stripPointerDragging=false;
            notePointer_.reset();
            finishStripDrag(e);
            pointerMove(e);
            editor.notifySelection();repaint();
            return;
        }
        if(gesture==Gesture::notes){
            auto* row=activePart();
            if(!row||!inNoteDragArea(*row,e.position)){
                const auto controller=row?ccAtNoteDrop(*row,e.position):std::nullopt;
                cancelNoteDrag();
                if(controller){
                    editor.clearSelection(false);
                    row->selectController(*controller);
                    editor.controller_=*controller;
                    editor.kind_=Selection::curve;
                    ccFocus=true;
                    editor.notifySelection();
                }
                return;
            }
        }
        if((gesture==Gesture::notes||gesture==Gesture::curve||gesture==Gesture::curveRectangle)
            &&e.mouseWasDraggedSinceMouseDown())pointerDrag(e);
        if(gesture==Gesture::scriptGroupMove){
            const bool dragged=e.mouseWasDraggedSinceMouseDown();
            const auto delta=dragged?scriptGroupDragDelta(e):0;
            auto drag=std::move(scriptDrag);
            cancelScriptDrag();
            if(delta){
                const bool copy=e.mods.isAltDown();
                auto placed=commitStripGroup(drag.track,Selection::scriptCall,drag.items,delta,copy,drag.revision);
                if(!placed.empty()){
                    const auto anchor=drag.beat+delta;
                    const auto single=placed.size()==1?std::optional(placed.front()):std::nullopt;
                    std::optional<ScriptRoutineGroup> group;
                    if(!single)group=ScriptRoutineGroup{std::move(placed),editor.document->revision(),false};
                    setScriptSelection(drag.track,single,anchor,anchor,std::move(group));
                }
            }else if(drag.revision==editor.document->revision()){
                if(dragged&&drag.items.size()==1&&editor.selectedScriptCall()){
                    selectScriptDragDestination(e);
                    editor.notifySelection();
                }else if(const auto* track=editor.selectedScriptTrack();
                    !dragged&&drag.clickSelection&&track&&track->index==drag.track){
                    const auto at=track->events[*drag.clickSelection].time;
                    const auto meter=dm::trackMeter(editor.document->segment(),track->index);
                    setScriptSelection(drag.track,drag.clickSelection,at,
                        dm::scriptStartBeat(meter,at,editor.document->segment().length));
                }
            }
            pointerMove(e);
            repaint();
            return;
        }
        if(gesture==Gesture::scriptSelection){
            if(scriptDrag.rangeOnRelease){
                const auto& tracks=editor.document->segment().scripts;
                const auto track=std::ranges::find(tracks,scriptDrag.track,&dm::ScriptTrack::index);
                if(scriptDrag.revision==editor.document->revision()&&track!=tracks.end())
                    selectScriptRange(*track,scriptDrag.press);
            }else if(e.mouseWasDraggedSinceMouseDown())selectScriptDragDestination(e);
            cancelScriptDrag();
        }
        if(gesture==Gesture::triggerSelection){
            const auto destination=e.mouseWasDraggedSinceMouseDown()?triggerDestination(e):std::nullopt;
            auto drag=std::move(triggerDrag);
            cancelTriggerDrag();
            if(destination){
                const bool copy=e.mods.isAltDown();
                auto placed=commitStripGroup(drag.track,Selection::segmentRef,drag.items,*destination-drag.beat,copy,drag.revision);
                if(!placed.empty())setTriggerSelection(drag.track,std::move(placed),time(e.position.x),*destination);
                pointerMove(e);
                return;
            }
            if(!e.mouseWasDraggedSinceMouseDown()&&drag.clickSelection){
                setTriggerSelection(drag.track,{*drag.clickSelection},time(e.position.x),drag.beat);
                return;
            }
            if(e.mouseWasDraggedSinceMouseDown()&&
            e.x>=headerWidth()&&e.x<editor.getViewWidth()&&e.y>=rulerY()+rulerHeight&&
                e.y<editor.getViewPositionY()+editor.getViewHeight()-scrollHeight){
                if(const auto* row=partAt(e.y);row&&inNoteDragArea(*row,e.position)){
                    // Select the destination Part without interpreting the release as a note edit or a seek.
                    activate(keyOf(*row));
                    editor.clearSelection(false);
                    editor.header_=row->info.track;
                    editor.kind_=Selection::note;
                    editor.sequenceSelectedByTriggerDrag_=true;
                }
            }
        }
        if(gesture==Gesture::patternHeader){
            gesture=Gesture::none;
            if(e.mouseWasDraggedSinceMouseDown()&&e.x>=0&&e.x<headerWidth()&&e.y>=rulerY()+rulerHeight){
                if(const auto key=patternHeaderAt(e.y)){
                    const auto& lane=*patternLanes.at(*key);
                    if(lane.part&&!lane.expanded){
                        clearPatternSelection(*key);
                        selectPatternHeader(*key);
                    }
                }
            }
            pointerMove(e);
            return;
        }
        if(muteStroke){
            const auto last=muteStrokeEnd(e.position);
            const auto stroke=std::exchange(muteStroke,{});
            repaint();
            if(last&&stroke->revision==editor.document->revision()){
                const auto& first=stroke->first;
                const std::array beats{std::pair{first.begin,first.end},std::pair{last->begin,last->end}};
                const auto sameBeat=first.begin==last->begin;
                editor.toggleMuteBeats(first.track,first.channel,std::span(beats).first(sameBeat?1:2),
                    sameBeat?time(e.position.x):stroke->startCursor);
            }
            return;
        }
        if(gesture==Gesture::wavePartDivider&&e.mouseWasDraggedSinceMouseDown()&&e.x>=0&&e.x<headerWidth()){
            if(const auto row=waveRowAt(e.y);row&&waveLanes[*row].info.address.part!=SIZE_MAX){
                editor.wavePart_=waveLanes[*row].info.address;
                editor.kind_=Selection::wave;
            }
        }
        if(gesture==Gesture::wave){
            if(moveWaveToDrop&&e.mouseWasDraggedSinceMouseDown())pointerDrag(e);
            if(previewWaves.empty()&&e.mouseWasClicked()&&!e.mods.isAnyModifierKeyDown())
                editor.cursor=std::clamp<Tick>(time(start.x),0,editor.document->segment().length);
            std::vector<dm::WavePosition> positions;
            std::optional<std::pair<dm::WaveAddress,std::uint32_t>> layer;
            for(std::size_t i=0;i<previewWaves.size();++i){
                const auto& wave=previewWaves[i];const auto& original=originalWaves[i];
                if(wave.placement.time!=original.placement.time||wave.placement.duration!=original.placement.duration){
                    std::optional<std::int32_t> logical;
                    if(moveWaveToDrop&&wave.placement.time!=original.placement.time){
                        const auto meter=dm::trackMeter(editor.document->segment(),wave.address.track);
                        logical=dm::waveLogicalTimeAfterMove(original,meter,wave.placement.time);
                    }
                    positions.push_back({wave.address,wave.placement.time,wave.placement.duration,logical});
                }
                if(wave.layer!=original.layer)layer=std::pair{wave.address,wave.layer};
            }
            originalWaves.clear();previewWaves.clear();gesture=Gesture::none;
            if(!positions.empty()||layer)editor.commit(resizeWave?"Resize Wave":"Move Wave Events",[&](auto& root){
                if(!positions.empty())dm::placeWavesOnTimeline(root,positions);
                if(layer)dm::setWaveItemLayer(root,layer->first,layer->second);
            });
        }
        const bool clickedNote=gesture==Gesture::notes&&previewNotes.empty();
        const bool clickedCurve=gesture==Gesture::curve&&!previewCurve;
        if((clickedNote||clickedCurve)&&e.mouseWasClicked()&&!e.mods.isAnyModifierKeyDown()){
            const auto* row=clickedNote?activePart():nullptr;
            const auto& view=editor.document->segment();
            auto end=view.length;
            if(row)end=std::max(end,sequenceEnd(*row,view,dm::trackMeter(view,row->info.track))-1);
            editor.cursor=std::clamp<Tick>(time(start.x),row?row->begin:0,end);
        }
        if(gesture==Gesture::notes&&!previewNotes.empty()){
            std::vector<dm::NoteChange> changes;
            for(const auto& [index,note]:previewNotes)changes.push_back({index,note,{}});
            previewNotes.clear();
            const auto* label=noteDragHandle==NoteHandle::velocity?"Change Note Velocity":
                noteDragHandle==NoteHandle::move?"Move Notes":"Resize Notes";
            editor.changedNotes(label,changes);
        }
        if(gesture==Gesture::curve){
            if(!previewCurveGroup.empty())editor.editSequenceCurves(std::exchange(previewCurveGroup,{}),"Move Controller Curves");
            else if(previewCurve){const auto c=*previewCurve;previewCurve.reset();editor.editCurve(c);}
            else if(curvePressIndex&&!e.mouseWasDraggedSinceMouseDown())editor.selection_.curves={*curvePressIndex};
            originalCurveGroup.clear();
            curvePressIndex.reset();
        }
        if(gesture==Gesture::drawCurve){
            if(auto* row=activePart())row->armedController.reset();
            if(previewCurve){const auto curve=*previewCurve;previewCurve.reset();editor.insertCurve(curve,false);}
        }
        if(gesture==Gesture::drawPatternCurve){
            gesture=Gesture::none;
            patternCurveArmed=false;
            if(const auto* lane=focusedPatternCC();lane&&previewCurve){
                const auto key=patternCC->key;
                const dm::StyleCurve value{*previewCurve,lane->visibleVariations};
                previewCurve.reset();
                std::optional<std::size_t> inserted;
                editPatternPart(key,"Draw Pattern Curve",[&](auto& payload,auto part){
                    inserted=dm::insertStyleCurve(payload,part,value);
                });
                if(inserted&&patternCC&&patternCC->key==key)patternCC->curve=inserted;
            }
            editor.notifySelection();
        }
        if(gesture==Gesture::drawParameter){
            if(e.mouseWasDraggedSinceMouseDown())pointerDrag(e);
            gesture=Gesture::none;
            if(const auto value=std::exchange(paramPreview,{}))editor.insertParamCurve(*value);
        }
        if(gesture==Gesture::editParameter){
            const bool dragged=e.mouseWasDraggedSinceMouseDown();
            if(dragged)pointerDrag(e);
            gesture=Gesture::none;
            const auto groupMove=std::exchange(paramGroupMove,{});
            const auto value=std::exchange(paramPreview,{});
            if(paramEdit.revision==editor.document->revision()&&editor.param_==paramEdit.address){
                if(!dragged&&paramEdit.toggle){
                    auto indices=editor.paramCurveSelection();
                    std::erase(indices,*paramEdit.toggle);
                    const bool empty=indices.empty();
                    editor.setParamCurveSelection(std::move(indices));
                    if(empty)editor.paramProperties_=ParamProperties::clearedCurve;
                }else if(paramEdit.mode==ParamDrag::moveGroup&&(groupMove.ticks||groupMove.value)){
                    editor.moveSelectedParamCurves(groupMove,paramEdit.anchor,paramEdit.toggle.has_value());
                }else if(const auto* selected=editor.selectedParamCurve();value&&selected&&*selected==paramStart&&
                    editor.event_->second==paramEdit.index){
                    const auto discardEndDrag=paramEdit.mode==ParamDrag::end&&
                        (e.position.x>=paramSummaryBody(paramEdit.top,editor.document->segment().length).getRight()||
                         e.position.y>echoValueY(paramEdit.top,paramEdit.height,0.0));
                    if(paramEdit.mode==ParamDrag::move&&dm::editableEchoCurve(*selected)&&
                       dm::echoParameter(editor.selectedParamObject()->target,*editor.selectedParamLane()))
                        editor.moveSelectedParamCurves(groupMove,paramEdit.anchor,paramEdit.toggle.has_value());
                    else if(!discardEndDrag)editor.editParamCurve(*value,paramEdit.anchor,
                        paramEdit.mode==ParamDrag::move?"Move Parameter Curve":"Parameter Curve Properties");
                }
            }
        }
        if(gesture==Gesture::timedEvent&&previewTimedPosition) {
            const auto at=*previewTimedPosition;previewTimedPosition.reset();gesture=Gesture::none;
            if(const auto* parameter=editor.selectedParamCurve();parameter&&parameter->start!=at){
                auto moved=*parameter;moved.end+=at-moved.start;moved.start=at;editor.editParamCurve(moved);
            }
        }
        originalNotes.clear();gesture=Gesture::none;pointerMove(e);editor.notifySelection();repaint();
    });}
    std::optional<Cursor> parameterPointerAt(sequence::Point point) const {
        const auto position=roundedPoint(point);
        if(parameterCrosshairAt(position))return Cursor::crosshair;
        if(position.y<rulerY()+rulerHeight)return {};
        const auto& view=editor.document->segment();
        const auto* row=paramRowAt(position.y);
        if(!row||!row->echo||!row->expanded||!paramValueAreaContains(*row,position,view.length))return {};
        if(armedParam==row->address)return Cursor::arrow;
        if(const auto endpoint=echoParamEndpointAt(*row,point))return paramDragCursor(*endpoint);
        const auto& object=paramTrack(view,row->address.track)->objects[row->address.object];
        const auto hit=hitEchoParameterCurve(*row,object.parameters[row->address.parameter],point);
        return hit&&hit->inFrame?paramDragCursor(ParamDrag::move):Cursor::arrow;
    }
    std::optional<Cursor> sequenceCurvePointerAt(const Part& part,sequence::Point point) const {
        const auto position=roundedPoint(point);
        if(position.x<headerWidth()||position.x>=getWidth())return {};
        const auto lane=part.laneAt(position.y);
        if(!lane)return {};
        const auto curve=hitCurve(part,*lane,point);
        if(!curve)return {};
        const auto handle=curveMotionHandle(part.laneTop(*lane),part.laneHeight(*lane),curve->curve,point);
        return handle?curveCursor(*handle):Cursor::arrow;
    }
    void pointerMove(const PointerInput& e) {
        if(editor.document->kind()!=dm::Kind::segment)return;
        if(hitStripItem(e.getPosition())){
            notePointer_.reset();
            return;
        }
        if(const auto cursor=parameterPointerAt(e.position)){
            notePointer_.reset();
            return;
        }
        if(const auto* part=e.y>=rulerY()+rulerHeight?partAt(e.y):nullptr;part&&part->expanded){
            if(const auto hit=hitNote(*part,e.position)){
                setNotePointer(hit->handle);
                return;
            }
            if(const auto cursor=sequenceCurvePointerAt(*part,e.position)){
                notePointer_.reset();
                return;
            }
        }
        notePointer_.reset();
    }
    bool waveResizeHandleAt(sequence::Point point) const {
        const auto row=waveRowAt(juce::roundToInt(point.y));
        const auto* item=row?hitWave(point,*row):nullptr;
        const bool multiple=item&&editor.waves_.size()>1&&selectedContains(editor.waves_,item->address);
        return item&&!multiple&&atWaveHandle(point,*item);
    }
    bool wheelOverContent(IntPoint point,float x,float y,bool shift) {
        if(shift||std::abs(x)>std::abs(y)){
            const auto delta=x?x:y;
            if(delta){editor.left_+=delta>0?-768:768;sync();}
            return true;
        }
        auto* row=point.y>=rulerY()+rulerHeight?partAt(point.y):nullptr;
        if(row&&row->expanded&&point.y<row->pianoBottom()&&(point.x>=headerWidth()||point.y>=row->pianoTop())&&y){
            row->topPitch=std::clamp(row->topPitch+(y>0?1:-1),0,127);
            positionControls();
            return true;
        }
        return false;
    }
    bool nativeTimelineWheel(IntPoint point,float x,float y,bool shift) {
        return wheelOverContent(point,x,y,shift)||editor.controlLayout_->scrollWheel(x,y,false);
    }
    IntPoint getMouseXYRelative() const {
        using Window=desktop::NativeAppKitWindow;
        auto* host=editor.directEditorView();
        if(!host)return {};
        const auto point=desktop::sequence::roundedPoint(Window::viewPointFromScreen(host,Window::pointerScreenPosition()));
        return {point.x,point.y+editor.getViewPositionY()};
    }
    IntPoint pointOnScreen(IntPoint point) const {
        const auto screen=desktop::NativeAppKitWindow::viewBoundsOnScreen(editor.directEditorView(),
            {static_cast<float>(point.x),static_cast<float>(point.y-editor.getViewPositionY()),1,1});
        const auto rounded=desktop::sequence::roundedPoint(screen.origin());
        return {rounded.x,rounded.y};
    }
    bool handleTimelineKey(desktop::KeyStroke key) {
        key.character=static_cast<char16_t>(juce::CharacterFunctions::toUpperCase(key.character));
        if(editor.document->kind()!=dm::Kind::segment)return false;
        if(key.character==escapeKey&&gesture==Gesture::keyboard){
            finishKeyboardAudition();
            return true;
        }
        if(const auto* track=editor.selectedScriptTrack();track&&!editor.header_&&
            key.character==f10Key&&key.shift){
            auto at=editor.scriptEditTime();
            if(const auto* event=editor.selectedScriptCall();event&&!track->referenceTime){
                const auto& segment=editor.document->segment();
                const auto meter=dm::trackMeter(segment,track->index);
                at=std::max(event->time,dm::scriptStartBeat(meter,event->time,segment.length));
            }
            const auto x=std::clamp(gridX(at),headerWidth(),std::max(headerWidth(),editor.getViewWidth()-1));
            scriptCellMenu(pointOnScreen({x,rowY(track->index,dm::scriptTrackClass)+6}),editor.scriptEditTime());
            return true;
        }
        const auto insertKey=(isInsertKey(key)&&key.unmodified());
        const auto stripInsertKey=isOptionReturn(key);
        if(const auto* lane=focusedPatternSwitch()){
            if(insertKey||stripInsertKey){
                insertPatternSwitch(0);return true;
            }
            if(key.character==f10Key&&key.shift){
                showPatternSwitchMenu(pointOnScreen({
                    std::max(headerWidth(),gridX(editor.cursor)),lane->switchTop()+6}));return true;
            }
        }
        if(focusedPatternCC()){
            if(insertKey||stripInsertKey){armPatternCurve();return true;}
            if(key.character==f10Key&&key.shift){
                const auto& lane=*focusedPatternCC();
                showPatternCCMenu(pointOnScreen({std::max(headerWidth(),gridX(editor.cursor)),
                    patternControllerTop(lane,patternCC->controller)+16}));
                return true;
            }
            if(patternCurveArmed&&key.character==escapeKey){
                patternCurveArmed=false;previewCurve.reset();gesture=Gesture::none;
                editor.notifySelection();return true;
            }
        }
        if(const auto pattern=selectedPatternPart()){
            const auto& lane=*patternLanes.at(*pattern);
            if(key.character==f10Key&&key.shift){
                showPatternMenu(*pattern,pointOnScreen({2,lane.y}));
                return true;
            }
            if(isReturnKey(key)&&key.shift&&key.option&&!key.control&&!key.command){
                showPatternPartDisplay(*pattern);
                return true;
            }
            if(insertKey||stripInsertKey){
                insertPatternNote(*pattern);
                return true;
            }
        }
        if(key.character==escapeKey&&muteStroke){
            muteStroke.reset();repaint();return true;
        }
        if(key.character==escapeKey&&gesture==Gesture::triggerSelection){
            cancelTriggerDrag();repaint();return true;
        }
        if(key.character==escapeKey&&gesture==Gesture::patternHeader){
            gesture=Gesture::none;return true;
        }
        if(key.character==escapeKey&&(gesture==Gesture::drawParameter||armedParam)){
            cancelParameterDraw();
            return true;
        }
        if(key.character==escapeKey&&gesture==Gesture::editParameter){
            paramPreview.reset();
            paramGroupMove={};
            gesture=Gesture::none;
            notePointer_.reset();
            repaint();return true;
        }
        if(key.character==escapeKey&&gesture==Gesture::wave){
            originalWaves.clear();previewWaves.clear();gesture=Gesture::none;repaint();return true;
        }
        if(key.character==escapeKey&&gesture==Gesture::timedEvent){
            if(stripDrag)cancelStripDrag();
            previewTimedPosition.reset();gesture=Gesture::none;repaint();return true;
        }
        if(key.character==escapeKey&&(gesture==Gesture::scriptGroupMove||gesture==Gesture::scriptSelection)){
            cancelScriptDrag();repaint();return true;
        }
        if(key.character==escapeKey&&(gesture==Gesture::curve||gesture==Gesture::drawCurve||
            gesture==Gesture::curveRectangle)){
            cancelCurveDrag();return true;
        }
        if(key.character==escapeKey&&(gesture==Gesture::notes||gesture==Gesture::lasso)){
            if(gesture==Gesture::lasso){
                editor.selection_.notes=lassoPreviousSelection;
                editor.statusNoteIndex_=lassoPreviousNoteIndex;
                editor.kind_=editor.selection_.notes.empty()?Selection::trackHeader:Selection::note;
            }
            cancelNoteDrag();
            gesture=Gesture::none;
            notePointer_.reset();
            editor.notifySelection();return true;
        }
        if(key.character==escapeKey&&
            (!editor.pastedTrackRange_.notes.empty()||!editor.pastedTrackRange_.markers.empty())){
            editor.clearSelection();
            return true;
        }
        if(key.control&&!key.command&&!key.option){
            const auto code=key.character;
            for(const auto& choice:snapChoices)
                if(choice.shortcut!=0&&code==choice.shortcut){
                    selectSnap(choice.id);return true;
                }
        }
        if(editor.wavePart_&&editor.addWavePart&&isReturnKey(key)&&key.shift&&key.option&&!key.control&&!key.command){
            safely([&]{editor.addWavePart(editor.wavePart_->track);});
            return true;
        }
        if(stripInsertKey&&ccFocus){
            if(auto* row=activePart();row&&row->lanesOpen()){armCurve(*row);return true;}
        }
        if(isInsertKey(key)&&editor.kind_==Selection::chordMapRef){
            safely([&]{editor.insertChordMapReference();});return true;
        }
        if((insertKey||stripInsertKey)&&editor.kind_==Selection::styleRef){
            safely([&]{editor.insertStyleRef();});return true;
        }
        if(editor.selectedChordTrack()&&key.character==f10Key&&key.shift&&!key.option&&!key.control&&!key.command){
            const auto y=rowY(editor.selectedChordTrack()->index,dm::chordTrackClass);
            const auto x=editor.header_?headerWidth()/2:std::max(headerWidth(),gridX(editor.cursor));
            editor.showChordMenu(screenPosition(pointOnScreen({x,y+18})));
            return true;
        }
        if(isInsertKey(key)&&editor.selectedTimingTrack()){
            const auto id=editor.kind_==Selection::tempo?editInsertTempo:editInsertMeter;
            if(editor.canCommand(id,{}))safely([&]{
                if(id==editInsertTempo)editor.insertTempo(editor.selectedTimingTrack());
                else editor.insertMeter(editor.selectedTimingTrack());
            });
            return true;
        }
        if(isInsertKey(key)&&editor.kind_==Selection::command){
            if(editor.canCommand(editInsertCommand,{}))safely([&]{editor.insertCommand();});
            return true;
        }
        if(editor.kind_==Selection::signpost&&(insertKey||stripInsertKey)){
            if(!editor.selectedSignpost()&&editor.cursor>=0&&editor.cursor<editor.document->segment().length)
                safely([&]{editor.insertSignpost();});
            return true;
        }
        if(key.unmodified()&&(key.character==u'I'||key.character==u'O')){
            zoomTime(key.character==u'I');
            return true;
        }
        if(isInsertKey(key)&&editor.kind_==Selection::lyric){
            if(editor.canCommand(editInsertLyric,{}))safely([&]{editor.insertLyric();});
            return true;
        }
        if((isInsertKey(key)||stripInsertKey)&&editor.kind_==Selection::marker){
            if(editor.canCommand(editInsertMarker,{}))safely([&]{editor.insertMarker();});
            return true;
        }
        if(editor.wavePart_&&key.unmodified()){
            if(key.character==u'A'||key.character==u'Z'){
                const auto part=*editor.wavePart_;
                if(const auto row=laneIndices.find({part.track,part.part});row!=laneIndices.end())
                    zoomWaveLayers(waveLanes[row->second],key.character==u'A');
                return true;
            }
        }
        if(stripInsertKey&&editor.wavePart_){
            const auto at=*editor.wavePart_;
            if(const auto row=laneIndices.find({at.track,at.part});row!=laneIndices.end()){
                const auto& lane=waveLanes[row->second];
                const auto layer=lane.expanded?waveInsertLayer:std::nullopt;
                const auto tick=std::max<Tick>(0,editor.snapped(editor.cursor,at.track));
                if(editor.cursor>=editor.document->segment().length)return true;
                if(const auto mask=waveInsertMask(lane,layer,tick))
                    safely([&]{editor.insertEmptyWave(at,*layer,mask,tick);});
            }
            return true;
        }
        const auto sequenceInsertKey=insertKey||stripInsertKey;
        if(sequenceInsertKey&&activePart()&&editor.canCommand(editInsertNote,{})){
            safely([this]{insertNote();});return true;
        }
        if(key.character==upKey||key.character==downKey){
            const bool unmodified=key.unmodified();
            if(unmodified&&(editor.rulerSelected_||editor.kind_==Selection::meter))return true;
            if(auto* row=activePart()){
                const auto direction=key.character==upKey?1:-1;
                if(unmodified&&row->expanded&&editor.kind_==Selection::note&&!ccFocus)
                    row->cursorPitch=std::clamp(row->cursorPitch+direction,0,127);
                row->topPitch=std::clamp(row->topPitch+direction,0,127);
                positionControls();return true;
            }
        }
        if(key.character==leftKey||key.character==rightKey){
            const auto direction=key.character==leftKey?-1:1;
            const auto at=editor.scriptEditTime();
            const auto* script=editor.selectedScriptTrack();
            const bool scriptMeasureStep=key.control&&!key.shift&&!key.option&&!key.command&&
                script&&!editor.header_&&!script->referenceTime&&script->issue.empty();
            const auto pulse=scriptMeasureStep?std::optional{music::Pulse::measure}:snapPulse(editor.snap_);
            auto target=at+direction*(key.option?1:std::max<Tick>(1,editor.snap_));
            if(!key.option&&pulse){
                const auto& view=editor.document->segment();
                const auto track=scriptMeasureStep?script->index:editor.track_;
                const auto meter=editor.rulerSelected_||track==SIZE_MAX?music::MeterMap(view.meters):dm::trackMeter(view,track);
                const auto* part=activePart();
                const bool sequenceCursor=key.unmodified()&&editor.kind_==Selection::note&&
                    !ccFocus&&part&&part->expanded;
                if(sequenceCursor){
                    const auto [begin,end]=timingCell(meter,at,*pulse);
                    const auto [nextBegin,nextEnd]=timingCell(meter,direction<0?begin-1:end,*pulse);
                    // The cursor keeps its relative position even when the adjacent cell has a different length.
                    target=nextBegin+(at-begin)*(nextEnd-nextBegin)/(end-begin);
                }else if(*pulse==music::Pulse::grid||scriptMeasureStep){
                    const auto base=at+(direction<0?-1:0);
                    const auto interval=meter.boundaryAtOrAfter(base+1,*pulse)-meter.boundaryAtOrBefore(base,*pulse);
                    target=at+direction*interval;
                }else target=direction<0?meter.boundaryAtOrBefore(at-1,*pulse):meter.boundaryAtOrAfter(at+1,*pulse);
            }
            const auto previous=editor.cursor;
            editor.cursor=std::clamp<Tick>(target,0,editor.document->segment().length);
            if(editor.emptyScriptCell_)editor.emptyScriptCell_=editor.cursor;
            updatePartInstruments();
            if(editor.cursor!=previous&&!editor.playhead_)revealEditCursor();
            repaint();return true;
        }
        return false;
    }
private:
    static constexpr int minimumHeaderWidth=trackHeaderLeft+2*pitchRail+2*desktop::timelineHeaderRuleWidth;
    int constrainedHeaderWidth(int width) const {
        const auto available=std::min(getWidth(),editor.getWidth()-editor.getScrollBarThickness());
        const auto minimumScoreWidth=sequenceToggleWidth+sequenceToggleRightInset+timelineRuleWidth;
        return std::clamp(width,minimumHeaderWidth,std::max(minimumHeaderWidth,available-minimumScoreWidth));
    }
    int headerWidth() const {return constrainedHeaderWidth(preferredHeaderWidth);}
    int trackHeaderRight() const {return headerWidth()-desktop::timelineHeaderRuleWidth;}
    void setTrackHeaderWidth(int width) {
        const auto constrained=constrainedHeaderWidth(width);
        if(constrained==headerWidth())return;
        preferredHeaderWidth=constrained;
        sync();
    }
    void setSequencePianoHeight(Part& row,int height) {
        height=std::clamp(height,minimumPianoStripHeight,row.maximumPianoHeight());
        if(height==row.visiblePianoHeight())return;
        row.preferredPianoHeight=height;
        relayoutTrackHeights();
    }
    void setSequenceControllerHeight(Part& row,music::Controller controller,int height) {
        height=std::clamp(height,minimumControllerLaneHeight,maximumControllerLaneHeight);
        if(height==row.controllerHeight(controller))return;
        row.controllerLaneHeights[choiceForController(controller)]=height;
        relayoutTrackHeights();
    }
    void setPatternPianoHeight(PatternLane& lane,int height) {
        height=std::clamp(height,minimumPianoStripHeight,PatternLane::maximumPianoHeight);
        if(height==lane.pianoHeight)return;
        lane.pianoHeight=height;
        relayoutTrackHeights();
    }
    void setPatternControllerHeight(PatternLane& lane,music::Controller controller,int height) {
        height=std::clamp(height,minimumControllerLaneHeight,maximumControllerLaneHeight);
        if(height==lane.controllerHeight(controller))return;
        lane.controllerLaneHeights[choiceForController(controller)]=height;
        relayoutTrackHeights();
    }
    void relayoutTrackHeights() {
        layoutTracks();
        setSize(getWidth(),std::max(minimumHeight(),editor.getMaximumVisibleHeight()));
        positionControls();
        editor.layoutVerticalScrollBar();
        repaint();
    }
    IntRect keyboardArea(const Part& row) const {
        return {trackHeaderLeft,row.pianoTop(),trackHeaderRight()-pitchRail-trackHeaderLeft,row.visiblePianoHeight()};
    }
    IntRect pianoNoteArea(const Part& row,int viewportWidth) const {
        return {headerWidth(),row.y,std::max(0,viewportWidth-headerWidth()),row.pianoBottom()-row.y};
    }

    Timeline& editor;
    desktop::sequence::IntPoint size_;
    class TimeZoomFace final {
    public:
        explicit TimeZoomFace(Canvas& canvas)
            : input_({TRANS("Zoom Timeline In").toStdString(),TRANS("Zoom Timeline Out").toStdString()},
                     [&canvas](bool increase) { canvas.zoomTime(increase); }, [this] { redraw(); }) {}

        void place(void* host, desktop::sequence::IntRect frame, std::array<bool,2> enabled) {
            if (!host || frame.isEmpty()) {
                detach();
                return;
            }

            const auto size = frame.withZeroOrigin().toFloat();
            const bool changed=!view_.attached() || size!=bounds_ || enabled!=enabled_;
            if (changed) {
                bounds_=size;
                enabled_=enabled;
                auto area=bounds_;
                faces_[1]=area.removeFromRight(scrollHeight);
                faces_[0]=area;
            }
            view_.attach(host,frame.toFloat());
            std::array<desktop::AppKitZoomButtons::Placement,2> placement;
            for (std::size_t index=0; index<faces_.size(); ++index) {
                const auto bounds=faces_[index].translated(frame.toFloat().origin());
                placement[index]={bounds,bounds,enabled_[index]};
            }
            input_.attach(host,placement);
            if (changed) redraw();
        }

        void detach() {
            input_.detach();
            view_.detach();
        }

    private:
        void redraw() { if (view_.attached()) view_.invalidate(bounds_); }

        desktop::sequence::Rect bounds_;
        std::array<desktop::sequence::Rect,2> faces_;
        std::array<bool,2> enabled_{};
        desktop::sequence::View view_{[this](auto& painter) {
            for (std::size_t index=0; index<faces_.size(); ++index)
                painter.clip(faces_[index],[&] {
                    desktop::paintZoomButton(painter,faces_[index],index==0,enabled_[index],
                        input_.hovered(index),input_.pressed(index),true);
                });
        }, {"Timeline zoom unavailable",{},false,"PRODUCER_TIMELINE_ZOOM_SURFACE_FAILURE","Timeline zoom"}};
        desktop::AppKitZoomButtons input_;
    };

    class SequenceFace final {
    public:
        explicit SequenceFace(Canvas& canvas) : canvas_(canvas) {
            scorePointer_.setAccessible(false);
        }

        void place(void* host, IntRect viewport, IntRect visible) {
            viewport_=viewport;
            clip_=viewport.getIntersection(visible)-viewport.getPosition();
            if (!host || clip_.isEmpty()) {
                detach();
                return;
            }
            const auto frame=viewport-visible.getPosition();
            view_.setContentClip(clip_==viewport.withZeroOrigin()?std::nullopt:std::optional{nativeRect(clip_)});
            view_.attach(host,nativeRect(frame));
            syncNativeControls(host,frame);
        }

        void detach() {
            syncNativeControls(nullptr,{});
            view_.detach();
        }

        bool nativeActive() const { return view_.attached(); }
        bool snapshotNative(const juce::File& path) const {
            return nativeActive()&&path.getParentDirectory().createDirectory()&&view_.writePNG(path.getFullPathName().toRawUTF8());
        }
        void invalidateCanvasArea(IntRect area) {
            view_.invalidate(nativeRect(area-viewport_.getPosition()));
        }
        bool focusScore() const {return scorePointer_.focus();}
        bool scoreFocused() const {return scorePointer_.focused();}
        void rulerButtonState(std::size_t index,bool& pressed,bool& focused) const {
            if(!rulerButtons_)return;
            pressed=rulerButtons_->pressed(index);
            focused=rulerButtons_->focused(index);
        }
    private:
        struct ControlPlacement {
            void* host;
            desktop::sequence::Rect frame;
        };

        static desktop::sequence::Rect nativeRect(IntRect bounds) {
            return desktop::sequence::IntRect{bounds.getX(),bounds.getY(),bounds.getWidth(),bounds.getHeight()}.toFloat();
        }

        IntRect nativeControlClip(IntRect bounds,IntRect frame) const {
            const auto visible=clip_.getIntersection(bounds);
            return (visible.isEmpty()?IntRect{}:visible)+frame.getPosition();
        }

        void syncNativeControls(void* anchor, IntRect frame) {
            auto& divider=canvas_.headerDivider;
            const auto area=nativeControlClip(divider.getBounds()-viewport_.getPosition(),frame);
            const ControlPlacement placement{anchor,nativeRect(frame)};
            const bool native=anchor&&divider.isVisible()&&!area.isEmpty();
            if(native){
                headerDivider_.attach(anchor,nativeRect(area));
                headerDivider_.setPaneWidth(canvas_.headerWidth(),minimumHeaderWidth,
                    canvas_.constrainedHeaderWidth(std::numeric_limits<int>::max()),false);
            }else{
                headerDivider_.detach();
                headerDrag_.reset();
            }
            syncRulerButtons(anchor,frame);
            placeRulerBody(placement,frame);
            placeScoreBody(placement,frame);
            placeTrackSelectors(placement,frame);
            placeDisclosures(placement,frame);
            placeTrackBars(anchor,frame);
            placeHeightDividers(placement,frame);
            placeEmbeddedPatternRolls(placement,frame);
            placePianoHeaderButtons(placement,frame);
            placeVariations(placement,frame);
            for(const auto& [index,button]:canvas_.composeButtons)placeTimelineControl(*button,placement,frame);
            for(const auto& lane:canvas_.waveLanes)if(lane.zoomIn){
                placeTimelineControl(*lane.zoomIn,placement,frame);
                placeTimelineControl(*lane.zoomOut,placement,frame);
                if(lane.layerHeaders)for(auto& header:*lane.layerHeaders)
                    placeTimelineControl(header,placement,frame);
            }
        }

        void placeTimelineControl(auto& control, ControlPlacement placement,IntRect frame) {
            const auto area=control.getBounds()-viewport_.getPosition();
            const auto clip=nativeControlClip(area,frame)-frame.getPosition()-area.getPosition();
            auto position=nativeRect(area);
            position.x+=placement.frame.x;
            position.y+=placement.frame.y;
            auto* host=placement.host&&control.isVisible()?placement.host:nullptr;
            control.placeNativeInput(host,position,nativeRect(clip));
        }

        void placeTrackSelectors(ControlPlacement placement,IntRect frame) {
            placeTimelineControl(canvas_.rulerSelector,placement,frame);
            for(const auto& [key,selector]:canvas_.trackSelectors)placeTimelineControl(*selector,placement,frame);
        }

        void placeDisclosures(ControlPlacement placement,IntRect frame) {
            const auto place=[&](SequenceDisclosureButton& button) {placeTimelineControl(button,placement,frame);};
            for(const auto& [key,row]:canvas_.parts){
                place(row->toggle);
                place(row->ccToggle);
            }
            for(const auto& [key,lane]:canvas_.patternLanes){
                place(lane->toggle);
                place(lane->ccToggle);
                for(const auto& button:lane->extraCCToggles)place(*button);
            }
            for(const auto& [index,lane]:canvas_.muteLanes)place(*lane.toggle);
            for(const auto& lane:canvas_.waveLanes)if(lane.toggle)place(*lane.toggle);
        }

        void placeTrackBars(void* anchor,IntRect frame) {
            const auto place=[&](TimelineScrollBar& bar,std::function<void()> mousePress={}) {
                const auto bounds=bar.getBounds();
                const IntRect area{bounds.x-viewport_.getX(),bounds.y-viewport_.getY(),bounds.width,bounds.height};
                bar.placeTrackInput(anchor,nativeRect(area+frame.getPosition()),nativeRect(nativeControlClip(area,frame)),
                    std::move(mousePress));
            };
            for(const auto& [key,row]:canvas_.parts)place(row->pitch);
            for(const auto& [index,lane]:canvas_.muteLanes)place(*lane.scroll,[canvas=&canvas_]{canvas->focusTimelineInput();});
            for(const auto& lane:canvas_.waveLanes)if(lane.scroll)place(*lane.scroll);
        }

        void placeHeightDividers(ControlPlacement placement,IntRect frame) {
            const auto place=[&](auto& lane) {
                placeTimelineControl(lane.heightDivider,placement,frame);
                for(const auto& divider:lane.controllerDividers)
                    placeTimelineControl(*divider,placement,frame);
            };
            for(const auto& [key,row]:canvas_.parts)place(*row);
            for(const auto& [key,lane]:canvas_.patternLanes)place(*lane);
        }

        void placePianoHeaderButtons(ControlPlacement placement,IntRect frame) {
            const auto place=[&](PianoHeaderControls& controls){
                placeTimelineControl(controls.instrument,placement,frame);
                placeTimelineControl(controls.bandActions,placement,frame);
                placeTimelineControl(controls.zoomIn,placement,frame);
                placeTimelineControl(controls.zoomOut,placement,frame);
            };
            for(const auto& [key,row]:canvas_.parts){
                placeTimelineControl(row->header,placement,frame);
                place(row->controls);
            }
            for(const auto& [key,lane]:canvas_.patternLanes)place(lane->controls);
        }

        void placeVariations(ControlPlacement placement,IntRect frame) {
            for(const auto& [key,lane]:canvas_.patternLanes){
                placeTimelineControl(lane->all,placement,frame);
                for(auto& button:lane->variations)placeTimelineControl(button,placement,frame);
                placeTimelineControl(lane->variationChoices,placement,frame);
            }
            for(const auto& lane:canvas_.waveLanes)if(lane.variations){
                placeTimelineControl(*lane.toggleVariations,placement,frame);
                for(auto& button:*lane.variations)placeTimelineControl(button,placement,frame);
            }
        }

        void placeRulerBody(ControlPlacement placement,IntRect frame) {
            const auto header=canvas_.headerWidth();
            const IntRect area{header,0,std::max(0,viewport_.getWidth()-header),rulerHeight};
            const auto visible=nativeControlClip(area,frame)-frame.getPosition();
            if(!placement.host||visible.isEmpty()||!canvas_.editor.isEnabled()){
                rulerPointer_.detach();
                return;
            }
            auto position=nativeRect(area);
            position.x+=placement.frame.x;
            position.y+=placement.frame.y;
            rulerPointer_.attach(placement.host,position,nativeRect(visible-area.getPosition()));
        }

        void placeScoreBody(ControlPlacement placement,IntRect frame) {
            const IntRect area{trackHeaderLeft,rulerHeight,std::max(0,viewport_.getWidth()-trackHeaderLeft),
                std::max(0,viewport_.getHeight()-rulerHeight)};
            const auto visible=nativeControlClip(area,frame)-frame.getPosition();
            if(!placement.host||visible.isEmpty()||!canvas_.editor.isEnabled()){
                scorePointer_.detach();
                return;
            }
            auto position=nativeRect(area);
            position.x+=placement.frame.x;
            position.y+=placement.frame.y;
            scorePointer_.attach(placement.host,position,nativeRect(visible-area.getPosition()));
        }

        void placeEmbeddedPatternRolls(ControlPlacement placement,IntRect frame) {
            for(const auto& lane:std::views::values(canvas_.patternLanes)){
                if(!lane->roll)continue;
                const auto area = patternRollBounds(*lane) - viewport_.getPosition();
                const auto visible = (nativeControlClip(area, frame) - frame.getPosition())
                    .getIntersection(lane->expandedClip - viewport_.getPosition());
                if(lane->expandedClip.isEmpty()||!canvas_.editor.isEnabled()||!placement.host||visible.isEmpty()){
                    lane->roll->placeEmbeddedInput(nullptr,{},{});
                    continue;
                }
                auto position=nativeRect(area);
                position.x+=placement.frame.x;
                position.y+=placement.frame.y;
                lane->roll->placeEmbeddedInput(placement.host,position,nativeRect(visible-area.getPosition()));
            }
        }

        sequence::Point scorePoint(desktop::sequence::Point point) const {
            return {point.x+trackHeaderLeft,point.y+canvas_.rulerY()+rulerHeight};
        }

        PointerInput scoreEvent(desktop::AppKitEditorPointer::Event event) const {
            return {event,scorePoint(event.local)};
        }



        sequence::Point rulerPoint(desktop::sequence::Point point) const {
            return {point.x+canvas_.headerWidth(),point.y+canvas_.rulerY()};
        }

        std::array<RulerButton*,2> rulerButtons() const {return {&canvas_.clockRuler,&canvas_.measureRuler};}

        void syncRulerButtons(void* anchor,IntRect frame) {
            const auto buttons=rulerButtons();
            if(!anchor){
                rulerButtons_.reset();
                return;
            }
            if(!rulerButtons_){
                using Role=desktop::AppKitControlButtons::Role;
                const std::array titles{buttons[0]->getTitle().toStdString(),buttons[1]->getTitle().toStdString()};
                const std::array roles{Role::checkBox,Role::checkBox};
                rulerButtons_=std::make_unique<desktop::AppKitControlButtons>(titles,[this](std::size_t index){
                    const auto controls=rulerButtons();
                    canvas_.toggleRuler(*controls[index],*controls[1-index]);
                    syncRulerValues();
                },[this](std::size_t index){
                    if(nativeActive())invalidateCanvasArea(rulerButtons()[index]->getBounds());
                },false,std::nullopt,true,roles);
                for(std::size_t index=0;index<buttons.size();++index)rulerButtons_->setPreservesMouseFocus(index,true);
            }
            std::array<desktop::AppKitControlButtons::Placement,2> placement{};
            for(std::size_t index=0;index<buttons.size();++index){
                const auto* button=buttons[index];
                if(!button->isVisible())continue;
                const auto bounds=button->getBounds()-viewport_.getPosition();
                placement[index]={nativeRect(bounds+frame.getPosition()),nativeRect(nativeControlClip(bounds,frame)),
                    button->isEnabled()};
            }
            rulerButtons_->attach(anchor,placement);
            syncRulerValues();
        }

        void syncRulerValues() {
            if(!rulerButtons_)return;
            const auto buttons=rulerButtons();
            for(std::size_t index=0;index<buttons.size();++index)
                rulerButtons_->setChecked(index,buttons[index]->getToggleState());
        }

        struct HeaderDrag {float origin; int width, preferredWidth;};

        void moveHeader(float x) {
            if(headerDrag_)
                canvas_.setTrackHeaderWidth(headerDrag_->width+juce::roundToInt(x-headerDrag_->origin));
        }

        bool cancelHeaderDrag() {
            const auto drag=std::exchange(headerDrag_,{});
            if(!drag)return false;
            headerDivider_.finishTracking();
            canvas_.preferredHeaderWidth=drag->preferredWidth;
            canvas_.sync();
            return true;
        }
        Canvas& canvas_;
        std::optional<HeaderDrag> headerDrag_;
        std::unique_ptr<desktop::AppKitControlButtons> rulerButtons_;
        desktop::AppKitEditorPointer rulerPointer_{"Timeline ruler","",{
            .press=[this](auto event){
                if(!event.contextMenu)canvas_.beginNativeRulerGesture(rulerPoint(event.local),event.shift,{});
                return true;
            },
            .drag=[this](auto event){
                if(!event.contextMenu&&canvas_.gesture==Gesture::range){
                    canvas_.updateRulerRange(rulerPoint(event.local).x);
                    canvas_.repaint();
                }
            },
            .release=[this](auto event){
                if(event.contextMenu&&!event.dragged)
                    canvas_.beginNativeRulerGesture(rulerPoint(event.local),false,
                        roundedPoint({event.screen.x,event.screen.y}));
                else canvas_.endNativeRulerGesture();
            },
            .cancel=[this]{canvas_.endNativeRulerGesture();},
            .scrollAt=[this](auto point,float x,float y,bool shift){
                return canvas_.nativeTimelineWheel(roundedPoint(rulerPoint(point)),x,y,shift);
            },
            .cursor=[](auto){return Cursor::arrow;}
        }};
        desktop::AppKitEditorPointer scorePointer_{"","",{
            .press=[this](auto event){
                canvas_.pointerDown(scoreEvent(event));
                return !event.contextMenu;
            },
            .drag=[this](auto event){canvas_.pointerDrag(scoreEvent(event));},
            .release=[this](auto event){
                const auto input=scoreEvent(event);
                const Reference canvas(&canvas_);
                canvas_.pointerUp(input);
                if(canvas&&input.getNumberOfClicks()>=2)canvas->pointerDoubleClick(input);
            },
            .cancel=[this]{canvas_.handleTimelineKey({escapeKey});},
            .hitTest=[this](auto point){
                return canvas_.isScoreBodyAt(scorePoint(point));
            },
            .focusChanged=[this]{
                // AppKit completes its first-responder change after this callback.
                juce::MessageManager::callAsync([canvas=Reference(&canvas_)]{
                    if(canvas)canvas->timelineInputFocusChanged();
                });
            },
            .scrollAt=[this](auto point,float x,float y,bool shift){
                return canvas_.nativeTimelineWheel(roundedPoint(scorePoint(point)),x,y,shift);
            },
            .cursor=[this](auto event)->desktop::AppKitEditorPointer::CursorShape{
                using Cursor=desktop::AppKitEditorPointer::Cursor;
                if(canvas_.gesture!=Gesture::notes)canvas_.notePointer_.reset();
                if(canvas_.stripPointerDragging)return event.option?Cursor::copy:Cursor::closedHand;
                const auto point=scorePoint(event.local);
                if(point.x<canvas_.headerWidth()&&canvas_.gesture==Gesture::none)return Cursor::arrow;
                if(canvas_.gesture==Gesture::curve)return canvas_.curveCursor(canvas_.curveDragHandle);
                if(canvas_.gesture==Gesture::editParameter)return canvas_.paramDragCursor(canvas_.paramEdit.mode);
                if(const auto cursor=canvas_.parameterPointerAt(point))return *cursor;
                const auto y=juce::roundToInt(point.y);
                const auto* part=canvas_.partAt(y);
                if(canvas_.gesture==Gesture::notes){
                    canvas_.notePointer_=canvas_.noteDragHandle;
                }else if(part&&part->expanded&&y>=part->pianoTop()&&y<part->pianoBottom()){
                    if(const auto hit=canvas_.hitNote(*part,point))canvas_.notePointer_=hit->handle;
                }
                if(const auto handle=canvas_.notePointer_){
                    if(*handle==NoteHandle::velocity)return Cursor::verticalResize;
                    return canvas_.noteCursorAsset(*handle);
                }
                if(part&&part->expanded)if(const auto cursor=canvas_.sequenceCurvePointerAt(*part,point))
                    return *cursor;
                if(canvas_.hitStripItem(roundedPoint(point)))
                    return event.option?Cursor::copy:Cursor::openHand;
                if((canvas_.gesture==Gesture::wave&&canvas_.resizeWave)||canvas_.waveResizeHandleAt(point))
                    return Cursor::horizontalResize;
                return Cursor::arrow;
            },
            .captureMouseRelease=true,
            .keyStroke=[this](auto key){return canvas_.appKitTimelineKey(key);}
        },true};
        desktop::AppKitPaneControl headerDivider_{desktop::AppKitPaneControl::Kind::editorDivider,{
            .begin=[this](auto point){headerDrag_=HeaderDrag{point.x,canvas_.headerWidth(),canvas_.preferredHeaderWidth};},
            .move=[this](auto point){moveHeader(point.x);},
            .end=[this](auto point){moveHeader(point.x);headerDrag_.reset();},
            .cancel=[this]{return cancelHeaderDrag();},
            .resize=[this](int width){canvas_.setTrackHeaderWidth(width);}
        },"Track header width"};
        IntRect viewport_,clip_;
        desktop::sequence::View view_{[this](auto& painter) { canvas_.paintNativeSequence(painter); },
            {.unavailableMessage = "Sequence rendering unavailable", .sequenceDiagnostics = true,
             .retainedPresentation = true}};
    };
    std::unique_ptr<SequenceFace> nativeSequence;
    TimeZoomFace nativeTimeZoom{*this};
    int preferredHeaderWidth=defaultTrackHeaderWidth;
    desktop::NativeSequenceToolbar sequenceToolbar;
    static constexpr double horizontalPageFraction=0.75;
    TimelineScrollBar horizontal;
    desktop::AppKitHorizontalScrollbar nativeHorizontal{TRANS("Timeline position").toStdString(),[this](double offset) {
        horizontal.setCurrentRangeStart(horizontal.getMinimumRangeLimit()+offset,juce::sendNotificationSync);
    },desktop::AppKitHorizontalScrollbar::WheelAxis::horizontal,"Timeline horizontal scrollbar",
        desktop::AppKitHorizontalScrollbar::ArrowExtent::thickness};
    desktop::AppKitVerticalScrollbar nativeVertical{"Timeline vertical position",[this](double offset) {
        editor.setVerticalPosition(juce::roundToInt(offset));
    },"Timeline vertical scrollbar",desktop::AppKitHorizontalScrollbar::ArrowExtent::thickness};
    TrackSelectorButton rulerSelector{*this};
    RulerButton clockRuler{*this,true},measureRuler{*this,false};
    std::map<std::pair<std::size_t,int>,std::unique_ptr<TrackSelectorButton>> trackSelectors;
    std::vector<std::tuple<std::uint32_t,std::uint32_t,std::size_t>> stripLayout;
    bool thinClockMarks=false;
    std::map<std::size_t,std::unique_ptr<TrackActionButton>> composeButtons;
    std::map<PatternKey,std::unique_ptr<PatternLane>> patternLanes;
    std::optional<PatternVariationClick> patternVariationClick;
    std::vector<PatternKey> patternDisplayOrder;
    std::optional<PatternKey> activePatternHeader;
    std::optional<PatternCC> patternCC;
    std::optional<PatternSwitchSelection> patternSwitch;
    bool patternCurveArmed=false;
    desktop::AppKitTextChoiceSheet patternVelocitySheet_;
    std::function<void()> dismissPatternConfirmation_;
    std::unique_ptr<PatternPartDisplayDialog> patternDisplayDialog;
    std::optional<std::pair<PartKey,int>> pressedKey;
    std::map<std::pair<std::size_t,Tick>,std::size_t> tempoLabels;
    std::vector<dm::TempoRef> tempoCaptionEvents;
    std::map<std::size_t,Tick> meterCaptionSources;
    std::vector<dm::MeterRef> meterCaptionEvents;
    std::map<PartKey,std::unique_ptr<Part>> parts;
    std::vector<PartKey> partOrder;
    std::vector<TrackRow> trackRows;
    int trackBottom=rulerHeight;
    bool ccFocus=false;
    int curveTop=0,curveLaneHeight=ccHeight;
    std::unique_ptr<desktop::SequenceControllerWindow> ccDialog;
    std::unique_ptr<desktop::SequenceArticulationWindow> articulationDialog;
    std::unique_ptr<desktop::SequenceNoteExpressionWindow> noteExpressionDialog;
    std::unique_ptr<desktop::MuteRemapWindow> muteDialog;
    std::unique_ptr<desktop::PChannelListWindow> muteChannelsDialog;
    std::uint64_t revision=UINT64_MAX;
    std::uint64_t bandDisplayRevision=UINT64_MAX;
    Tick bandDisplayTime=0,bandCellStart=0;
    enum class Gesture {none,keyboard,notes,curve,curveRectangle,drawCurve,drawPatternCurve,drawParameter,editParameter,lasso,range,wave,wavePartDivider,timedEvent,patternHeader,triggerSelection,scriptSelection,scriptGroupMove}gesture=Gesture::none;
    struct ScriptDrag {
        std::size_t track=SIZE_MAX;
        std::uint64_t revision=0;
        Tick press=0;
        std::vector<std::size_t> items;
        std::optional<std::size_t> clickSelection;
        bool rangeOnRelease=false;
        Tick beat=0;
    } scriptDrag;
    Tick scriptGroupPreview=0;
    bool stripPointerDragging=false;
    std::optional<dm::ParamAddress> armedParam;
    bool paramDisclosureFocused=false;
    music::ParameterCurve paramStart;
    std::optional<music::ParameterCurve> paramPreview;
    dm::ParamCurveMove paramGroupMove;
    struct ParamEdit {
        ParamDrag mode=ParamDrag::move;
        int top=0,height=0;
        dm::ParamAddress address;
        std::size_t index=0;
        std::uint64_t revision=0;
        Tick anchor=0;
        std::optional<std::size_t> toggle;
    } paramEdit;
    int paramDrawTop=0,paramDrawHeight=paramHeight;
    float paramDrawMaximum=1.0f;
    Tick originalTimedPosition=0;
    std::optional<Tick> previewTimedPosition;
    struct TriggerDrag {
        std::size_t track=SIZE_MAX;
        std::uint64_t revision=0;
        Tick beat=0;
        std::vector<std::size_t> items;
        std::optional<std::size_t> clickSelection;
    } triggerDrag;
    std::optional<Tick> triggerDrop;
    bool resizeWave=false,moveWaveToDrop=false;
    sequence::Point start;
    Tick startLeft=0,rangeAnchor=0,sequenceStart=0;
    sequence::Rect lasso;
    std::vector<std::size_t> initialSelection;
    std::vector<std::size_t> lassoPreviousSelection;
    std::optional<std::size_t> lassoPreviousNoteIndex;
    std::vector<dm::NoteChange> originalNotes;
    std::map<std::size_t,music::Note> previewNotes;
    struct NoteAudition {
        std::size_t index;
        std::uint8_t pitch,velocity;
    };
    std::optional<NoteAudition> noteAudition;
    NoteHandle noteDragHandle=NoteHandle::move;
    Tick noteDragAnchor=0;
    std::optional<music::Controller> noteDropLane;
    music::Curve originalCurve;
    CurveHandle curveDragHandle=CurveHandle::move;
    std::optional<music::Curve> previewCurve;
    std::vector<dm::CurveRef> originalCurveGroup;
    std::vector<dm::CurveChange> previewCurveGroup;
    std::optional<std::size_t> curvePressIndex;
    std::vector<dm::WaveItem> waveItems;
    std::uint64_t waveRevision=UINT64_MAX;
    std::vector<WaveLane> waveLanes;
    std::optional<std::uint32_t> waveInsertLayer;
    std::optional<WaveDrop> waveDrop_;
    std::optional<IntPoint> waveDropPointer_;
    std::uint64_t waveDropMoves = 0, waveDropValidMoves = 0, waveDropPreviewPaints = 0;
    std::map<std::size_t,MuteLane> muteLanes;
    std::optional<MuteStroke> muteStroke;
    std::vector<ParamRow> paramRows;
    std::uint64_t paramRevision=UINT64_MAX;
    std::uint64_t muteRevision=UINT64_MAX;
    std::map<std::pair<std::size_t,std::size_t>,std::size_t> laneIndices;
    music::TempoMap segmentTempo;
    std::vector<dm::WaveItem> originalWaves,previewWaves;
    void connectScrollbar(TimelineScrollBar& bar) {
        bar.moved=[this,&bar](double value) { scrollBarMoved(&bar,value); };
    }
    void scrollBarMoved(TimelineScrollBar* bar,double value) {
        if(bar==&horizontal){
            editor.left_=static_cast<Tick>(std::llround(value));
            positionControls();
        }
        else for(auto& entry:parts)if(bar==&entry.second->pitch){
            entry.second->setRollTopPitch(127-static_cast<int>(value));break;
        }
        for(auto& lane:waveLanes)if(bar==lane.scroll.get()){
            lane.firstLayer=static_cast<std::uint32_t>(std::llround(value));
            positionControls();
            return;
        }
        for(auto& [index,lane]:muteLanes)if(bar==lane.scroll.get()){
            lane.first=std::min(static_cast<std::size_t>(std::llround(value)),lane.lastStart());
            positionControls();
            return;
        }
        repaint();
    }
};

#include "VerticalSegment.inc"


Timeline::Timeline(std::shared_ptr<producer::project::Document> source)
    : DocumentEditor(std::move(source)), controlLayout_(std::make_unique<ControlLayout>(*this)),
      canvas_(std::make_unique<Canvas>(*this)) {
    refreshDocument();
}
Timeline::~Timeline() {
    finishPointerAudition();
    noteBatchDialog_.reset();
    partDialog_.reset();
    verticalCanvas_.reset();
    canvas_.reset();
}
bool Timeline::auditionPointerNote(const music::Note& note,std::uint32_t groups) {
    finishPointerAudition();
    if(startPointerAudition)pointerAudition_=startPointerAudition(note,groups);
    return pointerAudition_!=0;
}
void Timeline::finishPointerAudition() {
    if(const auto audition=std::exchange(pointerAudition_,0);audition&&releasePointerAudition)
        releasePointerAudition(audition);
}
int Timeline::sequenceToolbarHeightForWidth(int width){
    return desktop::NativeSequenceToolbar::layout(width,[](auto...){});
}
bool Timeline::hasSequenceToolbar() const{return canvas_->sequenceToolbarAvailable();}
void Timeline::attachSequenceToolbar(void* host,desktop::sequence::Rect frame,desktop::sequence::Rect clip,bool floating){
    canvas_->attachSequenceToolbar(host,frame,clip,floating);
}
std::optional<std::pair<std::size_t,std::size_t>> Timeline::selectedPatternPart() const {
    if(const auto key=canvas_->selectedPatternPart())return std::pair{key->track,key->reference};
    return {};
}
std::size_t Timeline::selectedPatternDisplay() const {
    if(const auto key=canvas_->selectedPatternPart())return key->display;
    return 0;
}
void Timeline::resizeEditor(int width, int height) {
    if (controlLayout_->getWidth()==width && controlLayout_->getHeight()==height) return;
    controlLayout_->setSize(width,height);
    resized();
}

int Timeline::getWidth() const { return controlLayout_->getWidth(); }
int Timeline::getHeight() const { return controlLayout_->getHeight(); }
int Timeline::getViewWidth() const { return controlLayout_->visibleArea().getWidth(); }
int Timeline::getViewHeight() const { return controlLayout_->visibleArea().getHeight(); }
int Timeline::getViewPositionY() const { return controlLayout_->visibleArea().getY(); }
int Timeline::getMaximumVisibleHeight() const { return controlLayout_->maximumVisibleHeight(); }
int Timeline::getScrollBarThickness() const { return controlLayout_->thickness(); }
void Timeline::setVerticalPosition(int position) { controlLayout_->layout(position); }
bool Timeline::isShowing() const { return desktop::NativeAppKitWindow::viewIsShowing(directView_); }
bool Timeline::isEnabled() const { return controlLayout_->isEnabled(); }
void Timeline::setEnabled(bool enabled) {
    controlLayout_->setEnabled(enabled);
    refreshDirectEditorView();
}
void Timeline::resized(){
    controlLayout_->layout(getViewPositionY());
    if(!canvas_)return;
    const auto keepRight=canvas_->atHorizontalEnd();
    canvas_->refreshParts();canvas_->refreshWaveLanes();canvas_->refreshParamRows();canvas_->refreshMuteLanes();
    canvas_->layoutTracks();
    const auto minimum=canvas_->minimumHeight();
    const auto needsRail=document->kind()==dm::Kind::segment||minimum>getHeight();
    const auto width=getWidth()-(needsRail?getScrollBarThickness():0);
    canvas_->setSize(std::max(240,width),std::max(minimum,getMaximumVisibleHeight()));
    canvas_->sync(keepRight);
    layoutVerticalScrollBar();
    if(verticalCanvas_){
        verticalCanvas_->resize(getWidth(),getHeight());
        verticalCanvas_->refresh();
        if(vertical_)verticalCanvas_->setPresented(true);
    }
}
void Timeline::visibleAreaChanged() {
    if(!canvas_)return;
    canvas_->positionControls();
    canvas_->repaint();
}
void Timeline::layoutVerticalScrollBar(){
    if(!canvas_)return;
    auto& bar=controlLayout_->verticalBar();
    if(document->kind()!=dm::Kind::segment||!bar.isVisible())return;

    const auto top=canvas_->trackAreaTop();
    const auto page=std::max(0,getHeight()-top-scrollHeight);
    const auto extent=std::max(page,canvas_->getHeight()-top-scrollHeight);
    const auto railWidth=getScrollBarThickness();
    bar.setBounds(getWidth()-railWidth,top,railWidth,page);
    bar.setSingleStepSize(19);
    // Page clicks should cover the tracks between the fixed ruler and zoom row.
    bar.setRangeLimits(0,extent,juce::dontSendNotification);
    bar.setCurrentRange(getViewPositionY(),page,juce::dontSendNotification);
    canvas_->syncNativeDocumentScrollbars();
}
void Timeline::refreshDocument(){
    if(pastedTrackRangeRevision_!=document->revision()){
        if(multipleMarkersSelected())event_.reset();
        pastedTrackRange_={};
    }
    refreshSegmentTriggerFronts();
    canvas_->invalidatePartInstruments();
    if(document->kind()==dm::Kind::segment&&styleRevision_!=document->revision()){
        canvas_->refreshMeterCaptions(document->segment());
        canvas_->refreshTempoCaptions(document->segment());
        styleRevision_=document->revision();styles_.clear();styleIssue_.clear();
        try{styles_=dm::inspectStyleReferences(document->root(),dm::Kind::style);}
        catch(const std::exception& e){styleIssue_=e.what();}
        chordMaps_.clear();chordMapIssue_.clear();
        try{chordMaps_=dm::inspectStyleReferences(document->root(),dm::Kind::chordMap);}
        catch(const std::exception& e){chordMapIssue_=e.what();}
        canvas_->refreshPatternLanes(document->segment());
    }
    resized();
}
void Timeline::refreshPChannelNames(){canvas_->refreshPChannelNames();}
void Timeline::appendWaveDropDiagnostics(juce::DynamicObject& output) const {
    canvas_->appendWaveDropDiagnostics(output);
}
bool Timeline::snapshotNativeSequence(const juce::File& path) const{
    return vertical_ ? verticalCanvas_ && verticalCanvas_->snapshotNative(path) : canvas_->snapshotNativeSequence(path);
}

void Timeline::refreshDirectEditorView() {
    canvas_->syncNativeSequence();
    canvas_->syncNativeDocumentScrollbars();
    if(verticalCanvas_)verticalCanvas_->refreshDirectEditorView();
    canvas_->repaint();
}
bool Timeline::snapshotSequenceController(const juce::File& path) const {
    return canvas_->snapshotSequenceController(path);
}
bool Timeline::snapshotNoteBatch(const juce::File& path) const {
    return noteBatchDialog_ && desktop::snapshotNoteBatch(*noteBatchDialog_, path);
}
bool Timeline::snapshotQuantizeDivisions(const juce::File& path) const {
    return noteBatchDialog_ && desktop::snapshotQuantizeDivisions(*noteBatchDialog_, path);
}
bool Timeline::snapshotPatternPartDisplayChoices(const juce::File& path) {
    return path.getParentDirectory().createDirectory() &&
        desktop::PatternPartDisplayWindow::snapshotActive(path.getFullPathName().toRawUTF8());
}
bool Timeline::snapshotMuteRemap(const juce::File& path) const {
    return canvas_->snapshotMuteRemap(path);
}
bool Timeline::snapshotPChannelChoices(const juce::File& path) const {
    return canvas_->snapshotPChannelChoices(path);
}
bool Timeline::hasNativeSequenceView() const{
    return vertical_ ? verticalCanvas_ && verticalCanvas_->nativeViewActive() : canvas_->nativeSequenceActive();
}
bool Timeline::hasNativeSequenceToolbarDisplay() const {
    return canvas_->hasNativeSequenceToolbarDisplay();
}
std::string Timeline::editorWindowTitle() const {
    return std::string(dm::kindName(document->kind()))+": "+document->name();
}
bool Timeline::hasAppKitKeyboardFocus() const {
    return vertical_?verticalCanvas_->nativeEditorFocused():canvas_->hasAppKitKeyboardFocus();
}
void Timeline::setDirectEditorView(void* view) {
    directView_=view;
    refreshDirectEditorView();
}
bool Timeline::focusDirectEditor() {
    return vertical_?verticalCanvas_->focusNativeEditor():canvas_->focusAppKitScore();
}
bool Timeline::scrollDirectEditor(desktop::sequence::Point point,float x,float y,bool shift) {
    if(vertical_)return false;
    const auto local=desktop::sequence::roundedPoint(point);
    return canvas_->nativeTimelineWheel({local.x,local.y+getViewPositionY()},x,y,shift);
}

desktop::ProjectTreeDropHit Timeline::projectTreeDropAt(desktop::sequence::Point point,const juce::var& description) {
    if (vertical_) return verticalCanvas_->projectTreeDropAt(point, description);
    const auto origin=desktop::sequence::roundedPoint(point);
    if(!desktop::sequence::IntRect{getViewWidth(),getViewHeight()-scrollHeight}.contains(origin))return {};
    const desktop::sequence::Point position{static_cast<float>(origin.x),static_cast<float>(origin.y+getViewPositionY())};
    if(canvas_->isInterestedInDragSource({description,position}))return {canvas_.get(),position};
    return {};
}
void Timeline::refreshSegmentTriggerFronts(){
    if(segmentTriggerFrontRevision_==document->revision())return;
    decltype(segmentTriggerFrontItems_) items;
    if(document->kind()==dm::Kind::segment)
        for(const auto& track:document->segment().triggers)items.emplace(track.index,track.events);
    if(items!=segmentTriggerFrontItems_)segmentTriggerFronts_.clear();
    segmentTriggerFrontItems_=std::move(items);
    segmentTriggerFrontRevision_=document->revision();
}
std::optional<std::size_t> Timeline::segmentTriggerFront(std::size_t track,Tick beat) const {
    if(segmentTriggerFrontRevision_!=document->revision())return {};
    const auto front=segmentTriggerFronts_.find({track,beat});
    return front==segmentTriggerFronts_.end()?std::nullopt:std::optional(front->second);
}
std::optional<std::size_t> Timeline::scriptRoutineFront(std::size_t track,Tick beat) const {
    if(scriptRoutineFrontRevision_!=document->revision())return {};
    const auto front=scriptRoutineFronts_.find({track,beat});
    return front==scriptRoutineFronts_.end()?std::nullopt:std::optional(front->second);
}
void Timeline::notifySelection(){
    refreshSegmentTriggerFronts();
    if(const auto* trigger=selectedSegmentRef()){
        const auto beat=dm::trackMeter(document->segment(),event_->first).boundaryAtOrBefore(trigger->logical,music::Pulse::beat);
        segmentTriggerFronts_[{event_->first,beat}]=event_->second;
    }
    if(scriptRoutineFrontRevision_!=document->revision()){
        scriptRoutineFronts_.clear();
        scriptRoutineFrontRevision_=document->revision();
    }
    if(const auto* script=selectedScriptCall();script&&!selectedScriptTrack()->referenceTime){
        const auto& segment=document->segment();
        const auto beat=dm::scriptStartBeat(dm::trackMeter(segment,event_->first),script->time,segment.length);
        scriptRoutineFronts_[{event_->first,beat}]=event_->second;
    }
    canvas_->updatePartInstruments();
    canvas_->updateWaveLayerSelection();
    canvas_->updateTrackSelectors();
    canvas_->repaint();
    if(vertical_)verticalCanvas_->repaint();
    if(selectionChanged)selectionChanged();
}
void Timeline::clearSelectionForHistory(bool notify){
    quantizeStarts_=quantizeDurations_=false;
    canvas_->clearCCFocus();
    selectedStrips_.clear();
    canvas_->updateTrackSelectors();
    clearSelection(notify);
}
void Timeline::segmentTriggerEditUndone(){
    segmentTriggerEditUndone_=true;
    notifySelection();
}
void Timeline::chordCompositionFinished(std::size_t signpostTrack){
    const bool keepHeader=kind_==Selection::signpost&&header_==signpostTrack;
    std::optional<std::uint32_t> flags;
    if(const auto* selected=selectedSignpost();selected&&event_->first==signpostTrack)
        flags=selected->chords;
    else if(kind_==Selection::segment&&composedSignpostTrack_==signpostTrack)
        flags=composedSignpostFlags_;
    clearSelection(false);
    if(keepHeader){
        kind_=Selection::signpost;
        event_=std::pair(signpostTrack,SIZE_MAX);
        header_=signpostTrack;
    }
    composedSignpostTrack_=signpostTrack;
    composedSignpostFlags_=flags;
    notifySelection();
}
void Timeline::clearSelection(bool notify){
    canvas_->clearPatternCC();
    canvas_->clearPatternSwitch();
    sequenceKeyboardSelected_=false;
    selection_={};event_.reset();composedSignpostTrack_.reset();composedSignpostFlags_.reset();
    pastedTrackRange_={};
    param_.reset();paramCurveGroup_.reset();paramProperties_=ParamProperties::selection;
    range_.reset();rulerSelected_=false;rulerActive_=false;
    segmentTriggerCell_.reset();
    segmentTriggerRangeAnchor_.reset();
    selectedSegmentTriggers_.clear();
    scriptRoutineGroup_.reset();
    scriptRoutineAnchor_.reset();
    emptyScriptCell_.reset();
    showScriptTrackAfterPaste_=false;
    segmentTriggerHeaderCaption_.reset();
    segmentTriggerEditUndone_=false;
    sequenceSelectedByTriggerDrag_=false;
    statusNoteIndex_.reset();cutNoteStart_.reset();
    waves_.clear();wavePart_.reset();header_.reset();kind_=Selection::segment;
    if(notify)notifySelection();
}
Tick Timeline::snapped(Tick value,std::size_t track) const {
    if(snap_>=0)return music::snapTime(value,snap_);
    const auto& view=document->segment();
    return snapPosition(track==SIZE_MAX?music::MeterMap(view.meters):dm::trackMeter(view,track),value,snap_);
}
std::optional<Timeline::PatternNoteSelection> Timeline::selectedPatternNote() const {
    return canvas_->selectedPatternNote();
}
void Timeline::editSelectedPatternNote(dm::StyleNote note,std::optional<std::uint8_t> pitch) {
    canvas_->editSelectedPatternNote(note,pitch);
}
std::optional<dm::NoteRef> Timeline::selected() const {
    if(document->kind()!=dm::Kind::segment||selection_.notes.empty())return {};
    for(const auto& n:document->segment().notes)if(n.track==track_&&n.index==selection_.notes.front())return n;return {};
}
std::optional<dm::NoteRef> Timeline::noteForStatus() const {
    if(kind_!=Selection::note||selection_.notes.empty())return {};
    if(statusNoteIndex_&&selectedContains(selection_.notes,*statusNoteIndex_)){
        for(const auto& ref:document->segment().notes)
            if(ref.track==track_&&ref.index==*statusNoteIndex_)return ref;
    }
    return selected();
}
std::optional<Tick> Timeline::noteStatusTime() const {
    if(const auto note=noteForStatus())return note->note.time;
    if(const auto note=canvas_->selectedPatternNoteTime())return note;
    if(kind_==Selection::segment)return cutNoteStart_;
    return {};
}
juce::String Timeline::notePointer() const {
    if(vertical_)return verticalCanvas_->notePointer();
    if(canvas_->pointerAtPatternNoteEdge())return "resize";
    const auto pointer=canvas_->displayedNotePointer();
    if(!pointer)return {};
    if(*pointer==Canvas::NoteHandle::move)return "move";
    if(*pointer==Canvas::NoteHandle::velocity)return "velocity";
    return "resize";
}
std::optional<dm::BandAddress> Timeline::selectedBand() const {
    if(document->kind()!=dm::Kind::segment||kind_!=Selection::band||!event_||event_->second==SIZE_MAX)return {};
    const dm::BandAddress address{event_->first,event_->second};
    const auto& bands=document->segment().bands;
    if(std::any_of(bands.begin(),bands.end(),[&](const auto& band){return band.address==address;}))return address;
    return {};
}
std::vector<dm::NoteRef> Timeline::selectedNotes() const {
    std::vector<dm::NoteRef> result;if(document->kind()!=dm::Kind::segment)return result;
    for(const auto& n:document->segment().notes)if(n.track==track_&&selectedContains(selection_.notes,n.index))result.push_back(n);return result;
}
juce::String Timeline::curveDrawStatus() const {return canvas_->curveDrawStatus();}
std::optional<music::Controller> Timeline::focusedController() const {
    if(const auto controller=canvas_->patternCCController())return controller;
    if(canvas_->focusedCC())return controller_;
    return {};
}
std::optional<dm::CurveRef> Timeline::selectedCurve() const {
    if(const auto pattern=canvas_->patternCurveRef())return pattern;
    if(document->kind()!=dm::Kind::segment||selection_.curves.empty())return {};
    for(const auto& n:document->segment().curves)if(n.track==track_&&n.index==selection_.curves.front())return n;return {};
}
std::vector<dm::CurveRef> Timeline::selectedCurves() const {
    if(const auto pattern=canvas_->patternCurveRef())return {*pattern};
    std::vector<dm::CurveRef> result;
    if(document->kind()!=dm::Kind::segment||kind_!=Selection::curve)return result;
    for(const auto& ref:document->segment().curves)
        if(ref.track==track_&&ref.curve.channel==partChannel_&&selectedContains(selection_.curves,ref.index))
            result.push_back(ref);
    return result;
}
bool Timeline::hasPatternCCFocus() const {return canvas_->focusedPatternCC()!=nullptr;}
music::MeterMap Timeline::curveMeter() const {
    if(const auto* lane=canvas_->focusedPatternCC()){
        const auto meter=lane->part->meter;
        return music::MeterMap({{0,static_cast<std::uint8_t>(meter.beats),static_cast<std::uint8_t>(meter.denominator),
            static_cast<std::uint16_t>(meter.grids)}});
    }
    if(const auto curve=selectedCurve())return dm::trackMeter(document->segment(),curve->track);
    return music::MeterMap{};
}
std::optional<std::uint32_t> Timeline::selectedPatternCurveVariations() const {
    if(const auto* selected=canvas_->selectedPatternCurve())return selected->variations;
    return {};
}
void Timeline::editPatternCurveVariations(std::uint32_t variations){
    if(const auto* selected=canvas_->selectedPatternCurve())canvas_->editPatternCurve({selected->curve,variations});
}
std::vector<dm::StyleSwitchPoint> Timeline::selectedPatternSwitches() const {return canvas_->selectedPatternSwitches();}
std::optional<Tick> Timeline::patternSwitchStatusTime() const {return canvas_->patternSwitchStatusTime();}
void Timeline::editPatternSwitches(const std::vector<dm::StyleSwitchPoint>& points){canvas_->setPatternSwitches(points);}
std::optional<dm::TempoRef> Timeline::selectedTempo() const {
    if(kind_!=Selection::tempo||!event_)return {};for(const auto& e:document->segment().tempoEvents)if(*event_==std::pair(e.track,e.index))return e;return {};
}
std::optional<dm::MeterRef> Timeline::selectedMeter() const {
    if(kind_!=Selection::meter||!event_)return {};for(const auto& e:document->segment().meterEvents)if(*event_==std::pair(e.track,e.index))return e;return {};
}
std::optional<std::size_t> Timeline::selectedTimingTrack() const noexcept {
    if(event_&&(kind_==Selection::tempo||kind_==Selection::meter))return event_->first;
    return {};
}
const dm::ChordTrack* Timeline::selectedChordTrack() const {
    if(kind_!=Selection::chord||!event_)return nullptr;
    for(const auto& track:document->segment().chords)if(track.index==event_->first)return &track;
    return nullptr;
}
const dm::ChordEvent* Timeline::selectedChord() const {
    const auto* track=selectedChordTrack();
    return track&&event_->second<track->events.size()?&track->events[event_->second]:nullptr;
}
void Timeline::setChordFlats(bool enabled) {
    chordFlats_=enabled;
    canvas_->repaint();
}
const dm::SignpostTrack* Timeline::selectedSignpostTrack() const {
    if(kind_!=Selection::signpost||!event_)return nullptr;
    for(const auto& track:document->segment().signposts)if(track.index==event_->first)return &track;
    return nullptr;
}
const dm::SignpostEvent* Timeline::selectedSignpost() const {
    const auto* track=selectedSignpostTrack();
    return track&&event_->second<track->events.size()?&track->events[event_->second]:nullptr;
}
std::optional<std::uint32_t> Timeline::signpostPropertiesFlags() const {
    if(const auto* selected=selectedSignpost())return selected->chords;
    return kind_==Selection::segment?composedSignpostFlags_:std::nullopt;
}
void Timeline::setComposedSignpostCadenceDisplay(bool enabled) {
    if(kind_!=Selection::segment||!composedSignpostFlags_)return;
    auto& flags=*composedSignpostFlags_;
    flags=(flags&~dm::signpostCadence)|(enabled?dm::signpostCadence:0);
}
const dm::CommandTrack* Timeline::selectedCommandTrack() const {
    if(kind_!=Selection::command||!event_)return nullptr;
    for(const auto& track:document->segment().commands)if(track.index==event_->first)return &track;
    return nullptr;
}
const dm::CommandTrack* Timeline::commandTrackForInsertion() const {
    if(const auto* selected=selectedCommandTrack())return selected;
    const auto& tracks=document->segment().commands;
    return tracks.empty()?nullptr:&tracks.front();
}
const dm::CommandEvent* Timeline::selectedCommand() const {
    const auto* track=selectedCommandTrack();
    return track&&event_->second<track->events.size()?&track->events[event_->second]:nullptr;
}
const dm::MarkerTrack* Timeline::selectedMarkerTrack() const {
    if(kind_!=Selection::marker||!event_)return nullptr;
    for(const auto& track:document->segment().markers)if(track.index==event_->first)return &track;
    return nullptr;
}
const dm::MarkerEvent* Timeline::selectedMarker() const {
    const auto* track=selectedMarkerTrack();
    return track&&event_->second<track->events.size()?&track->events[event_->second]:nullptr;
}
bool Timeline::multipleMarkersSelected() const {
    const auto& markers=pastedTrackRange_.markers;
    return markers.size()>1||(!markers.empty()&&markers.begin()->second.size()>1);
}
const dm::LyricTrack* Timeline::selectedLyricTrack() const {
    if(kind_!=Selection::lyric||!event_)return nullptr;
    for(const auto& track:document->segment().lyrics)if(track.index==event_->first)return &track;
    return nullptr;
}
const dm::LyricTrack* Timeline::lyricTrackForInsertion() const {
    if(const auto* selected=selectedLyricTrack())return selected;
    const auto& tracks=document->segment().lyrics;
    return tracks.empty()?nullptr:&tracks.front();
}
const dm::LyricEvent* Timeline::selectedLyric() const {
    const auto* track=selectedLyricTrack();
    return track&&event_->second<track->events.size()?&track->events[event_->second]:nullptr;
}
const dm::SegmentTriggerTrack* Timeline::selectedSegmentRefTrack() const {
    if(kind_!=Selection::segmentRef||!event_||document->kind()!=dm::Kind::segment)return nullptr;
    for(const auto& track:document->segment().triggers)if(track.index==event_->first)return &track;
    return nullptr;
}
const dm::SegmentTrigger* Timeline::selectedSegmentRef() const {
    const auto* track=selectedSegmentRefTrack();
    return track&&event_->second<track->events.size()?&track->events[event_->second]:nullptr;
}
std::optional<std::pair<std::size_t,std::size_t>> Timeline::selectedSegmentRefAddress() const {
    return selectedSegmentRef()?event_:std::nullopt;
}
bool Timeline::hasEmptySegmentTriggerProperties() const noexcept {
    return segmentTriggerCell_&&segmentTriggerCell_->highlight!=TriggerCellHighlight::measure&&kind_==Selection::segmentRef&&
        event_&&event_->second==SIZE_MAX&&!header_;
}
bool Timeline::sequenceSelectedByTriggerDrag() const noexcept {
    return sequenceSelectedByTriggerDrag_&&kind_==Selection::note&&selection_.notes.empty()&&header_.has_value();
}
std::pair<Tick,Tick> Timeline::segmentTriggerPasteCell(std::size_t track) const {
    const auto meter=dm::trackMeter(document->segment(),track);
    const auto* selected=selectedSegmentRef();
    auto position=segmentTriggerCell_?segmentTriggerCell_->position:cursor;
    if(selected)position=selected->logical;
    return Canvas::timingCell(meter,position,music::Pulse::beat);
}
void Timeline::selectSegmentTriggers(std::size_t track,std::vector<std::size_t> items,Tick position) {
    if(items.size()==1){
        selectSegmentRef(track,items.front(),false);
        return;
    }
    clearSelection(false);
    kind_=Selection::segmentRef;
    event_=std::pair(track,SIZE_MAX);
    selectedSegmentTriggers_=std::move(items);
    segmentTriggerCell_=SegmentTriggerCell{position,TriggerCellHighlight::none};
    notifySelection();
}
void Timeline::pasteSegmentTriggers(const CopiedSegmentTriggers& copy,bool overwrite) {
    const auto& track=*selectedSegmentRefTrack();
    const auto index=track.index;
    const auto position=segmentTriggerPasteCell(index).first;
    const auto meter=dm::trackMeter(document->segment(),index);
    const auto sourceFolder=copy.owner.parent_path();
    const auto targetFolder=document->path().parent_path();
    auto events=copy.events;
    for(auto& event:events){
        event.time+=position;
        event.logical=meter.boundaryAtOrBefore(position+event.logical,music::Pulse::beat);
        if(event.reference&&sourceFolder!=targetFolder)
            event.reference->filename=producer::project::rebaseRelativeReference(sourceFolder,targetFolder,event.reference->filename);
    }
    std::map<Tick,std::vector<Tick>> pastedBeats;
    for(const auto& event:events)pastedBeats[event.logical].push_back(event.time);
    std::vector<std::size_t> replaced,pasted;
    pasted.reserve(events.size());
    for(std::size_t slot=0;slot<track.events.size();++slot){
        const auto& event=track.events[slot];
        const auto beat=pastedBeats.find(meter.boundaryAtOrBefore(event.logical,music::Pulse::beat));
        if(beat!=pastedBeats.end()&&(overwrite||std::ranges::find(beat->second,event.time)!=beat->second.end()))
            replaced.push_back(slot);
    }
    commit(overwrite?overwriteSegmentTriggerLabel:pasteSegmentTriggerLabel,[&](auto& root){
        for(auto slot=replaced.rbegin();slot!=replaced.rend();++slot)dm::deleteSegmentTrigger(root,index,*slot);
        for(const auto& event:events)pasted.push_back(dm::setSegmentTrigger(root,index,{},event));
    });
    // Keep the edit cursor at the destination click while selecting the pasted Trigger.
    selectSegmentTriggers(index,std::move(pasted),position);
}
Tick Timeline::segmentTriggerInsertionTime(std::size_t track) const {
    if(!hasEmptySegmentTriggerProperties()||segmentTriggerCell_->highlight!=TriggerCellHighlight::beat||
        cursor<0||cursor>=document->segment().length)return cursor;
    return std::clamp<Tick>(snapped(cursor,track),0,document->segment().length-1);
}
void Timeline::insertSegmentRef(bool placeholder) {
    const auto* track=selectedSegmentRefTrack();
    if(!track||!track->issue.empty())return;
    if(!placeholder||selectedSegmentRef()){
        if(assignSegmentRef)assignSegmentRef(track->index,selectedSegmentRef()?std::optional(event_->second):std::nullopt);
        return;
    }
    if(cursor<0||cursor>=document->segment().length)return;
    const auto index=track->index;
    dm::SegmentTrigger event;
    event.time=segmentTriggerInsertionTime(index);
    event.logical=dm::trackMeter(document->segment(),index).boundaryAtOrBefore(event.time,music::Pulse::beat);
    std::size_t inserted=0;
    commit("Insert Segment Trigger",[&](auto& root){inserted=dm::setSegmentTrigger(root,index,{},event);});
    selectSegmentRef(index,inserted);
}
void Timeline::editSegmentRef(const dm::SegmentTrigger& value,bool moveCursor) {
    if(!selectedSegmentRef())return;
    const auto [track,index]=*event_;
    const bool edited=document->apply("SegmentRef Properties",[&](auto& root){dm::setSegmentTrigger(root,track,index,value);});
    if(moveCursor)cursor=value.time;
    refreshDocument();if(edited&&changed)changed();notifySelection();
}
void Timeline::selectSegmentRef(std::size_t track,std::size_t index,bool moveCursor) {
    clearSelection();kind_=Selection::segmentRef;event_=std::pair(track,index);
    if(const auto* event=selectedSegmentRef();moveCursor&&event)cursor=event->time;
    refreshDocument();notifySelection();if(requestProperties)requestProperties();
}
const dm::ScriptTrack* Timeline::selectedScriptTrack() const {
    if(kind_!=Selection::scriptCall||!event_||document->kind()!=dm::Kind::segment)return nullptr;
    for(const auto& track:document->segment().scripts)if(track.index==event_->first)return &track;
    return nullptr;
}
const dm::ScriptTrackEvent* Timeline::selectedScriptCall() const {
    const auto* track=selectedScriptTrack();
    return track&&!multipleScriptRoutinesSelected()&&event_->second<track->events.size()?&track->events[event_->second]:nullptr;
}
const Timeline::ScriptRoutineGroup* Timeline::selectedScriptRoutineGroup() const noexcept {
    return kind_==Selection::scriptCall&&scriptRoutineGroup_&&scriptRoutineGroup_->revision==document->revision()
        ?&*scriptRoutineGroup_:nullptr;
}
bool Timeline::multipleScriptRoutinesSelected() const noexcept {
    const auto* group=selectedScriptRoutineGroup();
    return group&&(group->events.size()>1||group->wholeRow||group->range);
}
std::optional<std::pair<std::size_t,std::size_t>> Timeline::selectedScriptCallAddress() const {
    return selectedScriptCall()?event_:std::nullopt;
}
Tick Timeline::scriptPasteBeat(const dm::ScriptTrack& track) const {
    const auto& segment=document->segment();
    const auto meter=dm::trackMeter(segment,track.index);
    if(const auto* event=selectedScriptCall())
        return dm::scriptStartBeat(meter,event->time,segment.length);
    return meter.boundaryAtOrBefore(scriptEditTime(),music::Pulse::beat);
}
void Timeline::insertScriptCall(bool placeholder){
    const auto* track=selectedScriptTrack();
    if(!track||!track->issue.empty()||track->referenceTime||multipleScriptRoutinesSelected())return;
    if(!placeholder||selectedScriptCall()){
        if(assignScriptCall)assignScriptCall(track->index,selectedScriptCall()?std::optional(event_->second):std::nullopt);
        return;
    }
    const auto index=track->index;
    const auto time=scriptEditTime();
    std::size_t inserted=0;
    commit("Insert Script Routine",[&](auto& root){
        dm::ScriptTrackEvent event;
        event.time=time;
        event.logical=dm::trackMeter(document->segment(),index).boundaryAtOrBefore(time,music::Pulse::beat);
        event.timing=dm::scriptQueue;
        inserted=dm::setScriptTrackEvent(root,index,{},event);
    });
    selectScriptCall(index,inserted);
}
void Timeline::showTimedEventProperties() {
    if(selectedSegmentRef())insertSegmentRef();
    else if(selectedScriptCall())insertScriptCall();
}
void Timeline::editScriptCall(const dm::ScriptTrackEvent& value,bool followCursor) {
    if(!selectedScriptCall())return;
    const auto [track,index]=*event_;
    const auto meter=dm::trackMeter(document->segment(),track);
    auto selected=index;
    const bool edited=document->apply(editScriptCallLabel,[&](auto& root){
        selected=dm::setScriptTrackEvent(root,track,index,value,&meter);
    });
    event_->second=selected;
    if(followCursor)cursor=value.time;
    refreshDocument();if(edited&&changed)changed();notifySelection();
}
void Timeline::selectScriptCall(std::size_t track,std::size_t index,bool followCursor) {
    clearSelection();kind_=Selection::scriptCall;event_=std::pair(track,index);
    if(const auto* event=selectedScriptCall();followCursor&&event)cursor=event->time;
    refreshDocument();notifySelection();if(requestProperties)requestProperties();
}
const dm::TimedStyleReference* Timeline::selectedStyleRef() const {
    if(kind_!=Selection::styleRef||!event_)return nullptr;
    const auto found=std::find_if(styles_.begin(),styles_.end(),[&](const auto& ref){return std::pair(ref.track,ref.index)==*event_;});
    return found==styles_.end()?nullptr:&*found;
}
std::optional<std::size_t> Timeline::selectedStyleTrack() const {
    if(kind_!=Selection::styleRef||!event_)return {};
    const auto& tracks=document->segment().tracks;
    if(std::any_of(tracks.begin(),tracks.end(),[&](const auto& track){return track.index==event_->first&&track.classId==dm::styleTrackClass;}))
        return event_->first;
    return {};
}
void Timeline::editStyleRefTime(Tick time) {
    if(document->root().find("LIST","sply"))return;
    if(const auto* selected=selectedStyleRef()){
        const auto track=selected->track,index=selected->index;
        commit("Move Style reference",[&](auto& root){dm::moveStyleReference(root,track,index,time);});
        cursor=time;
    }
}
void Timeline::insertStyleRef() {
    if(!canCommand(editInsertStyleRef,EditorClipboard{}))return;
    if(!selectedStyleRef()){
        const auto track=event_->first;
        const auto at=dm::trackMeter(document->segment(),track).measureStart(cursor);
        std::size_t index=0;
        commit("Insert Style Reference",[&](auto& root){index=dm::insertStyleReference(root,track,at);});
        kind_=Selection::styleRef;
        event_=std::pair(track,index);
        notifySelection();
    }
    if(requestProperties)requestProperties();
}
void Timeline::selectStyleRef(std::size_t track,std::size_t index) {
    clearSelection();kind_=Selection::styleRef;event_=std::pair(track,index);
    refreshDocument();
    notifySelection();
}
const dm::TimedStyleReference* Timeline::selectedChordMapRef() const {
    if(kind_!=Selection::chordMapRef||!event_)return nullptr;
    const auto found=std::find_if(chordMaps_.begin(),chordMaps_.end(),[&](const auto& ref){
        return std::pair(ref.track,ref.index)==*event_;
    });
    return found==chordMaps_.end()?nullptr:&*found;
}
void Timeline::insertChordMapReference(){
    if(kind_!=Selection::chordMapRef||!event_||selectedChordMapRef()||!chordMapIssue_.empty())return;
    const auto track=event_->first;
    const auto& view=document->segment();
    if(view.length<=0||dm::trackMeter(view,track).measureStart(cursor)!=0)return;
    std::size_t index=0;
    commit("Insert Chordmap Reference",[&](auto& root){index=dm::insertChordMapReference(root,track);});
    event_=std::pair(track,index);
    notifySelection();
    if(requestProperties)requestProperties();
}
void Timeline::editChordMapReference(const dm::StylePlayerSource& source) {
    if(const auto* ref=selectedChordMapRef()){
        const auto track=ref->track,index=ref->index;
        commit("Assign Chordmap",[&](auto& root){dm::setChordMapReference(root,track,index,source);});
    }
}
const dm::MuteTrack* Timeline::selectedMuteTrack() const {
    if(kind_!=Selection::mute||!event_||document->kind()!=dm::Kind::segment)return nullptr;
    const auto& tracks=document->segment().mutes;
    const auto found=std::find_if(tracks.begin(),tracks.end(),[&](const auto& track){return track.index==event_->first;});
    return found==tracks.end()?nullptr:&*found;
}
const dm::MuteEvent* Timeline::selectedMute() const {
    const auto* track=selectedMuteTrack();
    if(!track||event_->second>=track->events.size())return nullptr;
    const auto& value=track->events[event_->second];
    return value.channel==muteChannel_?&value:nullptr;
}
const dm::ParamTrack* Timeline::selectedParamTrack() const {
    return kind_==Selection::parameter&&param_&&document->kind()==dm::Kind::segment?paramTrack(document->segment(),param_->track):nullptr;
}
const dm::ParamObject* Timeline::selectedParamObject() const {
    const auto* track=selectedParamTrack();
    return track&&param_->object<track->objects.size()?&track->objects[param_->object]:nullptr;
}
const dm::ParamLane* Timeline::selectedParamLane() const {
    const auto* object=selectedParamObject();
    return object&&param_->parameter<object->parameters.size()?&object->parameters[param_->parameter]:nullptr;
}
const music::ParameterCurve* Timeline::selectedParamCurve() const {
    const auto* lane=selectedParamLane();
    return lane&&event_&&event_->second<lane->curves.size()?&lane->curves[event_->second]:nullptr;
}
const music::ParameterCurve* Timeline::parameterCurveForProperties() const {
    return paramProperties_==ParamProperties::track?nullptr:selectedParamCurve();
}
std::optional<std::array<std::size_t,4>> Timeline::selectedParamCurveAddress() const {
    if(!parameterCurveForProperties())return std::nullopt;
    return std::array{param_->track,param_->object,param_->parameter,event_->second};
}
const music::ParameterCurve* Timeline::displayedParameterCurve() const {
    if(const auto* curve=parameterCurveForProperties())return curve;
    if(!hasParamCurveGroup()||!paramCurveGroup_->priorCurveIndex)return nullptr;
    const auto& curves=selectedParamLane()->curves;
    const auto index=*paramCurveGroup_->priorCurveIndex;
    return index<curves.size()?&curves[index]:nullptr;
}
bool Timeline::hasParamCurveGroup() const {
    return paramCurveGroup_&&paramCurveGroup_->revision==document->revision()&&selectedParamLane();
}
std::vector<std::size_t> Timeline::paramCurveSelection() const {
    if(hasParamCurveGroup())return paramCurveGroup_->indices;
    if(selectedParamCurve())return {event_->second};
    return {};
}
void Timeline::setParamCurveSelection(std::vector<std::size_t> indices,std::optional<std::size_t> prior) {
    paramCurveGroup_.reset();
    event_=std::pair(param_->track,indices.size()==1?indices.front():SIZE_MAX);
    paramProperties_=ParamProperties::selection;
    if(indices.size()>1)paramCurveGroup_=ParamCurveGroupSelection{document->revision(),prior,std::move(indices)};
}
std::vector<music::ParameterCurve> Timeline::selectedParamCurveGroup() const {
    if(!hasParamCurveGroup())return {};
    const auto& curves=selectedParamLane()->curves;
    std::vector<music::ParameterCurve> group;
    group.reserve(paramCurveGroup_->indices.size());
    for(const auto i:paramCurveGroup_->indices)group.push_back(curves[i]);
    return group;
}
bool Timeline::canEditSelectedEchoParamCurveGroup() const {
    return hasParamCurveGroup()&&dm::canEditEchoParamCurveGroup(selectedParamObject()->target,*selectedParamLane(),
        paramCurveGroup_->indices);
}
void Timeline::flipSelectedParamCurvesVertically() {
    if(!canEditSelectedEchoParamCurveGroup())return;
    const auto address=*param_;
    auto indices=paramCurveGroup_->indices;
    const bool edited=document->apply(flipParameterCurvesVerticallyLabel,[&](auto& root){
        dm::flipEchoParamCurvesVertically(root,address,indices);
    });
    setParamCurveSelection(std::move(indices));
    refreshDocument();if(edited&&changed)changed();notifySelection();
}
void Timeline::setSelectedParamStartFromCurrent(bool enabled) {
    if(!canEditSelectedEchoParamCurveGroup())return;
    const auto address=*param_;
    auto indices=paramCurveGroup_->indices;
    const bool edited=document->apply("Start From Current",[&](auto& root){
        dm::setEchoParamStartFromCurrent(root,address,indices,enabled);
    });
    setParamCurveSelection(std::move(indices));
    refreshDocument();if(edited&&changed)changed();notifySelection();
}
juce::String Timeline::selectedEchoParameterName() const {
    const auto* object=selectedParamObject();
    const auto* lane=selectedParamLane();
    if(!object||!lane||!dm::echoParameter(object->target,*lane)||
        (!displayedParameterCurve()&&!hasParamCurveGroup()&&paramProperties_!=ParamProperties::clearedCurve))return {};
    return canvas_->echoParameterNameFor(*param_);
}
void Timeline::addParamTarget(std::uint32_t channel) {
    const auto* track=selectedParamTrack();
    if(!track)return;
    dm::ParamAddress address{track->index};
    const bool edited=document->apply("Add Velocity Target",[&](auto& root){address=dm::addVelocityTarget(root,address.track,channel);});
    paramProperties_=ParamProperties::selection;
    param_=address;event_=std::pair(address.track,SIZE_MAX);
    refreshDocument();if(edited&&changed)changed();notifySelection();
}
void Timeline::selectParamLane(dm::ParamAddress address,bool openProperties) {
    clearSelection();kind_=Selection::parameter;param_=address;event_=std::pair(address.track,SIZE_MAX);
    refreshDocument();notifySelection();if(openProperties&&requestProperties)requestProperties();
}
void Timeline::insertParamCurve() {
    const auto* track=selectedParamTrack();
    if(!track)return;
    const auto& view=document->segment();
    const auto start=std::clamp<Tick>(cursor,0,view.length-1);
    const auto meter=dm::trackMeter(view,track->index);
    const auto end=std::min(view.length,start+meter.beatLength(start));
    auto address=*param_;
    std::size_t selected=0;
    const bool needsTarget=!selectedParamLane();
    const bool edited=document->apply("Insert Parameter Curve",[&](auto& root){
        if(needsTarget)address=dm::addVelocityTarget(root,address.track,newChannel_);
        selected=dm::setParamCurve(root,address,{}, {start,end,1,1});
    });
    paramProperties_=ParamProperties::selection;
    param_=address;event_=std::pair(address.track,selected);cursor=start;
    refreshDocument();if(edited&&changed)changed();notifySelection();
    if(requestProperties)requestProperties();
}
void Timeline::editParamCurve(const music::ParameterCurve& value,std::optional<Tick> cursorAnchor,const char* historyLabel) {
    if(!selectedParamCurve())return;
    const auto address=*param_;
    auto selected=event_->second;
    const bool edited=document->apply(historyLabel,[&](auto& root){
        selected=dm::setParamCurve(root,address,selected,value);
    });
    event_=std::pair(address.track,selected);cursor=cursorAnchor.value_or(value.start);
    refreshDocument();if(edited&&changed)changed();notifySelection();
}
void Timeline::moveSelectedParamCurves(dm::ParamCurveMove move,Tick cursorAnchor,bool copy) {
    auto indices=paramCurveSelection();
    if(indices.empty()||!dm::canEditEchoParamCurveGroup(selectedParamObject()->target,*selectedParamLane(),indices))return;
    const auto address=*param_;
    const auto* label=copy?"Duplicate Parameter Curves":indices.size()==1?"Move Parameter Curve":"Move Parameter Curves";
    const bool edited=document->apply(label,[&](auto& root){dm::moveEchoParamCurves(root,address,move,indices,copy);});
    if(copy&&edited)indices.clear();
    setParamCurveSelection(std::move(indices));
    if(copy&&edited)paramProperties_=ParamProperties::clearedCurve;
    cursor=cursorAnchor;
    refreshDocument();if(edited&&changed)changed();notifySelection();
}
void Timeline::insertParamCurve(const music::ParameterCurve& value,std::optional<Tick> cursorAnchor) {
    if(!selectedParamLane())return;
    const auto& target=selectedParamObject()->target;
    const bool echo=target.objectClass==dm::echoEffectClass&&target.stage==dm::paramBufferDmo;
    const auto address=*param_;
    std::size_t selected=0;
    const bool edited=document->apply("Draw Parameter Curve",[&](auto& root){
        selected=dm::setParamCurve(root,address,{},value);
    });
    paramProperties_=echo?ParamProperties::track:ParamProperties::selection;
    event_=std::pair(address.track,selected);cursor=cursorAnchor.value_or(value.start);
    refreshDocument();if(edited&&changed)changed();notifySelection();
    if(echo)focusEditor();
    else if(requestProperties)requestProperties();
}
void Timeline::selectMute(std::size_t track,std::uint32_t channel,Tick at) {
    kind_=Selection::mute;muteChannel_=channel;cursor=at;event_=std::pair(track,SIZE_MAX);
    if(const auto* selected=selectedMuteTrack())event_->second=muteEventAt(*selected,channel,at);
    notifySelection();
}
void Timeline::showMuteChannel(std::uint32_t channel) {
    const auto* track=selectedMuteTrack();
    if(!track)return;
    const auto index=track->index;
    canvas_->revealMuteChannel(index,channel);selectMute(index,channel,cursor);
}
void Timeline::toggleMuteBeats(std::size_t index,std::uint32_t channel,std::span<const std::pair<Tick,Tick>> beats,Tick position) {
    const auto* track=selectedMuteTrack();
    if(!track||track->index!=index||beats.empty())return;
    if(!track->issue.empty())throw std::runtime_error(track->issue);
    const auto targetFor=[&](Tick begin){
        const auto event=muteEventAt(*track,channel,begin);
        return event!=SIZE_MAX&&track->events[event].target==music::mutedChannel?channel:music::mutedChannel;
    };
    const auto label=beats.size()>1?"Toggle Mute Beats":targetFor(beats.front().first)==music::mutedChannel?"Mute Beat":"Unmute Beat";
    const bool edited=document->apply(label,[&](auto& root){
        dm::toggleMuteBeats(root,index,channel,beats);
    });
    refreshDocument();selectMute(index,channel,position);if(edited&&changed)changed();
}
void Timeline::insertMute() {
    const auto* track=selectedMuteTrack();
    if(!track)return;
    const auto index=track->index;
    const bool edited=document->apply("Insert Mute Event",[&](auto& root){
        dm::setMuteEvent(root,index,{}, {cursor,muteChannel_,music::mutedChannel});
    });
    refreshDocument();selectMute(index,muteChannel_,cursor);if(edited&&changed)changed();
    if(requestProperties)requestProperties();
}
void Timeline::editMute(dm::MuteEvent value) {
    if(!selectedMute())return;
    const auto [track,index]=*event_;
    const bool edited=document->apply("Mute Properties",[&](auto& root){dm::setMuteEvent(root,track,index,value);});
    refreshDocument();selectMute(track,value.channel,value.time);if(edited&&changed)changed();
}
void Timeline::commit(const std::string& label,const std::function<void(producer::formats::Chunk&)>& action,
    std::optional<std::uint64_t> previousRevision) {
    const bool edited=document->apply(label,action,producer::project::Document::HistoryOnSave::retain,previousRevision);
    refreshDocument();
    if(edited&&changed)changed();
    notifySelection();
}
std::optional<dm::WaveItem> Timeline::selectedWave() const {return canvas_->selectedWave();}
std::optional<desktop::WavePartAudition> Timeline::wavePartAudition(std::optional<dm::WavePartAddress> part) const {
    if(!part)part=wavePart_;
    return part?canvas_->wavePartAudition(*part):std::nullopt;
}
void Timeline::selectWave(dm::WaveAddress address){
    clearSelection(false);
    wavePart_=dm::WavePartAddress{address.track,address.part};
    waves_={address};kind_=Selection::wave;
    notifySelection();
}
void Timeline::revealWavePart(dm::WavePartAddress address){canvas_->revealWavePart(address);}
void Timeline::editWaveTime(std::int64_t start,std::int64_t duration){
    if(waves_.size()==1)commit("Wave Placement",[&](auto& root){dm::placeWaveOnTimeline(root,waves_.front(),start,duration);});
}
void Timeline::changedNotes(const std::string& label,const std::vector<dm::NoteChange>& changes) {
    if(changes.empty())return;
    std::vector<std::size_t> mapping;
    const bool edited=document->apply(label,[&](auto& root){mapping=dm::changeNotes(root,track_,changes);});
    const auto previousNoteIndex=statusNoteIndex_;
    canvas_->adoptEventChannel(changes.front().note.channel);
    if(previousNoteIndex){
        const auto status=std::ranges::find(changes,*previousNoteIndex,&dm::NoteChange::index);
        statusNoteIndex_=status==changes.end()?std::nullopt:std::optional(mapping[status-changes.begin()]);
    }
    selection_.notes=std::move(mapping);kind_=Selection::note;refreshDocument();if(edited&&changed)changed();notifySelection();
}
void Timeline::editSelected(const std::string& label,const std::function<void(music::Note&)>& action) {
    std::vector<dm::NoteChange> changes;for(const auto& ref:document->segment().notes)if(ref.track==track_&&selectedContains(selection_.notes,ref.index)){auto note=ref.note;action(note);changes.push_back({ref.index,note,{}});}if(!changes.empty())changedNotes(label,changes);
}
void Timeline::setOwnership(Tick value) {
    const auto first=selected();if(!first)return;const auto delta=value-first->note.logicalTime;std::vector<dm::NoteChange> changes;
    for(const auto& ref:document->segment().notes)if(ref.track==track_&&selectedContains(selection_.notes,ref.index))changes.push_back({ref.index,ref.note,ref.note.logicalTime+delta});changedNotes("Belongs to Beat",changes);
}
void Timeline::setOffset(std::int16_t offset) {
    std::vector<dm::NoteChange> changes;for(const auto& ref:document->segment().notes)if(ref.track==track_&&selectedContains(selection_.notes,ref.index)){auto note=ref.note;note.time=note.logicalTime+offset;changes.push_back({ref.index,note,note.logicalTime});}changedNotes("Note Offset",changes);
}
void Timeline::editCurve(music::Curve curve){
    if(const auto* selected=canvas_->selectedPatternCurve()){
        canvas_->editPatternCurve({curve,selected->variations});
        return;
    }
    const auto ref=selectedCurve();
    if(!ref||selection_.curves.size()!=1)return;
    editSequenceCurves({{ref->index,curve}},"Controller Curve");
}
void Timeline::editSequenceCurves(const std::vector<dm::CurveChange>& curves,const char* label){
    if(curves.empty())return;
    std::vector<std::size_t> selection;
    const bool edited=document->apply(label,[&](auto& root){selection=dm::changeCurves(root,track_,curves);});
    if(edited){
        canvas_->adoptEventChannel(curves.front().curve.channel);
        canvas_->showCurve(curves.front().curve.controller);
        selection_.curves=std::move(selection);
        kind_=Selection::curve;
        refreshDocument();
        if(changed)changed();
        notifySelection();
    }
}
void Timeline::flipSelectedSequenceCurves(bool horizontal){
    std::vector<dm::CurveChange> changes;
    for(const auto& ref:selectedCurves()){
        if(!ref.supported)return;
        auto curve=ref.curve;
        if(horizontal){
            if(curve.shape!=1){
                std::swap(curve.start,curve.end);
                if(curve.shape==2||curve.shape==3)curve.shape=5-curve.shape;
            }
        }else{
            const auto sum=music::controllerMinimum(curve.controller)+music::controllerMaximum(curve.controller);
            curve.start=static_cast<std::int16_t>(sum-curve.start);
            curve.end=static_cast<std::int16_t>(sum-curve.end);
        }
        changes.push_back({ref.index,curve});
    }
    editSequenceCurves(changes,horizontal?"Flip Controller Curves Horizontally":"Flip Controller Curves Vertically");
}
void Timeline::editTempo(music::Tempo tempo){
    const auto ref=selectedTempo();if(!ref)return;
    const auto editPosition=tempo.time==ref->tempo.time?cursor:tempo.time;
    auto index=ref->index;
    const bool edited=document->apply("Tempo",[&](auto& root){index=dm::setTempoEvent(root,ref->track,ref->index,tempo);});
    refreshDocument();
    canvas_->selectTimingCell(Selection::tempo,ref->track,editPosition,tempo.time,index);
    if(edited&&changed)changed();
}
void Timeline::editMeter(music::Meter meter){
    const auto ref=selectedMeter();if(!ref)return;
    const auto editPosition=meter.time==ref->meter.time?cursor:meter.time;
    const bool edited=document->apply("Time Signature",[&](auto& root){dm::changeMeterAtMeasure(root,ref->track,ref->index,meter);});
    refreshDocument();
    canvas_->selectTimingCell(Selection::meter,ref->track,editPosition,meter.time);
    if(edited&&changed)changed();
}
void Timeline::editChord(dm::ChordEvent value){
    if(!selectedChord())return;
    const auto [track,index]=*event_;
    std::size_t result=index;
    const auto& before=document->segment();
    const auto* old=selectedChord();
    const bool revoice=!chordFunctionality_.contains(track)&&old->harmony.subChords!=value.harmony.subChords;
    const bool edited=document->apply("Chord Properties",[&](auto& root){
        result=dm::setChordEvent(root,track,index,std::move(value));
        if(revoice)dm::preserveEmbeddedPatternPitches(root,before,track);
    });
    event_=std::pair(track,result);
    if(const auto* chord=selectedChord())cursor=chord->time;
    refreshDocument();if(edited&&changed)changed();notifySelection();
}
void Timeline::editChordLevel(unsigned level,music::SubChord value){
    const auto* chord=selectedChord();
    if(!chord)return;
    const auto [track,index]=*event_;
    const auto& before=document->segment();
    const auto selected=music::subChordForLevel(chord->harmony,level);
    auto previous=selected?chord->harmony.subChords[*selected]:music::SubChord{};
    previous.inversions=value.inversions;
    const bool revoice=!chordFunctionality_.contains(track)&&(!selected||value!=previous);
    commit("SubChord Properties",[&](auto& root){
        dm::setChordLevel(root,track,index,level,value);
        if(revoice)dm::preserveEmbeddedPatternPitches(root,before,track);
    });
}
void Timeline::editSignpost(dm::SignpostEvent value) {
    const auto* previous=selectedSignpost();
    if(!previous)return;
    const auto previousTime=previous->time;
    const auto [track,index]=*event_;
    std::size_t result=index;
    const bool edited=document->apply("SignPost Properties",[&](auto& root){result=dm::setSignpost(root,track,index,value);});
    event_=std::pair(track,result);
    if(const auto* sign=selectedSignpost();sign&&sign->time!=previousTime)cursor=sign->time;
    refreshDocument();if(edited&&changed)changed();notifySelection();
}
void Timeline::editCommand(dm::CommandEvent value) {
    const auto* previous=selectedCommand();
    if(!previous)return;
    const auto previousTime=previous->time;
    const auto [track,index]=*event_;
    std::size_t result=index;
    const bool edited=document->apply("Command Properties",[&](auto& root){
        result=dm::setCommandEvent(root,track,index,value);
    });
    event_=std::pair(track,result);
    if(const auto* command=selectedCommand();command&&command->time!=previousTime)cursor=command->time;
    refreshDocument();if(edited&&changed)changed();notifySelection();
}
void Timeline::editMarker(dm::MarkerEvent value) {
    if(!selectedMarker())return;
    const auto [track,index]=*event_;
    std::size_t result=index;
    const bool edited=document->apply("Marker Properties",[&](auto& root){result=dm::setMarkerEvent(root,track,index,value);});
    event_=std::pair(track,result);markerKind_=value.kind;cursor=value.time;
    refreshDocument();if(edited&&changed)changed();notifySelection();
}
void Timeline::editLyric(dm::LyricEvent value) {
    const auto* current=selectedLyric();
    if(!current)return;
    const auto [track,index]=*event_;
    if(value.time!=current->time){
        const auto map=dm::trackMeter(document->segment(),track);
        const auto begin=[&](Tick time){return map.boundaryAtOrBefore(time,music::Pulse::beat);};
        value.logical+=begin(value.time)-begin(current->time);
    }
    std::size_t result=index;
    const bool edited=document->apply("Lyric Properties",[&](auto& root){result=dm::setLyricEvent(root,track,index,value);});
    event_=std::pair(track,result);
    refreshDocument();if(edited&&changed)changed();notifySelection();
}
void Timeline::insertTempo(std::optional<std::size_t> requested){
    const auto& view=document->segment();
    if(cursor<0||cursor>=view.length)return;
    const auto editPosition=cursor;
    if(!requested&&kind_==Selection::tempo)requested=selectedTimingTrack();
    if(!requested&&header_)for(const auto& t:view.tracks)if(t.index==*header_&&t.classId==tempoTrackClass)requested=t.index;
    std::size_t track=requested.value_or(SIZE_MAX);
    if(!requested)for(const auto& t:view.tracks)if(t.classId==tempoTrackClass){track=t.index;break;}
    const auto map=dm::trackMeter(view,track);
    const auto at=requested?map.boundaryAtOrBefore(cursor,music::Pulse::beat):cursor;
    const bool occupied=std::any_of(view.tempoEvents.begin(),view.tempoEvents.end(),[&](const auto& e){
        return e.track==track&&(requested?map.boundaryAtOrBefore(e.tempo.time,music::Pulse::beat)==at:e.tempo.time==at);
    });
    if(!occupied)commit("Insert Tempo",[&](auto& root){
        if(track==SIZE_MAX)track=dm::addTrack(root,dm::TrackType::tempo,UINT32_MAX);
        else {dm::setTempoEvent(root,track,{}, {at,120});return;}
        if(at)dm::setTempoEvent(root,track,{}, {at,120});
    });
    canvas_->selectTimingCell(Selection::tempo,track,editPosition,at);
    if(requestProperties)requestProperties();
}
void Timeline::insertMeter(std::optional<std::size_t> requested){
    const auto& view=document->segment();
    if(cursor<0||cursor>=view.length)return;
    const auto editPosition=cursor;
    if(!requested&&kind_==Selection::meter)requested=selectedTimingTrack();
    if(!requested&&header_)for(const auto& t:view.tracks)if(t.index==*header_&&t.classId==dm::meterTrackClass)requested=t.index;
    std::size_t track=requested.value_or(SIZE_MAX);
    if(!requested)for(const auto& t:view.tracks)if(t.classId==dm::meterTrackClass){track=t.index;break;}
    const auto map=dm::trackMeter(view,track);
    auto value=canvas_->meterForInsert(track,map,cursor);value.time=map.measureStart(cursor);
    const bool occupied=std::any_of(view.meterEvents.begin(),view.meterEvents.end(),[&](const auto& e){
        return e.track==track&&e.meter.time==value.time;
    });
    if(!occupied)commit("Insert Time Signature",[&](auto& root){
        if(track==SIZE_MAX)track=dm::addTrack(root,dm::TrackType::meter);
        else {dm::changeMeterAtMeasure(root,track,{},value);return;}
        if(value.time)dm::setMeterEvent(root,track,{},value);
    });
    canvas_->selectTimingCell(Selection::meter,track,editPosition,value.time);
    if(requestProperties)requestProperties();
}
void Timeline::insertChord(){
    const auto& segment=document->segment();
    if(cursor<0||cursor>=segment.length)throw std::runtime_error("Place the Chord inside the Segment");
    const auto* selected=selectedChordTrack();
    auto track=selected?selected->index:segment.chords.empty()?SIZE_MAX:segment.chords.front().index;
    const auto at=cursor-dm::trackMeter(segment,track).position(cursor).tick;
    std::size_t index=SIZE_MAX;
    bool edited=false;
    if(track!=SIZE_MAX) {
        const auto found=std::find_if(segment.chords.begin(),segment.chords.end(),[&](const auto& item){return item.index==track;});
        for(std::size_t i=0;i<found->events.size();++i)if(found->events[i].time==at){index=i;break;}
    }
    if(index==SIZE_MAX)edited=document->apply("Insert Chord",[&](auto& root){
        if(track==SIZE_MAX)track=dm::addTrack(root,dm::TrackType::chords);
        dm::ChordEvent value;
        value.time=at;
        music::SubChord major;
        major.root=12;
        major.inversions=music::harmonyPatternMask;
        value.harmony.subChords.assign(4,major);
        for(unsigned level=0;level<value.harmony.subChords.size();++level)
            value.harmony.subChords[level].levels=std::uint32_t{1}<<level;
        index=dm::setChordEvent(root,track,{},std::move(value));
    });
    clearSelection();kind_=Selection::chord;event_=std::pair(track,index);
    if(const auto* chord=selectedChord())cursor=chord->time;
    refreshDocument();if(edited&&changed)changed();notifySelection();
    if(requestProperties)requestProperties();
}
void Timeline::insertSignpost(){
    const auto& segment=document->segment();
    if(cursor<0||cursor>=segment.length)throw std::runtime_error("Place the SignPost inside the Segment");
    const auto* current=selectedSignpostTrack();
    const auto* target=current?current:segment.signposts.empty()?nullptr:&segment.signposts.front();
    auto track=target?target->index:SIZE_MAX;
    std::size_t index=SIZE_MAX;
    if(target) {
        const auto map=dm::trackMeter(segment,track);
        const auto measure=map.position(cursor).measure-1;
        for(std::size_t i=0;i<target->events.size();++i)if(target->events[i].measure==measure){index=i;break;}
    }
    bool edited=false;
    if(index==SIZE_MAX)edited=document->apply("Insert SignPost",[&](auto& root){
        if(track==SIZE_MAX)track=dm::addTrack(root,dm::TrackType::signposts);
        index=dm::setSignpost(root,track,{}, {cursor});
    });
    clearSelection();kind_=Selection::signpost;event_=std::pair(track,index);
    refreshDocument();if(edited&&changed)changed();notifySelection();
    if(requestProperties)requestProperties();
}
void Timeline::insertCommand(){
    if(!canCommand(editInsertCommand,{}))return;
    const auto& segment=document->segment();
    const auto* target=commandTrackForInsertion();
    auto track=target?target->index:SIZE_MAX;
    const auto at=dm::trackMeter(segment,track).measureStart(cursor);
    std::size_t index=SIZE_MAX;
    const bool edited=document->apply("Insert Command",[&](auto& root){
        if(track==SIZE_MAX)track=dm::addTrack(root,dm::TrackType::commands);
        dm::CommandEvent value;value.time=at;value.groove=1;
        index=dm::setCommandEvent(root,track,{},value);
    });
    clearSelection();kind_=Selection::command;event_=std::pair(track,index);
    if(const auto* command=selectedCommand())cursor=command->time;
    refreshDocument();if(edited&&changed)changed();notifySelection();
    if(requestProperties)requestProperties();
}
void Timeline::insertMarker(){
    const auto& tracks=document->segment().markers;
    const auto* target=selectedMarkerTrack();
    const auto at=target?dm::trackMeter(document->segment(),target->index).boundaryAtOrBefore(cursor,music::Pulse::grid):cursor;
    if(!target&&!tracks.empty())target=&tracks.front();
    auto track=target?target->index:SIZE_MAX;
    std::size_t index=SIZE_MAX;
    if(target){
        if(!target->issue.empty())throw std::runtime_error(target->issue);
        for(std::size_t i=0;i<target->events.size();++i)
            if(target->events[i].time==at&&target->events[i].kind==markerKind_){index=i;break;}
    }
    const bool edited=index==SIZE_MAX&&document->apply("Insert Marker",[&](auto& root){
        if(track==SIZE_MAX)track=dm::addTrack(root,dm::TrackType::markers);
        index=dm::setMarkerEvent(root,track,{}, {at,markerKind_});
    });
    clearSelection();kind_=Selection::marker;event_=std::pair(track,index);
    refreshDocument();if(edited&&changed)changed();notifySelection();
    if(requestProperties)requestProperties();
}
void Timeline::insertLyric(){
    if(!canCommand(editInsertLyric,{}))return;
    const auto* target=lyricTrackForInsertion();
    auto track=target?target->index:SIZE_MAX;
    const auto map=dm::trackMeter(document->segment(),track);
    const auto at=map.boundaryAtOrBefore(cursor,music::Pulse::beat);
    std::size_t index=SIZE_MAX;
    const bool edited=document->apply("Insert Lyric",[&](auto& root){
        if(track==SIZE_MAX)track=dm::addTrack(root,dm::TrackType::lyrics);
        index=dm::setLyricEvent(root,track,{}, {at,at,16,{}});
    });
    clearSelection();kind_=Selection::lyric;event_=std::pair(track,index);
    refreshDocument();if(edited&&changed)changed();notifySelection();
    if(requestProperties)requestProperties();
}
void Timeline::insertCurve(Tick at,int value){
    music::Curve curve;
    curve.controller=controller_;curve.channel=newChannel_;curve.time=at;
    curve.start=curve.end=curve.reset=static_cast<std::int16_t>(value);
    insertCurve(curve,true);
}
void Timeline::insertCurve(music::Curve curve,bool showProperties){
    std::size_t index=0;
    commit("Insert Controller",[&](auto& root){index=dm::insertCurve(root,track_,curve);});
    canvas_->adoptEventChannel(curve.channel);canvas_->showCurve(curve.controller);
    clearSelection();kind_=Selection::curve;selection_.curves={index};notifySelection();
    if(showProperties&&requestProperties)requestProperties();
}
bool Timeline::canCommand(int id,const EditorClipboard& data) const {
    if(document->kind()!=dm::Kind::segment)return false;
    if(id==editPaste||id==editPasteOverwrite){
        if(const auto* copy=std::get_if<CopiedTrackRange>(&data)){
            const auto& view=document->segment();
            if(selectedStrips_.empty()&&rulerSelected_&&trackRangeFits(view,*copy,cursor)&&
                std::ranges::any_of(copy->strips,[](const auto& strip){return strip.type==dm::markerTrackClass;}))
                return true;
            return !trackRangeDestinations(view,*copy,selectedStrips_,header_?nullptr:selectedMarkerTrack(),cursor).empty();
        }
    }
    if(rulerSelected_&&range_&&!selectedStrips_.empty()&&(id==editCopy||id==editCut||id==editDelete)){
        const auto& view=document->segment();
        if(std::ranges::any_of(view.tracks,[&](const auto& track){
            return selectedStrips_.contains(track.index)&&!editableTrackRange(track.classId);
        }))return false;
        return !selectedTrackEvents(view,selectedStrips_,range_->first,range_->second).empty();
    }
    if(canvas_->focusedPatternSwitch()){
        if(id==editSelectAll)return canvas_->canSelectAllPatternSwitches();
        if(id==editDelete)return patternSwitchStatusTime().has_value();
    }
    if(id==editSelectAll&&kind_==Selection::parameter)return canvas_->canSelectAllParamCurves();
    if(kind_==Selection::scriptCall&&(id==editCopy||id==editCut||id==editPaste||
                                     id==editPasteOverwrite||id==editSelectAll)){
        const auto* track=selectedScriptTrack();
        if(!track||header_||track->referenceTime||!track->issue.empty())return false;
        if(id==editSelectAll)return !track->events.empty();
        if(id==editCopy){
            const auto copyable=[](const dm::ScriptTrackEvent& event){
                return event.issue.empty()&&dm::supportedScriptTiming(event.timing)&&
                    (!event.reference||!event.routine.empty());
            };
            if(const auto* group=selectedScriptRoutineGroup())
                return !group->events.empty()&&std::ranges::all_of(group->events,[&](auto index){return copyable(track->events[index]);});
            const auto* event=selectedScriptCall();
            return event&&copyable(*event);
        }
        if((id!=editPaste&&id!=editPasteOverwrite)||multipleScriptRoutinesSelected())return false;
        const auto* copy=std::get_if<CopiedScriptRoutines>(&data);
        if(!copy||copy->events.empty())return false;
        const auto length=document->segment().length;
        const auto beat=scriptPasteBeat(*track);
        const auto fits=[&](Tick tick){return tick>=0&&tick<length;};
        return fits(beat)&&std::ranges::all_of(copy->events,[&](const auto& event){
            return fits(beat+event.time)&&fits(beat+event.logical);
        });
    }
    if(kind_==Selection::segmentRef){
        const auto* track=selectedSegmentRefTrack();
        const bool group=track&&!selectedSegmentTriggers_.empty()&&selectedSegmentTriggers_.back()<track->events.size();
        if(id==editSelectAll)return track&&track->issue.empty()&&!header_&&!track->events.empty();
        if(id==editDelete)return group||selectedSegmentRef();
        if(id==editCopy||id==editCut){
            const auto* selected=selectedSegmentRef();
            if(group)return std::ranges::all_of(selectedSegmentTriggers_,[&](auto index){return track->events[index].issue.empty();});
            return selected&&selected->issue.empty();
        }
        if(id==editPaste||id==editPasteOverwrite){
            const auto* copy=std::get_if<CopiedSegmentTriggers>(&data);
            if(!track||!track->issue.empty()||header_||!copy||copy->events.empty())return false;
            const auto length=document->segment().length;
            const auto begin=segmentTriggerPasteCell(track->index).first;
            return begin>=0&&begin<length&&std::ranges::all_of(copy->events,[&](const auto& event){
                const auto time=begin+event.time;
                return time>=0&&time<length&&begin+event.logical<length;
            });
        }
        if(id==editInsertSegmentRef&&!selectedSegmentTriggers_.empty())return false;
    }
    const auto* part=canvas_->activePart();
    const bool sequence=part&&kind_!=Selection::band&&!selectedTimingTrack()&&(!header_||*header_==track_);
    const auto inRange=[&](std::size_t track,std::uint32_t channel,Tick at){
        return track==track_&&channel==partChannel_&&(!range_||(at>=range_->first&&at<range_->second));
    };
    const auto sequenceEvents=[&](bool ccOnly){
        const auto& view=document->segment();
        if(!ccOnly&&std::any_of(view.notes.begin(),view.notes.end(),[&](const auto& ref){
            return inRange(ref.track,ref.note.channel,ref.note.time);
        }))return true;
        return (ccOnly||range_)&&std::any_of(view.curves.begin(),view.curves.end(),[&](const auto& ref){
            return inRange(ref.track,ref.curve.channel,ref.curve.time)&&(!ccOnly||ref.curve.controller==controller_);
        });
    };
    const auto selected=[&]{return range_?sequenceEvents(false):!selection_.notes.empty()||!selection_.curves.empty();};
    if(id==editAddSequencePart)return true;
    if(id==editInsertNote){
        if(const auto pattern=canvas_->selectedPatternPart())return canvas_->canInsertPatternNote(*pattern);
        return sequence&&part->expanded&&
            (kind_==Selection::note||kind_==Selection::segment||kind_==Selection::trackHeader)&&!wavePart_;
    }
    if(id==editCopy||id==editCut)return wavePart_?!waves_.empty():sequence&&selected();
    if(id==editPaste||id==editPasteOverwrite)return wavePart_?id==editPaste&&std::holds_alternative<CopiedWaveEvents>(data)
        :kind_!=Selection::chord&&kind_!=Selection::signpost&&kind_!=Selection::command&&kind_!=Selection::marker&&kind_!=Selection::lyric&&kind_!=Selection::mute&&kind_!=Selection::parameter&&kind_!=Selection::styleRef&&kind_!=Selection::scriptCall&&kind_!=Selection::chordMapRef&&kind_!=Selection::chordMapHeader&&sequence&&std::holds_alternative<CopiedSequence>(data);
    if(id==editDelete)return !waves_.empty()||(sequence&&selected())||selectedTempo().has_value()||selectedMeter().has_value()||selectedBand()||
        selectedChord()||selectedSignpost()||selectedCommand()||selectedMarker()||selectedLyric()||selectedMute()||
        selectedParamCurve()||hasParamCurveGroup()||selectedSegmentRef()||selectedScriptCall()||
        selectedChordMapRef()||(selectedStyleRef()&&!document->root().find("LIST","sply"));
    if(id==editQuantize)return !selection_.notes.empty();
    if(id==editQuantizeNotes||id==editVelocity)
        return sequence&&part->expanded&&!wavePart_&&!canvas_->focusedCC()&&
            (kind_==Selection::note||kind_==Selection::trackHeader||kind_==Selection::segment);
    if(id==editSelectAll)return wavePart_.has_value()||canvas_->focusedCC()||(sequence&&kind_!=Selection::command&&kind_!=Selection::marker&&kind_!=Selection::lyric&&kind_!=Selection::mute&&kind_!=Selection::parameter&&kind_!=Selection::segmentRef&&kind_!=Selection::styleRef&&kind_!=Selection::scriptCall&&sequenceEvents(canvas_->focusedCC()));
    if(id==editInsertChord&&kind_==Selection::chord&&header_)return false;
    if(id==editInsertCurve)return sequence;
    if(id==editInsertTempo||id==editInsertMeter){
        if(cursor<0||cursor>=document->segment().length)return false;
        return id==editInsertTempo?!selectedTempo():!selectedMeter();
    }
    if(id==editInsertCommand){
        const auto& segment=document->segment();
        if(cursor<0||cursor>=segment.length)return false;
        const auto* track=commandTrackForInsertion();
        return !track||(track->issue.empty()&&!commandInMeasure(*track,dm::trackMeter(segment,track->index),cursor));
    }
    if(id==editInsertMarker){
        const auto* track=selectedMarkerTrack();
        return cursor>=0&&cursor<document->segment().length&&!selectedMarker()&&(!track||track->issue.empty());
    }
    if(id==editInsertLyric){
        const auto& segment=document->segment();
        if(cursor<0||cursor>=segment.length||selectedLyric())return false;
        const auto* track=lyricTrackForInsertion();
        if(!track)return true;
        const auto meter=dm::trackMeter(segment,track->index);
        const auto begin=meter.boundaryAtOrBefore(cursor,music::Pulse::beat);
        const auto end=meter.boundaryAtOrAfter(begin+1,music::Pulse::beat);
        return track->issue.empty()&&std::none_of(track->events.begin(),track->events.end(),[&](const auto& event){
            return event.time>=begin&&event.time<end;
        });
    }
    if(id==editInsertMute){
        const auto* track=selectedMuteTrack();const auto* event=selectedMute();
        return track&&track->issue.empty()&&(!event||event->time!=cursor);
    }
    if(id==editInsertParam){
        const auto* track=selectedParamTrack();
        return track&&track->issue.empty()&&cursor>=0&&cursor<document->segment().length&&(!selectedParamObject()||selectedParamLane());
    }
    if(id==editInsertSegmentRef){const auto* track=selectedSegmentRefTrack();return track&&track->issue.empty()&&bool(assignSegmentRef);}
    if(id==editAddScriptTrack)return true;
    if(id==editInsertScriptCall){
        const auto* track=selectedScriptTrack();
        const auto time=scriptEditTime();
        return track&&track->issue.empty()&&!track->referenceTime&&!multipleScriptRoutinesSelected()&&time>=0&&time<document->segment().length;
    }
    if(id==editAddStyleTrack||id==editInsertStyleRef){
        if(document->root().find("LIST","sply"))return false;
        return id==editAddStyleTrack||(selectedStyleTrack()&&styleIssue_.empty()&&cursor>=0&&cursor<document->segment().length);
    }
    return id>=editInsertTempo&&id<=editAddSegmentRef;
}
void Timeline::pasteScriptRoutines(int id,const CopiedScriptRoutines& copy,bool crossProject,bool showTrackProperties){
    const auto& track=*selectedScriptTrack();
    const auto index=track.index;
    const auto beat=scriptPasteBeat(track);
    const auto& segment=document->segment();
    const auto meter=dm::trackMeter(segment,index);
    const auto displayBeat=[&](Tick time){return dm::scriptStartBeat(meter,time,segment.length);};
    const auto sourceFolder=copy.owner.parent_path();
    const auto targetFolder=document->path().parent_path();
    auto events=copy.events;
    std::set<Tick> pastedTimes;
    for(auto& event:events){
        event.time+=beat;
        event.logical+=beat;
        pastedTimes.insert(event.time);
        if(!crossProject&&event.reference&&sourceFolder!=targetFolder)
            event.reference->filename=producer::project::rebaseRelativeReference(
                sourceFolder,targetFolder,event.reference->filename);
    }
    const auto firstBeat=copy.wholeRowLength?beat:displayBeat(*pastedTimes.begin());
    const auto lastBeat=displayBeat(*pastedTimes.rbegin());
    std::vector<std::size_t> replaced;
    for(std::size_t slot=0;slot<track.events.size();++slot){
        const auto& event=track.events[slot];
        if(!event.issue.empty())continue;
        const auto cell=displayBeat(event.time);
        const bool inRange=cell>=firstBeat&&(copy.wholeRowLength?cell<beat+*copy.wholeRowLength:cell<=lastBeat);
        if(id==editPaste?pastedTimes.contains(event.time):inRange)replaced.push_back(slot);
    }
    std::vector<std::size_t> inserted;
    inserted.reserve(events.size());
    commit(pasteScriptRoutinesLabel,[&](auto& root){
        for(auto slot=replaced.rbegin();slot!=replaced.rend();++slot)dm::deleteScriptTrackEvent(root,index,*slot);
        for(const auto& event:events)inserted.push_back(dm::setScriptTrackEvent(root,index,{},event));
    });
    emptyScriptCell_.reset();
    if(inserted.size()==1)event_=std::pair(index,inserted.front());
    else{
        event_=std::pair(index,SIZE_MAX);
        scriptRoutineGroup_=ScriptRoutineGroup{std::move(inserted),document->revision(),false};
    }
    showScriptTrackAfterPaste_=showTrackProperties;
    notifySelection();
}
void Timeline::perform(int id,EditorClipboard& data) {
    if(!canCommand(id,data))return;
    if(id==editQuantizeNotes||id==editVelocity){
        openNoteBatch(id==editVelocity?desktop::NoteBatchAction::velocity:desktop::NoteBatchAction::quantize);
        return;
    }
    if(id==editPaste||id==editPasteOverwrite){
        if(const auto* copy=std::get_if<CopiedTrackRange>(&data)){
            const auto& view=document->segment();
            const auto destinations=trackRangeDestinations(view,*copy,selectedStrips_,header_?nullptr:selectedMarkerTrack(),cursor);
            if(destinations.empty())return;
            PastedTrackRange pasted;
            commit(id==editPaste?"Paste Track Range":"Overwrite Track Range",[&](auto& root){
                pasted=pasteTrackEvents(root,view,*copy,destinations,cursor,id==editPasteOverwrite);
            });
            clearSelection(false);
            pastedTrackRange_=std::move(pasted);
            pastedTrackRangeRevision_=document->revision();
            if(!pastedTrackRange_.markers.empty()){
                const auto& [track,indices]=*pastedTrackRange_.markers.begin();
                kind_=Selection::marker;
                event_=std::pair(track,multipleMarkersSelected()?SIZE_MAX:indices.front());
                if(const auto* marker=selectedMarker()){
                    markerKind_=marker->kind;
                    pastedTrackRange_.markers.clear();
                }
            }
            notifySelection();
            return;
        }
    }
    if(rulerSelected_&&range_&&!selectedStrips_.empty()&&(id==editCopy||id==editCut||id==editDelete)){
        const auto [begin,end]=*range_;
        const auto& view=document->segment();
        const auto selection=selectedTrackEvents(view,selectedStrips_,begin,end);
        std::optional<CopiedTrackRange> copy;
        if(id!=editDelete)copy=copyTrackEvents(document->root(),view,selection,begin,end);
        if(id!=editCopy){
            commit(id==editCut?"Cut Track Range":"Delete Track Range",[&](auto& root){
                removeTrackEvents(root,selection,begin,end);
            });
            clearSelection();
        }
        if(copy)data=std::move(*copy);
        return;
    }
    if(kind_==Selection::scriptCall){
        if(id==editSelectAll){
            std::vector<std::size_t> items(selectedScriptTrack()->events.size());
            std::iota(items.begin(),items.end(),std::size_t{0});
            scriptRoutineGroup_=ScriptRoutineGroup{std::move(items),document->revision(),true};
            emptyScriptCell_.reset();
            focusEditor();
            notifySelection();
            return;
        }
        if(id==editCopy){
            const auto& track=*selectedScriptTrack();
            const auto& segment=document->segment();
            CopiedScriptRoutines copy{{},document->path(),{},scriptPasteProject?scriptPasteProject():std::filesystem::path{}};
            if(const auto* group=selectedScriptRoutineGroup()){
                copy.events.reserve(group->events.size());
                for(auto index:group->events)copy.events.push_back(track.events[index]);
                if(group->wholeRow)copy.wholeRowLength=segment.length;
            }else copy.events.push_back(*selectedScriptCall());
            const auto meter=dm::trackMeter(segment,track.index);
            const auto first=std::ranges::min_element(copy.events,{},&dm::ScriptTrackEvent::time);
            const auto beat=dm::scriptStartBeat(meter,first->time,segment.length);
            for(auto& event:copy.events){
                event.time-=beat;
                event.logical-=beat;
            }
            data=std::move(copy);
            return;
        }
        if(id==editPaste||id==editPasteOverwrite){
            const auto& copy=std::get<CopiedScriptRoutines>(data);
            const auto project=scriptPasteProject?scriptPasteProject():std::filesystem::path{};
            if(resolveScriptPaste&&!copy.project.empty()&&!project.empty()&&copy.project!=project){
                resolveScriptPaste(copy,[safe=Reference(this),id,
                    revision=document->revision(),address=event_,position=scriptEditTime()](CopiedScriptRoutines resolved,bool showTrackProperties){
                    if(safe&&safe->document->revision()==revision&&safe->kind_==Selection::scriptCall&&
                        safe->event_==address&&safe->scriptEditTime()==position&&!safe->header_)
                        safe->pasteScriptRoutines(id,resolved,true,showTrackProperties);
                });
            }else pasteScriptRoutines(id,copy,false,false);
            return;
        }
    }
    if(kind_==Selection::segmentRef){
        if(id==editSelectAll){
            const auto& track=*selectedSegmentRefTrack();
            std::vector<std::size_t> items(track.events.size());
            std::iota(items.begin(),items.end(),std::size_t{0});
            selectSegmentTriggers(track.index,std::move(items),segmentTriggerPasteCell(track.index).first);
            focusEditor();
            return;
        }
        if(id==editCopy||id==editCut||id==editDelete){
            const auto& track=*selectedSegmentRefTrack();
            const bool group=!selectedSegmentTriggers_.empty();
            const auto items=group?selectedSegmentTriggers_:std::vector{event_->second};
            const auto position=segmentTriggerPasteCell(track.index).first;
            CopiedSegmentTriggers copy{{},document->path()};
            if(id!=editDelete){
                copy.events.reserve(items.size());
                for(auto index:items)copy.events.push_back(track.events[index]);
                const auto first=std::ranges::min_element(copy.events,{},&dm::SegmentTrigger::logical)->logical;
                for(auto& event:copy.events){event.time-=first;event.logical-=first;}
            }
            if(id==editCopy){data=std::move(copy);return;}
            if(!document->apply(id==editCut?cutSegmentTriggerLabel:"Delete SegmentRef",[&](auto& root){
                for(auto item=items.rbegin();item!=items.rend();++item)dm::deleteSegmentTrigger(root,track.index,*item);
            },producer::project::Document::HistoryOnSave::retain))return;
            event_->second=SIZE_MAX;
            selectedSegmentTriggers_.clear();
            if(id==editCut||group)segmentTriggerCell_=SegmentTriggerCell{position,TriggerCellHighlight::none};
            if(id==editCut)data=std::move(copy);
            refreshDocument();
            if(changed)changed();
            notifySelection();
            return;
        }
        if(id==editPaste||id==editPasteOverwrite){
            pasteSegmentTriggers(std::get<CopiedSegmentTriggers>(data),id==editPasteOverwrite);
            return;
        }
    }
    if(canvas_->focusedPatternSwitch()){
        if(id==editSelectAll){canvas_->selectAllPatternSwitches();return;}
        if(id==editDelete){canvas_->deleteSelectedPatternSwitches();return;}
    }
    if(id==editSelectAll&&kind_==Selection::parameter){
        std::vector<std::size_t> indices(selectedParamLane()->curves.size());
        std::iota(indices.begin(),indices.end(),0);
        const auto prior=hasParamCurveGroup()?paramCurveGroup_->priorCurveIndex:
            parameterCurveForProperties()&&canvas_->echoParameterNameFor(*param_).isNotEmpty()
                ?std::optional(event_->second):std::nullopt;
        setParamCurveSelection(std::move(indices),prior);
        focusEditor();notifySelection();return;
    }
    if(const auto lane=wavePart_){
        if(id==editCopy||id==editCut){
            CopiedWaveEvents copy{dm::copyWaveItems(document->root(),waves_),document->path()};
            if(id==editCut){
                commit("Cut Wave Events",[&](auto& root){dm::deleteWaveItems(root,waves_);});
                waves_.clear();notifySelection();
            }
            data=std::move(copy);return;
        }
        if(id==editPaste){
            const auto& copy=std::get<CopiedWaveEvents>(data);
            if(copy.owner.parent_path()!=document->path().parent_path()
                &&std::any_of(copy.items.begin(),copy.items.end(),[](const auto& item){return !item.reference().filename.empty();}))
                throw std::runtime_error("Wave paste cannot change the base folder of a stored filename reference");
            std::vector<dm::WaveAddress> pasted;
            commit("Paste Wave Events",[&](auto& root){
                pasted=dm::pasteWaveItems(root,*lane,copy.items,cursor);
                if(validateWaveEdit)validateWaveEdit(root);
            });
            waves_=std::move(pasted);notifySelection();return;
        }
        if(id==editDelete){
            commit("Delete Wave Events",[&](auto& root){dm::deleteWaveItems(root,waves_);});
            waves_.clear();notifySelection();return;
        }
        if(id==editSelectAll){
            waves_=canvas_->selectVisibleWaves(*lane);
            notifySelection();return;
        }
    }
    const bool cutting=id==editCut;
    if(id==editCopy||cutting){
        CopiedSequence copy;
        if(range_){
            copy.events=dm::copySequenceRange(document->root(),track_,range_->first,range_->second,partChannel_);
            if(rulerSelected_&&!cutting)copy.rulerMeter=dm::trackMeter(document->segment(),track_).at(range_->first);
        }else copy.events=dm::copySequenceSelection(document->root(),track_,selection_);
        data=std::move(copy);
        if(!cutting)return;
        id=editDelete;
    }
    if(id==editDelete){
        if(const auto address=selectedBand()){
            event_->second=SIZE_MAX;
            commit("Delete Band",[&](auto& root){dm::deleteBandEvent(root,*address);});
            return;
        }
        if(selectedChord()){
            const auto [track,index]=*event_;
            commit("Delete Chord",[&](auto& root){dm::deleteChordEvent(root,track,index);});
            event_=std::pair(track,SIZE_MAX);notifySelection();return;
        }
        if(selectedSignpost()){
            const auto [track,index]=*event_;
            commit("Delete SignPost",[&](auto& root){dm::deleteSignpost(root,track,index);});
            event_=std::pair(track,SIZE_MAX);notifySelection();return;
        }
        if(selectedCommand()){
            const auto [track,index]=*event_;
            event_=std::pair(track,SIZE_MAX);
            commit("Delete Command",[&](auto& root){dm::deleteCommandEvent(root,track,index);});
            return;
        }
        if(selectedMarker()||selectedLyric()){
            const auto [track,index]=*event_;
            const bool marker=kind_==Selection::marker;
            if(const auto* lyric=selectedLyric())cursor=lyric->time;
            event_=std::pair(track,SIZE_MAX);
            commit(marker?"Delete Marker":"Delete Lyric",[&](auto& root){
                if(marker)dm::deleteMarkerEvent(root,track,index);else dm::deleteLyricEvent(root,track,index);
            });
            return;
        }
        if(selectedMute()){
            const auto [track,index]=*event_;
            event_=std::pair(track,SIZE_MAX);
            commit("Delete Mute Event",[&](auto& root){dm::deleteMuteEvent(root,track,index);});
            return;
        }
        if(hasParamCurveGroup()){
            const auto address=*param_;
            auto indices=paramCurveGroup_->indices;
            std::ranges::sort(indices,std::greater{});
            commit("Delete Parameter Curves",[&](auto& root){
                for(const auto i:indices)dm::deleteParamCurve(root,address,i);
            });
            paramCurveGroup_.reset();return;
        }
        if(selectedParamCurve()){
            const auto address=*param_;
            const auto index=event_->second;
            commit("Delete Parameter Curve",[&](auto& root){dm::deleteParamCurve(root,address,index);});
            event_=std::pair(address.track,SIZE_MAX);notifySelection();return;
        }
        if(selectedScriptCall()){
            const auto [track,index]=*event_;event_=std::pair(track,SIZE_MAX);
            commit("Delete Script Routine",[&](auto& root){dm::deleteScriptTrackEvent(root,track,index);});return;
        }
        if(selectedStyleRef()){
            const auto [track,index]=*event_;event_=std::pair(track,SIZE_MAX);
            commit("Delete Style reference",[&](auto& root){dm::deleteStyleReference(root,track,index);});return;
        }
        if(selectedChordMapRef()){
            const auto [track,index]=*event_;event_->second=SIZE_MAX;
            commit("Delete Chordmap Reference",[&](auto& root){dm::deleteChordMapReference(root,track,index);});return;
        }
        if(const auto ref=selectedTempo()){
            commit("Delete Tempo",[&](auto& root){dm::deleteTempoEvent(root,ref->track,ref->index);});
            canvas_->selectTimingCell(Selection::tempo,ref->track,ref->tempo.time,ref->tempo.time,ref->index);return;
        }
        if(const auto ref=selectedMeter()){
            commit("Delete Time Signature",[&](auto& root){dm::deleteMeterEvent(root,ref->track,ref->index);});
            canvas_->selectTimingCell(Selection::meter,ref->track,ref->meter.time);return;
        }
        const auto selection=selection_;const auto range=range_;
        const auto cutNote=cutting?noteForStatus():std::nullopt;
        commit(cutting?"Cut Sequence":"Delete Sequence",[&](auto& root){
            if(range)dm::deleteSequenceRange(root,track_,range->first,range->second,partChannel_);
            else dm::deleteSequenceSelection(root,track_,selection);
        });
        clearSelection(false);
        if(cutNote)cutNoteStart_=cutNote->note.time;
        notifySelection();
    }else if(id==editPaste||id==editPasteOverwrite){
        const auto& copy=std::get<CopiedSequence>(data);
        const auto& view=document->segment();
        const auto* part=vertical_?nullptr:canvas_->sequenceInsertionPart();
        // Use the same start as the piano roll's insertion preview.
        const auto at=part?canvas_->sequenceInsertPosition(*part,view,dm::trackMeter(view,track_),cursor):cursor;
        // A ruler-only Copy keeps Paste available across meters without editing the destination.
        if(const auto& source=copy.rulerMeter){
            const auto destination=dm::trackMeter(view,track_).at(at);
            if(source->beats!=destination.beats||source->denominator!=destination.denominator)return;
        }
        const bool overwrite=id==editPasteOverwrite;
        dm::SequenceSelection pasted;
        commit(overwrite?"Overwrite Sequence":"Insert Sequence",[&](auto& root){
            pasted=dm::pasteSequence(root,track_,copy.events,at,overwrite,partChannel_);
        });
        range_.reset();rulerSelected_=false;rulerActive_=false;header_.reset();
        statusNoteIndex_.reset();cutNoteStart_.reset();
        selection_=std::move(pasted);kind_=selection_.notes.empty()?Selection::curve:Selection::note;
        if(kind_==Selection::curve)if(const auto curve=selectedCurve())canvas_->showCurve(curve->curve.controller);
        notifySelection();
    }
    else if(id==editSelectAll){
        const auto previousNote=noteForStatus();
        clearSelection();
        if(canvas_->focusedCC()){
            for(const auto& ref:document->segment().curves)
                if(ref.track==track_&&ref.curve.channel==partChannel_&&ref.curve.controller==controller_)
                    selection_.curves.push_back(ref.index);
            kind_=Selection::curve;
        }else{
            for(const auto& ref:document->segment().notes)
                if(ref.track==track_&&ref.note.channel==partChannel_)selection_.notes.push_back(ref.index);
            if(previousNote)statusNoteIndex_=previousNote->index;
            kind_=Selection::note;
        }
        notifySelection();
    }
    else if(id==editQuantize)editSelected("Quantize to Snap",[&](auto& n){
        if(const auto pulse=snapPulse(snap_)){
            const auto meter=dm::trackMeter(document->segment(),track_);
            const auto before=meter.boundaryAtOrBefore(n.time,*pulse),after=meter.boundaryAtOrAfter(n.time,*pulse);
            n.time=n.time-before<after-n.time?before:after;
        }else n.time=snapped(n.time,track_);
    });
    else if(id==editInsertTempo)insertTempo();else if(id==editInsertMeter)insertMeter();
    else if(id==editInsertCurve)insertCurve(cursor,controller_.type==3?0:100);
    else if(id==editInsertNote){
        if(const auto pattern=canvas_->selectedPatternPart())canvas_->insertPatternNote(*pattern);
        else canvas_->insertNote();
    }
    else if(id==editAddSequencePart){
        if(!canvas_->openSelectedPatternPartDisplay())showAddSequenceParts();
    }
    else if(id==editInsertChord)insertChord();
    else if(id==editInsertSignpost)insertSignpost();
    else if(id==editInsertCommand)insertCommand();
    else if(id==editInsertMarker)insertMarker();
    else if(id==editInsertLyric)insertLyric();
    else if(id==editInsertMute)insertMute();
    else if(id==editInsertParam)insertParamCurve();
    else if(id==editInsertSegmentRef)insertSegmentRef(true);
    else if(id==editInsertStyleRef)insertStyleRef();
    else if(id==editInsertScriptCall)insertScriptCall(true);
    else if(id==editAddScriptTrack){
        std::size_t track=0;
        commit("Insert Script Track",[&](auto& root){track=dm::addTrack(root,dm::TrackType::scripts,UINT32_MAX);});
        selectScriptCall(track,SIZE_MAX);
    }
    else if(id==editAddStyleTrack){
        std::size_t track=0;
        commit("Insert Style Track",[&](auto& root){track=dm::addTrack(root,dm::TrackType::styles);});
        selectStyleRef(track,SIZE_MAX);if(requestProperties)requestProperties();
    }
    else if((id>=editAddSequence&&id<=editAddChord)||id==editAddSignpost||id==editAddCommand||id==editAddMarker||id==editAddLyric||id==editAddMute||id==editAddParam||id==editAddSegmentRef){
        const dm::TrackType types[]{dm::TrackType::sequence,dm::TrackType::tempo,dm::TrackType::meter,dm::TrackType::bands,dm::TrackType::chords};
        const auto type=id==editAddSegmentRef?dm::TrackType::segmentRefs:id==editAddParam?dm::TrackType::parameters:id==editAddMute?dm::TrackType::mutes:id==editAddLyric?dm::TrackType::lyrics:id==editAddMarker?dm::TrackType::markers:
            id==editAddCommand?dm::TrackType::commands:id==editAddSignpost?dm::TrackType::signposts:types[id-editAddSequence];
        std::size_t track=0;commit("Insert Track",[&](auto& root){track=dm::addTrack(root,type,type==dm::TrackType::tempo?UINT32_MAX:1);});
        if(id==editAddSequence)canvas_->selectPart({track,0},true);
        clearSelection();
        if(id>=editAddChord){
            kind_=id==editAddSegmentRef?Selection::segmentRef:id==editAddParam?Selection::parameter:id==editAddMute?Selection::mute:id==editAddLyric?Selection::lyric:id==editAddMarker?Selection::marker:
                id==editAddChord?Selection::chord:id==editAddSignpost?Selection::signpost:Selection::command;
            if(kind_==Selection::marker)markerKind_=dm::MarkerKind::play;
            if(kind_==Selection::mute)muteChannel_=0;
            if(kind_==Selection::parameter)param_=dm::ParamAddress{track};
            if(kind_==Selection::signpost)header_=track;
            event_=std::pair(track,SIZE_MAX);notifySelection();if(requestProperties)requestProperties();
        }
        refreshDocument();
    }
}
void Timeline::openNoteBatch(desktop::NoteBatchAction action) {
    if (noteBatchDialog_ && noteBatchDialog_->active()) return;
    using desktop::NoteBatchTarget;
    const bool velocity=action==desktop::NoteBatchAction::velocity;
    const juce::String prefix=velocity?"sequence-velocity.":"sequence-quantize.";
    const auto read=[&](const char* key,int initial,int low,int high){
        return noteBatchSettings_?std::clamp(noteBatchSettings_->getIntValue(prefix+key,initial),low,high):initial;
    };
    desktop::NoteBatchOptions options;
    options.target=static_cast<NoteBatchTarget>(read("target",1,1,3));
    if(velocity){
        options.start=read("start",0,-1000,1000);
        options.end=read("end",0,-1000,1000);
        options.minimum=read("minimum",1,1,127);
        options.maximum=read("maximum",127,options.minimum,127);
    }else{
        options.divisions=read("divisions",4,1,24);
        options.strength=read("strength",100,0,100);
        options.starts=quantizeStarts_;
        options.durations=quantizeDurations_;
    }
    auto* ownerView=directEditorView();
    noteBatchDialog_=desktop::showNoteBatchDialog(ownerView,action,!selection_.notes.empty(),options,
        [safe=Reference(this),action,velocity,prefix,
         revision=document->revision(),key=canvas_->activeKey()](const auto& edited){
            if(!safe)return;
            safe->focusEditor();
            if(!edited||safe->document->revision()!=revision||safe->canvas_->activeKey()!=key)return;
            try{
                safe->applyNoteBatch(action,*edited);
                if(!velocity){
                    safe->quantizeStarts_=edited->starts;
                    safe->quantizeDurations_=edited->durations;
                }
                if(auto* settings=safe->noteBatchSettings_){
                    settings->setValue(prefix+"target",static_cast<int>(edited->target));
                    if(velocity&&edited->limit){
                        settings->setValue(prefix+"minimum",edited->minimum);
                        settings->setValue(prefix+"maximum",edited->maximum);
                    }else if(velocity){
                        settings->setValue(prefix+"start",edited->start);
                        settings->setValue(prefix+"end",edited->end);
                    }else{
                        settings->setValue(prefix+"divisions",edited->divisions);
                        settings->setValue(prefix+"strength",edited->strength);
                    }
                }
            }catch(const std::exception& e){
                if(safe->failure)safe->failure(e.what());
            }
        });
}

void Timeline::applyNoteBatch(desktop::NoteBatchAction action,const desktop::NoteBatchOptions& options) {
    using desktop::NoteBatchTarget;
    const bool velocity=action==desktop::NoteBatchAction::velocity;
    if(!velocity&&(!options.strength||(!options.starts&&!options.durations)))return;
    const auto* part=canvas_->activePart();
    if(!part)return;
    const auto& view=document->segment();
    std::vector<const dm::NoteRef*> targets;
    for(const auto& ref:view.notes){
        const bool inPart=ref.track==track_&&ref.note.channel==partChannel_;
        const bool inScope=options.target==NoteBatchTarget::allParts?(ref.note.groups&part->info.groups)!=0:
            inPart&&(options.target==NoteBatchTarget::part||selectedContains(selection_.notes,ref.index));
        if(inScope)targets.push_back(&ref);
    }
    if(targets.empty())return;
    const auto [first,last]=std::ranges::minmax_element(targets,{},[](const auto* ref){return ref->note.time;});
    const auto begin=(*first)->note.time,end=(*last)->note.time;
    struct Batch {
        std::vector<dm::NoteChange> notes;
        std::optional<music::MeterMap> meter;
    };
    std::map<std::size_t,Batch> batches;
    bool hasChanges=false;
    for(const auto* ref:targets){
        auto& batch=batches[ref->track];
        auto note=ref->note;
        std::optional<Tick> logical;
        if(velocity){
            if(options.limit)note.velocity=static_cast<std::uint8_t>(std::clamp<int>(note.velocity,options.minimum,options.maximum));
            else{
                const auto fraction=begin==end?0.0:double(note.time-begin)/double(end-begin);
                const auto delta=options.start+fraction*(options.end-options.start);
                const auto value=options.percent?note.velocity*(100.0+delta)/100.0:note.velocity+delta;
                note.velocity=static_cast<std::uint8_t>(std::clamp(std::lround(value),1L,127L));
            }
        }else{
            if(!batch.meter)batch.meter=dm::trackMeter(view,ref->track);
            const auto& meter=*batch.meter;
            const auto beat=meter.beatLength(note.time);
            const auto nearest=[beat,divisions=options.divisions](Tick ticks){
                const auto n=(2*ticks*divisions+beat)/(2*beat);
                return (n*beat+divisions/2)/divisions;
            };
            const auto move=[strength=options.strength](Tick value,Tick target){
                return value+(target-value)*strength/100;
            };
            if(options.starts){
                const auto pulse=meter.boundaryAtOrBefore(note.time,music::Pulse::beat);
                const auto goal=pulse+nearest(note.time-pulse);
                const auto next=move(note.time,goal);
                if(next>=INT32_MIN&&next<=INT32_MAX){
                    note.time=next;
                    if(options.strength==100)logical=next;
                    else if(next!=ref->note.time)logical=std::clamp(ref->note.logicalTime,next-INT16_MAX,next-INT16_MIN);
                }
            }
            if(options.durations)note.duration=std::clamp<Tick>(
                move(note.duration,std::max<Tick>(1,nearest(note.duration))),1,INT32_MAX);
        }
        hasChanges|=note.time!=ref->note.time||note.duration!=ref->note.duration||note.velocity!=ref->note.velocity||
            (logical&&*logical!=ref->note.logicalTime);
        batch.notes.push_back({ref->index,note,logical});
    }
    if(!hasChanges)return;
    auto selected=selection_.notes;
    auto status=statusNoteIndex_;
    const bool changedDocument=document->apply(velocity?"Edit Velocity":"Quantize",[&](auto& root){
        for(const auto& [track,batch]:batches){
            const auto mapped=dm::changeNotes(root,track,batch.notes);
            if(track!=track_)continue;
            const auto indexAfter=[&](std::size_t before)->std::optional<std::size_t>{
                const auto found=std::ranges::find(batch.notes,before,&dm::NoteChange::index);
                return found==batch.notes.end()?std::nullopt:std::optional(mapped[found-batch.notes.begin()]);
            };
            for(auto& index:selected)
                if(const auto after=indexAfter(index))index=*after;
            if(status)status=indexAfter(*status);
        }
    });
    if(changedDocument){
        selection_.notes=std::move(selected);
        statusNoteIndex_=status;
        refreshDocument();
        if(changed)changed();
        notifySelection();
    }
}
void Timeline::setPlayhead(std::optional<Tick> tick,bool follow){
    const auto previousLeft=left_;
    const auto previousTick=playhead_;
    const bool following=tick&&follow&&isShowing();
    if(following&&!vertical_)canvas_->revealTime(*tick);
    const bool pageChanged=previousLeft!=left_||following!=followingPlayhead_;
    const bool moved=tick!=playhead_||pageChanged;
    playhead_=tick;
    followingPlayhead_=following;
    const auto instrumentsChanged=canvas_->updatePartInstruments();
    if(moved){
        if(vertical_)verticalCanvas_->updatePlaybackPosition(previousTick,instrumentsChanged.sequenceNames);
        else if(tick&&previousTick&&!pageChanged&&!instrumentsChanged.pianoKeys&&!instrumentsChanged.sequenceNames)
            canvas_->repaintPlaybackLine(*previousTick,*tick);
        else canvas_->repaint();
    }
}
void Timeline::showWavePlaybackVariations(const desktop::WaveVariations* selection,std::uint64_t loop){
    canvas_->showWavePlaybackVariations(selection,loop);
}
void Timeline::showPatternPlaybackVariations(const desktop::PreparedPatternAudition* selection,Tick tick,std::uint64_t loop){
    canvas_->showPatternPlaybackVariations(selection,tick,loop);
}
void Timeline::revealVerticalBand(std::size_t track,Tick at){
    verticalCanvas_->reveal(at,track);
    focusEditor();
}
void Timeline::revealStart(Tick tick){
    if(vertical_){verticalCanvas_->reveal(tick);return;}
    if(tick==0)canvas_->revealSequenceStart();
    else canvas_->revealTime(tick);
    canvas_->repaint();
}
void Timeline::zoomTime(bool in){
    if(vertical_)verticalCanvas_->zoomTime(in);
    else canvas_->zoomTime(in);
}
void Timeline::focusEditor(){
    if(focusDirectEditor())return;
    if(!vertical_)canvas_->focusTimelineInput();
}
void Timeline::setVertical(bool enabled){
    if(document->kind()!=dm::Kind::segment)return;
    verticalRequested_=enabled;
    updateVerticalView();
}
void Timeline::setVerticalAvailable(bool available){
    verticalAvailable_=available;
    updateVerticalView();
}
void Timeline::updateVerticalView(){
    const bool enabled=verticalRequested_&&verticalAvailable_;
    if(enabled==vertical_)return;
    const bool firstOpen=!verticalCanvas_;
    if(firstOpen){
        verticalCanvas_=std::make_unique<VerticalCanvas>(*this);
    }
    vertical_=enabled;
    canvas_->updateScrollbarPresentation();
    verticalCanvas_->resize(getWidth(),getHeight());
    verticalCanvas_->setPresented(enabled);
    if(enabled){
        verticalCanvas_->openAt(cursor,firstOpen);
        canvas_->syncNativeSequence();
    }else canvas_->repaint();
}
void Timeline::setVerticalPages(bool enabled){
    if(verticalPages_==enabled)return;
    verticalPages_=enabled;
    if(vertical_)verticalCanvas_->updatePlayhead(true);
}
Timeline::ViewState Timeline::viewState() const {
    ViewState state;
    state.left=left_;state.cursor=cursor;state.zoom=zoom;
    state.track=track_==SIZE_MAX?-1:static_cast<int>(track_);
    state.snap=canvas_->snapChoice();state.vertical=getViewPositionY();
    state.chordFunctionality=chordFunctionality_;
    state.chordFlats=chordFlats_;
    state.verticalView=verticalRequested_;state.verticalPages=verticalPages_;
    if(verticalCanvas_)verticalCanvas_->saveState(state);
    canvas_->saveParts(state);
    return state;
}
void Timeline::restoreViewState(const ViewState& state,std::optional<std::pair<std::size_t,std::size_t>> scriptCall) {
    if(document->kind()!=dm::Kind::segment)return;
    const auto& segment=document->segment();
    left_=std::clamp<Tick>(state.left,Tick(INT32_MIN)-32768,INT32_MAX);
    cursor=scriptCall?std::clamp<Tick>(state.cursor,0,segment.length):0;
    zoom=std::isfinite(state.zoom)?std::clamp(state.zoom,minimumZoom,maximumZoom):ViewState{}.zoom;
    chordFlats_=state.chordFlats;
    chordFunctionality_.clear();
    for(const auto& chord:segment.chords)if(state.chordFunctionality.contains(chord.index))
        chordFunctionality_.insert(chord.index);
    canvas_->restoreParts(state);
    canvas_->selectSnap(state.snap);
    resized();
    setVerticalPosition(std::max(0,state.vertical));
    setVerticalPages(state.verticalPages);
    if(state.hasVerticalLayout&&!verticalCanvas_){
        verticalCanvas_=std::make_unique<VerticalCanvas>(*this);
        verticalCanvas_->resize(getWidth(),getHeight());
    }
    if(verticalCanvas_)verticalCanvas_->restoreState(state);
    setVertical(state.verticalView);
    if(scriptCall){
        kind_=Selection::scriptCall;
        event_=scriptCall;
        if(selectedScriptCall())notifySelection();
        else clearSelection(false);
    }
}
void Timeline::showAddSequenceParts() {
    const auto* part=canvas_->activePart();
    const auto groups=part&&part->info.groups?part->info.groups:1u;
    const auto used=[document=document,groups]{
        std::set<std::uint32_t> result;
        for(const auto& entry:dm::inspectSequenceParts(document->root(),document->segment()))
            if(entry.groups&groups)result.insert(entry.channel);
        return result;
    };
    const auto create=[this,groups](std::uint32_t channel){
        std::size_t track=0;
        commit("Add Sequence Part",[&](auto& root){track=dm::addSequencePart(root,groups,channel);});
        canvas_->selectPart({track,channel},false);
    };
    if(partDialog_&&partDialog_->active())return;
    canvas_->safely([&]{
        partDialog_=std::make_unique<desktop::SequencePartWindow>(used,create);
        auto* host=directEditorView();
        const auto bounds=desktop::NativeAppKitWindow::viewBoundsOnScreen(host,
            {0,0,static_cast<float>(getWidth()),static_cast<float>(getHeight())});
        partDialog_->show(host,bounds,[safe=Reference(this)]{
                if(safe)safe->focusEditor();
            });
    });
}
void Timeline::addPasteMenu(desktop::MenuModel& menu,const EditorClipboard& data,const juce::String& shortcut) const {
    const bool merge=canCommand(editPaste,data),overwrite=canCommand(editPasteOverwrite,data);
    desktop::MenuModel::Item paste(TRANS("Paste"));
    paste.subMenu=std::make_unique<desktop::MenuModel>();
    paste.subMenu->addItem(editPaste,TRANS("Merge"),merge);
    paste.subMenu->addItem(editPasteOverwrite,TRANS("Overwrite"),overwrite);
    paste.isEnabled=merge||overwrite;
    paste.shortcutKeyDescription=shortcut;
    menu.addItem(std::move(paste));
}
bool Timeline::snapshotContextMenu(const juce::File& path) const {
    return nativeContextMenu_ && nativeContextMenu_->snapshot(path);
}
void Timeline::showChordMenu(desktop::sequence::Point position){
    const auto* chord=selectedChordTrack();
    if(!chord)return;
    const auto track=chord->index;
    const auto& view=document->segment();
    const auto info=std::ranges::find(view.tracks,track,&dm::TrackInfo::index);
    if(info==view.tracks.end())return;
    const bool patternChord=hasPatternForChord(view,info->groups);
    const auto* event=selectedChord();
    const bool occupied=event!=nullptr;
    constexpr int midiNotes=1,functionality=2,properties=3,hideRhythm=4,deleteTracks=5;
    const bool functional=chordFunctionality_.contains(track);
    const auto perform=[safe=Reference(this),track](int id){
        if(!safe||!id)return;
        if(id==midiNotes||id==functionality){
            if(id==midiNotes)safe->chordFunctionality_.erase(track);
            else safe->chordFunctionality_.insert(track);
            safe->canvas_->repaint();
        }else if(id==hideRhythm){
            const auto* chord=safe->selectedChord();
            if(!chord||safe->event_->first!=track)return;
            auto edited=*chord;
            edited.hiddenFromChordRhythm=!edited.hiddenFromChordRhythm;
            const auto index=safe->event_->second;
            safe->canvas_->safely([&]{
                safe->commit(edited.hiddenFromChordRhythm?"Hide from Chord Rhythm":"Show in Chord Rhythm",[&](auto& root){
                    dm::setChordEvent(root,track,index,std::move(edited));
                });
            });
        }else if(id==properties){
            if(safe->requestProperties)safe->requestProperties();
        }else if(safe->invokeCommand)safe->invokeCommand(id);
    };
    using Item=desktop::ClassicContextMenu::Item;
    std::vector<Item> items{
        {editCut,TRANS("Cut"),false,"Ctrl+X"},
        {editCopy,TRANS("Copy"),false,"Ctrl+C"},
        {-1,TRANS("Paste"),false,"Ctrl+V",false,{{editPaste,TRANS("Merge"),false},{editPasteOverwrite,TRANS("Overwrite"),false}}},
        {editSelectAll,TRANS("Select All"),false,"Ctrl+A"},
        Item::separator(),
        {editInsertChord,TRANS("Insert"),!occupied&&canCommand(editInsertChord,{}),"Ins"},
        {editDelete,TRANS("Delete"),occupied,"Del"},
        {hideRhythm,TRANS("Hide from Chord Rhythm"),occupied,{},event&&event->hiddenFromChordRhythm},
        Item::separator()
    };
    if(patternChord){
        items.push_back({-2,TRANS("Keep Constant"),true,{},false,
            {{midiNotes,TRANS("MIDI Notes (M)"),true,{},!functional},{functionality,TRANS("Functionality (F)"),true,{},functional}}});
        items.push_back(Item::separator());
    }
    items.insert(items.end(),{{editAddTracks,TRANS("Add Track(s)..."),true,"Ctrl+Ins"},
        {deleteTracks,TRANS("Delete Track(s)"),false,"Ctrl+Del"},Item::separator(),
        {properties,TRANS("Properties"),bool(requestProperties),"F11"}});
    if(!nativeContextMenu_)nativeContextMenu_=std::make_unique<desktop::ClassicContextMenu>();
    nativeContextMenu_->openOnScreen(directView_, {static_cast<float>(position.x), static_cast<float>(position.y)},
        items, "Chord cell menu", "PRODUCER_CHORD_MENU_SURFACE_FAILURE",
        {.standard=true,.minimumWidth=272,.submenuMinimumWidth=182},perform);
}
void Timeline::contextMenu(desktop::sequence::Point position,ContextMenuTarget target){
    desktop::MenuModel menu;
    const bool trackMenu=target==ContextMenuTarget::track;
    const bool piano=!trackMenu&&target!=ContextMenuTarget::ruler;
    const bool afterSequenceEnd=target==ContextMenuTarget::afterSequenceEnd;
    const EditorClipboard empty;
    const auto& data=clipboard?clipboard():empty;
    const auto commandKey=[](char16_t key){
        return desktop::NativeApplicationCommands::shortcutForKey({.character=key,.command=true}).captionWithIcons;
    };
    const auto addItem=[&](int id,const char* name,bool enabled,const juce::String& shortcut={}){
        desktop::MenuModel::Item item(TRANS(name));
        item.itemID=id;
        item.isEnabled=enabled;
        if(!trackMenu)item.shortcutKeyDescription=shortcut;
        menu.addItem(std::move(item));
    };
    const auto add=[&](int id,const char* name,const juce::String& shortcut={}){
        addItem(id,name,canCommand(id,data),shortcut);
    };
    add(editCut,"Cut",commandKey('X'));
    add(editCopy,"Copy",commandKey('C'));
    if(wavePart_)add(editPaste,"Paste");
    else addPasteMenu(menu,data,piano?commandKey('V'):juce::String{});
    add(editSelectAll,"Select All",commandKey('A'));
    menu.addSeparator();
    add(editInsertNote,afterSequenceEnd?"Insert":"Insert Note","Ins");
    add(editDelete,piano&&!afterSequenceEnd?"Delete Note(s)":"Delete","Del");
    constexpr int snapMenuBase=10000,zoomIn=9000,zoomOut=9001,properties=9002,waveSource=9003,deleteTracks=9004,noteExpression=9005;
    if(afterSequenceEnd){
        menu.addSeparator();
        addItem(editAddTracks,"Add Track(s)...",true,"Ctrl+Ins");
        addItem(deleteTracks,"Delete Track(s)",false,"Ctrl+Del");
        menu.addSeparator();
        addItem(zoomIn,"Horiz Zoom In",zoom<maximumZoom,"I");
        addItem(zoomOut,"Horiz Zoom Out",zoom>minimumZoom,"O");
    }else{
        menu.addSeparator();
        add(editQuantizeNotes,"Quantize...","Ctrl+Q");
        add(editQuantize,"Quantize to Snap");
        add(editVelocity,"Edit Velocity...","Ctrl+L");
        if(const auto note=noteForStatus();note&&canvas_->canEditNoteExpression(*note))
            addItem(noteExpression,"Note Expression...",true);
        desktop::MenuModel snapMenu;
        for(const auto& choice:snapChoices){
            if(piano&&choice.shortcut==0)continue;
            if(choice.id==3)snapMenu.addSeparator();
            desktop::MenuModel::Item item(choice.label);
            item.itemID=snapMenuBase+choice.id;
            item.isTicked=choice.id==canvas_->snapChoice();
            if(piano)item.shortcutKeyDescription=juce::String("Ctrl+")+juce::String::charToString(choice.shortcut);
            snapMenu.addItem(std::move(item));
        }
        menu.addSubMenu(TRANS("Snap To"),snapMenu);
        menu.addSeparator();
        if(!piano){
            const std::pair<int,const char*> items[]{{editInsertTempo,"Insert Tempo"},{editInsertMeter,"Insert Time Signature"},
                {editInsertCurve,"Insert Controller"},{editInsertChord,"Insert Chord"},{editInsertSignpost,"Insert SignPost"},
                {editInsertCommand,"Insert Command"},{editInsertMarker,"Insert Marker"},{editInsertLyric,"Insert Lyric"},
                {editInsertMute,"Insert Mute Event"},{editInsertParam,"Insert Parameter Curve"},{editInsertSegmentRef,"Insert / Assign SegmentRef"},
                {editInsertStyleRef,"Insert / Assign Style Reference"},{editInsertScriptCall,"Insert / Assign Script Routine"}};
            for(const auto& [id,text]:items)add(id,text);
            menu.addSeparator();
        }
        menu.addItem(zoomIn,TRANS("Zoom In"),zoom<maximumZoom);
        menu.addItem(zoomOut,TRANS("Zoom Out"),zoom>minimumZoom);
        menu.addSeparator();
        addItem(editAddSequencePart,"Add Sequence Part(s)...",true,"Ctrl+Shift+Ins");
        if(piano)menu.addSeparator();
        addItem(editAddTracks,"Add Track(s)...",true,"Ctrl+Ins");
    }
    menu.addSeparator();
    const auto wave=selectedWave();
    if(wavePart_)menu.addItem(waveSource,TRANS("Open Wave"),wave&&wave->hasSource()&&bool(openWaveSource));
    addItem(properties,"Properties",bool(requestProperties),"F11");
    const auto perform=[safe=Reference(this),wave,afterSequenceEnd](int id){
            if(!safe||!id)return;
            if(id==editInsertNote&&afterSequenceEnd){
                if(safe->canCommand(id,{}))safe->canvas_->safely([&]{safe->canvas_->insertNote(Canvas::NoteInsert::fromStart);});
            }else if(id>snapMenuBase)safe->canvas_->selectSnap(id-snapMenuBase);
            else if(id==zoomIn||id==zoomOut)safe->zoomTime(id==zoomIn);
            else if(id==properties){if(safe->requestProperties)safe->requestProperties();}
            else if(id==waveSource){if(wave&&safe->openWaveSource)safe->openWaveSource(*wave);}
            else if(id==noteExpression){if(const auto note=safe->noteForStatus())safe->canvas_->editNoteExpression(*note);}
            else if(safe->invokeCommand)safe->invokeCommand(id);
        };
    if(!nativeContextMenu_)nativeContextMenu_=std::make_unique<desktop::ClassicContextMenu>();
    nativeContextMenu_->openOnScreen(directView_, {position.x,position.y,1,1}, menu,
        "Timeline menu", "PRODUCER_TIMELINE_MENU_SURFACE_FAILURE",
        {.standard=!trackMenu,.minimumWidth=trackMenu?0:afterSequenceEnd?226:294,
         .fontHeight=12,.submenuChevron=!trackMenu},
        [safe = Reference(this)] { return safe != nullptr; }, perform);
}
