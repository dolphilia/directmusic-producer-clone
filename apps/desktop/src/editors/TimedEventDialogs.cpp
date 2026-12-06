#include "TimedEventDialogs.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <limits>
#include <stdexcept>

namespace desktop {
namespace {
namespace music=producer::music;
using music::Tick;

class TimedEventPosition {
public:
    using Fields = std::array<std::string,5>;

    TimedEventPosition(music::MeterMap meter, std::optional<Tick> scriptLength)
        : meter_(std::move(meter)), scriptLength_(scriptLength) {}

    void reset(Tick time, Tick logical) {
        time_=time;
        logical_=logical;
        const auto startBeat=scriptLength_?dm::scriptStartBeat(meter_,time,*scriptLength_):time;
        auto start=meter_.position(startBeat);
        if(scriptLength_)start.tick=time-startBeat;
        const auto belongs=meter_.position(logical);
        initial_={std::to_string(start.measure),std::to_string(start.beat),std::to_string(start.tick),
            std::to_string(belongs.measure),std::to_string(belongs.beat)};
    }

    const Fields& fields() const noexcept { return initial_; }
    bool isScript() const noexcept { return scriptLength_.has_value(); }

    Tick start(const Fields& fields) const {
        if(!changed(fields,0,3))return time_;
        const auto beat=static_cast<int>(number(fields[1]));
        if(scriptLength_)return meter_.time({number(fields[0]),beat,0})+number(fields[2]);
        return meter_.time({number(fields[0]),beat,number(fields[2])});
    }

    Tick belongsTo(const Fields& fields) const {
        if(!changed(fields,3,5)){
            if(scriptLength_&&changed(fields,0,1)){
                auto belongs=meter_.position(logical_);
                belongs.measure+=number(fields[0])-number(initial_[0]);
                return meter_.time(belongs);
            }
            return logical_;
        }
        return meter_.time({number(fields[3]),static_cast<int>(number(fields[4])),0});
    }

private:
    bool changed(const Fields& fields, std::size_t begin, std::size_t end) const {
        return !std::equal(fields.begin()+begin,fields.begin()+end,initial_.begin()+begin);
    }

    static Tick number(const std::string& text) {
        Tick value=0;
        const auto result=std::from_chars(text.data(),text.data()+text.size(),value);
        if(result.ec!=std::errc{}||result.ptr!=text.data()+text.size()||value<INT32_MIN||value>INT32_MAX)
            throw std::runtime_error("Enter a whole number for each musical position");
        return value;
    }

    music::MeterMap meter_;
    std::optional<Tick> scriptLength_;
    Tick time_=0, logical_=0;
    Fields initial_;
};


template<class Reference> bool sameSource(const Reference& saved,const Reference& candidate) {
    if(saved.identity)return saved.identity==candidate.identity;
    if(!saved.filename.empty())return saved.filename==candidate.filename;
    return !saved.name.empty()&&saved.name==candidate.name;
}
template<class Source,class Reference> int savedChoice(const std::vector<Source>& choices,const Reference& saved) {
    int selected=0;
    for(std::size_t i=0;i<choices.size();++i)if(sameSource(saved,choices[i].reference)){
        if(selected)return 0;
        selected=static_cast<int>(i)+1;
    }
    return selected;
}
template<class Reference> juce::String savedLabel(const Reference& reference) {
    return "Saved: "+juce::String(reference.name.empty()?reference.filename:reference.name);
}
int initialTriggerSource(const dm::SegmentTrigger& trigger,std::vector<TriggerSource>& sources,bool motif) {
    if(!trigger.reference)return 0;
    const auto& reference=*trigger.reference;
    int selected=0;
    if(const auto id=reference.projectFileId()){
        const auto target=std::ranges::find_if(sources,[&](const auto& candidate){
            return candidate.projectFileId==id&&
                (motif||!reference.identity||candidate.reference.identity==reference.identity||
                 candidate.duplicateSegmentGuid==reference.identity);
        });
        if(target!=sources.end())selected=static_cast<int>(target-sources.begin())+1;
    }else if(!(selected=savedChoice(sources,reference))){
        sources.push_back({savedLabel(reference),reference,{}});
        selected=static_cast<int>(sources.size());
    }
    if(motif&&selected&&!trigger.motif.empty()){
        auto& names=sources[static_cast<std::size_t>(selected-1)].motifs;
        if(!names.contains(trigger.motif))names.add(trigger.motif);
    }
    return selected;
}
template<class Source> void addSources(auto& box,const std::vector<Source>& sources,int first=1) {
    for(std::size_t i=0;i<sources.size();++i)box.addItem(sources[i].label,first+static_cast<int>(i));
}

constexpr std::array<std::uint32_t,11> boundaries{0,dm::triggerGrid,dm::triggerBeat,dm::triggerBar,
    dm::triggerMarker,dm::triggerSegmentEnd,dm::triggerDefault,dm::triggerAlign|dm::triggerBeat,
    dm::triggerAlign|dm::triggerBar,dm::triggerAlign|dm::triggerSegmentEnd,dm::triggerQueue};
constexpr auto boundaryMask=dm::segmentBoundaryMask|dm::triggerMarker|dm::triggerDefault|dm::triggerAlign;
constexpr auto performanceBoundaryMask=boundaryMask&~dm::triggerMarker;
constexpr std::array performanceBoundaries{dm::triggerDefault,0u,dm::triggerGrid,dm::triggerBeat,dm::triggerBar,
    dm::triggerAlign|dm::triggerBeat,dm::triggerAlign|dm::triggerBar,dm::triggerAlign|dm::triggerSegmentEnd,
    dm::triggerSegmentEnd,dm::triggerQueue};
constexpr std::array<std::uint32_t,5> entryFlags{0,dm::triggerValidTick,dm::triggerValidGrid,dm::triggerValidBeat,dm::triggerValidBar};
constexpr std::array<std::uint32_t,3> invalidationFlags{0,dm::triggerNoInvalidate,dm::triggerInvalidatePrimary};
constexpr std::array deliveryFlags{dm::scriptPrepare,dm::scriptQueue,dm::scriptAtTime};
constexpr std::array boundaryNames{"At Position","Next Grid","Next Beat","Next Bar","Next Play Marker","Segment End",
    "Default","Align to Beat","Align to Barline","Align to Segment","Primary Queue"};
constexpr std::array validStartNames{"By Boundary","Time","Grid","Beat","Barline"};
constexpr std::array invalidationNames{"Cut Off (Regenerate Secondary Segs)","Don't Cut Off","Don't Cut Off Secondary Segs"};
constexpr std::array performanceNames{"Segment's Default","Immediate","Grid","Beat","Barline","Align to Beat",
    "Align to Barline","Align to Segment","End of Segment","End of Segment Queue"};

template<std::size_t N> int selectedFlagId(const std::array<std::uint32_t,N>& options,std::uint32_t value) {
    return static_cast<int>(std::ranges::find(options,value)-options.begin())+1;
}

void replaceFlags(std::uint32_t& flags,std::uint32_t mask,std::uint32_t value) {
    flags=(flags&~mask)|value;
}

void applyTriggerReference(dm::SegmentTrigger& event,const dm::SegmentTrigger& original,bool motif,
    int source,int choice,int initialSource,const std::vector<TriggerSource>& sources){
    const bool sameType=bool(original.itemFlags&dm::triggerMotif)==motif;
    if(!source){
        if(!sameType||initialSource){
            event.reference.reset();
            event.motif.clear();
        }
    }else{
        const auto& target=sources.at(static_cast<std::size_t>(source-1));
        event.motif=motif&&choice?target.motifs[choice-1].toStdString():std::string{};
        if(!sameType||source!=initialSource){
            event.reference=target.reference;
            if(sameType&&target.projectFileId&&original.reference&&original.reference->projectFileId()){
                event.reference->projectAssociation=original.reference->projectAssociation;
                producer::formats::putGuid(event.reference->projectAssociation,0,*target.projectFileId);
            }
        }
    }
    replaceFlags(event.itemFlags,dm::triggerMotif,motif?dm::triggerMotif:0);
}

void applyTriggerRole(std::uint32_t& flags,bool secondary,bool control){
    if(secondary!=bool(flags&dm::triggerSecondary)||control!=bool(flags&dm::triggerControl)){
        const auto role=secondary?dm::triggerSecondary|(control?dm::triggerControl:0):0;
        replaceFlags(flags,dm::triggerSecondary|dm::triggerControl,role);
    }
}

void applyModalTriggerBoundary(std::uint32_t& flags,int boundaryId,int validStartId,int invalidationId,bool canInvalidate){
    const auto boundary=static_cast<std::size_t>(boundaryId-1);
    if(boundary<boundaries.size()){
        const bool changed=(flags&boundaryMask)!=boundaries[boundary];
        replaceFlags(flags,boundaryMask,boundaries[boundary]);
        const auto entry=static_cast<std::size_t>(validStartId-1);
        if(flags&dm::triggerAlign){
            if(entry<entryFlags.size())replaceFlags(flags,dm::validStartMask,entryFlags[entry]);
        }else if(changed)replaceFlags(flags,dm::validStartMask,0);
    }
    const auto invalidation=static_cast<std::size_t>(invalidationId-1);
    if(canInvalidate&&invalidation<invalidationFlags.size())
        replaceFlags(flags,dm::segmentInvalidationMask,invalidationFlags[invalidation]);
}
}


std::unique_ptr<SegmentTriggerWindow> showSegmentTriggerWindow(void* ownerView,dm::SegmentTrigger original,
    music::MeterMap meter,std::vector<TriggerSource> segments,std::vector<TriggerSource> styles,juce::String title,
    std::function<void(const dm::SegmentTrigger&)> apply,std::function<void(const std::string&)> failure){
    const bool motif=(original.itemFlags&dm::triggerMotif)!=0;
    const auto initialSource=initialTriggerSource(original,motif?styles:segments,motif);
    TimedEventPosition position(std::move(meter),std::nullopt);
    position.reset(original.time,original.logical);

    SegmentTriggerWindow::Options options;
    options.title=TRANS(title).toStdString();
    options.issue=original.issue;
    auto& values=options.initial;
    values.motif=motif;
    values.secondary=(original.playFlags&dm::triggerSecondary)!=0;
    values.controlling=(original.playFlags&dm::triggerControl)!=0;
    values.positions=position.fields();
    if(motif&&initialSource){
        values.styleId=initialSource;
        values.motifId=styles[static_cast<std::size_t>(initialSource-1)].motifs.indexOf(original.motif)+1;
    }else if(!motif)values.segmentId=initialSource;
    values.boundaryId=selectedFlagId(boundaries,original.playFlags&boundaryMask);
    values.validStartId=selectedFlagId(entryFlags,original.playFlags&dm::validStartMask);
    values.invalidationId=selectedFlagId(invalidationFlags,original.playFlags&dm::segmentInvalidationMask);
    values.audioPathId=original.playFlags&dm::triggerUseAudioPath?2:1;

    options.segments.reserve(segments.size());
    for(const auto& source:segments)options.segments.push_back(source.label.toStdString());
    options.styles.reserve(styles.size());
    for(const auto& source:styles){
        auto& style=options.styles.emplace_back();
        style.label=source.label.toStdString();
        for(const auto& motifName:source.motifs)style.motifs.push_back(motifName.toStdString());
    }
    for(std::size_t index=0;index<boundaries.size();++index){
        const auto flags=boundaries[index];
        options.boundaries.push_back({TRANS(boundaryNames[index]).toStdString(),(flags&dm::triggerAlign)!=0,
            flags==dm::triggerDefault,flags==dm::triggerQueue});
    }
    for(const auto* name:validStartNames)options.validStarts.push_back(TRANS(name).toStdString());
    for(const auto* name:invalidationNames)options.invalidations.push_back(TRANS(name).toStdString());
    const auto keep=TRANS("Keep Saved Combination").toStdString();
    if(values.boundaryId>static_cast<int>(boundaries.size()))options.boundaries.push_back({keep});
    if(values.validStartId>static_cast<int>(entryFlags.size()))options.validStarts.push_back(keep);
    if(values.invalidationId>static_cast<int>(invalidationFlags.size()))options.invalidations.push_back(keep);

    auto window=std::make_unique<SegmentTriggerWindow>(std::move(options),
        [](const char* label){return TRANS(label).toStdString();});
    if(!window->show(ownerView,[original=std::move(original),initialSource,segments=std::move(segments),
        styles=std::move(styles),position=std::move(position),apply=std::move(apply),failure=std::move(failure)]
        (SegmentTriggerWindow::Values edits){
            try{
                auto event=original;
                const auto source=edits.motif?edits.styleId:edits.segmentId;
                applyTriggerReference(event,original,edits.motif,source,edits.motifId,initialSource,edits.motif?styles:segments);
                for(auto& field:edits.positions)field=juce::String(field).trim().toStdString();
                event.time=position.start(edits.positions);
                event.logical=position.belongsTo(edits.positions);
                applyTriggerRole(event.playFlags,edits.secondary,edits.controlling);
                replaceFlags(event.playFlags,dm::triggerUseAudioPath,edits.audioPathId==2?dm::triggerUseAudioPath:0);
                applyModalTriggerBoundary(event.playFlags,edits.boundaryId,edits.validStartId,edits.invalidationId,
                    !edits.secondary||edits.controlling);
                if(apply)apply(event);
            }catch(const std::exception& error){if(failure)failure(error.what());}
        }))return {};
    return window;
}

std::unique_ptr<NativeSegmentTriggerProperties> SegmentTriggerDialog::modelessEditor(const dm::SegmentTrigger* event,
    music::MeterMap meter,std::vector<TriggerSource> segments,std::vector<TriggerSource> styles,int selectedPage,
    std::function<bool(const dm::SegmentTrigger&)> change,std::function<void(const std::string&)> failure) {
    using Pane = NativeSegmentTriggerProperties;
    const auto localize = []<std::size_t N>(const std::array<const char*, N>& labels) {
        std::array<std::string,N> result;
        std::ranges::transform(labels,result.begin(),[](const auto* label){return TRANS(label).toStdString();});
        return result;
    };
    const auto original=event?*event:dm::SegmentTrigger{};
    TimedEventPosition position(std::move(meter),std::nullopt);
    if(event)position.reset(original.time,original.logical);
    const auto flags=original.playFlags;
    const bool motif=bool(original.itemFlags&dm::triggerMotif);
    const auto initialSource=initialTriggerSource(original,motif?styles:segments,motif);
    const auto initialMotif=motif&&initialSource?styles[static_cast<std::size_t>(initialSource-1)].motifs.indexOf(original.motif)+1:0;
    const auto align=selectedFlagId(entryFlags,flags&dm::validStartMask)-2;
    const auto invalidation=selectedFlagId(invalidationFlags,flags&dm::segmentInvalidationMask)-1;
    Pane::Settings setup{
        .tabs=localize(std::array{"Segment","Boundary"}),.types=localize(std::array{"Segment","Motif"}),
        .roles=localize(std::array{"Primary","Secondary"}),.timing=localize(std::array{"Quick Response","After Prepare Time"}),
        .paths=localize(std::array{"Inherit","Use Target AudioPath"}),
        .frames=localize(std::array{"Type","Performance Boundary","Align Options","Timing"}),
        .alignment=localize(std::array{"at any Time","on any Grid","on any Beat","on any Barline"}),
        .invalidation=localize(invalidationNames),.controlling=TRANS("Controlling Segment").toStdString(),
        .marker=TRANS("Start at next marker").toStdString(),
        .alignMessage=TRANS("If no enter switchpoints\n(destination), switch:").toStdString(),
        .defaultInvalidation=TRANS("Use Target Boundary Invalidation").toStdString(),
        .segmentCaption="Segment:",.styleCaption=TRANS("Style").toStdString(),.motifCaption="Motif:",
        .chooseStyle="<Select Style Above>",.noMotif="<None>",
        .performance=TRANS("Performance Boundary").toStdString(),.audioPath=TRANS("AudioPath").toStdString(),
        .positionLabels=localize(std::array{"Start Time:","Belongs To:","Bar","Beat","Tick"}),
        .segments={},.styles={},.boundaries={},
        .saved={.motif=motif,.secondary=bool(flags&dm::triggerSecondary),.controlling=bool(flags&dm::triggerControl),
            .marker=bool(flags&dm::triggerMarker),.afterPrepare=bool(flags&dm::triggerAfterPrepare),
            .useAudioPath=bool(flags&dm::triggerUseAudioPath),.segment=motif?0:initialSource,.style=motif?initialSource:0,
            .motifChoice=initialMotif,.boundary=selectedFlagId(performanceBoundaries,flags&performanceBoundaryMask)-1,
            .align=align<4?align:-1,.invalidation=invalidation<3?invalidation:-1,.positions=position.fields()},
        .enabled=event!=nullptr,.editable=event&&original.issue.empty()};
    const auto addSources=[&](auto& result,const auto& sources){
        for(const auto& source:sources){
            auto& item=result.emplace_back(Pane::Source{source.label.toStdString(),
                source.reference.name.empty()?source.reference.filename:source.reference.name,{}});
            for(const auto& name:source.motifs)item.motifs.push_back(name.toStdString());
        }
    };
    addSources(setup.segments,segments);
    addSources(setup.styles,styles);
    for(std::size_t i=0;i<performanceBoundaries.size();++i){
        const auto mode=performanceBoundaries[i];
        setup.boundaries.push_back({TRANS(performanceNames[i]).toStdString(),mode==dm::triggerDefault,
            bool(mode&dm::triggerAlign),bool(mode&dm::triggerQueue)});
    }
    if(setup.saved.boundary==static_cast<int>(setup.boundaries.size())){
        const auto mode=flags&performanceBoundaryMask;
        setup.boundaries.push_back({TRANS("Keep Saved Combination").toStdString(),false,bool(mode&dm::triggerAlign),bool(mode&dm::triggerQueue)});
    }
    return std::make_unique<Pane>(std::move(setup),selectedPage,
        [original,initialSource,segments=std::move(segments),styles=std::move(styles),position=std::move(position),
         change=std::move(change),failure=std::move(failure)](const Pane::Values& values) mutable
            ->std::optional<NativeTimedPositionControls::Values> {
        if(!change)return std::nullopt;
        try{
            auto updated=original;
            applyTriggerReference(updated,original,values.motif,values.motif?values.style:values.segment,
                values.motifChoice,initialSource,values.motif?styles:segments);
            auto positions=values.positions;
            for(auto& field:positions)field=juce::String(field).trim().toStdString();
            updated.time=position.start(positions);
            updated.logical=position.belongsTo(positions);
            auto& flags=updated.playFlags;
            applyTriggerRole(flags,values.secondary,values.controlling);
            replaceFlags(flags,dm::triggerUseAudioPath,values.useAudioPath?dm::triggerUseAudioPath:0);
            const auto savedMode=flags&performanceBoundaryMask;
            const auto index=static_cast<std::size_t>(values.boundary);
            const auto mode=index<performanceBoundaries.size()?performanceBoundaries[index]:savedMode;
            replaceFlags(flags,performanceBoundaryMask,mode);
            replaceFlags(flags,dm::triggerMarker,values.marker?dm::triggerMarker:0);
            replaceFlags(flags,dm::triggerAfterPrepare,values.afterPrepare?dm::triggerAfterPrepare:0);
            if(mode&dm::triggerAlign){
                if(values.align>=0)replaceFlags(flags,dm::validStartMask,entryFlags[static_cast<std::size_t>(values.align)+1]);
            }else if(mode!=savedMode)replaceFlags(flags,dm::validStartMask,0);
            if(values.invalidation>=0)replaceFlags(flags,dm::segmentInvalidationMask,invalidationFlags[static_cast<std::size_t>(values.invalidation)]);
            if(!change(updated))return std::nullopt;
            position.reset(updated.time,updated.logical);
            return position.fields();
        }catch(const std::exception& error){
            if(failure)failure(error.what());
            return position.fields();
        }
    });
}


std::unique_ptr<ScriptRoutineWindow> showScriptRoutineWindow(void* ownerView,dm::ScriptTrackEvent original,
    music::MeterMap meter,Tick length,std::vector<ScriptSource> scripts,
    std::function<void(const dm::ScriptTrackEvent&)> apply,std::function<void(const std::string&)> failure) {
    const bool showNone=original.reference.has_value()||original.routine.empty();
    int sourceId=showNone?ScriptRoutineWindow::noneId:0;
    if(original.reference){
        auto matched=savedChoice(scripts,*original.reference);
        if(!matched){
            scripts.push_back({savedLabel(*original.reference),*original.reference,{},false});
            matched=static_cast<int>(scripts.size());
        }
        sourceId=ScriptRoutineWindow::firstScriptId+matched-1;
        auto& routines=scripts[static_cast<std::size_t>(matched-1)].routines;
        if(!original.routine.empty()&&!routines.contains(original.routine))routines.add(original.routine);
    }
    std::vector<ScriptRoutineWindow::Script> choices;
    choices.reserve(scripts.size());
    for(auto& source:scripts){
        auto& choice=choices.emplace_back();
        choice.label=source.label.toStdString();
        source.routines.sort(true);
        for(const auto& routine:source.routines)choice.routines.push_back(routine.toStdString());
    }
    TimedEventPosition position(std::move(meter),length);
    position.reset(original.time,original.logical);
    const auto delivery=std::ranges::find(deliveryFlags,original.timing)-deliveryFlags.begin();
    auto window=std::make_unique<ScriptRoutineWindow>(ScriptRoutineWindow::Options{
        {sourceId,original.routine,static_cast<int>(delivery),position.fields()},std::move(choices),
        !original.reference,showNone,original.issue.empty()},
        [](const char* label){return TRANS(label).toStdString();});
    if(!window->show(ownerView,[original=std::move(original),sourceId,scripts=std::move(scripts),
        position=std::move(position),apply=std::move(apply),failure=std::move(failure)](ScriptRoutineWindow::Values values){
        try{
            auto event=original;
            if(values.scriptId>=ScriptRoutineWindow::firstScriptId){
                const auto& source=scripts.at(static_cast<std::size_t>(values.scriptId-ScriptRoutineWindow::firstScriptId));
                if(values.scriptId!=sourceId)event.reference=source.reference;
                event.routine=std::move(values.routine);
            }
            if(juce::isPositiveAndBelow(values.delivery,static_cast<int>(deliveryFlags.size())))
                event.timing=deliveryFlags[static_cast<std::size_t>(values.delivery)];
            for(auto& field:values.positions)field=juce::String(field).trim().toStdString();
            event.time=position.start(values.positions);
            event.logical=position.belongsTo(values.positions);
            if(apply)apply(event);
        }catch(const std::exception& error){if(failure)failure(error.what());}
    }))return {};
    return window;
}

std::unique_ptr<NativeScriptRoutineProperties> ScriptRoutineDialog::modelessEditor(
    const dm::ScriptTrackEvent* event,bool multiple,music::MeterMap meter,Tick length,std::vector<ScriptSource> scripts,
    std::function<bool(const dm::ScriptTrackEvent&)> change,std::function<void(const std::string&)> failure) {
    std::stable_sort(scripts.begin(),scripts.end(),[](const auto& left,const auto& right){
        const auto labelOrder=left.label.compareNatural(right.label);
        if(labelOrder!=0)return labelOrder<0;
        return juce::String(left.reference.filename).compareNatural(juce::String(right.reference.filename))<0;
    });
    using Modeless=NativeScriptRoutineProperties;
    auto original=event?*event:dm::ScriptTrackEvent{};
    int sourceId=original.reference||original.routine.empty()?1:0;
    if(original.reference){
        auto selected=savedChoice(scripts,*original.reference);
        if(!selected){
            scripts.push_back({savedLabel(*original.reference),*original.reference,{},false});
            selected=static_cast<int>(scripts.size());
        }
        sourceId=selected+1;
    }
    TimedEventPosition position(std::move(meter),length);
    if(event)position.reset(original.time,original.logical);
    const auto delivery=static_cast<int>(std::ranges::find(deliveryFlags,original.timing)-deliveryFlags.begin());
    Modeless::Settings setup{
        .choiceLabels={TRANS("Script").toStdString(),TRANS("Routine").toStdString()},
        .deliveryLabels={TRANS("Quick response").toStdString(),TRANS("Before Time Stamp").toStdString(),
            TRANS("At Time Stamp").toStdString(),TRANS("Keep Saved Timing").toStdString()},
        .positionLabels={TRANS("Start Time:").toStdString(),TRANS("Belongs To:").toStdString(),
            TRANS("Measure").toStdString(),TRANS("Beat").toStdString(),TRANS("Tick").toStdString()},
        .timingLabel=TRANS("Timing").toStdString(),
        .emptySelection=multiple?"Multiple Routines Selected":"",
        .sources={},
        .saved={sourceId,original.routine,delivery,event?position.fields():Modeless::Positions{}},
        .enabled=event!=nullptr,.showSavedTiming=delivery==static_cast<int>(deliveryFlags.size())};
    for(std::size_t i=0;i<scripts.size();++i){
        auto& source=scripts[i];
        source.routines.sort(true);
        auto& item=setup.sources.emplace_back(Modeless::Source{static_cast<int>(i)+2,source.label.toStdString(),{},source.available});
        for(const auto& routine:source.routines)item.routines.push_back(routine.toStdString());
    }
    return std::make_unique<Modeless>(std::move(setup),
        [original=std::move(original),sourceId,scripts=std::move(scripts),position=std::move(position),
         change=std::move(change),failure=std::move(failure)](Modeless::Values values) mutable -> std::optional<Modeless::Values> {
            if(!original.issue.empty()||!change)return std::nullopt;
            try{
                auto updated=original;
                if(values.source>=2){
                    const auto& source=scripts.at(static_cast<std::size_t>(values.source-2));
                    if(values.source!=sourceId)updated.reference=source.reference;
                    updated.routine=values.routine;
                }
                if(juce::isPositiveAndBelow(values.delivery,static_cast<int>(deliveryFlags.size())))
                    updated.timing=deliveryFlags[static_cast<std::size_t>(values.delivery)];
                for(auto& field:values.positions)field=juce::String(field).trim().toStdString();
                updated.time=position.start(values.positions);
                updated.logical=position.belongsTo(values.positions);
                if(updated==original||!change(updated))return std::nullopt;
                original=std::move(updated);
                sourceId=values.source;
                position.reset(original.time,original.logical);
                values.positions=position.fields();
                return values;
            }catch(const std::exception& e){
                if(failure)failure(e.what());
                const auto selected=static_cast<int>(std::ranges::find(deliveryFlags,original.timing)-deliveryFlags.begin());
                return Modeless::Values{sourceId,original.routine,selected,position.fields()};
            }
        });
}
}
