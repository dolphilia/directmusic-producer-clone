#include "ProducerProperties.h"
#include "../appearance/ClassicContextMenu.h"
#include "../appearance/NativeAppKitWindow.h"
#include "../appearance/PropertyTabs.h"
#include "../appearance/TextEntryContent.h"
#include "BandInstruments.h"
#include "ChordMapEditor.h"
#include "DlsEditor.h"
#include "NativeNoteColourWindow.h"
#include "WaveEditor.h"
#include "SegmentCreation.h"
#include "PatternLengthDialog.h"
#include "TimeSignatureDialog.h"
#include "PatternEditor.h"
#include "NativeSwitchPointProperties.h"
#include "NativeNoteProperties.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <producer/formats/audio_path.h>
#include <producer/formats/chord_map.h>
#include <producer/formats/container.h>
#include <producer/formats/dls_edit.h>
#include <producer/formats/script.h>
#include <producer/formats/tool_graph.h>
#include <producer/formats/style.h>
#include <producer/formats/wave_edit.h>
#include <producer/music/variation.h>
#include <bit>
#include <bitset>
#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>
#include <tuple>
#include <type_traits>

namespace dm=producer::formats::directmusic;
namespace music=producer::music;
using Tick=music::Tick;
namespace {
constexpr int motifPage=19;
constexpr int styleSeedPage=22;
constexpr int chordMapPage=23,trackFlagsPage=24,paramObjectPage=25;
constexpr int containerPage=26,objectInfoPage=27,toolGraphPage=28,scriptPage=29;
constexpr int sequencePartPage=30;
bool hasTimingTrackFlags(std::uint32_t type) noexcept {
    return type==dm::sequenceTrackClass||type==dm::tempoTrackClass||
        type==dm::bandTrackClass||type==dm::meterTrackClass;
}
constexpr int bandEventPage=31;
constexpr int pchannelPage=32,bandDetailsPage=33;
constexpr int dlsRegionPage=34,dlsSamplePage=35;
constexpr int dlsWavePage=36,dlsWaveInfoPage=37,dlsWaveCompressionPage=38;
constexpr int patternTrackPatternPage=39,patternTrackPartPage=40;
constexpr int chordInversionPage=41;
constexpr auto signpostChordPropertiesTitle="Signpost Chord Scale/Inversion Properties";
bool transposeMapSignpost(music::Harmony& harmony,int semitones) {
    if(harmony.subChords.empty()||!std::ranges::all_of(harmony.subChords,[semitones](const auto& sub){
        const auto root=sub.root+semitones;
        return sub.root<=23&&sub.scaleRoot<=23&&root>=0&&root<=23;
    }))return false;
    for(auto& sub:harmony.subChords){
        sub.root=static_cast<std::uint8_t>(sub.root+semitones);
        auto scaleRoot=sub.scaleRoot+semitones;
        if(scaleRoot<0)scaleRoot+=12;
        else if(scaleRoot>23)scaleRoot-=12;
        sub.scaleRoot=static_cast<std::uint8_t>(scaleRoot);
    }
    return true;
}
constexpr int patternCurveVariationsPage=42;
constexpr int patternSwitchPage=43;
constexpr int patternNotePage=44,patternNoteVariationsPage=45;
constexpr int chordKeyPage=46;
constexpr int signpostAuditionPage=47;
constexpr int groovePage=9,lyricPage=11;
constexpr std::array cutOffFlags{dm::triggerNoInvalidate, dm::triggerInvalidatePrimary, std::uint32_t{0}};
Tick integer(const juce::String& input,Tick low,Tick high) {
    const auto text=input.trim().toStdString();std::size_t used=0;Tick value=0;
    try{value=std::stoll(text,&used,10);}catch(...){throw std::runtime_error("Enter a whole number");}
    if(used!=text.size()||value<low||value>high)throw std::runtime_error("Value is outside the allowed range");return value;
}
music::MeterMap patternNoteMeter(dm::StyleMeter meter) {
    return music::MeterMap({{0,static_cast<std::uint8_t>(meter.beats),
        static_cast<std::uint8_t>(meter.denominator),static_cast<std::uint16_t>(meter.grids)}});
}
Tick clampGridPosition(const music::MeterMap& map,const std::array<Tick,4>& values,Tick last) {
    const auto bar=std::clamp<Tick>(values[0],1,map.gridPosition(last).measure);
    const auto barStart=map.gridTime({bar,1,1,0});
    const auto barLast=std::min(last,map.boundaryAtOrAfter(barStart+1,music::Pulse::measure)-1);
    const auto beat=static_cast<int>(std::clamp<Tick>(values[1],1,map.gridPosition(barLast).beat));
    const auto beatStart=map.gridTime({bar,beat,1,0});
    const auto beatLast=std::min(barLast,map.boundaryAtOrAfter(beatStart+1,music::Pulse::beat)-1);
    const auto grid=static_cast<int>(std::clamp<Tick>(values[2],1,map.gridPosition(beatLast).grid));
    const auto gridStart=map.gridTime({bar,beat,grid,0});
    const auto gridLast=std::min(beatLast,map.boundaryAtOrAfter(gridStart+1,music::Pulse::grid)-1);
    return gridStart+std::clamp<Tick>(values[3],0,gridLast-gridStart);
}
music::GridPosition displayedSegmentStart(const dm::SegmentView& segment,const music::MeterMap& map) {
    const auto position=map.gridPosition(segment.start);
    if(segment.referenceLength||segment.length<=0||segment.start<segment.length)return position;
    return map.gridPosition(clampGridPosition(map,{position.measure,position.beat,position.grid,position.tick},segment.length-1));
}
double decimal(const juce::String& input,double low,double high) {
    const auto text=input.trim().toStdString();std::size_t used=0;double value=0;
    try{value=std::stod(text,&used);}catch(...){throw std::runtime_error("Enter a number");}
    if(used!=text.size()||!std::isfinite(value)||value<low||value>high)throw std::runtime_error("Value is outside the allowed range");return value;
}
juce::String position(const music::MeterMap& map,Tick tick) {const auto p=map.position(tick);return juce::String(static_cast<juce::int64>(p.measure))+":"+juce::String(p.beat)+":"+juce::String(static_cast<juce::int64>(p.tick));}
music::MusicalPosition bandStartPosition(const music::MeterMap& map,Tick physical) {
    if(physical<0)return {1,1,physical};
    // A preroll tick is displayed relative to the beat it leads into.
    auto next=map.position(physical+1);
    if(next.tick==0){next.tick=-1;return next;}
    return map.position(physical);
}
Tick parsePosition(const music::MeterMap& map,const juce::String& text) {
    if(!text.containsChar(':'))return integer(text,INT32_MIN-32768LL,INT32_MAX+32767LL);
    const auto tokens=juce::StringArray::fromTokens(text,":","");if(tokens.size()!=3)throw std::runtime_error("Use measure:beat:tick");
    return map.time({integer(tokens[0],-100000000,100000000),static_cast<int>(integer(tokens[1],1,255)),integer(tokens[2],0,3071)});
}
juce::String gridPosition(const music::MeterMap& map,Tick tick) {
    const auto p=map.gridPosition(tick);
    return juce::String(static_cast<juce::int64>(p.measure))+":"+juce::String(p.beat)+":"+juce::String(p.grid)+":"+juce::String(p.tick);
}
Tick parseGridPosition(const music::MeterMap& map,const juce::String& text) {
    const auto tokens=juce::StringArray::fromTokens(text,":","");
    if(tokens.size()!=4)return parsePosition(map,text);
    return map.gridTime({integer(tokens[0],-100000000,100000000),static_cast<int>(integer(tokens[1],1,255)),
        static_cast<int>(integer(tokens[2],1,3072)),0})+integer(tokens[3],-3071,3071);
}
juce::String groups(std::uint32_t mask) {
    if(mask==UINT32_MAX)return "All";juce::StringArray values;for(int i=0;i<32;++i)if(mask&(std::uint32_t(1)<<i))values.add(juce::String(i+1));return values.joinIntoString(", ");
}
std::uint32_t parseGroups(const juce::String& text) {
    if(text.trim().equalsIgnoreCase("All"))return UINT32_MAX;
    const auto tokens=juce::StringArray::fromTokens(text,",","");std::uint32_t value=0;
    for(const auto& token:tokens)value|=std::uint32_t(1)<<(integer(token,1,32)-1);if(!value)throw std::runtime_error("Choose at least one track group");return value;
}
std::uint32_t pattern(const juce::String& input,std::uint32_t limit) {
    auto value=input.trim();
    if(value.startsWithIgnoreCase("0x"))value=value.substring(2);
    if(value.isEmpty()||value.length()>8||!value.containsOnly("0123456789abcdefABCDEF"))
        throw std::runtime_error("Enter a hexadecimal pattern");
    const auto result=static_cast<std::uint32_t>(value.getHexValue64());
    if(result>limit)throw std::runtime_error("Pattern is outside the allowed range");
    return result;
}
using Choices=std::vector<std::pair<juce::String,juce::String>>;
bool canReverseParameterTime(music::ParameterShape shape) noexcept {
    return shape==music::ParameterShape::linear||shape==music::ParameterShape::sine;
}
juce::String guidText(const producer::formats::Guid& id) {
    const auto part=[&](std::size_t offset,std::size_t length,bool reverse=false) {
        juce::String result;
        for(std::size_t i=0;i<length;++i)
            result+=juce::String::toHexString(id[offset+(reverse?length-i-1:i)]).paddedLeft('0',2);
        return result.toUpperCase();
    };
    return "{"+part(0,4,true)+"-"+part(4,2,true)+"-"+part(6,2,true)+"-"+part(8,2)+"-"+part(10,6)+"}";
}
}
class ProducerProperties::Tabs final : public desktop::PropertyTabs {};

namespace {
struct BoundaryMode {
    std::uint32_t flags;
    const char* name;
};
constexpr BoundaryMode boundaryModes[]{
    {0, "Immediate"}, {dm::triggerGrid, "Grid"}, {dm::triggerBeat, "Beat"}, {dm::triggerBar, "Barline"},
    {dm::triggerAlign | dm::triggerBeat, "Align to Beat"},
    {dm::triggerAlign | dm::triggerBar, "Align to Barline"},
    {dm::triggerAlign | dm::triggerSegmentEnd, "Align to Segment"},
    {dm::triggerSegmentEnd, "End of Segment"}, {dm::triggerQueue, "End of Segment Queue"}
};
constexpr BoundaryMode motifBoundaryModes[]{
    {0,"Immediate"},{dm::triggerGrid,"Grid"},{dm::triggerBeat,"Beat"},{dm::triggerBar,"Barline"},
    {dm::triggerSegmentEnd,"End of Segment"},{dm::triggerAlign|dm::triggerBeat,"Align to Beat"},
    {dm::triggerAlign|dm::triggerBar,"Align to Barline"},{dm::triggerAlign|dm::triggerSegmentEnd,"Align to Segment"}
};
constexpr auto motifBoundaryMask=dm::segmentBoundaryMask|dm::triggerAlign;
constexpr std::array alignOptions{dm::triggerValidTick, dm::triggerValidGrid, dm::triggerValidBeat, dm::triggerValidBar};
const juce::String alignExplanation = "If no enter switchpoints\n(destination), switch:";


}


namespace {
}



namespace {

}
namespace {
using ChordConnectionMember = std::uint16_t dm::ChordMapConnection::*;

bool variableConnectionLength(const ChordMapEditor& editor) {
    return dm::chordMapEditMode(editor.document->root()) == dm::ChordMapEditMode::variable;
}

void editConnectionValue(ChordMapEditor& editor, ChordMapEditor::ConnectionAddress address,
    ChordConnectionMember member, const juce::String& input, int delta) {
    const auto selected = editor.selectedPathConnection();
    if (!selected || selected->address != address) return;
    if (member != &dm::ChordMapConnection::weight && !variableConnectionLength(editor)) return;

    auto value = selected->connection;
    auto& field = value.*member;
    const int low = member == &dm::ChordMapConnection::maxBeats ? value.minBeats : 0;
    const int high = member == &dm::ChordMapConnection::weight ? 100 :
        member == &dm::ChordMapConnection::minBeats ? value.maxBeats : UINT16_MAX;
    try {
        const auto edited = delta ? std::clamp<int>(field + delta, low, high) :
            static_cast<int>(integer(input, low, high));
        if (edited == field) return;
        field = static_cast<std::uint16_t>(edited);
        editor.editPathConnection(address, value);
    } catch (const std::exception&) {}
}
}

desktop::NativeChordConnectionProperties::Labels ProducerProperties::nativeChordConnectionLabels() {
    return {TRANS("Connection Properties").toStdString(),TRANS("Connection Weight").toStdString(),
        TRANS("Connection Length").toStdString(),TRANS("(variable mode only)").toStdString(),
        TRANS("Min Beats:").toStdString(),TRANS("Max Beats:").toStdString()};
}

desktop::NativeChordConnectionProperties::Values ProducerProperties::nativeChordConnectionState(const ChordMapEditor& editor) {
    const auto selected = editor.selectedPathConnection();
    if (!selected) return {};
    const auto& value = selected->connection;
    if (!variableConnectionLength(editor)) return {value.weight, {}, {}};
    return {value.weight, value.minBeats, value.maxBeats};
}

void ProducerProperties::editNativeChordConnection(ChordMapEditor& editor, ChordMapEditor::ConnectionAddress address,
    desktop::NativeChordConnectionProperties::Field field,const std::string& text,int delta) {
    static constexpr std::array members{&dm::ChordMapConnection::weight,&dm::ChordMapConnection::minBeats,
        &dm::ChordMapConnection::maxBeats};
    if (field < members.size()) editConnectionValue(editor,address,members[field],juce::String(text),delta);
}
void ProducerProperties::applyChordMapChange(producer::project::Document& document,const char* label,
    const std::function<void(producer::formats::Chunk&)>& edit) {
    try {
        if (document.apply(label,edit) && changed) changed();
    } catch (const std::exception& e) {
        if (failure) failure(e.what());
    }
}

void ProducerProperties::renameChordMap(producer::project::Document& document,const juce::String& input) {
    const auto name = input.trim().toStdString();
    if (name == dm::chordMapName(document.root())) return;
    applyChordMapChange(document,"Chordmap Name",[&](auto& root){dm::setChordMapName(root,name);});
}

void ProducerProperties::changeChordMapMode(producer::project::Document& document,bool variable) {
    const auto mode = variable ? dm::ChordMapEditMode::variable : dm::ChordMapEditMode::fixed;
    if (mode == dm::chordMapEditMode(document.root())) return;
    applyChordMapChange(document,"Chordmap Edit Mode",[&](auto& root){dm::setChordMapEditMode(root,mode);});
}

desktop::NativeChordMapProperties::Labels ProducerProperties::nativeChordMapLabels() {
    return {TRANS("Chordmap").toStdString(),TRANS("Name:").toStdString(),TRANS("Chordmap Name").toStdString(),
        TRANS("Edit Mode").toStdString(),{TRANS("Fixed").toStdString(),TRANS("Variable").toStdString()}};
}

desktop::NativeChordMapProperties::State ProducerProperties::nativeChordMapState(const producer::project::Document& document) {
    return {dm::chordMapName(document.root()),dm::chordMapEditMode(document.root())==dm::ChordMapEditMode::variable};
}
desktop::NativeEmbeddedAudioPathProperties::Labels ProducerProperties::nativeEmbeddedAudioPathLabels() {
    return {{TRANS("Audiopath").toStdString(),TRANS("Info").toStdString()},
        {TRANS("Name").toStdString(),TRANS("GUID").toStdString()}};
}

std::array<std::string,2> ProducerProperties::nativeEmbeddedAudioPathValues(const producer::formats::Chunk& path) {
    const auto id=dm::objectIdentity(path);
    return {dm::documentName(path),id?guidText(*id).toStdString():std::string{}};
}

std::shared_ptr<producer::project::Document> ProducerProperties::nativeScriptDocument() const {
    if(!document_||embeddedContainer_||document_->kind()!=dm::Kind::script)return {};
    return document_;
}

desktop::NativeScriptProperties::Labels ProducerProperties::nativeScriptLabels() {
    return {{TRANS("Script").toStdString(),TRANS("Info").toStdString()},
        {TRANS("Load all content when script is loaded").toStdString(),
            TRANS("Download all segments when script is loaded").toStdString()},
        {TRANS("GUID").toStdString(),TRANS("File").toStdString()},
        TRANS("Name").toStdString(),TRANS("Language").toStdString()};
}

desktop::NativeScriptProperties::State ProducerProperties::nativeScriptState() const {
    const auto document=nativeScriptDocument();
    if(!document)return {};
    const auto settings=dm::inspectScript(document->root());
    const auto id=dm::objectIdentity(document->root());
    return {document->name(),settings.language,id?guidText(*id).toStdString():std::string{},
        document->path().empty()?"Unsaved":document->path().string(),
        {(settings.flags&dm::scriptLoadAll)!=0,(settings.flags&dm::scriptDownloadAll)!=0}};
}

void ProducerProperties::changeNativeScript(std::string_view field,const std::string& value) {
    if(updating_||!nativeScriptDocument())return;
    try{apply(std::string(field),juce::String(value));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
namespace {
int bandPanNumber(const juce::String& text) {
    if(text.equalsIgnoreCase("C"))return 63;
    if(text.startsWithIgnoreCase("L"))return 63-text.substring(1).getIntValue();
    if(text.startsWithIgnoreCase("R"))return 63+text.substring(1).getIntValue();
    return text.getIntValue();
}
}
class ProducerProperties::NotePanel final
{
public:
    using enum desktop::NativeNoteProperties::Field;
    static constexpr int height=133;
    static constexpr int sequenceHeight=height+20;
    static constexpr std::array pitchNames{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};


    static music::MeterMap durationMeter(const music::MeterMap& map,Tick startTime) {
        auto signature=map.at(startTime);
        signature.time=0;
        return music::MeterMap({signature});
    }
    static std::array<Tick,4> timeValues(const music::MeterMap& map,Tick time,bool nearest,bool forwardOnTie=false) {
        auto position=map.gridPosition(time);
        if(nearest&&position.tick>0){
            const auto next=map.boundaryAtOrAfter(time+1,music::Pulse::grid);
            const auto distance=next-time;
            if(distance<position.tick||(forwardOnTie&&distance==position.tick)){
                position=map.gridPosition(next);
                position.tick=time-next;
            }
        }
        return {position.measure,position.beat,position.grid,position.tick};
    }
    static std::array<Tick,4> durationValues(const music::MeterMap& map,Tick time,bool forwardOnTie=false) {
        auto position=timeValues(map,time,true,forwardOnTie);
        for(std::size_t i=0;i<3;++i)--position[i];
        return position;
    }
    static std::array<juce::String,fieldCount> displayValues(const std::vector<dm::NoteRef>& notes,
        const music::MeterMap& meter,bool showOwnership,bool showEmptySequence) {
        std::array<std::optional<Tick>,fieldCount> common;
        for(std::size_t i=0;i<notes.size();++i){
            const auto& note=notes[i].note;
            std::array<Tick,fieldCount> values{note.pitch%12,note.pitch/12,note.velocity};
            const auto begin=timeValues(meter,note.time,showOwnership,showOwnership);
            const auto finish=timeValues(meter,note.time+note.duration,true,showOwnership);
            const auto length=durationValues(durationMeter(meter,note.time),note.duration,showOwnership);
            std::copy(begin.begin(),begin.end(),values.begin()+start);
            std::copy(finish.begin(),finish.end(),values.begin()+end);
            std::copy(length.begin(),length.end(),values.begin()+duration);
            if(showOwnership){
                const auto owner=meter.position(note.logicalTime);
                values[belongsBar]=owner.measure;
                values[belongsBeat]=owner.beat;
            }
            for(std::size_t column=0;column<values.size();++column){
                if(i==0)common[column]=values[column];
                else if(common[column]!=values[column])common[column].reset();
            }
        }
        std::array<juce::String,fieldCount> result;
        const auto dash=juce::String::fromUTF8("—");
        for(std::size_t index=0;index<(showOwnership?fieldCount:belongsBar);++index){
            const auto value=common[index];
            const auto empty=showEmptySequence?(index==pitch?juce::String{}:juce::String("0")):dash;
            result[index]=value?(index==pitch?juce::String(pitchNames[static_cast<std::size_t>(*value)]):
                juce::String(static_cast<juce::int64>(*value))):empty;
        }
        return result;
    }
};
class ProducerProperties::CurvePanel final
{
public:
    enum Field : std::size_t { start, end=start+4, duration=end+4, resetDuration=duration+4,
                              startValue=resetDuration+4, endValue, resetValue, count };
    static std::array<Tick,4> values(const music::MeterMap& map,const music::Curve& curve,std::size_t row) {
        if(row==start||row==end)return NotePanel::timeValues(map,row==start?curve.time:curve.time+curve.duration,true);
        return NotePanel::durationValues(NotePanel::durationMeter(map,curve.time),row==duration?curve.duration:curve.resetDuration);
    }

};

namespace {
using SwitchState=desktop::NativeSwitchPointProperties::State;
using SwitchCheck=desktop::NativeSwitchPointProperties::Check;
constexpr auto switchVariationOffset=desktop::NativeSwitchPointProperties::variationOffset;

SwitchState switchPointState(const std::vector<dm::StyleSwitchPoint>& points) {
    SwitchState state{};
    const auto selection=[&](const auto& predicate){
        const auto any=std::ranges::any_of(points,predicate);
        const auto all=!points.empty()&&std::ranges::all_of(points,predicate);
        return SwitchCheck{!points.empty(),all,any&&!all};
    };
    const auto trigger=[&](auto direction,auto chord){
        const auto enabled=std::ranges::any_of(points,[=](const auto& point){return point.*direction!=0;});
        const auto any=std::ranges::any_of(points,[=](const auto& point){return point.*chord!=0;});
        const auto all=enabled&&std::ranges::all_of(points,[=](const auto& point){
            return point.*direction!=0&&point.*chord==point.*direction;
        });
        return SwitchCheck{enabled,all,any&&!all};
    };
    state[0]=selection([](const auto& point){return point.enter!=0;});
    state[1]=selection([](const auto& point){return point.exit!=0;});
    state[2]=trigger(&dm::StyleSwitchPoint::enter,&dm::StyleSwitchPoint::enterChord);
    state[3]=trigger(&dm::StyleSwitchPoint::exit,&dm::StyleSwitchPoint::exitChord);
    for(std::size_t index=switchVariationOffset;index<state.size();++index){
        const auto bit=std::uint32_t{1}<<(index-switchVariationOffset);
        state[index]=selection([=](const auto& point){return (point.variations()&bit)!=0;});
    }
    return state;
}

bool editSwitchPointSelection(std::vector<dm::StyleSwitchPoint>& points,std::size_t index,bool enabled) {
    if(points.empty()||index>=SwitchState{}.size())return false;
    if(index<switchVariationOffset){
        const bool exit=index%2==1;
        const bool chordOnly=index>=2;
        for(auto& point:points){
            auto& direction=exit?point.exit:point.enter;
            auto& chord=exit?point.exitChord:point.enterChord;
            if(chordOnly)chord=enabled?direction:0;
            else {
                direction=enabled?point.variations():0;
                chord&=direction;
            }
        }
        return true;
    }
    const auto bit=std::uint32_t{1}<<(index-switchVariationOffset);
    for(auto& point:points){
        const auto previous=point.variations();
        const auto mask=enabled?previous|bit:previous&~bit;
        if(!mask)return false;
        const auto added=mask&~previous;
        const auto extend=[&](std::uint32_t& direction,std::uint32_t& chord){
            const auto newChord=direction&&chord==direction?added:0u;
            chord=(chord&mask)|newChord;
            direction=(direction&mask)|(direction?added:0u);
        };
        extend(point.enter,point.enterChord);
        extend(point.exit,point.exitChord);
    }
    return true;
}
}



struct ProducerProperties::LoopTiming {
    void bind(const producer::project::Document& document) {
        document_=&document;
        revision_=document.revision();
        if(earlierEnd_&&(earlierEnd_->document!=document_||earlierEnd_->revision!=revision_))clearEarlierEnd();
    }
    void clearEarlierEnd() { earlierEnd_.reset(); }
    Tick musicStartForDisplay(Tick saved) const { return earlierEnd_?earlierEnd_->displayedStart:saved; }

    static void setRepeat(dm::SegmentLoopSettings& loop,const juce::String& input,int delta) {
        constexpr Tick maximumRepeat=32767;
        const auto value=integer(input,0,9999999999LL);
        if(delta>0&&value>maximumRepeat&&value==loop.repeats)return;
        loop.repeats=static_cast<std::uint32_t>(std::clamp<Tick>(value+delta,0,maximumRepeat));
    }
    static juce::String clockText(std::uint64_t reference) {
        auto text=juce::String(std::to_string(reference/10000));
        if(const auto fraction=reference%10000)text+="."+juce::String(static_cast<int>(fraction)).paddedLeft('0',4).trimCharactersAtEnd("0");
        return text;
    }
    static void setClockTime(dm::SegmentLoopSettings& loop,std::size_t row,const juce::String& input,int delta) {
        const auto value=parseClock(input);
        if(delta<0&&value<10000)throw std::runtime_error("Clock Time must be nonnegative");
        (row?loop.clockEnd:loop.clockStart)=value+static_cast<std::int64_t>(delta)*10000;
    }
    void setMusicTime(dm::SegmentLoopSettings& loop,const dm::SegmentView& segment,std::size_t row,
                      std::size_t column,const juce::String& input,int delta) {
        if(segment.length<=0)throw std::runtime_error("Music Time Looping requires a positive Segment length");
        const auto map=dm::segmentPropertyMeter(segment);
        const auto end=loop.end?loop.end:segment.length;
        const auto current=row?end:musicStartForDisplay(loop.start);
        const auto position=map.gridPosition(current);
        std::array<Tick,4> values{position.measure,position.beat,position.grid,position.tick};
        values[column]=integer(input,0,9999999999LL)+delta;
        const auto time=clampGridPosition(map,values,segment.length-(row?0:1));
        if(time==current)return;

        if(row){
            loop.end=time;
            if(time<=loop.start){
                const auto displayStart=std::max<Tick>(0,time-1);
                const auto cellEnd=std::min(map.boundaryAtOrAfter(time+1,music::Pulse::grid),segment.length);
                // An earlier End at a grid boundary displays the previous cell during confirmation.
                if(time>0&&time<loop.start&&map.gridPosition(time).tick==0&&cellEnd>time+1){
                    loop.start=cellEnd-1;
                    earlierEnd_=EarlierEnd{displayStart,document_,revision_+1};
                }else loop.start=displayStart;
                loop.end=std::max<Tick>(1,time);
            }
        }else{
            loop.start=time;
            if(time>=end)loop.end=time+1;
        }
    }

private:
    static std::uint64_t parseClock(const juce::String& raw) {
        const auto input=raw.trim();
        const auto whole=input.upToFirstOccurrenceOf(".",false,false);
        const auto fractional=input.fromFirstOccurrenceOf(".",false,false);
        if(!whole.containsOnly("0123456789")||fractional.length()>4||!fractional.containsOnly("0123456789"))
            throw std::runtime_error("Enter milliseconds with up to four decimal places");
        const auto milliseconds=integer(whole,0,INT64_MAX/10000);
        return std::uint64_t(milliseconds)*10000+static_cast<unsigned>(fractional.paddedRight('0',4).getIntValue());
    }
    struct EarlierEnd {
        Tick displayedStart;
        const producer::project::Document* document;
        std::uint64_t revision;
    };
    const producer::project::Document* document_=nullptr;
    std::uint64_t revision_=0;
    std::optional<EarlierEnd> earlierEnd_;
};



namespace {
struct MotifTiming {
    Tick length=3072, beat=768, grids=4, beatsPerBar=4;

    explicit MotifTiming(const dm::StylePattern& pattern)
        : length(dm::stylePatternLength(pattern.settings.meter,pattern.settings.measures)),
          beat(music::clocksPerQuarter*4/pattern.settings.meter.denominator),
          grids(std::min<Tick>(pattern.settings.meter.grids,beat)),beatsPerBar(pattern.settings.meter.beats) {}
    MotifTiming()=default;

    std::array<Tick,4> position(const dm::StyleMotifSettings& settings,std::size_t row) const {
        const auto time=row==0?settings.start:row==1?settings.loopStart:settings.loopEnd?settings.loopEnd:length;
        const auto totalBeats=time/beat,inBeat=time%beat;
        const auto grid=((inBeat+1)*grids-1)/beat;
        return {totalBeats/beatsPerBar+1,totalBeats%beatsPerBar+1,grid+1,inBeat-grid*beat/grids};
    }

    void apply(dm::StyleMotifSettings& settings,std::size_t row,std::size_t column,
               const std::array<juce::String,4>& entered,int delta) const {
        std::array<Tick,4> p{};
        for(std::size_t i=0;i<p.size();++i){
            const Tick low=i==3?0:1,high=UINT16_MAX+1;
            p[i]=integer(entered[i],low,high)+(i==column?delta:0);
            if(p[i]<low||p[i]>high)throw std::runtime_error("Value is outside the allowed range");
        }
        const auto first=(p[2]-1)*beat/grids;
        if(p[1]>beatsPerBar||p[2]>grids||p[3]>=p[2]*beat/grids-first)
            throw std::runtime_error("Enter a position within the Motif's time signature and grid");
        const auto time=((p[0]-1)*beatsPerBar+p[1]-1)*beat+first+p[3];
        if(row==2&&time==0)throw std::runtime_error("The Motif loop end must follow its start");
        if(row==0)settings.start=time;
        else if(row==1)settings.loopStart=time;
        else settings.loopEnd=time==length?0:time;
    }
};

dm::StylePattern readBoundMotif(const producer::project::Document& doc,std::size_t index) {
    return dm::inspectStyle(doc.root()).patterns.at(index);
}

std::uint32_t motifRepeatCount(const juce::String& input,int delta) {
    constexpr Tick maximum=UINT32_MAX-1;
    return static_cast<std::uint32_t>(std::clamp(integer(input,0,maximum)+delta,Tick{0},maximum));
}
}


bool ProducerProperties::snapshotGuid(const juce::File& file) const {
    return file.getParentDirectory().createDirectory() && guidSheet_.snapshot(file.getFullPathName().toRawUTF8());
}

namespace {
constexpr auto signpostTrackGroupHint="(Signpost Tracks can belong to only a single Track Group at any given\ntime.)";
}

#include "NativeTrackPropertyState.inc"


namespace {
struct DlsRegionPropertyValues {
    dm::DlsWaveLink link;
    dm::Region sample, defaults;
    dm::DlsSamplePlayback playback, wavePlayback;
    std::size_t frames;
    bool hasSample, overridden;
};

std::optional<DlsRegionPropertyValues> readDlsRegionPropertyValues(const producer::formats::Chunk& root,
    std::pair<std::size_t,std::size_t> address){
    const auto [instrument,index]=address;
    const auto view=dm::inspectDls(root);
    const auto found=std::ranges::find_if(view.regions,[&](const auto& r){return r.instrument==instrument&&r.index==index;});
    if(found==view.regions.end())return {};
    const auto& region=dm::dlsRegionAt(root,instrument,index);
    const auto& wave=dm::dlsWaveAt(root,found->wave);
    const auto frames=view.waves.at(found->wave).mono.size();
    const auto wavePlayback=dm::dlsSamplePlayback(wave,frames);
    const bool hasSample=region.find("wsmp")!=nullptr;
    const auto playback=hasSample?dm::dlsSamplePlayback(region,frames):wavePlayback;
    const auto state=dm::dlsPlaybackOverride(region).value_or(hasSample&&playback!=wavePlayback
        ?dm::DlsPlaybackOverride::region:dm::DlsPlaybackOverride::inherited);
    return DlsRegionPropertyValues{dm::dlsWaveLink(region),*found,dm::waveParameters(wave),
        state==dm::DlsPlaybackOverride::region?playback:wavePlayback,wavePlayback,frames,hasSample,
        state!=dm::DlsPlaybackOverride::inherited};
}

enum class WaveRangePart { start,end,length };

juce::String waveSampleNote(int note) {return juce::MidiMessage::getMidiNoteName(note,true,true,5);}

std::uint16_t waveRootNote(const juce::String& input,int delta){
    auto note=0;
    const auto text=input.trim();
    while(note<128&&!text.equalsIgnoreCase(waveSampleNote(note)))++note;
    if(note==128)note=static_cast<int>(integer(text,0,127));
    return static_cast<std::uint16_t>(std::clamp(note+delta,0,127));
}

std::uint32_t waveSamplePosition(const juce::String& input,Tick low,Tick high,int delta){
    return static_cast<std::uint32_t>(std::clamp(integer(input,low,high)+delta,low,high));
}

void editWaveLoopPosition(dm::Region& sample,std::size_t frames,WaveRangePart field,const juce::String& input,int delta,
    bool hasEditor,bool locked){
    if(field==WaveRangePart::start){
        const auto last=sample.loopStart+sample.loopLength-1;
        const bool keepLength=!hasEditor||locked;
        sample.loopStart=waveSamplePosition(input,0,keepLength?frames-sample.loopLength:last,delta);
        if(!keepLength)sample.loopLength=last-sample.loopStart+1;
    }else if(field==WaveRangePart::end){
        const auto last=waveSamplePosition(input,locked?sample.loopLength-1:sample.loopStart,frames-1,delta);
        if(locked)sample.loopStart=last+1-sample.loopLength;
        else sample.loopLength=last-sample.loopStart+1;
    }else sample.loopLength=waveSamplePosition(input,1,frames-sample.loopStart,delta);
}

std::pair<std::size_t,std::size_t> editWaveSelectionPosition(WaveEditor::Selection range,std::size_t frames,
    WaveRangePart field,const juce::String& input,int delta,bool locked){
    if(field==WaveRangePart::start){
        const auto first=std::size_t(waveSamplePosition(input,0,locked?frames-range.length:frames-1,delta));
        return {first,locked?first+range.length-1:std::max(first,range.end)};
    }
    if(field==WaveRangePart::end){
        const auto last=std::size_t(waveSamplePosition(input,locked?range.length-1:0,frames-1,delta));
        return {locked?last+1-range.length:std::min(range.start,last),last};
    }
    const auto count=waveSamplePosition(input,1,frames-range.start,delta);
    return {range.start,range.start+count-1};
}
}


namespace {
constexpr std::array patternTrackFlagBits{dm::trackPlayEnabled,dm::trackControlEnabled,dm::trackNotificationEnabled,
    0x40u,0u,0x02u,0x01u,0x04u,0x10000u,0x20000u,0x80u,0x100u};
constexpr std::array<std::pair<std::uint8_t,const char*>,7> patternPartPlayModes{{
    {dm::stylePlayChordScale,"Chord/Scale"},{10,"Chord"},{6,"Scale"},{5,"Pedal Point"},
    {9,"Pedal Point Chord"},{13,"Pedal Point Always"},{dm::stylePlayFixed,"Fixed"}}};
constexpr std::array<std::pair<music::VariationMode,const char*>,5> patternPartVariationModes{{
    {music::VariationMode::random,"in random order"},{music::VariationMode::sequential,"in order from first"},
    {music::VariationMode::randomStart,"in order from random"},{music::VariationMode::noRepeat,"with no repeats"},
    {music::VariationMode::randomRow,"by shuffling"}}};

juce::String inversionPitchName(int pitch) {
    return juce::MidiMessage::getMidiNoteName(pitch,true,false,0)+" "+juce::String(pitch/12);
}
std::optional<int> parseInversionPitch(const juce::String& input) {
    const auto text=input.removeCharacters(" \t");
    for(int pitch=0;pitch<128;++pitch){
        const auto octave=juce::String(pitch/12);
        if(text.equalsIgnoreCase(juce::MidiMessage::getMidiNoteName(pitch,true,false,0)+octave)||
           text.equalsIgnoreCase(juce::MidiMessage::getMidiNoteName(pitch,false,false,0)+octave))return pitch;
    }
    return {};
}
}

namespace {
std::optional<std::uint32_t> parseStyleSeed(const juce::String& input) {
    const auto text=input.trimStart().toStdString();
    const bool negative=!text.empty()&&text.front()=='-';
    const bool signedText=negative||(!text.empty()&&text.front()=='+');
    const auto begin=text.data()+signedText;
    std::uint32_t number=0;
    const auto result=std::from_chars(begin,text.data()+text.size(),number);
    if(result.ec!=std::errc{}||!number)return {};
    // A paste follows the original unsigned decimal conversion, including a sign and a suffix.
    return negative?0u-number:number;
}
}


struct ProducerProperties::EchoCurveTiming {
    static constexpr std::size_t end=4,duration=8,startValue=12,endValue=13;
    static constexpr std::size_t gridColumn=2,millisecondColumn=3;

    void setMode(bool clock,bool referenceMilliseconds) {
        clock_=clock;
        referenceMilliseconds_=referenceMilliseconds;
    }
    static std::array<Tick,4> timeValues(const music::MeterMap& meter,const music::ParameterCurve& curve,std::size_t row) {
        if(row==duration)return NotePanel::durationValues(NotePanel::durationMeter(meter,curve.start),curve.end-curve.start);
        return NotePanel::timeValues(meter,row==end?curve.end:curve.start,true);
    }
    static Tick checkedMilliseconds(double milliseconds) {
        if(!std::isfinite(milliseconds)||milliseconds<double(INT64_MIN)||milliseconds>=double(INT64_MAX))
            throw std::runtime_error("Parameter curve clock time is out of range");
        return static_cast<Tick>(milliseconds);
    }
    static std::array<Tick,4> clockValues(const music::TempoMap& tempo,const music::ParameterCurve& curve,std::size_t row,
        std::optional<Tick> displayedEnd={},bool referenceMilliseconds=false) {
        if(referenceMilliseconds){
            const auto elapsed=row==duration?curve.end-curve.start:row==end?curve.end:curve.start;
            return {elapsed/60000,elapsed/1000%60,row==duration?0:1,elapsed%1000};
        }
        const auto start=tempo.seconds(curve.start);
        const auto finish=tempo.seconds(curve.end);
        // The original displays whole milliseconds from the stored music time.
        auto milliseconds=1000.0*(row==duration?finish-start:row==end?finish:start);
        if(row==duration&&displayedEnd)milliseconds=static_cast<double>(*displayedEnd)-start*1000.0;
        const auto elapsed=row==end&&displayedEnd?*displayedEnd:checkedMilliseconds(milliseconds);
        return {elapsed/60000,elapsed/1000%60,row==duration?0:1,elapsed%1000};
    }
    bool usesClockTime() const {return clock_;}
    bool usesReferenceMilliseconds() const {return referenceMilliseconds_;}
    std::optional<Tick> displayedClockEnd(const std::shared_ptr<producer::project::Document>& document,
        const music::ParameterCurve* curve) const {
        if(clockEnd_&&clockEnd_->document.lock()==document&&
            clockEnd_->revision==document->revision()&&clockEnd_->curve==curve)
            return clockEnd_->milliseconds;
        return {};
    }
    void showClockEnd(const std::shared_ptr<producer::project::Document>& document,const music::ParameterCurve* curve,
        Tick milliseconds) {
        clockEnd_=ClockEndDisplay{document,document->revision(),curve,milliseconds};
    }
    void clearClockEnd(){clockEnd_.reset();}
private:
    struct ClockEndDisplay {
        std::weak_ptr<producer::project::Document> document;
        std::uint64_t revision;
        const music::ParameterCurve* curve;
        Tick milliseconds;
    };
    std::optional<ClockEndDisplay> clockEnd_;
    bool clock_=false,referenceMilliseconds_=false;
};


std::optional<std::pair<juce::String,juce::String>> ProducerProperties::parameterDmoObjectReadouts() const {
    if(!showsParameterTrackProperties())return {};
    const auto* object=timeline_->selectedParamObject();
    if(!object||object->target.stage!=dm::paramBufferDmo)return {};
    const auto& target=object->target;
    if(target.objectClass==dm::wavesReverbClass)return std::pair{juce::String("WavesReverb"),juce::String{}};
    if(target.objectClass!=dm::echoEffectClass)return {};
    try{
        if(const auto* embedded=dm::enabledEmbeddedAudioPath(document_->root())){
            const auto path=dm::inspectAudioPath(*embedded);
            if(const auto* effect=dm::parameterBufferEffect(path,target)){
                const auto channel=target.channel==dm::paramAllChannels?juce::String("All"):
                    juce::String(static_cast<juce::int64>(target.channel)+1);
                return std::pair{effect->name.empty()?juce::String("Echo"):juce::String(effect->name),channel};
            }
        }
    }catch(const std::runtime_error&){}
    return std::pair{juce::String{},juce::String{}};
}






void ProducerProperties::addPropertyTab(const juce::String& source) {
    tabs_->add(source);
}

void ProducerProperties::selectPropertyTab(int index) {
    tabs_->select(index);
}

ProducerProperties::ProducerProperties() : tabs_(std::make_unique<Tabs>()),
    trackPropertiesPanel_(std::make_unique<TrackPropertiesPanel>()),
    echoCurveTiming_(std::make_unique<EchoCurveTiming>()),
    loopTiming_(std::make_unique<LoopTiming>())
{
    for(const auto* name:{"Segment","Loop","Info","Boundary","Track"})addPropertyTab(name);
    tabs_->onChange=[this](int index, bool keepHeadingFocus){
        if(updating_||index<0||index>=static_cast<int>(pages_.size()))return;
        const bool wasSegmentLoop=showsSegmentLoopProperties();
        const bool wasNativeParameterCurve=nativeParameterCurveView()!=nullptr;
        const bool wasNativeDocumentInfo=nativeDocumentInfoDocument()!=nullptr;
        const bool wasNativeWaveInfo=nativeWaveInfoTarget().has_value();
        const bool wasNativeWaveCompression=nativeWaveCompressionTarget().has_value();
        const bool wasNativeWaveSample=nativeWaveSampleTarget().has_value();
        const bool wasNativeDlsPlayback=nativeDlsPlaybackTarget().has_value();
        const bool wasNativeDlsRegion=nativeDlsRegionTarget().has_value();
        const auto previousMotif=(nativeMotifTarget()||nativeMotifBoundaryTarget())?page_:-1;
        const bool wasNativePatternTrackPattern=nativePatternTrackPatternTarget().has_value();
        const bool wasNativePatternTrackPart=nativePatternTrackPartTarget().has_value();
        const bool wasNativeBoundary=nativeSegmentBoundaryDocument()!=nullptr;
        const bool wasNativeOverview=nativeSegmentOverviewDocument()!=nullptr;
        const bool wasNativeTrackFlags=showsStandaloneTrackFlags();
        const bool wasNativeTrackGroups=showsStandaloneTrackGroups();
        const bool wasNativeStyleSeed=showsNativeStyleSeed();
        const bool wasNativeChordTrackKey=nativeChordTrackKeyTarget().has_value();
        const bool wasNativeChordInversion=nativeChordInversionDocument()!=nullptr;
        const bool wasNativeChordScale=nativeChordScaleDocument()!=nullptr;
        const bool wasNativeBandInstrument=nativeBandInstrumentTarget().has_value();
        const bool wasNativePatternVariations=nativePatternVariationTarget().has_value();
        const bool wasNativeNote=nativeNoteTarget().has_value();
        const bool wasNativeCurveReset=nativeCurveResetDocument()!=nullptr;
        const bool wasNativeCurve=nativeCurveDocument()!=nullptr;
        const auto previousRowsPage=nativeRowsPage();
        page_=pages_[static_cast<std::size_t>(index)];
        if(page_==0||page_==1||page_==4||page_==17)segmentPage_=page_;
        if(lastKind_==Timeline::Selection::curve)curvePage_=page_;
        if(signpostTrackTabs_)signpostTrackPage_=page_;
        refresh();
        bool changeWindow=wasSegmentLoop!=showsSegmentLoopProperties();
        changeWindow|=wasNativeParameterCurve!=(nativeParameterCurveView()!=nullptr);
        changeWindow|=wasNativeDocumentInfo!=(nativeDocumentInfoDocument()!=nullptr);
        changeWindow|=wasNativeWaveInfo!=nativeWaveInfoTarget().has_value();
        changeWindow|=wasNativeWaveCompression!=nativeWaveCompressionTarget().has_value();
        changeWindow|=wasNativeWaveSample!=nativeWaveSampleTarget().has_value();
        changeWindow|=wasNativeDlsPlayback!=nativeDlsPlaybackTarget().has_value();
        changeWindow|=wasNativeDlsRegion!=nativeDlsRegionTarget().has_value();
        changeWindow|=previousMotif!=((nativeMotifTarget()||nativeMotifBoundaryTarget())?page_:-1);
        changeWindow|=wasNativePatternTrackPattern!=nativePatternTrackPatternTarget().has_value();
        changeWindow|=wasNativePatternTrackPart!=nativePatternTrackPartTarget().has_value();
        changeWindow|=wasNativeBoundary!=(nativeSegmentBoundaryDocument()!=nullptr);
        changeWindow|=wasNativeOverview!=(nativeSegmentOverviewDocument()!=nullptr);
        changeWindow|=wasNativeTrackFlags!=showsStandaloneTrackFlags();
        changeWindow|=wasNativeTrackGroups!=showsStandaloneTrackGroups();
        changeWindow|=wasNativeStyleSeed!=showsNativeStyleSeed();
        changeWindow|=wasNativeChordTrackKey!=nativeChordTrackKeyTarget().has_value();
        changeWindow|=wasNativeChordInversion!=(nativeChordInversionDocument()!=nullptr);
        changeWindow|=wasNativeChordScale!=(nativeChordScaleDocument()!=nullptr);
        changeWindow|=wasNativeBandInstrument!=nativeBandInstrumentTarget().has_value();
        changeWindow|=wasNativePatternVariations!=nativePatternVariationTarget().has_value();
        changeWindow|=wasNativeNote!=nativeNoteTarget().has_value();
        changeWindow|=wasNativeCurveReset!=(nativeCurveResetDocument()!=nullptr);
        changeWindow|=wasNativeCurve!=(nativeCurveDocument()!=nullptr);
        changeWindow|=previousRowsPage!=nativeRowsPage();
        changeWindow|=!nativeRowsPage()&&nativeFallbackRowsAvailable();
        if(changeWindow&&tabLayoutChanged)
            tabLayoutChanged();
        if(!keepHeadingFocus&&nativeDocumentInfoDocument()&&focusNativeDocumentInfo){
            focusNativeDocumentInfo();
            return;
        }
        if(!keepHeadingFocus&&nativeSegmentBoundaryDocument()&&focusNativeSegmentBoundary){
            focusNativeSegmentBoundary();
            return;
        }
        if(!keepHeadingFocus&&page_==motifPage+1&&nativeMotifTarget()&&focusNativeMotif){
            focusNativeMotif();
            return;
        }
        if(!keepHeadingFocus&&nativeMotifBoundaryTarget()&&focusNativeMotifBoundary){
            focusNativeMotifBoundary();
            return;
        }
        if(!keepHeadingFocus&&nativePatternTrackPatternTarget()&&focusNativePatternTrackPattern){
            focusNativePatternTrackPattern();
            return;
        }
        if(!keepHeadingFocus&&nativePatternTrackPartTarget()&&focusNativePatternTrackPart){
            focusNativePatternTrackPart();
            return;
        }
        if(!keepHeadingFocus&&page_==1&&focusNativeSegmentLoop)focusNativeSegmentLoop();
        else if(!keepHeadingFocus&&nativeChordTrackKeyTarget()&&focusNativeChordTrackKey)focusNativeChordTrackKey();
        else if(!keepHeadingFocus&&showsStandaloneTrackFlags()&&!showsParameterTrackProperties()&&focusNativeTrackFlags)
            focusNativeTrackFlags();
        else if(!keepHeadingFocus&&showsPatternTrackProperties()&&showsStandaloneTrackGroups()&&focusNativeTrackFlags)
            focusNativeTrackFlags();
        else if(!keepHeadingFocus&&showsParameterTrackProperties()&&page_==5&&focusNativeTrackGroup)
            focusNativeTrackGroup();
        else if(!keepHeadingFocus&&showsNativeStyleSeed()&&focusNativeStyleSeed)
            focusNativeStyleSeed();
        else if(!keepHeadingFocus&&showsPatternTrackProperties())focusInitialProperty();
    };
    trackPropertiesPanel_->changeGroups=[this](std::uint32_t mask){
        if(updating_||!usesTrackPropertiesPanel())return;
        const auto track=propertyTrack();
        const auto* label=segmentTriggerTrackTabs_?"Segment Trigger Track Group Assignment":signpostTrackTabs_?"Signpost Track Group Assignment":
            chordTrackTabs_?"Chord Track Group Assignment":markerTrackTabs_?"Marker Track Group Assignment":"Chordmap Track Group Assignment";
        try{editDocument(label,[&](auto& root){dm::setTrackGroups(root,track,mask);});}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    trackPropertiesPanel_->changeFlag=[this](std::uint32_t flag,bool set){
        if(updating_||!usesTrackPropertiesPanel())return;
        const auto track=propertyTrack();
        const auto* label=showsParameterTrackProperties()?"Parameter Control Track Flags":signpostTrackTabs_?"Signpost Track Flags":
            chordTrackTabs_?"Chord Track Flags":segmentTriggerTrackTabs_?"Segment Trigger Track Flags":
            scriptTrackTabs_?"Script Track Flags":markerTrackTabs_?"Marker Track Flags":
            timingTrackTabs_?"Track Flags":"Enable Track Control";
        try{editDocument(label,[&](auto& root){dm::setTrackFlag(root,track,flag,set);});}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    trackPropertiesPanel_->changeDesignOnly=[this](bool set){
        if(updating_||!usesTrackPropertiesPanel()||(!segmentTriggerTrackTabs_&&!scriptTrackTabs_))return;
        const auto track=propertyTrack();
        try{editDocument("Audition (Design) Only",[&](auto& root){dm::setTrackDesignOnly(root,track,set);});}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    trackPropertiesPanel_->changeKey=[this](music::ChordKey key){
        if(updating_||!chordTrackTabs_)return;
        const auto track=propertyTrack();
        try{editDocument("Chord Track Key",[&](auto& root){dm::setChordKey(root,track,key);});}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    trackPropertiesPanel_->changeActivity=[this](dm::SignpostActivity activity){
        if(updating_||!signpostTrackTabs_)return;
        const auto track=propertyTrack();
        try{editDocument("Signpost Activity Level",[&](auto& root){dm::setSignpostActivity(root,track,activity);});}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
}

void ProducerProperties::changeChordInversion(unsigned level,std::uint32_t allowed) {
    if(updating_||page_!=chordInversionPage)return;
    const auto source=mapChordEvent();
    const auto* chord=source?&*source:timeline_?timeline_->selectedChord():nullptr;
    if(!chord)return;
    const auto selected=music::subChordForLevel(chord->harmony,level);
    if(!selected)return;
    auto sub=chord->harmony.subChords[*selected];
    sub.inversions=allowed;
    try{editChordLevel(level,*selected,sub);}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::setChordSpelling(bool flats) {
    flats_=flats;
    if(timeline_)timeline_->setChordFlats(flats);
    refresh();
}

void ProducerProperties::playMapChord() {
    if(!auditionChord||!document_)return;
    const auto chord=mapChordEvent();
    if(!chord)return;
    const auto level=music::subChordForLevel(chord->harmony,chordLevel_);
    const auto tones=level?music::chordTones(chord->harmony.subChords[*level]).value_or(0):0;
    if(tones)try{auditionChord(*document_,1,0,tones,false);}
    catch(const std::exception& e){if(failure)failure(e.what());}
}

void ProducerProperties::auditionChordInversion(std::uint64_t tones) {
    if(!auditionChord||!document_||!tones||page_!=chordInversionPage)return;
    if(showsMapChord()){
        try{auditionChord(*document_,1,0,tones,true);}
        catch(const std::exception& e){if(failure)failure(e.what());}
        return;
    }
    if(!timeline_)return;
    const auto* chord=timeline_->selectedChord();
    const auto* track=timeline_->selectedChordTrack();
    if(!chord||!track)return;
    const auto& tracks=document_->segment().tracks;
    const auto info=std::ranges::find(tracks,track->index,&dm::TrackInfo::index);
    if(info==tracks.end())return;
    try{auditionChord(*document_,info->groups,chord->time,tones,true);}
    catch(const std::exception& e){if(failure)failure(e.what());}
}

void ProducerProperties::toggleTrackKeyScaleTone(unsigned note){
    if(!timeline_)return;
    const auto* track=timeline_->selectedChordTrack();
    if(!track)return;
    const auto index=track->index;
    const auto key=music::toggleScaleTone(track->key,note);
    if(!key)return;
    try{editDocument("Toggle Key Scale Tone",[&](auto& root){dm::setChordKey(root,index,*key);});}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
ProducerProperties::~ProducerProperties(){
    nativePatternLength_.reset();
    nativeTimeSignature_.reset();
    nativeNoteColour_.reset();
    extraBarsDialog_.reset();
    lengthDialog_.reset();
    motifLengthDialog_.reset();
}
void ProducerProperties::bind(std::shared_ptr<producer::project::Document> doc,Timeline* view,PatternEditor* pattern,
                              std::optional<dm::ChordMapChordAddress> mapChord,bool embeddedContainer,bool segmentTimingEditable) {
    if(doc!=document_){
        tempoEntryText_.reset();
    }
    fileTitle_.clear();
    projectName_.clear();projectPath_.clear();
    const bool wasChild=bandAddress_.has_value()||motifIndex_.has_value()||dlsRegion_.has_value()||showsWaveProperties();
    dlsRegion_.reset();
    clearWaveBinding();
    bandAddress_.reset();
    motifIndex_.reset();
    if(view&&view->document!=doc)view=nullptr;
    const auto kind=view?view->selectionKind():Timeline::Selection::segment;
    const auto header=view?view->selectedTrackHeader():std::nullopt;
    const auto patternPart=view?view->selectedPatternPart():std::nullopt;
    const bool wasPattern=showsPatternTrackProperties();
    const bool patternNote=(view&&view->selectedPatternNote().has_value())||
        (pattern&&pattern->selectedPatternNote().has_value());
    const bool patternTrack=patternPart.has_value()&&!patternNote;
    const bool patternCurve=view&&view->hasPatternCCFocus();
    const bool styleReference=kind==Timeline::Selection::styleRef&&view->selectedStyleRef();
    const bool grooveEvent=kind==Timeline::Selection::command&&view->selectedCommand();
    const bool markerEvent=kind==Timeline::Selection::marker&&(view->selectedMarker()||view->multipleMarkersSelected());
    const bool markerTrack=kind==Timeline::Selection::marker&&header.has_value();
    const bool lyricEvent=kind==Timeline::Selection::lyric&&view->selectedLyric();
    const bool chordEvent=kind==Timeline::Selection::chord&&view->selectedChord();
    const bool chordTrack=kind==Timeline::Selection::chord&&!chordEvent&&view->selectedChordTrack();
    const bool chordMapHeader=kind==Timeline::Selection::chordMapHeader;
    const bool signpostSelected=kind==Timeline::Selection::signpost&&view->selectedSignpostTrack();
    const bool signpostGroup=view&&!header&&(signpostSelected||view->signpostPropertiesFlags().has_value());
    const bool signpostTrack=signpostSelected&&header.has_value();
    const auto parameterCurveName=kind==Timeline::Selection::parameter?view->selectedEchoParameterName():juce::String{};
    const bool echoParameterCurve=parameterCurveName.isNotEmpty();
    const bool parameterTrack=kind==Timeline::Selection::parameter&&!echoParameterCurve&&!view->displayedParameterCurve();
    const bool segmentTriggerTrack=kind==Timeline::Selection::segmentRef&&header.has_value();
    const bool scriptTrack=kind==Timeline::Selection::scriptCall&&(header||view->showsScriptTrackAfterPaste());
    const bool sequenceAfterTriggerDrag=view&&view->sequenceSelectedByTriggerDrag();
    std::uint32_t headerClass=0;
    if(kind==Timeline::Selection::trackHeader&&header&&doc){
        const auto& tracks=doc->segment().tracks;
        if(const auto selected=std::ranges::find(tracks,*header,&dm::TrackInfo::index);selected!=tracks.end())
            headerClass=selected->classId;
    }
    const bool timingTrack=hasTimingTrackFlags(headerClass);
    const bool sequenceTrack=headerClass==dm::sequenceTrackClass;
    const bool context=doc!=document_||embeddedContainer!=embeddedContainer_||kind!=lastKind_||bool(view)!=bool(timeline_)||
        pattern!=static_cast<PatternEditor*>(patternEditor_)||wasChild||
        sequenceTrack!=sequenceTrackTabs_||timingTrack!=timingTrackTabs_||patternTrack!=wasPattern||patternCurve!=patternCurveTabs_||
        patternNote!=patternNoteTabs_||styleReference!=styleReferenceTab_||grooveEvent!=grooveEventTab_||
        markerEvent!=markerEventTab_||markerTrack!=markerTrackTabs_||lyricEvent!=lyricEventTab_||chordEvent!=chordEventTabs_||
        chordTrack!=chordTrackTabs_||signpostGroup!=signpostGroupTab_||signpostTrack!=signpostTrackTabs_||
        parameterTrack!=parameterTrackTabs_||segmentTriggerTrack!=segmentTriggerTrackTabs_||scriptTrack!=scriptTrackTabs_||
        sequenceAfterTriggerDrag!=(pages_.size()==1&&pages_.front()==2)||
        echoParameterCurve!=parameterCurveName_.isNotEmpty()||mapChord!=mapChord_;
    sequenceTrackTabs_=sequenceTrack;
    timingTrackTabs_=timingTrack;
    patternCurveTabs_=patternCurve;
    patternNoteTabs_=patternNote;
    styleReferenceTab_=styleReference;
    chordEventTabs_=chordEvent;
    grooveEventTab_=grooveEvent;
    markerEventTab_=markerEvent;
    markerTrackTabs_=markerTrack;
    lyricEventTab_=lyricEvent;
    chordTrackTabs_=chordTrack;
    signpostGroupTab_=signpostGroup;
    signpostTrackTabs_=signpostTrack;
    parameterTrackTabs_=parameterTrack;
    segmentTriggerTrackTabs_=segmentTriggerTrack;
    scriptTrackTabs_=scriptTrack;
    parameterCurveName_=parameterCurveName;
    if(chordEvent) {
        flats_=view->chordFlats();
    }else if(mapChord&&context){
        flats_=false;chordLevel_=0;
    }
    if(patternPart!=patternTrackPart_||doc!=document_){
    }
    patternTrackPart_=patternPart;
    document_=std::move(doc);timeline_=view;patternEditor_=pattern;lastKind_=kind;mapChord_=mapChord;
    embeddedContainer_=embeddedContainer;
    segmentTimingEditable_=segmentTimingEditable;
    if(context){
        startError_.clear();
        loopError_.clear();
        std::erase_if(finiteLoopRepeats_,[](const auto& entry){return entry.first.expired();});
        updating_=true;tabs_->clearTabs();
        tabs_->setSegmentStyle(mapChord||patternNote||parameterTrack||segmentTriggerTrack||scriptTrack||sequenceAfterTriggerDrag||echoParameterCurve||(document_&&document_->kind()==dm::Kind::segment&&!embeddedContainer_
            &&(patternTrack||sequenceTrack||grooveEvent||markerEvent||markerTrack||lyricEvent||(kind==Timeline::Selection::segment&&!view)||kind==Timeline::Selection::note||kind==Timeline::Selection::curve||
                kind==Timeline::Selection::tempo||kind==Timeline::Selection::meter||kind==Timeline::Selection::chord||
                kind==Timeline::Selection::patternSwitch||kind==Timeline::Selection::styleRef||
                kind==Timeline::Selection::chordMapRef||chordMapHeader||signpostGroup||signpostTrack)));
        if(embeddedContainer_||(document_&&document_->kind()==dm::Kind::container))pages_={containerPage,objectInfoPage};
        else if(document_&&document_->kind()==dm::Kind::toolGraph)pages_={toolGraphPage,objectInfoPage};
        else if(document_&&document_->kind()==dm::Kind::script)pages_={scriptPage,objectInfoPage};
        else if(patternNote)pages_={patternNotePage,patternNoteVariationsPage};
        else if(mapChord)pages_={7,chordInversionPage};
        else if(signpostGroup)pages_={8};
        else if(kind==Timeline::Selection::segment){
            pages_={0,1,4,17};
            if(view)pages_.push_back(5);
        }
        else if(patternTrack)pages_={5,trackFlagsPage,patternTrackPatternPage,patternTrackPartPage};
        else if(sequenceTrack)pages_={5,trackFlagsPage,sequencePartPage};
        else if(timingTrack)pages_={5,trackFlagsPage,0,1,4,17};
        else if(markerTrack)pages_={5,trackFlagsPage};
        else if(sequenceAfterTriggerDrag)pages_={2};
        else if(kind==Timeline::Selection::trackHeader||kind==Timeline::Selection::band)pages_={5,0,1,4,17};
        else if(kind==Timeline::Selection::chord){
            pages_=chordTrack?std::vector<int>{5,trackFlagsPage,chordKeyPage}
                :std::vector<int>{7,chordInversionPage};
            chordLevel_=0;
        }
        else if(kind==Timeline::Selection::signpost)pages_={5,trackFlagsPage,signpostAuditionPage};
        else if(kind==Timeline::Selection::command)
            pages_=grooveEvent?std::vector<int>{groovePage}:std::vector<int>{groovePage,5,0,1,4};
        else if(kind==Timeline::Selection::marker)
            pages_=markerEvent?std::vector<int>{10}:std::vector<int>{10,5,0,1,4};
        else if(kind==Timeline::Selection::lyric)
            pages_=lyricEvent?std::vector<int>{lyricPage}:std::vector<int>{lyricPage,5,0,1,4};
        else if(kind==Timeline::Selection::mute)pages_={12,5,0,1,4};
        else if(kind==Timeline::Selection::parameter)pages_=parameterTrack?
            std::vector<int>{5,trackFlagsPage,paramObjectPage}:echoParameterCurve?
            std::vector<int>{13}:std::vector<int>{13,paramObjectPage,5,trackFlagsPage};
        else if(kind==Timeline::Selection::segmentRef)pages_=segmentTriggerTrack?
            std::vector<int>{5,trackFlagsPage}:std::vector<int>{14,5,trackFlagsPage};
        else if(kind==Timeline::Selection::styleRef){
            pages_=styleReference?std::vector<int>{15}:std::vector<int>{5,trackFlagsPage,styleSeedPage};
        }
        else if(kind==Timeline::Selection::chordMapRef)pages_={chordMapPage};
        else if(chordMapHeader)pages_={5,trackFlagsPage};
        else if(kind==Timeline::Selection::scriptCall)pages_=scriptTrack?
            std::vector<int>{5,trackFlagsPage}:std::vector<int>{16,5,trackFlagsPage};
        else if(kind==Timeline::Selection::patternSwitch)pages_={patternSwitchPage};
        else if(kind==Timeline::Selection::curve){
            pages_={3,18};
            if(patternCurve)pages_.push_back(patternCurveVariationsPage);
        }
        else if(kind==Timeline::Selection::tempo||kind==Timeline::Selection::meter)pages_={3};
        else pages_={kind==Timeline::Selection::note?2:kind==Timeline::Selection::wave?6:3,0,1,4,5};
        const char* names[]{"Segment","Loop","Sequence","Event","Info","Track","Wave","Chord/Scale","SignPost","Groove","Marker","Lyric","Mute","Curve(s)","Trigger","Style","Script Routine","Boundary","Reset"};
        for(const auto page:pages_){
            juce::String name=page==patternSwitchPage?"Marker(s)":page==patternCurveVariationsPage?"Variations":
                page==patternNotePage?"Note(s)":page==patternNoteVariationsPage?"Variations/Flags":
                page==styleSeedPage?"Seed Variations":page==chordMapPage?"Chordmap":
                page==signpostAuditionPage?"Audition Settings":
                page==trackFlagsPage?"Flags":page==paramObjectPage?"Object":page==chordInversionPage?"Chord Inversion":
                page==chordKeyPage?"Key":
                page==patternTrackPatternPage?"Pattern":page==sequencePartPage||page==patternTrackPartPage?"Part":
                page==containerPage?"Container":page==toolGraphPage?"Graph":page==scriptPage?"Script":page==objectInfoPage?"Info":names[page];
            if(page==5&&(patternTrack||sequenceTrack||markerTrack||chordTrack||kind==Timeline::Selection::styleRef||chordMapHeader||signpostTrack||
                kind==Timeline::Selection::parameter||kind==Timeline::Selection::segmentRef||kind==Timeline::Selection::scriptCall))
                name="Track Group Assignment";
            if(page==3)name=kind==Timeline::Selection::tempo?"Tempo":kind==Timeline::Selection::meter?"Time Signature":"Curve(s)";
            if(page==8&&signpostGroup)name="Signpost Group";
            if(page==10&&markerEvent)name="Marker/Enter Switch Point";
            addPropertyTab(name);
        }
        const auto rememberedPage=signpostTrack?signpostTrackPage_:
            kind==Timeline::Selection::segment?segmentPage_:kind==Timeline::Selection::curve?curvePage_:-1;
        const auto selected=std::find(pages_.begin(),pages_.end(),rememberedPage);
        const auto index=selected!=pages_.end()?static_cast<int>(selected-pages_.begin()):0;
        page_=pages_[static_cast<std::size_t>(index)];
        selectPropertyTab(index);updating_=false;
    }
    refresh();
}
void ProducerProperties::bindBand(std::shared_ptr<producer::project::Document> doc,dm::BandAddress address,std::size_t instrument){
    dlsRegion_.reset();
    clearWaveBinding();
    const bool eventPage=address.segmentEvent()&&instrument==SIZE_MAX;
    bool pchannel=false;
    if(doc&&!eventPage)try{
        pchannel=instrument<dm::inspectBand(dm::bandAt(doc->root(),address)).instruments.size();
    }catch(const std::exception&){}
    if(eventPage&&(page_!=bandEventPage||!tabs_->usesSegmentStyle())){
        const juce::ScopedValueSetter guard(updating_,true);
        tabs_->clearTabs();
        tabs_->setSegmentStyle(true);
        addPropertyTab("Band");
        pages_={bandEventPage};
        page_=bandEventPage;
        selectPropertyTab(0);
    }else if(pchannel&&(page_!=pchannelPage&&page_!=bandDetailsPage)){
        const juce::ScopedValueSetter guard(updating_,true);
        tabs_->clearTabs();
        tabs_->setSegmentStyle(true);
        addPropertyTab("PChannel");
        addPropertyTab("Details");
        pages_={pchannelPage,bandDetailsPage};
        page_=pchannelPage;
        selectPropertyTab(0);
    }else if(!eventPage&&!pchannel){
        if(page_==pchannelPage||page_==bandDetailsPage)page_=0;
        tabs_->setSegmentStyle(false);
    }
    fileTitle_.clear();
    const bool sameTarget=doc==document_&&address==bandAddress_&&instrument==bandInstrument_;
    projectName_.clear();projectPath_.clear();document_=std::move(doc);timeline_=nullptr;patternEditor_=nullptr;
    motifIndex_.reset();bandAddress_=address;bandInstrument_=instrument;refresh(sameTarget);
}
void ProducerProperties::bindMotif(std::shared_ptr<producer::project::Document> doc,std::size_t index) {
    dlsRegion_.reset();
    clearWaveBinding();
    fileTitle_.clear();
    projectName_.clear();projectPath_.clear();timeline_=nullptr;patternEditor_=nullptr;bandAddress_.reset();
    if(doc!=document_||index!=motifIndex_){
        motifFiniteRepeats_=0;
    }
    document_=std::move(doc);
    if(!motifIndex_){
        const juce::ScopedValueSetter guard(updating_,true);
        tabs_->clearTabs();
        tabs_->setMotifStyle();
        for(const auto* name:{"Motif","Loop","Boundary"})addPropertyTab(name);
        pages_={motifPage,motifPage+1,motifPage+2};
        page_=motifPage;
        selectPropertyTab(0);
    }
    motifIndex_=index;
    refresh();
}
void ProducerProperties::bindDlsRegion(std::shared_ptr<producer::project::Document> doc,std::size_t instrument,std::size_t region){
    const auto address=std::pair{instrument,region};
    const bool same=doc==document_&&dlsRegion_==address;
    if(!same){
        dlsRegionPendingOverrides_.fill(false);
        const juce::ScopedValueSetter guard(updating_,true);
        tabs_->clearTabs();
        tabs_->setSegmentStyle(true);
        addPropertyTab("Region");
        addPropertyTab("Sample/Playback");
        pages_={dlsRegionPage,dlsSamplePage};
        page_=dlsRegionPage;
        selectPropertyTab(0);
    }
    fileTitle_.clear();projectName_.clear();projectPath_.clear();
    document_=std::move(doc);timeline_=nullptr;patternEditor_=nullptr;bandAddress_.reset();motifIndex_.reset();
    dlsRegion_=address;
    refresh(same);
}
void ProducerProperties::clearWaveBinding(){
    dlsWaveEditor_=nullptr;
    waveEditor_=nullptr;
    standaloneWave_=false;
}
void ProducerProperties::setupWaveTabs(){
    const juce::ScopedValueSetter guard(updating_,true);
    tabs_->clearTabs();
    tabs_->setSegmentStyle(true);
    addPropertyTab("Wave");
    addPropertyTab("Info");
    addPropertyTab("Compression/Streaming");
    pages_={dlsWavePage,dlsWaveInfoPage,dlsWaveCompressionPage};
    page_=dlsWavePage;
    selectPropertyTab(0);
}
void ProducerProperties::bindDlsWave(DlsEditor& editor,std::size_t wave){
    const bool same=static_cast<DlsEditor*>(dlsWaveEditor_)==&editor&&wave==dlsWave_;
    if(!same)setupWaveTabs();
    clearWaveBinding();
    fileTitle_.clear();projectName_.clear();projectPath_.clear();
    document_=editor.document;
    timeline_=nullptr;patternEditor_=nullptr;bandAddress_.reset();motifIndex_.reset();dlsRegion_.reset();
    dlsWaveEditor_=&editor;
    dlsWave_=wave;
    refresh(same);
}
void ProducerProperties::bindWave(std::shared_ptr<producer::project::Document> doc,WaveEditor* editor){
    const bool same=standaloneWave_&&document_==doc;
    if(!same)setupWaveTabs();
    clearWaveBinding();
    fileTitle_.clear();projectName_.clear();projectPath_.clear();
    document_=std::move(doc);
    timeline_=nullptr;patternEditor_=nullptr;bandAddress_.reset();motifIndex_.reset();dlsRegion_.reset();
    standaloneWave_=true;
    waveEditor_=editor;
    refresh(same);
}
bool ProducerProperties::showsWaveProperties() const noexcept{return standaloneWave_||dlsWaveEditor_!=nullptr;}
void ProducerProperties::refreshWaveSelection(){
    if(standaloneWave_&&waveEditor_&&page_==dlsWavePage){
        if(nativeWaveSampleChanged)nativeWaveSampleChanged(nullptr);
    }
}
void ProducerProperties::previewWaveLoop(WaveEditor& editor,const dm::Region& range){
    if(standaloneWave_&&static_cast<WaveEditor*>(waveEditor_)==&editor&&page_==dlsWavePage){
        if(nativeWaveSampleChanged)nativeWaveSampleChanged(&range);
    }
}
bool ProducerProperties::showsDlsRegionProperties() const noexcept{return dlsRegion_.has_value();}
bool ProducerProperties::snapshotSegmentLength(const juce::File& file) const {
    return file.getParentDirectory().createDirectory()
        && desktop::SegmentLengthDialog::snapshotCurrent(file.getFullPathName().toRawUTF8());
}

bool ProducerProperties::snapshotMotifLength(const juce::File& file) const {
    return motifLengthDialog_ && file.getParentDirectory().createDirectory() &&
        motifLengthDialog_->snapshot("Motif Length", file.getFullPathName().toRawUTF8());
}

bool ProducerProperties::snapshotStyleSeed(const juce::File& file) const {
    return file.getParentDirectory().createDirectory() && styleSeedSheet_.snapshot(file.getFullPathName().toRawUTF8());
}

bool ProducerProperties::snapshotNoteColour(const juce::File& file) const {
    return nativeNoteColour_ && file.getParentDirectory().createDirectory()
        && nativeNoteColour_->snapshot(file.getFullPathName().toRawUTF8());
}


bool ProducerProperties::showsPChannelProperties() const noexcept {
    return bandAddress_.has_value()&&(page_==pchannelPage||page_==bandDetailsPage);
}
bool ProducerProperties::showsPatternTrackProperties() const noexcept {
    return timeline_&&patternTrackPart_.has_value()&&!patternNoteTabs_;
}
bool ProducerProperties::showsSegmentLoopProperties() const noexcept {
    return page_==1&&document_&&document_->kind()==dm::Kind::segment;
}
bool ProducerProperties::showsPatternNoteProperties() const noexcept {
    return patternNoteTabs_&&(timeline_||patternEditor_);
}
bool ProducerProperties::showsChordProperties() const {
    return showsMapChord()||(timeline_&&(chordTrackTabs_||chordEventTabs_||
        lastKind_==Timeline::Selection::chordMapRef||lastKind_==Timeline::Selection::chordMapHeader));
}
bool ProducerProperties::showsMapChord() const {
    return document_&&document_->kind()==dm::Kind::chordMap&&mapChord_.has_value();
}
std::optional<dm::ChordMapChord> ProducerProperties::mapChordValue() const {
    if(!showsMapChord())return {};
    auto map=dm::inspectChordMap(document_->root());
    if(mapChord_->owner==dm::ChordMapChordOwner::node){
        const auto node=std::ranges::find(map.nodes,mapChord_->index,&dm::ChordMapNode::id);
        return node==map.nodes.end()?std::nullopt:std::optional(std::move(node->chord));
    }
    if(mapChord_->owner!=dm::ChordMapChordOwner::signpost)return {};
    if(mapChord_->index>=map.signposts.size())return {};
    auto& signpost=map.signposts[mapChord_->index];
    if(!mapChord_->cadence)return std::move(signpost.chord);
    const auto cadence=*mapChord_->cadence;
    if(cadence>=signpost.cadences.size())return {};
    return std::move(signpost.cadences[cadence]);
}
std::optional<dm::ChordEvent> ProducerProperties::mapChordEvent() const {
    const auto source=mapChordValue();
    if(!source)return {};
    dm::ChordEvent result;
    result.name=source->name;
    result.harmony.subChords.clear();
    for(const auto& sub:source->subChords)result.harmony.subChords.push_back(sub.harmony);
    return result;
}
bool ProducerProperties::usesTrackPropertiesPanel() const noexcept {
    return timeline_&&(chordTrackTabs_||signpostTrackTabs_||segmentTriggerTrackTabs_||scriptTrackTabs_||markerTrackTabs_||
        lastKind_==Timeline::Selection::chordMapHeader||
        ((timingTrackTabs_||showsParameterTrackProperties())&&page_==trackFlagsPage));
}
void ProducerProperties::focusInitialProperty(){
    if(nativePatternTrackPatternTarget()&&focusNativePatternTrackPattern)focusNativePatternTrackPattern();
    else if(nativePatternTrackPartTarget()&&focusNativePatternTrackPart)focusNativePatternTrackPart();
    else if(showsPatternTrackProperties()&&focusNativeTrackFlags)focusNativeTrackFlags();
    else if(showsParameterTrackProperties()&&page_==5&&focusNativeTrackGroup)focusNativeTrackGroup();
}
void ProducerProperties::showPChannelPage() {
    if(showsPChannelProperties()&&page_!=pchannelPage){
        page_=pchannelPage;
        selectPropertyTab(0);
        refresh();
    }
}
juce::String ProducerProperties::windowTitle() const {
    if(fileTitle_.isNotEmpty())return fileTitle_;
    if(projectName_.isNotEmpty())return TRANS("%s Project Properties").replaceFirstOccurrenceOf("%s",projectName_);
    if(!document_)return TRANS("Properties");
    if(embeddedContainer_)
        if(const auto* content=dm::embeddedContainer(document_->root()))
            return TRANS("%s Container Properties").replaceFirstOccurrenceOf("%s",juce::String(dm::documentName(*content)));
    if(showsMapChord())return mapChord_->owner==dm::ChordMapChordOwner::node?TRANS("Chord Properties"):TRANS(signpostChordPropertiesTitle);
    if(timeline_&&signpostGroupTab_)return TRANS("Signpost Group Properties");
    if(standaloneWave_)return TRANS("Wave: %s Properties").replaceFirstOccurrenceOf("%s",juce::String(document_->name()));
    if(dlsWaveEditor_)return TRANS("Wave: %s Properties").replaceFirstOccurrenceOf("%s",
        juce::String(document_->name())+" - "+juce::String(dm::sampleName(dm::dlsWaveAt(document_->root(),dlsWave_))));
    if(dlsRegion_)try{
        const auto [instrument,index]=*dlsRegion_;
        const auto view=dm::inspectDls(document_->root());
        const auto found=std::ranges::find_if(view.regions,[&](const auto& r){return r.instrument==instrument&&r.index==index;});
        if(found!=view.regions.end())
            return TRANS("Region: %s Properties").replaceFirstOccurrenceOf("%s",
                juce::String(document_->name())+" - "+juce::String(view.instruments.at(instrument).name)
                +" - "+waveSampleNote(found->keyLow)+" to "+waveSampleNote(found->keyHigh)
                +" -> "+juce::String(view.waves.at(found->wave).name));
        return TRANS("Region Properties");
    }catch(const std::exception&){return TRANS("Region Properties");}
    if(motifIndex_)try{
        const auto name=readBoundMotif(*document_,*motifIndex_).name;
        return TRANS("Motif: %s Properties").replaceFirstOccurrenceOf("%s",juce::String(document_->name())+" - "+name);
    }catch(const std::exception&){return TRANS("Motif Properties");}
    if(showsPatternNoteProperties())return patternEditor_?patternEditor_->notePropertiesTitle():TRANS("Pattern Note Properties");
    if(showsPatternTrackProperties())return TRANS("Pattern Track Properties");
    if(bandAddress_&&bandAddress_->segmentEvent()&&bandInstrument_==SIZE_MAX)return TRANS("Band Properties");
    if(bandAddress_)try{
        const auto band=dm::inspectBand(dm::bandAt(document_->root(),*bandAddress_));
        return TRANS(bandInstrument_<band.instruments.size()?"%s: PChannel(s) Properties":"%s Band Properties")
            .replaceFirstOccurrenceOf("%s",juce::String(band.name));
    }catch(const std::exception&){return TRANS("%s Band Properties").replaceFirstOccurrenceOf("%s",juce::String(document_->name()));}
    if(timeline_)switch(lastKind_){
        case Timeline::Selection::band:
        case Timeline::Selection::trackHeader:
            if(const auto header=timeline_->selectedTrackHeader()){
                for(const auto& track:document_->segment().tracks)if(track.index==*header)
                    return TRANS("%s Track Properties").replaceFirstOccurrenceOf("%s",
                        track.classId==dm::meterTrackClass?TRANS("TimeSig"):
                        TRANS(juce::String(track.name)));
            }
            break;
        case Timeline::Selection::meter:return TRANS("Time Signature Properties");
        case Timeline::Selection::tempo:return TRANS("Tempo Properties");
        case Timeline::Selection::note:return TRANS("Sequence Properties");
        case Timeline::Selection::chord:return timeline_->selectedChord()?TRANS("Chord Properties"):TRANS("Chord Track Properties");
        case Timeline::Selection::styleRef:return styleReferenceTab_?TRANS("Style Properties"):TRANS("Style Track Properties");
        case Timeline::Selection::chordMapRef:return TRANS("Chordmap Properties");
        case Timeline::Selection::chordMapHeader:return TRANS("Chordmap Track Properties");
        case Timeline::Selection::patternSwitch:return TRANS("Var Switch Point Properties");
        case Timeline::Selection::signpost:return TRANS("Signpost Track Properties");
        case Timeline::Selection::command:
            return timeline_->selectedCommand()?TRANS("Groove Level Properties"):TRANS("Groove Track Properties");
        case Timeline::Selection::marker:
            return timeline_->selectedMarker()||timeline_->multipleMarkersSelected()?
                TRANS("Marker/Enter Switch Point Properties"):TRANS("Marker Track Properties");
        case Timeline::Selection::lyric:
            return timeline_->selectedLyric()?TRANS("Lyric Properties"):TRANS("Lyric Track Properties");
        case Timeline::Selection::parameter:
            if(showsEchoParameterCurveProperties())return TRANS("%s Properties").replaceFirstOccurrenceOf("%s",parameterCurveName_);
            return showsParameterTrackProperties()?TRANS("Parameter Control Track Properties"):TRANS("Parameter Curve Properties");
        case Timeline::Selection::segmentRef:
            return timeline_->selectedSegmentRef()||timeline_->hasEmptySegmentTriggerProperties()
                ?TRANS("Segment/Motif Trigger Properties"):TRANS("Segment Trigger Track Properties");
        case Timeline::Selection::scriptCall:
            return !scriptTrackTabs_&&timeline_->selectedScriptCall()?TRANS("Script Routine Properties"):TRANS("Script Track Properties");
        case Timeline::Selection::curve:
            if(timeline_->hasPatternCCFocus()&&timeline_->focusedController()==music::Controller{4,1,0})
                return TRANS("1 Mod Wheel Curve Properties");
            if(const auto curve=timeline_->selectedCurve())return TRANS("%s Curve Properties").replaceFirstOccurrenceOf("%s",Timeline::controllerName(curve->curve.controller));
            if(const auto controller=timeline_->focusedController())return TRANS("%s Curve Properties").replaceFirstOccurrenceOf("%s",Timeline::controllerName(*controller));
            return TRANS("Curve Properties");
        default:break;
    }
    return TRANS("%s Properties").replaceFirstOccurrenceOf("%s",
        juce::String(document_->name())+" "+TRANS(juce::String(dm::kindName(document_->kind()))));
}
std::size_t ProducerProperties::propertyTrack() const {
    if(!timeline_)return SIZE_MAX;
    if(const auto header=timeline_->selectedTrackHeader())return *header;
    if(const auto* chord=timeline_->selectedChordTrack())return chord->index;
    if(const auto* sign=timeline_->selectedSignpostTrack())return sign->index;
    if(const auto* command=timeline_->selectedCommandTrack())return command->index;
    if(const auto* marker=timeline_->selectedMarkerTrack())return marker->index;
    if(const auto* lyric=timeline_->selectedLyricTrack())return lyric->index;
    if(const auto* mute=timeline_->selectedMuteTrack())return mute->index;
    if(const auto* parameter=timeline_->selectedParamTrack())return parameter->index;
    if(const auto* reference=timeline_->selectedSegmentRefTrack())return reference->index;
    if(const auto* script=timeline_->selectedScriptTrack())return script->index;
    if(const auto track=timeline_->selectedStyleTrack())return *track;
    if(const auto ref=timeline_->selectedTempo())return ref->track;
    if(const auto ref=timeline_->selectedMeter())return ref->track;
    if(const auto track=timeline_->selectedTimingTrack())return *track;
    if(const auto part=timeline_->selectedWavePart())return part->track;
    return timeline_->activeTrack();
}

std::optional<std::pair<std::size_t,bool>> ProducerProperties::simpleTrackPlayState() const {
    const auto index=propertyTrack();
    const auto& tracks=document_->segment().tracks;
    const auto track=std::ranges::find(tracks,index,&dm::TrackInfo::index);
    if(track==tracks.end())return {};
    const auto type=lastKind_==Timeline::Selection::styleRef?dm::styleTrackClass:
        lastKind_==Timeline::Selection::parameter?dm::paramTrackClass:
        lastKind_==Timeline::Selection::segmentRef?dm::segmentTriggerClass:
        lastKind_==Timeline::Selection::scriptCall?dm::scriptTrackClass:dm::sequenceTrackClass;
    if(track->classId!=type)return {};
    return std::pair{index,(dm::trackFlags(document_->root(),index)&dm::trackPlayEnabled)!=0};
}

std::shared_ptr<producer::project::Document> ProducerProperties::nativeSegmentLoopDocument() const {
    return showsSegmentLoopProperties()?document_:nullptr;
}

desktop::NativeSegmentLoopProperties::Labels ProducerProperties::nativeSegmentLoopLabels() const {
    using Pane=desktop::NativeSegmentLoopProperties;
    Pane::Labels labels{};
    labels.loopTab=static_cast<std::size_t>(std::ranges::find(pages_,1)-pages_.begin());
    labels.arrowNavigation=tabs_->usesArrowNavigation();
    for(std::size_t i=0;i<pages_.size();++i)
        labels.tabs.push_back(tabs_->tabCaption(static_cast<int>(i)).toStdString());
    labels.groups={TRANS("Repeat").toStdString(),TRANS("Clock Time Looping (Mils)").toStdString(),
        TRANS("Music Time Looping").toStdString()};
    labels.timeColumns={"Bar","Beat","Grid","Tick"};
    labels.clockRows={"Start","End"};
    labels.musicRows={"Loop Start","Loop End"};
    labels.fields[0]="Repeat";
    for(std::size_t row=0;row<labels.clockRows.size();++row){
        labels.fields[Pane::clockStart+row]="Clock Time "+labels.clockRows[row]+" (ms)";
        for(std::size_t col=0;col<labels.timeColumns.size();++col)
            labels.fields[Pane::musicStart+row*4+col]=labels.musicRows[row]+" "+labels.timeColumns[col];
    }
    labels.infinite=TRANS("Infinite").toStdString();
    labels.clock=TRANS("Clock Time Looping").toStdString();
    labels.reset=TRANS("Reset Loop to Entire Segment").toStdString();
    labels.increase="Increase";
    labels.decrease="Decrease";
    labels.scrollbar=TRANS("Vertical Scroll").toStdString();
    return labels;
}

desktop::NativeSegmentLoopProperties::State ProducerProperties::nativeSegmentLoopState() {
    using Pane=desktop::NativeSegmentLoopProperties;
    Pane::State state;
    loopTiming_->bind(*document_);
    const auto& segment=document_->segment();
    const auto loop=dm::segmentLoop(segment);
    const auto finite=finiteLoopRepeats_.find(document_);
    if(finite!=finiteLoopRepeats_.end()&&finite->second.value)state.text[0]=std::to_string(*finite->second.value);
    state.clock=loop.clock;
    state.infinite=loop.repeats==UINT32_MAX;
    state.repeating=loop.repeats!=0;
    state.error=loopError_.toStdString();
    state.text[Pane::clockStart]=LoopTiming::clockText(loop.clockStart).toStdString();
    state.text[Pane::clockStart+1]=LoopTiming::clockText(loop.clockEnd).toStdString();
    const auto map=dm::segmentPropertyMeter(segment);
    const auto end=loop.end==0&&loop.repeats!=0?segment.length:loop.end;
    const std::array positions{map.gridPosition(loopTiming_->musicStartForDisplay(loop.start)),map.gridPosition(end)};
    for(std::size_t row=0;row<positions.size();++row){
        const auto& p=positions[row];
        const Tick values[]{p.measure,p.beat,p.grid,p.tick};
        for(std::size_t col=0;col<std::size(values);++col)state.text[Pane::musicStart+row*4+col]=std::to_string(values[col]);
    }
    return state;
}

void ProducerProperties::changeNativeSegmentLoop(std::size_t field,const std::string& value,int delta) {
    using Pane=desktop::NativeSegmentLoopProperties;
    if(field>=Pane::fieldCount)return;
    const auto input=juce::String(value);
    editLoop([&](auto& loop,const auto& segment){
        if(field==0)LoopTiming::setRepeat(loop,input,delta);
        else if(field<Pane::musicStart)LoopTiming::setClockTime(loop,field-Pane::clockStart,input,delta);
        else {
            const auto part=field-Pane::musicStart;
            loopTiming_->setMusicTime(loop,segment,part/4,part%4,input,delta);
        }
    });
}

void ProducerProperties::cancelNativeSegmentLoop() {
    loopError_.clear();
    refresh();
}

void ProducerProperties::setNativeSegmentLoopInfinite(bool infinite) {
    if(!showsSegmentLoopProperties())return;
    const auto memory=finiteLoopRepeats_.find(document_);
    const auto repeats=memory!=finiteLoopRepeats_.end()?memory->second.value.value_or(0):0;
    editLoop([&](auto& loop,const auto&){loop.repeats=infinite?UINT32_MAX:repeats;});
}

void ProducerProperties::setNativeSegmentLoopClock(bool clock) {
    editLoop([&](auto& loop,const auto&){loop.clock=clock;});
}

void ProducerProperties::resetNativeSegmentLoop() {
    editLoop([](auto& loop,const auto& segment){loop.start=0;loop.end=segment.length;});
}

void ProducerProperties::openNativeSegmentLoopTab(std::size_t tab,bool keepTabFocus) {
    if(!showsSegmentLoopProperties()||tab>=pages_.size()||pages_[tab]==1)return;
    selectPropertyTabFromNative(tab,keepTabFocus);
}

void ProducerProperties::selectPropertyTabFromNative(std::size_t tab,bool keepTabFocus) {
    const auto index=static_cast<int>(tab);
    selectPropertyTab(index);
    tabs_->onChange(index,keepTabFocus);
}

std::shared_ptr<producer::project::Document> ProducerProperties::nativeDocumentInfoDocument() const {
    if(!document_)return {};
    const auto kind=document_->kind();
    if(kind==dm::Kind::segment&&page_==4)return document_;
    if((kind==dm::Kind::container||kind==dm::Kind::toolGraph)&&page_==objectInfoPage)return document_;
    return {};
}

desktop::NativeDocumentInfoProperties::Labels ProducerProperties::nativeDocumentInfoLabels() const {
    using Pane=desktop::NativeDocumentInfoProperties;
    Pane::Labels labels{};
    labels.infoTab=static_cast<std::size_t>(std::ranges::find(pages_,page_)-pages_.begin());
    labels.arrowNavigation=tabs_->usesArrowNavigation();
    for(std::size_t i=0;i<pages_.size();++i){
        const auto index=static_cast<int>(i);
        labels.tabs.push_back({tabs_->tabCaption(index).toStdString(),tabs_->preferredTabWidth(index)});
    }
    labels.editableGuid=document_->kind()!=dm::Kind::container;
    labels.fields={TRANS("Subject").toStdString(),TRANS("Author").toStdString(),TRANS("Copyright").toStdString(),
        "Version 1","Version 2","Version 3","Version 4",TRANS("Information").toStdString()};
    labels.version=TRANS("Version").toStdString();
    labels.editGuid=TRANS("Edit GUID...").toStdString();
    labels.guid=TRANS("GUID").toStdString();
    labels.file=TRANS("File").toStdString();
    labels.scrollbar=TRANS("Vertical Scroll").toStdString();
    return labels;
}

desktop::NativeDocumentInfoProperties::State ProducerProperties::nativeDocumentInfoState() const {
    using Pane=desktop::NativeDocumentInfoProperties;
    Pane::State state;
    const auto& root=document_->root();
    state.text={dm::documentInfo(root,"USBJ"),dm::documentInfo(root,"UART"),dm::documentInfo(root,"UCOP"),
        {},{},{},{},dm::documentInfo(root,"UCMT")};
    try{
        const auto kind=document_->kind();
        const auto version=kind==dm::Kind::segment?dm::segmentVersion(root):dm::documentVersion(root).value_or(
            kind==dm::Kind::toolGraph?dm::initialToolGraphVersion:dm::initialContainerVersion);
        for(std::size_t i=0;i<version.size();++i)state.text[Pane::firstVersion+i]=std::to_string(version[i]);
    }catch(const std::exception&){
        state.validVersion=false;
        state.notice="The stored Version fields are malformed.";
    }
    if(document_->kind()==dm::Kind::container){
        if(const auto id=dm::objectIdentity(root))state.guid=guidText(*id).toStdString();
        state.file=document_->path().empty()?"Unsaved":document_->path().string();
    }
    return state;
}

void ProducerProperties::changeNativeDocumentInfo(std::size_t field,const std::string& value) {
    constexpr std::array keys{"info.USBJ","info.UART","info.UCOP","info.version1","info.version2","info.version3","info.version4","info.UCMT"};
    if(updating_||!nativeDocumentInfoDocument()||field>=keys.size())return;
    try{apply(keys[field],juce::String(value));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::openNativeDocumentInfoTab(std::size_t tab,bool keepTabFocus) {
    if(!nativeDocumentInfoDocument()||tab>=pages_.size()||pages_[tab]==page_)return;
    selectPropertyTabFromNative(tab,keepTabFocus);
}

void ProducerProperties::openNativeDocumentInfoGuid(void* owner,std::function<void()> restoreFocus) {
    const auto document=nativeDocumentInfoDocument();
    if(!document||document->kind()==dm::Kind::container||!changeGuid)return;
    const auto current=dm::objectIdentity(document->root());
    const auto finish=[safe=Reference(this),document,revision=document->revision(),
                        restore=std::move(restoreFocus)](std::optional<desktop::GuidDialogContent::Value> result){
        if(!safe)return;
        if(restore)restore();
        if(!result||document->revision()!=revision)return;
        try{
            if(safe->changeGuid(*document,*result)&&safe->changed)safe->changed();
        }catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
    };
    guidSheet_.show(owner,desktop::GuidDialogContent::title,false,finish,
        current?guidText(*current).toStdString():"No GUID",[]{
            const auto candidate=dm::newGuid();
            return desktop::GuidDialogContent::Candidate{candidate,guidText(candidate).toStdString()};
        });
}

std::optional<ProducerProperties::NativeWaveTarget> ProducerProperties::nativeWaveTarget() const {
    if(!document_)return {};
    if(!standaloneWave_&&(!dlsWaveEditor_||dlsWaveEditor_->openedPoolWave()!=dlsWave_))return {};
    return NativeWaveTarget{document_,dlsWave_,standaloneWave_};
}

std::optional<ProducerProperties::NativeWaveTarget> ProducerProperties::nativeWaveInfoTarget() const {
    return page_==dlsWaveInfoPage?nativeWaveTarget():std::nullopt;
}

std::optional<ProducerProperties::NativeWaveTarget> ProducerProperties::nativeWaveCompressionTarget() const {
    return page_==dlsWaveCompressionPage?nativeWaveTarget():std::nullopt;
}

std::optional<ProducerProperties::NativeWaveTarget> ProducerProperties::nativeWaveSampleTarget() const {
    return page_==dlsWavePage?nativeWaveTarget():std::nullopt;
}

desktop::NativeWavePropertyTabs ProducerProperties::nativeWaveTabsLabels() const {
    desktop::NativeWavePropertyTabs labels{};
    labels.count=std::min(labels.titles.size(),pages_.size());
    for(std::size_t i=0;i<labels.count;++i){
        labels.titles[i]=tabs_->tabCaption(static_cast<int>(i)).toStdString();
        labels.widths[i]=tabs_->preferredTabWidth(static_cast<int>(i));
    }
    labels.selected=static_cast<std::size_t>(tabs_->getCurrentTabIndex());
    return labels;
}

desktop::NativeWaveSampleProperties::Labels ProducerProperties::nativeWaveSampleLabels() const {
    return {nativeWaveTabsLabels(),{TRANS("Attenuation").toStdString(),TRANS("Fine Tune").toStdString(),"dB","S/Tones",
        TRANS("Root Note").toStdString(),{},TRANS("Start").toStdString(),TRANS("End").toStdString(),
        TRANS("Length").toStdString(),TRANS("Selection").toStdString()},
        {TRANS("Loop").toStdString(),TRANS("Lock").toStdString(),TRANS("Lock").toStdString(),
         TRANS("Allow Sample Truncation").toStdString(),TRANS("Allow Sample Compression").toStdString()},
        {TRANS("Loop").toStdString(),TRANS("Lock Loop Length").toStdString(),TRANS("Lock Selection Length").toStdString(),
         TRANS("Allow Sample Truncation").toStdString(),TRANS("Allow Sample Compression").toStdString()},
        {TRANS("Forward").toStdString(),TRANS("Loop and Release").toStdString()}};
}

namespace {
const producer::formats::Chunk& boundWave(const ProducerProperties::NativeWaveTarget& target){
    return target.standalone?target.document->root():dm::dlsWaveAt(target.document->root(),target.wave);
}
}

desktop::NativeWaveSampleProperties::State ProducerProperties::nativeWaveSampleState(const dm::Region* preview) const try {
    desktop::NativeWaveSampleProperties::State state;
    const auto target=nativeWaveSampleTarget();
    if(!target)return state;
    const auto& wave=boundWave(*target);
    const auto pcm=dm::inspectPcm(wave);
    const auto sample=dm::waveParameters(wave);
    const auto& displayed=preview?*preview:sample;
    const auto options=dm::dlsSamplePlayback(wave,pcm.frames).options;
    auto* editor=target->standalone?static_cast<WaveEditor*>(waveEditor_):nullptr;
    const bool editable=!target->standalone||editor;
    const bool looping=displayed.loopLength>0;
    const bool loopLocked=editor&&editor->loopLengthLocked();
    const bool selectionLocked=editor&&editor->selectionLengthLocked();
    const auto selection=editor?editor->selectionRange():WaveEditor::Selection{0,0,pcm.frames?1u:0u};
    const auto loopEnd=looping?displayed.loopStart+displayed.loopLength-1:
        static_cast<std::size_t>(target->standalone&&pcm.frames?pcm.frames-1:0);
    const auto length=looping?displayed.loopLength:static_cast<std::size_t>(target->standalone?pcm.frames:0);
    state.levels={sample.attenuation/655360.0,sample.fineTune/100.0};
    state.text={juce::String(state.levels[0],1).toStdString(),juce::String(state.levels[1],2).toStdString(),
        waveSampleNote(sample.unityNote).toStdString(),std::to_string(displayed.loopStart),std::to_string(loopEnd),
        std::to_string(length),std::to_string(selection.start),std::to_string(selection.end),std::to_string(selection.length)};
    state.enabled={editable,editable,editable,editable&&looping,editable&&looping,editable&&looping&&!loopLocked,
        editor&&pcm.frames>0,editor&&pcm.frames>0,editor&&pcm.frames>0&&!selectionLocked};
    state.checked={sample.loopLength>0,loopLocked,selectionLocked,(options&dm::dlsNoTruncation)==0,(options&dm::dlsNoCompression)==0};
    state.checkEnabled={editable&&pcm.frames>0,editable&&looping,editor&&pcm.frames>0,editor!=nullptr,editor!=nullptr};
    state.sampleLength="Sample Length: "+std::to_string(pcm.frames);
    state.available=true;
    state.standalone=target->standalone;
    state.hasEditor=editor!=nullptr;
    state.playback=sample.loopType;
    return state;
}catch(const std::exception&){
    return {};
}

void ProducerProperties::changeNativeWaveSampleNumber(desktop::NativeWaveSampleProperties::Field field,
    const std::string& text,int delta){
    using Field=desktop::NativeWaveSampleProperties::Field;
    const auto target=nativeWaveSampleTarget();
    const auto index=static_cast<std::size_t>(field);
    if(!target||index>=desktop::NativeWaveSampleProperties::fieldCount||!nativeWaveSampleState().enabled[index])return;
    try{
        const auto& wave=boundWave(*target);
        const auto frames=dm::inspectPcm(wave).frames;
        const auto input=juce::String(text);
        auto sample=dm::waveParameters(wave);
        if(field>=Field::selectionStart){
            if(!waveEditor_)return;
            const auto part=static_cast<WaveRangePart>(index-static_cast<std::size_t>(Field::selectionStart));
            const auto [first,last]=editWaveSelectionPosition(waveEditor_->selectionRange(),frames,part,input,delta,
                waveEditor_->selectionLengthLocked());
            waveEditor_->editSelection(first,last);
            return;
        }
        if(field==Field::attenuation)sample.attenuation=static_cast<decltype(sample.attenuation)>(
            std::llround(std::clamp(decimal(input,-24,96)+delta*0.1,-24.0,96.0)*655360));
        else if(field==Field::tuning)sample.fineTune=static_cast<decltype(sample.fineTune)>(
            std::llround(std::clamp(decimal(input,-120,120)+delta*0.01,-120.0,120.0)*100));
        else if(field==Field::root)sample.unityNote=waveRootNote(input,delta);
        else editWaveLoopPosition(sample,frames,static_cast<WaveRangePart>(index-static_cast<std::size_t>(Field::loopStart)),
            input,delta,waveEditor_!=nullptr,waveEditor_&&waveEditor_->loopLengthLocked());
        applyBoundWaveSample(sample);
    }catch(const std::exception&){}
}

void ProducerProperties::changeNativeWaveSampleCheck(desktop::NativeWaveSampleProperties::Check check,bool enabled){
    using Check=desktop::NativeWaveSampleProperties::Check;
    const auto target=nativeWaveSampleTarget();
    const auto index=static_cast<std::size_t>(check);
    if(!target||index>=desktop::NativeWaveSampleProperties::checkCount||!nativeWaveSampleState().checkEnabled[index])return;
    try{
        const auto& wave=boundWave(*target);
        const auto frames=dm::inspectPcm(wave).frames;
        auto sample=dm::waveParameters(wave);
        if(check==Check::loop){
            sample.loopStart=0;
            sample.loopLength=enabled?static_cast<std::uint32_t>(frames):0;
            applyBoundWaveSample(sample);
        }else if(waveEditor_){
            if(check==Check::lockLoop)waveEditor_->setLoopLengthLocked(enabled);
            else if(check==Check::lockSelection)waveEditor_->setSelectionLengthLocked(enabled);
            else{
                const auto flag=check==Check::truncation?dm::dlsNoTruncation:dm::dlsNoCompression;
                const auto options=dm::dlsSamplePlayback(wave,frames).options;
                applyBoundWaveSample(sample,enabled?options&~flag:options|flag);
            }
        }
    }catch(const std::exception&){}
}

void ProducerProperties::changeNativeWaveSampleLevel(desktop::NativeWaveSampleProperties::Field field,double value){
    using Field=desktop::NativeWaveSampleProperties::Field;
    const auto target=nativeWaveSampleTarget();
    if(!target||(field!=Field::attenuation&&field!=Field::tuning)||!std::isfinite(value)
        ||!nativeWaveSampleState().enabled[static_cast<std::size_t>(field)])return;
    try{
        auto sample=dm::waveParameters(boundWave(*target));
        if(field==Field::attenuation)sample.attenuation=static_cast<decltype(sample.attenuation)>(
            std::llround(std::clamp(value,-24.0,96.0)*655360));
        else sample.fineTune=static_cast<decltype(sample.fineTune)>(std::llround(std::clamp(value,-120.0,120.0)*100));
        applyBoundWaveSample(sample);
    }catch(const std::exception&){}
}

void ProducerProperties::changeNativeWaveSamplePlayback(unsigned mode){
    const auto target=nativeWaveSampleTarget();
    const auto start=static_cast<std::size_t>(desktop::NativeWaveSampleProperties::Field::loopStart);
    if(!target||mode>1||!nativeWaveSampleState().enabled[start])return;
    try{
        auto sample=dm::waveParameters(boundWave(*target));
        if(sample.loopType==mode)return;
        sample.loopType=mode;
        applyBoundWaveSample(sample);
    }catch(const std::exception&){}
}

void ProducerProperties::openNativeWaveSampleTab(std::size_t tab,bool keepTabFocus){
    if(nativeWaveSampleTarget()&&tab<pages_.size()&&pages_[tab]!=page_)selectPropertyTabFromNative(tab,keepTabFocus);
}

std::optional<ProducerProperties::NativeDlsPropertyTarget> ProducerProperties::nativeDlsPlaybackTarget() const {
    if(page_!=dlsSamplePage||!document_||!dlsRegion_)return {};
    return NativeDlsPropertyTarget{document_,*dlsRegion_};
}

desktop::NativeDlsPlaybackProperties::Labels ProducerProperties::nativeDlsPlaybackLabels() const {
    return {nativeWaveTabsLabels(),{TRANS("Override Wave Settings").toStdString(),TRANS("Allow Sample Truncation").toStdString(),
        TRANS("Allow Sample Compression").toStdString(),TRANS("Loop").toStdString()},
        {TRANS("Forward").toStdString(),TRANS("Loop and Release").toStdString()},
        {TRANS("Play Back:").toStdString(),TRANS("Sample Length:").toStdString(),
         TRANS("Start:").toStdString(),TRANS("Length:").toStdString()},TRANS("Sample Length").toStdString()};
}

desktop::NativeDlsPlaybackProperties::State ProducerProperties::nativeDlsPlaybackState() const try {
    const auto target=nativeDlsPlaybackTarget();
    if(!target)return {};
    const auto state=readDlsRegionPropertyValues(target->first->root(),target->second);
    if(!state)return {};
    const auto& value=state->playback;
    return {{std::to_string(value.start),std::to_string(value.length)},std::to_string(state->frames),
        true,state->overridden,state->frames>0,(value.options&dm::dlsNoTruncation)==0,(value.options&dm::dlsNoCompression)==0,
        value.length>0,value.type};
}catch(const std::exception&){
    return {};
}

void ProducerProperties::changeNativeDlsPlaybackCheck(desktop::NativeDlsPlaybackProperties::Check check,bool enabled) try {
    using Check=desktop::NativeDlsPlaybackProperties::Check;
    const auto target=nativeDlsPlaybackTarget();
    if(!target||check==Check::count)return;
    const auto state=readDlsRegionPropertyValues(target->first->root(),target->second);
    if(!state)return;
    if(check==Check::overrideWave){
        if(state->overridden!=enabled)switchBoundDlsPlaybackOverride(enabled);
        return;
    }
    if(!state->overridden)return;
    auto value=state->playback;
    if(check==Check::loop){
        if(!state->frames)return;
        if(!enabled)value.start=value.length=value.type=0;
        else if(state->wavePlayback.length){
            value.start=state->wavePlayback.start;
            value.length=state->wavePlayback.length;
            value.type=state->wavePlayback.type;
        }else value.length=static_cast<std::uint32_t>(state->frames);
    }else{
        const auto flag=check==Check::truncation?dm::dlsNoTruncation:dm::dlsNoCompression;
        value.options=enabled?value.options&~flag:value.options|flag;
    }
    applyBoundDlsPlayback(true,value);
}catch(const std::exception&){
}

void ProducerProperties::changeNativeDlsPlaybackMode(unsigned mode) try {
    const auto target=nativeDlsPlaybackTarget();
    if(!target||mode>1)return;
    const auto state=readDlsRegionPropertyValues(target->first->root(),target->second);
    if(!state||!state->overridden||!state->playback.length||state->playback.type==mode)return;
    auto value=state->playback;
    value.type=mode;
    applyBoundDlsPlayback(true,value);
}catch(const std::exception&){
}

void ProducerProperties::changeNativeDlsPlaybackNumber(std::size_t field,const std::string& text,int delta) try {
    const auto target=nativeDlsPlaybackTarget();
    if(!target||field>1)return;
    const auto state=readDlsRegionPropertyValues(target->first->root(),target->second);
    if(!state||!state->overridden||!state->playback.length)return;
    auto value=state->playback;
    const auto input=juce::String(text);
    const auto frames=static_cast<Tick>(state->frames);
    if(field==0)value.start=waveSamplePosition(input,0,frames-value.length,delta);
    else value.length=waveSamplePosition(input,1,frames-value.start,delta);
    applyBoundDlsPlayback(true,value);
}catch(const std::exception&){
}

void ProducerProperties::openNativeDlsPlaybackTab(std::size_t tab,bool keepTabFocus){
    if(nativeDlsPlaybackTarget()&&tab<pages_.size()&&pages_[tab]!=page_)selectPropertyTabFromNative(tab,keepTabFocus);
}

std::optional<ProducerProperties::NativeDlsPropertyTarget> ProducerProperties::nativeDlsRegionTarget() const {
    if(page_!=dlsRegionPage||!document_||!dlsRegion_)return {};
    return NativeDlsPropertyTarget{document_,*dlsRegion_};
}

desktop::NativeDlsRegionProperties::Labels ProducerProperties::nativeDlsRegionLabels() const {
    return {nativeWaveTabsLabels(),{TRANS("Phase Group ID").toStdString(),TRANS("Master").toStdString(),
        TRANS("Multichannel").toStdString(),TRANS("Attenuation").toStdString(),TRANS("Fine Tune").toStdString(),
        TRANS("Root Note").toStdString()},{TRANS("Left (or Mono)").toStdString(),TRANS("Right").toStdString()},
        TRANS("Wave Channel").toStdString(),TRANS("Override Wave Settings").toStdString()};
}

desktop::NativeDlsRegionProperties::State ProducerProperties::nativeDlsRegionState() const try {
    const auto target=nativeDlsRegionTarget();
    if(!target)return {};
    const auto values=readDlsRegionPropertyValues(target->first->root(),target->second);
    if(!values)return {};
    const auto& link=values->link;
    const auto& sample=values->sample;
    const auto& wave=values->defaults;
    const auto phase=link.phaseGroup!=0;
    const auto attenuation=sample.attenuation/655360.0;
    const auto tuning=sample.fineTune/100.0;
    const auto channel=link.channel<=2?(link.channel==2?TRANS("Right"):TRANS("Left (or Mono)")):
        "Mask "+juce::String::toHexString(static_cast<juce::int64>(link.channel));
    return {{std::to_string(std::max<int>(1,link.phaseGroup)),waveSampleNote(sample.unityNote).toStdString(),
             juce::String(attenuation,1).toStdString(),juce::String(tuning,2).toStdString()},
        {phase,(link.options&dm::dlsPhaseMaster)!=0,(link.options&dm::dlsMultichannel)!=0,
         dlsRegionPendingOverrides_[0]||(values->hasSample&&sample.attenuation!=wave.attenuation),
         dlsRegionPendingOverrides_[1]||(values->hasSample&&sample.fineTune!=wave.fineTune),
         dlsRegionPendingOverrides_[2]||(values->hasSample&&sample.unityNote!=wave.unityNote)},
        {attenuation,tuning},link.channel,channel.toStdString(),true};
}catch(const std::exception&){
    return {};
}

void ProducerProperties::changeNativeDlsRegionCheck(desktop::NativeDlsRegionProperties::Check check,bool enabled) try {
    using Check=desktop::NativeDlsRegionProperties::Check;
    const auto target=nativeDlsRegionTarget();
    if(!target||check==Check::count)return;
    const auto state=readDlsRegionPropertyValues(target->first->root(),target->second);
    if(!state)return;
    if(check==Check::phase){
        editBoundDlsWaveLink([enabled](auto& value){
            value.phaseGroup=enabled?1:0;
            if(!enabled)value.options=static_cast<std::uint16_t>(value.options&~dm::dlsPhaseMaster);
        });
    }else if(check==Check::master||check==Check::multichannel){
        if(check==Check::master&&!state->link.phaseGroup)return;
        const auto flag=check==Check::master?dm::dlsPhaseMaster:dm::dlsMultichannel;
        editBoundDlsWaveLink([enabled,flag](auto& value){
            value.options=static_cast<std::uint16_t>((value.options&~flag)|(enabled?flag:0));
            if(enabled&&flag==dm::dlsMultichannel&&!value.channel)value.channel=1;
        });
    }else{
        const auto index=static_cast<std::size_t>(check)-static_cast<std::size_t>(Check::attenuation);
        dlsRegionPendingOverrides_[index]=enabled;
        if(!enabled)editBoundDlsRegionSample([&](auto& value){
            if(check==Check::attenuation)value.attenuation=state->defaults.attenuation;
            else if(check==Check::tuning)value.fineTune=state->defaults.fineTune;
            else value.unityNote=state->defaults.unityNote;
        });
    }
}catch(const std::exception&){
}

void ProducerProperties::changeNativeDlsRegionField(desktop::NativeDlsRegionProperties::Field field,const std::string& text,int delta) try {
    using Field=desktop::NativeDlsRegionProperties::Field;
    const auto state=nativeDlsRegionState();
    if(!state.available||field==Field::count)return;
    const auto input=juce::String(text);
    if(field==Field::phase&&state.checked[0]){
        const auto entered=static_cast<std::uint16_t>(std::clamp<Tick>(integer(input,1,65535)+delta,1,65535));
        editBoundDlsWaveLink([entered](auto& link){link.phaseGroup=entered;});
    }else if(field==Field::root&&state.checked[5]){
        const auto note=waveRootNote(input,delta);
        editBoundDlsRegionSample([note](auto& sample){sample.unityNote=note;});
    }else if(field==Field::attenuation&&state.checked[3]){
        changeNativeDlsRegionLevel(field,decimal(input,-24,96));
    }else if(field==Field::tuning&&state.checked[4]){
        changeNativeDlsRegionLevel(field,decimal(input,-120,120));
    }
}catch(const std::exception&){
}

void ProducerProperties::changeNativeDlsRegionLevel(desktop::NativeDlsRegionProperties::Field field,double value){
    using Field=desktop::NativeDlsRegionProperties::Field;
    const auto state=nativeDlsRegionState();
    if(!state.available||!std::isfinite(value))return;
    if(field==Field::attenuation&&state.checked[3]){
        const auto attenuation=static_cast<std::int32_t>(std::lround(std::clamp(value,-24.0,96.0)*655360));
        editBoundDlsRegionSample([attenuation](auto& sample){sample.attenuation=attenuation;});
    }else if(field==Field::tuning&&state.checked[4]){
        const auto tuning=static_cast<std::int16_t>(std::lround(std::clamp(value,-120.0,120.0)*100));
        editBoundDlsRegionSample([tuning](auto& sample){sample.fineTune=tuning;});
    }
}

void ProducerProperties::changeNativeDlsRegionChannel(unsigned channel){
    const auto state=nativeDlsRegionState();
    if(!state.available||!state.checked[2]||channel<1||channel>2||state.channel==channel)return;
    editBoundDlsWaveLink([channel](auto& link){link.channel=channel;});
}

void ProducerProperties::openNativeDlsRegionTab(std::size_t tab,bool keepTabFocus){
    if(nativeDlsRegionTarget()&&tab<pages_.size()&&pages_[tab]!=page_)selectPropertyTabFromNative(tab,keepTabFocus);
}

std::optional<ProducerProperties::NativeMotifTarget> ProducerProperties::nativeMotifTarget() const {
    if((page_!=motifPage&&page_!=motifPage+1)||!document_||!motifIndex_)return {};
    return NativeMotifTarget{document_,*motifIndex_};
}

desktop::NativeMotifProperties::Labels ProducerProperties::nativeMotifLabels() const {
    auto tabs=nativeWaveTabsLabels();
    tabs.captionInset=7;
    tabs.top=9;
    return {std::move(tabs),TRANS("Motif Name:").toStdString(),TRANS("Motif Name").toStdString(),
        TRANS("Length:").toStdString(),"Motif Length in Measures",TRANS("Measure(s)").toStdString(),
        TRANS("Reset Variation Order on Play").toStdString(),TRANS("Start Time").toStdString(),
        "Repeats:","Motif Repeats",TRANS("Infinite").toStdString(),TRANS("Loop Points").toStdString(),
        TRANS("Reset Loop to Entire Motif").toStdString(),{"Bar","Beat","Grid","Tick"},
        {"Start at","Start:","End:"},{"Motif Start","Motif Loop Start","Motif Loop End"}};
}

desktop::NativeMotifProperties::State ProducerProperties::nativeMotifState() const {
    using Pane=desktop::NativeMotifProperties;
    const auto target=nativeMotifTarget();
    if(!target)return {};
    const auto motif=readBoundMotif(*target->first,target->second);
    const auto settings=motif.motif.value_or(dm::StyleMotifSettings{});
    const MotifTiming timing(motif);
    Pane::State state{motif.name,std::to_string(motif.settings.measures),std::to_string(motifFiniteRepeats_),{},
        motif.resetVariationOnPlay,settings.repeats==UINT32_MAX,settings.repeats>0};
    for(std::size_t row=0;row<state.positions.size();++row){
        const auto values=timing.position(settings,row);
        std::ranges::transform(values,state.positions[row].begin(),[](auto value){return std::to_string(value);});
    }
    return state;
}

void ProducerProperties::changeNativeMotifName(const std::string& name){
    if(page_!=motifPage)return;
    editMotif("Motif Properties",[&](auto& root,auto index){
        const auto motif=dm::inspectStyle(root).patterns.at(index);
        dm::changeStylePattern(root,index,name,motif.settings);
    });
}

void ProducerProperties::changeNativeMotifResetOrder(bool reset){
    if(page_==motifPage)editMotif("Motif Variation Order",[reset](auto& root,auto index){dm::setStyleVariationReset(root,index,reset);});
}

void ProducerProperties::editNativeMotifSettings(const char* label,const std::function<void(dm::StyleMotifSettings&)>& edit){
    if(!nativeMotifTarget()&&!nativeMotifBoundaryTarget())return;
    editMotif(label,[&](auto& root,auto index){
        const auto motif=dm::inspectStyle(root).patterns.at(index);
        auto settings=motif.motif.value_or(dm::StyleMotifSettings{});
        edit(settings);
        dm::changeStyleMotifSettings(root,index,settings);
    });
}

void ProducerProperties::changeNativeMotifInfinite(bool enabled){
    if(page_==motifPage+1)editNativeMotifSettings("Motif Infinite Loop",[&](auto& settings){
        settings.repeats=enabled?UINT32_MAX:motifFiniteRepeats_;
    });
}

void ProducerProperties::resetNativeMotifLoop(){
    if(page_==motifPage+1)editNativeMotifSettings("Reset Motif Loop",[](auto& settings){
        if(settings.repeats>0)settings.loopStart=settings.loopEnd=0;
    });
}

void ProducerProperties::changeNativeMotifRepeats(const std::string& text,int delta){
    if(page_==motifPage+1)editNativeMotifSettings("Motif Repeats",[&](auto& settings){
        if(settings.repeats!=UINT32_MAX)settings.repeats=motifRepeatCount(juce::String(text),delta);
    });
}

void ProducerProperties::changeNativeMotifTime(std::size_t row,std::size_t column,
    const desktop::NativeMotifProperties::Position& values,int delta){
    using Pane=desktop::NativeMotifProperties;
    const auto target=nativeMotifTarget();
    if(!target||row>=Pane::timeRows||column>=Pane::columns||page_!=(row==0?motifPage:motifPage+1))return;
    editNativeMotifSettings(row==0?"Motif Start":"Motif Loop Points",[&](auto& settings){
        if(row!=0&&settings.repeats==0)return;
        const MotifTiming timing(readBoundMotif(*target->first,target->second));
        std::array<juce::String,Pane::columns> entered;
        std::ranges::transform(values,entered.begin(),[](const auto& value){return juce::String(value);});
        timing.apply(settings,row,column,entered,delta);
    });
}

void ProducerProperties::openNativeMotifLength(void* owner,std::function<void()> restoreFocus){
    if(page_==motifPage&&nativeMotifTarget())showMotifLengthDialog(owner,std::move(restoreFocus));
}

void ProducerProperties::openNativeMotifTab(std::size_t tab,bool keepTabFocus){
    if((nativeMotifTarget()||nativeMotifBoundaryTarget())&&tab<pages_.size()&&pages_[tab]!=page_)
        selectPropertyTabFromNative(tab,keepTabFocus);
}

std::optional<ProducerProperties::NativeMotifTarget> ProducerProperties::nativeMotifBoundaryTarget() const {
    if(page_!=motifPage+2||!document_||!motifIndex_)return {};
    return NativeMotifTarget{document_,*motifIndex_};
}

std::optional<ProducerProperties::NativePatternTrackTarget> ProducerProperties::nativePatternTrackPatternTarget() const {
    if(!document_||!showsPatternTrackProperties()||page_!=patternTrackPatternPage)return {};
    return NativePatternTrackTarget{document_,patternTrackPart_->first};
}

desktop::NativePatternTrackPatternProperties::Labels ProducerProperties::nativePatternTrackPatternLabels() const {
    auto tabs=nativeWaveTabsLabels();
    tabs.top=9;
    return {std::move(tabs),{TRANS("Pattern Name:").toStdString(),TRANS("Length:").toStdString(),TRANS("Measure(s)").toStdString(),
        "Time Signature and Grid:"},TRANS("Pattern Name").toStdString(),TRANS("Reset Variation Order on Play").toStdString()};
}

desktop::NativePatternTrackPatternProperties::State ProducerProperties::nativePatternTrackPatternState() const {
    desktop::NativePatternTrackPatternProperties::State result;
    const auto target=nativePatternTrackPatternTarget();
    if(!target)return result;
    try{
        const auto style=dm::inspectStyle(dm::patternTrackAt(target->first->root(),target->second));
        const auto& pattern=style.patterns.at(0);
        const auto length=juce::String(pattern.settings.measures);
        const auto& meter=pattern.settings.meter;
        const auto time=juce::String(meter.beats)+"/"+juce::String(meter.denominator);
        result={pattern.name,length.toStdString(),time.toStdString(),
            TRANS("Pattern Length: %s measures").replaceFirstOccurrenceOf("%s",length).toStdString(),
            TRANS("Pattern Time Signature and Grid: %s, %s grids per beat").replaceFirstOccurrenceOf("%s",time)
                .replaceFirstOccurrenceOf("%s",juce::String(meter.grids)).toStdString(),
            {static_cast<int>(meter.grids),static_cast<int>(meter.denominator)},pattern.resetVariationOnPlay,true,{}};
    }catch(const std::exception& e){result.notice=e.what();}
    return result;
}

void ProducerProperties::changeNativePatternTrackName(const std::string& name){
    editPatternTrack(patternTrackPatternPage,"Pattern Track Name",[&](auto& payload){
        const auto style=dm::inspectStyle(payload);
        dm::changeStylePattern(payload,0,name,style.patterns.at(0).settings);
    });
}

void ProducerProperties::changeNativePatternTrackResetOrder(bool reset){
    editPatternTrack(patternTrackPatternPage,"Pattern Track Reset Variation Order",[reset](auto& payload){
        dm::setStyleVariationReset(payload,0,reset);
    });
}

void ProducerProperties::openNativePatternTrackLayout(bool length,void* owner,std::function<void()> restoreFocus){
    if(nativePatternTrackPatternTarget())showPatternTrackLayoutDialog(length,owner,std::move(restoreFocus));
}

void ProducerProperties::openNativePatternTrackTab(std::size_t tab,bool keepTabFocus){
    if(showsPatternTrackProperties()&&tab<pages_.size()&&pages_[tab]!=page_)selectPropertyTabFromNative(tab,keepTabFocus);
}

std::optional<ProducerProperties::NativePatternTrackPartTarget> ProducerProperties::nativePatternTrackPartTarget() const {
    if(!document_||!showsPatternTrackProperties()||page_!=patternTrackPartPage)return {};
    return NativePatternTrackPartTarget{document_,*patternTrackPart_};
}

desktop::NativePatternTrackPartProperties::Labels ProducerProperties::nativePatternTrackPartLabels() const {
    auto tabs=nativeWaveTabsLabels();
    tabs.top=9;
    return {std::move(tabs),{"PChannel","Low inversion boundary","High inversion boundary"},
        {TRANS("Part Name").toStdString(),TRANS("PChannel Name").toStdString()},
        {TRANS("Inversion Boundaries").toStdString(),TRANS("Variations").toStdString(),TRANS("Default Play Mode").toStdString(),
         TRANS("Note Color").toStdString()},
        {TRANS("Name:").toStdString(),"PChannel:",TRANS("Low:").toStdString(),TRANS("High:").toStdString(),
         TRANS("Lock ID:").toStdString(),TRANS("Play:").toStdString()},
        {TRANS("Length").toStdString(),TRANS("Part Settings...").toStdString(),TRANS("Unselected...").toStdString(),
         TRANS("Selected...").toStdString()},TRANS("Set automatically based on existing notes").toStdString()};
}

desktop::NativePatternTrackPartProperties::State ProducerProperties::nativePatternTrackPartState() const {
    using Pane=desktop::NativePatternTrackPartProperties;
    Pane::State state;
    const auto target=nativePatternTrackPartTarget();
    if(!target)return state;
    try{
        const auto [track,reference]=target->second;
        const auto style=dm::inspectStyle(dm::patternTrackAt(target->first->root(),track));
        const auto& pattern=style.patterns.at(0);
        if(reference>=pattern.parts.size()){
            state.notice=TRANS("Select a Pattern Part.").toStdString();
            return state;
        }
        const auto& ref=pattern.parts[reference];
        const auto& part=style.parts.at(ref.part);
        const auto channel=ref.pchannel.value_or(ref.logicalPart);
        state.available=true;
        state.numericChannel=channel<0xfffffffcu;
        state.renameChannel=state.numericChannel&&bool(timeline_->renamePChannel);
        state.automatic=part.inversion.automatic;
        state.names[Pane::name]=ref.name.value_or(part.name);
        if(state.numericChannel){
            state.numbers[Pane::channel]=std::to_string(static_cast<std::uint64_t>(channel)+1);
            if(timeline_->pchannelName)state.names[Pane::channelName]=timeline_->pchannelName(channel).toStdString();
            if(state.names[Pane::channelName].empty())state.names[Pane::channelName]=state.numbers[Pane::channel];
        }else state.numbers[Pane::channel]="Broadcast";
        state.numbers[Pane::inversionLow]=inversionPitchName(part.inversion.range.low).toStdString();
        state.numbers[Pane::inversionHigh]=inversionPitchName(part.inversion.range.high).toStdString();
        const auto meter=juce::String(part.meter.beats)+"/"+juce::String(part.meter.denominator);
        state.meter=TRANS("Time Sig:  %s").replaceFirstOccurrenceOf("%s",meter).toStdString();
        state.length=TRANS("Length: %s Bar(s)").replaceFirstOccurrenceOf("%s",juce::String(part.measures)).toStdString();
        state.lengthTooltip=TRANS("Pickup %s, Extension %s Bars").replaceFirstOccurrenceOf("%s",juce::String(part.extraBars.pickup?1:0))
            .replaceFirstOccurrenceOf("%s",juce::String(part.extraBars.extension)).toStdString();

        auto& lock=state.selections[Pane::lock];
        lock={static_cast<int>(ref.variationLock)+1,TRANS("Variation Lock ID").toStdString(),{},{{1,TRANS("None").toStdString()}}};
        std::bitset<256> locks;
        for(const auto& other:pattern.parts)locks.set(other.variationLock);
        bool offered=false;
        for(std::size_t i=1;i<locks.size();++i){
            if(locks[i])lock.options.push_back({static_cast<int>(i)+1,std::to_string(i)});
            else if(!offered){lock.options.push_back({static_cast<int>(i)+1,std::to_string(i)+"-create"});offered=true;}
        }
        auto& order=state.selections[Pane::order];
        order.selected=static_cast<int>(ref.variationMode)+1;
        order.title=TRANS("Variation Play Order").toStdString();
        order.caption="Unknown ("+std::to_string(ref.variationMode)+")";
        for(const auto& [id,caption]:patternPartVariationModes)order.options.push_back({static_cast<int>(id)+1,TRANS(caption).toStdString()});
        auto& mode=state.selections[Pane::playMode];
        const bool fixed=part.playMode<=2;
        mode.selected=fixed?1:static_cast<int>(part.playMode)+1;
        mode.title=TRANS("Default Play Mode").toStdString();
        mode.caption="Unknown ("+std::to_string(part.playMode)+")";
        for(const auto& [id,caption]:patternPartPlayModes)mode.options.push_back({static_cast<int>(id)+1,TRANS(caption).toStdString()});
        auto& level=state.selections[Pane::chordLevel];
        level.selected=static_cast<int>(fixed?part.playMode:ref.subChordLevel)+1;
        level.title=fixed?"Fixed reference":"Chord Level";
        level.caption="Chord Level "+std::to_string(level.selected);
        if(fixed)level.options={{1,TRANS("Absolute").toStdString()},{2,TRANS("to Key").toStdString()},{3,TRANS("to Chord Root").toStdString()}};
        else for(int i=4;i>0;--i)level.options.push_back({i,"Chord Level "+std::to_string(i)});
        for(auto& selection:state.selections){
            const auto option=std::ranges::find(selection.options,selection.selected,&Pane::Option::id);
            if(option!=selection.options.end())selection.caption=option->name;
        }
    }catch(const std::exception& e){state={};state.notice=e.what();}
    return state;
}

void ProducerProperties::changeNativePatternTrackPartNumber(desktop::NativePatternTrackPartProperties::Number field,
    const std::string& text,int delta){
    using Pane=desktop::NativePatternTrackPartProperties;
    const auto target=nativePatternTrackPartTarget();
    if(!target||field==Pane::numberCount)return;
    try{
        const auto [track,reference]=target->second;
        const auto style=dm::inspectStyle(dm::patternTrackAt(target->first->root(),track));
        const auto& ref=style.patterns.at(0).parts.at(reference);
        if(field==Pane::channel){
            if(ref.pchannel.value_or(ref.logicalPart)<0xfffffffcu)changePatternTrackPartChannel(juce::String(text),delta);
            return;
        }
        auto inversion=style.parts.at(ref.part).inversion;
        if(inversion.automatic)return;
        const auto pitch=parseInversionPitch(juce::String(text));
        if(!pitch)return;
        auto candidate=inversion;
        if(field==Pane::inversionHigh){
            candidate.range.high=static_cast<std::uint8_t>(std::clamp(*pitch+delta,12,127));
            candidate.range.low=std::min(candidate.range.low,static_cast<std::uint8_t>(candidate.range.high-12));
        }else{
            candidate.range.low=static_cast<std::uint8_t>(std::clamp(*pitch+delta,0,115));
            candidate.range.high=std::max(candidate.range.high,static_cast<std::uint8_t>(candidate.range.low+12));
        }
        if(candidate!=inversion)changePatternTrackPartInversion(candidate);
    }catch(const std::exception& e){if(failure)failure(e.what());}
}

void ProducerProperties::changeNativePatternTrackPartText(desktop::NativePatternTrackPartProperties::Text field,const std::string& text){
    using Pane=desktop::NativePatternTrackPartProperties;
    const auto state=nativePatternTrackPartState();
    if(!state.available||field==Pane::textCount||state.names[field]==text)return;
    if(field==Pane::name)renamePatternTrackPart(text);
    else if(state.renameChannel){
        const auto value=std::stoull(state.numbers[Pane::channel]);
        renamePatternTrackChannel(static_cast<std::uint32_t>(value-1),juce::String(text));
    }
}

void ProducerProperties::changeNativePatternTrackPartChoice(desktop::NativePatternTrackPartProperties::Choice field,int id){
    using Pane=desktop::NativePatternTrackPartProperties;
    const auto state=nativePatternTrackPartState();
    if(!state.available||field==Pane::choiceCount||id<=0||id==state.selections[field].selected)return;
    const auto& selection=state.selections[field];
    if(std::ranges::find(selection.options,id,&Pane::Option::id)==selection.options.end())return;
    const auto value=static_cast<std::uint8_t>(id-1);
    if(field==Pane::lock||field==Pane::order){
        changePatternTrackPartVariation(field==Pane::lock,value);
    }else if(field==Pane::playMode||state.selections[Pane::playMode].selected==1)changePatternTrackPartMode(value);
    else changePatternTrackPartChordLevel(value);
}

void ProducerProperties::changeNativePatternTrackPartAutomatic(bool enabled){
    const auto target=nativePatternTrackPartTarget();
    if(!target)return;
    try{
        const auto [track,reference]=target->second;
        const auto style=dm::inspectStyle(dm::patternTrackAt(target->first->root(),track));
        auto inversion=style.parts.at(style.patterns.at(0).parts.at(reference).part).inversion;
        if(inversion.automatic!=enabled){inversion.automatic=enabled;changePatternTrackPartInversion(inversion);}
    }catch(const std::exception& e){if(failure)failure(e.what());}
}

void ProducerProperties::openNativePatternTrackPartAction(desktop::NativePatternTrackPartProperties::Button button,void* owner,
    std::function<void()> restoreFocus){
    using Pane=desktop::NativePatternTrackPartProperties;
    if(!nativePatternTrackPartTarget())return;
    if(button==Pane::details)openPatternTrackPart();
    else if(button==Pane::length)showPatternPartLengthDialog(owner,std::move(restoreFocus));
    else if(button==Pane::unselectedColour||button==Pane::selectedColour)
        showPatternNoteColourDialog(button==Pane::selectedColour?dm::StyleNoteColour::selected:dm::StyleNoteColour::unselected,
            owner,std::move(restoreFocus));
}

desktop::NativeWaveInfoProperties::Labels ProducerProperties::nativeWaveInfoLabels() const {
    desktop::NativeWaveInfoProperties::Labels labels{};
    labels.tabs=nativeWaveTabsLabels();
    labels.pcmFields={TRANS("Sample Rate").toStdString(),TRANS("Sample Size").toStdString(),TRANS("Length").toStdString()};
    labels.pcmCaptions={TRANS("Sample Rate:").toStdString(),TRANS("Sample Size:").toStdString(),TRANS("Length:").toStdString()};
    labels.editGuid=TRANS("Edit GUID").toStdString();
    return labels;
}

desktop::NativeWaveInfoProperties::State ProducerProperties::nativeWaveInfoState() const try {
    desktop::NativeWaveInfoProperties::State state;
    const auto target=nativeWaveInfoTarget();
    if(!target)return state;
    const auto& root=target->document->root();
    const auto& wave=target->standalone?root:dm::dlsWaveAt(root,target->wave);
    const auto pcm=dm::inspectPcm(wave);
    for(std::size_t i=0;i<state.text.size();++i)
        state.text[i]=dm::dlsWaveInfo(wave,static_cast<dm::DlsWaveInfoField>(i));
    state.pcm={std::to_string(pcm.sampleRate),std::to_string(pcm.bits),std::to_string(pcm.frames)};
    state.available=true;
    state.canEditGuid=!target->standalone;
    return state;
}catch(const std::exception&){
    return {};
}

void ProducerProperties::changeNativeWaveInfo(std::size_t field,const std::string& value) {
    if(field<4&&nativeWaveInfoTarget())changeWaveInfo(static_cast<dm::DlsWaveInfoField>(field),value);
}

void ProducerProperties::openNativeWaveInfoTab(std::size_t tab,bool keepTabFocus) {
    if(nativeWaveInfoTarget()&&tab<pages_.size()&&pages_[tab]!=page_)selectPropertyTabFromNative(tab,keepTabFocus);
}

void ProducerProperties::openNativeWaveInfoGuid(void* owner,std::function<void()> restoreFocus) {
    const auto target=nativeWaveInfoTarget();
    if(!owner||!target||target->standalone)return;
    const auto document=target->document;
    const auto wave=target->wave;
    try{
        const auto current=dm::objectIdentity(dm::dlsWaveAt(document->root(),wave));
        const auto finish=[safe=Reference(this),document,wave,revision=document->revision(),
                            restore=std::move(restoreFocus)](std::optional<desktop::GuidDialogContent::Value> result){
            if(!safe)return;
            if(restore)restore();
            if(!result||document->revision()!=revision)return;
            try{
                if(document->apply("DLS Wave GUID",[&](auto& root){dm::setDlsWaveGuid(root,wave,*result);})
                    &&safe->changed)safe->changed();
            }catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
        };
        guidSheet_.show(owner,desktop::GuidDialogContent::title,false,finish,
            current?guidText(*current).toStdString():"No GUID",[]{
                const auto candidate=dm::newGuid();
                return desktop::GuidDialogContent::Candidate{candidate,guidText(candidate).toStdString()};
            });
    }catch(const std::exception& e){if(failure)failure(e.what());}
}

desktop::NativeWaveCompressionProperties::Labels ProducerProperties::nativeWaveCompressionLabels() const {
    return {nativeWaveTabsLabels(),{TRANS("Compressed").toStdString(),TRANS("Streaming").toStdString(),
        TRANS("Don't pre-roll").toStdString()},
        {TRANS("Type:").toStdString(),TRANS("Attributes:").toStdString(),TRANS("File Size").toStdString(),
         TRANS("Compression Ratio").toStdString(),TRANS("Decompressed Start:").toStdString(),
         TRANS("Read Ahead:").toStdString(),TRANS("samples").toStdString(),"ms"},
        {TRANS("Type").toStdString(),TRANS("Attributes").toStdString()},
        {TRANS("File Size").toStdString(),TRANS("Compression Ratio").toStdString(),TRANS("Read Ahead samples").toStdString()},
        TRANS("No authoring codec available for this Wave.").toStdString(),TRANS("No valid compression").toStdString(),
        "Load the Wave in chunks for playback.","DLS pool Wave streaming is unavailable."};
}

desktop::NativeWaveCompressionProperties::State ProducerProperties::nativeWaveCompressionState() const try {
    desktop::NativeWaveCompressionProperties::State state;
    const auto target=nativeWaveCompressionTarget();
    if(!target)return state;
    const auto& root=target->document->root();
    const auto& wave=target->standalone?root:dm::dlsWaveAt(root,target->wave);
    const auto pcm=dm::inspectPcm(wave);
    dm::WaveStreaming settings;
    state.canStream=target->standalone&&waveEditor_;
    try{settings=dm::waveStreaming(wave);}
    catch(const std::exception&){state.canStream=false;}
    const auto milliseconds=settings.readAhead/10000;
    // The pool tab uses whole kHz, while the standalone tab follows the playback rate.
    const auto frames=target->standalone?std::ceil(static_cast<long double>(settings.readAhead)*pcm.sampleRate/10000000)
        :static_cast<long double>(milliseconds)*(pcm.sampleRate/1000);
    const auto shown=frames>=static_cast<long double>(INT64_MAX)?INT64_MAX:static_cast<std::int64_t>(frames);
    state.size=std::to_string(pcm.frames*pcm.blockAlign)+" bytes";
    state.codec=target->standalone?"No codec available":"CCITT A-Law";
    state.readAhead=std::to_string(milliseconds);
    state.sampleCount=std::to_string(shown)+" samples";
    state.available=true;
    state.standalone=target->standalone;
    state.streaming=settings.enabled;
    state.noPreroll=settings.noPreroll;
    return state;
}catch(const std::exception&){
    return {};
}

void ProducerProperties::changeNativeWaveStreaming(bool changePreroll,bool enabled) {
    if(!standaloneWave_||!waveEditor_||!nativeWaveCompressionTarget())return;
    try{
        auto settings=dm::waveStreaming(document_->root());
        if(changePreroll&&!settings.enabled)return;
        auto& value=changePreroll?settings.noPreroll:settings.enabled;
        if(value==enabled)return;
        value=enabled;
        waveEditor_->setStreaming(settings);
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::changeNativeWaveReadAhead(const std::string& input,int delta) {
    if(!standaloneWave_||!waveEditor_||!nativeWaveCompressionTarget())return;
    try{
        auto settings=dm::waveStreaming(document_->root());
        if(!settings.enabled)return;
        constexpr auto maximum=INT64_MAX/10000;
        const auto milliseconds=std::clamp(integer(juce::String(input),0,maximum)+delta,Tick{0},maximum);
        const auto readAhead=milliseconds*10000;
        if(readAhead==settings.readAhead)return;
        settings.readAhead=readAhead;
        waveEditor_->setStreaming(settings);
    }catch(const std::exception&){}
    refresh();
}

void ProducerProperties::openNativeWaveCompressionTab(std::size_t tab,bool keepTabFocus) {
    if(nativeWaveCompressionTarget()&&tab<pages_.size()&&pages_[tab]!=page_)selectPropertyTabFromNative(tab,keepTabFocus);
}

std::shared_ptr<producer::project::Document> ProducerProperties::nativeSegmentBoundaryDocument() const {
    return page_==17&&document_&&document_->kind()==dm::Kind::segment&&tabs_->usesSegmentStyle()?document_:nullptr;
}

desktop::NativeSegmentBoundaryProperties::Labels ProducerProperties::nativeSegmentBoundaryLabels() const {
    desktop::NativeSegmentBoundaryProperties::Labels labels;
    labels.boundaryTab=static_cast<std::size_t>(std::ranges::find(pages_,17)-pages_.begin());
    for(std::size_t i=0;i<pages_.size();++i){
        const auto index=static_cast<int>(i);
        labels.tabs.push_back({tabs_->tabCaption(index).toStdString(),tabs_->preferredTabWidth(index)});
    }
    labels.performance=TRANS("Performance Boundary").toStdString();
    labels.modeTitle=labels.performance;
    labels.marker=TRANS("Start at next marker").toStdString();
    labels.useDefault=TRANS("Use Segment's Default").toStdString();
    labels.align=TRANS("Align Options").toStdString();
    labels.timing=TRANS("Timing").toStdString();
    labels.scrollbar=TRANS("Vertical Scroll").toStdString();
    for(const auto& mode:boundaryModes)labels.modes.push_back(TRANS(mode.name).toStdString());
    labels.alignOptions={TRANS("at any Time").toStdString(),TRANS("on any Grid").toStdString(),
        TRANS("on any Beat").toStdString(),TRANS("on any Barline").toStdString()};
    labels.cutOffOptions={TRANS("Don't Cut Off").toStdString(),TRANS("Don't Cut Off Secondary Segs").toStdString(),
        TRANS("Cut Off (Regenerate 2ndary Segs)").toStdString()};
    labels.timingOptions={TRANS("Quick Response").toStdString(),TRANS("After Prepare Time").toStdString()};
    return labels;
}

desktop::NativeSegmentBoundaryProperties::Labels ProducerProperties::nativeMotifBoundaryLabels() const {
    auto labels=nativeSegmentBoundaryLabels();
    labels.boundaryTab=static_cast<std::size_t>(std::ranges::find(pages_,motifPage+2)-pages_.begin());
    labels.motif=true;
    labels.modeTitle=TRANS("Motif Performance Boundary").toStdString();
    labels.markerFallback="If no markers, start:";
    labels.modes.clear();
    for(const auto& mode:motifBoundaryModes)labels.modes.emplace_back(mode.name);
    return labels;
}

desktop::NativeSegmentBoundaryProperties::State ProducerProperties::nativeMotifBoundaryState() const {
    desktop::NativeSegmentBoundaryProperties::State state;
    const auto target=nativeMotifBoundaryTarget();
    if(!target)return state;
    const auto motif=readBoundMotif(*target->first,target->second);
    const auto flags=motif.motif.value_or(dm::StyleMotifSettings{}).resolution;
    const auto mode=std::ranges::find(motifBoundaryModes,flags&motifBoundaryMask,&BoundaryMode::flags);
    const auto align=std::ranges::find(alignOptions,flags&dm::validStartMask);
    const auto cutOff=std::ranges::find(cutOffFlags,flags&dm::segmentInvalidationMask);
    state.name=motif.name;
    state.modeCaption=mode!=std::end(motifBoundaryModes)?mode->name:TRANS("Stored boundary").toStdString();
    if(mode!=std::end(motifBoundaryModes))state.mode=static_cast<int>(mode-std::begin(motifBoundaryModes));
    if(align!=alignOptions.end())state.alignment=static_cast<int>(align-alignOptions.begin());
    if(cutOff!=cutOffFlags.end())state.cutOff=static_cast<int>(cutOff-cutOffFlags.begin());
    state.marker=(flags&dm::triggerMarker)!=0;
    state.useDefault=(flags&dm::triggerDefault)!=0;
    state.timing=(flags&dm::triggerAfterPrepare)!=0?1:0;
    state.markerEnabled=true;
    state.modeEnabled=!state.useDefault;
    state.alignmentEnabled=state.modeEnabled&&(flags&dm::triggerAlign)!=0;
    state.alignmentExplanation=alignExplanation.toStdString();
    return state;
}

void ProducerProperties::changeNativeMotifBoundary(desktop::NativeSegmentBoundaryProperties::Field field,int value){
    using Field=desktop::NativeSegmentBoundaryProperties::Field;
    if(!nativeMotifBoundaryTarget()||value<0)return;
    const auto state=nativeMotifBoundaryState();
    const auto index=static_cast<std::size_t>(value);
    const auto applyFlags=[this](const char* title,std::uint32_t mask,std::uint32_t flags){
        editNativeMotifSettings(title,[=](auto& settings){settings.resolution=(settings.resolution&~mask)|flags;});
    };
    switch(field){
        case Field::marker:
            if(value<=1)applyFlags("Motif Play Marker",dm::triggerMarker,value?dm::triggerMarker:0);
            break;
        case Field::useDefault:
            if(value<=1)applyFlags("Motif Default Boundary",dm::triggerDefault,value?dm::triggerDefault:0);
            break;
        case Field::mode:
            if(state.modeEnabled&&index<std::size(motifBoundaryModes)){
                const auto mode=motifBoundaryModes[index].flags;
                applyFlags("Motif Performance Boundary",motifBoundaryMask|(mode&dm::triggerAlign?0:dm::validStartMask),mode);
            }
            break;
        case Field::alignment:
            if(state.alignmentEnabled&&index<alignOptions.size())applyFlags("Motif Align Options",dm::validStartMask,alignOptions[index]);
            break;
        case Field::cutOff:
            if(index<cutOffFlags.size())applyFlags("Motif Cut Off",dm::segmentInvalidationMask,cutOffFlags[index]);
            break;
        case Field::timing:
            if(value<=1)applyFlags("Motif Timing",dm::triggerAfterPrepare,value?dm::triggerAfterPrepare:0);
            break;
    }
}

desktop::NativeSegmentBoundaryProperties::State ProducerProperties::nativeSegmentBoundaryState() const {
    desktop::NativeSegmentBoundaryProperties::State state;
    const auto flags=document_->segment().resolution;
    const auto boundary=flags&dm::segmentBoundaryMask;
    const auto mode=flags&(dm::segmentBoundaryMask|dm::triggerAlign|dm::unsupportedSegmentBoundaryMask);
    const auto entry=std::ranges::find(boundaryModes,mode,&BoundaryMode::flags);
    const bool aligned=(flags&dm::triggerAlign)!=0;
    const auto validStart=flags&dm::validStartMask;
    const auto valid=std::ranges::find(alignOptions,validStart);
    const auto cutOff=std::ranges::find(cutOffFlags,flags&dm::segmentInvalidationMask);
    state.name=document_->name();
    if(entry!=std::end(boundaryModes)){
        state.mode=static_cast<int>(entry-std::begin(boundaryModes));
        state.modeCaption=TRANS(entry->name).toStdString();
    }else state.modeCaption="Preserved: "+std::to_string(mode);
    state.modeEnabled=!(flags&dm::unsupportedSegmentBoundaryMask)&&dm::validQueueTiming(flags)&&std::popcount(boundary)<=1;
    if(aligned&&valid!=alignOptions.end())state.alignment=static_cast<int>(valid-alignOptions.begin());
    if(cutOff!=cutOffFlags.end())state.cutOff=static_cast<int>(cutOff-cutOffFlags.begin());
    state.timing=(flags&dm::triggerAfterPrepare)!=0?1:0;
    state.marker=(flags&dm::triggerMarker)!=0;
    state.useDefault=(flags&dm::triggerDefault)!=0;
    state.markerEnabled=state.modeEnabled&&!aligned&&!(mode&dm::triggerQueue);
    state.alignmentEnabled=state.modeEnabled&&aligned&&(validStart==0||state.alignment>=0);
    state.alignmentExplanation=aligned&&validStart==0?"By Boundary (saved)":alignExplanation.toStdString();
    if(state.cutOff<0)state.notice="This document has conflicting Cut Off flags.";
    else if(!state.modeEnabled)state.notice="This document has an advanced or conflicting boundary setting.";
    return state;
}

void ProducerProperties::changeNativeSegmentBoundary(desktop::NativeSegmentBoundaryProperties::Field field,int value) {
    if(updating_||!nativeSegmentBoundaryDocument()||value<0)return;
    using Field=desktop::NativeSegmentBoundaryProperties::Field;
    const auto state=nativeSegmentBoundaryState();
    const auto index=static_cast<std::size_t>(value);
    const char* key=nullptr;
    auto flags=static_cast<std::uint32_t>(value);
    switch(field){
        case Field::marker:
            if(state.markerEnabled&&value<=1)key="boundary.marker";
            break;
        case Field::useDefault:
            break;
        case Field::mode:
            if(state.modeEnabled&&index<std::size(boundaryModes)){key="boundary.mode";flags=boundaryModes[index].flags;}
            break;
        case Field::alignment:
            if(state.alignmentEnabled&&index<alignOptions.size()){key="boundary.validStart";flags=alignOptions[index];}
            break;
        case Field::cutOff:
            if(state.cutOff>=0&&index<cutOffFlags.size()){key="boundary.invalidation";flags=cutOffFlags[index];}
            break;
        case Field::timing:
            if(value<=1)key="boundary.prepare";
            break;
    }
    if(!key)return;
    try{apply(key,juce::String(flags));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::openNativeSegmentBoundaryTab(std::size_t tab,bool keepTabFocus) {
    if(!nativeSegmentBoundaryDocument()||tab>=pages_.size()||pages_[tab]==17)return;
    selectPropertyTabFromNative(tab,keepTabFocus);
}

std::shared_ptr<producer::project::Document> ProducerProperties::nativeSegmentOverviewDocument() const {
    return page_==0&&document_&&document_->kind()==dm::Kind::segment&&!bandAddress_?document_:nullptr;
}

desktop::NativeSegmentOverviewProperties::Labels ProducerProperties::nativeSegmentOverviewLabels() const {
    using Pane=desktop::NativeSegmentOverviewProperties;
    Pane::Labels labels;
    labels.segmentTab=static_cast<std::size_t>(std::ranges::find(pages_,0)-pages_.begin());
    labels.arrowNavigation=tabs_->usesArrowNavigation();
    for(std::size_t i=0;i<pages_.size();++i){
        const auto index=static_cast<int>(i);
        labels.tabs.push_back({tabs_->tabCaption(index).toStdString(),tabs_->preferredTabWidth(index)});
    }
    labels.name=TRANS("Name").toStdString();
    labels.length=TRANS("Length").toStdString();
    labels.start=TRANS("Start Time").toStdString();
    labels.startAt=TRANS("Start at").toStdString();
    labels.meterGroup=TRANS("Use TimeSig of Track Group").toStdString();
    labels.extend=TRANS("Extend Primary TimeSig").toStdString();
    labels.embeddedAudioPath=TRANS("Play on new instance of embedded audiopath").toStdString();
    labels.tempo=TRANS("Initial Tempo").toStdString();
    labels.scrollbar=TRANS("Vertical Scroll").toStdString();
    constexpr std::array positions{"Bar","Beat","Grid","Tick"};
    for(std::size_t i=0;i<positions.size();++i){
        labels.positions[i]=TRANS(juce::String(positions[i])).toStdString();
        labels.inputs[i]=std::string("Start ")+positions[i];
        labels.increase[i]="Increase "+labels.inputs[i];
        labels.decrease[i]="Decrease "+labels.inputs[i];
    }
    labels.inputs[Pane::startFields]=TRANS("Time Signature Track Group").toStdString();
    labels.increase[Pane::startFields]=TRANS("Increase Time Signature Track Group").toStdString();
    labels.decrease[Pane::startFields]=TRANS("Decrease Time Signature Track Group").toStdString();
    return labels;
}

desktop::NativeSegmentOverviewProperties::State ProducerProperties::nativeSegmentOverviewState() const {
    const auto& segment=document_->segment();
    const auto length=dm::SegmentLengthModel(segment).initial();
    const auto start=displayedSegmentStart(segment,dm::segmentPropertyMeter(segment));
    return {.name=document_->name(),
        .length=length.milliseconds?desktop::formatSegmentClock(*length.milliseconds):
            std::to_string(length.measures)+(length.measures==1?" Bar":" Bars"),
        .tempo=juce::String(music::TempoMap(segment.tempos).bpmAt(0),2).toStdString(), .error=startError_.toStdString(),
        .numbers={std::to_string(start.measure),std::to_string(start.beat),std::to_string(start.grid),std::to_string(start.tick),
            std::to_string(segment.propertyMeterGroup)},
        .timingEditable=segmentTimingEditable_, .extend=segment.extendPrimaryTimeSignature,
        .hasEmbeddedAudioPath=dm::embeddedAudioPath(document_->root())!=nullptr,
        .useEmbeddedAudioPath=dm::enabledEmbeddedAudioPath(document_->root())!=nullptr};
}

void ProducerProperties::changeNativeSegmentOverviewText(bool name,const std::string& value) {
    if(updating_||!nativeSegmentOverviewDocument())return;
    try{apply(name?"name":"initialTempo",juce::String(value));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::changeNativeSegmentOverviewNumber(std::size_t field,const std::string& value,int delta) {
    using Pane=desktop::NativeSegmentOverviewProperties;
    if(field>=Pane::numberFields)return;
    const auto text=juce::String(value);
    if(field<Pane::startFields)submitStart(field,text,delta);
    else editStartOption("Segment Time Signature Track Group",[&](auto& root){
        dm::setSegmentPropertyMeterGroup(root,static_cast<unsigned>(std::clamp<Tick>(integer(text,1,32)+delta,1,32)));
    });
}

void ProducerProperties::cancelNativeSegmentOverview() {
    if(!nativeSegmentOverviewDocument())return;
    startError_.clear();
    refresh();
}

void ProducerProperties::setNativeSegmentOverviewExtend(bool enabled) {
    editStartOption("Extend Primary Time Signature",[&](auto& root){dm::setExtendPrimaryTimeSignature(root,enabled);});
}

void ProducerProperties::setNativeSegmentOverviewAudioPath(bool enabled) {
    editStartOption("Use Embedded AudioPath",[&](auto& root){dm::setEmbeddedAudioPathEnabled(root,enabled);},false);
}

void ProducerProperties::openNativeSegmentOverviewLength(void* owner,std::function<void()> restoreFocus) {
    const auto document=nativeSegmentOverviewDocument();
    if(!document||!segmentTimingEditable_)return;
    lengthDialog_=std::make_unique<desktop::SegmentLengthDialog>(document->root());
    if(!lengthDialog_->show(owner,[safe=Reference(this),document,restore=std::move(restoreFocus)](const auto& choice){
        if(!safe||!safe->segmentTimingEditable_||safe->document_!=document)return;
        if(choice)try{
            if(document->apply("Segment Length",[&](auto& root){dm::setSegmentLength(root,*choice);})&&safe->changed)
                safe->changed();
        }catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
        if(restore)restore();
    }))lengthDialog_.reset();
}

void ProducerProperties::openNativeSegmentOverviewTab(std::size_t tab,bool keepTabFocus) {
    if(!nativeSegmentOverviewDocument()||tab>=pages_.size()||pages_[tab]==0)return;
    selectPropertyTabFromNative(tab,keepTabFocus);
}

std::optional<ProducerProperties::NativeRowsPage> ProducerProperties::nativeRowsPage() const {
    if(document_&&bandAddress_&&page_==bandDetailsPage)return NativeRowsPage::bandDetails;
    if(document_){
        if(page_==containerPage&&(embeddedContainer_||document_->kind()==dm::Kind::container))return NativeRowsPage::namedObject;
        if(page_==toolGraphPage&&document_->kind()==dm::Kind::toolGraph)return NativeRowsPage::namedObject;
        if(page_==objectInfoPage&&embeddedContainer_)return NativeRowsPage::embeddedContainerInfo;
    }
    if(!document_||document_->kind()!=dm::Kind::segment||bandAddress_)return {};
    if(page_==12&&timeline_)return NativeRowsPage::mute;
    if(page_==chordMapPage&&timeline_)return NativeRowsPage::chordMapReference;
    if(page_==17&&!tabs_->usesSegmentStyle())return NativeRowsPage::boundary;
    if(page_==paramObjectPage&&timeline_)return NativeRowsPage::parameterObject;
    if(page_==trackFlagsPage&&timeline_&&!usesTrackPropertiesPanel()&&!showsPatternTrackProperties())return NativeRowsPage::trackPlay;
    if(page_==sequencePartPage&&timeline_)return NativeRowsPage::sequencePart;
    if(page_!=5||usesTrackPropertiesPanel()||showsPatternTrackProperties())return {};
    return NativeRowsPage::track;
}

std::shared_ptr<producer::project::Document> ProducerProperties::nativeRowsDocument() const {
    return document_;
}

desktop::NativePropertyRows::Labels ProducerProperties::nativeRowsLabels(bool allowTabless) const {
    desktop::NativePropertyRows::Labels labels;
    labels.scrollbar=TRANS("Vertical Scroll").toStdString();
    if(allowTabless&&!tabs_->isVisible())return labels;
    labels.selectedTab=static_cast<std::size_t>(std::ranges::find(pages_,page_)-pages_.begin());
    labels.arrowNavigation=tabs_->usesArrowNavigation();
    if(page_==paramObjectPage&&showsParameterTrackProperties())labels.bottomInset=5;
    if(page_==containerPage)labels.filesAction=TRANS("Add/Remove Files...").toStdString();
    if(page_==chordMapPage)labels.referenceCaption=TRANS("Chordmap:").toStdString();
    if(page_==sequencePartPage)labels.sequencePart=desktop::NativePropertyRows::SequencePartLabels{
        {TRANS("Name:").toStdString(),"PChannel:"},{TRANS("Name").toStdString(),"PChannel"},
        TRANS("Extra Bars").toStdString(),TRANS("Change").toStdString(),TRANS("Change Extra Bars").toStdString()};
    for(std::size_t i=0;i<pages_.size();++i){
        const auto index=static_cast<int>(i);
        labels.tabs.push_back({tabs_->tabCaption(index).toStdString(),tabs_->preferredTabWidth(index)});
    }
    return labels;
}

desktop::NativePropertyRows::State ProducerProperties::nativeRowsState(NativeRowsPage page) const {
    if(page==NativeRowsPage::fallback)return nativeFallbackRows_;
    desktop::NativePropertyRows::State state;
    if(page==NativeRowsPage::namedObject||page==NativeRowsPage::embeddedContainerInfo){
        state.firstRowY=8;
        const auto* embedded=embeddedContainer_?dm::embeddedContainer(document_->root()):nullptr;
        if(embeddedContainer_&&!embedded)return state;
        if(page==NativeRowsPage::embeddedContainerInfo){
            const auto id=dm::objectIdentity(*embedded);
            state.rows={{"object.id",TRANS("GUID").toStdString(),id?guidText(*id).toStdString():std::string{}, {},false},
                {"object.file",TRANS("File").toStdString(),document_->path().empty()?"Unsaved":document_->path().string(),{},false}};
        }else{
            const auto name=embedded?dm::documentName(*embedded):document_->name();
            state.rows={{"object.name",TRANS("Name").toStdString(),name,{},!embedded||document_->kind()==dm::Kind::segment}};
            state.restoreDraftOnEscape=true;
            state.focusFilesOnActivation=embedded!=nullptr;
        }
        return state;
    }
    if(page==NativeRowsPage::bandDetails){
        state.firstRowY=3;
        state.track=bandInstrument_;
        using Choice=desktop::NativePropertyRows::Choice;
        const auto localized=[](const char* text){return TRANS(juce::String(text)).toStdString();};
        const std::vector<Choice> yesNo{{"0",localized("No")},{"1",localized("Yes")}};
        const auto add=[&](const char* key,const char* title,std::string value,std::vector<Choice> choices={}){
            state.rows.push_back({key,localized(title),std::move(value),std::move(choices)});
        };
        try{
            const auto band=dm::inspectBand(dm::bandAt(document_->root(),*bandAddress_));
            if(bandInstrument_<band.instruments.size()){
                const auto& instrument=band.instruments[bandInstrument_];
                add("band.program","Program (1-128)",std::to_string((instrument.patch&127)+1));
                add("band.msb","Bank MSB",std::to_string((instrument.patch>>16)&127));
                add("band.lsb","Bank LSB",std::to_string((instrument.patch>>8)&127));
                add("band.drums","Percussion",instrument.patch&0x80000000u?"1":"0",yesNo);
                add("band.keys","DLS Download Keys",music::keyRanges(instrument.keys));
                add("band.transpose","Transpose (semitones)",std::to_string(instrument.transpose.value_or(0)));
                add("band.bankEnabled","Apply Bank",instrument.flags&2?"1":"0",yesNo);
            }
            add("band.name","Band Name",band.name);
            if(bandAddress_->segmentEvent()){
                const auto events=dm::inspectBands(document_->root());
                const auto event=std::ranges::find(events,*bandAddress_,&dm::BandEvent::address);
                if(event!=events.end()){
                    add("band.logical","Logical Time (ticks)",std::to_string(event->logical));
                    add("band.physical","Physical Time (ticks)",std::to_string(event->physical));
                }
            }
        }catch(const std::exception& e){state.notice=e.what();}
        return state;
    }
    const auto& segment=document_->segment();
    if(page==NativeRowsPage::chordMapReference){
        const auto* ref=timeline_->selectedChordMapRef();
        if(!ref){
            state.notice="Insert a Chordmap reference in the first measure.";
            return state;
        }
        const auto& source=ref->source;
        desktop::NativePropertyRows::Row row{"chordmap.source",TRANS("Chordmap").toStdString(),{}};
        if(source.assigned())row.unlistedChoiceCaption=source.name.empty()?source.filename:source.name;
        const auto choices=chordMapSources?chordMapSources(*document_):std::vector<ChordMapChoice>{};
        for(std::size_t index=0;index<choices.size();++index){
            const auto& [candidate,caption]=choices[index];
            const auto key=std::to_string(index+1);
            row.choices.push_back({key,caption.toStdString()});
            if(source.identity?source.identity==candidate.identity:
                source.assigned()&&source.filename==candidate.filename)row.value=key;
        }
        state.rows.push_back(std::move(row));
        return state;
    }
    if(page==NativeRowsPage::mute){
        state.restoreDraftOnEscape=true;
        const auto* track=timeline_?timeline_->selectedMuteTrack():nullptr;
        if(!track)return state;
        state.track=track->index;
        if(!track->issue.empty()){
            state.notice=track->issue;
            return state;
        }
        state.notice="Click to mute a beat. Option-click to select its event. Enter a PChannel, Mute, or Original as the destination.";
        state.rows.push_back({"mute.show",TRANS("Show PChannel").toStdString(),
            std::to_string(static_cast<std::uint64_t>(timeline_->selectedMuteChannel())+1)});
        if(const auto* event=timeline_->selectedMute()){
            state.rows.push_back({"mute.time",TRANS("Position (M:B:T)").toStdString(),
                position(dm::trackMeter(segment,track->index),event->time).toStdString()});
            state.rows.push_back({"mute.channel",TRANS("Source PChannel").toStdString(),std::to_string(static_cast<std::uint64_t>(event->channel)+1)});
            const auto target=event->target==music::mutedChannel?"Mute":event->target==event->channel?"Original":
                std::to_string(static_cast<std::uint64_t>(event->target)+1);
            state.rows.push_back({"mute.target",TRANS("Destination").toStdString(),target});
        }
        return state;
    }
    if(page==NativeRowsPage::sequencePart){
        if(const auto part=selectedSequencePart()){
            state.track=part->track;
            state.sequencePart=desktop::NativePropertyRows::SequencePart{
                part->name,std::to_string(static_cast<std::uint64_t>(part->channel)+1),
                std::to_string(part->pickupBars)+(part->pickupBars==1?" Pickup Bar":" Pickup Bars"),
                std::to_string(part->extensionBars)+(part->extensionBars==1?" Extension Bar":" Extension Bars")};
        }
        return state;
    }
    if(page==NativeRowsPage::trackPlay){
        state.firstRowY=8;
        if(const auto setting=simpleTrackPlayState()){
            state.track=setting->first;
            const auto play=setting->second;
            state.rows.push_back({"track.playEnabled",TRANS("Enable Play").toStdString(),play?"1":"0",
                {{"0",TRANS("No").toStdString()},{"1",TRANS("Yes").toStdString()}}});
        }
        return state;
    }
    if(page==NativeRowsPage::parameterObject){
        const auto* track=timeline_->selectedParamTrack();
        if(!track)return state;
        state.track=track->index;
        if(!track->issue.empty()){
            state.notice=track->issue;
            return state;
        }
        if(const auto readouts=parameterDmoObjectReadouts()){
            state.parameterObjectReadouts=true;
            state.rows={{"param.target",TRANS("Object:").toStdString(),readouts->first.toStdString(),{},false},
                {"param.channels","PChannels:",readouts->second.toStdString(),{},false}};
            return state;
        }
        if(const auto* object=timeline_->selectedParamObject()){
            const auto& target=object->target;
            const auto* lane=timeline_->selectedParamLane();
            if(!lane||!dm::velocityParameter(target,*lane))
                state.notice="This target is saved. Playback supports the built-in Velocity Tool.";
            const auto name=target.objectClass==dm::velocityToolClass?juce::String("Velocity Tool"):
                "Class "+juce::String::toHexString(target.objectClass.data(),static_cast<int>(target.objectClass.size()),0);
            const auto channel=target.channel==dm::paramAllChannels?juce::String("All"):juce::String(static_cast<juce::int64>(target.channel)+1);
            const auto address="0x"+juce::String::toHexString(target.stage)+" / "+juce::String(target.buffer)+" / "+juce::String(target.index);
            state.rows={{"param.target",TRANS("Object").toStdString(),name.toStdString(),{},false},
                {"param.channels","PChannels",channel.toStdString(),{},false},
                {"param.address",TRANS("Stage / Buffer / Object Index").toStdString(),address.toStdString(),{},false},
                {"param.clock",TRANS("Time Format").toStdString(),
                    target.timeFormat==dm::paramTimeMusic?"Music":target.timeFormat==dm::paramTimeReference?"Reference":"Unknown",{},false}};
        }else state.notice="Right-click the strip and choose Add New Parameter.";
        state.rows.push_back({"param.add",TRANS("Add Velocity Target (PChannel)").toStdString(),
            std::to_string(static_cast<std::uint64_t>(timeline_->newNoteChannel())+1)});
        return state;
    }
    if(page==NativeRowsPage::track){
        const auto track=std::ranges::find(segment.tracks,propertyTrack(),&dm::TrackInfo::index);
        if(track==segment.tracks.end())state.notice="Select a track or Part.";
        else{
            state.track=track->index;
            const bool parameter=lastKind_==Timeline::Selection::parameter;
            if(showsStyleTrackProperties()||parameter||(sequenceTrackTabs_&&std::has_single_bit(track->groups))){
                state.singleTrackGroup=desktop::NativePropertyRows::SingleTrackGroup{
                    TRANS("Track Group Assignment").toStdString(),TRANS("Track Group:").toStdString(),parameter,sequenceTrackTabs_};
                state.notice=parameter?"(Parameter Control Tracks can belong to only a\nsingle Track Group at any given time.)":
                    sequenceTrackTabs_?"(Only one Track Group can be assigned at a time.)":
                    "(Style Tracks can belong to only a single Track Group at any given time.)";
                std::vector<desktop::NativePropertyRows::Choice> choices;
                for(int group=1;group<=32;++group){
                    const auto value=std::to_string(group);
                    choices.push_back({value,value});
                }
                state.rows.push_back({"groups",TRANS("Track Group").toStdString(),
                    track->groups?groups(track->groups).toStdString():"None",std::move(choices),true});
            }else{
                state.notice=track->name+" track";
                state.rows.push_back({"groups",TRANS("Track Groups (1-32)").toStdString(),groups(track->groups).toStdString(),
                    {},track->classId!=dm::scriptTrackClass});
            }
        }
        return state;
    }

    using Choice=desktop::NativePropertyRows::Choice;
    const auto option=[](std::uint32_t flags,const char* name) -> Choice {
        return {std::to_string(flags),TRANS(juce::String(name)).toStdString()};
    };
    const auto add=[&](const char* field,const char* title,std::uint32_t value,std::vector<Choice> items,bool enabled=true){
        auto text=std::to_string(value);
        if(std::ranges::find(items,text,&Choice::value)==items.end())
            items.push_back({text,TRANS("Preserved: ").toStdString()+text});
        state.rows.push_back({field,TRANS(juce::String(title)).toStdString(),std::move(text),std::move(items),enabled});
    };
    const auto flags=segment.resolution;
    const auto boundary=flags&(dm::segmentBoundaryMask|dm::triggerAlign);
    const bool aligned=(boundary&dm::triggerAlign)!=0;
    const bool editable=!(flags&dm::unsupportedSegmentBoundaryMask)&&dm::validQueueTiming(flags)&&
        std::popcount(boundary&dm::segmentBoundaryMask)<=1;
    state.notice=editable?"Used when a launch selects the saved boundary.":"This document has an advanced or conflicting boundary setting.";
    std::vector<Choice> modes;
    for(const auto& mode:boundaryModes)modes.push_back(option(mode.flags,mode.name));
    add("boundary.mode","Boundary",boundary|(flags&dm::unsupportedSegmentBoundaryMask),std::move(modes),editable);
    add("boundary.marker","Start at Next Play Marker",(flags&dm::triggerMarker)!=0,{option(0,"Off"),option(1,"On")},
        editable&&!aligned&&!(boundary&dm::triggerQueue));
    if(aligned)
        add("boundary.validStart","Valid Start",flags&dm::validStartMask,
            {option(0,"By Boundary"),option(dm::triggerValidTick,"Time"),option(dm::triggerValidGrid,"Grid"),
             option(dm::triggerValidBeat,"Beat"),option(dm::triggerValidBar,"Barline")},editable);
    add("boundary.prepare","Timing",(flags&dm::triggerAfterPrepare)!=0,{option(0,"Quick Response"),option(1,"After Prepare Time")});
    const auto cutOff=flags&dm::segmentInvalidationMask;
    add("boundary.invalidation","Invalidation",cutOff,
        {option(dm::triggerNoInvalidate,"Don't Cut Off"),option(dm::triggerInvalidatePrimary,"Don't Cut Off Secondary Segs"),
         option(0,"Cut Off (Regenerate Secondary Segs)")},std::ranges::find(cutOffFlags,cutOff)!=cutOffFlags.end());
    return state;
}

void ProducerProperties::changeNativeRow(NativeRowsPage page,const std::string& key,const std::string& value) {
    if(updating_||(page==NativeRowsPage::fallback?!nativeFallbackRowsAvailable():nativeRowsPage()!=page))return;
    const auto state=nativeRowsState(page);
    const auto row=std::ranges::find(state.rows,key,&desktop::NativePropertyRows::Row::key);
    if(row==state.rows.end()||!row->enabled)return;
    if(!row->choices.empty()&&std::ranges::find(row->choices,value,&desktop::NativePropertyRows::Choice::value)==row->choices.end())return;
    try{
        if(page==NativeRowsPage::chordMapReference){
            const auto choices=chordMapSources?chordMapSources(*document_):std::vector<ChordMapChoice>{};
            const auto index=juce::String(value).getIntValue();
            if(index>0&&static_cast<std::size_t>(index)<=choices.size())
                timeline_->editChordMapReference(choices[static_cast<std::size_t>(index-1)].first);
        }else apply(key,juce::String(value));
    }
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::openNativeRowsTab(std::size_t tab,bool keepTabFocus) {
    if((!nativeRowsPage()&&!nativeFallbackRowsAvailable())||tab>=pages_.size()||pages_[tab]==page_)return;
    selectPropertyTabFromNative(tab,keepTabFocus);
}

bool ProducerProperties::showsNativeStyleSeed() const noexcept {
    return page_==styleSeedPage&&showsStyleTrackProperties()&&document_!=nullptr;
}

desktop::NativeStyleSeedProperties::Labels ProducerProperties::nativeStyleSeedLabels() const {
    return {nativeRowsLabels(),TRANS("Enable").toStdString(),TRANS("Generate New Seed").toStdString(),
        TRANS("Edit Seed...").toStdString()};
}

desktop::NativeStyleSeedProperties::State ProducerProperties::nativeStyleSeedState() const {
    if(!showsNativeStyleSeed())return {};
    const auto track=timeline_->selectedStyleTrack();
    if(!track)return {};
    const auto seed=dm::styleTrackSeed(document_->root(),*track);
    return {true,seed.enabled,document_->root().find("LIST","sply")==nullptr};
}

void ProducerProperties::changeNativeStyleSeedEnabled(bool enabled) {
    if(showsNativeStyleSeed())updateStyleSeed({},enabled);
}

void ProducerProperties::generateNativeStyleSeed() {
    const auto state=nativeStyleSeedState();
    if(state.seedEnabled&&state.editable)generateStyleSeed();
}

void ProducerProperties::openNativeStyleSeedTab(std::size_t index,bool keepTabFocus) {
    if(!showsNativeStyleSeed()||index>=pages_.size()||pages_[index]==page_)return;
    selectPropertyTabFromNative(index,keepTabFocus);
}

std::optional<ProducerProperties::ChordTrackKeyTarget> ProducerProperties::nativeChordTrackKeyTarget() const {
    if(!document_||!timeline_||!chordTrackTabs_||page_!=chordKeyPage)return {};
    if(const auto* track=timeline_->selectedChordTrack())return ChordTrackKeyTarget{document_,track->index};
    return {};
}

desktop::NativeChordTrackKeyProperties::Labels ProducerProperties::nativeChordTrackKeyLabels() const {
    return {nativeRowsLabels(),{"Key Root","Key Signature",TRANS(juce::String::fromUTF8("Key Root (0–23)")).toStdString(),
        TRANS("Key Scale (hex)").toStdString()},
        {"Increase Key Root","Decrease Key Root","Increase Key Signature","Decrease Key Signature"},
        {TRANS("Key Signature Sharps").toStdString(),TRANS("Key Signature Flats").toStdString()},
        "Track Key Scale",TRANS("On").toStdString(),TRANS("Off").toStdString()};
}

desktop::NativeChordTrackKeyProperties::State ProducerProperties::nativeChordTrackKeyState() const {
    if(!nativeChordTrackKeyTarget())return {};
    return trackPropertiesPanel_->nativeKeyState();
}

void ProducerProperties::editNativeChordTrackKey(std::size_t field,const std::string& value,int delta) {
    if(updating_||!nativeChordTrackKeyTarget())return;
    if(field<2)trackPropertiesPanel_->editNativeKeyNumber(field,juce::String(value),delta);
    else if(field<4)try{apply(field==2?"chord.keyRoot":"chord.keyScale",juce::String(value));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::changeNativeChordTrackKeySpelling(bool flats) {
    if(!updating_&&nativeChordTrackKeyTarget())trackPropertiesPanel_->changeNativeKeySpelling(flats);
}

void ProducerProperties::toggleNativeChordTrackKeyTone(unsigned note) {
    if(!updating_&&nativeChordTrackKeyTarget())toggleTrackKeyScaleTone(note);
}

void ProducerProperties::openNativeChordTrackKeyTab(std::size_t index,bool keepTabFocus) {
    if(!nativeChordTrackKeyTarget()||index>=pages_.size()||pages_[index]==page_)return;
    selectPropertyTabFromNative(index,keepTabFocus);
}

std::optional<ProducerProperties::TimingTarget> ProducerProperties::nativeTimingTarget() const {
    if(!document_||!timeline_||page_!=3||document_->kind()!=dm::Kind::segment)return {};
    using Kind=desktop::NativeTimingProperties::Kind;
    if(lastKind_==Timeline::Selection::tempo)return TimingTarget{document_,Kind::tempo};
    if(lastKind_==Timeline::Selection::meter)return TimingTarget{document_,Kind::meter};
    return {};
}

desktop::NativeTimingProperties::Labels ProducerProperties::nativeTimingLabels(desktop::NativeTimingProperties::Kind kind) const {
    const auto meter=kind==desktop::NativeTimingProperties::Kind::meter;
    return {kind,tabs_->tabCaption(0).toStdString(),TRANS("Vertical Scroll").toStdString(),
        (TRANS("Tempo")+TRANS(":")).toStdString(),
        TRANS("Time Signature:").toStdString(),TRANS("Change Time Signature").toStdString(),TRANS("None").toStdString(),
        tabs_->preferredTabWidth(0),meter?std::array<std::string,4>{TRANS("Measure").toStdString(),{},{},{}}:
            std::array{TRANS("Tempo").toStdString(),TRANS("Measure").toStdString(),TRANS("Beat").toStdString(),TRANS("Tick").toStdString()}};
}

desktop::NativeTimingProperties::State ProducerProperties::nativeTimingState(desktop::NativeTimingProperties::Kind kind) {
    desktop::NativeTimingProperties::State state;
    if(kind==desktop::NativeTimingProperties::Kind::meter){
        if(const auto ref=timeline_->selectedMeter()){
            const auto position=dm::trackMeter(document_->segment(),ref->track).position(ref->meter.time);
            state.values[0]=std::to_string(position.measure);
            state.meter.emplace(ref->meter.beats,ref->meter.denominator,ref->meter.grids);
            state.enabled=true;
        }
        return state;
    }
    const auto ref=timeline_->selectedTempo();
    const bool showEntry=ref&&tempoEntryText_&&tempoEntryText_->document==document_.get()&&
        tempoEntryText_->track==ref->track&&tempoEntryText_->index==ref->index&&tempoEntryText_->bpm==ref->tempo.bpm;
    if(!showEntry)tempoEntryText_.reset();
    if(ref){
        const auto position=dm::trackMeter(document_->segment(),ref->track).position(ref->tempo.time);
        state.values={(showEntry?tempoEntryText_->text:juce::String(ref->tempo.bpm,2)).toStdString(),
            std::to_string(position.measure),std::to_string(position.beat),std::to_string(position.tick)};
        state.enabled=true;
    }else state.values[0]=TRANS("None").toStdString();
    return state;
}

void ProducerProperties::changeNativeTiming(desktop::NativeTimingProperties::Kind kind,std::size_t index,
    const std::string& input,int delta) {
    if(updating_)return;
    const auto target=nativeTimingTarget();
    if(!target||target->second!=kind)return;
    const auto meter=kind==desktop::NativeTimingProperties::Kind::meter;
    constexpr std::array tempoFields{"tempo.bpm","tempo.measure","tempo.beat","tempo.tick"};
    if(index>=(meter?1:tempoFields.size()))return;
    const auto state=nativeTimingState(kind);
    if(!state.enabled)return;
    auto value=juce::String(input);
    if(delta!=0){
        if(!meter&&index==0)value=juce::String(std::clamp(std::trunc(juce::String(state.values[0]).getDoubleValue())+delta,1.0,1000.0),2);
        else value=juce::String(std::clamp<juce::int64>(value.getLargeIntValue()+delta,!meter&&index==3?0:1,INT32_MAX));
    }
    try{apply(meter?"meter.measure":tempoFields[index],value);}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::openNativeTimingMeter(void* owner,std::function<void()> restoreFocus) {
    const auto target=nativeTimingTarget();
    if(target&&target->second==desktop::NativeTimingProperties::Kind::meter)showMeterDialog(owner,std::move(restoreFocus));
}

Timeline* ProducerProperties::nativeSwitchPointView() const {
    return page_==patternSwitchPage&&showsPatternSwitchProperties()?static_cast<Timeline*>(timeline_):nullptr;
}

desktop::NativeSwitchPointProperties::Labels ProducerProperties::nativeSwitchPointLabels() const {
    return {tabs_->tabCaption(0).toStdString(),TRANS("Vertical Scroll").toStdString(),"Variations",
        "The selected marker(s) belongs to the following variation(s)",TRANS("Trigger only with Chord Change").toStdString(),
        {TRANS("Enter").toStdString(),TRANS("Exit").toStdString(),TRANS("Enter Trigger only with Chord Change").toStdString(),
            TRANS("Exit Trigger only with Chord Change").toStdString()},tabs_->preferredTabWidth(0)};
}

desktop::NativeSwitchPointProperties::State ProducerProperties::nativeSwitchPointState() const {
    if(auto* timeline=nativeSwitchPointView())return switchPointState(timeline->selectedPatternSwitches());
    return {};
}

void ProducerProperties::changeNativeSwitchPoint(std::size_t index,bool enabled) {
    if(updating_)return;
    auto* timeline=nativeSwitchPointView();
    if(!timeline)return;
    auto points=timeline->selectedPatternSwitches();
    if(editSwitchPointSelection(points,index,enabled))timeline->editPatternSwitches(points);
}

std::optional<ProducerProperties::PatternVariationTarget> ProducerProperties::nativePatternVariationTarget() const {
    if(!document_)return {};
    if(page_==patternNoteVariationsPage)return PatternVariationTarget{document_,PatternVariationKind::note};
    if(page_==patternCurveVariationsPage&&timeline_)return PatternVariationTarget{document_,PatternVariationKind::curve};
    return {};
}

desktop::NativePatternVariationProperties::State ProducerProperties::nativePatternVariationState(PatternVariationKind kind) const {
    if(kind==PatternVariationKind::curve)return {timeline_->selectedPatternCurveVariations(),{}};
    if(const auto selected=selectedPatternNote()){
        const auto pitch=juce::String(NotePanel::pitchNames[selected->pitch%12])+" "+juce::String(selected->pitch/12);
        return {selected->note.variations,(pitch+" belongs to the following variation(s)").toStdString()};
    }
    return {};
}

void ProducerProperties::changeNativePatternVariations(PatternVariationKind kind,std::uint32_t mask) {
    if(updating_)return;
    const auto target=nativePatternVariationTarget();
    if(!target||target->second!=kind)return;
    try{
        if(kind==PatternVariationKind::note)changePatternNoteVariations(juce::String(mask));
        else apply("curve.variations",juce::String(mask));
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::openNativePatternVariationTab(std::size_t index,bool keepTabFocus) {
    if(!nativePatternVariationTarget()||index>=pages_.size()||pages_[index]==page_)return;
    selectPropertyTabFromNative(index,keepTabFocus);
}

std::optional<ProducerProperties::NativeNoteTarget> ProducerProperties::nativeNoteTarget() const {
    if(!document_)return {};
    if(page_==patternNotePage)return NativeNoteTarget{document_,NativeNoteKind::pattern};
    if(page_==2&&timeline_&&document_->kind()==dm::Kind::segment)return NativeNoteTarget{document_,NativeNoteKind::sequence};
    return {};
}

desktop::NativeNoteProperties::Labels ProducerProperties::nativeNoteLabels(NativeNoteKind kind) const {
    desktop::NativeNoteProperties::Labels labels{};
    labels.page=nativeRowsLabels();
    labels.sequence=kind==NativeNoteKind::sequence;
    labels.captions={TRANS("MIDI Note").toStdString(),TRANS("Velocity:").toStdString(),TRANS("Bar").toStdString(),
        TRANS("Beat").toStdString(),TRANS("Grid").toStdString(),TRANS("Tick").toStdString(),
        TRANS("Start Time").toStdString(),TRANS("End Time").toStdString(),TRANS("Duration").toStdString(),
        TRANS("Belongs to Beat").toStdString()};
    labels.fields[NotePanel::pitch]="MIDI Note";
    labels.fields[NotePanel::octave]="Octave";
    labels.fields[NotePanel::velocity]="Velocity";
    constexpr std::array rows{"Start Time","End Time","Duration"};
    constexpr std::array columns{"Bar","Beat","Grid","Tick"};
    for(std::size_t row=0;row<rows.size();++row)
        for(std::size_t column=0;column<columns.size();++column)
            labels.fields[NotePanel::start+row*columns.size()+column]=std::string(rows[row])+" "+columns[column];
    labels.fields[NotePanel::belongsBar]="Belongs to Beat Bar";
    labels.fields[NotePanel::belongsBeat]="Belongs to Beat Beat";
    labels.extras={TRANS("Logical Time (Bar:Beat:Grid:Tick)").toStdString(),TRANS("Duration (ticks)").toStdString(),
        TRANS("Offset (ticks)").toStdString(),TRANS("PChannel").toStdString()};
    return labels;
}

desktop::NativeNoteProperties::State ProducerProperties::nativeNoteState(NativeNoteKind kind) const {
    desktop::NativeNoteProperties::State state;
    std::vector<dm::NoteRef> notes;
    music::MeterMap meter;
    const bool sequence=kind==NativeNoteKind::sequence;
    if(sequence){
        notes=timeline_->selectedNotes();
        if(!notes.empty())meter=dm::trackMeter(document_->segment(),notes.front().track);
    }else if(const auto selected=selectedPatternNote()){
        const auto& note=selected->note;
        const auto grid=dm::styleGridTime(selected->meter,note.grid);
        notes.push_back({{grid+note.offset,note.duration,0,selected->pitch,note.velocity,grid,note.offset},0,0});
        meter=patternNoteMeter(selected->meter);
    }
    state.editable=!notes.empty();
    const auto values=NotePanel::displayValues(notes,meter,sequence,sequence&&showsSequencePropertiesAfterTriggerDrag());
    std::ranges::transform(values,state.values.begin(),[](const auto& value){return value.toStdString();});
    if(!sequence)return state;
    const auto dash=juce::String::fromUTF8("—");
    const auto common=[&](auto value)->juce::String {
        if(notes.empty())return dash;
        const auto first=value(notes.front().note);
        return std::ranges::all_of(notes,[&](const auto& note){return value(note.note)==first;})?first:juce::String{};
    };
    std::array<std::optional<Tick>,4> ownership;
    if(!notes.empty()){
        const auto first=NotePanel::timeValues(meter,notes.front().note.logicalTime,false);
        for(std::size_t i=0;i<first.size();++i)ownership[i]=first[i];
        for(const auto& note:notes){
            const auto position=NotePanel::timeValues(meter,note.note.logicalTime,false);
            for(std::size_t i=0;i<position.size();++i)if(ownership[i]!=position[i])ownership[i].reset();
        }
    }
    juce::StringArray position;
    for(const auto& field:ownership)position.add(field?juce::String(*field):dash);
    state.extras={position.joinIntoString(":").toStdString(),
        common([](const auto& note){return juce::String(static_cast<juce::int64>(note.duration));}).toStdString(),
        common([](const auto& note){return juce::String(static_cast<juce::int64>(note.offset));}).toStdString(),
        common([](const auto& note){return juce::String(static_cast<juce::int64>(note.channel)+1);}).toStdString()};
    return state;
}

void ProducerProperties::changeNativeNoteField(NativeNoteKind kind,std::size_t field,const std::string& text,int delta) {
    const auto target=nativeNoteTarget();
    if(!target||target->second!=kind)return;
    if(kind==NativeNoteKind::sequence&&field<NotePanel::fieldCount)submitNoteField(field,juce::String(text),delta);
    else if(kind==NativeNoteKind::pattern&&field<NotePanel::belongsBar)submitPatternNoteField(field,juce::String(text),delta);
}

void ProducerProperties::changeNativeNoteExtra(std::size_t index,const std::string& text) {
    if(updating_)return;
    const auto target=nativeNoteTarget();
    if(!target||target->second!=NativeNoteKind::sequence||!timeline_->selected())return;
    constexpr std::array fields{"note.logical","note.duration","note.offset","note.channel"};
    if(index>=fields.size())return;
    try{apply(fields[index],juce::String(text));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::openNativeNoteTab(std::size_t index,bool keepTabFocus) {
    if(!nativeNoteTarget()||index>=pages_.size()||pages_[index]==page_)return;
    selectPropertyTabFromNative(index,keepTabFocus);
}

std::shared_ptr<producer::project::Document> ProducerProperties::nativeCurveResetDocument() const {
    return page_==18&&timeline_&&document_&&document_->kind()==dm::Kind::segment?document_:nullptr;
}

desktop::NativeCurveResetProperties::Labels ProducerProperties::nativeCurveResetLabels() const {
    return {nativeRowsLabels(),TRANS("Enable Reset").toStdString(),TRANS("Reset Value").toStdString(),
        TRANS("Reset Duration").toStdString(),{TRANS("Bar").toStdString(),TRANS("Beat").toStdString(),
            TRANS("Grid").toStdString(),TRANS("Tick").toStdString()}};
}

desktop::NativeCurveResetProperties::State ProducerProperties::nativeCurveResetState() const {
    desktop::NativeCurveResetProperties::State state;
    const auto selected=timeline_->selectedCurves();
    state.editable=selected.size()==1&&selected.front().supported;
    state.resetEnabled=!selected.empty()&&std::ranges::all_of(selected,[](const auto& ref){return (ref.curve.flags&1)!=0;});
    const bool sequenceCutoff=!patternCurveTabs_&&!selected.empty()&&std::ranges::all_of(selected,[](const auto& ref){
        const auto c=ref.curve.controller;
        return c.type==3||(c.type==4&&c.data==11);
    });
    state.explanation=sequenceCutoff?
        "Reset applies when playback cuts the curve during the curve\nor within the Reset Duration after it ends.":
        "Reset returns the controller to the Reset Value when the\ncurve is cut off or the Reset Duration expires.";
    if(selected.empty())return state;
    const auto dash=juce::String::fromUTF8("—").toStdString();
    state.values.fill(dash);
    if(!state.resetEnabled)return state;
    const auto meter=timeline_->curveMeter();
    std::array<std::optional<Tick>,5> common;
    for(std::size_t index=0;index<selected.size();++index){
        const auto& curve=selected[index].curve;
        const auto duration=CurvePanel::values(meter,curve,CurvePanel::resetDuration);
        const std::array<Tick,5> values{curve.reset,duration[0],duration[1],duration[2],duration[3]};
        for(std::size_t i=0;i<values.size();++i){
            if(index==0)common[i]=values[i];
            else if(common[i]!=values[i])common[i].reset();
        }
    }
    for(std::size_t i=0;i<state.values.size();++i)if(common[i])state.values[i]=std::to_string(*common[i]);
    return state;
}

void ProducerProperties::changeNativeCurveResetEnabled(bool enabled) {
    if(updating_||!nativeCurveResetDocument()||!nativeCurveResetState().editable)return;
    try{apply("curve.resetEnabled",enabled?"1":"0");}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::changeNativeCurveResetField(std::size_t index,const std::string& text,int delta) {
    if(!nativeCurveResetDocument()||index>=5)return;
    submitCurveField(index==0?CurvePanel::resetValue:CurvePanel::resetDuration+index-1,juce::String(text),delta,false);
}

void ProducerProperties::openNativeCurveResetTab(std::size_t index,bool keepTabFocus) {
    if(!nativeCurveResetDocument()||index>=pages_.size()||pages_[index]==page_)return;
    selectPropertyTabFromNative(index,keepTabFocus);
}

std::shared_ptr<producer::project::Document> ProducerProperties::nativeCurveDocument() const {
    return page_==3&&timeline_&&document_&&document_->kind()==dm::Kind::segment
        &&(patternCurveTabs_||timeline_->selectionKind()==Timeline::Selection::curve)?document_:nullptr;
}

desktop::NativeCurveProperties::Labels ProducerProperties::nativeCurveLabels() const {
    return {nativeRowsLabels(),{TRANS("Bar").toStdString(),TRANS("Beat").toStdString(),TRANS("Grid").toStdString(),TRANS("Tick").toStdString()},
        {TRANS("Start Time").toStdString(),TRANS("End Time").toStdString(),TRANS("Duration").toStdString()},
        {"Sine","Logarithmic","Exponential","Instant","Linear"},
        TRANS("Start Value").toStdString(),TRANS("End Value").toStdString(),TRANS("Type").toStdString(),
        TRANS("Flip Vertical").toStdString(),TRANS("Flip Horizontal").toStdString(),!patternCurveTabs_};
}

desktop::NativeCurveProperties::State ProducerProperties::nativeCurveState() const {
    using Pane=desktop::NativeCurveProperties;
    Pane::State state;
    const auto selected=timeline_->selectedCurves();
    if(selected.empty())return state;
    state.hasCurve=true;
    const bool supported=std::ranges::all_of(selected,[](const auto& row){return row.supported;});
    state.editable=supported&&selected.size()==1;
    state.flipVertical=supported;
    state.flipHorizontal=supported&&std::ranges::any_of(selected,[](const auto& row){return row.curve.shape!=1;});
    const auto meter=timeline_->curveMeter();
    std::array<std::optional<Tick>,Pane::fieldCount> common;
    std::optional<int> shape=selected.front().curve.shape;
    for(std::size_t index=0;index<selected.size();++index){
        const auto& curve=selected[index].curve;
        if(shape!=curve.shape)shape.reset();
        std::array<Tick,Pane::fieldCount> values;
        for(std::size_t row=0;row<3;++row){
            const auto position=CurvePanel::values(meter,curve,row*4);
            std::ranges::copy(position,values.begin()+row*4);
        }
        values[Pane::startValue]=curve.start;
        values[Pane::endValue]=curve.end;
        for(std::size_t i=0;i<values.size();++i){
            if(index==0)common[i]=values[i];
            else if(common[i]!=values[i])common[i].reset();
        }
    }
    for(std::size_t i=0;i<state.values.size();++i)state.values[i]=common[i]?std::to_string(*common[i]):"—";
    if(shape&&*shape>=0&&*shape<5)state.shape=static_cast<std::size_t>(4-*shape);
    if(!patternCurveTabs_&&selected.size()==1){
        using Choice=desktop::NativePropertyRows::Choice;
        const auto translated=[](const char* value){return TRANS(juce::String(value)).toStdString();};
        const auto& curve=selected.front().curve;
        const auto add=[&](const char* key,const char* title,std::string value,std::vector<Choice> choices={}){
            if(!choices.empty()&&std::ranges::find(choices,value,&Choice::value)==choices.end())
                choices.push_back({value,translated("Preserved: ")+value});
            state.controllerRows.push_back({key,translated(title),std::move(value),std::move(choices),supported});
        };
        add("curve.fromCurrent","Start Value Source",curve.flags&2?"1":"0",{{"0",translated("Stored Value")},{"1",translated("From Current")}});
        add("curve.channel","PChannel",std::to_string(static_cast<std::uint64_t>(curve.channel)+1));
        add("curve.type","Controller",std::to_string(curve.controller.type),{{"3",translated("Pitch Bend")},{"4",translated("Control Change")},
            {"5",translated("Channel Aftertouch")},{"6",translated("Poly Aftertouch")},{"7",translated("RPN")},{"8",translated("NRPN")}});
        if(curve.controller.type==4)add("curve.number","CC Number",std::to_string(curve.controller.data));
        if(curve.controller.type>=7)add("curve.parameter","Parameter (MSB:LSB)",
            std::to_string(curve.controller.parameter>>8)+":"+std::to_string(curve.controller.parameter&127));
    }
    return state;
}

void ProducerProperties::changeNativeCurveField(std::size_t index,const std::string& text,int delta,bool live) {
    using Pane=desktop::NativeCurveProperties;
    if(!nativeCurveDocument()||index>=Pane::fieldCount)return;
    const auto field=index<Pane::startValue?index:CurvePanel::startValue+index-Pane::startValue;
    submitCurveField(field,juce::String(text),delta,live);
}

void ProducerProperties::changeNativeCurveController(const std::string& key,const std::string& value) {
    if(updating_||!nativeCurveDocument()||patternCurveTabs_)return;
    const auto state=nativeCurveState();
    const auto row=std::ranges::find(state.controllerRows,key,&desktop::NativePropertyRows::Row::key);
    if(row==state.controllerRows.end()||!row->enabled)return;
    if(!row->choices.empty()&&std::ranges::find(row->choices,value,&desktop::NativePropertyRows::Choice::value)==row->choices.end())return;
    try{apply(key,juce::String(value));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::changeNativeCurveShape(std::size_t index) {
    if(updating_||!nativeCurveDocument()||index>=5||!nativeCurveState().editable)return;
    try{apply("curve.shape",juce::String(4-static_cast<int>(index)));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::flipNativeCurve(bool vertical) {
    if(updating_||!nativeCurveDocument())return;
    const auto state=nativeCurveState();
    if(!(vertical?state.flipVertical:state.flipHorizontal))return;
    try{apply(vertical?"curve.flipVertical":"curve.flipHorizontal",{});}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::openNativeCurveTab(std::size_t index,bool keepTabFocus) {
    if(!nativeCurveDocument()||index>=pages_.size()||pages_[index]==page_)return;
    selectPropertyTabFromNative(index,keepTabFocus);
}

std::shared_ptr<producer::project::Document> ProducerProperties::nativeChordInversionDocument() const {
    if(page_!=chordInversionPage||!document_)return {};
    if(showsMapChord()||(timeline_&&timeline_->selectedChord()&&timeline_->selectedChordTrack()))return document_;
    return {};
}

desktop::NativeChordInversionProperties::Labels ProducerProperties::nativeChordInversionLabels() const {
    return {nativeRowsLabels(),TRANS("Chord Root").toStdString(),TRANS("Chord Name").toStdString()};
}

desktop::NativeChordInversionProperties::State ProducerProperties::nativeChordInversionState() const {
    using Pane=desktop::NativeChordInversionProperties;
    Pane::State state;
    const auto fromMap=mapChordEvent();
    const auto* chord=fromMap?&*fromMap:timeline_?timeline_->selectedChord():nullptr;
    if(!chord)return state;
    if(fromMap)state.location=Pane::Location{mapChord_->index,chord->time,static_cast<int>(mapChord_->owner),mapChord_->cadence};
    else if(const auto* track=timeline_->selectedChordTrack())state.location=Pane::Location{track->index,chord->time,-1,{}};
    const auto selected=music::subChordForLevel(chord->harmony,chordLevel_);
    state.root="—";
    if(selected){
        const auto root=chord->harmony.subChords[*selected].root;
        if(root<=23)state.root=(juce::String(root/12+1)+HarmonyKeyboard::pitchName(root,flats_)
             .replaceCharacter(0x266f,'#').replaceCharacter(0x266d,'b')).toStdString();
    }
    state.name=chord->name;
    state.flats=flats_;
    state.canAudition=bool(auditionChord);
    for(unsigned level=0;level<state.levels.size();++level){
        const auto index=music::subChordForLevel(chord->harmony,level);
        if(!index)continue;
        const auto& sub=chord->harmony.subChords[*index];
        auto& row=state.levels[level];
        row.allowed=sub.inversions;
        for(const auto& choice:music::chordInversions(sub))
            row.candidates.push_back({choice.tones,choice.points,choice.enablePoints,choice.disablePoints});
    }
    return state;
}

void ProducerProperties::openNativeChordInversionTab(std::size_t index,bool keepTabFocus) {
    if(!nativeChordInversionDocument()||index>=pages_.size()||pages_[index]==page_)return;
    selectPropertyTabFromNative(index,keepTabFocus);
}

std::shared_ptr<producer::project::Document> ProducerProperties::nativeChordScaleDocument() const {
    if(page_!=7||!document_)return {};
    if(showsMapChord()||(timeline_&&timeline_->selectedChord()&&timeline_->selectedChordTrack()))return document_;
    return {};
}

desktop::NativeChordScaleProperties::Labels ProducerProperties::nativeChordScaleLabels() const {
    auto page=nativeRowsLabels();
    page.bottomInset=5;
    return {std::move(page),TRANS("Chord Root").toStdString(),TRANS("Chord Name").toStdString(),
        TRANS("Transpose Chord Down a Semitone").toStdString(),TRANS("Transpose Chord Up a Semitone").toStdString(),
        TRANS("Sharps").toStdString(),TRANS("Flats").toStdString(),TRANS("Play Signpost Chord").toStdString(),
        TRANS("On").toStdString(),TRANS("Off").toStdString()};
}

desktop::NativeChordScaleProperties::State ProducerProperties::nativeChordScaleState() const {
    desktop::NativeChordScaleProperties::State state;
    const bool fromMap=showsMapChord();
    const auto mapChord=mapChordEvent();
    const auto* chord=fromMap?(mapChord?&*mapChord:nullptr):timeline_?timeline_->selectedChord():nullptr;
    state.rows.firstRowY=fromMap?135:139;
    if(!chord)return state;
    const auto selected=music::subChordForLevel(chord->harmony,chordLevel_);
    const auto& subs=chord->harmony.subChords;
    const auto sub=selected?subs[*selected]:music::SubChord{};
    const auto mask=std::uint32_t{1}<<chordLevel_;
    const auto used=std::ranges::count_if(subs,[mask](const auto& value){return (value.levels&mask)!=0;});
    const auto root=HarmonyKeyboard::pitchName(sub.root,flats_).replaceCharacter(0x266f,'#').replaceCharacter(0x266d,'b');
    state.root=selected&&sub.root<=23?(juce::String(sub.root/12+1)+root).toStdString():"—";
    state.name=chord->name;
    state.flats=flats_;
    state.activeLevel=chordLevel_;
    const auto canTranspose=[&](int semitones){
        auto harmony=chord->harmony;
        return fromMap?transposeMapSignpost(harmony,semitones):music::transposeHarmony(harmony,semitones);
    };
    state.canLower=canTranspose(-1);
    state.canRaise=canTranspose(1);
    state.showPlay=fromMap;
    state.canPlay=fromMap&&bool(auditionChord)&&selected.has_value();
    state.signpost=fromMap&&mapChord_->owner==dm::ChordMapChordOwner::signpost;
    if(used>1)state.rows.notice="Multiple SubChords claim this Level.";
    for(unsigned level=0;level<state.levels.size();++level){
        const auto index=music::subChordForLevel(chord->harmony,level);
        const auto& value=index?subs[*index]:sub;
        const auto notes=music::chordTones(value);
        const auto tones=notes.value_or(0);
        const auto scale=music::scalePitchClasses({value.scaleRoot,value.scale});
        const auto classes=(tones|(tones>>12)|(tones>>24)|(tones>>36))&0xfff;
        const auto outside=scale?classes&~std::uint64_t(*scale):0;
        state.levels[level]={{tones,0,value.root,index.has_value()&&notes.has_value(),flats_},
            {scale.value_or(0),outside,value.scaleRoot%12,index.has_value()&&scale.has_value(),flats_}};
    }
    if(fromMap)return state;
    using Choice=desktop::NativePropertyRows::Choice;
    const auto translated=[](const char* value){return TRANS(juce::String::fromUTF8(value)).toStdString();};
    const auto option=[&](const char* value,const char* caption){return Choice{value,translated(caption)};};
    const auto add=[&](const char* key,const char* title,std::string value,std::vector<Choice> choices={},bool enabled=true){
        state.rows.rows.push_back({key,translated(title),std::move(value),std::move(choices),enabled,true});
    };
    const auto* track=timeline_->selectedChordTrack();
    if(track)add("chord.time","Position (M:B:T)",position(dm::trackMeter(document_->segment(),track->index),chord->time).toStdString());
    add("chord.silent","Play Mode",chord->harmony.flags&music::silentChord?"1":"0",{option("0","Sound"),option("1","Silent")});
    add("chord.level","SubChord Level",std::to_string(chordLevel_+1),
        {option("1","Level 1"),option("2","Level 2"),option("3","Level 3"),option("4","Level 4")});
    add("chord.root","Chord Root (0–23)",std::to_string(sub.root),{},used<=1);
    add("chord.tones","Chord Tones (hex)",juce::String::toHexString(sub.chord).toStdString(),{},used<=1);
    add("chord.scaleRoot","Scale Root (0–23)",std::to_string(sub.scaleRoot),{},used<=1);
    add("chord.scale","Scale Tones (hex)",juce::String::toHexString(sub.scale).toStdString(),{},used<=1);
    add("chord.inversions","Inversion Points (hex)",juce::String::toHexString(sub.inversions).toStdString(),{},used<=1);
    return state;
}

void ProducerProperties::changeNativeChordScaleField(const std::string& key,const std::string& value) {
    if(updating_||!nativeChordScaleDocument())return;
    if(key!="chord.name"){
        const auto state=nativeChordScaleState();
        const auto row=std::ranges::find(state.rows.rows,key,&desktop::NativePropertyRows::Row::key);
        if(row==state.rows.rows.end()||!row->enabled)return;
        if(!row->choices.empty()&&std::ranges::find(row->choices,value,&desktop::NativePropertyRows::Choice::value)==row->choices.end())return;
    }
    try{apply(key,juce::String(value));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::setNativeChordSpelling(bool flats) {
    if(nativeChordScaleDocument())setChordSpelling(flats);
}

void ProducerProperties::transposeNativeChord(int delta) {
    if(nativeChordScaleDocument())transposeChord(delta);
}

void ProducerProperties::toggleNativeChordScaleTone(unsigned level,unsigned note,bool scale) {
    if(nativeChordScaleDocument())toggleChordTone(level,note,scale);
}

void ProducerProperties::playNativeMapChord() {
    if(nativeChordScaleDocument())playMapChord();
}

void ProducerProperties::openNativeChordScaleTab(std::size_t index,bool keepTabFocus) {
    if(!nativeChordScaleDocument()||index>=pages_.size()||pages_[index]==page_)return;
    selectPropertyTabFromNative(index,keepTabFocus);
}

std::optional<ProducerProperties::NativeBandEventTarget> ProducerProperties::nativeBandEventTarget() const try {
    if(!document_||document_->kind()!=dm::Kind::segment||!bandAddress_||!bandAddress_->segmentEvent()||bandInstrument_!=SIZE_MAX)
        return {};
    const auto& bands=document_->segment().bands;
    if(std::ranges::find(bands,*bandAddress_,&dm::BandEvent::address)==bands.end())return {};
    return NativeBandEventTarget{document_,*bandAddress_};
}catch(const std::exception&){
    return {};
}

desktop::NativeBandEventProperties::Labels ProducerProperties::nativeBandEventLabels() const {
    const auto page=nativeRowsLabels();
    const auto tab=page.tabs.empty()?desktop::NativePropertyRows::Tab{TRANS("Band").toStdString(),48}:page.tabs.front();
    return {tab.title,TRANS("Band Name").toStdString(),"Band:",
        {TRANS("Start Time:").toStdString(),TRANS("Belongs To:").toStdString(),TRANS("Bar").toStdString(),
         TRANS("Beat").toStdString(),TRANS("Tick").toStdString()},static_cast<float>(tab.width)};
}

desktop::NativeBandEventProperties::State ProducerProperties::nativeBandEventState() const {
    desktop::NativeBandEventProperties::State state;
    if(!bandAddress_||!document_||document_->kind()!=dm::Kind::segment)return state;
    const auto& segment=document_->segment();
    const auto event=std::ranges::find(segment.bands,*bandAddress_,&dm::BandEvent::address);
    if(event==segment.bands.end())return state;
    const auto meter=dm::trackMeter(segment,event->address.track);
    const auto start=bandStartPosition(meter,event->physical);
    const auto belongs=meter.position(event->logical);
    return {event->band.name,{std::to_string(start.measure),std::to_string(start.beat),std::to_string(start.tick),
        std::to_string(belongs.measure),std::to_string(belongs.beat)},true};
}

void ProducerProperties::renameNativeBandEvent(const std::string& name) {
    if(nativeBandEventTarget())renameBandEvent(juce::String(name));
}

void ProducerProperties::changeNativeBandEventPosition(std::size_t field,const std::string& value,int delta) {
    submitBandTime(field,juce::String(value),delta);
}

std::optional<ProducerProperties::NativeBandInstrumentTarget> ProducerProperties::nativeBandInstrumentTarget() const try {
    if(!document_||!bandAddress_||page_!=pchannelPage)return {};
    const auto band=dm::inspectBand(dm::bandAt(document_->root(),*bandAddress_));
    if(bandInstrument_>=band.instruments.size())return {};
    return NativeBandInstrumentTarget{document_,*bandAddress_,bandInstrument_};
}catch(const std::exception&){
    return {};
}

std::optional<dm::BandAddress> ProducerProperties::nativeBandDetailsAddress() const {
    return page_==bandDetailsPage?bandAddress_:std::nullopt;
}

desktop::NativeBandInstrumentProperties::Labels ProducerProperties::nativeBandInstrumentLabels() const {
    return {nativeRowsLabels(),{"PChannel","Volume","Pan","Transpose Octave","Transpose Interval"},
        {TRANS("Priority:").toStdString(),TRANS("Instrument").toStdString(),TRANS("Vol:").toStdString(),
         TRANS("Pan:").toStdString(),TRANS("Transpose").toStdString(),"PB Range",TRANS("Range").toStdString()},
        {TRANS("Priority:").toStdString(),"Instrument enabled","Volume enabled","Pan enabled","Transpose enabled",
         "PB Range","Download Range enabled"},
        {TRANS("PChannel Name").toStdString(),TRANS("Priority Level").toStdString(),TRANS("Priority Value").toStdString(),{},
         TRANS("Pitch Bend Range Octave").toStdString(),TRANS("Pitch Bend Range Interval").toStdString(),
         TRANS("Download Range High").toStdString(),TRANS("Download Range Low").toStdString()},
        {"Oct:","Int:","Oct:","Int:","Hi:",TRANS("Low:").toStdString()},
        "Choose Instrument, ",TRANS("Choose a General MIDI, GS or DLS instrument").toStdString()};
}

desktop::NativeBandInstrumentProperties::State ProducerProperties::nativeBandInstrumentState() const try {
    desktop::NativeBandInstrumentProperties::State state;
    if(!document_||!bandAddress_)return state;
    const auto band=dm::inspectBand(dm::bandAt(document_->root(),*bandAddress_));
    if(bandInstrument_>=band.instruments.size())return state;
    const auto& instrument=band.instruments[bandInstrument_];
    const auto enabled=[&](unsigned flag){return (instrument.flags&flag)!=0;};
    const auto transpose=instrument.transpose.value_or(0);
    const auto bend=enabled(0x2000)?instrument.pitchBendRange.value_or(2):2;
    state.hasInstrument=true;
    state.values={std::to_string(static_cast<std::uint64_t>(instrument.pchannel)+1),std::to_string(instrument.volume),
        desktop::bandPanName(instrument.pan).toStdString(),std::to_string(transpose/12),
        transpose%12?std::to_string(transpose%12):"None"};
    state.editable={true,enabled(0x40),enabled(0x20),enabled(0x80),enabled(0x80)};
    state.active={enabled(0x800),enabled(1),enabled(0x40),enabled(0x20),enabled(0x80),enabled(0x2000),enabled(0x10)};
    const auto type=instrument.collection?"DLS":enabled(0x200)?"GS":"GM";
    int low=0,high=127;
    if(enabled(0x10)){
        while(low<=high&&!music::contains(instrument.keys,static_cast<unsigned>(low)))++low;
        while(high>=low&&!music::contains(instrument.keys,static_cast<unsigned>(high)))--high;
    }
    const auto noteName=[&](int note){return low<=high?juce::MidiMessage::getMidiNoteName(note,true,true,5).toStdString():std::string{};};
    state.readouts={state.values[0],enabled(0x800)?"Custom":"Standard",
        instrument.priority&&enabled(0x800)?std::to_string(*instrument.priority):std::string{},
        std::string(type)+" ("+std::to_string((instrument.patch>>16)&127u)+", "+std::to_string((instrument.patch>>8)&127u)
            +", "+std::to_string(instrument.patch&127u)+")",
        std::to_string(bend/12),bend%12==2?"+Ma2":std::to_string(bend%12),noteName(high),noteName(low)};
    const auto gmName=bandGmSounds?desktop::bandGmSoundName(instrument,bandGmSounds(instrument.pchannel)):juce::String{};
    state.instrument=(gmName.isNotEmpty()?gmName:desktop::bandPatchName(instrument)).toStdString();
    return state;
}catch(const std::exception&){
    return {};
}

void ProducerProperties::changeNativeBandInstrumentField(std::size_t index,const std::string& input,int delta) {
    struct Field {const char* key;Tick minimum,maximum;};
    constexpr std::array fields{Field{"band.channel",1,dm::bandChannelLimit},Field{"band.volume",0,127},
        Field{"band.pan",0,127},Field{"band.transposeOctave",-10,10},Field{"band.transposeInterval",-11,11}};
    if(updating_||index>=fields.size()||!nativeBandInstrumentTarget())return;
    const auto state=nativeBandInstrumentState();
    if(!state.editable[index])return;
    const auto& field=fields[index];
    const auto pan=index==2;
    auto value=juce::String(input).trim();
    const auto saved=juce::String(state.values[index]);
    if(delta){
        const auto base=pan?bandPanNumber(saved):saved.getLargeIntValue();
        value=juce::String(std::clamp<Tick>(base+delta,field.minimum,field.maximum));
    }else if(pan&&(value.startsWithIgnoreCase("L")||value.startsWithIgnoreCase("R")||value.equalsIgnoreCase("C"))){
        if(!value.equalsIgnoreCase("C")&&(value.length()<2||!value.substring(1).containsOnly("0123456789")))return;
        value=juce::String(bandPanNumber(value));
    }
    try{apply(field.key,value);}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::changeNativeBandInstrumentFlag(std::size_t index,bool enabled) {
    constexpr std::array fields{"","band.patchEnabled","band.volumeEnabled","band.panEnabled","band.transposeEnabled","","band.keysEnabled"};
    if(updating_||index>=fields.size()||!*fields[index]||!nativeBandInstrumentTarget())return;
    try{apply(fields[index],enabled?"1":"0");}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::chooseNativeBandPatch(void* owner,desktop::sequence::Rect anchor) {
    if(owner&&nativeBandInstrumentTarget())showBandPatchMenu(owner,anchor);
}

bool ProducerProperties::nativeBandPatchMenuVisible() const {
    return bandPatchMenu_&&bandPatchMenu_->visible();
}

void ProducerProperties::closeNativeBandPatchMenu() {
    if(bandPatchMenu_)bandPatchMenu_->close();
}

void ProducerProperties::openNativeBandInstrumentTab(std::size_t index,bool keepTabFocus) {
    if(!nativeBandInstrumentTarget()||index>=pages_.size()||pages_[index]==page_)return;
    selectPropertyTabFromNative(index,keepTabFocus);
}

Timeline* ProducerProperties::nativeEchoCurveView() const {
    if(!document_||!showsEchoParameterCurveProperties()||timeline_->selectedEchoParameterName().isEmpty())return nullptr;
    const auto* track=timeline_->selectedParamTrack();
    return track&&track->issue.empty()?static_cast<Timeline*>(timeline_):nullptr;
}

namespace {
constexpr std::array echoShapes{music::ParameterShape::sine,music::ParameterShape::inverseSquare,
    music::ParameterShape::square,music::ParameterShape::jump,music::ParameterShape::linear};
}

desktop::NativeEchoCurveProperties::Labels ProducerProperties::nativeEchoCurveLabels() {
    return {TRANS("Curve(s)").toStdString(),TRANS("Type").toStdString(),TRANS("Type:").toStdString(),"Increase","Decrease",
        {"Bar","Beat","Grid","Tick"},{"Min","Sec","Grid","Ms"},
        {"Start Time","End Time","Duration"}, {"Start Value","End Value"},
        {TRANS("Start Value:").toStdString(),TRANS("End Value:").toStdString()},
        {TRANS("Flip Vertical").toStdString(),TRANS("Flip Horizontal").toStdString()},
        {TRANS("Start From Current").toStdString(),TRANS("Neutral Value").toStdString()},
        {TRANS("Sine").toStdString(),TRANS("Logarithmic").toStdString(),TRANS("Exponential").toStdString(),
            TRANS("Instant").toStdString(),TRANS("Linear").toStdString()}};
}

desktop::NativeEchoCurveProperties::State ProducerProperties::nativeEchoCurveState() try {
    auto state=desktop::NativeEchoCurveProperties::State{};
    const auto& segment=document_->segment();
    const auto& track=*timeline_->selectedParamTrack();
    const auto* curve=timeline_->displayedParameterCurve();
    const auto group=timeline_->selectedParamCurveGroup();
    const auto* reference=curve?curve:group.empty()?nullptr:&group.front();
    const auto meter=dm::trackMeter(segment,track.index);
    const bool editable=curve&&group.empty();
    const bool canFlipGroup=timeline_->canEditSelectedEchoParamCurveGroup();
    state.clockTime=echoCurveTiming_->usesClockTime();
    std::optional<music::TempoMap> clock;
    if(state.clockTime)clock.emplace(segment.tempos);
    const auto displayedEnd=state.clockTime&&editable?echoCurveTiming_->displayedClockEnd(document_,curve):std::optional<Tick>{};
    if(!displayedEnd)echoCurveTiming_->clearClockEnd();
    state.text.fill("----------");
    state.shape="----------";
    if(!reference)return state;

    for(std::size_t row=0;row<3;++row){
        const auto readTime=[&](const auto& item){
            return clock?EchoCurveTiming::clockValues(*clock,item,row*4,displayedEnd,echoCurveTiming_->usesReferenceMilliseconds())
                :EchoCurveTiming::timeValues(meter,item,row*4);
        };
        const auto values=readTime(*reference);
        std::array<bool,4> common{true,true,true,true};
        if(!curve)for(const auto& item:std::span(group).subspan(1)){
            const auto other=readTime(item);
            for(std::size_t column=0;column<other.size();++column)
                common[column]=common[column]&&values[column]==other[column];
        }
        for(std::size_t column=0;column<values.size();++column){
            const auto index=row*4+column;
            if(common[column])state.text[index]=std::to_string(values[column]);
            state.editable[index]=editable&&(!clock||column!=EchoCurveTiming::gridColumn);
        }
    }
    const auto common=[&](auto member){
        return curve||std::ranges::all_of(std::span(group).subspan(1),[&](const auto& item){
            return item.*member==reference->*member;
        });
    };
    if(common(&music::ParameterCurve::from))state.text[EchoCurveTiming::startValue]=juce::String(reference->from,3).toStdString();
    if(common(&music::ParameterCurve::to))state.text[EchoCurveTiming::endValue]=juce::String(reference->to,3).toStdString();
    state.editable[EchoCurveTiming::startValue]=state.editable[EchoCurveTiming::endValue]=editable;
    if(common(&music::ParameterCurve::shape)){
        const auto selected=std::ranges::find(echoShapes,reference->shape);
        const auto index=static_cast<std::size_t>(selected-echoShapes.begin());
        if(selected!=echoShapes.end()){
            state.selectedShape=static_cast<int>(index)+1;
            state.shape=nativeEchoCurveLabels().shapes[index];
        }else state.shape.clear();
    }
    const bool commonFlags=common(&music::ParameterCurve::flags);
    const bool anyCurrent=!curve&&std::ranges::any_of(group,[](const auto& item){return item.flags==1;});
    state.mixedStart=anyCurrent&&!commonFlags;
    state.modes={(commonFlags&&reference->flags==1)||state.mixedStart,commonFlags&&reference->flags==2};
    state.canChooseShape=editable;
    state.canChangeMode={editable||canFlipGroup,editable};
    const bool fixed=editable&&!reference->flags&&music::knownParameterShape(reference->shape);
    state.canFlip={fixed||canFlipGroup,fixed&&canReverseParameterTime(reference->shape)};
    return state;
}catch(const std::exception& error){
    desktop::NativeEchoCurveProperties::State state;
    state.clockTime=echoCurveTiming_->usesClockTime();
    state.text.fill("----------");
    state.shape="----------";
    state.notice=error.what();
    return state;
}

void ProducerProperties::changeNativeEchoCurve(std::size_t field,const std::string& value,int delta) {
    submitParameterCurveField(field,juce::String(value),delta);
}

void ProducerProperties::cancelNativeEchoCurve() {
    echoCurveTiming_->clearClockEnd();
    refresh();
}

void ProducerProperties::chooseNativeEchoShape(int choice) {
    if(updating_||!nativeEchoCurveView()||choice<=0||static_cast<std::size_t>(choice)>echoShapes.size())return;
    try{apply("param.shape",juce::String(static_cast<unsigned>(echoShapes[static_cast<std::size_t>(choice-1)])));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::changeNativeEchoMode(std::size_t mode,bool enabled) {
    if(updating_||!nativeEchoCurveView()||mode>1)return;
    try{
        if(timeline_->canEditSelectedEchoParamCurveGroup())timeline_->setSelectedParamStartFromCurrent(enabled&&mode==0);
        else apply("param.flags",juce::String(enabled?static_cast<int>(mode)+1:0));
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::flipNativeEchoCurve(bool horizontal) {
    if(nativeEchoCurveView())flipParamCurve(horizontal);
}

Timeline* ProducerProperties::nativeParameterCurveView() const {
    if(!document_||!timeline_||page_!=13||showsEchoParameterCurveProperties()
        ||!timeline_->displayedParameterCurve())return nullptr;
    const auto* track=timeline_->selectedParamTrack();
    return track&&track->issue.empty()?static_cast<Timeline*>(timeline_):nullptr;
}

desktop::NativeParameterCurveProperties::Labels ProducerProperties::nativeParameterCurveLabels() {
    return {{TRANS("Curve(s)").toStdString(),TRANS("Object").toStdString(),
            TRANS("Track Group Assignment").toStdString(),TRANS("Flags").toStdString()},
        {TRANS("Start Time (M:B:G:T)").toStdString(),TRANS("End Time (M:B:G:T)").toStdString(),
            TRANS("Duration (ticks)").toStdString(),TRANS("Start Value").toStdString(),TRANS("End Value").toStdString(),
            TRANS("Type").toStdString(),TRANS("Start Mode").toStdString()},
        {TRANS("Start Time (100 ns)").toStdString(),TRANS("End Time (100 ns)").toStdString(),
            TRANS("Duration (100 ns)").toStdString()},
        {TRANS("Instant").toStdString(),TRANS("Linear").toStdString(),TRANS("Exponential").toStdString(),
            TRANS("Logarithmic").toStdString(),TRANS("Sine").toStdString()},
        {TRANS("Stored Value").toStdString(),TRANS("Start From Current").toStdString(),TRANS("Neutral Value").toStdString()},
        {TRANS("Flip Vertical").toStdString(),TRANS("Flip Horizontal").toStdString()},
        TRANS("Vertical Scroll").toStdString()};
}

desktop::NativeParameterCurveProperties::State ProducerProperties::nativeParameterCurveState() const {
    const auto& track=*timeline_->selectedParamTrack();
    const auto& object=*timeline_->selectedParamObject();
    const auto& lane=*timeline_->selectedParamLane();
    const auto& curve=*timeline_->displayedParameterCurve();
    const auto meter=dm::trackMeter(document_->segment(),track.index);
    const bool musical=object.target.timeFormat==dm::paramTimeMusic;
    const bool velocity=dm::velocityParameter(object.target,lane);
    const bool instrument=dm::instrumentParameter(object.target,lane);
    const bool allowed=dm::velocityCurve(curve);
    const bool editable=timeline_->parameterCurveForProperties()!=nullptr;
    const bool canFlip=editable&&(velocity||instrument)&&allowed&&!curve.flags;
    const auto format=[&](Tick value){return (musical?gridPosition(meter,value):juce::String(value)).toStdString();};
    desktop::NativeParameterCurveProperties::State state;
    state.text={format(curve.start),format(curve.end),juce::String(curve.end-curve.start).toStdString(),
        juce::String(curve.from,5).toStdString(),juce::String(curve.to,5).toStdString()};
    state.musicalTime=musical;
    const bool canEditTime=editable&&musical;
    state.editable={canEditTime,canEditTime,canEditTime,editable,editable};
    state.choicesEditable=editable;
    state.modeEditable=!instrument;
    state.showFlip=velocity||instrument;
    state.canFlip={canFlip,canFlip&&canReverseParameterTime(curve.shape)};
    if(instrument)state.notice=lane.name+" (0–1)";
    else if(!velocity)state.notice="This target is saved. Playback supports the built-in Velocity Tool.";
    else if(!allowed)state.notice="The stored curve is outside the Velocity Tool's playback range.";
    const auto labels=nativeParameterCurveLabels();
    const auto store=[&](std::size_t group,auto value,const auto& values,const auto& names){
        const auto item=std::ranges::find(values,value);
        const auto slot=static_cast<std::size_t>(item-values.begin());
        state.selected[group]=static_cast<int>(slot)+1;
        state.choices[group]=item==values.end()?(TRANS("Preserved: ")+juce::String(static_cast<unsigned>(value))).toStdString():names[slot];
    };
    constexpr std::array shapes{music::ParameterShape::jump,music::ParameterShape::linear,
        music::ParameterShape::square,music::ParameterShape::inverseSquare,music::ParameterShape::sine};
    constexpr std::array modes{0u,1u,2u};
    store(0,curve.shape,shapes,labels.shapes);
    store(1,curve.flags,modes,labels.modes);
    return state;
}

void ProducerProperties::changeNativeParameterCurve(std::size_t field,const std::string& value) {
    constexpr std::array fields{"param.start","param.end","param.duration","param.from","param.to"};
    if(updating_||!nativeParameterCurveView()||!timeline_->parameterCurveForProperties()||field>=fields.size())return;
    try{apply(fields[field],juce::String(value));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::chooseNativeParameterCurve(std::size_t group,int choice) {
    constexpr std::array shapes{1,2,4,8,16};
    if(updating_||!nativeParameterCurveView()||!timeline_->parameterCurveForProperties()||choice<=0)return;
    const auto index=static_cast<std::size_t>(choice-1);
    try{
        if(group==0&&index<shapes.size())apply("param.shape",juce::String(shapes[index]));
        if(group==1&&index<3)apply("param.flags",juce::String(static_cast<int>(index)));
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::flipNativeParameterCurve(bool horizontal) {
    if(nativeParameterCurveView())flipParamCurve(horizontal);
}

void ProducerProperties::openNativeParameterCurveTab(std::size_t tab) {
    if(!nativeParameterCurveView()||tab==0||tab>=pages_.size())return;
    selectPropertyTab(static_cast<int>(tab));
    tabs_->onChange(static_cast<int>(tab),true);
}

Timeline* ProducerProperties::nativeStyleReferenceView() const {
    return showsStyleReferenceProperties() && document_ && timeline_->selectedStyleRef()
        ? static_cast<Timeline*>(timeline_) : nullptr;
}

desktop::NativeStyleReferenceProperties::Labels ProducerProperties::nativeStyleReferenceLabels() {
    return {TRANS("Style").toStdString(),TRANS("Measure").toStdString(),TRANS("Measure:").toStdString(),
        {TRANS("Increase Style Measure").toStdString(),TRANS("Decrease Style Measure").toStdString()}};
}

desktop::NativeStyleReferenceProperties::State ProducerProperties::nativeStyleReferenceState() {
    const auto& reference=*timeline_->selectedStyleRef();
    const auto& segment=document_->segment();
    const auto meter=dm::trackMeter(segment,reference.track);
    const auto measure=meter.position(reference.time).measure;
    const bool editable=segment.length>0&&!document_->root().find("LIST","sply");
    const auto& source=reference.source;
    styleChoices_=styleSources?styleSources(*document_):std::vector<StyleChoice>{};
    desktop::NativeStyleReferenceProperties::State state;
    if(source.assigned())state.source=source.name.empty()?source.filename:source.name;
    state.choices.reserve(styleChoices_.size());
    for(const auto& [choice,label]:styleChoices_){
        state.choices.push_back(label.toStdString());
        const bool matches=source.identity?source.identity==choice.identity:source.assigned()&&source.filename==choice.filename;
        if(matches&&state.selected==0){
            state.selected=static_cast<int>(state.choices.size());
            state.source=state.choices.back();
        }
    }
    state.measure=(reference.time==meter.measureStart(reference.time)?juce::String(measure):position(meter,reference.time)).toStdString();
    state.editable=editable;
    state.canStep={editable&&measure<meter.position(segment.length-1).measure,editable&&measure>1};
    return state;
}

void ProducerProperties::chooseNativeStyleReference(std::size_t index) {
    auto* view=nativeStyleReferenceView();
    if(updating_||!view||!assignStyleSource||index>=styleChoices_.size())return;
    const auto source=styleChoices_[index].first;
    try{assignStyleSource(*view,source);}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::changeNativeStyleReferenceMeasure(const std::string& value) {
    if(updating_||!nativeStyleReferenceView())return;
    try{apply("style.time",juce::String(value));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::stepNativeStyleReferenceMeasure(int delta) {
    auto* view=nativeStyleReferenceView();
    if(updating_||!view)return;
    const auto& reference=*view->selectedStyleRef();
    const auto& segment=document_->segment();
    const auto meter=dm::trackMeter(segment,reference.track);
    const auto measure=meter.position(reference.time).measure+delta;
    if(measure<1||measure>meter.position(segment.length-1).measure)return;
    try{view->editStyleRefTime(meter.time({measure,1,0}));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

Timeline* ProducerProperties::nativeLyricView() const {
    if(!showsLyricProperties())return nullptr;
    const auto* track=timeline_->selectedLyricTrack();
    return track&&track->issue.empty()&&timeline_->selectedLyric()?static_cast<Timeline*>(timeline_):nullptr;
}

desktop::NativeLyricProperties::State ProducerProperties::nativeLyricState() const {
    const auto& event=*timeline_->selectedLyric();
    const auto map=dm::trackMeter(document_->segment(),timeline_->selectedLyricTrack()->index);
    const auto start=map.position(event.time),belongs=map.position(event.logical);
    return {event.text,event.timing,{std::to_string(start.measure),std::to_string(start.beat),std::to_string(start.tick),
        std::to_string(belongs.measure),std::to_string(belongs.beat)}};
}

desktop::NativeLyricProperties::Labels ProducerProperties::nativeLyricLabels() {
    return {TRANS("Lyric").toStdString(),TRANS("Lyric Text").toStdString(),TRANS("Lyric:").toStdString(),
        TRANS("Timing").toStdString(),{TRANS("Quick response").toStdString(),TRANS("Before Time Stamp").toStdString(),
            TRANS("At Time Stamp").toStdString()}, {TRANS("Start Time:").toStdString(),TRANS("Belongs To:").toStdString(),
            TRANS("Bar").toStdString(),TRANS("Beat").toStdString(),TRANS("Tick").toStdString()}};
}

void ProducerProperties::changeNativeLyricText(const std::string& value) {
    if(updating_||!nativeLyricView())return;
    try{apply("lyric.text",juce::String::fromUTF8(value.c_str()));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::changeNativeLyricTiming(std::uint32_t timing) {
    if(updating_||!nativeLyricView())return;
    try{apply("lyric.timing",juce::String(timing));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::changeNativeLyricPosition(std::size_t field,const std::string& text,int delta) {
    if(updating_||!nativeLyricView())return;
    changeLyricPosition(field,juce::String(text),delta);
}

Timeline* ProducerProperties::nativeMarkerView() const {
    if(!showsMarkerProperties())return nullptr;
    const auto* track=timeline_->selectedMarkerTrack();
    return track&&track->issue.empty()&&(timeline_->selectedMarker()||timeline_->multipleMarkersSelected())?static_cast<Timeline*>(timeline_):nullptr;
}

desktop::NativeMarkerProperties::State ProducerProperties::nativeMarkerState() const {
    if(timeline_->multipleMarkersSelected())return {{"Multiple Markers Selected","0","0","0","0"},false};
    const auto& marker=*timeline_->selectedMarker();
    const auto map=dm::trackMeter(document_->segment(),timeline_->selectedMarkerTrack()->index);
    const auto position=map.gridPosition(marker.time);
    return {{marker.kind==dm::MarkerKind::play?"Marker":"Enter Switch Point",std::to_string(position.measure),
        std::to_string(position.beat),std::to_string(position.grid),std::to_string(position.tick)},true};
}

desktop::NativeMarkerProperties::Labels ProducerProperties::nativeMarkerLabels() {
    desktop::NativeMarkerProperties::Labels labels{.tab=TRANS("Marker/Enter Switch Point").toStdString(),
        .fields={TRANS("Type").toStdString(),TRANS("Measure").toStdString(),TRANS("Beat").toStdString(),
            TRANS("Grid").toStdString(),TRANS("Tick").toStdString()},.captions={}};
    for(std::size_t i=0;i<labels.fields.size();++i)labels.captions[i]=labels.fields[i]+TRANS(":").toStdString();
    return labels;
}

void ProducerProperties::changeNativeMarkerPosition(std::size_t field,const std::string& value) {
    constexpr std::array fields{"marker.kind","marker.measure","marker.beat","marker.grid","marker.tick"};
    if(updating_||!nativeMarkerView()||timeline_->multipleMarkersSelected()||field==0||field>=fields.size())return;
    try{apply(fields[field],juce::String::fromUTF8(value.c_str()));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

Timeline* ProducerProperties::nativeGrooveView() const {
    if(!showsGrooveLevelProperties())return nullptr;
    const auto* track=timeline_->selectedCommandTrack();
    return track&&track->issue.empty()?static_cast<Timeline*>(timeline_):nullptr;
}

desktop::NativeGrooveProperties::State ProducerProperties::nativeGrooveState() const {
    const auto* view=nativeGrooveView();
    if(!view)return {};
    const auto& command=*view->selectedCommand();
    const auto meter=dm::trackMeter(document_->segment(),view->selectedCommandTrack()->index);
    return {static_cast<int>(command.command),command.groove,command.range,command.repeat,
        position(meter,command.time).toStdString()};
}

desktop::NativeGrooveProperties::Labels ProducerProperties::nativeGrooveLabels() {
    return {TRANS("Groove").toStdString(),TRANS("Embellishment").toStdString(),
        TRANS("Custom Embellishment:").toStdString(),TRANS("Groove Level").toStdString(),TRANS("None").toStdString(),
        TRANS("No Groove Level").toStdString(),TRANS("Repeat Pattern").toStdString(),
        TRANS("(If multiple patterns at this groove)").toStdString(),TRANS("Position (M:B:T)").toStdString(),
        {TRANS("Intro").toStdString(),TRANS("Fill").toStdString(),TRANS("Break").toStdString(),
            juce::translate("Ending","End").toStdString(),TRANS("Custom").toStdString(),TRANS("None").toStdString(),
            TRANS("End and Intro").toStdString()},
        {TRANS("Random (default)").toStdString(),TRANS("Repeat Same").toStdString(),
            TRANS("Sequential from First").toStdString(),TRANS("Sequential from Random").toStdString(),
            TRANS("No Repeats").toStdString(),TRANS("Shuffle").toStdString()}};
}

void ProducerProperties::changeNativeGroove(desktop::NativeGrooveProperties::Field field,const std::string& text) {
    if(updating_||!nativeGrooveView())return;
    constexpr std::array names{"command.type","command.groove","command.range","command.noGroove","command.repeat","command.time"};
    try{apply(names[static_cast<std::size_t>(field)],juce::String(text));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

std::optional<desktop::NativeSignpostProperties::State> ProducerProperties::nativeSignpostState() const {
    if(!timeline_||!signpostGroupTab_)return std::nullopt;
    const auto flags=timeline_->signpostPropertiesFlags();
    return desktop::NativeSignpostProperties::State{
        flags.value_or(0)&~dm::signpostCadence,
        (flags.value_or(0)&dm::signpostCadence)!=0,flags.has_value(),timeline_->selectedSignpost()!=nullptr};
}

desktop::NativeSignpostProperties::Settings ProducerProperties::nativeSignpostSettings() {
    desktop::NativeSignpostProperties::Settings settings{
        TRANS("Signpost Group").toStdString(),TRANS("Precede Signpost with Cadence").toStdString(),"None",{}};
    for(unsigned index=0;index<15;++index){
        const auto mask=std::uint32_t{1}<<((index+8)%15);
        if(mask&dm::signpostGroupMask)settings.groups.push_back({mask,dm::signpostGroups(mask)});
    }
    return settings;
}

void ProducerProperties::changeSignpostGroup(std::uint32_t group) {
    if(updating_||!nativeSignpostState()||!timeline_->selectedSignpost())return;
    try{apply("signpost.group",juce::String::toHexString(static_cast<int>(group)));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::changeSignpostCadence(bool enabled) {
    if(updating_||!nativeSignpostState())return;
    if(!timeline_->selectedSignpost()){
        timeline_->setComposedSignpostCadenceDisplay(enabled);
        return;
    }
    try{apply("signpost.cadence",enabled?"1":"0");}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

std::optional<desktop::NativeTimedTrackProperties::State> ProducerProperties::timedTrackPropertiesState() const {
    const bool script=showsScriptTrackProperties();
    const bool signpost=showsSignpostTrackProperties();
    const bool marker=showsMarkerTrackProperties();
    const bool standalone=showsStandaloneTrackFlags();
    const bool nativeGroups=showsStandaloneTrackGroups();
    if(!document_||(!standalone&&!nativeGroups&&!script&&!signpost&&!marker&&!showsSegmentTriggerTrackProperties()))return {};
    const auto& tracks=document_->segment().tracks;
    const auto pattern=showsPatternTrackProperties();
    const auto index=pattern?patternTrackPart_->first:propertyTrack();
    const auto track=std::ranges::find(tracks,index,&dm::TrackInfo::index);
    if(track==tracks.end())return {};
    try{
        if(pattern){
            if(track->classId!=dm::patternTrackClass)return {};
            using Pane=desktop::NativeTimedTrackProperties;
            Pane::State state{};
            if(nativeGroups){
                state.groups=track->groups;
                state.groupsEditable=true;
                if(std::has_single_bit(track->groups))state.groupCaption=std::to_string(std::countr_zero(track->groups)+1);
                else state.groupCaption=track->groups?("Groups "+groups(track->groups)).toStdString():"None";
            }else{
                const auto flags=dm::trackFlags(document_->root(),track->index);
                for(std::size_t i=0;i<patternTrackFlagBits.size();++i){
                    const auto bit=patternTrackFlagBits[i];
                    state.flags[i]={bool(flags&bit),bit!=0&&i<Pane::recomposeOnPlay};
                }
                state.flags[Pane::transition].checked=(flags&0x1c00u)!=0;
                for(std::size_t i=0;i<state.transitionSources.size();++i)state.transitionSources[i]=(flags&(0x400u<<i))!=0;
            }
            return state;
        }
        if(nativeGroups){
            if(track->classId!=dm::chordTrackClass&&track->classId!=dm::chordMapTrackClass)return {};
            (void)dm::trackFlags(document_->root(),track->index);
            desktop::NativeTimedTrackProperties::State state{};
            state.groups=track->groups;
            state.groupsEditable=true;
            return state;
        }
        if(standalone){
            const auto type=track->classId;
            if(type==dm::paramTrackClass||type==dm::chordTrackClass||type==dm::chordMapTrackClass||hasTimingTrackFlags(type))
                return TrackPropertiesPanel::standaloneFlagsState(*document_,*track);
            return {};
        }
        const auto trackClass=script?dm::scriptTrackClass:signpost?dm::signpostTrackClass:
            marker?dm::markerTrackClass:dm::segmentTriggerClass;
        if(track->classId!=trackClass)return {};
        if(signpost||marker)return TrackPropertiesPanel::eventTrackState(*document_,*track,signpost);
        return TrackPropertiesPanel::timedTrackState(*document_,*track,script);
    }
    catch(const std::exception&){return {};}
}

desktop::NativeTimedTrackProperties::Labels ProducerProperties::timedTrackPropertiesLabels() const {
    auto labels=trackPropertiesPanel_->timedTrackLabels(showsSignpostTrackProperties(),showsMarkerTrackProperties());
    if(const bool groups=showsStandaloneTrackGroups();groups||showsStandaloneTrackFlags()){
        desktop::NativeTimedTrackProperties::TrackTabs tabs;
        tabs.arrowNavigation=tabs_->usesArrowNavigation();
        tabs.parameter=showsParameterTrackProperties();
        tabs.pattern=showsPatternTrackProperties();
        tabs.showGroups=groups;
        tabs.selected=static_cast<std::size_t>(std::ranges::find(pages_,page_)-pages_.begin());
        for(std::size_t i=0;i<pages_.size();++i){
            const auto index=static_cast<int>(i);
            tabs.tabs.push_back({tabs_->tabCaption(index).toStdString(),tabs_->preferredTabWidth(index)});
        }
        labels.insetTabs=true;
        labels.clockTimeHint.clear();
        labels.designOnlyHint=tabs.parameter?"The Audition (Design) Only save field is unverified.":"";
        if(tabs.pattern){
            labels.designOnlyHint=TRANS("The design-only track field has not been identified in the original files.").toStdString();
            if(groups)labels.patternGroup=desktop::NativeTimedTrackProperties::SingleGroupLabels{
                TRANS("Track Group").toStdString(),TRANS("Track Group:").toStdString(),
                TRANS("(Pattern Tracks can belong to only a\nsingle Track Group at any given time.)").toStdString()};
        }
        labels.externalTabs=std::move(tabs);
    }
    return labels;
}

bool ProducerProperties::showsStandaloneTrackFlags() const noexcept {
    return document_&&document_->kind()==dm::Kind::segment&&page_==trackFlagsPage&&(usesTrackPropertiesPanel()||showsPatternTrackProperties())
        &&!showsScriptTrackProperties()&&!showsSignpostTrackProperties()&&!showsMarkerTrackProperties()
        &&!showsSegmentTriggerTrackProperties();
}

bool ProducerProperties::showsStandaloneTrackGroups() const noexcept {
    return document_&&document_->kind()==dm::Kind::segment&&timeline_&&page_==5&&
        (chordTrackTabs_||lastKind_==Timeline::Selection::chordMapHeader||showsPatternTrackProperties());
}

void ProducerProperties::openNativeTrackTab(std::size_t index,bool keepTabFocus) {
    if((!showsStandaloneTrackFlags()&&!showsStandaloneTrackGroups())||index>=pages_.size()||pages_[index]==page_)return;
    selectPropertyTabFromNative(index,keepTabFocus);
}

void ProducerProperties::changeTimedTrackGroups(std::uint32_t mask) {
    if(showsPatternTrackProperties()){
        if(showsStandaloneTrackGroups()&&std::has_single_bit(mask))changePatternTrackGroups(mask);
        return;
    }
    if((mask&&(showsSegmentTriggerTrackProperties()||showsMarkerTrackProperties()||showsStandaloneTrackGroups()))||
        (std::has_single_bit(mask)&&showsSignpostTrackProperties()))trackPropertiesPanel_->changeGroups(mask);
}

void ProducerProperties::changeTimedTrackFlag(desktop::NativeTimedTrackProperties::Flag flag,bool set) {
    using Pane = desktop::NativeTimedTrackProperties;
    if(showsPatternTrackProperties()){
        if(showsStandaloneTrackFlags()&&flag<Pane::recomposeOnPlay)changePatternTrackFlag(patternTrackFlagBits[flag],set);
        return;
    }
    if(showsStandaloneTrackFlags()){
        const auto& tracks=document_->segment().tracks;
        const auto track=std::ranges::find(tracks,propertyTrack(),&dm::TrackInfo::index);
        if(track!=tracks.end())
            if(const auto bit=TrackPropertiesPanel::standaloneFlagBit(flag,track->classId))trackPropertiesPanel_->changeFlag(bit,set);
        return;
    }
    if(const auto signpost=showsSignpostTrackProperties();signpost||showsMarkerTrackProperties()){
        if(const auto bit=TrackPropertiesPanel::nativeEventTrackFlagBit(flag,signpost))trackPropertiesPanel_->changeFlag(bit,set);
        return;
    }
    const bool trigger=showsSegmentTriggerTrackProperties();
    if(!trigger&&!showsScriptTrackProperties())return;
    if(flag==Pane::designOnly)trackPropertiesPanel_->changeDesignOnly(set);
    else if(flag==Pane::play)trackPropertiesPanel_->changeFlag(dm::trackPlayEnabled,set);
    else if(flag==Pane::clockTime&&trigger)trackPropertiesPanel_->changeFlag(dm::trackClockTime,set);
}

void ProducerProperties::changeTimedTrackActivity(std::size_t activity) {
    if(showsSignpostTrackProperties()&&activity<=static_cast<std::size_t>(dm::SignpostActivity::bypass))
        trackPropertiesPanel_->changeActivity(static_cast<dm::SignpostActivity>(activity));
}

std::size_t ProducerProperties::nativeSignpostTrackPage() const {
    return signpostTrackPage_==signpostAuditionPage?2u:signpostTrackPage_==trackFlagsPage?1u:0u;
}

void ProducerProperties::rememberNativeSignpostTrackPage(std::size_t index) {
    if(showsSignpostTrackProperties())
        signpostTrackPage_=index==2?signpostAuditionPage:index==1?trackFlagsPage:5;
}
void ProducerProperties::refresh([[maybe_unused]] bool preserveFocusedText) {
    nativeFallbackRows_={};
    nativeFallbackRowsAvailable_=false;
    if(!showsSegmentLoopProperties())loopTiming_->clearEarlierEnd();
    const auto* groove=showsGrooveLevelProperties()?timeline_->selectedCommand():nullptr;
    const auto* lyric=showsLyricProperties()?timeline_->selectedLyric():nullptr;
    const bool script=document_&&document_->kind()==dm::Kind::script;
    const auto* embeddedContainer=document_&&embeddedContainer_?dm::embeddedContainer(document_->root()):nullptr;
    if(showsWaveProperties()&&document_){
        tabs_->setVisible(true);
        return;
    }
    if(dlsRegion_&&document_){
        tabs_->setVisible(true);
        return;
    }
    updating_=true;
    int rowY=52;
    bool showTrackProperties=false,showTrackScale=false;
    bool showParameterCurve=false;
    bool showPChannelPanel=false;
    const bool segment=document_&&document_->kind()==dm::Kind::segment;
    const bool bandEvent=segment&&bandAddress_&&bandAddress_->segmentEvent()&&bandInstrument_==SIZE_MAX;
    const bool container=document_&&document_->kind()==dm::Kind::container;
    const bool toolGraph=document_&&document_->kind()==dm::Kind::toolGraph;
    const bool mapChord=showsMapChord();
    tabs_->setVisible((segment&&(!bandAddress_||bandEvent))||showsPChannelProperties()||
        showsPatternNoteProperties()||motifIndex_.has_value()||container||toolGraph||script||mapChord);
    const bool hasTabs = tabs_->isVisible();
    const bool trackPropertiesPage=usesTrackPropertiesPanel();
    const bool parameterTrackFlags=showsParameterTrackProperties()&&page_==trackFlagsPage;
    const bool echoParameterCurve=showsEchoParameterCurveProperties();
    const auto add=[&](const std::string& id,const juce::String& title,const juce::String& value,Choices options=Choices{},bool enabled=true) {
        if(nativeFallbackRows_.rows.empty())nativeFallbackRows_.firstRowY=rowY;
        desktop::NativePropertyRows::Row nativeRow{id,TRANS(title).toStdString(),value.toStdString(),{},enabled};
        for(const auto& [key,caption]:options)
            nativeRow.choices.push_back({key.toStdString(),TRANS(caption).toStdString()});
        if(!options.empty()&&std::ranges::find(nativeRow.choices,nativeRow.value,&desktop::NativePropertyRows::Choice::value)==nativeRow.choices.end())
            nativeRow.choices.push_back({nativeRow.value,(TRANS("Preserved: ")+value).toStdString()});
        nativeFallbackRows_.rows.push_back(std::move(nativeRow));
        const bool timing=id.starts_with("tempo.")||id.starts_with("meter.");
        const bool marker=id.starts_with("marker.");
        rowY+=timing?21:marker?22:50;
    };
    juce::String notice;
    const auto displayChord=[&]([[maybe_unused]] const dm::ChordEvent& chord,[[maybe_unused]] std::size_t owner){
    };
    if(!document_)notice="Select a document or an event.";
    else if(mapChord){
        if(const auto chord=mapChordEvent())displayChord(*chord,mapChord_->index);
    }
    else if(page_==patternNotePage||page_==patternNoteVariationsPage) {
    }
    else if(trackPropertiesPage) {
        const auto* chord=chordTrackTabs_?timeline_->selectedChordTrack():nullptr;
        const auto& tracks=document_->segment().tracks;
        const auto index=chord?chord->index:propertyTrack();
        const auto track=std::ranges::find(tracks,index,&dm::TrackInfo::index);
        const auto classId=segmentTriggerTrackTabs_?dm::segmentTriggerClass:scriptTrackTabs_?dm::scriptTrackClass:
            parameterTrackFlags?dm::paramTrackClass:signpostTrackTabs_?dm::signpostTrackClass:
            chordTrackTabs_?dm::chordTrackClass:markerTrackTabs_?dm::markerTrackClass:dm::chordMapTrackClass;
        if(track!=tracks.end()&&(track->classId==classId||
            (timingTrackTabs_&&page_==trackFlagsPage&&hasTimingTrackFlags(track->classId))))try {
            rowY=page_==trackFlagsPage?148:138;
            const auto key=chord?std::optional(chord->key):std::nullopt;
            trackPropertiesPanel_->bind(*document_,*track,key,page_==chordKeyPage);
            showTrackProperties=true;
            if(page_==chordKeyPage&&chord){
                rowY+=5;
                add("chord.keyRoot",juce::String::fromUTF8("Key Root (0–23)"),juce::String(chord->key.root));
                add("chord.keyScale","Key Scale (hex)",juce::String::toHexString(chord->key.scale));
                showTrackScale=true;
                rowY+=50;
            }
        }catch(const std::exception& e){notice=e.what();}
    }
    else if(motifIndex_){
        const auto motif=readBoundMotif(*document_,*motifIndex_);
        const auto repeats=motif.motif.value_or(dm::StyleMotifSettings{}).repeats;
        if(repeats!=UINT32_MAX)motifFiniteRepeats_=repeats;
    }
    else if(bandEvent){try{
        const auto& segmentView=document_->segment();
        const auto event=std::ranges::find(segmentView.bands,*bandAddress_,&dm::BandEvent::address);
        if(event==segmentView.bands.end())throw std::runtime_error("Band event is no longer available");
    }catch(const std::exception& e){notice=e.what();}}
    else if(bandAddress_){try{
        const auto band=dm::inspectBand(dm::bandAt(document_->root(),*bandAddress_));
        rowY=3;
        if(bandInstrument_<band.instruments.size()&&page_==pchannelPage){
            showPChannelPanel=true;
        }else if(bandInstrument_<band.instruments.size()){
            const auto& i=band.instruments[bandInstrument_];const Choices yesNo{{"0","No"},{"1","Yes"}};
            add("band.program","Program (1-128)",juce::String((i.patch&127)+1));
            add("band.msb","Bank MSB",juce::String((i.patch>>16)&127));add("band.lsb","Bank LSB",juce::String((i.patch>>8)&127));add("band.drums","Percussion",i.patch&0x80000000u?"1":"0",yesNo);
            add("band.keys","DLS Download Keys",music::keyRanges(i.keys));
            add("band.transpose","Transpose (semitones)",juce::String(i.transpose.value_or(0)));
            add("band.bankEnabled","Apply Bank",i.flags&2?"1":"0",yesNo);
        }
        if(!showPChannelPanel){
            add("band.name","Band Name",band.name);
            if(bandAddress_->segmentEvent()){const auto events=dm::inspectBands(document_->root());const auto e=std::find_if(events.begin(),events.end(),[&](const auto& value){return value.address==*bandAddress_;});if(e!=events.end()){add("band.logical","Logical Time (ticks)",juce::String(static_cast<juce::int64>(e->logical)));add("band.physical","Physical Time (ticks)",juce::String(static_cast<juce::int64>(e->physical)));}}
        }
    }catch(const std::exception& e){notice=e.what();}}
    else if(container||toolGraph||script||embeddedContainer){
        rowY=8;
        if(page_==objectInfoPage){
            if(container||toolGraph){
            }else{
                const auto id=dm::objectIdentity(embeddedContainer?*embeddedContainer:document_->root());
                add("object.id","GUID",id?guidText(*id):juce::String{}, {},false);
                add("object.file","File",document_->path().empty()?"Unsaved":document_->path().string(),{},false);
            }
        }else if(!script||embeddedContainer){
        }
    }
    else if(!segment)notice=document_->kind()==dm::Kind::dls?"Use the DLS window to edit Instrument, Region, Sample / Loop, Envelope and PCM.":document_->kind()==dm::Kind::wave?"Use the Wave window for sample / loop, PCM selection, audition and export. Placement belongs to the Segment Wave Track.":document_->kind()==dm::Kind::style?"Use the Style and Pattern windows to edit tempo, meter, Patterns, Motifs and Parts.":document_->kind()==dm::Kind::chordMap?"Use the ChordMap window to edit the palette, graph connections and SignPosts.":"The document is retained. Its property pages are not available yet.";
    else {
        const auto& s=document_->segment();const music::MeterMap map(s.meters);
        if(page_==0) {
        } else if(page_==1) {
            auto& finite=finiteLoopRepeats_[document_];
            const auto saveSerial=document_->saveSerial();
            if(finite.saveSerial!=saveSerial)finite={saveSerial,{}};
            if(s.repeats!=UINT32_MAX)finite.value=s.repeats;
        } else if(page_==2) {
        } else if(page_==3) {
        } else if(page_==18) {
        } else if(page_==patternSwitchPage) {
        } else if(page_==patternCurveVariationsPage) {
        } else if(page_==4) {
        } else if(page_==17) {
        } else if(page_==5) {
            if(!nativeRowsPage()){
            const auto track=propertyTrack();
            const auto ref=std::find_if(s.tracks.begin(),s.tracks.end(),[&](const auto& t){return t.index==track;});
            if(ref==s.tracks.end())notice="Select a track or Part.";
            else {
                notice=juce::String(ref->name)+" track";
                add("groups","Track Groups (1-32)",groups(ref->groups),{},ref->classId!=dm::scriptTrackClass);
            }
            }
        } else if(page_==6) {
            const auto wave=timeline_?timeline_->selectedWave():std::nullopt;
            notice=wave?"Drag to move or resize. Double-click for source, loop and mix settings.":"Paste at the cursor in this Part, or double-click the lane to open it.";
            if(timeline_&&timeline_->selectedWaveCount()>1)
                notice=juce::String(timeline_->selectedWaveCount())+" Wave events selected. Drag to move them together.";
            if(wave){
                add("wave.time",wave->clockTime?"Start (100 ns)":"Start (ticks)",juce::String(wave->placement.time));
                add("wave.duration",wave->clockTime?"Duration (100 ns)":"Duration (ticks)",juce::String(wave->placement.duration));
                add("wave.offset","Source offset (100 ns)",juce::String(wave->placement.offset),{},false);
                add("wave.channel","PChannel",juce::String(static_cast<juce::int64>(wave->pchannel)+1),{},false);
            }
        } else if(page_==7||page_==chordInversionPage) {
            const auto* track=timeline_?timeline_->selectedChordTrack():nullptr;
            const auto* chord=timeline_?timeline_->selectedChord():nullptr;
            if(track&&chord)displayChord(*chord,track->index);
            else notice="Double-click a beat to insert a Chord. The Track tab holds the key and groups.";
        } else if(page_==groovePage) {
            const auto* track=timeline_?timeline_->selectedCommandTrack():nullptr;
            if(track&&!track->issue.empty())notice=juce::String(track->issue);
            else if(!groove)notice=TRANS("Choose an empty measure in Grooves to insert a Command.");
        } else if(page_==10) {
            const auto* track=timeline_?timeline_->selectedMarkerTrack():nullptr;
            const auto* event=timeline_?timeline_->selectedMarker():nullptr;
            if(track&&!track->issue.empty())notice=juce::String(track->issue);
            else if(timeline_&&timeline_->multipleMarkersSelected()){
                rowY=8;
                add("marker.kind","Type","Multiple Markers Selected",{},false);
                rowY=40;
                add("marker.measure","Measure","0",{},false);
                add("marker.beat","Beat","0",{},false);
                add("marker.grid","Grid","0",{},false);
                add("marker.tick","Tick","0",{},false);
            }
            else if(!event)notice="Double-click the Play Marker or Enter lane to place a Marker.";
            else {
                rowY=8;
                const auto pos=dm::trackMeter(s,track->index).gridPosition(event->time);
                add("marker.kind","Type",event->kind==dm::MarkerKind::play?"Marker":"Enter Switch Point",{},false);
                rowY=40;
                add("marker.measure","Measure",juce::String(static_cast<juce::int64>(pos.measure)));
                add("marker.beat","Beat",juce::String(pos.beat));
                add("marker.grid","Grid",juce::String(pos.grid));
                add("marker.tick","Tick",juce::String(static_cast<juce::int64>(pos.tick)));
            }
        } else if(page_==lyricPage) {
            const auto* track=timeline_?timeline_->selectedLyricTrack():nullptr;
            if(track&&!track->issue.empty())notice=juce::String(track->issue);
            else if(!lyric)notice="Double-click the Lyric strip to add text.";
        } else if(page_==12) {
        } else if(page_==13||page_==paramObjectPage) {
            const auto* track=timeline_?timeline_->selectedParamTrack():nullptr;
            const auto* object=timeline_?timeline_->selectedParamObject():nullptr;
            const auto* lane=timeline_?timeline_->selectedParamLane():nullptr;
            const auto* curve=timeline_?timeline_->displayedParameterCurve():nullptr;
            if(track&&!track->issue.empty())notice=juce::String(track->issue);
            else if(track){
                const bool velocity=object&&lane&&dm::velocityParameter(object->target,*lane);
                if(!object)notice="Right-click the strip and choose Add New Parameter.";
                else if(!velocity)notice="This target is saved. Playback supports the built-in Velocity Tool.";
                else if(!curve&&page_==13)notice="Right-click the strip and choose Draw Curve.";
                else if(curve&&!dm::velocityCurve(*curve))notice="The stored curve is outside the Velocity Tool's playback range.";
                if(echoParameterCurve&&timeline_->selectedEchoParameterName().isNotEmpty()){
                    try {
                        const bool clockTime=(dm::trackFlags(document_->root(),track->index)&dm::trackClockTime)!=0;
                        const bool referenceMilliseconds=clockTime&&timeline_->isVertical()&&
                            object&&object->target.timeFormat==dm::paramTimeReference;
                        echoCurveTiming_->setMode(clockTime,referenceMilliseconds);
                        showParameterCurve=true;
                        notice.clear();
                    }catch(const std::exception& e){notice=e.what();}
                }
            }
        } else if(page_==14) {
            const auto* track=timeline_?timeline_->selectedSegmentRefTrack():nullptr;
            const auto* event=timeline_?timeline_->selectedSegmentRef():nullptr;
            if(track&&!track->issue.empty())notice=track->issue;
            else if(event&&!event->issue.empty())notice=event->issue;
            else if(!event)notice="Double-click to assign another Segment or a Style Motif.";
            else {
                const bool secondary=event->playFlags&dm::triggerSecondary,control=event->playFlags&dm::triggerControl;
                notice=control?"Control Secondary can set shared Tempo, Chord, Command, and Mute.":secondary?"Secondary plays alongside the current Primary.":"Primary replaces the playing Segment.";
                if((event->playFlags&~dm::supportedTriggerPlayFlags)||(event->itemFlags&~dm::triggerMotif)||(control&&!secondary)||
                    !dm::validQueueTiming(event->playFlags))notice="Unsupported launch flags are saved for later playback support.";
                else if(event->playFlags&dm::triggerQueue)notice=secondary?"Secondary Queue needs a preceding playback instance.":"Primary Queue waits for the preceding Primary to finish.";
                const auto meter=dm::trackMeter(s,track->index);
                add("ref.time","Start Time (Bar:Beat:Tick)",position(meter,event->time));
                add("ref.logical","Belongs To (M:B:T)",position(meter,event->logical));
                const auto name=event->reference?event->reference->name:std::string("Unassigned");
                add("ref.target","Target",juce::String::fromUTF8(name.c_str()),{},false);
                if(event->itemFlags&dm::triggerMotif)add("ref.motif","Motif",juce::String::fromUTF8(event->motif.c_str()),{},false);
                if(event->reference)add("ref.file","Filename",juce::String::fromUTF8(event->reference->filename.c_str()),{},false);
                add("ref.playFlags","Play Flags (hex)",juce::String::toHexString(event->playFlags));
                add("ref.itemFlags","Item Flags (hex)",juce::String::toHexString(event->itemFlags),{},false);
            }
        } else if(page_==16) {
            const auto* track=timeline_?timeline_->selectedScriptTrack():nullptr;
            const auto* event=timeline_?timeline_->selectedScriptCall():nullptr;
            if(track&&!track->issue.empty())notice=track->issue;
            else if(event&&!event->issue.empty())notice=event->issue;
            else if(!event)notice="Right-click the Script strip and choose Insert.";
            else {
                if(track->referenceTime)notice="This track uses reference time. Music-time tracks can call routines during playback.";
                const auto meter=dm::trackMeter(s,track->index);
                add("script.time",track->referenceTime?"Start Time (100 ns)":"Start Time (Measure:Beat:Tick)",
                    track->referenceTime?juce::String(event->time):position(meter,event->time),{},!track->referenceTime);
                add("script.logical",track->referenceTime?"Belongs To (100 ns)":"Belongs To (M:B:T)",
                    track->referenceTime?juce::String(event->logical):position(meter,event->logical),{},!track->referenceTime);
                const auto name=event->reference?(event->reference->name.empty()?event->reference->filename:event->reference->name):"<None>";
                add("script.source","Script",juce::String(name),{},false);
                add("script.routine","Routine",event->routine.empty()?juce::String("<None>"):juce::String(event->routine),{},false);
                add("script.timing","Timing",juce::String(event->timing),
                    {{"1","Quick response"},{"2","Before Time Stamp"},{"4","At Time Stamp"}},!track->referenceTime);
            }
        } else if(page_==chordMapPage) {
        } else if(page_==sequencePartPage) {
        } else if(page_==trackFlagsPage) {
        } else if(page_==styleSeedPage) {
        }
    }
    if(!showParameterCurve)echoCurveTiming_->clearClockEnd();
    nativeFallbackRows_.notice=notice.toStdString();
    if(timeline_)nativeFallbackRows_.track=propertyTrack();
    nativeFallbackRowsAvailable_=(!hasTabs||!pages_.empty())&&!showTrackProperties&&!showTrackScale&&!showParameterCurve;
    updating_=false;
}
void ProducerProperties::toggleChordTone(unsigned level,unsigned note,bool scale){
    const auto mapChord=mapChordEvent();
    const auto* chord=mapChord?&*mapChord:timeline_?timeline_->selectedChord():nullptr;
    if(!chord)return;
    const auto selected=music::subChordForLevel(chord->harmony,level);
    if(!selected)return;
    auto sub=chord->harmony.subChords[*selected];
    if(scale){
        const auto value=music::toggleScaleTone({sub.scaleRoot,sub.scale},note);
        if(!value)return;
        sub.scale=value->scale;
    }else{
        const auto value=music::toggleChordTone(sub,note);
        if(!value){refresh();if(failure)failure("A Chord needs a tone and must fit 24 semitones from its root.");return;}
        sub=*value;
    }
    chordLevel_=level;
    try{editChordLevel(level,*selected,sub);}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
void ProducerProperties::editChordLevel(unsigned level,std::size_t layer,const music::SubChord& sub){
    if(showsMapChord()){
        const auto address=*mapChord_;
        const auto chord=mapChordValue();
        if(!chord)return;
        auto value=chord->subChords.at(layer);
        value.harmony=sub;
        editDocument(address.owner==dm::ChordMapChordOwner::node?"Chord Properties":"Signpost Chord Properties",[&](auto& root){
            dm::setChordMapSubChord(root,address,layer,value);
        });
    }else if(timeline_)timeline_->editChordLevel(level,sub);
}
void ProducerProperties::transposeChord(int semitones){
    if(auto chord=mapChordEvent()){
        if(!transposeMapSignpost(chord->harmony,semitones))return;
        const auto address=*mapChord_;
        auto value=mapChordValue();
        if(!value)return;
        try{editDocument(address.owner==dm::ChordMapChordOwner::node?"Transpose Chord":"Transpose Signpost Chord",[&](auto& root){
            for(std::size_t layer=0;layer<value->subChords.size();++layer){
                auto& sub=value->subChords[layer];
                sub.harmony=chord->harmony.subChords[layer];
                dm::setChordMapSubChord(root,address,layer,sub);
            }
        });}catch(const std::exception& e){if(failure)failure(e.what());return;}
        refresh();
        return;
    }
    if(!timeline_)return;
    const auto* chord=timeline_->selectedChord();
    if(!chord)return;
    auto value=*chord;
    if(!music::transposeHarmony(value.harmony,semitones,true))return;
    try{timeline_->editChord(std::move(value));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
void ProducerProperties::editDocument(const std::string& label,const std::function<void(producer::formats::Chunk&)>& edit){if(document_&&document_->apply(label,edit)&&changed)changed();}
void ProducerProperties::renameBandEvent(const juce::String& name) {
    if(updating_||!bandAddress_)return;
    try{apply("band.name",name);}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
void ProducerProperties::submitBandTime(std::size_t field,const juce::String& text,int delta) {
    if(updating_||!bandAddress_||field>=5)return;
    if(!nativeBandEventTarget())return;
    try{
        const auto address=*bandAddress_;
        const auto& segment=document_->segment();
        const auto event=std::ranges::find(segment.bands,address,&dm::BandEvent::address);
        if(event==segment.bands.end())throw std::runtime_error("Band event is no longer available");
        const auto map=dm::trackMeter(segment,address.track);
        const auto value=integer(text,field==2?INT32_MIN:1,INT32_MAX)+delta;
        const bool belongs=field>=3;
        auto position=belongs?map.position(event->logical):bandStartPosition(map,event->physical);
        if(field==0||field==3){
            if(value<1||value>INT32_MAX)throw std::runtime_error("Invalid Band bar");
            position.measure=value;
        }else if(field==1||field==4){
            if(value<1||value>255)throw std::runtime_error("Invalid Band beat");
            position.beat=static_cast<int>(value);
        }else position.tick=value;
        const auto time=belongs?map.time(position):map.time({position.measure,position.beat,0})+position.tick;
        const auto logical=belongs?time:event->logical;
        const auto physical=belongs?event->physical:time;
        if(logical!=event->logical||physical!=event->physical)
            editDocument("Band Properties",[&](auto& root){
                const auto band=dm::bandAt(root,address);
                dm::setBandEvent(root,address.track,address.event,logical,physical,band);
            });
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
void ProducerProperties::changeLyricPosition(std::size_t field,const juce::String& text,int delta) {
    const auto* track=timeline_->selectedLyricTrack();
    const auto* event=timeline_->selectedLyric();
    if(!track||!event)return;
    try{
        const auto map=dm::trackMeter(document_->segment(),track->index);
        auto updated=*event;
        const bool belongs=field>=3;
        auto& time=belongs?updated.logical:updated.time;
        auto pos=map.position(time);
        const auto value=integer(text,field==2?0:1,INT32_MAX)+delta;
        if(value<(field==2?0:1)||value>INT32_MAX)
            throw std::runtime_error("Value is outside the allowed range");
        if(field==0||field==3)pos.measure=value;
        else if(field==1||field==4)pos.beat=static_cast<int>(value);
        else pos.tick=value;
        time=map.time(pos);
        if(time!=(belongs?event->logical:event->time))timeline_->editLyric(std::move(updated));
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
void ProducerProperties::flipParamCurve(bool horizontal) {
    if(updating_)return;
    const bool echo=showsEchoParameterCurveProperties();
    if(echo&&!timeline_->selectedParamCurveGroup().empty()){
        if(!horizontal)try{timeline_->flipSelectedParamCurvesVertically();}
        catch(const std::exception& e){if(failure)failure(e.what());}
        return;
    }
    const auto* selected=timeline_?timeline_->parameterCurveForProperties():nullptr;
    if(!selected||selected->flags||!(echo?music::knownParameterShape(selected->shape):dm::velocityCurve(*selected)))return;
    auto curve=*selected;
    if(horizontal){
        if(!canReverseParameterTime(curve.shape))return;
        std::swap(curve.from,curve.to);
    }else{
        const float maximum=echo?dm::echoParameterMaximum:1.0f;
        curve.from=maximum-curve.from;curve.to=maximum-curve.to;
    }
    try{timeline_->editParamCurve(curve);}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
void ProducerProperties::updateStyleSeed(std::optional<std::uint32_t> value,std::optional<bool> enabled) {
    const auto track=timeline_?timeline_->selectedStyleTrack():std::nullopt;
    if(!track||!document_||document_->root().find("LIST","sply"))return;
    try{
        const auto previous=dm::styleTrackSeed(document_->root(),*track);
        auto seed=previous;
        seed.enabled=enabled.value_or(previous.enabled);
        if(value)seed.value=*value;
        if((seed.enabled!=previous.enabled||seed.value!=previous.value)&&
            document_->apply("Style Track Seed",[&](auto& root){dm::setStyleTrackSeed(root,*track,seed);})){
            if(seed.enabled&&styleSeedApplied)styleSeedApplied(*document_,*track);
            if(changed)changed();
        }
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
void ProducerProperties::generateStyleSeed(){
    const auto value=static_cast<std::uint32_t>(juce::Random::getSystemRandom().nextInt());
    updateStyleSeed(value?value:1);
}

void ProducerProperties::showStyleSeedDialog(void* window,std::function<void()> restoreFocus){
    const auto state=nativeStyleSeedState();
    if(!state.seedEnabled||!state.editable)return;
    const auto track=timeline_?timeline_->selectedStyleTrack():std::nullopt;
    if(!track||!document_)return;
    const auto seed=dm::styleTrackSeed(document_->root(),*track);
    const auto finish=[safe=Reference(this),owner=document_,track,
                       revision=document_->revision(),restore=std::move(restoreFocus)](std::optional<std::uint32_t> value){
        if(!safe||safe->document_!=owner||!safe->timeline_||safe->timeline_->selectedStyleTrack()!=track)return;
        if(value&&owner->revision()==revision)safe->updateStyleSeed(value);
        if(safe&&restore)restore();
    };
    styleSeedSheet_.show(window,desktop::StyleSeedContent::title,true,finish,
        std::to_string(seed.value),TRANS("Variation Seed").toStdString(),TRANS("Cancel").toStdString(),
        [](const std::string& text){return parseStyleSeed(juce::String::fromUTF8(text.c_str()));});
}
void ProducerProperties::editMotif(const std::string& label,const std::function<void(producer::formats::Chunk&,std::size_t)>& edit){
    if(updating_||!document_||!motifIndex_)return;
    try{
        const auto index=*motifIndex_;
        editDocument(label,[&](auto& root){edit(root,index);});
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::showMotifLengthDialog(void* owner,std::function<void()> restoreFocus) {
    if(!document_||!motifIndex_)return;
    const auto focusAndApply=[safe=Reference(this),
        document=document_,index=*motifIndex_,revision=document_->revision(),restoreFocus=std::move(restoreFocus)]
        (const std::optional<juce::String>& text){
        if(!safe||safe->document_!=document||safe->motifIndex_!=index||document->revision()!=revision)return;
        if(text)try{
            const auto length=static_cast<unsigned>(integer(*text,1,999));
            safe->editMotif("Motif Properties",[length](auto& root,auto motifIndex){
                const auto motif=dm::inspectStyle(root).patterns.at(motifIndex);
                auto header=motif.settings;
                header.measures=length;
                dm::changeStylePattern(root,motifIndex,motif.name,header);
            });
        }catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
        if(restoreFocus)restoreFocus();
    };
    const auto currentLength=juce::String(readBoundMotif(*document_,*motifIndex_).settings.measures);
    desktop::TextEntryContent::Layout layout{"Motif Length",{},"Measure(s)","OK",43,
        "Motif Length display unavailable","PRODUCER_MOTIF_LENGTH_SURFACE_FAILURE",true,
        TRANS("Motif Length in Measures").toStdString(),3};
    if(!motifLengthDialog_)motifLengthDialog_=std::make_unique<desktop::AppKitTextEntrySheet>();
    motifLengthDialog_->show(owner,std::move(layout),currentLength.toStdString(),
        [focusAndApply](std::optional<std::string> entered){
            focusAndApply(entered?std::optional(juce::String::fromUTF8(entered->c_str())):std::nullopt);
        });
}
void ProducerProperties::editPatternTrack(int page,const char* label,const std::function<void(producer::formats::Chunk&)>& edit){
    if(updating_||!showsPatternTrackProperties()||page_!=page)return;
    const auto track=patternTrackPart_->first;
    try{editDocument(label,[&](auto& root){edit(dm::patternTrackAt(root,track));});}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::changePatternTrackGroups(std::uint32_t groups){
    if(updating_||!showsPatternTrackProperties()||page_!=5||!std::has_single_bit(groups))return;
    const auto track=patternTrackPart_->first;
    try{editDocument("Pattern Track Group Assignment",[&](auto& root){dm::setTrackGroups(root,track,groups);});}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::changePatternTrackFlag(std::uint32_t flag,bool enabled){
    if(updating_||!showsPatternTrackProperties()||page_!=trackFlagsPage||!flag)return;
    const auto track=patternTrackPart_->first;
    try{editDocument("Pattern Track Flags",[&](auto& root){dm::setTrackFlag(root,track,flag,enabled);});}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
music::HarmonyTimeline ProducerProperties::patternTrackHarmony() const {
    const auto& segment=document_->segment();
    const auto track=std::ranges::find(segment.tracks,patternTrackPart_->first,&dm::TrackInfo::index);
    if(track==segment.tracks.end())throw std::runtime_error("The Pattern Track is no longer available");
    return dm::segmentHarmony(segment,0,track->groups);
}
void ProducerProperties::openPatternTrackPart(){
    if(showsPatternTrackProperties()&&timeline_->openPatternTrack)
        timeline_->openPatternTrack(patternTrackPart_->first,patternTrackPart_->second,PatternEditorPage::part);
}

void ProducerProperties::renamePatternTrackPart(const std::string& name){
    editPatternTrack(patternTrackPartPage,"Pattern Track Part Name",[&](auto& payload){
        dm::renameEmbeddedPatternPartRef(payload,patternTrackPart_->second,name);
    });
}

void ProducerProperties::changePatternTrackPartChannel(const juce::String& input,int step){
    editPatternTrack(patternTrackPartPage,"Pattern Track Part PChannel",[&](auto& payload){
        const auto reference=patternTrackPart_->second;
        const auto style=dm::inspectStyle(payload);
        auto part=style.patterns.at(0).parts.at(reference);
        const auto previous=part.pchannel.value_or(part.logicalPart);
        const auto maximum=std::max<Tick>(999,static_cast<Tick>(previous)+1);
        const auto value=std::clamp(integer(input,1,maximum)+step,Tick{1},maximum);
        const auto channel=static_cast<std::uint32_t>(value-1);
        if(channel!=previous){
            part.pchannel=channel;
            dm::changeStylePartRef(payload,0,reference,part);
        }
    });
}

void ProducerProperties::renamePatternTrackChannel(std::uint32_t channel,const juce::String& name){
    if(updating_||!showsPatternTrackProperties()||page_!=patternTrackPartPage||!timeline_->renamePChannel)return;
    try{timeline_->renamePChannel(channel,name);}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::changePatternTrackPartVariation(bool lock,std::uint8_t value){
    editPatternTrack(patternTrackPartPage,lock?"Pattern Track Variation Lock":"Pattern Track Variation Play Order",
        [&](auto& payload){
            const auto reference=patternTrackPart_->second;
            const auto style=dm::inspectStyle(payload);
            auto part=style.patterns.at(0).parts.at(reference);
            (lock?part.variationLock:part.variationMode)=value;
            dm::changeStylePartRef(payload,0,reference,part);
        });
}

void ProducerProperties::changePatternTrackPartMode(std::uint8_t mode){
    editPatternTrack(patternTrackPartPage,"Pattern Track Default Play Mode",[&](auto& payload){
        dm::changeEmbeddedPatternPartPlayMode(payload,patternTrackPart_->second,mode,patternTrackHarmony());
    });
}

void ProducerProperties::changePatternTrackPartChordLevel(std::uint8_t level){
    editPatternTrack(patternTrackPartPage,"Pattern Track Chord Level",[&](auto& payload){
        dm::changeEmbeddedPatternPartChordLevel(payload,patternTrackPart_->second,level,patternTrackHarmony());
    });
}

void ProducerProperties::changePatternTrackPartInversion(dm::StyleInversionSettings value){
    editPatternTrack(patternTrackPartPage,"Pattern Track Inversion Boundaries",[&](auto& payload){
        const auto reference=patternTrackPart_->second;
        const auto style=dm::inspectStyle(payload);
        const auto level=style.patterns.at(0).parts.at(reference).subChordLevel;
        const auto harmony=patternTrackHarmony();
        dm::editEmbeddedPatternPart(payload,reference,[&](auto& pattern,auto part){
            dm::setStylePartInversion(pattern,part,value,&harmony,level);
        });
    });
}

void ProducerProperties::showPatternTrackLayoutDialog(bool length,void* ownerView,std::function<void()> restoreFocus){
    if(!showsPatternTrackProperties()||page_!=patternTrackPatternPage)return;
    const auto selection=patternTrackPart_;
    const auto owner=document_;
    try{
        const auto style=dm::inspectStyle(dm::patternTrackAt(owner->root(),selection->first));
        const auto& pattern=style.patterns.at(0);
        const auto apply=[safe=Reference(this),owner,selection,
                          revision=owner->revision(),length,settings=pattern.settings,name=pattern.name,
                          restoreFocus=std::move(restoreFocus)](auto value){
            if(!safe||safe->document_!=owner||safe->patternTrackPart_!=selection||
               safe->page_!=patternTrackPatternPage)return;
            if(value&&owner->revision()==revision){
                auto updated=settings;
                if constexpr(std::is_same_v<typename decltype(value)::value_type,unsigned>)updated.measures=*value;
                else updated.meter=*value;
                if(updated.measures!=settings.measures||updated.meter!=settings.meter)
                    safe->editPatternTrack(patternTrackPatternPage,length?"Pattern Track Length":"Pattern Track Time Signature and Grid",
                        [&](auto& payload){dm::changeStylePattern(payload,0,name,updated);});
            }
            if(restoreFocus)restoreFocus();
        };
        if(length){
            nativePatternLength_=std::make_unique<desktop::PatternLengthDialog>(pattern.settings.measures);
            if(!nativePatternLength_->show(ownerView,apply))nativePatternLength_.reset();
        }else{
            const auto& meter=pattern.settings.meter;
            nativeTimeSignature_=std::make_unique<desktop::TimeSignatureDialog>(
                desktop::TimeSignatureDialog::Meter{meter.beats,meter.denominator,meter.grids},true);
            if(!nativeTimeSignature_->show(ownerView,[apply](auto value){
                std::optional<dm::StyleMeter> meter;
                if(value)meter.emplace(value->beats,value->denominator,value->grids);
                apply(meter);
            }))nativeTimeSignature_.reset();
        }
    }catch(const std::exception& e){if(failure)failure(e.what());}
}
void ProducerProperties::showPatternPartLengthDialog(void* ownerView,std::function<void()> restoreFocus){
    if(!showsPatternTrackProperties()||page_!=patternTrackPartPage)return;
    const auto owner=document_;
    const auto selection=patternTrackPart_;
    try{
        const auto style=dm::inspectStyle(dm::patternTrackAt(owner->root(),selection->first));
        const auto& part=style.parts.at(style.patterns.at(0).parts.at(selection->second).part);
        const auto anchor=ownerView;
        extraBarsDialog_=desktop::patternPartLengthDialog(anchor,owner->root(),part,
            [safe=Reference(this),owner,selection,revision=owner->revision(),
             oldMeasures=part.measures,oldBars=part.extraBars,restoreFocus=std::move(restoreFocus)](auto choice){
                if(!safe||safe->document_!=owner||safe->patternTrackPart_!=selection||
                   safe->page_!=patternTrackPartPage||owner->revision()!=revision)return;
                if(choice){
                    const dm::PatternExtraBars bars{choice->extensionBars.value_or(oldBars.extension),
                        choice->displayPickupBar.value_or(oldBars.pickup)};
                    if(choice->measures!=oldMeasures||bars!=oldBars)safe->editPatternTrack(patternTrackPartPage,"Pattern Part Length",[&](auto& pattern){
                        dm::editEmbeddedPatternPart(pattern,selection->second,[&](auto& payload,auto index){
                            dm::setEmbeddedPatternPartLength(payload,index,choice->measures,bars);
                        });
                    });
                }
                if(restoreFocus)restoreFocus();
            });
    }catch(const std::exception& e){if(failure)failure(e.what());}
}
void ProducerProperties::showPatternNoteColourDialog(dm::StyleNoteColour target,void* ownerView,std::function<void()> restoreFocus){
    if(!showsPatternTrackProperties()||page_!=patternTrackPartPage)return;
    const auto selection=patternTrackPart_;
    const auto display=timeline_->selectedPatternDisplay();
    const auto owner=document_;
    const bool selected=target==dm::StyleNoteColour::selected;
    try{
        const auto style=dm::inspectStyle(dm::patternTrackAt(owner->root(),selection->first));
        const auto& ref=style.patterns.at(0).parts.at(selection->second);
        const auto colours=ref.displays.empty()?ref.noteColours:ref.displays.at(display).noteColours;
        const auto current=selected?colours.selected:colours.unselected;
        const auto apply=[safe=Reference(this),owner,selection,display,revision=owner->revision(),
                target,selected,current,restoreFocus=std::move(restoreFocus)](auto value){
            if(!safe||safe->document_!=owner||safe->patternTrackPart_!=selection||safe->page_!=patternTrackPartPage||
                !safe->timeline_||safe->timeline_->selectedPatternDisplay()!=display)return;
            if(value&&*value!=current&&owner->revision()==revision)
                safe->editPatternTrack(patternTrackPartPage,selected?"Pattern Track Selected Note Color":"Pattern Track Unselected Note Color",
                    [&](auto& payload){dm::setStylePartNoteColour(payload,0,selection->second,target,*value,display);});
            if(restoreFocus)restoreFocus();
        };
        using ColourWindow=desktop::NativeNoteColourWindow;
        const auto anchor=ownerView?desktop::NativeAppKitWindow::viewBoundsOnScreen(ownerView,{7,0,1,1})
                                   :desktop::sequence::Rect{7,0,1,1};
        desktop::sequence::Rect bounds{std::round(anchor.x),std::round(anchor.y),ColourWindow::width,ColourWindow::height};
        const auto workArea=desktop::NativeAppKitWindow::visibleScreenBoundsFor(bounds);
        if(!workArea.empty()){
            bounds.width=std::min(bounds.width,workArea.width);
            bounds.height=std::min(bounds.height,workArea.height);
            bounds.x=std::clamp(bounds.x,workArea.x,workArea.right()-bounds.width);
            bounds.y=std::clamp(bounds.y,workArea.y,workArea.bottom()-bounds.height);
        }
        nativeNoteColour_=std::make_unique<ColourWindow>(current,patternCustomNoteColours_);
        if(!nativeNoteColour_->show(ownerView,bounds,apply))
            nativeNoteColour_.reset();
    }catch(const std::exception& e){if(failure)failure(e.what());}
}
std::optional<dm::SequencePart> ProducerProperties::selectedSequencePart() const {
    if(!timeline_||!document_)return {};
    const auto track=timeline_->selectedTrackHeader();
    const auto channel=timeline_->activePartChannel();
    for(const auto& part:dm::inspectSequenceParts(document_->root(),document_->segment()))
        if(part.track==track&&part.channel==channel)return part;
    return {};
}
void ProducerProperties::showSequenceExtraBarsDialog(void* owner,std::function<void()> restoreFocus){
    if(nativeRowsPage()!=NativeRowsPage::sequencePart)return;
    const auto part=selectedSequencePart();
    if(!part)return;
    extraBarsDialog_=desktop::sequenceExtraBarsDialog(
        owner,
        document_->root(),*part,
        [safe=Reference(this),document=document_,part=*part,restore=std::move(restoreFocus)](auto bars){
            if(!safe||safe->document_!=document)return;
            const auto current=safe->selectedSequencePart();
            if(!current||current->track!=part.track||current->channel!=part.channel)return;
            if(bars)try{
                safe->editDocument("Set Extra Bar Length",[&](auto& root){
                    dm::setSequenceExtraBars(root,part.track,part.channel,*bars);
                });
            }catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
            if(restore)restore();
        });
}
void ProducerProperties::showMeterDialog([[maybe_unused]] void* owner,std::function<void()> restoreFocus){
    if(!timeline_)return;
    const auto selected=timeline_->selectedMeter();
    if(!selected)return;
    const auto apply=[safe=Reference(this),document=document_,selection=*selected,
        restore=std::move(restoreFocus)](auto value){
            if(!safe||safe->document_!=document||!safe->timeline_)return;
            const auto current=safe->timeline_->selectedMeter();
            if(!current||current->track!=selection.track||current->index!=selection.index||current->meter.time!=selection.meter.time)return;
            if(value){
                try{safe->timeline_->editMeter(*value);}
                catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
            }
            if(restore)restore();
        };
    const auto meter=selected->meter;
    nativeTimeSignature_=std::make_unique<desktop::TimeSignatureDialog>(
        desktop::TimeSignatureDialog::Meter{meter.beats,meter.denominator,meter.grids},false);
    if(!nativeTimeSignature_->show(owner,[apply,time=meter.time](auto value){
        std::optional<music::Meter> meter;
        if(value)meter.emplace(time,static_cast<std::uint8_t>(value->beats),
            static_cast<std::uint8_t>(value->denominator),static_cast<std::uint16_t>(value->grids));
        apply(meter);
    }))nativeTimeSignature_.reset();
}
void ProducerProperties::editStartOption(const std::string& label,
    const std::function<void(producer::formats::Chunk&)>& operation,bool requiresTiming) {
    if(updating_||page_!=0||(requiresTiming&&!segmentTimingEditable_)||!document_||bandAddress_||document_->kind()!=dm::Kind::segment)return;
    startError_.clear();
    try{editDocument(label,operation);}
    catch(const std::exception& e){startError_=e.what();}
    refresh();
}
void ProducerProperties::submitStart(std::size_t column,const juce::String& text,int delta) {
    if(updating_||!segmentTimingEditable_||page_!=0||!document_||bandAddress_||document_->kind()!=dm::Kind::segment)return;
    startError_.clear();
    try{
        const auto& segment=document_->segment();
        if(segment.length<=0)throw std::runtime_error("Start must be within the Segment");
        const auto map=dm::segmentPropertyMeter(segment);
        const auto position=displayedSegmentStart(segment,map);
        const auto entered=integer(text,0,9999999999LL);
        auto start=segment.start;
        if(column==3&&delta&&entered==position.tick&&!segment.referenceLength&&start>=segment.length){
            // A Tick decrement applies to the retained Start after shortening.
            start+=std::clamp<Tick>(delta,-map.gridPosition(start).tick,0);
        }else{
            std::array<Tick,4> values{position.measure,position.beat,position.grid,position.tick};
            values[column]=entered+delta;
            start=clampGridPosition(map,values,dm::segmentStartLimit(segment,map));
            if(delta&&start==map.gridTime(position))start=segment.start;
        }
        if(start!=segment.start)editDocument("Segment Start",[&](auto& root){dm::setSegmentStart(root,start);});
    }catch(const std::exception& e){startError_=e.what();}
    refresh();
}
void ProducerProperties::submitNoteField(std::size_t field,const juce::String& text,int delta){
    if(updating_||page_!=2||!document_||!timeline_||lastKind_!=Timeline::Selection::note)return;
    const auto selection=timeline_->selected();
    if(!selection)return;
    const auto& note=selection->note;
    const auto numberText=[](Tick value){return juce::String(static_cast<juce::int64>(value));};
    const auto dash=juce::String::fromUTF8("—");
    const auto valueFor=[&](Tick current,Tick minimum,Tick maximum){
        const auto value=(delta&&text==dash?current:integer(text,minimum,maximum))+delta;
        if(value<minimum||value>maximum)throw std::runtime_error("Note field is out of range");
        return value;
    };
    const auto setPitch=[](music::Note& target,Tick value){
        if(value<0||value>127)throw std::runtime_error("MIDI note is out of range");
        target.pitch=static_cast<std::uint8_t>(value);
    };
    try{
        if(field==NotePanel::pitch){
            if(delta&&text==dash)
                timeline_->editSelected("Sequence Properties",[&](auto& n){setPitch(n,n.pitch+delta);});
            else if(text.isNotEmpty()&&text.containsOnly("0123456789"))
                apply("note.pitch",numberText(valueFor(note.pitch,0,127)));
            else{
                const auto name=text.toUpperCase().toStdString();
                const auto found=std::find(NotePanel::pitchNames.begin(),NotePanel::pitchNames.end(),name);
                if(found==NotePanel::pitchNames.end())throw std::runtime_error("Enter a note name or MIDI number");
                const auto step=found-NotePanel::pitchNames.begin();
                timeline_->editSelected("Sequence Properties",[&](auto& n){setPitch(n,n.pitch/12*12+step+delta);});
            }
        }else if(field==NotePanel::octave){
            const auto shift=12*(valueFor(note.pitch/12,0,10)-note.pitch/12);
            timeline_->editSelected("Sequence Properties",[&](auto& n){setPitch(n,n.pitch+shift);});
        }else if(field==NotePanel::velocity){
            const auto velocity=delta?valueFor(note.velocity,1,127):
                std::clamp<Tick>(integer(text,INT64_MIN,INT64_MAX),1,127);
            apply("note.velocity",numberText(velocity));
        }else if(field==NotePanel::belongsBar||field==NotePanel::belongsBeat){
            const auto map=dm::trackMeter(document_->segment(),selection->track);
            auto owner=map.position(note.logicalTime);
            if(field==NotePanel::belongsBar){
                owner.measure=valueFor(owner.measure,-100000000,100000000);
                owner.beat=std::min<int>(owner.beat,map.at(map.time({owner.measure,1,0})).beats);
            }else{
                const auto beats=map.at(map.time({owner.measure,1,0})).beats;
                owner.beat=static_cast<int>(valueFor(owner.beat,1,beats));
            }
            timeline_->setOwnership(map.time({owner.measure,owner.beat,0}));
        }else{
            const auto map=dm::trackMeter(document_->segment(),selection->track);
            const bool length=field>=NotePanel::duration;
            const bool isEnd=field>=NotePanel::end&&!length;
            const auto first=length?NotePanel::duration:isEnd?NotePanel::end:NotePanel::start;
            const auto column=field-first;
            const auto durationMap=length?NotePanel::durationMeter(map,note.time):music::MeterMap{};
            auto values=length?NotePanel::durationValues(durationMap,note.duration,true):
                NotePanel::timeValues(map,isEnd?note.time+note.duration:note.time,true,true);
            const Tick minimum=column==3?-3071:column==0&&!length?-100000000:length?0:1;
            const Tick maximum=column==0?100000000:column==1?255:3071;
            values[column]=valueFor(values[column],minimum,maximum);
            if(length)for(std::size_t i=0;i<3;++i)++values[i];
            const auto& basis=length?durationMap:map;
            const auto time=basis.gridTime({values[0],static_cast<int>(values[1]),static_cast<int>(values[2]),0})+values[3];
            apply(length?"note.duration":isEnd?"note.end":"note.time",numberText(time));
        }
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
std::optional<PatternRoll::NoteSelection> ProducerProperties::selectedPatternNote() const {
    if(patternEditor_)return patternEditor_->selectedPatternNote();
    return timeline_?timeline_->selectedPatternNote():std::nullopt;
}
void ProducerProperties::editSelectedPatternNote(dm::StyleNote note,std::optional<std::uint8_t> pitch){
    if(patternEditor_)patternEditor_->editSelectedPatternNote(note,pitch);
    else if(timeline_)timeline_->editSelectedPatternNote(note,pitch);
}
void ProducerProperties::changePatternNoteVariations(const juce::String& value){
    if(auto selected=selectedPatternNote()){
        selected->note.variations=static_cast<std::uint32_t>(integer(value,1,UINT32_MAX));
        editSelectedPatternNote(selected->note);
    }
}
void ProducerProperties::submitPatternNoteField(std::size_t field,const juce::String& text,int delta){
    if(updating_)return;
    const auto selected=selectedPatternNote();
    if(!selected)return;
    auto note=selected->note;
    std::optional<std::uint8_t> pitch;
    try{
        if(field==NotePanel::pitch||field==NotePanel::octave){
            Tick value=0;
            if(field==NotePanel::octave)value=(integer(text,0,10)+delta)*12+selected->pitch%12;
            else if(text.containsOnly("0123456789"))value=integer(text,0,127)+delta;
            else{
                const auto name=text.toUpperCase().toStdString();
                const auto step=std::ranges::find(NotePanel::pitchNames,name);
                if(step==NotePanel::pitchNames.end())throw std::runtime_error("Enter a note name or MIDI number");
                value=selected->pitch/12*12+(step-NotePanel::pitchNames.begin())+delta;
            }
            if(value<0||value>127)throw std::runtime_error("MIDI note is out of range");
            pitch=static_cast<std::uint8_t>(value);
        }else if(field==NotePanel::velocity){
            const auto velocity=integer(text,1,127)+delta;
            if(velocity<1||velocity>127)throw std::runtime_error("Velocity is out of range");
            note.velocity=static_cast<std::uint8_t>(velocity);
        }else{
            const auto start=dm::styleGridTime(selected->meter,note.grid)+note.offset;
            const auto map=patternNoteMeter(selected->meter);
            const auto row=field>=NotePanel::duration?NotePanel::duration:field>=NotePanel::end?NotePanel::end:NotePanel::start;
            const auto column=field-row;
            auto values=row==NotePanel::duration?NotePanel::durationValues(map,note.duration):
                NotePanel::timeValues(map,row==NotePanel::start?start:start+note.duration,row!=NotePanel::start);
            const auto minimum=column==0&&row!=NotePanel::duration?-100000000:column==3?-3071:row==NotePanel::duration?0:1;
            const auto maximum=column==0?100000000:column==1?255:3071;
            values[column]=integer(text,minimum,maximum)+delta;
            if(row==NotePanel::duration)for(std::size_t i=0;i<3;++i)++values[i];
            const auto time=map.gridTime({values[0],static_cast<int>(values[1]),static_cast<int>(values[2]),0})+values[3];
            if(row==NotePanel::start){
                auto grid=dm::nearestStyleGrid(selected->meter,time);
                if(selected->embedded){
                    const auto meter=selected->meter;
                    const auto last=static_cast<int>(std::min<music::Tick>(
                        music::Tick(selected->measures)*meter.beats*meter.grids-1,INT32_MAX));
                    grid=std::clamp(grid,0,last);
                }
                const auto offset=time-dm::styleGridTime(selected->meter,grid);
                if(offset<INT16_MIN||offset>INT16_MAX)throw std::runtime_error("Pattern note offset is out of range");
                note.grid=grid;note.offset=static_cast<std::int16_t>(offset);
            }else{
                const auto duration=row==NotePanel::end?time-start:time;
                if(duration<1||duration>INT32_MAX)throw std::runtime_error("Pattern note duration is out of range");
                note.duration=static_cast<std::int32_t>(duration);
            }
        }
        editSelectedPatternNote(note,pitch);
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
void ProducerProperties::submitCurveField(std::size_t field,const juce::String& text,int delta,bool live) {
    if(updating_||!document_||!timeline_||(page_!=3&&page_!=18))return;
    const auto selected=timeline_->selectedCurve();
    if(!selected||!selected->supported)return;
    const auto& curve=selected->curve;
    const auto number=[](Tick value){return juce::String(static_cast<juce::int64>(value));};
    try{
        if(field>=CurvePanel::startValue){
            const auto low=music::controllerMinimum(curve.controller),high=music::controllerMaximum(curve.controller);
            const bool endpoint=field!=CurvePanel::resetValue&&!patternCurveTabs_;
            const auto min=endpoint&&curve.controller.type==3?-8191:low;
            const auto value=endpoint?std::clamp<Tick>(integer(text,INT64_MIN+1,INT64_MAX-1)+delta,min,high):
                integer(text,low,high)+delta;
            const char* ids[]{"curve.start","curve.end","curve.reset"};
            apply(ids[field-CurvePanel::startValue],number(value));
        }else{
            const auto map=timeline_->curveMeter();
            const auto row=field/4*4,column=field%4;
            const bool isDuration=row>=CurvePanel::duration;
            auto values=CurvePanel::values(map,curve,row);
            const Tick minimum=column==3?-3071:column==0&&!isDuration?-100000000:isDuration?0:1;
            const Tick maximum=column==0?100000000:column==1?255:3071;
            const auto value=integer(text,minimum,maximum)+delta;
            if(value<minimum||value>maximum)throw std::runtime_error("Curve time field is out of range");
            values[column]=value;
            if(isDuration)for(std::size_t i=0;i<3;++i)++values[i];
            const auto basis=isDuration?NotePanel::durationMeter(map,curve.time):map;
            const auto tick=basis.gridTime({values[0],static_cast<int>(values[1]),static_cast<int>(values[2]),0})+values[3];
            if(row==CurvePanel::end)apply("curve.duration",number(tick-curve.time));
            else{
                const char* id=row==CurvePanel::start?"curve.time":row==CurvePanel::duration?"curve.duration":"curve.resetDuration";
                apply(id,number(tick));
            }
        }
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh(live);
}
void ProducerProperties::submitParameterCurveField(std::size_t field,const juce::String& text,int delta) {
    if(updating_||!nativeEchoCurveView())return;
    const auto* curve=timeline_->parameterCurveForProperties();
    const auto* track=timeline_->selectedParamTrack();
    if(!curve||!track)return;
    try{
        if(field>=EchoCurveTiming::startValue){
            const auto limit=std::numeric_limits<float>::max();
            const auto value=decimal(text,-limit,limit)+delta*0.001;
            apply(field==EchoCurveTiming::startValue?"param.from":"param.to",juce::String(value));
        }else{
            const auto& segment=document_->segment();
            const auto row=field/4*4,column=field%4;
            const bool duration=row==EchoCurveTiming::duration;
            const auto* id=duration?"param.duration":row==EchoCurveTiming::end?"param.end":"param.start";
            Tick tick;
            if(echoCurveTiming_->usesClockTime()){
                if(column==EchoCurveTiming::gridColumn)return;
                const music::TempoMap tempo(segment.tempos);
                const auto displayedEnd=echoCurveTiming_->displayedClockEnd(document_,curve);
                const auto referenceMilliseconds=echoCurveTiming_->usesReferenceMilliseconds();
                auto values=EchoCurveTiming::clockValues(tempo,*curve,row,displayedEnd,referenceMilliseconds);
                const Tick maximum=column==0?INT64_MAX/60000-1:column==1?59:999;
                values[column]=integer(text,duration?0:-maximum,maximum)+delta;
                const double seconds=static_cast<double>(values[0])*60.0+static_cast<double>(values[1])+
                    static_cast<double>(values[3])/1000.0;
                if(referenceMilliseconds){
                    const auto milliseconds=EchoCurveTiming::checkedMilliseconds(std::round(seconds*1000.0));
                    if(milliseconds<INT32_MIN||milliseconds>INT32_MAX)
                        throw std::runtime_error("Parameter curve clock time is out of range");
                    apply(id,juce::String(static_cast<juce::int64>(milliseconds)));
                    refresh();
                    return;
                }
                const auto destination=tempo.ticks(seconds+(duration?tempo.seconds(curve->start):0.0));
                if(destination<INT32_MIN||destination>INT32_MAX)
                    throw std::runtime_error("Parameter curve clock time is out of range");
                if(row==EchoCurveTiming::end&&column==EchoCurveTiming::millisecondColumn&&delta&&destination==curve->end){
                    echoCurveTiming_->showClockEnd(document_,curve,
                        EchoCurveTiming::checkedMilliseconds(std::round(seconds*1000.0)));
                    refresh();
                    return;
                }
                echoCurveTiming_->clearClockEnd();
                tick=duration?destination-curve->start:destination;
            }else{
                const auto map=dm::trackMeter(segment,track->index);
                auto values=EchoCurveTiming::timeValues(map,*curve,row);
                const Tick minimum=column==3?-3071:column==0&&!duration?-100000000:duration?0:1;
                const Tick maximum=column==0?100000000:column==1?255:3072;
                const auto number=integer(text,minimum,maximum)+delta;
                if(number<minimum||number>maximum)throw std::runtime_error("Parameter curve time field is out of range");
                values[column]=number;
                if(duration)for(std::size_t i=0;i<3;++i)++values[i];
                const auto basis=duration?NotePanel::durationMeter(map,curve->start):map;
                tick=basis.gridTime({values[0],static_cast<int>(values[1]),static_cast<int>(values[2]),0})+values[3];
            }
            apply(id,juce::String(static_cast<juce::int64>(tick)));
        }
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
void ProducerProperties::discardLoopConfirmation(){loopTiming_->clearEarlierEnd();}
void ProducerProperties::editLoop(const std::function<void(dm::SegmentLoopSettings&,const dm::SegmentView&)>& change){
    if(updating_||page_!=1||!document_||bandAddress_||document_->kind()!=dm::Kind::segment)return;
    loopError_.clear();
    try{
        const auto& segment=document_->segment();
        auto loop=dm::segmentLoop(segment);
        change(loop,segment);
        if(!loop.repeats&&segment.repeats)loop.start=loop.end=0;
        editDocument("Segment Loop",[&](auto& root){dm::setSegmentLoop(root,loop);});
    }catch(const std::exception& e){loopError_=e.what();}
    refresh();
}
void ProducerProperties::changeWaveInfo(dm::DlsWaveInfoField field,const std::string& value){
    if(!document_||!showsWaveProperties())return;
    try{
        if(standaloneWave_){
            constexpr std::array fields{"USBJ","UART","UCOP","UCMT"};
            editDocument("Wave Info",[&](auto& root){dm::setSegmentInfo(root,fields.at(static_cast<std::size_t>(field)),value);});
        }else editDocument("DLS Wave Info",[&](auto& root){dm::setDlsWaveInfo(root,dlsWave_,field,value);});
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::applyBoundWaveSample(const dm::Region& sample,std::optional<std::uint32_t> options){
    if(waveEditor_){
        waveEditor_->editSample(sample,options);
        refresh();
        return;
    }
    if(!dlsWaveEditor_||!document_)return;
    try{editDocument("DLS Wave Sample",[&](auto& root){dm::setDlsWaveSample(root,dlsWave_,sample);});}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::switchBoundDlsPlaybackOverride(bool enabled){
    if(!dlsRegion_||!document_)return;
    try{
        const auto [instrument,index]=*dlsRegion_;
        editDocument("DLS Region Playback",[&](auto& root){dm::setDlsRegionPlaybackOverride(root,instrument,index,enabled);});
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::applyBoundDlsPlayback(bool enabled,dm::DlsSamplePlayback playback){
    if(!dlsRegion_||!document_)return;
    try{
        const auto [instrument,index]=*dlsRegion_;
        editDocument("DLS Region Playback",[&](auto& root){dm::setDlsRegionPlayback(root,instrument,index,enabled,playback);});
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::editBoundDlsWaveLink(const std::function<void(dm::DlsWaveLink&)>& edit){
    if(!dlsRegion_||!document_)return;
    try{
        const auto [instrument,index]=*dlsRegion_;
        editDocument("DLS Wave Link",[&](auto& root){
            auto link=dm::dlsWaveLink(dm::dlsRegionAt(root,instrument,index));
            edit(link);
            dm::setDlsWaveLink(root,instrument,index,link);
        });
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::editBoundDlsRegionSample(const std::function<void(dm::Region&)>& edit){
    if(!dlsRegion_||!document_)return;
    try{
        const auto [instrument,index]=*dlsRegion_;
        editDocument("DLS Region Sample",[&](auto& root){
            const auto view=dm::inspectDls(root);
            const auto found=std::ranges::find_if(view.regions,[&](const auto& region){
                return region.instrument==instrument&&region.index==index;
            });
            if(found==view.regions.end())throw std::runtime_error("DLS Region is no longer available");
            auto sample=*found;
            edit(sample);
            dm::changeDlsRegion(root,instrument,index,sample);
        });
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}

void ProducerProperties::showBandPatchMenu([[maybe_unused]] void* owner,[[maybe_unused]] desktop::sequence::Rect anchor){
    if(!document_||!bandAddress_)return;
    try{
        const auto doc=document_;
        const auto address=*bandAddress_;
        const auto index=bandInstrument_;
        const auto i=dm::inspectBand(dm::bandAt(doc->root(),address)).instruments.at(index);
        if(!(i.flags&1u))return;
        const bool percussion=(i.patch&0x80000000u)!=0;
        std::vector<std::uint32_t> patches;
        auto menu=desktop::bandPatchMenu(percussion,patches,bandGmSounds?bandGmSounds(i.pchannel):desktop::BandSoundNames{},
            canChooseHalionProgram&&canChooseHalionProgram(i.pchannel));
        const auto perform=[safe=Reference(this),doc,address,index,
                            channel=i.pchannel,patches=std::move(patches)](int id){
            if(!safe||id<=0||safe->document_!=doc||safe->bandAddress_!=address||safe->bandInstrument_!=index)return;
            try {
                const auto current=dm::inspectBand(dm::bandAt(doc->root(),address)).instruments.at(index);
                if(current.pchannel!=channel||!(current.flags&1u))return;
                if(id==desktop::bandOtherDls){if(safe->chooseBandDls)safe->chooseBandDls(doc,address,index);return;}
                if(id==desktop::bandHalionProgram){if(safe->chooseBandHalion)safe->chooseBandHalion(doc,address,index);return;}
                if(static_cast<std::size_t>(id)>patches.size())return;
                const auto patch=patches[static_cast<std::size_t>(id-1)];
                safe->editDocument("Choose Band Instrument",[&](auto& root){
                    auto& band=dm::bandAt(root,address);
                    auto value=current;
                    desktop::setStandardBandPatch(value,patch);
                    dm::changeBandInstrument(band,index,value);
                });
                safe->refresh();
            }catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
        };
        if(!bandPatchMenu_)bandPatchMenu_=std::make_unique<desktop::ClassicContextMenu>();
        desktop::openBandPatchMenu(*bandPatchMenu_,owner,anchor,menu,percussion,perform);
    }catch(const std::exception& e){if(failure)failure(e.what());}
}
bool ProducerProperties::snapshotBandPatchMenu(const juce::File& file) const {
    return bandPatchMenu_ && bandPatchMenu_->snapshot(file);
}
void ProducerProperties::apply(const std::string& id,const juce::String& text) {
    if(showsMapChord()&&id=="chord.name"){
        const auto address=*mapChord_;
        editDocument(address.owner==dm::ChordMapChordOwner::node?"Chord Name":"Signpost Chord Name",[&](auto& root){
            dm::setChordMapChordName(root,address,text.toStdString());
        });
        return;
    }
    if(document_&&document_->kind()==dm::Kind::script&&id.starts_with("script.")){
        editDocument("Script Properties",[&](auto& root){
            const auto settings=dm::inspectScript(root);
            dm::setScriptProperties(root,
                id=="script.name"?text.trim().toStdString():document_->name(),
                id=="script.language"?text.trim().toStdString():settings.language,
                id=="script.load"?text=="1":(settings.flags&dm::scriptLoadAll)!=0,
                id=="script.download"?text=="1":(settings.flags&dm::scriptDownloadAll)!=0);
        });
        return;
    }
    const bool segmentContainer=document_&&embeddedContainer_&&document_->kind()==dm::Kind::segment;
    if(document_&&id=="object.name"&&(segmentContainer||document_->kind()==dm::Kind::container||document_->kind()==dm::Kind::toolGraph)){
        const auto name=text.trim().toStdString();
        if(name.empty())throw std::runtime_error("Name must not be empty");
        editDocument(document_->kind()==dm::Kind::toolGraph?"ToolGraph Name":"Container Name",[&](auto& root){
            auto* object=segmentContainer?root.find("RIFF","DMCN"):&root;
            if(!object)throw std::runtime_error("The embedded Container has been removed");
            dm::setDocumentName(*object,name);
        });
        return;
    }
    if(document_&&bandAddress_&&id.starts_with("band.")){
        const auto address=*bandAddress_;
        editDocument("Band Properties",[&](auto& root){auto& band=dm::bandAt(root,address);
            if(id=="band.name"){if(text.trim().isEmpty())throw std::runtime_error("Band name must not be empty");dm::setDocumentName(band,text.toStdString());return;}
            if(id=="band.logical"||id=="band.physical"){const auto events=dm::inspectBands(root);const auto e=std::find_if(events.begin(),events.end(),[&](const auto& value){return value.address==address;});if(e==events.end())throw std::runtime_error("Band event is no longer available");const auto value=integer(text,id=="band.logical"?0:INT32_MIN,INT32_MAX);const auto copy=band;dm::setBandEvent(root,address.track,address.event,id=="band.logical"?value:e->logical,id=="band.physical"?value:e->physical,copy);return;}
            auto i=dm::inspectBand(band).instruments.at(bandInstrument_);
            if(id=="band.channel")i.pchannel=static_cast<std::uint32_t>(integer(text,1,0xfffffffcu)-1);
            else if(id=="band.program"){i.patch=(i.patch&~127u)|static_cast<unsigned>(integer(text,1,128)-1);i.flags|=1;}
            else if(id=="band.msb"||id=="band.lsb"){const auto shift=id=="band.msb"?16:8;i.patch=(i.patch&~(127u<<shift))|(static_cast<unsigned>(integer(text,0,127))<<shift);i.flags|=2;}
            else if(id=="band.drums"){i.patch=(i.patch&0x7fffffffu)|(integer(text,0,1)?0x80000000u:0);i.flags|=1;}
            else if(id=="band.keys"){i.keys=music::parseKeyRanges(text.toStdString());i.flags|=0x10;}
            else if(id=="band.transpose"){i.transpose=static_cast<std::int16_t>(integer(text,-127,127));i.flags|=0x80;}
            else if(id=="band.transposeOctave"||id=="band.transposeInterval"){
                const auto shift=i.transpose.value_or(0);
                Tick total=shift;
                if(id=="band.transposeOctave"){
                    const auto octaves=integer(text,-10,10);
                    const auto interval=octaves==0?shift%12:std::abs(shift%12)*(octaves<0?-1:1);
                    total=12*octaves+interval;
                }else{
                    total=shift/12*12+(text.equalsIgnoreCase("None")?0:integer(text,-11,11));
                }
                i.transpose=static_cast<std::int16_t>(std::clamp<Tick>(total,-127,127));
                i.flags|=0x80;
            }
            else if(id=="band.pan"){i.pan=static_cast<std::uint8_t>(integer(text,0,127));i.flags|=0x20;}
            else if(id=="band.volume"){i.volume=static_cast<std::uint8_t>(integer(text,0,127));i.flags|=0x40;}
            else {const unsigned flag=id=="band.patchEnabled"?1:id=="band.bankEnabled"?2:id=="band.panEnabled"?0x20:id=="band.keysEnabled"?0x10:id=="band.transposeEnabled"?0x80:0x40;const auto enable=integer(text,0,1)!=0;if(flag==0x80&&enable&&!i.transpose)i.transpose=0;i.flags=enable?i.flags|flag:i.flags&~flag;}
            dm::changeBandInstrument(band,bandInstrument_,i);
        });return;
    }
    if(document_&&id.starts_with("info.")){
        const auto type=document_->kind();
        if(type!=dm::Kind::segment&&type!=dm::Kind::container&&type!=dm::Kind::toolGraph)return;
        if(id.starts_with("info.version")){
            auto version=type==dm::Kind::segment?dm::segmentVersion(document_->root()):
                dm::documentVersion(document_->root()).value_or(
                    type==dm::Kind::toolGraph?dm::initialToolGraphVersion:dm::initialContainerVersion);
            auto updated=version;
            updated.at(static_cast<std::size_t>(id.back()-'1'))=static_cast<std::uint16_t>(integer(text,0,UINT16_MAX));
            if(updated!=version)
                editDocument(dm::kindName(type)+" Version",[&](auto& root){dm::setDocumentVersion(root,updated);});
        }else editDocument(dm::kindName(type)+" Info",[&](auto& root){dm::setDocumentInfo(root,id.substr(5),text.toStdString());});
        return;
    }
    if(!document_||document_->kind()!=dm::Kind::segment)return;
    const auto& s=document_->segment();const music::MeterMap map(s.meters);
    if(id=="name"){if(document_->renameSegment(text.trim().toStdString())&&changed)changed();}
    else if(id=="initialTempo") {
        const auto bpm=decimal(text,1,1000);editDocument("Initial Tempo",[&](auto& r){
            std::size_t track=SIZE_MAX;std::uint32_t position=UINT32_MAX;for(const auto& t:s.tracks)if(t.classId==0xd2ac2885&&(track==SIZE_MAX||t.position<position)){track=t.index;position=t.position;}
            if(track==SIZE_MAX)track=dm::addTrack(r,dm::TrackType::tempo,UINT32_MAX);
            std::optional<std::size_t> index;for(const auto& e:s.tempoEvents)if(e.track==track&&e.tempo.time==0)index=e.index;dm::setTempoEvent(r,track,index,{0,bpm});});
    } else if(id.starts_with("boundary.")){
        if(id=="boundary.invalidation"){
            const auto mode=dm::segmentInvalidation(static_cast<std::uint32_t>(integer(text,0,dm::segmentInvalidationMask)));
            if(!mode)throw std::runtime_error("Conflicting Segment invalidation flags");
            editDocument("Segment Invalidation",[&](auto& root){dm::setSegmentInvalidation(root,*mode);});
            return;
        }
        auto flags=s.resolution&dm::segmentTimingMask;
        if(id=="boundary.mode"){
            const auto mode=static_cast<std::uint32_t>(integer(text,0,dm::segmentBoundaryMask|dm::triggerAlign));
            if(tabs_->usesSegmentStyle()&&(mode&dm::triggerAlign)&&!(flags&dm::triggerAlign))
                flags=(flags&~dm::validStartMask)|dm::triggerValidTick;
            flags=(flags&~(dm::segmentBoundaryMask|dm::triggerAlign))|mode;
            if(mode&(dm::triggerAlign|dm::triggerQueue))flags&=~dm::triggerMarker;
            if(!(mode&dm::triggerAlign))flags&=~dm::validStartMask;
        }
        else if(id=="boundary.validStart")
            flags=(flags&~dm::validStartMask)|static_cast<std::uint32_t>(integer(text,0,dm::validStartMask));
        else{
            const auto bit=id=="boundary.marker"?dm::triggerMarker:dm::triggerAfterPrepare;
            flags=(flags&~bit)|(integer(text,0,1)?bit:0);
        }
        editDocument("Segment Boundary",[&](auto& root){dm::setSegmentTiming(root,flags);});
    } else if(id=="groups"&&timeline_) {
        const auto track=propertyTrack();
        const auto mask=parseGroups(text);editDocument("Track Groups",[&](auto& r){dm::setTrackGroups(r,track,mask);});
    } else if(id=="track.playEnabled"&&timeline_) {
        const auto track=propertyTrack();
        const auto enabled=integer(text,0,1)!=0;
        editDocument("Enable Track Play",[&](auto& root){
            dm::setTrackFlag(root,track,dm::trackPlayEnabled,enabled);
        });
    } else if(id.starts_with("command.")&&timeline_) {
        const auto* track=timeline_->selectedCommandTrack();
        const auto* event=timeline_->selectedCommand();
        if(!track||!event)return;
        auto value=*event;
        if(id=="command.time")value.time=parsePosition(dm::trackMeter(s,track->index),text);
        else if(id=="command.type")value.command=static_cast<dm::StyleCommand>(integer(text,0,255));
        else if(id=="command.groove")value.groove=static_cast<std::uint8_t>(integer(text,1,100));
        else if(id=="command.range"){
            const auto halfRange=integer(text,0,50);
            if(halfRange!=event->range/2)value.range=static_cast<std::uint8_t>(halfRange*2);
        }
        else if(id=="command.noGroove")value.groove=integer(text,0,1)?0:1;
        else if(id=="command.repeat")value.repeat=static_cast<std::uint8_t>(integer(text,0,255));
        timeline_->editCommand(value);
    } else if(id.starts_with("marker.")&&timeline_) {
        const auto* track=timeline_->selectedMarkerTrack();
        const auto* event=timeline_->selectedMarker();
        if(!track||!event)return;
        auto value=*event;
        const auto map=dm::trackMeter(s,track->index);
        auto pos=map.gridPosition(value.time);
        if(id=="marker.measure")pos.measure=integer(text,1,INT32_MAX);
        else if(id=="marker.beat")pos.beat=static_cast<int>(integer(text,1,255));
        else if(id=="marker.grid")pos.grid=static_cast<int>(integer(text,1,3072));
        else if(id=="marker.tick")pos.tick=integer(text,0,3071);
        value.time=map.gridTime(pos);
        timeline_->editMarker(value);
    } else if((id=="lyric.text"||id=="lyric.timing")&&timeline_) {
        const auto* event=timeline_->selectedLyric();
        if(!event)return;
        auto value=*event;
        if(id=="lyric.text"){
            if(value.text==text.toStdString())return;
            value.text=text.toStdString();
        }else{
            const auto timing=static_cast<std::uint32_t>(integer(text,0,UINT32_MAX));
            if(value.timing==timing)return;
            value.timing=timing;
        }
        timeline_->editLyric(std::move(value));
    } else if(id.starts_with("mute.")&&timeline_) {
        if(id=="mute.show"){
            timeline_->showMuteChannel(static_cast<std::uint32_t>(integer(text,1,0xfffffffcu)-1));
            return;
        }
        const auto* track=timeline_->selectedMuteTrack();
        const auto* event=timeline_->selectedMute();
        if(!track||!event)return;
        auto value=*event;
        if(id=="mute.time")value.time=parsePosition(dm::trackMeter(s,track->index),text);
        else if(id=="mute.channel"){
            value.channel=static_cast<std::uint32_t>(integer(text,1,0xfffffffcu)-1);
            if(event->target==event->channel)value.target=value.channel;
        }else {
            const auto target=text.trim().toLowerCase();
            if(target=="mute")value.target=music::mutedChannel;
            else if(target=="original")value.target=value.channel;
            else value.target=static_cast<std::uint32_t>(integer(target,1,0xfffffffcu)-1);
        }
        timeline_->editMute(value);
    } else if(id.starts_with("ref.")&&timeline_) {
        const auto* track=timeline_->selectedSegmentRefTrack();const auto* event=timeline_->selectedSegmentRef();
        if(!track||!event)return;
        auto value=*event;
        if(id=="ref.time")value.time=parsePosition(dm::trackMeter(s,track->index),text);
        else if(id=="ref.logical")value.logical=parsePosition(dm::trackMeter(s,track->index),text);
        else if(id=="ref.playFlags")value.playFlags=pattern(text,UINT32_MAX);
        timeline_->editSegmentRef(value);
    } else if(id.starts_with("script.")&&timeline_) {
        const auto* track=timeline_->selectedScriptTrack();const auto* event=timeline_->selectedScriptCall();
        if(!track||!event)return;
        auto value=*event;
        if(id=="script.time")value.time=parsePosition(dm::trackMeter(s,track->index),text);
        else if(id=="script.logical")value.logical=parsePosition(dm::trackMeter(s,track->index),text);
        else if(id=="script.timing")value.timing=static_cast<std::uint32_t>(integer(text,0,UINT32_MAX));
        timeline_->editScriptCall(value);
    } else if(id=="style.time"&&timeline_) {
        if(const auto* ref=timeline_->selectedStyleRef()){
            const auto meter=dm::trackMeter(s,ref->track);
            const auto time=text.containsChar(':')?parsePosition(meter,text):meter.time({integer(text,1,100000000),1,0});
            if(time!=ref->time)timeline_->editStyleRefTime(time);
        }
    } else if(id.starts_with("param.")&&timeline_) {
        if(id=="param.add"){
            timeline_->addParamTarget(static_cast<std::uint32_t>(integer(text,1,dm::paramAllChannels)-1));
            return;
        }
        const auto* track=timeline_->selectedParamTrack();
        const auto* curve=timeline_->parameterCurveForProperties();
        if(!track||!curve)return;
        auto value=*curve;
        if(id=="param.start"){
            const auto duration=value.end-value.start;
            value.start=parseGridPosition(dm::trackMeter(s,track->index),text);value.end=value.start+duration;
        }else if(id=="param.end")value.end=parseGridPosition(dm::trackMeter(s,track->index),text);
        else if(id=="param.duration")value.end=value.start+integer(text,0,INT32_MAX);
        else if(id=="param.from"||id=="param.to"){
            const auto limit=std::numeric_limits<float>::max();
            const auto number=static_cast<float>(decimal(text,-limit,limit));
            if(id=="param.from")value.from=number;else value.to=number;
        }else if(id=="param.shape")value.shape=static_cast<music::ParameterShape>(integer(text,0,UINT32_MAX));
        else if(id=="param.flags")value.flags=static_cast<std::uint32_t>(integer(text,0,UINT32_MAX));
        const auto cursor=showsEchoParameterCurveProperties()&&echoCurveTiming_->usesReferenceMilliseconds()
            ?std::optional(music::TempoMap(s.tempos).ticks(value.start/1000.0)):std::nullopt;
        timeline_->editParamCurve(value,cursor);
    } else if(id.starts_with("signpost.")&&timeline_) {
        const auto* selected=timeline_->selectedSignpost();
        if(!selected)return;
        auto value=*selected;
        if(id=="signpost.group")value.chords=(value.chords&dm::signpostCadence)|pattern(text,dm::signpostGroupMask);
        else value.chords=(value.chords&~dm::signpostCadence)|(integer(text,0,1)?dm::signpostCadence:0);
        timeline_->editSignpost(value);
    } else if(id.starts_with("chord.")&&timeline_) {
        const auto* track=timeline_->selectedChordTrack();
        if(!track)return;
        if(id=="chord.keyRoot"||id=="chord.keyScale") {
            auto key=track->key;const auto index=track->index;
            if(id=="chord.keyRoot")key.root=static_cast<std::uint8_t>(integer(text,0,23));
            else key.scale=pattern(text,music::harmonyPatternMask);
            editDocument("Chord Track Key",[&](auto& root){dm::setChordKey(root,index,key);});
        } else if(const auto* chord=timeline_->selectedChord()) {
            if(id=="chord.level"){chordLevel_=static_cast<unsigned>(integer(text,1,4)-1);return;}
            if(id=="chord.name"||id=="chord.time"||id=="chord.silent") {
                auto value=*chord;
                if(id=="chord.name")value.name=text.toStdString();
                else if(id=="chord.time")value.time=parsePosition(dm::trackMeter(s,track->index),text);
                else if(integer(text,0,1))value.harmony.flags|=music::silentChord;
                else value.harmony.flags&=static_cast<std::uint8_t>(~music::silentChord);
                timeline_->editChord(std::move(value));
            } else {
                const auto selected=music::subChordForLevel(chord->harmony,chordLevel_);
                auto sub=selected?chord->harmony.subChords[*selected]:music::SubChord{};
                if(id=="chord.root")sub.root=static_cast<std::uint8_t>(integer(text,0,23));
                else if(id=="chord.scaleRoot")sub.scaleRoot=static_cast<std::uint8_t>(integer(text,0,23));
                else if(id=="chord.tones")sub.chord=pattern(text,music::harmonyPatternMask);
                else if(id=="chord.scale")sub.scale=pattern(text,music::harmonyPatternMask);
                else if(id=="chord.inversions")sub.inversions=pattern(text,UINT32_MAX);
                timeline_->editChordLevel(chordLevel_,sub);
            }
        }
    } else if((id=="wave.time"||id=="wave.duration")&&timeline_) {
        const auto wave=timeline_->selectedWave();if(!wave)return;
        const auto value=integer(text,id=="wave.time"?0:1,INT64_MAX);
        timeline_->editWaveTime(id=="wave.time"?value:wave->placement.time,id=="wave.duration"?value:wave->placement.duration);
    } else if(id.starts_with("note.")&&timeline_) {
        const auto selected=timeline_->selected();if(!selected)return;
        const auto meter=dm::trackMeter(s,selected->track);
        if(id=="note.logical")timeline_->setOwnership(parseGridPosition(meter,text));
        else if(id=="note.offset")timeline_->setOffset(static_cast<std::int16_t>(integer(text,INT16_MIN,INT16_MAX)));
        else if(id=="note.time"||id=="note.end"){
            const auto& note=selected->note;
            const auto delta=parseGridPosition(meter,text)-note.time-(id=="note.end"?note.duration:0);
            timeline_->editSelected("Sequence Properties",[&](auto& n){
                if(id=="note.end")n.duration+=delta;
                else n.time+=delta;
            });
        }
        else {
            const auto value=integer(text,id=="note.pitch"?0:1,id=="note.pitch"||id=="note.velocity"?127:id=="note.channel"?0xfffffffcu:INT32_MAX);
            timeline_->editSelected("Sequence Properties",[&](auto& n){if(id=="note.pitch")n.pitch=static_cast<std::uint8_t>(value);else if(id=="note.velocity")n.velocity=static_cast<std::uint8_t>(value);else if(id=="note.channel")n.channel=static_cast<std::uint32_t>(value-1);else if(id=="note.duration")n.duration=value;});
        }
    } else if(id.starts_with("tempo.")&&timeline_) {
        const auto selected=timeline_->selectedTempo();if(!selected)return;
        auto value=selected->tempo;
        if(id=="tempo.bpm"){
            double entered;
            try{entered=decimal(text,-std::numeric_limits<double>::max(),std::numeric_limits<double>::max());}
            catch(const std::runtime_error&){return;}
            value.bpm=std::clamp(entered,1.0,1000.0);
            timeline_->editTempo(value);
            if(const auto confirmed=timeline_->selectedTempo()){
                const auto written=text.trim();
                const auto extraPrecision=entered==value.bpm&&written.containsChar('.')&&written.fromLastOccurrenceOf(".",false,false).length()>2;
                tempoEntryText_=TempoEntryText{document_.get(),confirmed->track,confirmed->index,value.bpm,
                    extraPrecision?written:juce::String(value.bpm,2)};
            }
            return;
        }
        else {
            const auto meter=dm::trackMeter(s,selected->track);
            auto p=meter.position(value.time);
            if(id=="tempo.measure")p.measure=integer(text,1,100000000);
            else if(id=="tempo.beat")p.beat=static_cast<int>(integer(text,1,255));
            else if(id=="tempo.tick")p.tick=integer(text,0,3071);
            value.time=meter.time(p);
        }
        timeline_->editTempo(value);
    } else if(id.starts_with("meter.")&&timeline_) {
        if(id!="meter.measure")return;
        const auto selected=timeline_->selectedMeter();if(!selected)return;
        auto value=selected->meter;
        value.time=dm::trackMeter(s,selected->track).time({integer(text,1,100000000),1,0});
        timeline_->editMeter(value);
    } else if(id.starts_with("curve.")&&timeline_) {
        if(!patternCurveTabs_&&(id=="curve.flipHorizontal"||id=="curve.flipVertical")){
            timeline_->flipSelectedSequenceCurves(id=="curve.flipHorizontal");
            return;
        }
        const auto selected=timeline_->selectedCurve();if(!selected||!selected->supported)return;auto value=selected->curve;const auto& c=value.controller;
        if(id=="curve.variations"){
            timeline_->editPatternCurveVariations(static_cast<std::uint32_t>(integer(text,0,UINT32_MAX)));
            return;
        }
        if(id=="curve.time")value.time=parseGridPosition(timeline_->curveMeter(),text);
        else if(id=="curve.flipVertical"){
            const auto sum=music::controllerMinimum(c)+music::controllerMaximum(c);
            value.start=static_cast<std::int16_t>(sum-value.start);
            value.end=static_cast<std::int16_t>(sum-value.end);
        }
        else if(id=="curve.flipHorizontal"){
            if(value.shape==1)return;
            std::swap(value.start,value.end);
            if(value.shape==2||value.shape==3)value.shape=5-value.shape;
        }
        else if(id=="curve.duration")value.duration=integer(text,0,INT32_MAX);
        else if(id=="curve.channel")value.channel=static_cast<std::uint32_t>(integer(text,1,0xfffffffcu)-1);
        else if(id=="curve.type") {value.controller.type=static_cast<std::uint8_t>(integer(text,3,8));if(value.controller.type!=4)value.controller.data=0;if(value.controller.type<7)value.controller.parameter=0;const auto lo=music::controllerMinimum(c),hi=music::controllerMaximum(c);value.start=static_cast<std::int16_t>(std::clamp<int>(value.start,lo,hi));value.end=static_cast<std::int16_t>(std::clamp<int>(value.end,lo,hi));value.reset=static_cast<std::int16_t>(std::clamp<int>(value.reset,lo,hi));}
        else if(id=="curve.number")value.controller.data=static_cast<std::uint8_t>(integer(text,0,127));
        else if(id=="curve.start")value.start=static_cast<std::int16_t>(integer(text,music::controllerMinimum(c),music::controllerMaximum(c)));
        else if(id=="curve.end")value.end=static_cast<std::int16_t>(integer(text,music::controllerMinimum(c),music::controllerMaximum(c)));
        else if(id=="curve.reset")value.reset=static_cast<std::int16_t>(integer(text,music::controllerMinimum(c),music::controllerMaximum(c)));
        else if(id=="curve.shape")value.shape=static_cast<std::uint8_t>(integer(text,0,4));
        else if(id=="curve.resetEnabled"){
            const bool enabled=integer(text,0,1)!=0;
            if(enabled!=bool(value.flags&1)){
                value.flags=static_cast<std::uint8_t>((value.flags&~1u)|enabled);
                if(!patternCurveTabs_){
                    value.reset=0;
                    value.resetDuration=enabled?std::clamp<Tick>(document_->segment().length,0,INT32_MAX):0;
                }
            }
        }
        else if(id=="curve.fromCurrent")value.flags=static_cast<std::uint8_t>((value.flags&~2u)|(integer(text,0,1)<<1));
        else if(id=="curve.resetDuration")value.resetDuration=integer(text,0,INT32_MAX);
        else if(id=="curve.parameter"){const auto tokens=juce::StringArray::fromTokens(text,":","");if(tokens.size()!=2)throw std::runtime_error("Use MSB:LSB (0–127 each)");value.controller.parameter=static_cast<std::uint16_t>((integer(tokens[0],0,127)<<8)|integer(tokens[1],0,127));}
        timeline_->editCurve(value);
    }
}
