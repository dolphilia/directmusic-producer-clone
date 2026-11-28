#include "../apps/desktop/src/playback/SegmentPlayback.h"
#include "../apps/desktop/src/playback/AudioExport.h"
#include "../apps/desktop/src/playback/ScriptTrackPlayback.h"
#include <producer/formats/style.h>
#include <producer/formats/style_player.h>
#include <producer/formats/dls_edit.h>
#include <producer/formats/audio_path.h>
#include <producer/formats/tool_graph.h>
#include <producer/formats/script.h>
#include <producer/project/container_resolver.h>
#include <producer/project/script_session.h>
#include <producer/project/session.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
#include <stdexcept>

using namespace producer;
namespace dm=formats::directmusic;
namespace {
void check(bool yes,const char* why){if(!yes)throw std::runtime_error(why);}
template<class F> void rejects(F action){try{action();}catch(const std::exception&){return;}throw std::runtime_error("Invalid SegmentRef accepted");}
struct Folder {
    std::filesystem::path path=std::filesystem::temp_directory_path()/("producer-trigger-"+std::to_string(std::random_device{}()));
    Folder(){std::filesystem::create_directories(path);}
    ~Folder(){std::error_code error;std::filesystem::remove_all(path,error);}
};
void segmentReferenceRename() {
    Folder folder;
    const auto path=folder.path/"Rename.pro";
    project::Session session;
    const auto caller=std::make_shared<project::Document>(dm::newSegment("Caller"),true);
    const auto target=std::make_shared<project::Document>(dm::newSegment("Target"),true);
    const auto other=std::make_shared<project::Document>(dm::newSegment("Other"),true);
    target->apply("Insert Note",[](auto& root){dm::insertNote(root,2,{0,192,0,62,100});});
    other->apply("Insert Note",[](auto& root){dm::insertNote(root,2,{0,192,0,69,100});});
    for(const auto& doc:{caller,target,other})session.add(doc);
    session.save(path);
    dm::SegmentTrigger event;
    event.time=event.logical=768;
    const auto targetGuid=dm::objectIdentity(target->root());
    auto association=formats::Bytes(32,0x5a);
    formats::putGuid(association,0,*target->projectFileId());
    event.reference=dm::SegmentTriggerReference{targetGuid,"Target.sgp","Target",association};
    caller->apply("Insert Trigger",[&](auto& root){
        dm::insertNote(root,2,{0,192,0,55,100});
        dm::setSegmentTrigger(root,dm::addTrack(root,dm::TrackType::segmentRefs),{},event);
    });
    session.save(path);
    const auto priorCaller=formats::readFile(caller->path()), priorTarget=formats::readFile(target->path());
    const auto priorOther=formats::readFile(other->path()), priorProject=formats::readFile(path);
    rejects([&]{session.renameSegmentFile(*target,"Other.sgp");});
    check(formats::readFile(other->path())==priorOther&&formats::readFile(target->path())==priorTarget,
        "A conflicting file rename changed the input");
    session.renameSegmentFile(*target,"Lead");
    check(!std::filesystem::exists(folder.path/"Target.sgp")&&target->path()==folder.path/"Lead.sgp"&&
        formats::readFile(target->path())==priorTarget&&formats::readFile(path)==priorProject,
        "A file rename changed the Segment content or saved the Project immediately");
    check(target->renameSegment("Other")&&session.undo(*target)&&target->name()=="Other"&&
        session.redo(*target)&&target->name()=="Other"&&formats::readFile(target->path())==priorTarget,
        "The logical name entered the musical edit history or was saved immediately");
    check(session.segmentTriggerTarget(*caller,event)==target,"The file ID lost its target during rename");
    session.saveDocument(*caller,caller->path());
    const auto readReference=[](const auto& document){return *document.segment().triggers.front().events.front().reference;};
    const auto onlyCaller=readReference(project::Document::load(caller->path()));
    check(onlyCaller.filename=="Lead.sgp"&&onlyCaller.name=="Other"&&onlyCaller.identity==targetGuid&&
        onlyCaller.projectAssociation==association&&formats::readFile(target->path())==priorTarget&&
        formats::readFile(caller->path())!=priorCaller,
        "Saving Caller did not synchronize exactly its reference metadata");
    session.saveSelectedDocuments({});
    auto reopened=project::Session::load(path);
    const auto a=reopened.entries()[0].document,b=reopened.entries()[1].document,c=reopened.entries()[2].document;
    check(a&&b&&c&&b->name()=="Target"&&b->projectFileId()==target->projectFileId()&&
        reopened.segmentTriggerTarget(*a,a->segment().triggers.front().events.front())==b,
        "Reopening after discarding the logical name lost the renamed file or chose the duplicate name");
    const std::array catalog{a->snapshot(),b->snapshot(),c->snapshot()};
    const auto playback=desktop::prepareSegment(a->snapshot(),catalog).playback;
    check(playback.triggers.size()==1&&playback.triggers.front().time==768&&
        playback.triggers.front().target->notes.front().pitch==62,"Playback selected the wrong Segment");
    const auto track=a->segment().triggers.front().index;
    auto mismatched=a->segment().triggers.front().events.front();
    formats::putGuid(mismatched.reference->projectAssociation,0,dm::newGuid());
    a->apply("Unknown Project file ID",[&](auto& root){dm::setSegmentTrigger(root,track,0,mismatched);});
    check(!reopened.segmentTriggerTarget(*a,mismatched),"An unknown file ID fell back to the object GUID");
    const auto missing=desktop::prepareSegment(a->snapshot(),catalog);
    check(missing.playback.triggers.empty()&&missing.playback.notes.size()==1&&!missing.notices.empty(),
        "An unresolved Producer association prevented playback of the referring Segment");
}
void referenceProjectLinks() {
    Folder folder;
    auto awayDirectory=folder.path/"Away",homeDirectory=folder.path/"Home";
    std::filesystem::create_directories(awayDirectory);
    std::filesystem::create_directories(homeDirectory);
    const auto awayPath=awayDirectory/"RefAway.pro",homePath=homeDirectory/"RefHome.pro";
    const auto makeSegment=[](const char* name,std::uint8_t pitch){
        auto document=std::make_shared<project::Document>(dm::newSegment(name),true);
        document->apply("Note",[pitch](auto& root){dm::insertNote(root,2,{0,192,0,pitch,100});});
        return document;
    };
    project::Session away;
    const auto target=makeSegment("Target",67),child=makeSegment("Child",71);
    target->save(awayDirectory/"D-AwayExact.sgp");
    away.add(target);away.add(child);
    away.save(awayPath);
    dm::SegmentTrigger downstream;
    downstream.time=downstream.logical=768;
    downstream.reference=away.segmentTriggerReferenceFor(*target,*child);
    target->apply("Child",[&](auto& root){
        dm::setSegmentTrigger(root,dm::addTrack(root,dm::TrackType::segmentRefs),{},downstream);
    });
    away.save(awayPath);
    const auto attached=std::make_shared<const project::Session>(project::Session::load(awayPath));
    const auto recordedTarget=attached->entries().front().document;
    const auto targetBytes=recordedTarget->bytes(),awayBytes=formats::readFile(awayPath);

    project::Session home;
    const auto caller=makeSegment("Caller",55),local=makeSegment("Alternate",64);
    local->save(homeDirectory/"B-Target.sgp");
    home.add(caller);home.add(local);
    home.save(homePath);
    check(home.attachReferenceProject(attached)&&!home.attachReferenceProject(attached),
        "A Reference Project could not be opened or was opened twice");
    auto reference=home.segmentTriggerReferenceFor(*caller,*recordedTarget);
    check(reference.filename=="D-AwayExact.sgp"&&reference.projectFileId()==recordedTarget->projectFileId(),
        "An explicit Reference Project link used a copied file or the wrong file identifier");
    std::fill(reference.projectAssociation.begin()+16,reference.projectAssociation.end(),0x53);
    auto initial=reference;
    initial.filename="B-Target.sgp";
    formats::putGuid(initial.projectAssociation,0,dm::newGuid());
    dm::SegmentTrigger cue;
    cue.logical=cue.time=768;
    cue.reference=initial;
    std::size_t track=SIZE_MAX;
    caller->apply("Trigger",[&](auto& root){
        track=dm::addTrack(root,dm::TrackType::segmentRefs);
        dm::setSegmentTrigger(root,track,{},cue);
    });
    const auto event=[](const project::Document& document)->const dm::SegmentTrigger& {
        return document.segment().triggers.front().events.front();
    };
    const auto playback=[&](const project::Document& source){
        const std::array catalog{source.snapshot(),local->snapshot()};
        desktop::ReferencePlaybackCatalogs references;
        for(const auto& ref:home.referenceProjects()){
            auto& group=references.emplace_back();
            for(const auto& entry:ref->entries())group.push_back(entry.document->snapshot());
        }
        return desktop::prepareSegment(source.snapshot(),catalog,{},{},nullptr,48000,false,false,{},false,references).playback;
    };
    check(!home.segmentTriggerTarget(*caller,event(*caller))&&playback(*caller).triggers.empty(),
        "An attached Project was included in automatic matching");
    local->renameSegment("Target");
    check(home.segmentTriggerTarget(*caller,event(*caller))==local&&
        playback(*caller).triggers.front().target->notes.front().pitch==64,
        "A Home candidate was displaced by the GUID match in Away");
    local->renameSegment("Alternate");
    cue.reference=reference;
    caller->apply("Choose Away",[&](auto& root){dm::setSegmentTrigger(root,track,0,cue);});
    check(home.undo(*caller)&&!home.segmentTriggerTarget(*caller,event(*caller))&&
        home.redo(*caller)&&home.segmentTriggerTarget(*caller,event(*caller))==recordedTarget,
        "Undo or Redo lost the explicit Project link");
    auto rendered=playback(*caller);
    check(rendered.triggers.size()==1&&rendered.triggers.front().target->notes.front().pitch==67&&
        rendered.triggers.front().target->triggers.front().target->notes.front().pitch==71,
        "The renderer did not keep dependencies scoped to the referenced Project");
    home.saveDocument(*caller,caller->path());
    const auto linked=formats::readFile(caller->path());
    check(home.filesLinkedFrom(*attached)==std::vector{recordedTarget->path()},
        "Close confirmation omitted the linked file");
    home.detachReferenceProject(*attached);
    check(!home.segmentTriggerTarget(*caller,event(*caller))&&playback(*caller).triggers.empty()&&
        formats::readFile(caller->path())==linked&&!caller->dirty(),
        "Closing the Reference Project changed disk or kept the link playable");
    check(home.attachReferenceProject(attached)&&!home.segmentTriggerTarget(*caller,event(*caller))&&
        playback(*caller).triggers.empty(),"Reattaching immediately revived a suspended trigger");
    home.reopenSegmentLinks(*caller);
    check(home.segmentTriggerTarget(*caller,event(*caller))==recordedTarget&&
        playback(*caller).triggers.front().target->notes.front().pitch==67,
        "Reopening the Caller failed to restore its saved association");

    auto cold=project::Session::load(homePath);
    const auto restored=cold.entries().front().document;
    check(!cold.segmentTriggerTarget(*restored,event(*restored))&&cold.attachReferenceProject(attached)&&
        cold.segmentTriggerTarget(*restored,event(*restored))==recordedTarget,
        "The saved association failed across Project reload");
    auto changedId=event(*restored);
    formats::putGuid(changedId.reference->projectAssociation,0,dm::newGuid());
    check(!cold.segmentTriggerTarget(*restored,changedId),
        "Changing just the Project file ID did not invalidate the cross-Project binding");
    check(formats::readFile(awayPath)==awayBytes&&formats::readFile(recordedTarget->path())==targetBytes,
        "A cross-Project link modified the referenced Project");
}
void auditionOnly() {
    Folder folder;
    project::Document child(dm::newSegment("Child"));
    child.apply("Note",[](auto& root){dm::insertNote(root,2,{0,192,0,67,100});});
    child.save(folder.path/"Child.sgp");
    project::Document design(dm::newSegment("Design"));
    std::size_t triggerTrack=0;
    design.apply("Trigger",[&](auto& root){
        dm::insertNote(root,2,{192,192,0,44,100});
        triggerTrack=dm::addTrack(root,dm::TrackType::segmentRefs);
        dm::SegmentTrigger event;event.time=event.logical=768;event.playFlags=dm::triggerSecondary;
        event.reference=dm::SegmentTriggerReference{dm::objectIdentity(child.root()),"Child.sgp","Child"};
        dm::setSegmentTrigger(root,triggerTrack,{},event);
        dm::setTrackFlag(root,triggerTrack,dm::trackClockTime,true);
        auto& tracks=root.find("LIST","trkl")->children;
        tracks[triggerTrack].children.push_back(formats::leaf("keep",{7,8,9}));
        tracks[triggerTrack].children.back().padding=0xa5;
    });
    design.save(folder.path/"Design.sgp");
    const auto before=design.bytes();
    const auto tracksBefore=design.root().find("LIST","trkl")->children;
    const auto runtimeFlagsBefore=dm::trackFlags(design.root(),triggerTrack);
    const auto id=dm::objectIdentity(design.root());
    design.apply("Audition",[&](auto& root){dm::setTrackDesignOnly(root,triggerTrack,true);});
    const auto on=design.bytes();
    check(dm::trackProducerFlags(design.root(),triggerTrack)==1&&
        dm::trackFlags(design.root(),triggerTrack)==runtimeFlagsBefore,
        "Audition was stored as a runtime Track flag");
    const auto& changed=design.root().find("LIST","trkl")->children;
    check(changed[2].encode()==tracksBefore[2].encode()&&changed[triggerTrack].find("keep")->padding==0xa5,
        "Audition changed another Track or opaque padding");
    check(design.undo()&&design.bytes()==before&&design.redo()&&design.bytes()==on,"Audition history changed bytes");
    design.apply("Off",[&](auto& root){dm::setTrackDesignOnly(root,triggerTrack,false);});
    check(design.bytes()==before,"Off did not remove a newly created empty Producer flag");
    design.undo();design.save(design.path());
    auto reopened=project::Document::load(design.path());
    check(reopened.bytes()==on&&dm::trackProducerFlags(reopened.root(),triggerTrack)==1,"Design save lost Audition");
    const std::array catalog{child.snapshot(),design.snapshot()};
    check(desktop::prepareSegment(design.snapshot(),catalog).playback.triggers.size()==1,
        "Audition disabled normal Producer playback");
    const auto outputDir=folder.path/"runtime";std::filesystem::create_directory(outputDir);
    const auto runtimePath=outputDir/"Design.sgt";
    auto runtime=project::runtimeSegment(design.snapshot(),catalog,runtimePath);
    check(dm::inspectSegment(runtime).tracks.size()+1==dm::inspectSegment(design.root()).tracks.size()&&
        dm::inspectSegment(runtime).triggers.empty()&&dm::objectIdentity(runtime)==id&&design.bytes()==on,
        "Runtime did not omit exactly the Audition Track or changed its source/GUID");
    formats::writeFileAtomic(runtimePath,runtime.encode());
    const auto runtimeDoc=project::Document::load(runtimePath);
    check(desktop::prepareSegment(runtimeDoc.snapshot(),{}).playback.triggers.empty()&&
        desktop::prepareSegment(runtimeDoc.snapshot(),{}).playback.notes.size()==1,"Runtime lost normal notes");
    rejects([&]{project::runtimeSegment(design.snapshot(),catalog,design.path());});
    rejects([&]{project::runtimeSegment(design.snapshot(),catalog,child.path());});
    auto off=design.root();dm::setTrackDesignOnly(off,triggerTrack,false);
    const auto offRuntime=project::runtimeSegment(design.snapshot().withRoot(off),catalog,outputDir/"Off.sgt");
    check(dm::inspectSegment(offRuntime).triggers[0].events[0].reference->filename=="..\\Child.sgp",
        "Runtime reference was not rebased to its output folder");
    auto extended=off;
    auto flags=formats::leaf("sgpo",{0x80,0,0,0,0x78});flags.padding=0xc3;
    extended.find("LIST","trkl")->children[triggerTrack].children.push_back(flags);
    const auto extendedBefore=extended.encode();
    dm::setTrackDesignOnly(extended,triggerTrack,true);
    check(dm::trackProducerFlags(extended,triggerTrack)==0x81,"Unknown Producer bits were lost");
    dm::setTrackDesignOnly(extended,triggerTrack,false);
    check(extended.encode()==extendedBefore&&dm::runtimeSegment(extended).encode()==extendedBefore,
        "Unknown Producer bits, suffix, padding or unflagged Track were lost");
    extended.find("LIST","trkl")->children.push_back(formats::leaf("unkn",{0x42}));
    check(dm::runtimeSegment(extended).find("LIST","trkl")->children.back().id=="unkn",
        "Runtime filtered an unknown list child");
    auto malformed=off;
    malformed.find("LIST","trkl")->children[triggerTrack].children.push_back(formats::leaf("sgpo",{1}));
    project::Document bad(malformed);const auto badBytes=bad.bytes();
    rejects([&]{bad.apply("Invalid",[&](auto& root){dm::setTrackDesignOnly(root,triggerTrack,true);});});
    rejects([&]{dm::runtimeSegment(malformed);});
    check(bad.bytes()==badBytes,"Invalid Audition edit was not atomic");
    malformed=extended;
    malformed.find("LIST","trkl")->children[triggerTrack].children.push_back(flags);
    rejects([&]{dm::setTrackDesignOnly(malformed,triggerTrack,true);});
    rejects([&]{dm::runtimeSegment(malformed);});
    project::Document container(dm::newContainer("Set"));
    container.save(folder.path/"Set.cop");
    container.apply("Embed",[&](auto& root){project::addContainerDesignLink(root,container,design,false);});
    const auto embedded=project::runtimeContainer(container.snapshot(),catalog,outputDir/"Set.con");
    const auto view=dm::inspectContainer(embedded);
    check(view.objects[0].payload&&dm::inspectSegment(*view.objects[0].payload).triggers.empty(),
        "Runtime Container retained an embedded Segment's Audition Track");
    check(design.bytes()==on&&formats::readFile(design.path())==on,"Runtime export changed the design file");
}
void emptyTriggerRoundTrip(const std::filesystem::path& path) {
    project::Document document(dm::newSegment("Empty Trigger"));
    dm::SegmentTrigger event;
    event.time=event.logical=768;
    auto motif=event;
    motif.time=motif.logical=1536;
    motif.itemFlags=dm::triggerMotif;
    const project::Document style(dm::newStyle("Pending Style"));
    auto motifWithStyle=motif;
    motifWithStyle.time=motifWithStyle.logical=2304;
    motifWithStyle.reference=dm::SegmentTriggerReference{dm::objectIdentity(style.root()),{},"Pending Style"};
    document.apply("Insert an unassigned trigger",[&](auto& root){
        dm::setSegmentSettings(root,{3072});
        const auto track=dm::addTrack(root,dm::TrackType::segmentRefs);
        dm::setSegmentTrigger(root,track,{},event);
        dm::setSegmentTrigger(root,track,{},motif);
        dm::setSegmentTrigger(root,track,{},motifWithStyle);
    });
    document.save(path);
    const auto reopened=project::Document::load(path);
    const auto view=dm::inspectSegment(reopened.root());
    check(view.triggers.size()==1&&view.triggers.front().events==std::vector{event,motif,motifWithStyle},
        "An unassigned Segment Trigger did not survive save and reopen");
    const auto catalog=std::vector{style.snapshot()};
    const auto prepared=desktop::prepareSegment(reopened.snapshot(),desktop::PlaybackCatalog(catalog));
    check(prepared.playback.triggers.empty()&&prepared.notices.empty(),
        "An unassigned Segment Trigger was scheduled during playback preparation");
}
void run(){
    Folder folder;
    emptyTriggerRoundTrip(folder.path/"Empty Trigger.sgp");
    auto parent=std::make_shared<project::Document>(dm::newSegment("Parent"));
    auto child=std::make_shared<project::Document>(dm::newSegment("Child"));
    child->apply("Notes",[](auto& root){dm::setSegmentSettings(root,{1536,768});dm::setInitialTempo(root,60);dm::insertNote(root,2,{768,768,0,60,127});});
    child->save(folder.path/"Child.sgp");parent->save(folder.path/"Parent.sgp");
    std::size_t track=SIZE_MAX;
    dm::SegmentTrigger trigger;trigger.time=791;trigger.logical=768;trigger.playFlags=dm::triggerSecondary|dm::triggerBeat;
    trigger.reference=dm::SegmentTriggerReference{formats::readGuid(child->root().find("guid")->data,0),"Child.sgp","Child"};
    parent->apply("Trigger",[&](auto& root){dm::setSegmentSettings(root,{3072});track=dm::addTrack(root,dm::TrackType::segmentRefs);dm::setSegmentTrigger(root,track,{},trigger);});
    child->apply("Unsaved note",[](auto& root){auto note=dm::inspectSegment(root).notes[0].note;note.pitch=65;dm::changeNote(root,2,0,note);});
    const auto source=parent->bytes(),target=child->bytes(),disk=formats::readFile(child->path());
    std::vector<std::shared_ptr<project::Document>> documents{parent,child};
    auto catalog=desktop::snapshotCatalog(documents);
    const auto prepared=desktop::prepareSegment(parent->snapshot(),catalog);
    check(prepared.playback.triggers.size()==1&&prepared.playback.triggers[0].time==1536&&prepared.playback.triggers[0].start==768
        &&prepared.playback.triggers[0].target->notes[0].pitch==65,"SegmentRef did not resolve the unsaved child, its Start, and the next Beat");
    desktop::AudioExportRequest request{parent->snapshot(),catalog,0,3072,8000,folder.path/"Trigger.wav"};
    check(desktop::exportAudio(request),"SegmentRef audio export failed");
    const auto output=formats::Chunk::parse(formats::readFile(request.destination));
    const auto& pcm=output.find("data")->data;
    check(std::all_of(pcm.begin(),pcm.begin()+8000*4,[](auto b){return b==0;})
        &&std::any_of(pcm.begin()+8000*4,pcm.end(),[](auto b){return b!=0;}),"Export did not start the referenced Segment at the resolved frame");
    check(parent->bytes()==source&&child->bytes()==target&&formats::readFile(child->path())==disk,"Preparing SegmentRef changed the source");
    parent->apply("Primary",[&](auto& root){
        auto primary=trigger;primary.playFlags=dm::triggerBeat;
        dm::setSegmentTrigger(root,track,0,primary);dm::setSegmentSettings(root,{4608});
        dm::insertNote(root,2,{2304,2304,0,72,127});
    });
    request.source=parent->snapshot();request.end=4608;request.destination=folder.path/"Primary.wav";
    const auto primary=desktop::prepareSegment(request.source,request.catalog);
    check(primary.playback.triggers.size()==1&&primary.playback.triggers[0].role==engine::TriggerRole::primary,"Native Primary flags were not used");
    check(desktop::exportAudio(request),"Primary SegmentRef export failed");
    const auto primaryWave=formats::Chunk::parse(formats::readFile(request.destination));
    const auto& primaryPcm=primaryWave.find("data")->data;
    check(primaryPcm.size()==24000*4&&std::any_of(primaryPcm.begin()+8000*4,primaryPcm.begin()+16000*4,[](auto b){return b!=0;})
        &&std::all_of(primaryPcm.begin()+17000*4,primaryPcm.end(),[](auto b){return b==0;}),
        "The replaced parent played again in the export or the original range was lost");
    request.begin=1920;request.end=3840;request.destination=folder.path/"Primary range.wav";
    check(desktop::exportAudio(request),"Primary SegmentRef range export failed");
    const auto rangeBytes=formats::readFile(request.destination);
    const auto rangeWave=formats::Chunk::parse(rangeBytes);
    const auto& range=rangeWave.find("data")->data;
    check(std::equal(range.begin(),range.end(),primaryPcm.begin()+10000*4,primaryPcm.begin()+20000*4),
        "Export started after the switch disagreed with the same slice of a full export");
    unsigned progressCalls=0;
    check(!desktop::exportAudio(request,[&](auto,auto total){return !total||++progressCalls<2;})
        &&formats::readFile(request.destination)==rangeBytes,"Cancelling the Primary export pre-roll changed the existing destination");
    parent->undo();
    parent->apply("Control Secondary",[&](auto& root){
        auto control=trigger;control.playFlags|=dm::triggerControl;
        dm::setSegmentTrigger(root,track,0,control);
    });
    request.source=parent->snapshot();request.begin=0;request.end=3072;request.destination=folder.path/"Control.wav";
    const auto control=desktop::prepareSegment(request.source,request.catalog);
    check(control.playback.triggers.size()==1&&control.playback.triggers[0].role==engine::TriggerRole::control,
        "Native Control Secondary flags were not used");
    check(desktop::exportAudio(request),"Control Secondary export failed");
    const auto controlWave=formats::Chunk::parse(formats::readFile(request.destination));
    const auto& controlPcm=controlWave.find("data")->data;
    check(controlPcm.size()==20000*4&&std::any_of(controlPcm.begin()+8000*4,controlPcm.begin()+16000*4,[](auto b){return b!=0;}),
        "The controlling tempo did not extend the WAV to the selected tick boundary");
    request.begin=1920;request.end=2688;request.destination=folder.path/"Control range.wav";
    check(desktop::exportAudio(request),"Control Secondary range export failed");
    const auto controlRangeBytes=formats::readFile(request.destination);
    const auto controlRange=formats::Chunk::parse(controlRangeBytes);
    const auto& controlRangePcm=controlRange.find("data")->data;
    check(std::equal(controlRangePcm.begin(),controlRangePcm.end(),controlPcm.begin()+12000*4,controlPcm.begin()+18000*4),
        "A selected range inside the control interval did not match the full export");
    check(!desktop::exportAudio(request,{},[]{return false;})&&formats::readFile(request.destination)==controlRangeBytes,
        "Cancelling the shared-tempo export after rewriting the header replaced the destination");
    parent->undo();
    auto duplicate=std::make_shared<project::Document>(*child);documents.push_back(duplicate);
    rejects([&]{desktop::prepareSegment(parent->snapshot(),desktop::snapshotCatalog(documents));});documents.pop_back();
    child->apply("Cycle",[&](auto& root){auto back=trigger;back.time=back.logical=0;back.reference=dm::SegmentTriggerReference{formats::readGuid(parent->root().find("guid")->data,0),"Parent.sgp","Parent"};const auto t=dm::addTrack(root,dm::TrackType::segmentRefs);dm::setSegmentTrigger(root,t,{},back);});
    rejects([&]{desktop::prepareSegment(parent->snapshot(),desktop::snapshotCatalog(documents));});child->undo();
    parent->apply("Missing source",[&](auto& root){auto missing=trigger;missing.reference->filename="Missing.sgp";dm::setSegmentTrigger(root,track,0,missing);});
    rejects([&]{desktop::prepareSegment(parent->snapshot(),desktop::snapshotCatalog(documents));});parent->undo();
    parent->apply("Group meter",[&](auto& root){
        dm::setTrackGroups(root,track,2);
        const auto meter=dm::addTrack(root,dm::TrackType::meter,2);
        dm::setMeterEvent(root,meter,0,{0,3,8,4});
    });
    const auto grouped=desktop::prepareSegment(parent->snapshot(),desktop::snapshotCatalog(documents));
    check(grouped.playback.triggers[0].time==1152,"SegmentRef launch boundary did not use its Track Groups' meter");
    parent->undo();

    auto style=dm::newStyle("Motifs");const auto motif=dm::addStylePattern(style,"Intro",0,true);
    const auto part=dm::inspectStyle(style).patterns[motif].parts[0].part;
    dm::insertStyleNote(style,part,{0,768,1,0,67,100,dm::stylePlayFixed});
    auto ownedStyle=std::make_shared<project::Document>(std::move(style));documents.push_back(ownedStyle);
    parent->apply("Motif",[&](auto& root){auto ref=trigger;ref.time=ref.logical=0;ref.itemFlags=dm::triggerMotif;ref.motif="Intro";ref.reference=dm::SegmentTriggerReference{formats::readGuid(ownedStyle->root().find("guid")->data,0),{},"Motifs"};dm::setSegmentTrigger(root,track,0,ref);});
    const auto motifs=desktop::prepareSegment(parent->snapshot(),desktop::snapshotCatalog(documents));
    check(motifs.playback.triggers.size()==1&&motifs.playback.triggers[0].target->notes.size()==1
        &&motifs.playback.triggers[0].target->notes[0].pitch==67,"A native Style Motif reference did not generate its authored note");
    auto dls=dm::newDls("External");
    const auto wave=dm::appendDlsWave(dls,dm::newPcmWave("Sample",8000,std::vector<float>(8000,.25f)));
    dm::appendDlsInstrument(dls,0,0,"Instrument",wave);
    const auto path=folder.path/"External.dlp";
    const auto data=dls.encode();formats::writeFileAtomic(path,data);
    ownedStyle->apply("External collection",[&](auto& root){
        const auto address=dm::addStyleBand(root,"Motif Band");
        auto& band=dm::bandAt(root,address);dm::insertBandInstrument(band,{});dm::assignBandCollection(band,0,dls,0);
        auto& instrument=band.find("LIST","lbil")->children[0];
        auto* ref=instrument.find("LIST","DMRF");
        auto& header=ref->find("refh")->data;
        formats::put32(header,16,formats::read32(header,16)|16u);
        ref->children.push_back(formats::leaf("file",formats::utf16le("External.dlp")));
    });
    ownedStyle->save(folder.path/"Motifs.stp");
    request.source=parent->snapshot();request.catalog=desktop::snapshotCatalog(documents);request.destination=path;
    const auto external=desktop::prepareSegment(request.source,request.catalog);
    check(external.externalFiles==std::vector<std::filesystem::path>{std::filesystem::weakly_canonical(path)},
        "Export did not track a Motif's external DLS dependency");
    rejects([&]{desktop::exportAudio(request);});
    check(formats::readFile(path)==data,"SegmentRef export replaced an external DLS input");

    ownedStyle->apply("Relative Motif",[&](auto& root){
        auto ref=dm::inspectStyle(root).patterns[motif].parts[0];ref.subChordLevel=1;
        dm::changeStylePartRef(root,motif,0,ref);
        dm::changeStyleNote(root,part,0,{0,768,1,0,60,100,2});
    });
    child->apply("Controller Chord",[](auto& root){
        const auto chords=dm::addTrack(root,dm::TrackType::chords,2);
        dm::ChordEvent event;event.time=768;event.harmony.subChords[0].root=7;
        dm::setChordEvent(root,chords,{},event);
    });
    parent->apply("Grouped control",[&](auto& root){
        dm::setTrackGroups(root,track,2);
        auto ref=trigger;ref.playFlags=dm::triggerSecondary|dm::triggerControl;ref.time=ref.logical=0;
        dm::setSegmentTrigger(root,track,{},ref);
    });
    const auto harmonized=desktop::prepareSegment(parent->snapshot(),desktop::snapshotCatalog(documents));
    check(harmonized.playback.triggers.size()==2,"The native Motif and controlling Segment did not both resolve");
    const auto& relative=*harmonized.playback.triggers[0].target;
    const auto& chordCue=*harmonized.playback.triggers[1].target;
    check(relative.notes.size()==1&&relative.notes[0].groups==2&&relative.harmonicNotes.size()==1
        &&relative.harmonicNotes[0].pitch.mode==2&&relative.harmonicNotes[0].pitch.level==1
        &&chordCue.chordTracks.size()==1&&chordCue.chordTracks[0].groups==2
        &&chordCue.chordTracks[0].timeline.changes[0].harmony.subChords[0].root==7,
        "Native Track Groups, Play Mode, SubChord Level or the Chord Track were lost during preparation");
}
void nativeStyleSeedPlayback(){
    constexpr music::Tick bar=3072;
    const auto makeStyle=[](const char* name,std::uint8_t velocity){
        auto style=dm::newStyle(name);
        const auto pattern=dm::addStylePattern(style,"Pattern",0);
        auto reference=dm::inspectStyle(style).patterns.at(pattern).parts.front();
        reference.variationMode=static_cast<std::uint8_t>(music::VariationMode::random);
        dm::changeStylePartRef(style,pattern,0,reference);
        for(std::size_t i=0;i<32;++i)
            dm::setStylePartVariation(style,reference.part,i,i<4?0x7fffffffu:0x20000000u);
        for(const auto grid:{0,8})for(std::uint16_t i=0;i<4;++i)
            dm::insertStyleNote(style,reference.part,{grid,192,1u<<i,0,static_cast<std::uint16_t>(48+12*i),velocity,dm::stylePlayFixed});
        return style;
    };
    const auto style=makeStyle("Native Seed",96),alternate=makeStyle("Alternate",72);
    const project::Document external(style),second(alternate);
    auto segment=dm::newBlankSegment("Seed Segment");
    dm::setSegmentSettings(segment,{8*bar});
    dm::addTrack(segment,dm::TrackType::tempo,0xffffffffu);
    dm::setInitialTempo(segment,240);
    const auto track=dm::addTrack(segment,dm::TrackType::styles);
    dm::setStyleReference(segment,track,dm::stylePlayerSource(style),0);
    using PitchVelocity=std::pair<std::uint8_t,std::uint8_t>;
    const auto capture=[&](dm::StyleSeed seed,std::uint32_t launchSeed,
        const desktop::AppliedStyleSeeds* applied=nullptr,unsigned bars=8){
        dm::setStyleTrackSeed(segment,track,seed);
        const project::Document parent(segment);
        const std::array catalog{external.snapshot(),second.snapshot()};
        const auto material=desktop::prepareSegment(parent.snapshot(),catalog,{}, {1,launchSeed},
            nullptr,8000,false,false,{},true,{},applied);
        struct Capture final:engine::PerformanceMidiSink {
            std::array<PitchVelocity,36> notes{};
            std::size_t count=0;
            void message(engine::PerformanceMidiSource,std::uint64_t,music::MidiMessage midi,bool initial,std::size_t) noexcept override{
                if(initial||midi.status!=0x90||!midi.data2)return;
                if(count<notes.size())notes[count]={midi.data1,midi.data2};
                ++count;
            }
            void reset(engine::PerformanceMidiSource,std::uint64_t) noexcept override {}
            void clock(unsigned,std::uint64_t,engine::PerformanceMidiClock) noexcept override {}
            void endBlock(std::uint64_t) noexcept override {}
            void outputStopped() noexcept override {}
        } notes;
        auto renderer=std::make_unique<engine::Renderer>();
        renderer->setPlan(material.playback.compile(8000));
        std::vector<float> left(bars*8000),right(left.size());
        renderer->start();
        renderer->render(left.data(),right.data(),static_cast<int>(left.size()),{},nullptr,nullptr,{.performanceMidi=&notes});
        check(notes.count==bars*2,"Style Seed rendition changed the note count");
        return std::vector<PitchVelocity>(notes.notes.begin(),notes.notes.begin()+notes.count);
    };
    const auto expected=[](std::initializer_list<unsigned> rows,std::initializer_list<unsigned> alternateBars={}){
        std::vector<PitchVelocity> notes;
        unsigned barIndex=0;
        for(const auto row:rows){
            const auto velocity=std::ranges::find(alternateBars,barIndex++)!=alternateBars.end()?72:96;
            notes.insert(notes.end(),2,{static_cast<std::uint8_t>(36+12*row),static_cast<std::uint8_t>(velocity)});
        }
        return notes;
    };
    const auto original=expected({3,4,4,2,3,2,1,4});
    check(capture({true,1},1)==original&&capture({true,1},2)==original,"Native Seed 1 changed with the audition launch");
    check(capture({false,0},1)!=capture({false,0},2),"Unseeded Style did not use the audition launch seed");
    const desktop::AppliedStyleSeeds loaded;
    const auto tracks=dm::inspectSegment(segment).tracks;
    const auto info=std::ranges::find(tracks,track,&dm::TrackInfo::index);
    check(info!=tracks.end(),"Seed track was not present");
    const desktop::AppliedStyleSeeds applied{{info->position,info->groups}};
    const auto unseeded=capture({true,1},1,&loaded);
    check(unseeded==capture({false,1},1,&loaded)&&unseeded!=capture({true,1},2,&loaded)&&unseeded!=original,
        "A saved Seed fixed live auditions before the user applied it");
    check(capture({true,1},1,&applied)==original&&capture({true,1},2,&applied)==original,
        "An applied native Seed did not reproduce the same auditions");
    const auto maximum=expected({1,1,1,1,1,1,1,1});
    check(capture({true,UINT32_MAX},1,&applied)==maximum&&capture({true,UINT32_MAX},2,&applied)==maximum,
        "The native upper-bound Seed did not choose the first Variation");
    dm::setSegmentSettings(segment,{18*bar});
    check(capture({true,1},1,&applied,18)==expected({3,4,4,2,3,2,1,4,3,2,3,4,1,4,4,2,2,1}),
        "The long linear audition did not consume the native draw sequence");
    dm::setSegmentSettings(segment,{8*bar,0,bar,6*bar,2});
    check(capture({true,1},1,&applied,18)==expected({3,4,4,2,3,2,2,4,2,4,1,2,4,4,4,4,1,4}),
        "The fixed native Seed did not branch at each fold and resume at the tail");
    dm::setStyleReference(segment,track,dm::stylePlayerSource(alternate),3*bar);
    dm::setStyleReference(segment,track,dm::stylePlayerSource(style),6*bar);
    check(capture({true,777},2,&applied,18)==
          expected({1,3,1,3,4,1,2,1,1,4,3,3,3,1,3,3,4,4},{3,4,5,8,9,10,13,14,15}),
        "A Style switch interrupted the fixed native Seed or selected the wrong reference on a repeated pass");
}

void externalStyleVariationFunctions(){
    music::Harmony classification;
    classification.subChords.front().levels=8;
    check(music::variationChordFlags({0,0},classification,3)==0x01200001u&&
        music::variationChordFlags({},classification,0)==0,"Chord classification lost the default scale or level selection");
    classification.subChords.front().root=1;
    classification.subChords.front().chord=0x89000;
    check(music::variationChordFlags({0,music::majorScale<<12},classification,3)==0x01800080u,
        "Chord classification lost the chromatic position or upper-octave minor third");

    constexpr dm::StyleSettings timing{{1,4,4},120};
    auto style=dm::newStyle("Chord Functions");
    dm::changeStyleTiming(style,timing);
    const auto pattern=dm::addStylePattern(style,"Pattern",10);
    const auto view=dm::inspectStyle(style);
    auto settings=view.patterns.at(pattern).settings;
    settings.meter=timing.meter;settings.measures=2;
    dm::changeStylePattern(style,pattern,"Pattern",settings);
    const auto part=view.patterns.at(pattern).parts.front().part;
    dm::changeStylePart(style,part,{"Part",timing.meter,2,dm::stylePlayFixed});
    dm::setStylePartVariation(style,part,0,0x7fe00001u);
    dm::setStylePartVariation(style,part,1,0x7fe00010u);
    dm::insertStyleNote(style,part,{1,960,1,0,60,88,dm::stylePlayFixed});
    dm::insertStyleNote(style,part,{1,384,2,0,64,88,dm::stylePlayFixed});
    dm::insertStyleNote(style,part,{5,384,1,0,60,88,dm::stylePlayFixed});
    dm::insertStyleNote(style,part,{5,384,2,0,64,88,dm::stylePlayFixed});

    auto segment=dm::newBlankSegment("Reference");
    dm::setSegmentSettings(segment,{1536});
    dm::setMeterEvent(segment,0,0,{0,1,4,4});
    const auto chords=dm::addTrack(segment,dm::TrackType::chords);
    dm::setChordKey(segment,chords,{0,music::majorScale});
    dm::ChordEvent chord;
    chord.name="C";
    dm::setChordEvent(segment,chords,{},chord);
    chord.name="G";chord.time=768;chord.measure=1;
    chord.harmony.subChords.front().root=7;
    dm::setChordEvent(segment,chords,{},chord);
    dm::setStyleReference(segment,dm::addTrack(segment,dm::TrackType::styles),dm::stylePlayerSource(style),0);

    const project::Document source(style),parent(segment);
    const std::array catalog{source.snapshot()};
    const auto prepared=desktop::prepareSegment(parent.snapshot(),catalog);
    struct Capture final:engine::PerformanceMidiSink {
        using Note=std::tuple<std::uint64_t,std::uint8_t,std::uint8_t>;
        std::array<std::size_t,128> held{};
        std::array<Note,4> notes{};
        std::size_t count=0;
        void message(engine::PerformanceMidiSource,std::uint64_t frame,music::MidiMessage midi,bool initial,
            std::size_t id) noexcept override {
            if(initial)return;
            if(midi.status==0x90&&midi.data2)held[midi.data1]=id+1;
            else if(midi.status==0x80&&held[midi.data1]==id+1&&held[midi.data1])held[midi.data1]=0;
            else return;
            if(count<notes.size())notes[count]={frame,midi.status,midi.data1};
            ++count;
        }
        void reset(engine::PerformanceMidiSource,std::uint64_t) noexcept override {}
        void clock(unsigned,std::uint64_t,engine::PerformanceMidiClock) noexcept override {}
        void endBlock(std::uint64_t) noexcept override {}
        void outputStopped() noexcept override {}
    } capture;
    auto renderer=std::make_unique<engine::Renderer>();
    renderer->setPlan(prepared.playback.compile(8000));
    renderer->start();
    renderer->render(nullptr,nullptr,8000,{},nullptr,nullptr,{.performanceMidi=&capture});
    const std::array<Capture::Note,4> expected{{{1000,0x90,60},{5000,0x90,64},{6000,0x80,60},{7000,0x80,64}}};
    check(capture.count==expected.size()&&capture.notes==expected,
        "Style Track ignored a chord Function or lost a held note at the change");
}

void styleTrack(){
    nativeStyleSeedPlayback();
    externalStyleVariationFunctions();
    Folder folder;
    constexpr music::Tick bar=3072;
    auto style=dm::newStyle("Groove Source");
    const auto low=dm::addStylePattern(style,"Low",0);
    const auto fill=dm::addStylePattern(style,"Fill",0);
    auto settings=dm::inspectStyle(style).patterns[low].settings;
    settings.grooveHigh=50;
    dm::changeStylePattern(style,low,"Low",settings);
    settings.grooveLow=51;settings.grooveHigh=100;settings.embellishment=1;
    dm::changeStylePattern(style,fill,"Fill",settings);
    const auto patterns=dm::inspectStyle(style).patterns;
    dm::insertStyleNote(style,patterns[low].parts.front().part,{0,768,1,0,60,127,dm::stylePlayFixed});
    dm::insertStyleNote(style,patterns[fill].parts.front().part,{4,768,1,0,67,127,dm::stylePlayFixed});
    auto styleDocument=project::Document(std::move(style));styleDocument.save(folder.path/"Groove.stp");
    auto parent=project::Document(dm::newSegment("Groove Segment"));
    auto reference=dm::stylePlayerSource(styleDocument.root());reference.filename="Groove.stp";
    std::size_t styles=SIZE_MAX;
    parent.apply("Style Track",[&](auto& root){
        dm::setSegmentSettings(root,{bar*3});
        styles=dm::addTrack(root,dm::TrackType::styles,4);
        dm::setStyleReference(root,styles,reference,0);
        dm::writeCommands(root,std::vector<dm::CommandEvent>{{0,0,0,dm::StyleCommand::groove,25,0,2},
            {bar,1,0,dm::StyleCommand::fill,75,0,2}},4);
    });
    parent.save(folder.path/"Parent.sgp");
    const auto original=parent.bytes();
    auto legacySeed=parent.root();
    auto& seedTrack=legacySeed.find("LIST","trkl")->children.at(styles);
    auto& legacyList=seedTrack.find("LIST","sttr")->children;
    legacyList.push_back(formats::leaf("svrd",{1,0,0,0,1,0,0,0,65,1,0,0}));
    const auto legacy=dm::styleTrackSeed(legacySeed,styles);
    check(legacy.enabled&&legacy.value==321,"Previous Mac Style Track Seed no longer reads");
    dm::setStyleTrackSeed(legacySeed,styles,{true,0});
    const auto stored=seedTrack.find("psrd");
    check(stored&&stored->data==formats::Bytes({0,0,0,0,1,0,0,0}),"Zero Seed lacks native psrd data");
    const auto enabled=dm::styleTrackSeed(formats::Chunk::parse(legacySeed.encode()),styles);
    check(enabled.enabled&&enabled.value==0,"Native zero Seed didn't take precedence after reload");
    dm::setStyleTrackSeed(legacySeed,styles,{false,enabled.value});
    const auto disabled=dm::styleTrackSeed(formats::Chunk::parse(legacySeed.encode()),styles);
    check(!disabled.enabled&&disabled.value==0,"Disabling changed the stored Seed");
    parent.apply("Move Style",[&](auto& root){dm::moveStyleReference(root,styles,0,bar);});
    check(dm::inspectStyleReferences(parent.root()).front().time==bar,"Style reference did not move");
    rejects([&]{parent.apply("Duplicate Style",[&](auto& root){dm::setStyleReference(root,styles,reference,bar);});});
    parent.undo();check(parent.bytes()==original,"Undo changed Style reference data");
    parent.redo();parent.apply("Delete Style",[&](auto& root){dm::deleteStyleReference(root,styles,0);});
    check(dm::inspectStyleReferences(parent.root()).empty(),"Style reference did not delete");
    auto reopened=project::Document::load(parent.path());
    const auto prepared=desktop::prepareSegment(reopened.snapshot(),{});
    check(prepared.playback.styleTracks.size()==1&&prepared.playback.styleTracks.front().groups==4&&
        prepared.playback.styleTracks.front().bindings.front().patterns.size()==2&&
        prepared.externalFiles==std::vector<std::filesystem::path>{std::filesystem::weakly_canonical(styleDocument.path())},
        "Reloaded Style track lost its groups, Patterns, or external source");
    desktop::AudioExportRequest request{reopened.snapshot(),{},0,bar*3,8000,folder.path/"Style.wav"};
    check(desktop::exportAudio(request),"Native Style Track failed to render");
    const auto output=formats::Chunk::parse(formats::readFile(request.destination));
    const auto& pcm=output.find("data")->data;
    const auto silent=[&](auto begin,auto end){return std::all_of(pcm.begin()+begin*4,pcm.begin()+end*4,[](auto b){return b==0;});};
    check(pcm.size()==48000*4&&!silent(1,3999)&&silent(15999,20000)&&!silent(20001,23999)&&!silent(32001,35999),
        "Native Groove/Fill selection was lost during WAV export");
    request.begin=bar+384;request.end=bar*2+384;request.destination=folder.path/"Range.wav";
    check(desktop::exportAudio(request),"Native Style range export failed");
    const auto range=formats::Chunk::parse(formats::readFile(request.destination));
    const auto& slice=range.find("data")->data;
    check(std::equal(slice.begin(),slice.end(),pcm.begin()+18000*4,pcm.begin()+34000*4),"Range export changed the Pattern history");
    request.destination=styleDocument.path();
    rejects([&]{desktop::exportAudio(request);});
    check(formats::readFile(styleDocument.path())==styleDocument.bytes(),"Audio export could replace an external Style");

    auto withEmpty=reopened;
    withEmpty.apply("Insert empty Style",[&](auto& root){dm::insertStyleReference(root,styles,bar);});
    const auto refs=dm::inspectStyleReferences(formats::Chunk::parse(withEmpty.bytes()));
    check(refs.size()==2&&refs[1].time==bar&&!refs[1].source.assigned(),"Empty Style did not survive RIFF reload");
    request.source=withEmpty.snapshot();
    request.begin=0;request.end=bar*3;request.destination=folder.path/"WithEmpty.wav";
    check(desktop::exportAudio(request)&&formats::Chunk::parse(formats::readFile(request.destination)).find("data")->data==pcm,
        "An empty Style changed the preceding Style playback");

    auto generated=reopened;
    generated.apply("Generated Sequence", [&](auto& root){
        dm::insertNote(root,2,{0,768,0,60,127});
        dm::setStylePlayerRecipe(root,{dm::stylePlayerRuleVersion,{},reference,{},{}});
    });
    check(desktop::prepareSegment(generated.snapshot(),{}).playback.styleTracks.empty(),"StylePlayer's saved Sequence played its Style reference again");
}

void styleAssignment(){
    Folder folder;
    constexpr music::Tick bar=3072;
    auto style=project::Document(dm::newStyle("External Style"));
    style.apply("Pattern and Band",[](auto& root){
        dm::changeStyleSettings(root,"External Style",{{4,4,4},112});
        for(const auto name:{"First","Second"}){
            const auto pattern=dm::addStylePattern(root,name,0);
            const auto part=dm::inspectStyle(root).patterns[pattern].parts.front().part;
            dm::insertStyleNote(root,part,{static_cast<std::int32_t>(pattern*4),192,1,0,60,127,dm::stylePlayFixed});
        }
        auto& band=dm::bandAt(root,dm::addStyleBand(root,"Style Band"));
        dm::BandInstrument patch;patch.flags=0x63;patch.pan=0;patch.volume=127;
        dm::insertBandInstrument(band,patch);
    });
    style.save(folder.path/"Source.stp");
    auto source=dm::stylePlayerSource(style.root());source.filename="Source.stp";
    const auto styleBefore=style.bytes();
    auto segment=project::Document(dm::newBlankSegment("Assign"));
    std::size_t track=SIZE_MAX;
    segment.apply("Add Style Track",[&](auto& root){
        dm::setSegmentSettings(root,{bar*4});
        track=dm::addTrack(root,dm::TrackType::styles,4);
    });
    const auto blank=segment.bytes();
    std::size_t empty=0;
    segment.apply("Insert empty Style",[&](auto& root){empty=dm::insertStyleReference(root,track,0);});
    const auto placeholder=segment.bytes();
    segment.apply("Assign Style reference",[&](auto& root){
        dm::assignStyleReference(root,track,source,0,empty,112,dm::bandAt(style.root(),dm::BandAddress::styleBand(0)));
    });
    const auto assigned=segment.bytes();
    const auto ref=dm::inspectStyleReferences(segment.root()).front();
    const auto bandAddress=segment.segment().bands.front().address;
    const auto& band=dm::bandAt(segment.root(),bandAddress);
    check(ref.segmentBand==formats::readGuid(band.find("guid")->data,0)&&ref.segmentBand!=
        formats::readGuid(dm::bandAt(style.root(),dm::BandAddress::styleBand(0)).find("guid")->data,0)&&
        segment.segment().bands.size()==1&&segment.segment().bands.front().groups==4&&
        segment.segment().tempos.size()==1&&segment.segment().tempos.front().bpm==112,"Assign did not import independent Band and Tempo events");
    check(segment.undo()&&segment.bytes()==placeholder&&segment.undo()&&segment.bytes()==blank&&
        segment.redo()&&segment.bytes()==placeholder&&segment.redo()&&segment.bytes()==assigned,
        "Insertion and assignment lost their independent history");
    check(!segment.apply("Assign Style again",[&](auto& root){
        dm::assignStyleReference(root,track,source,0,0,87,dm::bandAt(style.root(),dm::BandAddress::styleBand(0)));
    }),"Reassigning a filled position overwrote a Segment Band or Tempo");
    segment.apply("Band and Seed",[&](auto& root){
        auto& copy=dm::bandAt(root,bandAddress);
        auto patch=dm::inspectBand(copy).instruments.front();patch.pan=127;
        dm::changeBandInstrument(copy,0,patch);
        dm::setStyleTrackSeed(root,track,{true,321});
    });
    check(style.bytes()==styleBefore,"Segment Band edit changed the Style");
    segment.save(folder.path/"Parent.sgp");
    const auto render=[&](const char* name,std::uint32_t value=321){
        const auto opened=project::Document::load(segment.path());
        const auto seed=dm::styleTrackSeed(opened.root(),track);
        check(seed.enabled&&seed.value==value,"Style Seed did not survive reload");
        desktop::AudioExportRequest request{opened.snapshot(),{},0,bar*4,8000,folder.path/name};
        check(desktop::exportAudio(request),"Seeded Style Track could not render");
        return formats::Chunk::parse(formats::readFile(request.destination)).find("data")->data;
    };
    const auto pcm=render("Before.wav");
    check(render("Repeated.wav")==pcm,"Reloaded fixed Seed changed the generated audio");
    check(std::any_of(pcm.begin(),pcm.end(),[](auto b){return b!=0;}),"Copied Band rendered silence");
    for(std::size_t i=0;i<pcm.size();i+=4)
        check(pcm[i]==0&&pcm[i+1]==0,"Style notes bypassed the right-panned Segment Band");
    segment.apply("Change Seed",[&](auto& root){dm::setStyleTrackSeed(root,track,{true,54321});});
    segment.save(segment.path());
    check(render("Other seed.wav",54321)!=pcm,"Changing the Seed did not change Pattern selection");
    check(segment.undo(),"Could not undo the Seed change");
    segment.save(segment.path());
    style.apply("Edit source notes",[](auto& root){
        const auto view=dm::inspectStyle(root);
        for(const auto& pattern:view.patterns){
            const auto part=pattern.parts.front().part;
            auto note=view.parts[part].notes.front();
            note.grid+=2;
            dm::changeStyleNote(root,part,0,note);
        }
    });
    style.save(style.path());
    check(render("After.wav")!=pcm&&formats::readFile(segment.path())==segment.bytes(),
        "Saved Style edits did not propagate through the unchanged Segment reference");
}

void repeatedStyle(){
    Folder folder;
    constexpr music::Tick bar=3072;
    constexpr std::size_t barFrames=16000;
    auto dls=dm::newDls("Style Band signals");
    for(const float value:{.25f,-.5f}){
        const auto wave=dm::appendDlsWave(dls,dm::newPcmWave("Signal",8000,std::vector<float>(128,value)));
        dm::Region region;region.loopLength=128;dm::setDlsWaveSample(dls,wave,region);
        const auto instrument=dm::appendDlsInstrument(dls,0,static_cast<unsigned>(wave),"Signal",wave);
        dm::setDlsEnvelope(dls,instrument,{}, {0,0,1,0});
    }
    const project::Document collection(dls);
    auto style=dm::newStyle("Looping Style");
    dm::addStylePattern(style,"One Pattern",0);
    auto part=dm::inspectStyle(style).patterns.front().parts.front();
    part.variationMode=static_cast<std::uint8_t>(music::VariationMode::randomRow);
    dm::changeStylePartRef(style,0,0,part);
    dm::insertStyleNote(style,part.part,{0,576,7,0,60,127,dm::stylePlayFixed});
    for(std::uint32_t i=0;i<3;++i)
        dm::insertStyleNote(style,part.part,{static_cast<int>(6+2*i),192,1u<<i,0,60,127,dm::stylePlayFixed});
    auto& initial=dm::bandAt(style,dm::addStyleBand(style,"Left signal"));
    dm::BandInstrument patch;patch.flags=0x63;patch.pan=0;patch.volume=127;
    dm::insertBandInstrument(initial,patch);
    dm::assignBandCollection(initial,0,dls,0);
    const project::Document source(style);
    auto parent=dm::newBlankSegment("Repeated Style");
    dm::setSegmentSettings(parent,{3*bar,0,0,bar,2});
    const auto track=dm::addTrack(parent,dm::TrackType::styles);
    dm::assignStyleReference(parent,track,dm::stylePlayerSource(style),0,{},120,initial);
    dm::setStyleTrackSeed(parent,track,{true,321});
    const auto firstBand=dm::inspectBands(parent).front().address;
    auto later=dm::newBand("Right signal",false);
    patch.pan=127;dm::insertBandInstrument(later,patch);dm::assignBandCollection(later,0,dls,1);
    dm::setBandEvent(parent,firstBand.track,{},384,384,later);
    project::Document document(parent);
    document.save(folder.path/"Repeated.sgp");
    const auto loaded=project::Document::load(document.path());
    const std::vector catalog{source.snapshot(),collection.snapshot()};
    const auto prepared=desktop::prepareSegment(loaded.snapshot(),catalog);
    check(prepared.playback.styleTracks.size()==1,"Reload lost the Style Track");
    auto renderer=std::make_unique<engine::Renderer>();
    renderer->setPlan(prepared.playback.compile(8000));
    const auto render=[&]{
        std::vector<float> left(5*barFrames),right(5*barFrames);
        renderer->start();
        renderer->render(left.data(),right.data(),static_cast<int>(left.size()));
        return std::pair(std::move(left),std::move(right));
    };
    const auto [left,right]=render();
    check(render()==std::pair(left,right),"Restart changed the seeded Style Variation history");
    const auto inspectOrder=[&](std::size_t first,std::size_t count){
        std::vector<std::size_t> result;
        for(auto barIndex=first;barIndex<first+count;++barIndex){
            const auto start=barIndex*barFrames;
            std::size_t selected=SIZE_MAX;
            for(std::size_t i=0;i<3;++i){
                const auto at=start+6000+2000*i;
                if(right[at]<0){
                    check(selected==SIZE_MAX&&std::abs(left[at])<1e-7f,"Multiple variations or a left-panned later Band sounded");
                    selected=i;
                }
            }
            check(selected!=SIZE_MAX,"A Pattern occurrence did not choose a Variation");
            result.push_back(selected);
        }
        return result;
    };
    const auto order=inspectOrder(0,5);
    check(order[0]!=order[1]&&order[1]!=order[2]&&order[0]!=order[2],"Random Row restarted on the Segment loop");
    for(std::size_t barIndex=0;barIndex<3;++barIndex){
        const auto at=barIndex*barFrames;
        check(left[at]>0&&right[at]==0&&std::abs(left[at+2000])<1e-7f&&right[at+2000]>0&&right[at+3000]==0,
            "Loop failed to restore the first Band, or a held note lost its sample at the Band change");
    }
    check(std::abs(left[3*barFrames])<1e-7f&&right[3*barFrames]<0,"Next phrase did not inherit the current Band");
    const auto exportPcm=[&](music::Tick begin,music::Tick end,const char* name){
        desktop::AudioExportRequest request{loaded.snapshot(),catalog,begin,end,8000,folder.path/name};
        check(desktop::exportAudio(request),"Could not export repeated Style");
        return formats::Chunk::parse(formats::readFile(request.destination)).find("data")->data;
    };
    const auto pcm=exportPcm(0,3*bar,"Full.wav");
    const auto range=exportPcm(bar+384,2*bar+384,"Range.wav");
    check(range==formats::Bytes(pcm.begin()+18000*4,pcm.begin()+34000*4),"Range lost Style Band or Variation history");
    document.apply("Disable Style",[&](auto& root){dm::setTrackFlag(root,track,dm::trackPlayEnabled,false);});
    check(desktop::prepareSegment(document.snapshot(),catalog).playback.styleTracks.empty(),"Style Flags did not disable the Track");
}

void segmentComposition(){
    Folder folder;
    constexpr music::Tick bar=3072;
    auto graph=dm::newChordMap("Chordmap1");
    const auto c=dm::addChordMapNode(graph,0),f=dm::addChordMapNode(graph,5),g=dm::addChordMapNode(graph,7);
    dm::setChordMapConnection(graph,c,{}, {0,100,4,4,g});
    dm::addChordMapCadence(graph,dm::addChordMapSignpost(graph,g,0x20),f);
    project::Document map(graph);
    map.save(folder.path/"Chordmap1.cdp");
    auto mapSource=dm::stylePlayerSource(map.root());
    mapSource.filename="Chordmap1.cdp";

    auto style=dm::newStyle("Relative Pattern");
    dm::addStylePattern(style,"Root",0);
    const auto note=dm::StyleNote{0,192,1,0,0x5000,127,10};
    dm::insertStyleNote(style,0,note);
    project::Document external(style);
    external.save(folder.path/"Relative.stp");
    auto styleSource=dm::stylePlayerSource(external.root());styleSource.filename="Relative.stp";

    auto root=dm::newBlankSegment("Harmony");
    dm::setSegmentSettings(root,{bar*2});
    const auto references=dm::addTrack(root,dm::TrackType::chordMaps);
    const auto signs=dm::addTrack(root,dm::TrackType::signposts);
    const auto chords=dm::addTrack(root,dm::TrackType::chords);
    const auto other=dm::addTrack(root,dm::TrackType::chords,2);
    dm::ChordEvent old;old.name="DbM";old.time=bar+768;old.harmony.subChords.front().root=1;
    dm::setChordEvent(root,chords,{},old);
    dm::setChordEvent(root,other,{},old);
    dm::setSignpost(root,signs,{}, {bar+768,0x20|dm::signpostCadence});
    project::Document empty(root);
    empty.save(folder.path/"Harmony.sgp");
    empty.apply("Insert Reference",[&](auto& target){
        const auto index=dm::insertChordMapReference(target,references);
        check(index==0,"First ChordMap cell has the wrong ordinal");
        auto& track=target.find("LIST","trkl")->children.at(references);
        auto* cell=track.find("LIST","pftr")->find("LIST","pfrf");
        check(cell->children.size()==1&&cell->children.front().id=="stmp","Empty Chordmap cell is not a native placeholder");
        cell->children.push_back(formats::leaf("KEEP",{9,8,7}));
        cell->children.back().padding=0x6c;
    });
    const auto emptyBytes=empty.bytes();
    const auto placeholder=dm::inspectStyleReferences(formats::Chunk::parse(emptyBytes),dm::Kind::chordMap).front();
    check(!placeholder.source.assigned()&&placeholder.time==0,"Native empty ChordMap was rejected");
    check(!desktop::segmentCompositionMap(empty.snapshot(),{},signs),"A blank ChordMap enabled composition");
    empty.apply("Assign Chordmap",[&](auto& target){dm::setChordMapReference(target,references,0,mapSource);});
    const auto assigned=empty.bytes();
    check(empty.undo()&&empty.bytes()==emptyBytes&&empty.redo()&&empty.bytes()==assigned,"Assign did not restore Empty on Undo");
    check(!empty.apply("Reassign Chordmap",[&](auto& target){dm::setChordMapReference(target,references,0,mapSource);}),
        "Re-selecting the ChordMap changed history");
    rejects([&]{desktop::composeSegmentChords(empty,{},signs,0);});
    check(empty.bytes()==assigned&&empty.undoLabel()=="Assign Chordmap","Missing Pattern changed a Chord or its history");
    for(const auto isExternal:{false,true}){
        auto document=empty;
        document.apply("Add musical source",[&](auto& target){
            if(isExternal)dm::addStyleReference(target,dm::Kind::style,styleSource);
            else{
                const auto pattern=dm::addTrack(target,dm::TrackType::patterns);
                dm::insertStyleNote(dm::patternTrackAt(target,pattern),0,note);
            }
        });
        check(desktop::segmentCompositionMap(document.snapshot(),{},signs)->name=="Chordmap1","Composition did not resolve the assigned Chordmap");
        check(!desktop::recomposeSegment(document.snapshot(),document.segment(),{},desktop::RecomposeWhen::play,52),
            "A Signpost Track recomposed without the Play flag");
        document.apply("Set Recompose on Loop",[&](auto& target){
            dm::setTrackFlag(target,signs,dm::signpostRecomposeOnLoop,true);
        });
        check(!desktop::recomposeSegment(document.snapshot(),document.segment(),{},desktop::RecomposeWhen::play,52),
            "Recompose on Loop applied at playback start");
        check(!desktop::recomposeSegment(document.snapshot(),document.segment(),{},desktop::RecomposeWhen::loop,52),
            "Recompose on Loop armed a Segment without repeats");
        document.apply("Set Recompose on Play",[&](auto& target){
            dm::setTrackFlag(target,signs,dm::signpostRecomposeOnLoop,false);
            dm::setTrackFlag(target,signs,dm::signpostRecomposeOnPlay,true);
        });
        const auto before=document.bytes();
        const auto staged=desktop::recomposeSegment(document.snapshot(),document.segment(),{},desktop::RecomposeWhen::play,52);
        check(staged&&staged->path()==document.path()&&document.bytes()==before,
            "Playback preparation lost the Segment reference base or published before playback");
        const auto exportBar=[&](const project::DocumentSnapshot& source,const char* name){
            desktop::AudioExportRequest request{source,{},bar,bar+192,8000,folder.path/name};
            check(desktop::exportAudio(request),"Composed Segment did not export");
            return formats::readFile(request.destination);
        };
        const auto beforePcm=exportBar(document.snapshot(),"Before.wav");
        check(desktop::composeSegmentChords(document,{},signs,52),"Composition did not update its Chord Track");
        const auto after=document.bytes();
        check(staged->root().encode()==after,"Playback preparation differed from the manual composition of the same track");
        check(document.undo()&&document.bytes()==before&&document.redo()&&document.bytes()==after,
            "Composition did not round-trip in one Undo / Redo");
        const auto& view=document.segment();
        check(view.chords[1].events[0].name=="DbM"&&view.chords[1].events[0].time==bar+768&&
            view.chords[0].events.back().time==bar&&view.chords[0].events.back().harmony.subChords.front().root==7,
            "Generated harmony replaced another group or missed Group F");
        const auto harmony=dm::segmentHarmony(view,0);
        check(music::musicValuePitch(0x5000,10,0,harmony.key,harmony.at(bar-768))==65&&
            music::musicValuePitch(0x5000,10,0,harmony.key,harmony.at(bar))==67,"Cadence and anchor did not reach playback harmony");
        const auto output=exportBar(document.snapshot(),"After.wav");
        check(output!=beforePcm&&exportBar(*staged,"Staged.wav")==output,
            "Prepared playback did not render the generated harmony");
        document.save(folder.path/(isExternal?"External.sgp":"Embedded.sgp"));
        document=project::Document::load(document.path());
        check(exportBar(document.snapshot(),"Reopened.wav")==output,"Reload lost the composed harmony");
        const auto* retained=document.root().find("LIST","trkl")->children.at(references).find("LIST","pftr")->find("LIST","pfrf")->find("KEEP");
        check(retained&&retained->padding==0x6c&&retained->data==formats::Bytes({9,8,7}),"Composition altered the reference extension");
    }

    const auto d=dm::addChordMapNode(graph,2);
    dm::setChordMapConnection(graph,c,0,{0,100,1,3,d});
    dm::setChordMapConnection(graph,d,{}, {0,100,1,3,g});
    dm::addChordMapSignpost(graph,c,0x100);
    project::Document(graph).save(map.path());
    auto document=empty;
    document.apply("Set up Activity comparison",[&](auto& target){
        const auto pattern=dm::addTrack(target,dm::TrackType::patterns);
        dm::insertStyleNote(dm::patternTrackAt(target,pattern),0,note);
        dm::setSignpost(target,signs,{}, {0,0x100});
    });
    for(const auto [activity,tick]:{std::pair{dm::SignpostActivity::high,music::Tick{768}},
                                    std::pair{dm::SignpostActivity::mediumHigh,music::Tick{1536}}}){
        document.apply("Signpost Activity Level",[&](auto& target){dm::setSignpostActivity(target,signs,activity);});
        document.save(folder.path/"Activity.sgp");
        document=project::Document::load(document.path());
        check(desktop::composeSegmentChords(document,{},signs,52),"Saved Activity did not compose");
        const auto& events=document.segment().chords.front().events;
        check(std::any_of(events.begin(),events.end(),[&](const auto& event){
            return event.time==tick&&event.harmony.subChords.front().root==2;
        }),"Compose Chords ignored the Signpost Track's saved Activity Level");
    }
}

void embeddedPatternTrack(){
    Folder folder;
    constexpr music::Tick bar=3072;
    auto dls=dm::newDls("Pattern Signals");
    for(const float amplitude:{.25f,-.5f}){
        const auto wave=dm::appendDlsWave(dls,dm::newPcmWave("Pulse",8000,std::vector<float>(64,amplitude)));
        dm::Region region;region.loopLength=64;dm::setDlsWaveSample(dls,wave,region);
        const auto instrument=dm::appendDlsInstrument(dls,0,static_cast<std::uint32_t>(wave),"Signal",wave);
        dm::setDlsEnvelope(dls,instrument,{}, {0,0,1,0});
    }
    const project::Document collection(dls);
    auto root=dm::newBlankSegment("Embedded");
    dm::setSegmentSettings(root,{bar*2});
    const auto track=dm::addTrack(root,dm::TrackType::patterns,4);
    const auto bandTrack=dm::addTrack(root,dm::TrackType::bands,4);
    auto band=dm::newBand("Left",false);
    dm::BandInstrument patch;patch.pchannel=3;patch.pan=0;patch.volume=127;patch.flags=0x63;
    dm::insertBandInstrument(band,patch);
    dm::assignBandCollection(band,0,dls,0);
    dm::setBandEvent(root,bandTrack,0,0,0,band);
    patch.pan=127;
    dm::changeBandInstrument(band,0,patch);
    dm::assignBandCollection(band,0,dls,1);
    dm::setBandEvent(root,bandTrack,{},bar,bar,band);
    auto& data=dm::patternTrackAt(root,track);
    auto* pattern=data.find("LIST","pttn");
    check(pattern&&pattern->find("LIST","part")&&!data.find("LIST","part"),"Pattern Track part has the wrong owner");
    pattern->children.push_back(formats::leaf("mark",{3,2,1}));
    pattern->children.back().padding=0x9f;
    const auto opaque=pattern->children.back().encode();
    project::Document document(root);
    const auto initial=document.bytes();
    document.apply("Edit embedded Pattern",[&](auto& owner){
        auto& payload=dm::patternTrackAt(owner,track);
        const auto style=dm::inspectStyle(payload);
        auto ref=style.patterns.front().parts.front();ref.pchannel=3;
        dm::changeStylePartRef(payload,0,0,ref);
        dm::changeStylePattern(payload,0,"Native Phrase",style.patterns.front().settings);
        dm::insertStyleNote(payload,ref.part,{1,192,1,0,60,127,dm::stylePlayFixed});
        dm::insertStyleNote(payload,ref.part,{1,192,2,0,64,127,dm::stylePlayFixed});
    });
    const auto edited=document.bytes();
    check(document.undo()&&document.bytes()==initial&&document.redo()&&document.bytes()==edited,"Embedded edit lost exact Undo / Redo");
    document.save(folder.path/"Embedded.sgp");
    auto restored=project::Document::load(document.path());
    const auto& saved=dm::patternTrackAt(restored.root(),track);
    check(saved.find("LIST","pttn")->find("mark")->encode()==opaque,"Pattern edit changed opaque bytes");
    const std::vector assets{collection.snapshot()};
    const auto prepared=desktop::prepareSegment(restored.snapshot(),desktop::PlaybackCatalog(assets));
    const auto& notes=prepared.playback.notes;
    check(notes.size()==2&&notes[0].time==192&&notes[0].groups==4&&notes[0].channel==3&&notes[0].pitch==60&&
        notes[1].time==bar+192&&notes[1].pitch==64,"Embedded repetitions lost their groups, positions or Variation sequence");
    desktop::AudioExportRequest request{restored.snapshot(),assets,0,bar*2,8000,folder.path/"Embedded.wav"};
    check(desktop::exportAudio(request),"Embedded Pattern Track failed to export");
    const auto wave=formats::Chunk::parse(formats::readFile(request.destination));
    const auto& pcm=wave.find("data")->data;
    const auto sample=[&](std::size_t frame,std::size_t channel){return formats::readSigned16(pcm,4*frame+2*channel);};
    check(sample(999,0)==0&&sample(1000,0)>0&&sample(1000,1)==0&&sample(16999,1)==0&&
        sample(17000,0)==0&&sample(17000,1)<0,"Pattern playback did not follow the Segment's changing Band");
    restored.apply("Disable Play",[&](auto& owner){dm::setTrackFlag(owner,track,dm::trackPlayEnabled,false);});
    check(dm::trackFlags(restored.root(),track)==0x28&&
        desktop::prepareSegment(restored.snapshot(),desktop::PlaybackCatalog(assets)).playback.notes.empty(),"Disabled Pattern Track still played");
    check(restored.undo()&&restored.bytes()==edited,"Undo of Track Flags changed the native payload");

    const auto audition=[&](std::uint32_t mask){
        auto display=restored;
        display.apply("Display Pattern Variation",[&](auto& owner){
            dm::setEmbeddedPatternDisplayVariations(dm::patternTrackAt(owner,track),0,mask);
        });
        const auto snapshot=display.snapshot();
        const auto regular=desktop::prepareSegment(snapshot,assets);
        check(regular.patternVariations.empty()&&regular.playback.notes.size()==2&&
            regular.playback.notes[0].pitch==60&&regular.playback.notes[1].pitch==64,
            "Pattern display selection changed ordinary playback");
        auto preview=desktop::prepareSegment(snapshot,assets,{}, {},nullptr,0,false,true);
        const auto& points=preview.patternVariations.at(track);
        check(points.size()==1&&points.front().time==0&&points.front().masks==std::vector{mask},
            "Pattern audition lost the active Variation across repetitions");
        return preview.playback.notes;
    };
    const auto second=audition(2);
    check(second.size()==2&&second[0].pitch==64&&second[1].pitch==64,
        "Pattern audition ignored the single displayed Variation");
    check(audition(4).empty(),"An empty Pattern Variation audition scheduled notes");

    const auto orderedAudition=[&](std::uint32_t mask,bool reset,desktop::PatternAuditionContext context={}){
        auto display=restored;
        display.apply("Audition ordered Pattern",[&](auto& owner){
            auto& payload=dm::patternTrackAt(owner,track);
            auto ref=dm::inspectStyle(payload).patterns.front().parts.front();
            ref.variationLock=0;
            ref.variationMode=static_cast<std::uint8_t>(music::VariationMode::sequential);
            dm::changeStylePartRef(payload,0,0,ref);
            dm::setStyleVariationReset(payload,0,reset);
            dm::setEmbeddedPatternDisplayVariations(payload,0,mask);
        });
        return desktop::prepareSegment(display.snapshot(),assets,{}, {},nullptr,0,false,true,context);
    };
    const auto onlyFirst=orderedAudition(1,false);
    const desktop::PatternAuditionContext afterFirst{&onlyFirst.patternAuditionHistory};
    const auto checkAudition=[&](const desktop::PreparedSegment& take,std::uint32_t choice,int pitch){
        const auto& points=take.patternVariations.at(track);
        check(points.size()==1&&points.front().time==0&&points.front().masks==std::vector{choice}&&
              take.playback.notes.size()==2&&take.playback.notes[0].pitch==pitch&&take.playback.notes[1].pitch==pitch,
              "Ordered Pattern audition changed selection between repetitions");
    };
    checkAudition(orderedAudition(3,false,afterFirst),1,60);
    checkAudition(orderedAudition(3,true,afterFirst),2,64);
    checkAudition(orderedAudition(3,true,{afterFirst.previous,true}),1,60);
    checkAudition(orderedAudition(3,false),2,64);

    const auto switchAudition=[&](bool needsChord,bool changesChord,std::uint32_t mask){
        auto segment=restored;
        segment.apply("Author Variation switch",[&](auto& owner){
            const auto chords=dm::addTrack(owner,dm::TrackType::chords,4);
            dm::ChordEvent chord;
            dm::setChordEvent(owner,chords,{},chord);
            chord.time=1536;
            if(changesChord)chord.harmony.subChords.front().root=1;
            dm::setChordEvent(owner,chords,{},chord);
            auto& payload=dm::patternTrackAt(owner,track);
            auto ref=dm::inspectStyle(payload).patterns.front().parts.front();
            ref.variationLock=0;
            ref.variationMode=static_cast<std::uint8_t>(music::VariationMode::sequential);
            dm::changeStylePartRef(payload,0,0,ref);
            dm::setEmbeddedPatternDisplayVariations(payload,0,mask);
            dm::insertStyleNote(payload,ref.part,{8,192,1,0,72,127,dm::stylePlayFixed});
            dm::StyleCurve curve;
            curve.curve.time=1536;
            curve.curve.duration=192;
            curve.curve.controller={4,1,0};
            curve.curve.start=114;
            curve.curve.end=19;
            curve.variations=1;
            dm::insertStyleCurve(payload,ref.part,curve);
            dm::setStyleSwitchPoint(payload,ref.part,{8,1,2,0,needsChord?2u:0u});
        });
        return desktop::prepareSegment(segment.snapshot(),assets,{}, {},nullptr,0,false,true);
    };
    for(const auto& silentSwitch:{switchAudition(true,false,3),switchAudition(false,false,2)}){
        checkAudition(silentSwitch,2,64);
        check(silentSwitch.playback.curves.empty(),"A blocked switch scheduled the incoming Variation's curve");
    }
    for(const auto& take:{switchAudition(false,false,3),switchAudition(true,true,3)}){
        const auto& points=take.patternVariations.at(track);
        const auto& played=take.playback.notes;
        const auto& curves=take.playback.curves;
        check(points.size()==2&&points[0].time==0&&points[0].masks==std::vector{2u}&&
            points[1].time==1536&&points[1].masks==std::vector{1u},
            "The active Variation did not change at the switch or reset at the next repetition");
        check(played.size()==4&&played[0].time==192&&played[0].pitch==64&&played[1].time==1536&&played[1].pitch==72&&
            played[2].time==bar+192&&played[2].pitch==60&&played[3].time==bar+1536&&played[3].pitch==72&&
            curves.size()==2&&curves[0].time==1536&&curves[1].time==bar+1536&&curves[0].start==114&&curves[0].end==19,
            "Notes and curves did not follow the same Variation switch");
    }

    auto condition=dm::newBlankSegment("Chord-conditioned Pattern");
    dm::setSegmentSettings(condition,{4608});
    dm::setMeterEvent(condition,0,0,{0,1,4,4});
    const auto chordLane=dm::addTrack(condition,dm::TrackType::chords);
    dm::ChordEvent event;
    dm::setChordEvent(condition,chordLane,{},event);
    event.time=1536;event.measure=2;event.harmony.subChords.front().root=7;
    dm::setChordEvent(condition,chordLane,{},event);
    const auto patternLane=dm::addTrack(condition,dm::TrackType::patterns);
    auto& patternData=dm::patternTrackAt(condition,patternLane);
    patternData=dm::newPatternTrack({{1,4,4},100});
    dm::changeStylePattern(patternData,0,"Choices",{{1,4,4},6,0,100,0});
    dm::changeStylePart(patternData,0,{"Choices",{1,4,4},6,dm::stylePlayFixed});
    for(unsigned i=0;i<4;++i){
        constexpr std::array functions{1u,16u,128u,8u};
        dm::setStylePartVariation(patternData,0,i,0x7fe00000u|functions[i]);
        for(const int grid:{2,10,18})
            dm::insertStyleNote(patternData,0,{grid,280,1u<<i,0,static_cast<std::uint16_t>(60+4*i),88,0});
    }
    const auto conditioned=[&](std::uint32_t mask,bool marker){
        auto working=condition;
        auto& pattern=dm::patternTrackAt(working,patternLane);
        dm::setEmbeddedPatternDisplayVariations(pattern,0,mask);
        if(marker)dm::setStyleSwitchPoint(pattern,0,{8,15,15,0,0});
        const project::Document source(std::move(working));
        return desktop::prepareSegment(source.snapshot(),{}, {}, {},nullptr,0,false,true);
    };
    for(const auto& take:{conditioned(15,false),conditioned(0,false),conditioned(15,true)}){
        const auto& points=take.patternVariations.at(patternLane);
        const auto& notes=take.playback.notes;
        check(points.size()==2&&points[0].time==0&&points[0].masks==std::vector{1u}&&
            points[1].time==1536&&points[1].masks==std::vector{2u}&&notes.size()==3&&
            notes[0].pitch==60&&notes[1].pitch==64&&notes[2].pitch==64,
            "A Chord change failed to switch the audition at the boundary");
    }
    const auto forced=conditioned(8,true);
    const auto& forcedNotes=forced.playback.notes;
    check(forced.patternVariations.at(patternLane).size()==1&&forcedNotes.size()==3&&
        std::ranges::all_of(forcedNotes,[](const auto& note){return note.pitch==72;}),
        "A chord or marker overrode an explicitly soloed Variation");

    auto order=condition;
    event.time=0;event.measure=0;
    dm::setChordEvent(order,chordLane,0,event);
    auto& orderData=dm::patternTrackAt(order,patternLane);
    dm::setStylePartVariation(orderData,0,1,0x7fe00001u);
    dm::setStylePartVariation(orderData,0,3,0x7fe00018u);
    dm::setEmbeddedPatternDisplayVariations(orderData,0,15);
    dm::setStyleVariationReset(orderData,0,false);
    auto ref=dm::inspectStyle(orderData).patterns.front().parts.front();
    ref.variationMode=static_cast<std::uint8_t>(music::VariationMode::sequential);
    dm::changeStylePartRef(orderData,0,0,ref);
    const auto orderedTake=[&](desktop::PatternAuditionContext context){
        const project::Document source(order);
        return desktop::prepareSegment(source.snapshot(),{}, {}, {},nullptr,0,false,true,context);
    };
    const auto choice=[&](const auto& take){return take.patternVariations.at(patternLane).front().masks.front();};
    const auto originalOrder=orderedTake({});
    check(choice(originalOrder)==2&&choice(orderedTake({&originalOrder.patternAuditionHistory}))==8,
        "The repeated all-displayed audition did not advance to the matching compound Function");
    dm::setStyleVariationReset(orderData,0,true);
    check(choice(orderedTake({&originalOrder.patternAuditionHistory}))==2,
        "Reset retained the ordered audition's previous selection");
    for(bool reset:{false,true}){
        dm::setStyleVariationReset(orderData,0,reset);
        const auto cold=orderedTake({.partFocused=false});
        check(choice(cold)==8&&cold.patternAuditionHistory.empty()&&
              choice(orderedTake({&cold.patternAuditionHistory}))==2,
              "An untouched conditioned Part did not retain the compatible performance order until editing");
    }
    ref.variationMode=static_cast<std::uint8_t>(music::VariationMode::random);
    dm::changeStylePartRef(orderData,0,0,ref);
    std::uint32_t seen=0;
    for(std::uint32_t seed=0;seed<32;++seed){
        seen|=choice(orderedTake({nullptr,false,seed}));
        check(choice(orderedTake({.seed=seed,.partFocused=false}))==8,
              "An untouched random Part selected a row that did not match the chord");
    }
    check(seen==15,"Random foreground auditions did not use all displayed, populated Variations");

    auto modes=condition;
    dm::setSegmentSettings(modes,{2304});
    auto& modeData=dm::patternTrackAt(modes,patternLane);
    modeData=dm::newPatternTrack({{1,4,4},100});
    dm::changeStylePattern(modeData,0,"Pattern",{{1,4,4},1,0,100,0});
    dm::changeStylePart(modeData,0,{"Part A",{1,4,4},1,dm::stylePlayFixed});
    auto modeRef=dm::inspectStyle(modeData).patterns.front().parts.front();
    for(unsigned i=0;i<32;++i){
        dm::setStylePartVariation(modeData,0,i,i<4?0x7fffffffu:0);
        if(i<4)dm::insertStyleNote(modeData,0,{1,192,1u<<i,0,static_cast<std::uint16_t>(60+4*i),88,0});
    }
    dm::setEmbeddedPatternDisplayVariations(modeData,0,15);
    const auto modeTake=[&](desktop::PatternAuditionContext context){
        const project::Document source(modes);
        auto take=desktop::prepareSegment(source.snapshot(),{}, {}, {},nullptr,0,false,true,context);
        const auto& notes=take.playback.notes;
        const auto active=choice(take);
        check(std::has_single_bit(active)&&notes.size()==3&&notes[0].time==192&&notes[1].time==960&&notes[2].time==1728&&
              std::ranges::all_of(notes,[&](const auto& note){return note.pitch==60+4*std::countr_zero(active);}),
              "Repeated Pattern bars must retain the audition row until a new take or Segment loop");
        return take;
    };
    for(auto mode:{music::VariationMode::randomStart,music::VariationMode::noRepeat,music::VariationMode::randomRow}){
        modeRef.variationMode=static_cast<std::uint8_t>(mode);
        dm::changeStylePartRef(modeData,0,0,modeRef);
        dm::setStyleVariationReset(modeData,0,false);
        auto take=modeTake({nullptr,false,5});
        const auto first=choice(take);
        auto active=first;
        auto used=active;
        for(unsigned i=1;i<4;++i){
            auto next=modeTake({&take.patternAuditionHistory,false,5});
            const auto selected=choice(next);
            if(mode==music::VariationMode::randomStart)check(selected==(active==8?1:active*2),"Order from random did not advance between takes");
            if(mode==music::VariationMode::noRepeat)check(selected!=active,"No repeats did not retain the preceding take");
            if(mode==music::VariationMode::randomRow)check(!(selected&used),"Shuffle repeated a row before exhausting the displayed rows");
            active=selected;
            used|=active;
            take=std::move(next);
        }
        check(choice(modeTake({&take.patternAuditionHistory,true,7}))==active,"A continuing audition advanced the selection");
        dm::setStyleVariationReset(modeData,0,true);
        check(choice(modeTake({&take.patternAuditionHistory,false,5}))==first,"Reset did not start a fresh variation cycle");
    }

    dm::setSegmentLoop(modes,{0,768,0,0,5,false});
    auto& loopData=dm::patternTrackAt(modes,patternLane);
    for(unsigned i=0;i<4;++i){
        music::Curve curve;
        curve.time=384;curve.duration=192;curve.start=curve.end=32+8*i;
        curve.controller={4,11,0};curve.shape=1;
        dm::insertStyleCurve(loopData,0,{curve,1u<<i});
    }
    struct LoopCapture final:engine::PerformanceMidiSink {
        std::array<unsigned,8> notes{},expression{};
        std::array<std::uint64_t,8> onset{};
        std::size_t noteCount=0,curveCount=0;
        void message(engine::PerformanceMidiSource,std::uint64_t frame,music::MidiMessage midi,bool initial,std::size_t) noexcept override {
            if(initial)return;
            if(midi.status==0x90&&midi.data2){
                if(noteCount<notes.size()){notes[noteCount]=midi.data1;onset[noteCount]=frame;}
                ++noteCount;
            }
            if(midi.status==0xb0&&midi.data1==11&&midi.data2>=32&&midi.data2<=56){
                if(curveCount<expression.size())expression[curveCount]=midi.data2;
                ++curveCount;
            }
        }
        void reset(engine::PerformanceMidiSource,std::uint64_t) noexcept override {}
        void clock(unsigned,std::uint64_t,engine::PerformanceMidiClock) noexcept override {}
        void endBlock(std::uint64_t) noexcept override {}
        void outputStopped() noexcept override {}
    };
    for(auto mode:{music::VariationMode::randomStart,music::VariationMode::noRepeat,music::VariationMode::randomRow}){
        modeRef.variationMode=static_cast<std::uint8_t>(mode);
        dm::changeStylePartRef(loopData,0,0,modeRef);
        for(bool reset:{false,true}){
            dm::setStyleVariationReset(loopData,0,reset);
            const project::Document source(modes);
            const auto take=desktop::prepareSegment(source.snapshot(),{}, {}, {},nullptr,0,false,true,{nullptr,false,35});
            const auto& schedule=take.patternLoopDisplays.at(patternLane).front();
            auto plan=take.playback.compile(8000);
            const auto bar=static_cast<std::uint64_t>(plan.loopEnd);
            const auto start=static_cast<std::uint64_t>(plan.tempo.sample(192,8000));
            std::vector<float> left(plan.length+5*bar+64),right(left.size());
            auto renderer=std::make_unique<engine::Renderer>();
            renderer->setPlan(std::move(plan));renderer->start();
            LoopCapture capture;
            renderer->render(left.data(),right.data(),static_cast<int>(left.size()),{},nullptr,nullptr,{.performanceMidi=&capture});
            check(capture.noteCount==8&&capture.curveCount==8&&renderer->transportPosition().loops==5,
                "Actual Segment folds lost notes or dispatched controllers from unselected rows");
            for(unsigned i=0;i<8;++i){
                const auto row=static_cast<unsigned>(std::countr_zero(schedule.at(std::min(i,5u))));
                check(capture.notes[i]==60+4*row&&capture.expression[i]==32+8*row&&capture.onset[i]==start+i*bar,
                    "The display, MIDI or CC disagreed on the Variation across the fold or tail");
            }
            if(mode==music::VariationMode::randomStart)
                check(capture.notes[0]!=capture.notes[1]&&capture.notes[0]==capture.notes[2],"Ordered folds must advance twice across four rows");
            if(mode==music::VariationMode::noRepeat)
                check(std::adjacent_find(capture.notes.begin(),capture.notes.begin()+6)==capture.notes.begin()+6,
                    "No Repeats reused the preceding fold");
            if(mode==music::VariationMode::randomRow){
                auto bag=capture.notes;
                std::sort(bag.begin(),bag.begin()+4);
                check(std::equal(bag.begin(),bag.begin()+4,std::array{60u,64u,68u,72u}.begin()),"Shuffle reused an unexhausted row");
            }
        }
    }

    auto display=restored;
    display.apply("Add display",[&](auto& owner){
        dm::addEmbeddedPatternDisplay(dm::patternTrackAt(owner,track),0,0xffffffff);
    });
    const auto added = dm::inspectStyle(dm::patternTrackAt(display.root(),track));
    const auto& addedRolls = added.patterns.front().parts.front().displays;
    check(addedRolls.size()==2&&addedRolls[0].expanded&&addedRolls[1].expanded,
        "Adding a second Pattern display did not retain the expanded state of both rolls");
    display.setPatternDisplayExpanded(track,0,0,false);
    display.setPatternDisplayExpanded(track,0,1,false);
    const auto folded=display.bytes();
    const auto playbackRevision=display.playbackRevision();
    check(display.setPatternDisplayExpanded(track,0,1,true),"The second Pattern display did not expand");
    const auto expanded=display.bytes();
    const auto savedStyle=dm::inspectStyle(dm::patternTrackAt(display.root(),track));
    const auto& rolls=savedStyle.patterns.front().parts.front().displays;
    check(rolls.size()==2&&!rolls[0].expanded&&rolls[1].expanded&&rolls[0].variations==0xffffffff&&
        rolls[1].variations==1,"Expanding one Pattern display rewrote its peer or Variation mask");
    check(!display.setPatternDisplayExpanded(track,0,1,true)&&display.undo()&&display.bytes()==folded&&
        display.redo()&&display.bytes()==expanded&&display.playbackRevision()==playbackRevision,
        "Pattern expansion did not preserve Undo, Redo and the audio revision");
    display.save(folder.path/"Expanded.sgp");
    check(project::Document::load(display.path()).bytes()==expanded,"Saved Pattern expansion did not round-trip");

    auto emptyLanes=display;
    emptyLanes.apply("Restore empty controller strips",[&](auto& owner){
        auto& payload=dm::patternTrackAt(owner,track);
        auto* ref=payload.find("LIST","pttn")->find("LIST","pref");
        auto roll=std::find_if(ref->children.rbegin(),ref->children.rend(),[](const auto& child){
            return child.id=="LIST"&&child.type=="pprl";
        });
        check(roll!=ref->children.rend(),"Missing Pattern display for the CC strip test");
        roll->children.push_back(formats::leaf("cvau",formats::Bytes(4)));
        for(const std::uint32_t code:{129u,1u,999u}){
            formats::Bytes bytes(16);
            formats::put32(bytes,0,80);
            formats::put32(bytes,4,code);
            roll->children.push_back(formats::leaf("cvsu",std::move(bytes)));
        }
    });
    const auto emptyLaneStyle=dm::inspectStyle(dm::patternTrackAt(emptyLanes.root(),track));
    const auto& emptyLaneRolls=emptyLaneStyle.patterns.front().parts.front().displays;
    check(emptyLaneStyle.parts.front().curves.empty()&&emptyLaneRolls[0].controllerLanes.empty()&&
        emptyLaneRolls[1].controllerLanesExpanded&&
        emptyLaneRolls[1].controllerLanes==std::vector<music::Controller>{{5,0,0},{4,1,0}},
        "Empty controller strips were lost or copied to another Pattern display");

    auto ccDisplay=display;
    ccDisplay.apply("Add native Pattern curve",[&](auto& owner){
        auto* part=dm::patternTrackAt(owner,track).find("LIST","pttn")->find("LIST","part");
        auto* roll=dm::patternTrackAt(owner,track).find("LIST","pttn")->find("LIST","pref")->find("LIST","pprl");
        check(part&&roll,"The Pattern fixture is missing native Part or display data");
        roll->children.push_back({"cvau","",{1,0,0,0,0xa5},{}});
        formats::Bytes bytes(36);
        formats::put32(bytes,0,32);
        formats::put32(bytes,4,3);
        formats::put32(bytes,8,2);
        formats::put32(bytes,12,101);
        formats::put32(bytes,16,200);
        formats::put16(bytes,20,17);
        formats::put16(bytes,22,25);
        formats::put16(bytes,24,106);
        bytes[28]=4;bytes[29]=4;bytes[30]=1;bytes[31]=1;
        part->children.push_back({"crve","",std::move(bytes),{}});
    });
    const auto beforeCC=ccDisplay.bytes();
    const auto ccPlaybackRevision=ccDisplay.playbackRevision();
    check(ccDisplay.setPatternControllerLanesExpanded(track,0,1,true),"Pattern CC lanes could not be expanded");
    const auto withCC=ccDisplay.bytes();
    const auto ccStyle=dm::inspectStyle(dm::patternTrackAt(ccDisplay.root(),track));
    const auto& ccRolls=ccStyle.patterns.front().parts.front().displays;
    check(!ccRolls[0].controllerLanesExpanded&&ccRolls[1].controllerLanesExpanded&&
        !ccRolls[0].expanded&&ccRolls[1].expanded&&ccRolls[1].variations==1,
        "Expanding Pattern CC lanes affected another display or its piano roll");
    const auto& curve=ccStyle.parts.front().curves.at(0);
    check(curve.variations==2&&curve.curve.time==dm::styleGridTime(ccStyle.parts.front().meter,3)+17&&
        curve.curve.duration==101&&curve.curve.resetDuration==200&&curve.curve.flags==1&&
        curve.curve.start==25&&curve.curve.end==106&&curve.curve.shape==4&&curve.curve.controller==music::Controller{4,1,0},
        "Reading the Pattern editor's curve lost native time, values or Variation data");
    check(!ccDisplay.setPatternControllerLanesExpanded(track,0,1,true)&&ccDisplay.undo()&&ccDisplay.bytes()==beforeCC&&
        ccDisplay.redo()&&ccDisplay.bytes()==withCC&&ccDisplay.playbackRevision()==ccPlaybackRevision,
        "Pattern CC expansion did not preserve Undo, Redo and the audio revision");
    ccDisplay.save(folder.path/"ExpandedCC.sgp");
    check(project::Document::load(ccDisplay.path()).bytes()==withCC,"Saved Pattern CC expansion did not round-trip");

    dm::StyleCurve drawn;
    drawn.curve.time=1599;
    drawn.curve.duration=577;
    drawn.curve.controller={4,1,0};
    drawn.curve.start=25;
    drawn.curve.end=106;
    drawn.curve.shape=4;
    ccDisplay.apply("Draw linked CC",[&](auto& owner){
        auto& payload=dm::patternTrackAt(owner,track);
        check(dm::insertStyleCurve(payload,0,drawn)==1,"Drawing a curve did not append once");
    });
    const auto afterDraw=ccDisplay.bytes();
    ccDisplay.apply("Change CC end value",[&](auto& owner){
        auto value=drawn;
        value.curve.end=107;
        dm::changeStyleCurve(dm::patternTrackAt(owner,track),0,1,value);
    });
    const auto drawnStyle=dm::inspectStyle(dm::patternTrackAt(ccDisplay.root(),track));
    const auto& curves=drawnStyle.parts.front().curves;
    check(curves.size()==2&&curves[0].curve.time==curve.curve.time&&curves[0].variations==2&&
        curves[1].curve.time==1599&&curves[1].curve.duration==577&&curves[1].curve.start==25&&
        curves[1].curve.end==107&&curves[1].curve.shape==4&&curves[1].variations==1,
        "Editing a drawn Style curve lost native values or changed its neighbor");
    check(ccDisplay.undo()&&ccDisplay.bytes()==afterDraw&&ccDisplay.undo()&&ccDisplay.bytes()==withCC&&
        ccDisplay.redo()&&ccDisplay.bytes()==afterDraw,"Pattern CC drawing did not round-trip through Undo and Redo");

    auto linked=ccDisplay;
    linked.apply("Audition different Variations of a linked Part",[&](auto& owner){
        auto& payload=dm::patternTrackAt(owner,track);
        const auto peer=dm::linkEmbeddedPatternPart(payload,0,12);
        dm::setEmbeddedPatternDisplayVariations(payload,0,2);
        dm::setEmbeddedPatternDisplayVariations(payload,peer,1);
    });
    const auto linkedBytes=linked.bytes();
    const auto linkedPlayback=desktop::prepareSegment(linked.snapshot(),assets,{}, {},nullptr,0,false,true);
    const auto& linkedCurves=linkedPlayback.playback.curves;
    check(linkedCurves.size()==4,"A linked Pattern curve was omitted or duplicated");
    for(const auto begin:{music::Tick{0},bar}){
        check(std::ranges::any_of(linkedCurves,[&](const auto& played){
            return played.channel==3&&played.groups==4&&played.time==begin+curve.curve.time&&
                played.duration==101&&played.resetDuration==200&&played.flags==1;
        }),"The first PartRef did not send its own Variation's curve");
        check(std::ranges::any_of(linkedCurves,[&](const auto& played){
            return played.channel==12&&played.groups==4&&played.controller==music::Controller{4,1,0}&&
                played.time==begin+1599&&played.duration==577&&played.start==25&&played.end==106&&played.shape==4;
        }),"The linked PartRef did not send the saved Sine on its own PChannel");
    }
    check(linked.bytes()==linkedBytes,"Preparing linked Pattern curves edited their source");

    linked.apply("Unlink Part Reference",[&](auto& owner){
        dm::unlinkEmbeddedPatternPart(dm::patternTrackAt(owner,track),1);
    });
    const auto unlinkedBytes=linked.bytes();
    check(unlinkedBytes!=linkedBytes&&linked.undo()&&linked.bytes()==linkedBytes&&
        linked.redo()&&linked.bytes()==unlinkedBytes,"Unlink did not round-trip through Undo and Redo");
    linked.save(folder.path/"Unlinked.sgp");
    linked=project::Document::load(linked.path());
    const auto patternView=[&]{return dm::inspectStyle(dm::patternTrackAt(linked.root(),track));};
    const auto unlinked=patternView();
    const auto& refs=unlinked.patterns.front().parts;
    check(!refs[0].editLinked&&!refs[1].editLinked&&refs[0].part==refs[1].part&&unlinked.parts.size()==1,
        "Unlink changed the shared native Part before an independent edit");
    check(!linked.apply("Apply the same controller value",[&](auto& owner){
        auto& payload=dm::patternTrackAt(owner,track);
        dm::editEmbeddedPatternPart(payload,1,[&](auto& pattern,auto part){
            dm::changeStyleCurve(pattern,part,1,drawn);
        });
    })&&linked.bytes()==unlinkedBytes,"An unchanged edit detached a Part");
    linked.apply("Edit the unlinked controller curve",[&](auto& owner){
        auto& payload=dm::patternTrackAt(owner,track);
        dm::editEmbeddedPatternPart(payload,1,[&](auto& pattern,auto part){
            auto modified=drawn;
            modified.curve.end=107;
            dm::changeStyleCurve(pattern,part,1,modified);
        });
    });
    const auto diverged=patternView();
    const auto& editedRefs=diverged.patterns.front().parts;
    check(editedRefs[0].part!=editedRefs[1].part&&diverged.parts[editedRefs[0].part].curves[1].curve.end==106&&
        diverged.parts[editedRefs[1].part].curves[1].curve.end==107&&linked.undo()&&linked.bytes()==unlinkedBytes,
        "The first independent edit did not isolate the curve in the selected PartRef");

    linked.apply("Draw a curve in the second half of a grid",[&](auto& owner){
        auto& payload=dm::patternTrackAt(owner,track);
        dm::editEmbeddedPatternPart(payload,1,[&](auto& pattern,auto part){
            auto descending=drawn;
            descending.curve.time=2438;
            descending.curve.duration=537;
            descending.curve.start=114;
            descending.curve.end=19;
            dm::insertStyleCurve(pattern,part,descending);
        });
    });
    const auto drawnIndependently=patternView();
    const auto& drawnRefs=drawnIndependently.patterns.front().parts;
    const auto& descending=drawnIndependently.parts[drawnRefs[1].part].curves.back();
    check(drawnIndependently.parts[drawnRefs[0].part].curves.size()==2&&descending.variations==1&&
        descending.curve.time==2438&&descending.curve.offset==134&&descending.curve.duration==537&&
        descending.curve.start==114&&descending.curve.end==19,
        "A new controller curve was not encoded relative to the grid containing its start");

    auto switches=ccDisplay;
    const dm::StyleSwitchPoint initialPoint{12,1,1,0,0};
    const dm::StyleSwitchPoint chordExit{12,3,3,0,3};
    const auto setPoint=[&](const auto& point){
        return switches.apply("Pattern Variation Switch Point",[&](auto& owner){
            dm::setStyleSwitchPoint(dm::patternTrackAt(owner,track),0,point);
        });
    };
    check(setPoint(initialPoint),"Pattern Enter and Exit was not inserted");
    const auto initialSwitch=switches.bytes();
    check(setPoint(chordExit)&&!setPoint(chordExit),"Editing a Pattern switch point did not detect an unchanged value");
    const auto finalSwitch=switches.bytes();
    const auto& payload=dm::patternTrackAt(switches.root(),track);
    const auto* nativePart=payload.find("LIST","pttn")->find("LIST","part");
    const auto& records=nativePart->find("mrkr")->data;
    check(records.size()==24&&formats::read32(records,0)==10&&
        formats::readSigned32(records,4)==12&&formats::read32(records,8)==3&&formats::read16(records,12)==1&&
        formats::readSigned32(records,14)==12&&formats::read32(records,18)==3&&formats::read16(records,22)==6&&
        (formats::read32(nativePart->find("prth")->data,156)&1)==1,
        "Native switch records lost a direction, condition, mask or Part flag");
    const auto parsedSwitch=dm::inspectStyle(payload);
    check(parsedSwitch.parts.front().switchPoints==std::vector{chordExit}&&
        parsedSwitch.parts.front().curves.size()==2,"Native Enter and Exit did not return as one Pattern point");
    check(switches.undo()&&switches.bytes()==initialSwitch&&switches.undo()&&switches.bytes()==afterDraw&&
        switches.redo()&&switches.bytes()==initialSwitch&&switches.redo()&&switches.bytes()==finalSwitch,
        "Pattern switch point Undo or Redo changed unrelated bytes");

    auto legacy=restored;
    legacy.apply("Legacy PartRef",[&](auto& owner){
        auto* ref=dm::patternTrackAt(owner,track).find("LIST","pttn")->find("LIST","pref");
        std::erase_if(ref->children,[](const auto& child){return child.id=="LIST"&&child.type=="pprl";});
    });
    check(!legacy.setPatternDisplayExpanded(track,0,0,false)&&legacy.setPatternDisplayExpanded(track,0,0,true),
        "Expanding a legacy PartRef did not initialize its display");
    const auto converted=dm::inspectStyle(dm::patternTrackAt(legacy.root(),track));
    const auto& roll=converted.patterns.front().parts.front().displays.at(0);
    check(roll.expanded&&roll.variations==0xffffffff,"Initializing a legacy display changed its default Variations");
}
void wavePatternSync(){
    Folder folder;
    constexpr music::Tick bar=3072;
    constexpr std::uint32_t pchannel=4,groups=4;
    auto style=dm::newStyle("Variation cues");
    const auto low=dm::addStylePattern(style,"Low",pchannel),high=dm::addStylePattern(style,"High",pchannel);
    dm::changeStylePattern(style,low,"Low",{{},1,0,50,0});
    dm::changeStylePattern(style,high,"High",{{},1,51,100,0});
    const auto patterns=dm::inspectStyle(style).patterns;
    dm::insertStyleNote(style,patterns[low].parts.front().part,{12,1,1,0,60,1,dm::stylePlayFixed});
    dm::insertStyleNote(style,patterns[high].parts.front().part,{12,1,2,0,67,1,dm::stylePlayFixed});
    const project::Document styleDocument(std::move(style));
    const auto reference=dm::stylePlayerSource(styleDocument.root());
    const project::Document positive(dm::newPcmWave("Positive",8000,std::vector<float>(32,.25f)));
    const project::Document negative(dm::newPcmWave("Negative",8000,std::vector<float>(32,-.125f)));
    const std::vector catalog{styleDocument.snapshot(),positive.snapshot(),negative.snapshot()};

    auto root=dm::newSegment("Wave sync");
    dm::setSegmentSettings(root,{3*bar});
    dm::setStyleReference(root,dm::addTrack(root,dm::TrackType::styles,groups),reference,0);
    dm::writeCommands(root,std::vector<dm::CommandEvent>{{0,0,0,dm::StyleCommand::groove,25,0,2},
        {bar,1,0,dm::StyleCommand::groove,75,0,2}},groups);
    const auto addPair=[&](std::size_t track,std::int64_t time,std::int64_t duration){
        for(const auto* wave:{&positive,&negative}){
            const dm::WavePlacement placement{time,0,duration,0,0};
            const auto event=dm::insertWaveItem(root,track,0,wave->root(),placement,wave==&positive?1:2);
            dm::changeWaveItem(root,{track,0,event},placement,0,31);
        }
    };
    const auto early=dm::addWaveTrack(root,false,pchannel,groups);
    const auto later=dm::addWaveTrack(root,true,pchannel,groups);
    const auto fallback=dm::addWaveTrack(root,false,pchannel,2);
    addPair(early,0,bar+768);
    addPair(later,20000000,20000000);
    addPair(fallback,2*bar,bar);
    auto& header=root.find("LIST","trkl")->children[early].find("LIST","wavt")->find("wath")->data;
    header.push_back(0x56);
    project::Document score(root);
    const auto before=score.bytes();
    score.apply("Sync to Pattern",[&](auto& changed){
        for(const auto track:{early,later,fallback})dm::setWaveTrackSyncVariations(changed,track,true);
    });
    const auto after=score.bytes();
    check(score.undo()&&score.bytes()==before&&score.redo()&&score.bytes()==after,"Wave Sync flag lost edit history");
    score.save(folder.path/"Wave Sync.sgp");
    const auto restored=project::Document::load(score.path());
    const auto prepared=desktop::prepareSegment(restored.snapshot(),catalog);
    check(restored.bytes()==after&&prepared.playback.waves.size()==5&&
        std::any_of(prepared.notices.begin(),prepared.notices.end(),[](const auto& notice){return notice.find("no matching Pattern")!=std::string::npos;}),
        "Pattern fallback, possible variations or saved flags were lost");
    const auto plan=prepared.playback.compile(8000);
    check(plan.hasWaveChase&&plan.waveChaseStarts.size()==4,"Wave Sync plans do not contain both Pattern alternatives");
    desktop::AudioExportRequest request{restored.snapshot(),catalog,0,3*bar,8000,folder.path/"Sync.wav"};
    const auto exportPcm=[&]{
        check(desktop::exportAudio(request),"Could not export synchronized Wave PCM");
        return formats::Chunk::parse(formats::readFile(request.destination)).find("data")->data;
    };
    const auto pcm=exportPcm();
    const auto sample=[](float amplitude){return std::tanh(amplitude*std::sqrt(.5)*.45);};
    const auto expect=[&](const formats::Bytes& data,std::size_t frame,float amplitude){
        for(std::size_t ch:{0,2})check(std::abs(formats::readSigned16(data,frame*4+ch)-std::lround(sample(amplitude)*32768))<=1,
            "Wave output did not follow the expected PChannel Variation at a Pattern boundary");
    };
    expect(pcm,0,.25f);expect(pcm,15999,.25f);expect(pcm,16000,.125f);
    expect(pcm,20000,-.125f);expect(pcm,32000,.25f);
    request.begin=bar+384;request.end=2*bar+384;request.destination=folder.path/"Range.wav";
    const auto range=exportPcm();
    check(range==formats::Bytes(pcm.begin()+18000*4,pcm.begin()+34000*4),"Range export lost a Wave held from an earlier Pattern");
    auto renderer=std::make_unique<engine::Renderer>();
    renderer->setPlan(plan);renderer->start(18000);
    float first=0;renderer->render(&first,nullptr,1);
    check(std::abs(first-sample(-.25f))<1e-6,"Seeking inside a Wave did not restore the current Pattern selection");

    auto otherStyle=dm::newStyle("Independent primary Pattern");
    const auto pattern=dm::addStylePattern(otherStyle,"Only Variation 2",pchannel);
    dm::insertStyleNote(otherStyle,dm::inspectStyle(otherStyle).patterns[pattern].parts.front().part,
        {12,1,2,0,60,1,dm::stylePlayFixed});
    const project::Document other(std::move(otherStyle));
    auto parent=dm::newSegment("Concurrent Patterns");
    dm::setSegmentSettings(parent,{4*bar});
    dm::setStyleReference(parent,dm::addTrack(parent,dm::TrackType::styles,groups),dm::stylePlayerSource(other.root()),0);
    dm::SegmentTrigger child;
    child.time=768;child.logical=768;child.playFlags=dm::triggerSecondary;
    child.reference=dm::SegmentTriggerReference{dm::objectIdentity(restored.root()),{},dm::documentName(restored.root())};
    dm::setSegmentTrigger(parent,dm::addTrack(parent,dm::TrackType::segmentRefs),{},child);
    const project::Document host(std::move(parent));
    request.source=host.snapshot();request.catalog=catalog;
    request.catalog.push_back(other.snapshot());request.catalog.push_back(restored.snapshot());
    request.begin=0;request.end=4*bar;request.destination=folder.path/"Concurrent.wav";
    const auto nested=exportPcm();
    expect(nested,3999,0);expect(nested,4000,.25f);expect(nested,20000,.125f);expect(nested,24000,-.125f);

    auto generated=restored;
    generated.apply("Saved Pattern selections",[&](auto& edited){
        for(const auto track:{early,later}){
            auto& group=edited.find("LIST","trkl")->children[track].find("trkh")->data;
            formats::put32(group,20,1);
        }
        dm::setStylePlayerRecipe(edited,{dm::stylePlayerRuleVersion,{},reference,{},{},
            {{0,{{pchannel,2}}},{bar,{{pchannel,1}}},{2*bar,{}}}});
    });
    const project::Document savedGenerated(formats::Chunk::parse(generated.bytes()));
    request.source=savedGenerated.snapshot();request.catalog={positive.snapshot(),negative.snapshot()};
    request.begin=0;request.end=3*bar;request.destination=folder.path/"Generated.wav";
    const auto baked=exportPcm();
    expect(baked,0,-.125f);expect(baked,16000,.125f);expect(baked,20000,.25f);
    check(desktop::prepareSegment(request.source,request.catalog).playback.styleTracks.empty(),
        "Saved StylePlayer variations replayed the source Style alongside the Sequence");
}

void nativeAlignedBoundary(){
    Folder folder;
    auto score=dm::newSegment("Alignment source");
    dm::setSegmentSettings(score,{4608,576});
    const auto refs=dm::addTrack(score,dm::TrackType::segmentRefs);
    auto destination=dm::newSegment("Aligned destination");
    dm::setSegmentSettings(destination,{2304,192});
    dm::setInitialTempo(destination,60);
    dm::setMeterEvent(destination,1,0,{0,3,8,5});
    const auto enters=dm::addTrack(destination,dm::TrackType::markers,1);
    dm::setMarkerEvent(destination,enters,{}, {1280,dm::MarkerKind::enter});
    dm::setMarkerEvent(destination,dm::addTrack(destination,dm::TrackType::markers,2),{}, {1200,dm::MarkerKind::enter});
    std::vector<float> pcm(24000);
    for(std::size_t i=0;i<pcm.size();++i)pcm[i]=i<13000?-.125f:i%256<128?.25f:.375f;
    const auto wave=dm::newPcmWave("Alignment phase",8000,pcm);
    const auto waves=dm::addWaveTrack(destination);
    dm::insertWaveItem(destination,waves,0,wave,{0,0,30000000,0,0});
    destination.find("segh")->data.push_back(0xe4);
    destination.find("segh")->padding=0x6a;
    project::Document target(destination);
    const auto initial=target.bytes();
    constexpr auto aligned=dm::triggerAlign|dm::triggerBar|dm::triggerValidBeat;
    auto expected=destination;
    formats::put32(expected.find("segh")->data,20,0x20|aligned);
    check(target.apply("Align to Barline",[](auto& root){dm::setSegmentTiming(root,aligned);})&&
        target.bytes()==expected.encode()&&target.undo()&&target.bytes()==initial&&target.redo(),
        "Align and Valid Start did not round trip with opaque Segment header data");
    target.save(folder.path/"Aligned destination.sgp");
    const auto restored=project::Document::load(target.path());
    check(restored.segment().resolution==(0x20|aligned)&&restored.bytes()==expected.encode(),"Align settings were lost on load");
    const project::Document waveAsset(wave);
    dm::SegmentTrigger trigger;trigger.time=1000;trigger.logical=768;trigger.playFlags=dm::triggerSecondary|dm::triggerDefault;
    trigger.reference=dm::SegmentTriggerReference{dm::objectIdentity(restored.root()),"Aligned destination.sgp","Aligned destination"};
    dm::setSegmentTrigger(score,refs,{},trigger);
    project::Document source(score);
    source.save(folder.path/"Alignment source.sgp");
    const auto catalog=std::vector{restored.snapshot(),waveAsset.snapshot()};
    const auto prepare=[&](const auto& assets){
        const auto result=desktop::prepareSegment(source.snapshot(),desktop::PlaybackCatalog(assets));
        check(result.notices.empty(),"Valid native Align was diagnosed as unsupported");
        return result.playback.compile(8000);
    };
    const auto plan=prepare(catalog);
    check(plan.hasAlignedRefs&&plan.triggers.size()==1&&plan.triggers[0].time==1088&&plan.triggers[0].startTick==1280&&
        plan.triggers[0].frame==5667&&plan.triggers[0].start==13333&&plan.triggers[0].followsTempo,
        "Aligned reference did not select the earlier matching Enter in the target meter");
    desktop::AudioExportRequest request{source.snapshot(),catalog,0,4608,8000,folder.path/"Aligned.wav"};
    check(desktop::exportAudio(request),"Aligned SegmentRef export failed");
    const auto full=formats::Chunk::parse(formats::readFile(request.destination));
    const auto& data=full.find("data")->data;
    check(formats::readSigned16(data,5666*4)==0&&formats::readSigned16(data,5667*4)>0&&
          formats::readSigned16(data,10667*4)>0&&formats::readSigned16(data,11067*4)==0,
          "Aligned Wave started at the wrong source frame or failed to follow tempo to the Segment end");
    request.begin=1400;request.end=2100;request.destination=folder.path/"Aligned Range.wav";
    check(desktop::exportAudio(request),"Aligned range export failed");
    const auto range=formats::Chunk::parse(formats::readFile(request.destination));
    check(range.find("data")->data==formats::Bytes(data.begin()+7292*4,data.begin()+10938*4),
          "Aligned range export lost the PCM phase established at the cut-in");

    const auto set=[&](std::uint32_t flags){
        source.apply("Explicit alignment",[&](auto& root){trigger.playFlags=dm::triggerSecondary|flags;dm::setSegmentTrigger(root,refs,0,trigger);});
        return prepare(catalog).triggers.at(0);
    };
    auto placed=set(dm::triggerAlign|dm::triggerSegmentEnd|dm::triggerValidTick);
    check(placed.time==1000&&placed.startTick==616,"Align to Segment ignored the source Start");
    source.apply("Play Marker",[](auto& root){dm::setMarkerEvent(root,dm::addTrack(root,dm::TrackType::markers),{}, {768,dm::MarkerKind::play});});
    placed=set(dm::triggerAlign|dm::triggerBar|dm::triggerMarker|dm::triggerValidTick);
    check(placed.time==1000&&placed.startTick==424,"Imported Align ignored the most recent Play Marker");
    placed=set(dm::triggerAlign|dm::triggerBeat);
    check(placed.time==1536&&placed.startTick==192,"Implicit Valid Start did not wait for the next play boundary");
    placed=set(dm::triggerAlign|dm::triggerBar|dm::triggerValidGrid);
    check(placed.time==1036&&placed.startTick==1228,"Aligned grid entry disagreed with the target subdivisions");
}

void nativePatternEnterAlignment(){
    Folder folder;
    auto bird=dm::newSegment("Bird");
    dm::setSegmentSettings(bird,{6144});
    const auto patterns=dm::addTrack(bird,dm::TrackType::patterns);
    auto& pattern=dm::patternTrackAt(bird,patterns);
    dm::resizeEmbeddedPatternWithSegment(pattern,3072,6144);
    const auto ref=dm::addEmbeddedPatternPart(pattern,12);
    auto reference=dm::inspectStyle(pattern).patterns.front().parts[ref];
    reference.variationMode=static_cast<std::uint8_t>(music::VariationMode::sequential);
    dm::changeStylePartRef(pattern,0,ref,reference);
    const auto part=reference.part;
    dm::insertStyleNote(pattern,part,{12,96,1,0,96,61,dm::stylePlayFixed});
    dm::insertStyleNote(pattern,part,{12,96,2,0,85,86,dm::stylePlayFixed});
    dm::setStyleSwitchPoint(pattern,part,{5,1});
    dm::setStyleSwitchPoint(pattern,part,{12,2,0,2});
    const auto childChords=dm::addTrack(bird,dm::TrackType::chords);
    dm::ChordEvent chord;
    chord.time=2304;
    chord.harmony.subChords.front().root=13;
    dm::setChordEvent(bird,childChords,{},chord);
    project::Document child(bird);
    child.save(folder.path/"Bird.sgp");

    auto launch=dm::newSegment("Dawn");
    const auto refTrack=dm::addTrack(launch,dm::TrackType::segmentRefs);
    dm::setSegmentTrigger(launch,refTrack,{},{
        .logical=3840,.time=4140,.playFlags=dm::triggerSecondary|dm::triggerAlign|dm::triggerBar|dm::triggerValidBeat,
        .reference=dm::SegmentTriggerReference{dm::objectIdentity(bird),"Bird.sgp","Bird"}});
    const auto chordTrack=dm::addTrack(launch,dm::TrackType::chords);
    const auto checkEntry=[&](unsigned velocity){
        const auto result=desktop::prepareSegment(project::Document(launch).snapshot(),std::vector{child.snapshot()});
        const auto plan=result.playback.compile(48000);
        const auto& placed=plan.triggers.at(0);
        check(placed.time==5376&&placed.startTick==2304,"Pattern Enter was bypassed by the fallback beat");
        const auto& target=*placed.target;
        const auto note=std::ranges::find_if(target.events,[&](const auto& event){
            return event.on&&event.frame==placed.start&&event.note.channel==12;
        });
        check(note!=target.events.end()&&note->note.velocity==velocity,"Pattern Enter chose the wrong initial Variation");
    };
    checkEntry(61);
    chord.time=6144;
    dm::setChordEvent(launch,chordTrack,{},chord);
    checkEntry(86);
    dm::setTrackFlag(launch,chordTrack,dm::trackNotificationEnabled,false);
    checkEntry(86);
    dm::setTrackFlag(launch,chordTrack,dm::trackControlEnabled,false);
    checkEntry(61);

    auto& record=*launch.find("LIST","trkl")->children[chordTrack].find("LIST","cord")->find("crdb");
    formats::put32(record.data,36,6336);
    auto document=project::Document(launch);
    const auto file=folder.path/"Dawn.sgp";
    check(document.segment().chords.front().events.front().time==6336,"Opening discarded the raw Chord time");
    formats::put32(record.data,36,6144);
    document.save(file);
    check(document.bytes()==launch.encode()&&project::Document::load(file).bytes()==document.bytes(),
        "Saving a Chord changed data outside its clock field");
}

void nativeDefaultBoundary(){
    Folder folder;
    auto target=dm::newSegment("Destination");
    dm::setSegmentSettings(target,{768,192});
    dm::insertNote(target,2,{192,384,0,60,127});
    auto& header=*target.find("segh");
    header.data.push_back(0x95);header.padding=0x6d;
    constexpr auto opaque=0x40u|dm::triggerUseAudioPath;
    formats::put32(header.data,20,opaque|dm::triggerBar);
    const auto audioPath=dm::newAudioPath("Destination Path");
    dm::setEmbeddedAudioPath(target,&audioPath);
    project::Document destination(target);
    constexpr auto timing=dm::triggerBeat|dm::triggerMarker|dm::triggerAfterPrepare;
    const auto before=destination.bytes();
    auto expected=target;
    formats::put32(expected.find("segh")->data,20,opaque|timing);
    check(destination.apply("Boundary",[&](auto& root){dm::setSegmentTiming(root,timing);})&&destination.bytes()==expected.encode()&&
        destination.undo()&&destination.bytes()==before&&destination.redo(),"Segment Boundary edit changed opaque bytes or history");
    check(!destination.apply("No change",[&](auto& root){dm::setSegmentTiming(root,timing);}),"Boundary created history without a change");
    auto keep=expected;
    formats::put32(keep.find("segh")->data,20,opaque|timing|dm::triggerNoInvalidate);
    check(destination.apply("Don't Cut Off",[](auto& root){dm::setSegmentInvalidation(root,dm::SegmentInvalidation::preserve);})&&
        destination.bytes()==keep.encode()&&destination.undo()&&destination.bytes()==expected.encode(),
        "Invalidation edit changed unrelated Segment flags or undo state");
    auto conflict=destination.root();
    formats::put32(conflict.find("segh")->data,20,opaque|timing|dm::segmentInvalidationMask);
    const auto conflictingBytes=conflict.encode();
    rejects([&]{dm::setSegmentInvalidation(conflict,dm::SegmentInvalidation::cutAll);});
    check(conflict.encode()==conflictingBytes,"Editing conflicting imported invalidation flags changed their data");
    rejects([&]{destination.apply("Conflicting boundary",[](auto& root){dm::setSegmentTiming(root,dm::triggerBeat|dm::triggerBar);});});
    auto advanced=destination.root();
    formats::put32(advanced.find("segh")->data,20,dm::triggerDefault|timing);
    rejects([&]{dm::setSegmentTiming(advanced,dm::triggerGrid);});
    destination.save(folder.path/"Destination.sgp");
    const auto restored=project::Document::load(destination.path());
    check(restored.segment().resolution==(opaque|timing)&&restored.bytes()==expected.encode(),"Segment Boundary failed to reopen");
    auto source=dm::newSegment("Source");
    dm::setSegmentSettings(source,{3072});
    const auto track=dm::addTrack(source,dm::TrackType::segmentRefs);
    dm::SegmentTrigger trigger;trigger.time=410;trigger.logical=384;trigger.playFlags=dm::triggerSecondary|dm::triggerDefault;
    trigger.reference=dm::SegmentTriggerReference{dm::objectIdentity(restored.root()),"Destination.sgp","Destination"};
    dm::setSegmentTrigger(source,track,{},trigger);
    project::Document document(source);
    document.save(folder.path/"Source.sgp");
    auto prepared=desktop::prepareSegment(document.snapshot(),{});
    check(prepared.notices.empty()&&prepared.playback.triggers.size()==1&&prepared.playback.triggers.front().time==768&&
        prepared.playback.triggers.front().start==192&&prepared.playback.triggers.front().useAudioPath,
        "Default did not use the saved Beat fallback, Start, and embedded AudioPath");

    document.apply("Add Play Marker",[](auto& root){
        dm::setMarkerEvent(root,dm::addTrack(root,dm::TrackType::markers),{},{992,dm::MarkerKind::play});
    });
    const auto catalog=std::vector{restored.snapshot()};
    prepared=desktop::prepareSegment(document.snapshot(),desktop::PlaybackCatalog(catalog));
    check(prepared.notices.empty()&&prepared.playback.triggers.size()==1&&prepared.playback.triggers.front().time==992,
        "Default Play Marker did not take precedence over the saved Beat");
    desktop::AudioExportRequest request{document.snapshot(),catalog,0,3072,8000,folder.path/"Default Marker.wav"};
    check(desktop::exportAudio(request),"Saved default boundary did not render to WAV");
    const auto audio=formats::Chunk::parse(formats::readFile(request.destination));
    const auto& pcm=audio.find("data")->data;
    constexpr auto onset=5167*4;
    check(std::all_of(pcm.begin(),pcm.begin()+onset,[](auto sample){return !sample;})&&
          std::any_of(pcm.begin()+onset,pcm.begin()+onset+128,[](auto sample){return sample!=0;}),
          "WAV launch disagreed with the resolved Play Marker sample position");

    destination.apply("End boundary",[](auto& root){dm::setSegmentTiming(root,dm::triggerSegmentEnd);});
    const auto endCatalog=std::vector{destination.snapshot()};
    prepared=desktop::prepareSegment(document.snapshot(),desktop::PlaybackCatalog(endCatalog));
    check(prepared.notices.empty()&&prepared.playback.triggers.size()==1&&
        prepared.playback.triggers.front().boundary==engine::LaunchBoundary::end,
        "Saved Segment End was not scheduled at runtime");
    const auto parentBytes=document.bytes();
    auto renderer=std::make_unique<engine::Renderer>();
    renderer->setPlan(prepared.playback.compile(8000));renderer->start();
    std::vector<float> left(16800);
    renderer->render(left.data(),nullptr,static_cast<int>(left.size()));
    check(std::all_of(left.begin(),left.begin()+16000,[](auto sample){return sample==0;})&&
        std::any_of(left.begin()+16000,left.end(),[](auto sample){return sample!=0;})&&document.bytes()==parentBytes,
        "Native Default End cue sounded before the source finished or changed the score");
    document.apply("Primary Default",[&](auto& root){auto primary=trigger;primary.playFlags=dm::triggerDefault;dm::setSegmentTrigger(root,track,0,primary);});
    destination.apply("Preserve notes",[](auto& root){dm::setSegmentInvalidation(root,dm::SegmentInvalidation::preserve);});
    const auto preserveCatalog=std::vector{destination.snapshot()};
    prepared=desktop::prepareSegment(document.snapshot(),desktop::PlaybackCatalog(preserveCatalog));
    check(prepared.playback.triggers.size()==1&&prepared.playback.triggers.front().invalidation==engine::LaunchInvalidation::preserve,
        "Primary Default did not inherit the saved invalidation flags");
}

void nativeQueuedBoundary(){
    Folder folder;
    const auto score=[](const char* name,music::Tick length,music::Tick start,int pitch){
        auto segment=dm::newSegment(name);
        dm::setSegmentSettings(segment,{length,start});
        if(pitch)dm::insertNote(segment,2,{start,length-start,0,static_cast<std::uint8_t>(pitch),110});
        return segment;
    };
    const auto reference=[](const formats::Chunk& target,music::Tick tick,std::uint32_t flags){
        const auto name=dm::documentName(target);
        return dm::SegmentTrigger{tick,tick,flags,0,dm::SegmentTriggerReference{dm::objectIdentity(target),name+".sgp",name},{},{}};
    };
    auto first=score("First",768,192,60);
    auto second=score("Second",384,0,65);
    auto third=score("Third",384,0,72);
    auto child=score("Child",384,0,0);
    auto host=score("Host",1536,0,0);
    dm::setSegmentSettings(host,{1536,0,384,1152,2});
    dm::setSegmentTiming(third,dm::triggerQueue);
    const auto childTrack=dm::addTrack(child,dm::TrackType::segmentRefs);
    dm::setSegmentTrigger(child,childTrack,{},reference(second,64,dm::triggerQueue));
    const auto track=dm::addTrack(host,dm::TrackType::segmentRefs);
    dm::setSegmentTrigger(host,track,{},reference(first,480,dm::triggerQueue));
    dm::setSegmentTrigger(host,track,{},reference(child,576,dm::triggerSecondary));
    dm::setSegmentTrigger(host,track,{},reference(third,720,dm::triggerDefault));
    rejects([&]{dm::setSegmentTrigger(host,track,0,reference(first,480,dm::triggerQueue|dm::triggerSecondary));});
    rejects([&]{dm::setSegmentTrigger(host,track,0,reference(first,480,dm::triggerQueue|dm::triggerBar));});
    rejects([&]{dm::setSegmentTiming(third,dm::triggerQueue|dm::triggerMarker);});
    for(const auto* source:{&first,&second,&third,&child,&host})
        formats::writeFileAtomic(folder.path/(dm::documentName(*source)+".sgp"),source->encode());

    const auto restored=project::Document::load(folder.path/"Host.sgp");
    check(restored.bytes()==host.encode()&&restored.segment().triggers.front().events.front().playFlags==dm::triggerQueue,
        "Saved Primary Queue changed on reopen");
    const auto playback=desktop::prepareSegment(restored.snapshot(),{});
    check(playback.notices.empty()&&playback.playback.triggers.size()==3&&
        playback.playback.triggers.back().boundary==engine::LaunchBoundary::queue&&
        playback.playback.triggers.front().time==480&&playback.playback.triggers.front().start==192,
        "Explicit and Default Queue failed to preserve entry positions");
    auto renderer=std::make_unique<engine::Renderer>();
    renderer->setPlan(playback.playback.compile(8000));renderer->start();
    const auto render=[&](int frames){
        std::vector<float> result(static_cast<std::size_t>(frames));
        renderer->render(result.data(),nullptr,frames);
        return std::any_of(result.begin(),result.end(),[](auto sample){return sample!=0;});
    };
    check(!render(16000)&&renderer->completedLoops()==2&&!renderer->referencedPrimary(),
        "A queued Primary interrupted the host or started on a loop seam");
    const auto expect=[&](const char* name,int frames){
        check(render(frames)&&renderer->referencedPrimary()&&renderer->referencedPrimary()->name==name,
            "A queued Primary started out of order or missed its exact boundary");
    };
    expect("First",3000);expect("Second",2000);expect("Third",2000);
    render(1);
    check(!renderer->clockRunning()&&!renderer->triggerDrops()&&renderer->transportPosition().elapsed==2.875,
        "Repeated passes duplicated a pending placement or a transition reset Elapsed");

    renderer->start();render(4700);renderer->stopAt(engine::StopMode::end);
    check(!render(16000)&&!renderer->playing(),"Stop at Segment End launched an authored reservation");

    auto infinite=playback.playback;
    infinite.settings.repeats=UINT32_MAX;
    renderer->setPlan(infinite.compile(8000));renderer->start();
    check(!render(24000)&&renderer->clockRunning()&&renderer->completedLoops()>=4,
        "An authored reservation interrupted an infinite loop");
    renderer->stop(true);
    check(!render(24000)&&!renderer->clockRunning(),"Panic launched a waiting authored reservation");

    auto other=host;
    dm::setSegmentTrigger(other,track,2,reference(third,720,dm::triggerSecondary|dm::triggerDefault));
    project::Document unsupported(other);unsupported.save(folder.path/"No predecessor.sgp");
    const auto without=desktop::prepareSegment(unsupported.snapshot(),{});
    check(without.playback.triggers.size()==2&&std::any_of(without.notices.begin(),without.notices.end(),[](const auto& notice){
        return notice.find("preceding playback instance")!=std::string::npos;
    }),"A Secondary Default Queue guessed a predecessor or failed without an explanation");
}

void nativeSharedMeter(){
    Folder folder;
    auto parent=dm::newSegment("Meterless");
    auto& tracks=parent.find("LIST","trkl")->children;
    std::erase_if(tracks,[](const auto& track){return formats::read32(track.find("trkh")->data,0)==dm::meterTrackClass;});
    dm::setSegmentSettings(parent,{3072});
    auto cue=dm::newSegment("Meter Cue");
    dm::setSegmentSettings(cue,{1728,192});
    dm::setMeterEvent(cue,1,0,{384,3,8,3});
    dm::setTrackGroups(cue,1,4);
    auto hit=dm::newSegment("Grid Signal");
    dm::setSegmentSettings(hit,{48});
    dm::insertNote(hit,2,{0,48,0,60,127});
    const auto place=[&](std::size_t track,music::Tick at,std::uint32_t flags,const formats::Chunk& target,const std::string& name){
        dm::SegmentTrigger ref;ref.time=ref.logical=at;ref.playFlags=flags;
        ref.reference=dm::SegmentTriggerReference{formats::readGuid(target.find("guid")->data,0),name+".sgp",name};
        dm::setSegmentTrigger(parent,track,{},ref);
    };
    const auto refs=dm::addTrack(parent,dm::TrackType::segmentRefs,4);
    place(refs,384,dm::triggerSecondary|dm::triggerControl,cue,"Meter Cue");
    place(refs,672,dm::triggerSecondary|dm::triggerGrid,hit,"Grid Signal");
    const auto different=dm::addTrack(parent,dm::TrackType::segmentRefs,2);
    place(different,672,dm::triggerSecondary|dm::triggerGrid,hit,"Grid Signal");
    const auto path=folder.path/"Meterless.sgp";
    formats::writeFileAtomic(path,parent.encode());
    formats::writeFileAtomic(folder.path/"Meter Cue.sgp",cue.encode());
    formats::writeFileAtomic(folder.path/"Grid Signal.sgp",hit.encode());
    const auto document=project::Document::load(path);
    const auto playback=desktop::prepareSegment(document.snapshot(),{}).playback;
    check(playback.settings.meters.empty()&&playback.triggers.size()==3&&playback.triggers[1].time==672&&
        playback.triggers[1].boundary==engine::LaunchBoundary::grid&&playback.triggers[1].groups==4&&
        playback.triggers[0].target->meterTracks.front().groups==4,"Native Time Signature and Grid flags were resolved statically");
    desktop::AudioExportRequest request{document.snapshot(),{},0,3072,8000,folder.path/"Meter.wav"};
    check(desktop::exportAudio(request),"Shared meter WAV export failed");
    const auto output=formats::Chunk::parse(formats::readFile(request.destination));
    const auto& pcm=output.find("data")->data;
    const auto sample=[&](std::size_t frame){return formats::readSigned16(pcm,frame*4);};
    check(pcm.size()==16000*4&&sample(3666)==0&&sample(3668)!=0&&sample(3999)==0&&sample(4001)!=0,
        "Saved native Grid reference did not use the matching Control track and the mismatched default");
    request.begin=680;request.end=1060;request.destination=folder.path/"Meter Range.wav";
    check(desktop::exportAudio(request),"Shared meter range export failed");
    const auto range=formats::Chunk::parse(formats::readFile(request.destination));
    const auto& bytes=range.find("data")->data;
    check(std::equal(bytes.begin(),bytes.end(),pcm.begin()+3542*4,pcm.begin()+5521*4),"Shared meter range did not preserve the already queued reference");
}
void nativeAudioPath(){
    Folder folder;
    auto root=dm::newAudioPath("Send Studio");
    auto& routeBytes=root.find("LIST","pcsl")->children[0].find("LIST","pchl")->children[0].data;
    routeBytes.insert(routeBytes.end(),{0xa1,0xb2,0xc3});
    auto* rawRoute=&root.find("LIST","pcsl")->children[0].find("LIST","pchl")->children[0];
    rawRoute->padding=0x88;
    root.children.push_back(formats::leaf("JUNK",{0x6c}));
    project::Document path(std::move(root));
    const auto original=path.bytes();
    std::size_t auxiliary=SIZE_MAX;
    path.apply("Prepare Send",[&](auto& root){
        auxiliary=dm::addAudioPathBuffer(root,2,true);
        dm::setAudioPathBufferLevels(root,0,-600,-10000);
        dm::setAudioPathBufferLevels(root,auxiliary,0,-10000);
        dm::addAudioPathReverb(root,0);
        dm::addAudioPathSend(root,0,auxiliary,-600);
        dm::moveAudioPathEffect(root,0,1,0);
        auto route=dm::inspectAudioPath(root).ports.front().routes.front();route.count=1;
        dm::setAudioPathRoute(root,0,0,route);
    });
    const auto view=dm::inspectAudioPath(path.root());
    const auto& native=path.root().find("LIST","pcsl")->children[0].find("LIST","pchl")->children[0];
    check(view.buffers[0].id!=dm::stereoBufferId&&view.ports[0].routes[0].buffers==std::vector<std::size_t>{0}&&
        view.buffers[0].effects[0].attenuation==-600&&view.buffers[0].effects[1].classId==dm::wavesReverbClass&&
        native.padding==0x88&&std::equal(native.data.end()-3,native.data.end(),std::array<std::uint8_t,3>{0xa1,0xb2,0xc3}.begin())&&
        path.root().find("JUNK")->data.front()==0x6c,"AudioPath edit lost the native route, effect order, or opaque bytes");
    const auto authored=path.bytes();
    check(path.undo()&&path.bytes()==original&&path.redo()&&path.bytes()==authored,"AudioPath Undo/Redo changed unrelated bytes");
    rejects([&]{path.apply("Delete used bus",[&](auto& root){dm::deleteAudioPathBuffer(root,auxiliary);});});
    rejects([&]{path.apply("Add self Send",[&](auto& root){dm::addAudioPathSend(root,auxiliary,auxiliary,0);});});
    rejects([&]{path.apply("Port too small",[&](auto& root){dm::setAudioPathPortRange(root,0,3,10);});});
    check(path.bytes()==authored,"Rejected AudioPath edit changed the document");
    path.save(folder.path/"Send Studio.aup");
    auto restored=project::Document::load(path.path());
    check(restored.bytes()==authored,"Native AudioPath did not reopen byte for byte");
    auto insertion=restored.root();
    dm::insertAudioPathEffect(insertion,0,1,dm::fileOutputClass,"Buffer Take");
    dm::setAudioPathEffectName(insertion,0,1,"Dry Take");
    const auto inserted=dm::inspectAudioPath(formats::Chunk::parse(insertion.encode()));
    const auto& effectChain=inserted.buffers[0].effects;
    check(effectChain.size()==3&&effectChain[0].classId==dm::audioSendClass&&
        effectChain[1].classId==dm::fileOutputClass&&effectChain[1].name=="Dry Take"&&!effectChain[1].nativeState&&
        effectChain[2].classId==dm::wavesReverbClass&&insertion.find("JUNK")->data.front()==0x6c,
        "FileOutput insertion did not preserve effect order, name, or unrelated data");
    const auto beforeReject=insertion.encode();
    rejects([&]{dm::insertAudioPathEffect(insertion,0,0,dm::fileOutputClass,"Duplicate");});
    check(insertion.encode()==beforeReject,"Duplicate FileOutput changed the AudioPath");
    auto localBuffer=restored.root();
    auto position=std::find_if(localBuffer.children.begin(),localBuffer.children.end(),[](const auto& item){return item.type=="dbfl";});
    auto relocated=std::move(*position);localBuffer.children.erase(position);
    localBuffer.find("LIST","pcsl")->children[0].children.push_back(std::move(relocated));
    check(dm::inspectAudioPath(localBuffer).ports[0].routes[0].buffers==std::vector<std::size_t>{1},
        "AudioPath did not resolve a port-local DSBC");

    auto dls=dm::newDls("Send PCM");
    const auto wave=dm::appendDlsWave(dls,dm::newPcmWave("Constant",8000,std::vector<float>(512,.25f)));
    dm::appendDlsInstrument(dls,0,0,"Source",wave);dm::setDlsEnvelope(dls,0,0,{0,0,1,0});
    auto band=dm::newBand("Send Band",false);
    dm::BandInstrument instrument;instrument.flags=0x63;instrument.pan=0;instrument.volume=127;
    dm::insertBandInstrument(band,instrument);dm::assignBandCollection(band,0,dls,0);
    auto source=dm::newSegment("Send Arrangement");
    dm::setSegmentSettings(source,{384});dm::insertNote(source,2,{0,48,0,60,127});
    dm::setBandEvent(source,3,0,0,0,band);
    dm::setEmbeddedAudioPath(source,&restored.root());
    auto document=project::Document(std::move(source));document.save(folder.path/"Send Arrangement.sgp");
    project::Document sounds(std::move(dls));
    auto defaultPath=dm::newAudioPath("Muted Default");dm::setAudioPathBufferLevels(defaultPath,0,-10000,0);
    desktop::AudioExportRequest request{document.snapshot(),{sounds.snapshot()},0,384,8000,folder.path/"Send.wav",{},defaultPath};
    check(desktop::exportAudio(request),"Embedded AudioPath could not render");
    const auto output=formats::Chunk::parse(formats::readFile(request.destination));const auto& pcm=output.find("data")->data;
    const auto expected=std::lround(std::tanh(.25*.3*.45*2*std::pow(10.,-.3))*32768);
    check(pcm.size()==2000*4&&formats::readSigned16(pcm,0)==expected&&formats::readSigned16(pcm,2)==0&&
        formats::readSigned16(pcm,280*4)!=0,"Embedded path priority, volume, pan, or tail was lost");
    request.begin=52;request.end=290;request.destination=folder.path/"Send Range.wav";
    check(desktop::exportAudio(request),"AudioPath range could not render");
    const auto part=formats::Chunk::parse(formats::readFile(request.destination));const auto& range=part.find("data")->data;
    check(std::equal(range.begin(),range.end(),pcm.begin()+271*4,pcm.begin()+1510*4),"Range export lost the effect's pre-roll");
    auto legacy=document.root();
    auto& header=legacy.find("segh")->data;
    formats::put32(header,20,formats::read32(header,20)&~dm::triggerUseAudioPath);
    check(dm::enabledEmbeddedAudioPath(legacy)!=nullptr,"Earlier Mac Segments lost their embedded AudioPath");
    dm::setEmbeddedAudioPathEnabled(legacy,false);
    auto reopened=formats::Chunk::parse(legacy.encode());
    check(!dm::enabledEmbeddedAudioPath(reopened)&&dm::embeddedAudioPath(reopened)->encode()==authored,
        "Disabling an embedded AudioPath did not survive reopening or changed the embedded data");
    request.source=project::Document(std::move(reopened)).snapshot();
    request.destination=folder.path/"Disabled.wav";
    check(desktop::exportAudio(request),"Disabled AudioPath could not render with the default");
    const auto disabled=formats::Chunk::parse(formats::readFile(request.destination));
    check(std::ranges::all_of(disabled.find("data")->data,[](auto b){return b==0;}),
        "Disabled embedded AudioPath still overrode the default");
    dm::setEmbeddedAudioPathEnabled(legacy,true);
    check(dm::enabledEmbeddedAudioPath(legacy)&&
        (formats::read32(legacy.find("segh")->data,20)&dm::triggerUseAudioPath),
        "Re-enabling the embedded AudioPath did not set the native flag");
    document.apply("Use default",[](auto& root){dm::setEmbeddedAudioPath(root,nullptr);});
    request.source=document.snapshot();request.destination=folder.path/"Mute.wav";
    check(desktop::exportAudio(request),"Default AudioPath could not render");
    const auto muted=formats::Chunk::parse(formats::readFile(request.destination));const auto& silent=muted.find("data")->data;
    check(std::none_of(silent.begin(),silent.end(),[](auto b){return b!=0;})&&restored.bytes()==authored,
        "Default route did not apply after the independent embedded copy was removed");

    const std::vector<std::uint32_t> stereo{dm::audioBusLeft,dm::audioBusRight},right{dm::audioBusRight};
    auto busPath=dm::newAudioPath("Synth Buses");
    const auto standard=busPath.encode();
    dm::setAudioPathBufferBuses(busPath,0,2,stereo);
    check(busPath.encode()==standard,"Confirming default buses converted the standard buffer");
    dm::setAudioPathBufferBuses(busPath,0,2,right);
    auto edited=dm::inspectAudioPath(busPath);
    check(edited.buffers[0].buses==right&&edited.buffers[0].id!=dm::stereoBufferId&&
        edited.ports[0].routes[0].buffers==std::vector<std::size_t>{0},"Bus edit broke the standard buffer's route");
    const auto rightPath=busPath.encode();
    rejects([&]{dm::setAudioPathBufferBuses(busPath,0,2,{dm::audioBusRight,dm::audioBusRight});});
    rejects([&]{dm::setAudioPathBufferBuses(busPath,0,1,stereo);});
    rejects([&]{dm::setAudioPathBufferBuses(busPath,0,2,{dm::audioBusReverbSend});});
    check(busPath.encode()==rightPath,"Rejected synth buses changed the AudioPath");

    document.apply("Pan the source off-center",[](auto& root){
        auto& sourceBand=dm::bandAt(root,{3,0});
        auto patch=dm::inspectBand(sourceBand).instruments.front();patch.pan=32;
        dm::changeBandInstrument(sourceBand,0,patch);
    });
    request.source=document.snapshot();request.begin=0;request.end=384;
    const auto renderBuses=[&](unsigned channels,const std::vector<std::uint32_t>& buses){
        dm::setAudioPathBufferBuses(busPath,0,channels,buses);
        request.defaultAudioPath=formats::Chunk::parse(busPath.encode());
        request.destination=folder.path/"Buses.wav";
        check(desktop::exportAudio(request),"Edited synth buses could not render");
        const auto wave=formats::Chunk::parse(formats::readFile(request.destination));
        const auto& bytes=wave.find("data")->data;
        return std::pair(formats::readSigned16(bytes,0),formats::readSigned16(bytes,2));
    };
    const auto [leftPcm,rightPcm]=renderBuses(2,stereo);
    check(leftPcm>rightPcm&&rightPcm>0,"The stereo test source did not distinguish its channels");
    check(renderBuses(2,{dm::audioBusLeft})==std::pair(leftPcm,std::int16_t{0})&&
        renderBuses(2,right)==std::pair(std::int16_t{0},rightPcm)&&
        renderBuses(2,{dm::audioBusRight,dm::audioBusLeft})==std::pair(rightPcm,leftPcm),
        "The ordered synth bus assignment did not reach the audio renderer");
    const auto [monoLeft,monoRight]=renderBuses(1,{dm::audioBusLeft});
    check(monoLeft==monoRight&&monoLeft>rightPcm&&monoLeft<leftPcm,"Mono did not fold the two source channels");
}
void dlsTransportConditions(){
    Folder folder;
    auto dls=dm::newDls("Rate-dependent Collection");
    dm::appendDlsWave(dls,dm::newPcmWave("48 kHz",48000,std::vector<float>(4096,.25f)));
    dm::appendDlsWave(dls,dm::newPcmWave("Other rate",48000,std::vector<float>(4096,-.5f)));
    dm::appendDlsInstrument(dls,0,0,"Conditional instrument",0);
    dm::appendDlsRegion(dls,0,1);
    dm::appendDlsRegion(dls,0,0);
    dm::setDlsEnvelope(dls,0,0,{0,0,1,0});
    formats::Bytes at48000(26);
    formats::put16(at48000,0,0x11);
    formats::putGuid(at48000,2,dm::dlsSamplePlaybackRate);
    formats::put16(at48000,18,0x10);
    formats::put32(at48000,20,48000);
    formats::put16(at48000,24,0x0e);
    auto otherRate=at48000;
    otherRate.insert(otherRate.end(),{0x0f,0});
    formats::Bytes unknownQuery(18,0xff);
    formats::put16(unknownQuery,0,0x11);
    auto& regions=dls.find("LIST","lins")->children.front().find("LIST","lrgn")->children;
    regions[0].children.push_back(formats::leaf("cdl ",at48000));
    regions[1].children.push_back(formats::leaf("cdl ",otherRate));
    regions[2].children.push_back(formats::leaf("cdl ",unknownQuery));
    project::Document collection(std::move(dls));
    const auto original=collection.bytes();

    auto cue=dm::newSegment("Condition Cue");
    dm::setSegmentSettings(cue,{1536});dm::setInitialTempo(cue,120);
    dm::insertNote(cue,2,{0,384,0,60,127});
    auto& band=dm::bandAt(cue,{3,0});
    auto patch=dm::inspectBand(band).instruments.front();patch.flags=0x63;patch.pan=64;patch.volume=127;
    dm::changeBandInstrument(band,0,patch);
    dm::assignBandCollection(band,0,collection.root(),0);
    project::Document child(cue);
    auto scriptRoot=dm::newScript("Conditions");
    dm::setScriptSource(scriptRoot,"Sub PlayCue()\nCue.Play IsSecondary\nEnd Sub\n");
    dm::appendContainedCopy(*scriptRoot.find("RIFF","DMCN"),cue,"Cue");
    project::Document script(std::move(scriptRoot));

    auto referencedRoot=dm::newSegment("Referenced Cue");
    dm::setSegmentSettings(referencedRoot,{3072});dm::setInitialTempo(referencedRoot,120);
    const auto trigger=dm::addTrack(referencedRoot,dm::TrackType::segmentRefs);
    dm::setSegmentTrigger(referencedRoot,trigger,{}, {384,384,dm::triggerSecondary,0,
        dm::SegmentTriggerReference{dm::objectIdentity(cue),{},"Condition Cue"},{},{}});
    project::Document parent(std::move(referencedRoot));
    auto scriptedRoot=dm::newSegment("Scripted Cue");
    dm::setSegmentSettings(scriptedRoot,{3072});dm::setInitialTempo(scriptedRoot,120);
    const auto scriptTrack=dm::addTrack(scriptedRoot,dm::TrackType::scripts);
    dm::setScriptTrackEvent(scriptedRoot,scriptTrack,{}, {384,384,dm::scriptAtTime,
        dm::ObjectDescriptor{dm::objectIdentity(script.root()),{},"Conditions"},"PlayCue",{}});
    project::Document scripted(std::move(scriptedRoot));
    const auto catalog=std::vector{collection.snapshot(),child.snapshot(),script.snapshot()};

    const auto at48=desktop::prepareSegment(child.snapshot(),catalog,{},{},nullptr,48000);
    check(at48.playback.routes.size()==1&&at48.playback.samples.size()==1&&
        at48.playback.samples.front().sharedPcm->front()>.2f&&!at48.notices.empty(),
        "Transport did not select the matching Region and report the unresolved one");
    const auto withoutRate=desktop::prepareSegment(child.snapshot(),catalog);
    check(withoutRate.playback.samples.empty()&&withoutRate.playback.routes.size()==1,
        "Unresolved conditions incorrectly removed the DLS route or added samples");
    const auto render=[&](const project::Document& doc,desktop::PlaybackCatalog assets,double rate){
        const auto destination=folder.path/"Conditions.wav";
        check(desktop::exportAudio({doc.snapshot(),std::vector(assets.begin(),assets.end()),0,doc.segment().length,rate,destination}),
            "Condition WAV export failed");
        return formats::Chunk::parse(formats::readFile(destination)).find("data")->data;
    };
    const auto verifySign=[&](const project::Document& doc,double rate,bool positive){
        const auto pcm=render(doc,catalog,rate);
        std::int16_t peak=0;
        for(std::size_t offset=0;offset<pcm.size();offset+=2){
            const auto value=formats::readSigned16(pcm,offset);
            check(positive?value>=0:value<=0,"A mismatched DLS Region reached the WAV");
            if(std::abs(value)>std::abs(peak))peak=value;
        }
        check(std::abs(peak)>100,"The matched DLS Region did not play");
    };
    verifySign(child,48000,true);
    verifySign(parent,44100,false);
    verifySign(scripted,44100,false);
    auto excluded=collection.root();
    excluded.children.push_back(formats::leaf("cdl ",otherRate));
    project::Document disabled(std::move(excluded));
    const auto disabledCatalog=std::vector{disabled.snapshot()};
    const auto muted=render(child,disabledCatalog,48000);
    check(std::none_of(muted.begin(),muted.end(),[](auto byte){return byte!=0;})&&collection.bytes()==original,
        "The excluded DLS collection fell back to the synth or the source bytes changed");
}
void containerToolGraph(){
    Folder folder;
    auto dls=dm::newDls("Scoped Collection");
    const auto low=dm::appendDlsWave(dls,dm::newPcmWave("Quiet",8000,std::vector<float>(2048,.20f)));
    const auto high=dm::appendDlsWave(dls,dm::newPcmWave("Loud",8000,std::vector<float>(2048,.60f)));
    dm::appendDlsInstrument(dls,0,0,"Split",low);
    dm::appendDlsRegion(dls,0,high);
    const auto regions=dm::inspectDls(dls).regions;
    auto quiet=regions[0],loud=regions[1];quiet.velocityHigh=16;loud.velocityLow=17;
    dm::changeDlsRegion(dls,0,0,quiet);dm::changeDlsRegion(dls,0,1,loud);
    dm::setDlsEnvelope(dls,0,{}, {0,0,1,0});
    auto band=dm::newBand("Scoped Band",false);
    dm::BandInstrument instrument;instrument.flags=0x63;instrument.pan=64;instrument.volume=127;
    dm::insertBandInstrument(band,instrument);dm::assignBandCollection(band,0,dls,0);
    auto source=dm::newSegment("Alias Segment");
    dm::setSegmentSettings(source,{768});dm::insertNote(source,2,{0,384,0,60,52});
    dm::setBandEvent(source,3,0,0,0,band);
    auto graph=dm::newToolGraph("Velocity order");
    dm::appendVelocityTool(graph);
    dm::appendTool(graph,dm::newGuid(),{2},formats::leaf("data",{0xee}));
    dm::appendVelocityTool(graph,{0});
    dm::setVelocityToolGain(graph,0,.5f);dm::setVelocityToolGain(graph,2,.63f);
    auto& rows=graph.find("LIST","toll")->children;
    auto& header=rows[2].find("tolh")->data;
    header.insert(header.end(),{0x13,0x37});
    dm::setToolChannels(graph,2,{0,4});
    check(header[header.size()-2]==0x13&&header.back()==0x37,"Tool edit lost the original header suffix");
    rows.insert(rows.begin()+1,formats::leaf("junk",{0x78}));
    dm::setEmbeddedToolGraph(source,graph);

    auto container=dm::newContainer("Aliases");
    dm::appendContainedCopy(container,source,"Main");
    dm::appendContainedCopy(container,dls,"Samples");
    dm::setContainedProperties(container,1,"Samples",true,false);
    dm::setContainerNoLoads(container,true);
    auto missing=dm::newSegment("Unavailable");
    dm::appendContainedLink(container,missing,"Missing.sgp","Unused");
    rejects([&]{dm::appendContainedCopy(container,source,"main");});
    auto duplicate=container;
    auto& entries=duplicate.find("LIST","cosl")->children;
    entries[2].find("coba")->data=formats::utf16le("mAIN");
    const project::Document duplicateDocument(std::move(duplicate));
    rejects([&]{desktop::prepareContainerAlias(duplicateDocument.snapshot(),"Main",{});});
    project::Document document(container);
    document.save(folder.path/"Aliases.cop");
    auto restored=project::Document::load(document.path());
    const auto stored=dm::inspectContainer(restored.root());
    check(document.bytes()==restored.bytes()&&stored.flags&dm::containerNoLoads&&
        stored.objects.size()==3&&(stored.objects[1].flags&dm::containedKeep)&&stored.objects[2].referenceAtRuntime,
        "Container membership flags or storage did not survive the file");
    auto alias=desktop::prepareContainerAlias(restored.snapshot(),"mAiN",{});
    check(alias.playback.authoredStart==0&&alias.playback.samples.size()==2&&alias.playback.velocityTools.size()==2&&
        alias.playback.velocityTools[0].neutral==.5f&&alias.playback.velocityTools[1].neutral==.63f&&
        alias.notices.size()==1&&alias.notices.front().find("bypassed")!=std::string::npos&&alias.externalFiles.empty(),
        "Alias did not load scoped DLS and ordered Tools independently of the missing link");
    rejects([&]{desktop::prepareContainerAlias(restored.snapshot(),"Unused",{});});
    project::ContainerResolver resolver({});
    auto embedded=resolver.alias(restored.snapshot(),"MAIN");
    check(embedded.path()==restored.path()&&embedded.kind()==dm::Kind::segment,
        "Embedded alias did not retain its document reference base");

    auto local=dm::newContainer("Resources");
    dm::appendContainedCopy(local,dls,"Samples");
    dm::setEmbeddedContainer(source,local);
    project::Document authored(source);
    authored.save(folder.path/"Sequence.sgp");
    const auto render=[&](const char* name){
        desktop::AudioExportRequest request{authored.snapshot(),{},0,768,8000,folder.path/name};
        check(desktop::exportAudio(request),"Container/ToolGraph audio export failed");
        const auto wav=formats::Chunk::parse(formats::readFile(request.destination));
        return wav.find("data")->data;
    };
    const auto original=render("Original.wav");
    check(formats::readSigned16(original,0)>0,"The embedded DLS did not render");
    authored.apply("Move",[&](auto& root){dm::moveTool(*root.find("RIFF","DMTG"),2,0);});
    const auto changed=render("Moved.wav");
    check(formats::readSigned16(changed,0)>2*formats::readSigned16(original,0),
        "Moving the Velocity Tools did not select the other DLS velocity Region");
    const auto* moved=authored.root().find("RIFF","DMTG");
    check(moved->find("LIST","toll")->children[1].data==formats::Bytes{0x78}&&
        dm::inspectToolGraph(*moved)[0].index==0,"Reorder lost an opaque chunk or Tool index");
    check(authored.undo()&&render("Undo.wav")==original&&authored.redo()&&render("Redo.wav")==changed,
        "Undo and Redo did not restore the audible Tool order");

    authored.apply("Automation",[](auto& root){
        const auto track=dm::addTrack(root,dm::TrackType::parameters);
        const auto address=dm::addVelocityTarget(root,track,0);
        dm::setParamCurve(root,address,{}, {0,384,.2f,.2f,music::ParameterShape::jump,0});
        auto& path=*root.find("RIFF","DMAP");
        auto& tools=*path.find("RIFF","DMTG");
        dm::appendVelocityTool(tools);
        const auto before=dm::inspectToolGraph(tools);
        dm::moveTool(tools,0,1);
        const auto after=dm::inspectToolGraph(tools);
        constexpr std::array<std::size_t,2> order{1,0};
        dm::remapToolTargets(root,dm::paramAudioPathTool,before,after,order);
    });
    const auto automated=desktop::prepareSegment(authored.snapshot(),{});
    check(automated.playback.velocityTools.size()==4&&automated.playback.velocityTools[2].envelopes.empty()&&
        automated.playback.velocityTools[3].envelopes.size()==1,"AudioPath stage or native Tool occurrence was lost");
    const auto before=authored.bytes();
    rejects([&]{authored.apply("Remove automated Tool",[](auto& root){
        auto& graph=*root.find("RIFF","DMAP")->find("RIFF","DMTG");
        const auto previous=dm::inspectToolGraph(graph);
        dm::removeTool(graph,1);
        constexpr std::array<std::size_t,1> order{0};
        dm::remapToolTargets(root,dm::paramAudioPathTool,previous,dm::inspectToolGraph(graph),order);
    });});
    check(before==authored.bytes(),"Rejected Tool removal changed the document");
    rejects([&]{authored.apply("Turn off automated Tool",[](auto& root){
        auto& graph=*root.find("RIFF","DMAP")->find("RIFF","DMTG");
        const auto previous=dm::inspectToolGraph(graph);
        dm::setToolChannels(graph,1,{},false);
        constexpr std::array<std::size_t,2> order{0,1};
        dm::remapToolTargets(root,dm::paramAudioPathTool,previous,dm::inspectToolGraph(graph),order);
    });});
    check(before==authored.bytes(),"Rejected Tool disconnection changed the document");

    auto designGraph=graph;
    dm::setToolPChannelGroups(designGraph,{{0,1},{4}});
    dm::setToolChannels(designGraph,0,{},false);
    dm::setToolName(designGraph,0,"First");
    dm::moveTool(designGraph,0,2);
    const auto rereadGraph=formats::Chunk::parse(designGraph.encode());
    const auto designTools=dm::inspectToolGraph(rereadGraph);
    check(designTools[2].name=="First"&&!designTools[2].enabled&&designTools[2].channels.empty()&&
        designTools[0].payload->data==formats::Bytes{0xee}&&
        dm::toolPChannelGroups(rereadGraph,designTools)==dm::ToolPChannelGroups{{0,1},{4},{2}},
        "Graph groups or Tool design state lost data on reorder or reload");
    auto disabledSegment=source;
    dm::setEmbeddedToolGraph(disabledSegment,rereadGraph);
    project::Document disabled(disabledSegment);
    const auto preparedDisabled=desktop::prepareSegment(disabled.snapshot(),{});
    check(preparedDisabled.playback.velocityTools.size()==1&&
        preparedDisabled.playback.velocityTools[0].neutral==.63f&&preparedDisabled.notices.size()==1,
        "A Tool with no assignments ran on every PChannel");

    const auto externalPath=folder.path/"External.dlp";
    const auto dlsBytes=dls.encode();
    formats::writeFileAtomic(externalPath,dlsBytes);
    authored.apply("Link instead of embed",[&](auto& root){
        auto linked=dm::newContainer("Linked collection");
        dm::appendContainedLink(linked,dls,"External.dlp","Samples");
        dm::setEmbeddedContainer(root,linked);
    });
    const auto linked=desktop::prepareSegment(authored.snapshot(),{});
    check(linked.externalFiles==std::vector{std::filesystem::weakly_canonical(externalPath)}&&
        linked.playback.samples.size()==2,"External Container dependency was not reported to export");
    desktop::AudioExportRequest overwrite{authored.snapshot(),{},0,768,8000,externalPath};
    rejects([&]{desktop::exportAudio(overwrite);});
    check(formats::readFile(externalPath)==dlsBytes,"Export overwrote a Container dependency");

    const auto runtimeFolder=folder.path/"export";
    std::filesystem::create_directory(runtimeFolder);
    const auto runtimeFile=runtimeFolder/"Set.con";
    authored.save(folder.path/"Sequence.sgp");
    project::Document reference(dm::newSegment("Other Segment"));
    reference.save(folder.path/"Other.sgp");
    project::Document design(dm::newContainer("Set"),true);
    design.save(folder.path/"Set.cop");
    design.apply("Add/Remove Files",[&](auto& root){
        project::addContainerDesignLink(root,design,authored,false);
        project::addContainerDesignLink(root,design,reference,true);
        dm::setContainedProperties(root,1,"Other",true,true);
        root.find("LIST","cosl")->children[0].children.push_back(formats::leaf("unkn",{0x89}));
    });
    const auto designBytes=design.bytes();
    rejects([&]{design.apply("Duplicate",[&](auto& root){project::addContainerDesignLink(root,design,authored,false);});});
    auto scriptOwner=project::Document(dm::newScript("Script"));
    scriptOwner.apply("Content",[&](auto& root){
        project::addContainerDesignLink(*root.find("RIFF","DMCN"),scriptOwner,reference,false);
        rejects([&]{project::addContainerDesignLink(*root.find("RIFF","DMCN"),scriptOwner,reference,true);});
    });
    check(dm::inspectContainer(*scriptOwner.root().find("RIFF","DMCN")).objects[0].alias=="Other_Segment",
        "Script Content default was not a callable identifier");
    const std::array catalog{authored.snapshot(),reference.snapshot()};
    const auto runtime=project::runtimeContainer(design.snapshot(),catalog,runtimeFile);
    const auto runtimeView=dm::inspectContainer(runtime);
    const auto designView=dm::inspectContainer(design.root());
    check(design.bytes()==designBytes&&designView.objects[0].reference&&!designView.objects[0].referenceAtRuntime&&
        runtimeView.objects[0].payload&&!runtimeView.objects[0].referenceAtRuntime&&runtimeView.objects[1].reference&&
        runtimeView.objects[1].referenceAtRuntime&&(runtimeView.objects[1].flags&dm::containedKeep)&&
        runtimeView.objects[1].reference->filename=="../Other.sgp"&&
        runtime.find("LIST","cosl")->children[0].find("unkn")->data==formats::Bytes{0x89}&&
        !runtime.find("LIST","cosl")->children[0].find("cobu"),"Runtime assembly changed the source or lost storage, flags, or opaque data");
    rejects([&]{project::runtimeContainer(design.snapshot(),catalog,externalPath);});
    formats::writeFileAtomic(runtimeFile,runtime.encode());
    std::filesystem::rename(authored.path(),folder.path/"Detached.sgp");
    const auto reloaded=project::Document::load(runtimeFile);
    const auto assembled=desktop::prepareContainerAlias(reloaded.snapshot(),"Alias Segment",{});
    check(assembled.playback.samples.size()==2&&assembled.externalFiles==std::vector{std::filesystem::weakly_canonical(externalPath)},
        "Runtime embedded Segment lost its rebased DLS link");
    project::ContainerResolver runtimeResolver({});
    check(std::filesystem::equivalent(runtimeResolver.alias(reloaded.snapshot(),"Other").path(),reference.path()),
        "Runtime external reference did not resolve");
    rejects([&]{project::runtimeContainer(design.snapshot(),{},runtimeFile);});
    check(formats::readFile(runtimeFile)==runtime.encode()&&design.bytes()==designBytes,"Missing source damaged runtime or design data");
}
void scriptDocument(){
    Folder folder;
    auto root=dm::newScript("Script Ω");
    auto& header=root.find("schd")->data;
    formats::put32(header,0,0x400);
    header.push_back(0xe5);
    root.children.push_back(formats::leaf("junk",{0xd7}));
    dm::setScriptProperties(root,"Script 日本","VBScript",true,true);
    auto& resources=*root.find("RIFF","DMCN");
    dm::appendContainedCopy(resources,dm::newSegment("Scene"),"Scene");
    const auto resourcesBefore=resources.encode();
    project::Document source(std::move(root),true);
    const auto before=source.bytes();
    const std::string code="Dim Count\r\nCount = 7\r\nSub CallScene()\r\nTrace \"日本 🎵\"\r\nEnd Sub\r\n";
    source.apply("Source",[&](auto& edit){dm::setScriptSource(edit,code);});
    const auto authored=source.bytes();
    check(source.undo()&&source.bytes()==before&&source.redo()&&source.bytes()==authored,"Script source did not have document history");
    source.save(folder.path/"Script.spp");
    const auto restored=project::Document::load(source.path());
    const auto info=dm::inspectScript(restored.root());
    check(info.language=="VBScript"&&info.flags==0x403&&info.source==code&&
        restored.root().find("schd")->data.back()==0xe5&&restored.root().find("junk")->data==formats::Bytes{0xd7}&&
        restored.root().find("RIFF","DMCN")->encode()==resourcesBefore,"Script editing lost native metadata, Unicode, or dependencies");
    auto external=restored.root();
    auto reference=formats::Bytes(20);
    formats::put32(reference,16,16);
    *external.find("scsr")=formats::container("LIST","DMRF",{formats::leaf("refh",reference),
        formats::leaf("file",formats::utf16le("日本.vbs"))});
    project::Document linked(external);
    check(!dm::inspectScript(linked.root()).source&&dm::inspectScript(linked.root()).sourceFile=="日本.vbs",
        "External source was not retained");
    linked.apply("Adopt",[&](auto& edit){dm::setScriptSource(edit,code);});
    check(dm::inspectScript(linked.root()).source==code&&!linked.root().find("LIST","DMRF")&&
        linked.undo()&&linked.bytes()==external.encode(),"Explicit source adoption lost the external reference on Undo");
    rejects([&]{linked.apply("Corrupt",[](auto& edit){edit.children.push_back(formats::leaf("scsr",formats::utf16le("junk")));});});
    check(linked.bytes()==external.encode(),"Invalid source representation changed the Script");
}
void scriptSession(){
    const std::string code=R"(Option Explicit
Dim Score, Primary, Overlay, PrimaryActive, Text
Const StepSize = 5
Score = 7
Sub Bump()
    Score = Score + StepSize
End Sub
Sub StartScene()
    Scene.Load
    Set Primary = Scene.Play()
    Set Overlay = Birds.Play(IsSecondary + AtBeat)
    Call Bump()
    Text = "鳥 ""Song"""
    Trace Text & " " & Score
End Sub
Sub CheckScene()
    If IsObject(Primary) Then
        PrimaryActive = Primary.IsPlaying
    Else
        PrimaryActive = False
    End If
End Sub
Sub StopOverlay()
    Overlay.Stop AtImmediate
End Sub
Sub Broken()
    Score = 33
    Scene.Play
    Score = 1 / 0
End Sub
Sub Unsupported()
    If False Then
        MsgBox "never execute"
    End If
End Sub
Sub Unknown()
    Birds.Play IsSecondary + UnknownFlag
End Sub
Sub StopSceneByAlias()
    Scene.Stop AtImmediate
    PrimaryActive = Primary.IsPlaying
End Sub
)";
    project::ScriptSession session("VBScript",code);
    check(session.routines().size()==8&&!session.routines()[5].issue.empty()&&!session.routines()[5].syntaxError,
        "Valid but unsupported VBScript was reported as a syntax error");
    const auto& declared=session.declaredVariables();
    check(!session.initialized()&&session.variables().empty()&&declared.size()==5&&
        declared.at("score").name=="Score"&&std::holds_alternative<std::monostate>(declared.at("score").value),
        "Showing a Script's declared variables should not execute the initializer");
    check(session.initialize().empty()&&std::get<double>(session.variables().at("score").value)==7,"Script initialization did not read source globals");
    session.setValue("score",37.);
    auto staged=session;
    const auto actions=staged.call("startSCENE");
    check(actions.size()==4&&actions[0].kind==project::ScriptActionKind::load&&actions[1].text=="Scene"&&!actions[1].secondary&&
        actions[2].text=="Birds"&&actions[2].secondary&&actions[2].boundary==project::ScriptBoundary::beat&&actions[3].text=="鳥 \"Song\" 42",
        "Script actions, native flags, routine dispatch, or Unicode Trace are wrong");
    check(std::get<double>(session.variables().at("score").value)==37,"Speculative Script execution affected the published session");
    session=std::move(staged);
    session.call("CheckScene",[&](auto handle){return handle==actions[1].instance;});
    check(std::get<bool>(session.variables().at("primaryactive").value),"Script did not query its Primary instance");
    const auto stop=session.call("StopOverlay");
    check(stop.size()==1&&stop[0].kind==project::ScriptActionKind::stop&&stop[0].instance==actions[2].instance,
        "Script could not stop its Secondary instance");
    try{session.call("Broken");throw std::logic_error("Expected ScriptError");}
    catch(const project::ScriptError& e){check(e.line()==29&&std::string_view(e.what()).find("Division by zero")!=std::string_view::npos,
        "Script error did not report the authored line");}
    check(std::get<double>(session.variables().at("score").value)==42,"Failed Script call committed its assignments");
    const auto stopAlias=session.call("StopSceneByAlias",[](auto){return true;});
    check(stopAlias.size()==1&&stopAlias[0].text=="Scene"&&
        !std::get<bool>(session.variables().at("primaryactive").value),"Alias Stop did not update the Script's view of its instance");
    rejects([&]{session.call("Unsupported");});
    rejects([&]{session.call("Unknown");});
    project::ScriptSession introScript("VBScript",R"(Sub StartIntro()
    Scene.Play(PlayIntro+AtBeat)
End Sub
Sub SecondaryIntro()
    Scene.Play(PlayIntro+IsSecondary)
End Sub
Sub MarkedIntro()
    Scene.Play(PlayIntro+AtMarker+NoCutoff)
End Sub
Sub ConflictingBoundary()
    Scene.Play(AtBeat+AtMarker)
End Sub
Sub Finish()
    Scene.Play(PlayEnd+AtMarker+NoCutoff)
    Scene.Stop(AtImmediate)
End Sub
Sub ConflictingTransition()
    Scene.Play(PlayEnd+PlayIntro)
End Sub
)");
    introScript.initialize();
    const auto intro=introScript.call("StartIntro");
    check(intro.size()==1&&intro.front().intro&&!intro.front().secondary&&
        intro.front().boundary==project::ScriptBoundary::beat,"PlayIntro did not preserve the Script launch boundary");
    const auto marked=introScript.call("MarkedIntro");
    check(marked.size()==1&&marked.front().intro&&marked.front().noCutoff&&
        marked.front().boundary==project::ScriptBoundary::playMarker,"FarmMusic flags did not reach the playback host");
    const auto finish=introScript.call("Finish");
    check(finish.size()==2&&finish.front().ending&&!finish.front().intro&&finish.front().noCutoff&&
        finish.front().boundary==project::ScriptBoundary::playMarker&&finish.back().kind==project::ScriptActionKind::stop&&
        finish.back().text=="Scene","PlayEnd and the destination Stop were not delivered");
    rejects([&]{introScript.call("SecondaryIntro");});
    rejects([&]{introScript.call("ConflictingBoundary");});
    rejects([&]{introScript.call("ConflictingTransition");});
    rejects([&]{project::ScriptSession("JScript",code);});
    project::ScriptSession audioScript("AudioVBScript","Sub ManualTrace\nTrace \"designer\"\nEnd Sub\n");
    check(audioScript.initialize().empty(),"AudioVBScript initialization emitted an unexpected action");
    const auto audioTrace=audioScript.call("ManualTrace");
    check(audioTrace.size()==1&&audioTrace.front().kind==project::ScriptActionKind::trace&&
        audioTrace.front().text=="designer","AudioVBScript did not execute the supported Trace statement");
    const auto chainedIf=R"(Dim PlayFlag
Sub dmAllStop
    If PlayFlag = 1 Then
        BGNight.stop
    ElseIf PlayFlag = 2 Then
        BGPredawn.stop
    ElseIf PlayFlag = 3 Then
        BGDawn.stop
    End If
End Sub
Sub Choose
    If PlayFlag = 1 Then
        Trace "first"
    ElseIf PlayFlag = 2 Then
        If PlayFlag = 2 Then
            Trace "nested"
        End If
    Else
        Trace "fallback"
    End If
End Sub
Sub SkipLaterCondition
    If 1 = 1 Then
        Trace "selected"
    ElseIf 1 / 0 Then
        Trace "unreachable"
    End If
End Sub
)";
    for(const auto* language:{"AudioVBScript","VBScript"}){
        project::ScriptSession branchScript(language,chainedIf);
        check(!branchScript.firstSyntaxError()&&branchScript.initialize().empty(),
            "A multiline ElseIf did not compile");
        check(branchScript.canAffectAudio("dmAllStop"),"Playback analysis missed Stop inside ElseIf");
        constexpr std::array aliases{"BGNight","BGPredawn","BGDawn"};
        for(std::size_t index=0;index<aliases.size();++index){
            branchScript.setValue("PlayFlag",static_cast<double>(index+1));
            const auto actions=branchScript.call("dmAllStop");
            check(actions.size()==1&&actions.front().kind==project::ScriptActionKind::stop&&
                actions.front().text==aliases[index],"ElseIf stopped the wrong Segment");
        }
        branchScript.setValue("PlayFlag",0.0);
        check(branchScript.call("dmAllStop").empty(),"ElseIf took a branch with no matching condition");
        const auto fallback=branchScript.call("Choose");
        check(fallback.size()==1&&fallback.front().text=="fallback","Else did not follow the last ElseIf");
        branchScript.setValue("PlayFlag",2.0);
        const auto nested=branchScript.call("Choose");
        check(nested.size()==1&&nested.front().text=="nested","Nested If inside ElseIf lost its End If");
        const auto selected=branchScript.call("SkipLaterCondition");
        check(selected.size()==1&&selected.front().text=="selected","ElseIf evaluated after a true condition");
    }
    const std::string selectSource=R"(Sub ManualTrace
    Select Case 1
        Case 2
            Trace "other branch"
        Case 0, 1
            Trace "VBScript branch"
        Case 1
            Trace "duplicate match"
        Case Else
            Trace "fallback"
    End Select
    Select Case "missing"
        Case "matched"
            Scene.Play
        Case Else
            Trace "fallback"
    End Select
End Sub
Sub Broken
    Select Case 1
        Case 1
            Trace "missing end"
End Sub
)";
    project::ScriptSession selectScript("VBScript",selectSource);
    check(selectScript.routines()[0].issue.empty()&&selectScript.routines()[1].syntaxError,
        "Select Case did not distinguish valid and unterminated blocks");
    check(selectScript.canAffectAudio("ManualTrace"),"Playback analysis missed an action inside Case");
    selectScript.initialize();
    const auto caseTrace=selectScript.call("ManualTrace");
    check(caseTrace.size()==2&&caseTrace[0].kind==project::ScriptActionKind::trace&&
        caseTrace[0].text=="VBScript branch"&&caseTrace[1].kind==project::ScriptActionKind::trace&&
        caseTrace[1].text=="fallback","Select Case did not use the first match and Case Else");
    const project::ScriptSession audioSelect("AudioVBScript",selectSource);
    check(audioSelect.routines()[0].syntaxError&&audioSelect.routines()[0].issue.starts_with("Line 2:"),
        "AudioVBScript did not report the Select Case line as a syntax error");
    check(audioSelect.firstSyntaxError()==&audioSelect.routines()[0]&&
        selectScript.firstSyntaxError()==&selectScript.routines()[1]&&!audioScript.firstSyntaxError(),
        "A Script session did not distinguish the first syntax error from a valid program");
    const auto& position=audioSelect.routines()[0].syntaxPosition;
    check(position&&position->line==2&&position->column==17&&position->token=="1",
        "AudioVBScript did not retain the Select Case selector position");
    const project::ScriptSession continuedSelect("AudioVBScript",
        "Sub ManualTrace\r\n  Select Case _\r\n       42\r\nEnd Sub\r\n");
    const auto& continuedPosition=continuedSelect.routines()[0].syntaxPosition;
    check(continuedPosition&&continuedPosition->line==3&&continuedPosition->column==8&&continuedPosition->token=="42",
        "Select Case diagnostics lost the selector position after a line continuation");
    rejects([&]{project::ScriptSession("VBScript","Const IsSecondary = 0").initialize();});
    session.reset();
    check(!session.initialized()&&session.variables().empty()&&session.routines().size()==8,
        "Reset did not clear runtime state while retaining the compiled source");
    check(session.initialize().empty()&&std::get<double>(session.variables().at("score").value)==7,"Reinitialization did not reset variables");
    const project::ScriptSession incomplete("VBScript","Sub Broken()\nTrace \"incomplete\" &\nEnd Sub\nSub Valid()\nEnd Sub\n");
    check(incomplete.routines().size()==2&&incomplete.routines()[0].syntaxError&&
        incomplete.routines()[0].issue.starts_with("Line 2:")&&!incomplete.routines()[1].syntaxError,
        "Incomplete routine expression did not retain its syntax error and line");
}
void scriptTrackDocument(){
    const music::MeterMap scriptMeter({{0,1,4,4},{3072,6,8,4}});
    const auto startBeat=[&](music::Tick time){return dm::scriptStartBeat(scriptMeter,time,3840);};
    check(startBeat(2687)==2304&&startBeat(2688)==3072&&startBeat(3071)==3072&&
        startBeat(3072)==3072&&startBeat(3263)==3072&&startBeat(3264)==3456&&startBeat(3839)==3456,
        "Script positions lost the signed half-beat boundary or the final in-segment beat");
    Folder folder;
    auto script=std::make_shared<project::Document>(dm::newScript("Timed"));
    script->apply("Source",[](auto& root){
        dm::setScriptSource(root,R"(Dim Count
Count = 0
Sub Bump()
    Count = Count + 1
    Trace "回数 " & Count
End Sub
Sub Fault()
    Count = 80
    Count = 1 / 0
End Sub
Sub Audio()
    Bird.Play IsSecondary
End Sub
)");
    });
    script->save(folder.path/"Timed.spp");
    auto segment=dm::newSegment("Timed Track");
    dm::setSegmentSettings(segment,{1536});
    dm::insertNote(segment,2,{0,768,0,60,96});
    const auto track=dm::addTrack(segment,dm::TrackType::scripts,2);
    dm::ScriptTrackEvent event{384,256,dm::scriptAtTime,
        dm::ObjectDescriptor{dm::objectIdentity(script->root()),"Timed.spp","Timed"},"Bump",{}};
    dm::setScriptTrackEvent(segment,track,{},event);
    event.time=576;event.logical=384;event.routine="Fault";
    dm::setScriptTrackEvent(segment,track,{},event);
    event.time=768;event.logical=512;event.routine="Bump";
    dm::setScriptTrackEvent(segment,track,{},event);
    const dm::ScriptTrackEvent placeholder{1024,768,dm::scriptPrepare,{},"",{}};
    const auto empty=dm::setScriptTrackEvent(segment,track,{},placeholder);
    check(dm::inspectSegment(segment).scripts[0].events.at(empty)==placeholder,"Script placeholder did not round-trip");
    auto unresolvedSegment=segment;
    auto unresolved=placeholder;
    unresolved.routine="TrackTrace";
    const auto unresolvedIndex=dm::setScriptTrackEvent(unresolvedSegment,track,{},unresolved);
    const auto persisted=formats::Chunk::parse(unresolvedSegment.encode());
    const auto& savedEntry=persisted.find("LIST","trkl")->children[track].find("LIST","scrt")
        ->find("LIST","scrl")->children.at(unresolvedIndex);
    check(dm::inspectSegment(persisted).scripts[0].events.at(unresolvedIndex)==unresolved&&
        !savedEntry.find("LIST","DMRF"),"A named unresolved Script routine did not round-trip without a reference");
    auto assigned=segment;
    event.time=placeholder.time;event.logical=placeholder.logical;
    dm::setScriptTrackEvent(assigned,track,empty,event);
    check(dm::inspectSegment(assigned).scripts[0].events.at(empty)==event,"Assigning a placeholder lost its placement");
    const music::MeterMap displayMeter({{0,6,8,4}});
    auto& list=assigned.find("LIST","trkl")->children[track].find("LIST","scrt")->find("LIST","scrl")->children;
    const auto opaque=formats::leaf("junk",{1,2,3,4});
    list.insert(list.begin()+1,opaque);
    event.time=384;event.routine="Moved";
    const auto movedIndex=dm::setScriptTrackEvent(assigned,track,empty,event,&displayMeter);
    const auto ordered=dm::inspectSegment(assigned).scripts[0].events;
    const auto& orderedList=assigned.find("LIST","trkl")->children[track]
        .find("LIST","scrt")->find("LIST","scrl")->children;
    check(movedIndex==1&&ordered[0].routine=="Bump"&&ordered[movedIndex]==event&&
        ordered[2].routine=="Fault"&&orderedList[1].encode()==opaque.encode(),
        "Moving a Script routine lost its new index, the same-time order or an opaque chunk");
    auto& events=segment.find("LIST","trkl")->children[track].find("LIST","scrt")->find("LIST","scrl")->children;
    auto& first=events.front();
    first.find("scrh")->data.push_back(0xee);
    first.children.push_back(formats::leaf("junk",{3,5,7}));
    first.children.back().padding=0x78;
    auto shifted=segment;
    const std::size_t shiftedIndices[]{0,empty};
    rejects([&]{dm::shiftScriptTrackEvents(shifted,track,shiftedIndices,512);});
    check(shifted.encode()==segment.encode(),"A rejected Script group move changed an earlier event");
    dm::shiftScriptTrackEvents(shifted,track,shiftedIndices,192);
    const auto movedGroup=dm::inspectSegment(shifted).scripts[0].events;
    check(movedGroup[0].time==576&&movedGroup[0].logical==448&&movedGroup[1].logical==384&&
        movedGroup[empty].time==1216&&movedGroup[empty].logical==960,
        "Script group move lost its selected positions or shifted an unselected event");
    dm::shiftScriptTrackEvents(shifted,track,shiftedIndices,-192);
    check(shifted.encode()==segment.encode(),"A Script group move lost opaque bytes or changed event order");
    auto dragInput=segment;
    auto near=dm::inspectSegment(segment).scripts.front().events[1];
    ++near.time;
    dm::setScriptTrackEvent(dragInput,track,{},near);
    const std::array<std::size_t,1> selection{0};
    for(const auto mode:{dm::ScriptTrackRelocation::move,dm::ScriptTrackRelocation::copy}){
        auto moved=dragInput;
        const auto placed=dm::shiftScriptTrackEvents(moved,track,selection,192,mode);
        const auto view=dm::inspectSegment(moved);
        const auto& routines=view.scripts.front().events;
        const bool copying=mode==dm::ScriptTrackRelocation::copy;
        check(placed.size()==1&&routines.size()==(copying?5u:4u)&&routines[placed.front()].time==576&&
              routines[placed.front()].logical==448&&routines[placed.front()].routine=="Bump"&&
              routines[placed.front()].timing==dm::scriptAtTime&&std::ranges::find(routines,near)!=routines.end(),
              "Script drag did not replace just the exact start or preserve the signed belongs-to offset");
        const auto& placedChunk=moved.find("LIST","trkl")->children[track].find("LIST","scrt")
            ->find("LIST","scrl")->children.at(placed.front());
        check(placedChunk.find("junk")->padding==0x78&&placedChunk.find("scrh")->data.back()==0xee,
              "Script drag lost an opaque record field or padding");
    }
    auto overlapping=segment;
    const std::array<dm::TimedTrackPlacement,2> overlappingSources{{{0,192},{1,192}}};
    const auto copied=dm::placeTimedTrackEvents(overlapping,track,overlappingSources,true);
    const auto overlapEvents=dm::inspectSegment(overlapping).scripts.front().events;
    const auto originalEvents=dm::inspectSegment(segment).scripts.front().events;
    check(copied.size()==2&&overlapEvents[0]==originalEvents[0]&&overlapEvents[1]==originalEvents[1]&&
          copied.front()!=1&&overlapEvents[copied.front()].routine=="Bump"&&overlapEvents[copied.front()].time==576,
          "Script group copy replaced a selected source at the destination");
    const std::array<dm::TimedTrackPlacement,2> exchange{{{0,192},{1,-192}}};
    const auto swapped=dm::placeTimedTrackEvents(overlapping,track,exchange,false);
    const auto exchanged=dm::inspectSegment(overlapping).scripts.front().events;
    check(swapped==std::vector<std::size_t>{0,1}&&exchanged[0].time==originalEvents[1].time&&
          exchanged[1].time==originalEvents[0].time&&exchanged[0].routine==originalEvents[0].routine&&
          exchanged[1].routine==originalEvents[1].routine,"Script exchange lost the routines or their times");
    project::Document document(std::move(segment));
    const auto before=document.bytes();
    auto edit=document.segment().scripts[0].events[0];
    edit.logical=192;
    document.apply("Logical",[&](auto& root){dm::setScriptTrackEvent(root,track,0,edit);});
    const auto after=document.bytes();
    auto expected=formats::Chunk::parse(before);
    auto& entry=expected.find("LIST","trkl")->children[track].find("LIST","scrt")->find("LIST","scrl")->children.front();
    formats::put32(entry.find("scrh")->data,4,192);
    check(expected.encode()==after&&document.undo()&&document.bytes()==before&&document.redo()&&document.bytes()==after,
        "Script Track editing lost opaque bytes, padding or history");
    document.save(folder.path/"Timed Track.sgp");
    auto restored=project::Document::load(document.path());
    const auto prepared=desktop::prepareSegment(restored.snapshot(),{});
    check(prepared.externalFiles==std::vector{std::filesystem::weakly_canonical(script->path())}&&
        prepared.playback.scripts.size()==3&&prepared.playback.scripts[0].groups==2,
        "External Script Track resolution lost its saved file or Track Groups");
    restored.apply("Disable Script Track",[&](auto& root){dm::setTrackFlag(root,track,dm::trackPlayEnabled,false);});
    check(desktop::prepareSegment(restored.snapshot(),{}).playback.scripts.empty(),
        "A disabled Script Track scheduled a routine");
    check(restored.undo(),"Script Track Enable Play could not be restored");
    const auto plan=prepared.playback.compile(8000);
    check(!plan.hasAudibleScripts,"Trace and variable-only Script Track was classified as audio-changing");
    engine::Renderer renderer;renderer.setPlan(plan);renderer.start();
    desktop::ScriptTrackPlayback playback;
    const auto host=[](const auto&,auto,const auto& actions,auto){
        std::vector<std::string> messages;
        for(const auto& action:actions)if(action.kind==project::ScriptActionKind::trace)messages.push_back(action.text);
        return messages;
    };
    renderer.render(nullptr,nullptr,2400);
    engine::ScriptCalls firstCalls;renderer.takeScriptCalls(firstCalls);
    auto report=playback.dispatch(firstCalls,host,{});
    check(report.size()==1&&report[0].logical==192&&report[0].time==384&&report[0].outputFrame==2000&&
        report[0].messages==std::vector<std::string>{"回数 1"},"Timed Script did not run at the authored physical position");
    renderer.render(nullptr,nullptr,2000);
    engine::ScriptCalls remaining;renderer.takeScriptCalls(remaining);
    report=playback.dispatch(remaining,host,{});
    check(report.size()==2&&report[0].error.find("Division by zero")!=std::string::npos&&
        report[1].messages==std::vector<std::string>{"回数 2"},"Timed Script error leaked state or prevented a later routine");
    renderer.start();
    renderer.render(nullptr,nullptr,2400);
    engine::ScriptCalls replay;renderer.takeScriptCalls(replay);
    report=playback.dispatch(replay,host,{});
    check(report.size()==1&&report[0].messages==std::vector<std::string>{"回数 1"},"Replay retained stale Script variables");

    project::Document manual(dm::newScript("Manual"));
    manual.apply("Source",[](auto& root){
        dm::setScriptProperties(root,"Manual","VBScript",false,false);
        dm::setScriptSource(root,R"(Dim Count
Sub ManualTrace
    Select Case 1
        Case 1
            Trace "branch"
    End Select
End Sub
Sub TrackTrace
    Count = Count + 1
    Trace Count
End Sub
)");
    });
    bool manualHostCalled=false;
    const auto manualHost=[&](auto,const auto& actions){
        manualHostCalled=true;
        return host(nullptr,0,actions,nullptr);
    };
    check(playback.callManually(manual.snapshot(),"TrackTrace",manualHost,{})==std::vector<std::string>{"1"},
        "A valid Script did not reach the manual host");
    manual.apply("AudioVBScript",[](auto& root){
        dm::setScriptProperties(root,"Manual","AudioVBScript",false,false);
    });
    manualHostCalled=false;
    try{
        playback.callManually(manual.snapshot(),"TrackTrace",manualHost,{});
        throw std::logic_error("Expected a ScriptSyntaxError for the invalid sibling routine");
    }catch(const project::ScriptSyntaxError& e){
        check(e.position()&&e.position()->line==3&&!manualHostCalled,
            "An invalid Script lost its diagnostic position or reached the manual host");
    }
    check(manual.undo()&&playback.callManually(manual.snapshot(),"TrackTrace",manualHost,{})==
        std::vector<std::string>{"1"},"An invalid Script left stale state after restoring VBScript");

    desktop::AudioExportRequest exportRequest{restored.snapshot(),{},0,1536,8000,folder.path/"Preview.wav"};
    check(desktop::exportAudio(exportRequest),"Trace-only Script Track stopped audio export");
    const auto waveform=formats::readFile(exportRequest.destination);
    restored.apply("Audio action",[&](auto& root){auto value=edit;value.routine="Audio";dm::setScriptTrackEvent(root,track,0,value);});
    exportRequest.source=restored.snapshot();
    rejects([&]{desktop::exportAudio(exportRequest);});
    check(formats::readFile(exportRequest.destination)==waveform,"Script Track export failure replaced the destination");
}

void scriptTrackWave(){
    Folder folder;
    const auto withWave=[](const char* name,float amplitude,music::Tick length,music::Tick begin,music::Tick duration){
        auto segment=dm::newSegment(name);
        dm::setSegmentSettings(segment,{length});
        auto wave=dm::newPcmWave(name,8000,std::vector<float>(32000,amplitude));
        auto resources=dm::newContainer("PCM");
        dm::appendContainedCopy(resources,wave,"PCM");
        dm::setEmbeddedContainer(segment,resources);
        dm::insertWaveItem(segment,dm::addWaveTrack(segment,false),0,wave,{begin,0,duration,0,0});
        return segment;
    };
    const auto addCues=[](auto& segment,const auto& script,const char* filename,auto cues){
        const auto track=dm::addTrack(segment,dm::TrackType::scripts);
        const dm::ObjectDescriptor ref{dm::objectIdentity(script),filename,dm::documentName(script)};
        for(const auto& [tick,timing,routine]:cues)dm::setScriptTrackEvent(segment,track,{}, {tick,tick,timing,ref,routine,{}});
    };
    using Cue=std::tuple<music::Tick,std::uint32_t,const char*>;
    auto echoScript=dm::newScript("Echo control");
    dm::setScriptSource(echoScript,"Sub EchoCue()\nEchoClip.Play IsSecondary\nEnd Sub\n");
    dm::appendContainedCopy(*echoScript.find("RIFF","DMCN"),withWave("Echo",.0625f,192,0,192),"EchoClip");
    project::Document echo(std::move(echoScript));
    echo.save(folder.path/"Echo.spp");
    auto bird=withWave("Bird",.25f,3072,0,3072);
    addCues(bird,echo.root(),"Echo.spp",std::array{Cue{96,dm::scriptAtTime,"EchoCue"}});
    auto scene=withWave("Scene",-.25f,1536,768,384);
    dm::setSegmentSettings(scene,{1536,768});
    const auto scenePath=folder.path/"Scene.sgp";
    formats::writeFileAtomic(scenePath,scene.encode());

    auto script=dm::newScript("Score control");
    auto& resources=*script.find("RIFF","DMCN");
    dm::appendContainedCopy(resources,bird,"Bird");
    dm::appendContainedLink(resources,scene,"Scene.sgp","Scene");
    dm::setScriptSource(script,R"(Option Explicit
Dim Armed, Cancelled, Overlay
Sub Arm()
    Armed = True
    Set Cancelled = Bird.Play(IsSecondary + AtMeasure)
End Sub
Sub Cancel()
    Cancelled.Stop AtImmediate
End Sub
Sub Fault()
    Armed = False
    Armed = 1 / 0
End Sub
Sub OverlayCue()
    If Armed Then
        Bird.Load
        Set Overlay = Bird.Play(IsSecondary + AtBeat)
    End If
End Sub
Sub Cut()
    If Overlay.IsPlaying Then
        Overlay.Stop AtImmediate
    End If
End Sub
Sub SwitchScene()
    Scene.Play AtGrid
End Sub
)");
    project::Document controller(std::move(script));
    controller.save(folder.path/"Controller.spp");
    auto score=withWave("Score",.125f,4608,0,4608);
    addCues(score,controller.root(),"Controller.spp",std::array{Cue{960,dm::scriptPrepare,"Arm"},
        Cue{96,dm::scriptAtTime,"Cancel"},Cue{192,dm::scriptAtTime,"Fault"},Cue{576,dm::scriptQueue,"OverlayCue"},
        Cue{1152,dm::scriptAtTime,"Cut"},Cue{1536,dm::scriptAtTime,"SwitchScene"}});
    auto tempo=dm::newSegment("Control tempo");
    dm::setSegmentSettings(tempo,{768});dm::setInitialTempo(tempo,60);
    formats::writeFileAtomic(folder.path/"Tempo.sgp",tempo.encode());
    dm::SegmentTrigger control;
    control.playFlags=dm::triggerSecondary|dm::triggerControl;
    control.reference=dm::SegmentTriggerReference{dm::objectIdentity(tempo),"Tempo.sgp","Control tempo"};
    dm::setSegmentTrigger(score,dm::addTrack(score,dm::TrackType::segmentRefs),{},control);
    project::Document document(std::move(score));
    document.save(folder.path/"Score.sgp");
    const auto restored=project::Document::load(document.path());
    desktop::AudioExportRequest request{restored.snapshot(),{},0,4608,8000,folder.path/"Full.wav"};
    check(desktop::exportAudio(request),"Scripted WAV export failed");
    const auto output=formats::Chunk::parse(formats::readFile(request.destination));
    const auto& pcm=output.find("data")->data;
    check(pcm.size()==28000*4,"Shared tempo or Script Primary changed the original export range");
    const auto value=[](double amplitude){return std::tanh(amplitude*std::sqrt(.5)*.45);};
    const auto expect=[&](std::size_t frame,double sample){
        for(std::size_t channel:{0,2})if(std::abs(formats::readSigned16(pcm,4*frame+channel)-std::lround(sample*32768))>1)
            throw std::runtime_error("Scripted PCM differs at output frame "+std::to_string(frame));
    };
    for(const auto frame:{0u,1000u,5200u,7999u})expect(frame,value(.125));
    expect(8000,value(.125)+value(.25));
    expect(8500,value(.125)+value(.25));
    expect(8501,value(.125)+value(.25)+value(.0625));
    expect(10000,value(.125)+value(.25));
    expect(10001,value(.125)+value(.25*119/120));
    expect(10120,value(.125));
    expect(12999,value(.125));
    expect(13000,value(-.25));
    expect(18000,0);
    expect(27999,0);

    request.begin=1152;request.end=2304;request.destination=folder.path/"Range.wav";
    check(desktop::exportAudio(request),"Scripted range WAV export failed");
    const auto rangeBytes=formats::readFile(request.destination);
    const auto range=formats::Chunk::parse(rangeBytes);
    check(range.find("data")->data==formats::Bytes(pcm.begin()+10000*4,pcm.begin()+16000*4),
        "A scripted range disagreed with the same full render slice");
    unsigned blocks=0;
    check(!desktop::exportAudio(request,[&](auto,auto total){return !total||++blocks<3;})&&
        formats::readFile(request.destination)==rangeBytes,"Cancelled Script pre-roll replaced a WAV");
    request.destination=scenePath;
    rejects([&]{desktop::exportAudio(request);});
    check(formats::readFile(scenePath)==scene.encode(),"Scripted audio export overwrote a lazy alias dependency");

    auto quick=dm::newScript("Quick response");
    dm::setScriptSource(quick,"Sub QuickCue()\nTone.Play(IsSecondary + AtImmediate)\nEnd Sub\n");
    dm::appendContainedCopy(*quick.find("RIFF","DMCN"),
        withWave("Tone",.25f,768,0,384),"Tone");
    project::Document quickScript(std::move(quick));
    quickScript.save(folder.path/"Quick.spp");
    auto quickScore=withWave("Quick score",.125f,9216,0,192);
    dm::setInitialTempo(quickScore,100);
    addCues(quickScore,quickScript.root(),"Quick.spp",std::array{Cue{5376,dm::scriptPrepare,"QuickCue"}});
    project::Document quickDocument(std::move(quickScore));
    quickDocument.save(folder.path/"Quick.sgp");
    request={quickDocument.snapshot(),{},0,9216,8000,folder.path/"Quick8.wav"};
    check(desktop::exportAudio(request),"Quick response with the same owning beat failed");
    const auto firstQuick=formats::readFile(request.destination);
    const auto quickPcm=formats::Chunk::parse(firstQuick).find("data")->data;
    check(formats::readSigned16(quickPcm,33600*4-4)==0&&
        std::abs(formats::readSigned16(quickPcm,33600*4)-std::lround(value(.25)*32768))<=1,
        "Quick response started a Secondary before or after its Start Time");
    const auto& quickTrack=quickDocument.segment().scripts.front();
    const auto quickTrackIndex=quickTrack.index;
    auto quickEvent=quickTrack.events.front();
    quickEvent.logical=6144;
    quickDocument.apply("Move owning beat",[&](auto& root){dm::setScriptTrackEvent(root,quickTrackIndex,0,quickEvent);});
    request.source=quickDocument.snapshot();
    request.destination=folder.path/"Quick9.wav";
    check(desktop::exportAudio(request)&&formats::readFile(request.destination)==firstQuick,
        "Changing the Quick response owning beat changed the PCM");
    quickEvent.timing=dm::scriptQueue;
    for(const auto logical:{5376,6144}){
        quickEvent.logical=logical;
        quickDocument.apply("Before Time Stamp",[&](auto& root){dm::setScriptTrackEvent(root,quickTrackIndex,0,quickEvent);});
        request.source=quickDocument.snapshot();
        request.destination=folder.path/("Before"+std::to_string(logical)+".wav");
        check(desktop::exportAudio(request)&&formats::readFile(request.destination)==firstQuick,
            "Before Time Stamp changed the authored audio onset or the PCM");
    }

    auto style=dm::newStyle("Transition Style");
    const auto pattern=dm::addStylePattern(style,"Intro",0);
    auto settings=dm::inspectStyle(style).patterns[pattern].settings;
    settings.meter={1,4,4};
    settings.embellishment=music::embellishmentFor(music::StyleCommand::intro);
    dm::changeStylePattern(style,pattern,"Intro",settings);
    const auto part=dm::inspectStyle(style).patterns[pattern].parts.front().part;
    dm::insertStyleNote(style,part,{0,768,1,0,60,127,dm::stylePlayFixed});
    formats::writeFileAtomic(folder.path/"Transition.stp",style.encode());
    auto introTarget=withWave("Intro target",-.25f,2304,768,1536);
    dm::setSegmentSettings(introTarget,{2304,768});
    auto styleRef=dm::stylePlayerSource(style);styleRef.filename="Transition.stp";
    dm::setStyleReference(introTarget,dm::addTrack(introTarget,dm::TrackType::styles),styleRef,768);
    formats::writeFileAtomic(folder.path/"IntroTarget.sgp",introTarget.encode());
    auto callIntro=dm::newScript("Intro control");
    dm::setScriptSource(callIntro,"Sub StartIntro()\nTarget.Play PlayIntro\nEnd Sub\n");
    dm::appendContainedLink(*callIntro.find("RIFF","DMCN"),introTarget,"IntroTarget.sgp","Target");
    formats::writeFileAtomic(folder.path/"IntroControl.spp",callIntro.encode());
    auto introScore=withWave("Intro score",.125f,4608,0,4608);
    addCues(introScore,callIntro,"IntroControl.spp",std::array{Cue{768,dm::scriptAtTime,"StartIntro"}});
    project::Document introDocument(std::move(introScore));
    introDocument.save(folder.path/"IntroScore.sgp");
    request={introDocument.snapshot(),{},0,4608,8000,folder.path/"IntroFull.wav"};
    check(desktop::exportAudio(request),"Script Track PlayIntro WAV export failed");
    const auto introPcm=formats::Chunk::parse(formats::readFile(request.destination)).find("data")->data;
    const auto introSample=[&](std::size_t frame){return formats::readSigned16(introPcm,4*frame);};
    check(introSample(2000)>0&&introSample(9000)<0,"Script PlayIntro removed the source or missed the destination Start");
    bool up=false,down=false;
    for(std::size_t frame=4800;frame<7200;++frame){
        up|=introSample(frame)>100;
        down|=introSample(frame)<-100;
    }
    check(up&&down,"Script PlayIntro skipped the authored Style phrase before the destination");
    request.begin=576;request.end=1920;request.destination=folder.path/"IntroRange.wav";
    check(desktop::exportAudio(request),"Script PlayIntro range WAV export failed");
    check(formats::Chunk::parse(formats::readFile(request.destination)).find("data")->data==
        formats::Bytes(introPcm.begin()+3000*4,introPcm.begin()+10000*4),
        "A range across the Intro and destination disagreed with the full render");

    introDocument.apply("Add Play Marker",[](auto& root){
        dm::setMarkerEvent(root,dm::addTrack(root,dm::TrackType::markers),{}, {1152,dm::MarkerKind::play});
    });
    request.source=introDocument.snapshot();
    request.begin=0;request.end=4608;
    dm::setScriptSource(callIntro,"Sub StartIntro()\nTarget.Play(PlayIntro+AtMarker+NoCutoff)\nEnd Sub\n");
    formats::writeFileAtomic(folder.path/"IntroControl.spp",callIntro.encode());
    request.destination=folder.path/"MarkedIntro.wav";
    check(desktop::exportAudio(request),"Script Track marker transition WAV export failed");
    const auto markedPcm=formats::Chunk::parse(formats::readFile(request.destination)).find("data")->data;
    check(formats::readSigned16(markedPcm,5999*4)==introSample(2000),
        "The source stopped before the authored Play Marker");
    check(formats::readSigned16(markedPcm,6000*4)!=introSample(2000)&&
        formats::readSigned16(markedPcm,11000*4)==introSample(9000),
        "The Intro missed the Play Marker or the destination Start");
    dm::setScriptSource(callIntro,"Sub StartIntro()\nTarget.Play(PlayIntro+AtMarker)\nEnd Sub\n");
    formats::writeFileAtomic(folder.path/"IntroControl.spp",callIntro.encode());
    request.destination=folder.path/"MarkedIntroControl.wav";
    check(desktop::exportAudio(request)&&
        formats::Chunk::parse(formats::readFile(request.destination)).find("data")->data==markedPcm,
        "NoCutoff changed the composed transition");

    dm::setScriptSource(callIntro,"Sub StartIntro()\nTarget.Play(AtMarker+NoCutoff)\nEnd Sub\n");
    formats::writeFileAtomic(folder.path/"IntroControl.spp",callIntro.encode());
    request.destination=folder.path/"MarkedDirect.wav";
    check(desktop::exportAudio(request),"Script Track direct NoCutoff WAV export failed");
    const auto directPcm=formats::Chunk::parse(formats::readFile(request.destination)).find("data")->data;
    check(formats::readSigned16(directPcm,5999*4)==introSample(2000)&&
        std::abs(formats::readSigned16(directPcm,6000*4)-std::lround(value(.125-.25)*32768))<=1,
        "Direct NoCutoff did not preserve the source across the Play Marker");

    auto endings=dm::newStyle("Source endings");
    const auto ending=dm::addStylePattern(endings,"Ending",1);
    auto endingSettings=dm::inspectStyle(endings).patterns[ending].settings;
    endingSettings.meter={1,4,4};
    endingSettings.measures=2;
    endingSettings.embellishment=music::embellishmentFor(music::StyleCommand::end);
    dm::changeStylePattern(endings,ending,"Ending",endingSettings);
    dm::insertStyleNote(endings,dm::inspectStyle(endings).patterns[ending].parts.front().part,
        {0,1536,1,0,72,127,dm::stylePlayFixed});
    formats::writeFileAtomic(folder.path/"Ending.stp",endings.encode());
    introDocument.apply("Set the outgoing Style",[&](auto& root){
        auto reference=dm::stylePlayerSource(endings);reference.filename="Ending.stp";
        dm::setStyleReference(root,dm::addTrack(root,dm::TrackType::styles),reference,0);
    });
    request.source=introDocument.snapshot();
    dm::setScriptSource(callIntro,"Sub StartIntro()\nTarget.Play(PlayEnd+AtMarker+NoCutoff)\nTarget.Stop(AtImmediate)\nEnd Sub\n");
    formats::writeFileAtomic(folder.path/"IntroControl.spp",callIntro.encode());
    request.destination=folder.path/"EndingOnly.wav";
    check(desktop::exportAudio(request),"Script Track Ending-only WAV export failed");
    const auto endingPcm=formats::Chunk::parse(formats::readFile(request.destination)).find("data")->data;
    check(formats::readSigned16(endingPcm,5999*4)==introSample(2000)&&
        formats::readSigned16(endingPcm,6000*4)!=introSample(2000)&&
        std::any_of(endingPcm.begin()+13000*4,endingPcm.begin()+14000*4,[](auto b){return b!=0;})&&
        std::all_of(endingPcm.begin()+14001*4,endingPcm.end(),[](auto b){return b==0;}),
        "PlayEnd missed its marker, truncated the outgoing Ending, or started the stopped destination");

    dm::setScriptSource(callIntro,"Sub StartIntro()\nTarget.Play(PlayEnd+AtMarker)\nEnd Sub\n");
    formats::writeFileAtomic(folder.path/"IntroControl.spp",callIntro.encode());
    request.destination=folder.path/"EndingAndDestination.wav";
    check(desktop::exportAudio(request),"Script Track Ending with destination WAV export failed");
    const auto followingPcm=formats::Chunk::parse(formats::readFile(request.destination)).find("data")->data;
    check(std::equal(endingPcm.begin(),endingPcm.begin()+14000*4,followingPcm.begin())&&
        formats::readSigned16(followingPcm,15000*4)==introSample(9000),
        "PlayEnd did not start its unstopped destination after the complete Ending");

    auto idleTarget=withWave("Ending destination",-.25f,2304,0,2304);
    auto endingRef=dm::stylePlayerSource(endings);endingRef.filename="Ending.stp";
    dm::setStyleReference(idleTarget,dm::addTrack(idleTarget,dm::TrackType::styles),endingRef,0);
    auto idleScript=dm::newScript("End without a source Style");
    dm::setScriptSource(idleScript,"Sub Finish()\nTarget.Play(PlayEnd+AtMarker+NoCutoff)\nTarget.Stop(AtImmediate)\nEnd Sub\n");
    dm::appendContainedCopy(*idleScript.find("RIFF","DMCN"),idleTarget,"Target");
    project::Document idleDocument(std::move(idleScript));
    idleDocument.save(folder.path/"IdleEnding.spp");
    auto idleSession=desktop::scriptTrackSession(idleDocument.snapshot());
    idleSession.initialize();
    const auto idleActions=idleSession.call("Finish");
    const auto requested=desktop::prepareScriptSegment(idleDocument.snapshot(),idleActions.front(),{}, {},nullptr,{},8000);
    check(!requested.target.playback.styleTracks.empty()&&!requested.transition&&
        requested.content==desktop::ScriptLaunchContent::segment,
        "PlayEnd from silence used the destination's Ending instead of the direct destination");
    const auto cancelled=desktop::prepareScriptSegment(idleDocument.snapshot(),idleActions.front(),{}, {},nullptr,{},8000,
        {},std::span(idleActions).subspan(1));
    check(!cancelled.transition&&cancelled.content==desktop::ScriptLaunchContent::cancelled,
        "The same-routine Stop did not cancel a direct destination before it could play");

    auto unstyledScore=withWave("Source without a Style",.125f,4608,0,4608);
    addCues(unstyledScore,idleDocument.root(),"IdleEnding.spp",std::array{Cue{768,dm::scriptAtTime,"Finish"}});
    project::Document unstyled(std::move(unstyledScore));
    unstyled.save(folder.path/"Unstyled.sgp");
    request.source=unstyled.snapshot();request.destination=folder.path/"NoStyleEnding.wav";
    check(desktop::exportAudio(request),"PlayEnd without a source Style failed during WAV export");
    const auto unstyledPcm=formats::Chunk::parse(formats::readFile(request.destination)).find("data")->data;
    check(formats::readSigned16(unstyledPcm,9000*4)==introSample(2000),
        "The cancelled Ending destination replaced the unstyled Primary");
}
}
int main(int argc,char** argv){
    try{const auto name=argc>1?std::string_view(argv[1]):std::string_view("segment_ref");
        if(name=="style_track")styleTrack();else if(name=="style_assignment")styleAssignment();else if(name=="repeated_style")repeatedStyle();else if(name=="segment_composition")segmentComposition();else if(name=="embedded_pattern_track")embeddedPatternTrack();else if(name=="wave_pattern_sync")wavePatternSync();else if(name=="native_shared_meter")nativeSharedMeter();
        else if(name=="native_default_boundary")nativeDefaultBoundary();
        else if(name=="native_queued_boundary")nativeQueuedBoundary();
        else if(name=="native_aligned_boundary")nativeAlignedBoundary();
        else if(name=="native_pattern_enter_alignment")nativePatternEnterAlignment();
        else if(name=="native_audition_only")auditionOnly();
        else if(name=="audio_path_document")nativeAudioPath();
        else if(name=="dls_transport_conditions")dlsTransportConditions();
        else if(name=="container_toolgraph")containerToolGraph();
        else if(name=="script_document")scriptDocument();else if(name=="script_session")scriptSession();else if(name=="script_track_document")scriptTrackDocument();
        else if(name=="script_track_wave")scriptTrackWave();
        else if(name=="segment_reference_projects")referenceProjectLinks();
        else if(name=="segment_reference_rename")segmentReferenceRename();else run();
        std::cout<<"PASS "<<(argc>1?argv[1]:"segment_ref")<<'\n';return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
