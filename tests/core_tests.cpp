#include <producer/formats/directmusic.h>
#include <producer/formats/atomic_output.h>
#include <producer/formats/dls_edit.h>
#include <producer/formats/container.h>
#include <producer/project/document.h>
#include <producer/formats/project.h>
#include <producer/formats/script.h>
#include <producer/formats/style.h>
#include <producer/formats/tool_graph.h>
#include <producer/formats/wave_edit.h>
#include <producer/project/references.h>
#include <producer/project/session.h>
#include <producer/project/container_resolver.h>
#include <producer/engine/renderer.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <iostream>
#include <map>
#include <stdexcept>
#include <unistd.h>

using namespace producer;
using namespace producer::formats;
namespace dm = producer::formats::directmusic;
namespace {
void require(bool condition, const char* reason) { if (!condition) throw std::runtime_error(reason); }
template<class F> void rejects(F action, const char* reason) {
    try { action(); } catch (const std::exception&) { return; }
    throw std::runtime_error(reason);
}
std::filesystem::path reference(const char* name) { return std::filesystem::path(PRODUCER_SOURCE_DIR) / "legacy/windows/Q1DlsOracle" / name; }
struct Temp {
    std::filesystem::path path = std::filesystem::temp_directory_path() / ("producer-tests-" + std::to_string(::getpid()));
    Temp() { std::filesystem::create_directory(path); }
    ~Temp() { std::error_code error; std::filesystem::remove_all(path, error); }
};
double energy(const std::vector<float>& values, std::size_t begin, std::size_t end) {
    double sum = 0; for (auto i = begin; i < end; ++i) sum += values[i] * values[i]; return sum;
}
engine::RenderPlan plan() {
    return engine::RenderPlan::compile({{0,384,0,69,96}}, music::TempoMap{}, 1536, 48000.0);
}
void riffRoundtrip() {
    for (const auto* name : {"Q1DlsOracle.pro","Song.sgp","Tone.dlp"}) {
        const auto bytes = readFile(reference(name));
        require(Chunk::parse(bytes).encode() == bytes, "Reference RIFF did not round-trip exactly");
    }
}
void riffOpaque() {
    // Independently specified odd child with a non-zero padding byte.
    const Bytes bytes{'R','I','F','F',14,0,0,0,'T','E','S','T','x','x','x','x',1,0,0,0,0x41,0xa5};
    auto root = Chunk::parse(bytes);
    require(root.children.size() == 1 && root.children[0].padding == 0xa5, "Odd padding lost");
    require(root.encode() == bytes, "Opaque chunk changed");
    root.children.push_back(leaf("new!", {1,2}));
    require(Chunk::parse(root.encode()).children[0].encode() == Bytes(bytes.begin() + 12, bytes.end()), "Unrelated chunk changed");
}
void riffMalformed() {
    const auto bytes = readFile(reference("Song.sgp"));
    for (std::size_t n : {std::size_t(0),std::size_t(4),std::size_t(11),std::size_t(23),bytes.size()-1})
        rejects([&] { (void)Chunk::parse(ByteView(bytes).first(n)); }, "Truncated RIFF accepted");
    auto broken = bytes; put32(broken, 4, UINT32_MAX);
    rejects([&] { (void)Chunk::parse(broken); }, "Out-of-container size accepted");
    const Bytes missingChildPad{'R','I','F','F',13,0,0,0,'T','E','S','T',
        'x','x','x','x',1,0,0,0,0x41,0xa5};
    rejects([&] { (void)Chunk::parse(missingChildPad); }, "Parent padding accepted as child padding");
    auto nested = leaf("data", {});
    for (int i = 0; i < 66; ++i) nested = container("LIST", "deep", {nested});
    rejects([&] { (void)nested.encode(); }, "Deep generated tree accepted");
    rejects([&] { (void)read32(Bytes(3), 0); }, "Short field accepted");
}
void unicode() {
    const std::string text = "音楽🎹 / Segment 1";
    require(decodeUtf16le(utf16le(text)) == text, "Unicode round-trip failed");
    require(utf16le("A") == Bytes({65,0,0,0}), "UTF-16 byte order wrong");
    require(decodeUtf16le(Bytes({0x3c,0xd8,0xb9,0xdf,0,0})) == "🎹", "Surrogate pair decoded incorrectly");
    rejects([] { (void)decodeUtf16le(Bytes({0,0xd8,0,0})); }, "Missing low surrogate accepted");
    rejects([] { (void)decodeUtf16le(Bytes({0,0xdc,0,0})); }, "Lone low surrogate accepted");
    rejects([] { (void)utf16le(std::string({char(0xc0),char(0xaf)})); }, "Overlong UTF-8 accepted");
    rejects([] { (void)utf16le(std::string("a\0b",3)); }, "Embedded NUL accepted");
}
void guid() {
    Guid value{}; for (unsigned i = 0; i < value.size(); ++i) value[i] = static_cast<std::uint8_t>(i);
    Bytes bytes(24,0xaa); putGuid(bytes,4,value);
    require(readGuid(bytes,4) == value && bytes[3] == 0xaa && bytes[20] == 0xaa, "GUID representation changed");
    rejects([&] { (void)readGuid(bytes,10); }, "Truncated GUID accepted");
}
void tempo() {
    const music::TempoMap map({{0,120},{3072,60}});
    require(map.seconds(3072) == 2.0 && map.seconds(3840) == 3.0, "Tempo integration incorrect");
    require(map.sample(3840,48000) == 144000 && map.ticks(3.0) == 3840, "Tempo inverse/sample conversion incorrect");
    require(map.bpmAt(3071) == 120 && map.bpmAt(3072) == 60, "Tempo boundary wrong");
    for (music::Tick t = -100; t < 10000; t += 31) require(std::abs(map.ticks(map.seconds(t)) - t) <= 1, "Tick conversion drift");
    rejects([] { (void)music::TempoMap({{0,0}}); }, "Zero tempo accepted");
    rejects([] { (void)music::TempoMap({{0,12000}}); }, "Authored tempo above 10000 BPM accepted");
    rejects([] { (void)music::TempoMap({{0,120},{0,130}}); }, "Ambiguous tempo accepted");
}
void segment() {
    const auto root = Chunk::parse(readFile(reference("Song.sgp")));
    const auto view = dm::inspectSegment(root);
    require(view.length == 6144 && view.notes.size() == 8, "Saved Segment structure incorrect");
    require(view.tempos.size() == 2 && view.tempos[0].bpm == 5.0 && view.tempos[1].bpm == 7.5, "Saved tempos changed");
    require(view.notes[0].note.pitch == 60 && view.notes[7].note.pitch == 72, "Saved pitches wrong");
    const auto fresh = dm::newSegment("音楽🎹",true);
    require(dm::documentName(fresh) == "音楽🎹" && dm::inspectSegment(fresh).notes.size() == 8, "New Segment invalid");
}
void sequence() {
    auto root = Chunk::parse(readFile(reference("Song.sgp")));
    const auto before = root;
    const auto view = dm::inspectSegment(root); auto note = view.notes[0].note;
    note.pitch = 61; note.time = 17;
    const auto selected = dm::changeNote(root,view.notes[0].track,0,note);
    const auto after = dm::inspectSegment(root);
    require(after.notes[selected].note.pitch == 61 && after.notes[selected].note.time == 17, "Note edit failed");
    require(root.find("segh")->encode() == before.find("segh")->encode(), "Note edit touched Segment settings");
    require(root.find("RIFF","DMAP")->encode() == before.find("RIFF","DMAP")->encode(), "Note edit touched AudioPath");
    dm::deleteNote(root,view.notes[0].track,selected);
    require(dm::inspectSegment(root).notes.size() == 7, "Note delete failed");
    dm::insertNote(root,view.notes[0].track,{384,192,0,50,90});
    require(dm::inspectSegment(root).notes.size() == 8, "Note insert failed");
}
void sequenceNoteExpression() {
    using Type=music::NoteExpressionType;
    auto score=dm::newSegment("Overlapping notes",false);
    const auto track=dm::inspectSequenceParts(score,dm::inspectSegment(score)).front().track;
    const music::Note unison{768,384,0,60,90};
    dm::insertNote(score,track,unison);
    dm::insertNote(score,track,unison);
    auto original=score.encode();
    const std::vector<music::NoteExpressionPoint> first{{0,Type::volume,0.25},{96,Type::volume,0.1}};
    const std::vector<music::NoteExpressionPoint> second{{0,Type::pan,0.75},{192,Type::pan,0.25}};
    dm::setSequenceNoteExpression(score,track,0,first);
    dm::setSequenceNoteExpression(score,track,1,second);
    auto expression=[](const Chunk& root){return dm::inspectSegment(root).noteExpressions;};
    const auto defined=expression(Chunk::parse(score.encode()));
    require(defined.size()==2&&defined[0].index==0&&defined[1].index==1&&defined[0].points==first&&defined[1].points==second&&
        defined[0].identity!=defined[1].identity,"Identical notes did not keep independent saved expression");
    const auto expected=score.encode();
    rejects([&]{dm::setSequenceNoteExpression(score,track,1,std::array{music::NoteExpressionPoint{384,Type::pan,0.5}});},
        "Expression at the note's end was accepted");
    rejects([&]{dm::setSequenceNoteExpression(score,track,1,std::array{first.front(),first.front()});},
        "Duplicate expression point was accepted");
    require(score.encode()==expected,"Failed Note Expression edit changed the document");
    auto malformed=score;
    auto& sequence=malformed.find("LIST","trkl")->children.at(track);
    auto payload=container("LIST","seqt",Chunk::parseChunks(sequence.find("seqt")->data));
    put32(payload.find("nexp")->data,8,123);
    auto serialized=payload.encode();
    sequence.find("seqt")->data.assign(serialized.begin()+12,serialized.end());
    rejects([&]{(void)expression(malformed);},"Expression referencing a missing note was accepted");

    project::Document document(std::move(score));
    document.apply("Move first note",[&](auto& root){
        auto note=unison;note.time+=768;
        require(dm::changeNote(root,track,0,note)==1,"Moved unison note index was incorrect");
    });
    auto moved=expression(document.root());
    require(moved[0].identity==defined[1].identity&&moved[0].points==second&&moved[1].identity==defined[0].identity&&
        moved[1].points==first,"Changing note order reassigned the expressions");
    require(document.undo()&&document.bytes()==expected&&document.redo()&&expression(document.root())==moved,
        "Undo and redo failed to preserve Note Expression");
    document.apply("Copy note",[&](auto& root){
        const auto clip=dm::copySequenceSelection(root,track,{{0},{}});
        require(dm::pasteSequence(root,track,clip,2304).notes==std::vector<std::size_t>{2},"Pasted note index was incorrect");
    });
    auto copied=expression(document.root());
    require(copied[2].points==second&&copied[2].identity!=copied[0].identity&&copied[2].identity!=copied[1].identity,
        "A copied note did not receive an independent identity");
    document.apply("Shorten and delete",[&](auto& root){
        auto shortNote=unison;shortNote.duration=96;
        dm::changeNote(root,track,0,shortNote);
        dm::deleteSequenceRange(root,track,1536,1537);
        dm::insertNote(root,track,{0,96,0,60,90});
        dm::deleteNote(root,track,0);
    });
    const auto shortened=expression(document.root());
    require(shortened.size()==2&&shortened[0].identity==defined[1].identity&&shortened[0].points==std::vector{second[0]}&&
        shortened[1].index==1&&shortened[1].identity==copied[2].identity&&shortened[1].points==second,
        "Note Expression positions were lost on shortening, insertion or deletion");
    auto reverted=Chunk::parse(expected);
    dm::setSequenceNoteExpression(reverted,track,0,{});
    dm::setSequenceNoteExpression(reverted,track,1,{});
    require(reverted.encode()==original,"Removing the last expression changed classic Sequence data");
}
void dls() {
    const auto view = dm::inspectDls(Chunk::parse(readFile(reference("Tone.dlp"))));
    require(view.waves.size() == 1 && view.waves[0].mono.size() == 800 && view.waves[0].sampleRate == 8000, "DLS PCM wrong");
    require(view.regions.size() == 1 && view.regions[0].program == 40 && view.regions[0].unityNote == 60, "DLS Region mapping wrong");
    require(view.regions[0].loopLength == 0, "Explicit Region zero-loop inherited Wave loop");
    require(energy(view.waves[0].mono,0,800) > 0.1, "DLS PCM silent");
}
void history() {
    auto document = project::Document::load(reference("Song.sgp")); const auto original = document.bytes();
    require(!document.dirty(), "Loaded document dirty");
    document.apply("Tempo",[](auto& root) { dm::setInitialTempo(root,137.0); });
    require(document.dirty() && document.canUndo() && document.segment().tempos[0].bpm == 137, "Edit not adopted");
    require(document.undo() && document.bytes() == original && !document.dirty(), "Undo did not restore all bytes");
    require(document.redo() && document.segment().tempos[0].bpm == 137, "Redo failed");
    const auto current = document.bytes();
    rejects([&] { document.apply("Invalid",[](auto& root) { root.find("segh")->data.clear(); }); }, "Invalid document adopted");
    require(document.bytes() == current && document.canUndo(), "Failed edit destroyed history");
    Temp temporary; const auto output = temporary.path / "保存🎹.sgp";
    document.save(output);
    require(!document.dirty() && project::Document::load(output).bytes() == current, "Saved/reopened document changed");
    require(document.canUndo(), "Segment save reset history");

    auto continuous=project::Document::load(output);
    const std::string dragLabel("Drag\0Tempo",10);
    const auto setTempo=[&](double bpm,std::optional<std::uint64_t> continuation={}){
        return continuous.apply(dragLabel,[=](auto& root){dm::setInitialTempo(root,bpm);},
            project::Document::HistoryOnSave::retain,continuation);
    };
    require(setTempo(138)&&setTempo(139,continuous.revision())&&continuous.undoLabel()==dragLabel,
        "Continued edit lost its command label");
    auto branch=continuous;
    require(continuous.undo()&&continuous.bytes()==current&&!continuous.canUndo()&&continuous.canRedo(),
        "Continued edit created more than one history entry");
    require(branch.undo()&&branch.bytes()==current&&branch.redo()&&branch.segment().tempos[0].bpm==139,
        "Copy did not retain independent history");
    require(setTempo(140,continuous.revision())&&!continuous.canRedo()&&setTempo(137,continuous.revision())&&
        continuous.bytes()==current&&!continuous.canUndo(),"Continued edit back to the checkpoint left history");
    for(unsigned n=0;n<104;++n)require(setTempo(60+n),"Edit failed while filling history");
    for(unsigned n=0;n<100;++n)require(continuous.undo(),"History was trimmed too early");
    require(!continuous.undo()&&continuous.segment().tempos[0].bpm==63,"History entry limit changed");

    auto wave=project::Document(dm::newPcmWave("Wave",44100,std::vector<float>(64)),true);
    using HistoryOnSave=project::Document::HistoryOnSave;
    const auto moveLoop=[&](std::size_t start){
        return wave.apply("Modify Loop",[start](auto& root){dm::setPcmWaveLoop(root,start,start+16);},HistoryOnSave::reset);
    };
    require(moveLoop(8)&&moveLoop(12)&&wave.undo()&&wave.canRedo(),"Wave loop history setup failed");
    const auto savedWave=wave.bytes();
    rejects([&]{wave.save(temporary.path/"missing"/"Wave.wvp");},"Wave save to missing directory succeeded");
    require(wave.dirty()&&wave.canUndo()&&wave.canRedo(),"Failed Wave save reset history");
    const auto wavePath=temporary.path/"Wave.wvp";
    wave.save(wavePath);
    require(!wave.canUndo()&&!wave.canRedo(),"Wave loop save did not reset Undo and Redo");
    require(moveLoop(16)&&wave.undoLabel()=="Modify Loop"&&wave.undo()&&wave.bytes()==savedWave&&!wave.dirty(),
        "First Wave loop edit after save did not undo to the saved checkpoint");
    require(!wave.canUndo()&&readFile(wavePath)==savedWave,"Wave loop Undo crossed the save or changed the file");
}
void saveFailure() {
    Temp temporary;
    const auto file = temporary.path / "retained"; writeFileAtomic(file,Bytes({1,2,3}));
    rejects([&] { writeFileAtomic(temporary.path,Bytes({4,5})); }, "Directory replaced as file");
    require(readFile(file) == Bytes({1,2,3}), "Failed save damaged existing file");
    auto document = project::Document(dm::newSegment("New"),true);
    rejects([&] { document.save(temporary.path / "missing" / "file.sgp"); }, "Missing parent save succeeded");
    require(document.dirty() && document.path().empty(), "Failed save advanced checkpoint");
    for (const auto& entry : std::filesystem::directory_iterator(temporary.path)) require(entry.path() == file, "Temporary save file leaked");

    const auto retry = temporary.path / "retry";
    std::filesystem::create_directory(retry);
    {
        AtomicOutput output(retry);
        output.append(Bytes({0,0,5}));
        rejects([&]{output.rewritePrefix(Bytes(4));}, "Prefix grew beyond the staged file");
        output.rewritePrefix(Bytes({3,4}));
        output.append(Bytes({6}));
        output.seal();
        const auto staged = std::filesystem::path(output.stagedPath());
        rejects([&]{output.publish();}, "Publish replaced a directory");
        require(std::filesystem::is_directory(retry) && readFile(staged)==Bytes({3,4,5,6}),
            "Failed publish damaged the destination or the retry data");
        std::filesystem::remove(retry);
        output.publish();
        require(output.stagedPath().empty() && !std::filesystem::exists(staged) &&
            readFile(retry)==Bytes({3,4,5,6}), "Retry lost the staged bytes");
    }
    {
        AtomicOutput output(file);
        output.append(Bytes({7}));
        output.seal();
        rejects([&]{output.publishNew();}, "Publish New replaced an existing destination");
        output.rollbackNew();
        require(readFile(file)==Bytes({1,2,3}), "Rollback removed an unrelated destination");
        std::filesystem::remove(file);
        output.publishNew();
        output.rollbackNew();
        require(!std::filesystem::exists(file), "Rollback retained the published link");
        output.publishNew();
        writeFileAtomic(file,Bytes({8}));
        output.rollbackNew();
        require(readFile(file)==Bytes({8}), "Rollback removed a newer publication");
    }
}
void renderTiming() {
    engine::Renderer renderer; renderer.setPlan(plan()); renderer.start();
    std::vector<float> output(50000); renderer.render(output.data(),nullptr,static_cast<int>(output.size()));
    require(energy(output,100,11000) > 1, "Internal synth silent");
    require(energy(output,13000,50000) == 0, "Note Off/release timing incorrect");
    require(!renderer.playing(), "Natural end not reported");
    // 440 Hz A4 should cross the positive axis about 100 times in this window.
    unsigned crossings = 0; for (std::size_t i = 1001; i < 11000; ++i) if (output[i-1] <= 0 && output[i] > 0) ++crossings;
    require(crossings >= 90 && crossings <= 93, "Internal synth pitch incorrect");
    const auto first = std::vector<float>(output.begin(),output.begin()+512);
    renderer.start(); std::vector<float> again(512); renderer.render(again.data(),nullptr,512);
    require(again == first, "Restart is not deterministic");
}
void renderStop() {
    engine::Renderer renderer; renderer.setPlan(engine::RenderPlan::compile({{0,7680,0,60,100}},music::TempoMap{},15360,48000));
    renderer.start(); std::vector<float> a(1024); renderer.render(a.data(),nullptr,1024);
    require(energy(a,0,a.size()) > 1, "Long note not sounding");
    renderer.stop(); std::vector<float> tail(3000); renderer.render(tail.data(),nullptr,3000);
    require(energy(tail,1000,3000) == 0 && !renderer.playing(), "Stop left a sounding voice");
    renderer.start(); renderer.render(a.data(),nullptr,1024); require(energy(a,0,a.size()) > 1, "Replay silent");
    renderer.stop(true); renderer.render(a.data(),nullptr,1024); require(energy(a,0,a.size()) == 0, "Panic did not silence");
}
void renderDls() {
    auto dls = dm::inspectDls(Chunk::parse(readFile(reference("Tone.dlp"))));
    engine::Sample sample; sample.mono = dls.waves[0].mono; sample.sampleRate = dls.waves[0].sampleRate;
    sample.unityNote = dls.regions[0].unityNote; sample.loopLength = dls.regions[0].loopLength;
    engine::Renderer renderer; renderer.setPlan(engine::RenderPlan::compile({{0,768,0,60,100}},music::TempoMap{},1536,48000,{sample}));
    renderer.start(); std::vector<float> output(12000); renderer.render(output.data(),nullptr,12000);
    require(energy(output,0,4000) > 0.1 && energy(output,5000,12000) == 0, "DLS one-shot Region not respected");
}
void projectReferences() {
    const auto original=readFile(reference("Q1DlsOracle.pro"));
    const auto imported=Chunk::parse(original);
    require(dm::inspectProject(imported).references.empty(),"Fixture unexpectedly gained references");
    require(project::Document(imported).bytes()==original,"Project validation changed source");
    auto root=dm::newProject("作曲🎹");const auto segment=dm::newSegment("音楽🎹");
    auto& names=root.find("LIST","proj")->find("pjpn")->data;
    names.resize(8);
    const auto sfx=utf16le("SFX");
    put32(names,0,11);
    put32(names,4,static_cast<std::uint32_t>(sfx.size()/2));
    names.insert(names.end(),sfx.begin(),sfx.end());
    require(dm::projectPChannelName(root,11)=="SFX"&&dm::projectPChannelName(root,12).empty(),
        "Project PChannel names lost their stored channel");
    auto malformedNames=root;
    malformedNames.find("LIST","proj")->find("pjpn")->data.pop_back();
    require(dm::projectPChannelName(malformedNames,11).empty(),"Truncated Project PChannel names were displayed");
    auto renamed=root;
    dm::setProjectPChannelName(renamed,12,"雨🎵");
    dm::setProjectPChannelName(renamed,11,"");
    require(dm::findProjectPChannelName(renamed,11)==""&&
        dm::projectPChannelName(renamed,12)=="雨🎵"&&!dm::findProjectPChannelName(renamed,13),
        "Project PChannel edits did not preserve named, empty and absent entries");
    const auto index=dm::setProjectReference(root,{},"曲\\音楽.sgp",segment,123,456);
    const auto view=dm::inspectProject(root);
    require(view.author=="作曲🎹"&&view.references.size()==1,"Project creation lost author or reference");
    require(view.references[0].filename=="曲\\音楽.sgp"&&view.references[0].runtimeName=="曲\\音楽.sgt","Stored reference was rewritten incorrectly");
    require(view.references[0].objectId==readGuid(segment.find("guid")->data,0),"Document identity lost");
    root.children[index].children.push_back(leaf("keep",{1,3,5}));
    const auto originalId=view.references[0].fileId;
    dm::setProjectReference(root,index,"Song.sgp",segment,200,999);
    require(dm::inspectProject(root).references[0].fileId==originalId&&root.children[index].find("keep")->data==Bytes({1,3,5}),"Reference update lost identity or unknown data");
    require(read64(root.children[index].find("filh")->data,16)==999,"FILETIME encoding incorrect");
    auto bad=root;bad.children[index].find("filh")->data.resize(43);
    rejects([&]{(void)project::Document(bad);},"Truncated Project header accepted");
    Temp temp;std::filesystem::create_directory(temp.path/"曲");
    writeFileAtomic(temp.path/"曲"/"音楽.sgp",segment.encode());
    const auto projectFile=temp.path/"作曲.pro";
    require(project::resolveReference(projectFile,"曲\\音楽.sgp").path==std::filesystem::canonical(temp.path/"曲"/"音楽.sgp"),"Windows relative separator not resolved");
    require(!project::resolveReference(projectFile,"C:\\old\\音楽.sgp").path,"Windows drive was silently guessed");
    project::PathMappings mappings{{"C:\\old\\音楽.sgp",temp.path/"曲"/"音楽.sgp"}};
    require(project::resolveReference(projectFile,"C:\\old\\音楽.sgp",mappings).path.has_value(),"Explicit remapping failed");
    const std::string unc="\\\\server\\share\\音楽.sgp";
    const auto originalCue=std::filesystem::canonical(temp.path/"曲"/"音楽.sgp");
    require(!project::resolveReference(projectFile,unc).path,"UNC path was resolved without a mapping");
    mappings.emplace(unc,originalCue);
    require(project::resolveReference(projectFile,unc,mappings).path==originalCue,"UNC mapping was lost");
    const std::string malformed("a\0b",3);
    mappings.emplace(malformed,originalCue);
    require(!project::resolveReference(projectFile,malformed,mappings).path,"Invalid filename was resolved by a mapping");
    const auto relocated=std::filesystem::canonical(temp.path)/"移動先";
    std::filesystem::create_directory(relocated);
    const auto rebased=project::rebaseRelativeReference(temp.path,relocated,"曲\\音楽.sgp");
    require(rebased=="..\\曲\\音楽.sgp"&&project::resolveReference(relocated/"作曲.pro",rebased).path==originalCue,
        "Moved Project changed the resolved document");
    require(project::rebaseRelativeReference(temp.path,relocated,unc)==unc,"Rebase changed a UNC reference");
    require(!project::resolveReference(projectFile,"missing.sgp").path,"Missing reference reported as resolved");
    require(Chunk::parse(original).encode()==original,"Resolution mutated original bytes");
}
void projectSession() {
    Temp temp;project::Session session("作品");
    {
        project::Session automation("Automation");
        auto root=dm::newSegment("Sequence");
        const auto track=dm::addSequencePart(root,1,2);
        auto segment=std::make_shared<project::Document>(std::move(root),true);
        automation.add(segment);
        const auto projectBefore=automation.project().bytes();
        const auto segmentBefore=segment->bytes();
        const music::Controller reverb{4,102,0};
        rejects([&]{automation.setPluginInstrumentStateAndAddControllerLane({1},*segment,track,9,reverb);},
            "A missing Sequence Part accepted a plug-in assignment");
        require(automation.project().bytes()==projectBefore&&segment->bytes()==segmentBefore,
            "A failed lane edit changed the plug-in assignment or Segment");
        automation.setPluginInstrumentStateAndAddControllerLane({1,2,3},*segment,track,2,reverb);
        const auto target=temp.path/"Automation.pro";
        automation.save(target);
        const auto reopened=project::Session::load(target);
        const auto* state=reopened.project().root().find("pvst");
        const auto& song=*reopened.entries().front().document;
        const auto parts=dm::inspectSequenceParts(song.root(),song.segment());
        const auto selected=std::ranges::find_if(parts,[&](const auto& part){return part.track==track&&part.channel==2;});
        require(state&&state->data==Bytes{1,2,3}&&selected!=parts.end()&&
            std::ranges::count(selected->controllers,reverb)==1,
            "Project and Sequence Part did not restore the automation edit together");
    }
    auto first=std::make_shared<project::Document>(dm::newSegment("旋律",true),true);
    auto second=std::make_shared<project::Document>(dm::newSegment("旋律"),true);
    session.add(first);session.add(second);
    rejects([&]{session.add(first);},"Duplicate ownership accepted");
    auto duplicate=std::make_shared<project::Document>(first->root());
    rejects([&]{session.add(duplicate);},"Duplicate GUID accepted");
    require(session.dirty(),"New child not dirtying Project");
    const auto destination=temp.path/"作品.pro";
    session.save(destination);
    require(!session.dirty()&&first->path()!=second->path(),"Project save lost checkpoint or overwrote same-named child");
    require(first->path().filename()=="旋律.sgp"&&second->path().filename()=="旋律 2.sgp","New file names not reserved safely");
    const auto saved=readFile(destination);auto restored=project::Session::load(destination);
    require(restored.entries().size()==2&&restored.entries()[0].document->segment().notes.size()==8,"Project reload lost documents");
    require(!restored.dirty(),"Reloaded Project dirty");restored.save(destination);
    require(readFile(destination)==saved,"Unchanged Project save modified source metadata");
    first->apply("Tempo",[](auto& root){dm::setInitialTempo(root,133);});
    session.save(destination);
    require(project::Session::load(destination).entries()[0].document->segment().tempos[0].bpm==133,"Save Project omitted dirty child");
    first->apply("Tempo",[](auto& root){dm::setInitialTempo(root,140);});
    second->apply("Tempo",[](auto& root){dm::setInitialTempo(root,155);});
    const auto oldProject=readFile(destination);
    const auto firstSaved=readFile(first->path()),secondSaved=readFile(second->path());
    const auto firstSerial=first->saveSerial(),secondSerial=second->saveSerial();
    const auto requirePreserved=[&]{
        require(readFile(destination)==oldProject&&readFile(first->path())==firstSaved&&readFile(second->path())==secondSaved,
            "Failed Project save changed files on disk");
        require(first->dirty()&&second->dirty()&&first->saveSerial()==firstSerial&&second->saveSerial()==secondSerial&&
            first->segment().tempos[0].bpm==140&&second->segment().tempos[0].bpm==155,
            "Failed Project save lost edits or advanced child checkpoints");
    };
    rejects([&]{session.save(temp.path/"missing"/"failure.pro");},"Missing parent save unexpectedly passed");
    requirePreserved();
    const auto blocked=temp.path/"Blocked.pro";
    std::filesystem::create_directory(blocked);
    rejects([&]{session.save(blocked);},"Project save replaced a directory");
    requirePreserved();
    session.save(destination);require(!session.dirty(),"Retry did not finish Project save");
    const auto retried=project::Session::load(destination);
    require(retried.entries()[0].document->segment().tempos[0].bpm==140&&
        retried.entries()[1].document->segment().tempos[0].bpm==155,"Retry omitted an edit");
    first->apply("Tempo",[](auto& root){dm::setInitialTempo(root,141);});
    second->apply("Tempo",[](auto& root){dm::setInitialTempo(root,156);});
    const std::array<const project::Document*,1> keep{second.get()};
    const auto unchanged=readFile(first->path());
    session.saveSelectedDocuments(keep);
    auto partial=project::Session::load(destination);
    require(first->dirty()&&!second->dirty()&&readFile(first->path())==unchanged&&
        partial.entries()[0].document->segment().tempos[0].bpm==140&&
        partial.entries()[1].document->segment().tempos[0].bpm==156,
        "Saving one child advanced or wrote the unselected edit");
    session.discardDocumentChanges(*first);
    require(!session.dirty()&&first->segment().tempos[0].bpm==140,
        "Discard after a selective save lost the Project checkpoint");

    first->apply("Tempo",[](auto& root){dm::setInitialTempo(root,142);});
    session.saveDocument(*first,first->path());
    session.saveDocument(*first,first->path());
    const auto firstInPlace=readFile(first->path());
    const auto firstInPlaceSerial=first->saveSerial();
    second->apply("Tempo",[](auto& root){dm::setInitialTempo(root,157);});
    require(!first->dirty()&&session.canSaveSelectedDocuments(),
        "An in-place Segment save blocked confirmation of another document");
    first->apply("Temporary name",[](auto& root){dm::setDocumentName(root,"Discarded name");});
    session.saveSelectedDocuments(keep);
    const auto afterInPlace=project::Session::load(destination);
    const auto projectAfterInPlace=dm::inspectProject(afterInPlace.project().root());
    require(first->dirty()&&!second->dirty()&&first->saveSerial()==firstInPlaceSerial&&readFile(first->path())==firstInPlace&&
        afterInPlace.entries()[0].document->segment().tempos[0].bpm==142&&
        afterInPlace.entries()[1].document->segment().tempos[0].bpm==157&&
        projectAfterInPlace.references[0].displayName==afterInPlace.entries()[0].document->name(),
        "Selective save did not keep the previously saved Segment and update the Project");
    session.discardDocumentChanges(*first);
    require(!session.dirty(),"Discard left the prior in-place save pending");

    auto wave=std::make_shared<project::Document>(dm::newPcmWave("Sample",44100,std::vector<float>(32)),true);
    session.add(wave);
    session.save(destination);
    const auto waveBytes=wave->bytes();
    session.saveDocument(*wave,wave->path());
    session.saveDocument(*wave,wave->path());
    require(!wave->dirty()&&session.dirty()&&session.canSaveSelectedDocuments()&&
        session.entries().back().waveSavePending,"In-place Wave save cannot be confirmed independently");
    const auto explicitSave=wave->saveSerial();
    const std::array<const project::Document*,1> keepWave{wave.get()};
    session.saveSelectedDocuments({});
    require(session.entries().back().waveSavePending&&wave->saveSerial()==explicitSave,
        "Cancelling a selective save changed the pending Wave");
    session.saveSelectedDocuments(keepWave);
    require(!session.dirty()&&!session.entries().back().waveSavePending&&
        wave->saveSerial()==explicitSave+1&&readFile(wave->path())==waveBytes,
        "Confirming a Wave did not rewrite the same bytes and update the Project");

    session.saveDocument(*wave,wave->path());
    session.saveDocument(*wave,temp.path/"Moved.wvp");
    require(!session.canSaveSelectedDocuments()&&!session.entries().back().waveSavePending,
        "Wave Save As became eligible for an independent close confirmation");
    session.save(destination);

    dm::PlaybackBookmark bookmark{"試聴🎹",dm::BookmarkTarget{*dm::objectIdentity(first->root()),first->name(),{}},99,{
        {0,dm::BookmarkTarget{*dm::objectIdentity(second->root()),second->name(),{}},
            dm::BookmarkSecondary::Boundary::beat,dm::BookmarkSecondary::Entry::boundary,false,true,true,
            dm::BookmarkSecondary::CutOff::primary},
        {98,{},dm::BookmarkSecondary::Boundary::alignBarline,dm::BookmarkSecondary::Entry::grid,true,false}}};
    require(session.setPlaybackBookmarks({bookmark})&&session.dirty(),"Bookmark did not dirty Project");
    const auto beforeInvalid=session.project().bytes();
    rejects([&]{session.setPlaybackBookmarks({bookmark,bookmark});},"Duplicate Bookmark name accepted");
    require(session.project().bytes()==beforeInvalid,"Invalid Bookmark edit changed Project");
    const auto originalId=bookmark.primary->document;
    const auto newId=dm::newGuid();
    session.changeSegmentGuid(*first,newId);
    bookmark.primary->document=newId;
    require(dm::inspectPlaybackBookmarks(session.project().root())==std::vector{bookmark},"Bookmark lost renamed GUID");
    require(session.undo(*first)&&dm::inspectPlaybackBookmarks(session.project().root()).at(0).primary->document==originalId,
        "GUID Undo left a stale Bookmark");
    require(session.redo(*first),"GUID Redo failed");
    session.save(destination);
    auto withBookmark=project::Session::load(destination);
    require(dm::inspectPlaybackBookmarks(withBookmark.project().root())==std::vector{bookmark}&&!withBookmark.dirty(),
        "Project re-open changed Bookmark targets or options");
    const auto bookmarkBytes=withBookmark.project().bytes();
    withBookmark.save(destination);
    require(readFile(destination)==bookmarkBytes,"Unchanged Bookmark save rewrote Project");
    auto versionOne=withBookmark.project().root();
    auto& bookmarks=*versionOne.find("LIST","proj")->find("LIST","pbmk");
    bookmarks.find("bmvr")->data={1,0};
    bookmarks.find("LIST","pbme")->find("LIST","pbsr")->find("sopt")->data[3]=2;
    auto previous=bookmark;previous.secondary[0].controlling=false;previous.secondary[0].cutOff=dm::BookmarkSecondary::CutOff::regenerate;
    require(dm::inspectPlaybackBookmarks(versionOne)==std::vector{previous},"Version 1 Bookmark was not restored with the prior options");
    std::filesystem::remove(second->path());auto missing=project::Session::load(destination);
    require(!missing.entries()[1].document&&!missing.entries()[1].problem.empty(),"Missing child silently discarded");
    require(dm::inspectPlaybackBookmarks(missing.project().root())==std::vector{bookmark},"Missing child erased Bookmark identity");
    const auto before=missing.project().bytes();missing.save(destination);
    require(readFile(destination)==before,"Missing reference was removed on save");
    std::filesystem::create_directory(temp.path/"elsewhere");
    rejects([&]{missing.save(temp.path/"elsewhere"/"moved.pro");},"Unresolved reference was silently rebased");

    project::Session imports("Graph imports");
    const auto importsPath=temp.path/"GraphImports.pro";
    imports.save(importsPath);
    const auto external=temp.path/"elsewhere";
    const auto source=external/"Graph.tgp";
    auto graph=dm::newToolGraph("Main graph");
    auto unknown=leaf("oddx",{1,2,3});
    unknown.padding=0xa5;
    graph.children.push_back(unknown);
    dm::appendTool(graph,Guid{2},{},leaf("data",{4,5}));
    const auto graphBytes=graph.encode();
    writeFileAtomic(source,graphBytes);
    const auto occupied=temp.path/"Graph.tgp";
    writeFileAtomic(occupied,Bytes{6,7});
    const auto broken=external/"Broken.tgp";
    writeFileAtomic(broken,Bytes{8});
    const auto copy=temp.path/"Graph 2.tgp";
    rejects([&]{(void)imports.insertFiles(std::array{source,broken});},"Invalid batch member was accepted");
    require(imports.entries().empty()&&!std::filesystem::exists(copy),"Failed batch left a ToolGraph copy or entry");

    const auto cue=external/"External.sgp";
    writeFileAtomic(cue,dm::newBlankSegment("External").encode());
    const auto added=imports.insertFiles(std::array{source,cue});
    require(added.size()==2&&added[0]->path()==std::filesystem::canonical(copy)&&
        added[1]->path()==std::filesystem::canonical(cue)&&!added[0]->dirty()&&imports.dirty(),
        "Insert did not copy only the external ToolGraph");
    require(readFile(copy)==graphBytes&&readFile(source)==graphBytes&&readFile(occupied)==Bytes{6,7},
        "Insert changed the ToolGraph or overwrote an existing file");
    rejects([&]{(void)imports.insertFiles(std::array{source});},"Duplicate imported GUID was accepted");
    imports.save(importsPath);
    const auto reopenedImports=project::Session::load(importsPath);
    require(reopenedImports.entries()[0].storedReference=="Graph 2.tgp"&&
        reopenedImports.entries()[0].document->bytes()==graphBytes&&!reopenedImports.dirty(),
        "Project did not restore the local ToolGraph and its opaque data");
}
void projectDuplicateRename() {
    Temp temp;
    const auto home=temp.path/"Original";
    const auto assets=home/"Clips";
    std::filesystem::create_directories(assets);
    std::filesystem::create_directory(home/"Empty");
    const auto path=home/"Original.pro";
    const auto source=assets/"Cue.sgp";
    auto cue=std::make_shared<project::Document>(dm::newSegment("Cue"),true);
    cue->save(source);
    auto links=dm::newContainer("Links");
    dm::appendContainedLink(links,cue->root(),source.generic_string(),"cue");
    project::Session session("Original");
    session.add(cue);
    session.add(std::make_shared<project::Document>(std::move(links),true));
    session.save(path);
    cue->apply("Tempo",[](auto& root){dm::setInitialTempo(root,133);});
    session.add(std::make_shared<project::Document>(dm::newBlankSegment("Draft"),true));
    const auto saved=readFile(path), originalCue=readFile(source);
    const auto copy=temp.path/"Duplicate"/"Duplicate.pro";
    session.duplicateProject(copy);
    require(readFile(path)==saved&&readFile(source)==originalCue&&session.dirty(),"Duplicate modified the source Project");
    auto reopened=project::Session::load(copy);
    require(dm::inspectProject(reopened.project().root()).identity!=dm::inspectProject(session.project().root()).identity&&
        reopened.entries().size()==3&&std::filesystem::is_directory(copy.parent_path()/"Empty"),"Duplicate lost Project data");
    const auto copiedCue=reopened.entries()[0].document;
    const auto copiedLinks=reopened.entries()[1].document;
    require(copiedCue&&copiedLinks&&reopened.entries()[2].document&&copiedCue->segment().tempos.front().bpm==133,
        "Duplicate lost the edited or unsaved documents");
    const auto reference=dm::inspectContainer(copiedLinks->root()).objects.front().reference;
    require(reference&&project::resolveReference(copiedLinks->path(),reference->filename).path==copiedCue->path()&&
        copiedCue->path()==std::filesystem::canonical(copy.parent_path()/"Clips"/"Cue.sgp"),"Duplicate refers to the original Cue");
    const auto copiedBytes=readFile(copy);
    rejects([&]{session.duplicateProject(copy);},"Duplicate replaced an existing Project");
    require(readFile(copy)==copiedBytes,"Refused duplicate modified the destination");
    writeFileAtomic(copy.parent_path()/"Taken.pro",saved);
    rejects([&]{reopened.renameProject("Taken");},"Rename replaced another Project");
    reopened.renameProject("Renamed");
    require(reopened.name()=="Renamed"&&!std::filesystem::exists(copy)&&readFile(reopened.project().path())==copiedBytes&&
        project::Session::load(reopened.project().path()).entries()[0].document->path()==copiedCue->path(),
        "Project rename rewrote content or broke relative references");
}
void halionProjectPaths() {
    namespace fs=std::filesystem;
    Temp temporary;
    const auto parent=fs::canonical(temporary.path);
    const auto source=parent/"Original";
    const auto original=source/"Original.pro";
    const auto relocated=parent/"Relocated"/"Relocated.pro";
    const auto duplicate=parent/"Duplicate"/"Duplicate.pro";
    const auto asset=source/"Presets"/"音色.vstpreset";
    const auto external=parent/"External.vstpreset";
    fs::create_directories(asset.parent_path());
    fs::create_directories(source/"Scores");
    fs::create_directory(relocated.parent_path());
    writeFileAtomic(asset,Bytes{1,2,3});
    writeFileAtomic(external,Bytes{4,5,6});
    const auto stored=project::storeHalionProgramPath(original,asset);
    require(stored=="Presets/音色.vstpreset"&&project::resolveHalionProgramPath(original,stored)==asset&&
        project::storeHalionProgramPath(original,external)==external.string()&&
        project::storeHalionProgramPath({},asset)==asset.string()&&project::resolveHalionProgramPath({},stored).empty()&&
        project::resolveHalionProgramPath({},asset)==asset,"HALion Program path used the wrong base");
    const auto local=[&](std::string location){
        return dm::HalionProgramReference{dm::HalionProgramSource::localFile,"Test Program","Local Presets",std::move(location)};
    };
    dm::BandInstrument part;
    part.flags|=1u;
    part.halionProgram=local(stored);
    auto band=dm::newBand("Sounds",false);
    dm::insertBandInstrument(band,part);
    part.pchannel=1;
    part.halionProgram=local(external.string());
    dm::insertBandInstrument(band,part);
    const auto standalone=std::make_shared<project::Document>(band,true);
    standalone->apply("Choose Program before saving the Project",[&](auto& root){
        auto value=dm::inspectBand(root).instruments.front();
        value.halionProgram=local(asset.string());
        dm::changeBandInstrument(root,0,value);
    });
    auto score=dm::newSegment("Score",true);
    const auto embedded=dm::inspectBands(score).front().address;
    auto first=dm::inspectBand(dm::bandAt(score,embedded)).instruments.front();
    first.halionProgram=local(stored);
    dm::changeBandInstrument(dm::bandAt(score,embedded),0,first);
    const auto song=std::make_shared<project::Document>(std::move(score),true);
    auto style=dm::newStyle("Style");
    const auto styleBand=dm::addStyleBand(style,"Style Band");
    part.pchannel=0;
    part.halionProgram=local(stored);
    dm::insertBandInstrument(dm::bandAt(style,styleBand),part);
    const auto motif=dm::addStylePattern(style,"Motif",0,true);
    const auto motifBand=dm::setStyleMotifBand(style,motif,band);
    project::Session session("Original");
    session.add(standalone);
    session.save(original);
    require(dm::inspectBand(standalone->root()).instruments.front().halionProgram->location==stored,
        "The first Project save did not make a local Program portable");
    session.add(song,source/"Scores");
    session.add(std::make_shared<project::Document>(std::move(style),true));
    session.save(original);
    const auto sourceBytes=readFile(original);
    const auto sourceSong=song->path();
    const auto sourceSongBytes=readFile(sourceSong);
    const auto location=[](const project::Session& saved,std::size_t index,dm::BandAddress address,std::size_t row=0){
        return dm::inspectBand(dm::bandAt(saved.entries().at(index).document->root(),address)).instruments.at(row).halionProgram->location;
    };
    // Both the old undo revision and the new revision must resolve after Save As.
    song->apply("Change Program label",[&](auto& root){
        auto value=first;
        value.halionProgram->name="Renamed Program";
        dm::changeBandInstrument(dm::bandAt(root,embedded),0,value);
    });
    const auto blocked=relocated.parent_path()/"Blocked.pro";
    fs::create_directory(blocked);
    rejects([&]{session.save(blocked);},"Save As replaced a directory");
    require(session.project().path()==original&&song->path()==sourceSong&&song->dirty()&&
        std::ranges::distance(fs::directory_iterator(relocated.parent_path()))==1,
        "Failed Save As published children or changed the live Project");
    session.save(relocated);
    const auto saved=project::Session::load(relocated);
    const auto requireAsset=[&](const project::Session& copy,const fs::path& expected){
        for(const auto& value:{location(copy,0,{}),location(copy,1,embedded),location(copy,2,styleBand),location(copy,2,motifBand)}){
            const auto path=project::resolveHalionProgramPath(copy.project().path(),value);
            require(fs::equivalent(path,expected),"Copied Band did not resolve its Program");
        }
        require(location(copy,0,{},1)==external.string(),"An absolute Program reference was rewritten");
    };
    requireAsset(saved,asset);
    require(session.undo(*song)&&fs::equivalent(project::resolveHalionProgramPath(relocated,location(session,1,embedded)),asset),
        "Save As did not rebase HALion references in Undo");
    const auto reopened=project::Session::load(original);
    requireAsset(reopened,asset);
    require(readFile(original)==sourceBytes&&readFile(sourceSong)==sourceSongBytes&&song->path()!=sourceSong,
        "Save As modified the source Project or its child document");
    reopened.duplicateProject(duplicate);
    const auto copied=project::Session::load(duplicate);
    const auto copiedAsset=duplicate.parent_path()/"Presets"/asset.filename();
    fs::rename(source,parent/"Disabled original");
    requireAsset(copied,copiedAsset);
    require(readFile(copiedAsset)==Bytes{1,2,3},"Duplicate Project did not copy its local Program bytes");
}
void projectTreePaths() {
    namespace fs=std::filesystem;
    Temp temp;
    const auto home=fs::canonical(temp.path);
    const auto projectFile=home/"Study.pro";
    const auto folder=home/"Folder";
    const auto moved=home/"Renamed";
    fs::create_directory(folder);
    project::Session session("Study");
    session.save(projectFile);
    auto cue=std::make_shared<project::Document>(dm::newSegment("Cue"),true);
    session.add(cue,folder);
    session.save(projectFile);
    require(cue->path()==folder/"Cue.sgp","A draft was saved outside its selected folder");

    auto links=dm::newContainer("Links");
    dm::appendContainedLink(links,cue->root(),"Folder\\Cue.sgp","cue");
    auto container=std::make_shared<project::Document>(std::move(links),true);
    session.add(container);
    session.save(projectFile);
    session.setPChannelName(0,"Local Edit");
    cue->apply("Tempo",[](auto& root){dm::setInitialTempo(root,137);});
    session.moveProjectPath(folder,moved);
    require(!fs::exists(folder)&&cue->path()==moved/"Cue.sgp"&&cue->dirty(),"Folder rename lost its live document");
    const auto verifyLink=[&](const fs::path& target){
        const auto disk=project::Session::load(projectFile);
        require(disk.entries()[0].document&&disk.entries()[0].document->path()==target,
            "Moved Project entry could not be reopened");
        const auto& onDisk=*disk.entries()[1].document;
        const auto link=dm::inspectContainer(onDisk.root()).objects.at(0).reference;
        require(link&&project::resolveReference(onDisk.path(),link->filename).path==target,
            "A Container link did not follow the Project move");
        require(dm::projectPChannelName(disk.project().root(),0).empty()&&
            disk.entries()[0].document->segment().tempos.front().bpm!=137,"The move saved unrelated edits");
    };
    verifyLink(moved/"Cue.sgp");
    session.moveProjectPath(cue->path(),home/"Cue.sgp");
    verifyLink(home/"Cue.sgp");

    const auto copied=session.pasteSegment(cue->snapshot(),moved);
    require(copied->path()==moved/"Cue.sgp"&&copied->segment().tempos.front().bpm==137&&
        dm::objectIdentity(copied->root())!=dm::objectIdentity(cue->root()),"Paste did not make an independent Segment");
    session.save(projectFile);
    const auto before=readFile(projectFile);
    rejects([&]{session.removeProjectPath(moved,[]{throw std::runtime_error("Trash unavailable");});},
            "Failed Trash operation appeared to succeed");
    require(readFile(projectFile)==before&&session.entries().size()==3&&fs::exists(copied->path()),
        "Failed deletion changed the Project or its files");
    const auto removed=session.removeProjectPath(moved,[&]{fs::rename(moved,home/"Trash");});
    require(removed==std::vector{copied}&&project::Session::load(projectFile).entries().size()==2&&
        fs::exists(cue->path()),"Folder deletion left stale Project entries or removed a sibling");
    fs::create_directory(moved);
    const auto source=home/"Trash"/"Cue.sgp";
    const auto copyBytes=readFile(source);
    const auto inserted=session.insertFiles(std::array{source},moved);
    require(inserted.front()->path()==moved/"Cue.sgp"&&readFile(source)==copyBytes,
        "Insert Files into a folder changed the kind or moved its source");

    auto localLinks=dm::newContainer("Local Links");
    dm::appendContainedLink(localLinks,inserted.front()->root(),"Cue.sgp","local");
    dm::appendContainedLink(localLinks,cue->root(),"../Cue.sgp","outside");
    session.add(std::make_shared<project::Document>(std::move(localLinks),true),moved);
    session.save(projectFile);
    inserted.front()->apply("Tempo",[](auto& root){dm::setInitialTempo(root,153);});
    fs::create_directory(moved/"Empty");
    writeFileAtomic(moved/"other-input",Bytes{1,2,3});
    auto draft=std::make_shared<project::Document>(dm::newSegment("Draft"),true);
    session.add(draft);
    session.moveProjectDraft(*draft,moved/"Empty");
    rejects([&]{session.copyProjectFolder(moved,moved/"Empty");},"Copy accepted a descendant of its source");
    const auto previous=readFile(inserted.front()->path());
    const auto group=session.copyProjectFolder(moved,home);
    require(group.directory==home/"Renamed 2"&&group.documents.size()==3&&
        readFile(group.directory/"other-input")==Bytes{1,2,3}&&readFile(inserted.front()->path())==previous,
        "Folder copy lost a document or asset, or modified the source");
    const auto& copiedCue=*group.documents.front();
    const auto& copiedLinks=*group.documents[1];
    const auto groupLinks=dm::inspectContainer(copiedLinks.root()).objects;
    require(copiedCue.segment().tempos.front().bpm==153&&
        dm::objectIdentity(copiedCue.root())!=dm::objectIdentity(inserted.front()->root())&&
        group.documents.back()->path()==group.directory/"Empty"/"Draft.sgp",
        "Folder copy lost edited, unsaved or independent document data");
    require(groupLinks[0].reference&&groupLinks[0].reference->identity==dm::objectIdentity(copiedCue.root())&&
        project::resolveReference(copiedLinks.path(),groupLinks[0].reference->filename).path==copiedCue.path()&&
        groupLinks[1].reference&&groupLinks[1].reference->identity==dm::objectIdentity(cue->root())&&
        project::resolveReference(copiedLinks.path(),groupLinks[1].reference->filename).path==cue->path(),
        "Folder copy did not distinguish internal links from links to the original Project");
    session.save(projectFile);
    const auto reopened=project::Session::load(projectFile);
    require(reopened.entries().size()==8&&std::ranges::all_of(reopened.entries(),[](const auto& entry){return entry.document!=nullptr;}),
        "Folder copy did not survive saving and reopening the Project");
}
void projectReferenceRecovery() {
    Temp temp;
    project::Session source;
    auto scene=std::make_shared<project::Document>(dm::newSegment("Scene"),true);
    source.add(scene);
    source.add(std::make_shared<project::Document>(dm::newSegment("Other"),true));
    const auto projectPath=temp.path/"Recovery.pro";
    source.save(projectPath);
    const auto projectBytes=readFile(projectPath);
    const auto sceneBytes=readFile(scene->path());
    const auto mappedPath=temp.path/"Mapped Scene.sgp";
    const project::PathMappings mappings{{scene->path().filename().string(),mappedPath}};
    auto tree=project::Session::load(projectPath,mappings);
    auto script=project::Session::load(projectPath,mappings);
    const auto child=*tree.entries().front().reference;
    const auto other=script.entries().back().document;
    require(!tree.entries().front().document&&!tree.retryReference(child)&&!tree.entries().front().problem.empty(),
        "Missing Project reference unexpectedly recovered");
    writeFileAtomic(mappedPath,Bytes{1,2,3});
    require(!tree.retryReference(child)&&!tree.entries().front().problem.empty(),
        "Invalid RIFF replaced the unavailable Project entry");
    writeFileAtomic(mappedPath,other->bytes());
    require(!tree.retryReference(child)&&tree.entries().front().problem=="Referenced document identity differs from Project",
        "Retry accepted a different Project document at the same location");

    writeFileAtomic(mappedPath,sceneBytes);
    const auto restored=tree.retryReference(child);
    require(restored&&restored->bytes()==sceneBytes&&tree.entries().front().problem.empty()&&
        tree.retryReference(child)==restored&&!tree.dirty(),"Retry failed to restore the original clean Project entry");

    other->apply("Tempo",[](auto& root){dm::setInitialTempo(root,133);});
    require(script.recoverReferences(std::array{scene->path()}).empty(),
        "Recovery replaced an entry for an unrelated resolved path");
    const std::array paths{std::filesystem::canonical(mappedPath)};
    const auto recovered=script.recoverReferences(paths);
    require(recovered.size()==1&&recovered.front()->bytes()==sceneBytes&&script.recoverReferences(paths).empty()&&
        script.entries().size()==2&&script.entries().back().document==other&&other->dirty()&&
        other->segment().tempos.front().bpm==133,"Recovery lost an open edit or duplicated a Project entry");
    script.discardDocumentChanges(*other);
    require(!script.dirty()&&script.project().bytes()==projectBytes,"Recovery changed the saved Project reference");
    script.save(projectPath);
    require(readFile(projectPath)==projectBytes&&readFile(mappedPath)==sceneBytes,
        "Unchanged save after recovery rewrote Project or child data");
}
void projectScriptImport() {
    Temp temp;
    const auto external=temp.path/"external";
    std::filesystem::create_directory(external);
    const auto source=external/"Picked.spp";
    project::Document original(dm::newScript("Script5"));
    original.save(source);
    const auto sourceBytes=readFile(source);
    const auto occupied=temp.path/"Picked.spp";
    project::Document(dm::newScript("Unrelated")).save(occupied);
    const auto occupiedBytes=readFile(occupied);

    const auto projectPath=temp.path/"Target.pro";
    project::Session target;
    target.save(projectPath);
    const auto sourceIdentity=dm::objectIdentity(original.root());
    const auto imported=target.importScript(source,sourceIdentity);
    require(imported->path()==temp.path/"Picked 2.spp","Import replaced an existing Script or lost the source filename");
    require(dm::objectIdentity(imported->root())!=sourceIdentity,"Import reused the copied Script's object GUID");
    require(readFile(occupied)==occupiedBytes&&readFile(source)==sourceBytes,"Import changed an existing Script");
    require(target.importScript(imported->path())==imported&&target.entries().size()==1,"Import duplicated an owned Script");

    const auto alternate=external/"Other.spp";
    project::Document(dm::newScript("Other")).save(alternate);
    const auto other=target.importScript(alternate,sourceIdentity);
    require(readFile(other->path())==readFile(alternate),"Import changed the bytes of a distinct Script");
    const auto conflicting=external/"SameObject.spp";
    std::filesystem::copy_file(alternate,conflicting);
    const auto distinct=target.importScript(conflicting,sourceIdentity);
    require(dm::objectIdentity(distinct->root())!=dm::objectIdentity(other->root()),"Import reused an owned object GUID");

    const auto runtime=external/"Runtime.SPT";
    std::filesystem::copy_file(source,runtime);
    const auto runtimeImport=target.importScript(runtime,sourceIdentity);
    require(runtimeImport->path()==temp.path/"Runtime.spp"&&readFile(runtimeImport->path())==sourceBytes,
        "Runtime import changed the source identity or did not create a design Script");
    require(readFile(runtime)==sourceBytes,"Runtime import changed its input");
    const auto conflictingRuntime=external/"SameRuntime.spt";
    std::filesystem::copy_file(runtime,conflictingRuntime);
    const auto separateRuntime=target.importScript(conflictingRuntime,sourceIdentity);
    require(dm::objectIdentity(separateRuntime->root())!=sourceIdentity,
        "Runtime import reused an object GUID already owned by the receiving Project");

    target.save(projectPath);
    const auto restored=project::Session::load(projectPath);
    require(restored.entries().size()==5&&restored.entries()[0].document&&
        restored.entries()[0].document->bytes()==imported->bytes()&&restored.entries()[1].document&&
        restored.entries()[1].document->bytes()==readFile(alternate)&&restored.entries()[2].document&&
        restored.entries()[2].document->bytes()==distinct->bytes()&&restored.entries()[3].document&&
        restored.entries()[3].document->bytes()==sourceBytes&&restored.entries()[4].document&&
        restored.entries()[4].document->bytes()==separateRuntime->bytes(),"Project reload lost an imported Script");
}

void projectSaveAsClose() {
    Temp temp;
    const auto source=temp.path/"source",destination=temp.path/"copies"/"scores";
    std::filesystem::create_directories(source/"media");
    std::filesystem::create_directories(destination);
    project::Document cue(dm::newSegment("External Cue",true));
    cue.save(source/"media"/"Cue.sgp");

    auto nested=dm::newContainer("Nested Content");
    dm::appendContainedLink(nested,cue.root(),"media\\Cue.sgp","nested link");
    auto embedded=dm::newSegment("Embedded Cue",true);
    dm::setEmbeddedContainer(embedded,nested);
    auto content=dm::newContainer("Content");
    dm::appendContainedLink(content,cue.root(),"media\\Cue.sgp","linked cue");
    dm::appendContainedCopy(content,embedded,"embedded cue");
    auto segment=dm::newSegment("Owner");
    dm::setEmbeddedContainer(segment,content);
    auto owner=std::make_shared<project::Document>(std::move(segment),true);
    auto peerRoot=dm::newSegment("Peer");
    const auto triggerTrack=dm::addTrack(peerRoot,dm::TrackType::segmentRefs);
    dm::SegmentTrigger trigger;
    trigger.reference=dm::SegmentTriggerReference{dm::objectIdentity(owner->root()),"Owner.sgp","Owner"};
    dm::setSegmentTrigger(peerRoot,triggerTrack,{},trigger);
    auto peer=std::make_shared<project::Document>(std::move(peerRoot),true);
    project::Session session("Close Study");
    session.add(owner);session.add(peer);
    const auto projectPath=source/"Study.pro";
    session.save(projectPath);
    const auto original=owner->path();
    const auto originalBytes=readFile(original),peerBytes=readFile(peer->path());

    const auto expectReferences=[&](const project::Document& document){
        const auto view=dm::inspectContainer(*dm::embeddedContainer(document.root()));
        require(view.objects[1].payload&&dm::objectIdentity(*view.objects[1].payload)==dm::objectIdentity(embedded),
            "Save As changed embedded object identity");
        const std::vector<project::DocumentSnapshot> empty;
        project::ContainerResolver resolver(empty);
        const auto snapshot=document.snapshot();
        const auto& copy=resolver.alias(snapshot,"embedded cue");
        const auto expected=std::filesystem::canonical(cue.path());
        require(resolver.alias(snapshot,"linked cue").path()==expected&&resolver.alias(copy,"nested link").path()==expected,
            "Relative link lost its target in the active revision or history");
    };
    const auto setSubject=[](project::Document& document,const std::string& text){
        document.apply(text,[&](auto& root){dm::setSegmentInfo(root,"USBJ",text);});
    };
    setSubject(*owner,"first");setSubject(*owner,"second");setSubject(*peer,"peer edit");
    require(session.undo(*owner)&&owner->redoLabel()=="second","Redo was not prepared");
    const auto revision=owner->revision();
    const auto before=owner->bytes();
    const auto alias=destination/"peer-alias.sgp";
    std::filesystem::create_hard_link(peer->path(),alias);
    rejects([&]{session.saveDocument(*owner,alias);},"Save As overwrote an alias of a Project peer");
    rejects([&]{session.saveDocument(*owner,destination/"missing"/"file.sgp");},"Save As to missing directory passed");
    require(owner->path()==original&&owner->bytes()==before&&owner->revision()==revision&&owner->redoLabel()=="second",
        "Failed Save As changed path, data or history");

    const auto newPath=destination/"Owner Copy.sgp";
    const auto peerBeforeFailedPublish=peer->bytes();
    const auto savedSerial=owner->saveSerial();
    rejects([&]{session.saveDocument(*owner,newPath,[](const std::filesystem::path&,ByteView){
        throw std::runtime_error("Publication failed");
    });},"Save As ignored a publisher failure");
    require(!std::filesystem::exists(newPath)&&owner->path()==original&&owner->bytes()==before&&owner->dirty()
        &&owner->saveSerial()==savedSerial&&owner->redoLabel()=="second"&&peer->bytes()==peerBeforeFailedPublish,
        "Failed publication changed the document or linked peer");
    session.saveDocument(*owner,newPath);
    require(owner->path()==newPath&&!owner->dirty()&&session.dirty()&&readFile(original)==originalBytes,
        "Save As changed the original or lost its Project update");
    const auto expectPeerReference=[&](const project::Document& document){
        const auto& events=document.segment().triggers.at(0).events;
        require(events.size()==1&&events[0].reference&&events[0].reference->identity==dm::objectIdentity(owner->root())&&
            project::resolveReference(document.path(),events[0].reference->filename).path==std::filesystem::canonical(newPath),
            "Peer's GUID and filename no longer resolve together");
    };
    expectPeerReference(*peer);
    require(session.needsCoordinatedSave(*peer)&&readFile(peer->path())==peerBytes,"Save As published a partial Project update");
    rejects([&]{session.saveDocument(*peer,peer->path());},"A single-file save bypassed the coordinated reference update");
    require(session.undo(*peer),"Incoming reference rewrite lost peer Undo");expectPeerReference(*peer);
    require(session.redo(*peer),"Incoming reference rewrite lost peer Redo");expectPeerReference(*peer);
    expectReferences(*owner);
    require(session.undo(*owner),"Save As removed Undo");expectReferences(*owner);
    require(session.redo(*owner)&&session.redo(*owner),"Save As removed Redo");expectReferences(*owner);
    const auto peerBefore=peer->bytes();
    session.discardDocumentChanges(*owner);
    require(!owner->dirty()&&!owner->canUndo()&&!owner->canRedo()&&owner->bytes()==readFile(newPath)&&
        peer->dirty()&&peer->bytes()==peerBefore&&readFile(peer->path())==peerBytes,"Discard affected the peer or lost its save checkpoint");
    expectReferences(*owner);
    session.discardDocumentChanges(*peer);
    expectPeerReference(*peer);
    require(dm::segmentInfo(peer->root(),"USBJ").empty()&&peer->dirty()&&!peer->canRedo(),
        "Discard dropped the mandatory reference update or retained a user edit");
    auto draft=std::make_shared<project::Document>(dm::newBlankSegment("Unsaved draft"),true);
    session.add(draft);session.discardDocumentChanges(*draft);
    require(session.entries().size()==2,"Discard left a new document in the Project");

    const auto blocked=source/"Blocked.pro";
    std::filesystem::create_directory(blocked);
    const auto oldProject=readFile(projectPath);
    rejects([&]{session.save(blocked);},"Project save to a directory passed");
    require(readFile(projectPath)==oldProject&&readFile(peer->path())==peerBytes&&session.needsCoordinatedSave(),
        "Project save failure published mismatched references");
    const auto updatedPeer=peer->bytes();
    session.save(projectPath);
    const auto restored=project::Session::load(projectPath);
    require(restored.entries().size()==2&&restored.entries()[0].document&&restored.entries()[1].document&&
        restored.entries()[0].document->path()==std::filesystem::canonical(newPath)&&
        restored.entries()[1].document->bytes()==updatedPeer&&readFile(original)==originalBytes,"Project did not retain new path or saved edits");
    expectReferences(*restored.entries()[0].document);
    expectPeerReference(*restored.entries()[1].document);
}
void documentTextValidation() {
    auto root=dm::newSegment("Valid");const Bytes invalid{0,0xd8,0,0};
    auto named=root;named.find("LIST","UNFO")->find("UNAM")->data=invalid;
    rejects([&]{(void)project::Document(named);},"Invalid document name reached the editor");
    auto band=root;
    const auto corruptBand=[&](auto&& self,Chunk& chunk)->bool {
        if(chunk.type=="DMBD"){chunk.find("LIST","UNFO")->find("UNAM")->data=invalid;return true;}
        for(auto& child:chunk.children)if(self(self,child))return true;return false;
    };
    require(corruptBand(corruptBand,band),"Test Band missing");
    rejects([&]{(void)project::Document(band);},"Invalid embedded Band name reached paint");
    project::Document active(root);const auto before=active.bytes();
    rejects([&]{active.apply("Invalid author",[&](auto& r){r.find("LIST","UNFO")->children.push_back(leaf("UART",invalid));});},"Invalid Info text accepted");
    require(active.bytes()==before&&!active.dirty()&&!active.canUndo(),"Rejected metadata changed current document or history");
    auto unknownTrack=band.find("LIST","trkl")->children.at(3);
    std::fill(unknownTrack.find("trkh")->data.begin(),unknownTrack.find("trkh")->data.begin()+16,0);
    root.find("LIST","trkl")->children.push_back(unknownTrack);
    root.children.push_back(container("RIFF","OTHR",{container("LIST","UNFO",{leaf("UNAM",invalid)})}));
    require(project::Document(root).bytes()==root.encode(),"Unknown form was decoded or rewritten");
}
void segmentVersion() {
    auto root=dm::newBlankSegment("Version");
    require(dm::segmentVersion(root)==dm::SegmentVersion{1,0,0,0},"New Segment default is not 1.0.0.0");
    auto* version=root.find("vers");
    version->data.push_back(0x91);
    version->padding=0x7f;
    const auto untouched=root;
    project::Document document(root);
    require(!document.apply("No change",[](auto& chunk){dm::setSegmentVersion(chunk,{1,0,0,0});}),"Same version was an edit");
    const dm::SegmentVersion values{2,65535,258,772};
    document.apply("Version",[&](auto& chunk){dm::setSegmentVersion(chunk,values);});
    version=root.find("vers");
    version->data={0xff,0xff,2,0,4,3,2,1,0x91};
    require(document.bytes()==root.encode()&&dm::segmentVersion(document.root())==values,
        "Version changed unrelated data or used the wrong word order");
    require(document.undo()&&document.bytes()==untouched.encode(),"Version undo did not restore all bytes");
    require(document.redo()&&document.bytes()==root.encode(),"Version redo did not restore all bytes");
    auto malformed=root;
    malformed.find("vers")->data.resize(4);
    rejects([&]{dm::setSegmentVersion(malformed,values);},"Short version was overwritten");
    require(malformed.find("vers")->data.size()==4,"Rejected version edit changed bytes");
}
void projectSegmentGuid() {
    Temp temp;
    const auto path=temp.path/"Identity.pro";
    auto source=dm::newSegment("Target");
    const auto previous=*dm::objectIdentity(source),replacement=dm::newGuid();
    auto owner=dm::newSegment("Cue");
    const auto track=dm::addTrack(owner,dm::TrackType::segmentRefs);
    dm::SegmentTrigger trigger;
    trigger.reference=dm::SegmentTriggerReference{previous,"Target.sgp","Target"};
    dm::setSegmentTrigger(owner,track,{},trigger);
    auto& reference=owner.find("LIST","trkl")->children[track].find("LIST","segt")->find("LIST","lsgl")->children.front();
    const auto projectBinding=leaf("jzfr",Bytes(32,0x81));
    reference.find("LIST","DMRF")->children.push_back(projectBinding);

    auto embedded=dm::newSegment("Uses Copy");
    dm::setSegmentTrigger(embedded,dm::addTrack(embedded,dm::TrackType::segmentRefs),{},trigger);
    auto local=dm::newContainer("Local");
    dm::appendContainedCopy(local,source,"copy");
    dm::setEmbeddedContainer(embedded,local);
    auto links=dm::newContainer("Links");
    dm::appendContainedLink(links,source,"Target.sgp","linked");
    dm::appendContainedCopy(links,source,"copied");
    const auto originalCopy=dm::inspectContainer(links).objects.at(1).payload->encode();

    project::Session session("Identity");
    auto target=std::make_shared<project::Document>(source,true);
    auto cue=std::make_shared<project::Document>(owner,true);
    auto localDoc=std::make_shared<project::Document>(embedded,true);
    auto containerDoc=std::make_shared<project::Document>(links,true);
    for(const auto& document:{target,cue,localDoc,containerDoc})session.add(document);
    session.save(path);
    const auto beforeProject=readFile(path);
    const auto beforeTarget=readFile(target->path()),beforeCue=readFile(cue->path()),beforeLinks=readFile(containerDoc->path());
    const auto binding=dm::inspectProject(session.project().root()).references.front().fileId;
    const auto cueIdentity=[&]{return cue->segment().triggers.front().events.front().reference->identity;};
    const auto containerIdentity=[&]{return dm::inspectContainer(containerDoc->root()).objects.front().reference->identity;};
    require(!session.changeSegmentGuid(*target,previous)&&!session.needsIdentitySave(),"Current GUID created a history entry");
    rejects([&]{session.changeSegmentGuid(*target,*dm::objectIdentity(owner));},"Duplicate GUID accepted");
    require(target->bytes()==beforeTarget&&cue->bytes()==beforeCue&&!target->canUndo(),"Collision changed the documents");
    cue->apply("Author",[](auto& root){dm::setSegmentInfo(root,"UART","Composer");});
    require(session.changeSegmentGuid(*target,replacement)&&session.needsIdentitySave(),"GUID edit was not applied");
    require(dm::objectIdentity(target->root())==replacement&&cueIdentity()==replacement&&containerIdentity()==replacement,
        "SegmentRef or Container did not follow the GUID edit");
    require(localDoc->bytes()==embedded.encode()&&dm::inspectContainer(containerDoc->root()).objects.at(1).payload->encode()==originalCopy,
        "Embedded copy or the reference in its local scope changed");
    require(cue->undoLabel()=="Author"&&session.undo(*cue)&&cueIdentity()==replacement&&session.redo(*cue)&&cueIdentity()==replacement,
        "Undo/redo in a referring document restored a stale GUID");
    require(session.segmentForGuid(previous)==target,"Queued playback lost its Segment identity");
    require(session.undo(*target)&&cueIdentity()==previous&&containerIdentity()==previous,"Undo did not restore the referring GUIDs");
    require(session.redo(*target)&&cueIdentity()==replacement&&containerIdentity()==replacement,"Redo did not restore the referring GUIDs");

    const auto blocked=temp.path/"Directory.pro";
    std::filesystem::create_directory(blocked);
    rejects([&]{session.save(blocked);},"Project save over a directory unexpectedly succeeded");
    require(readFile(path)==beforeProject&&readFile(target->path())==beforeTarget&&readFile(cue->path())==beforeCue&&
        readFile(containerDoc->path())==beforeLinks&&session.needsIdentitySave()&&target->dirty(),
        "Failed GUID save published a child revision or cleared the pending edit");
    session.save(path);
    require(!session.needsIdentitySave()&&!session.dirty(),"Successful GUID save did not advance checkpoints");
    auto reopened=project::Session::load(path);
    const auto refs=dm::inspectProject(reopened.project().root()).references;
    require(refs.front().objectId==replacement&&refs.front().fileId==binding,"Project object GUID or file association is wrong");
    for(const auto& entry:reopened.entries())require(entry.document!=nullptr,"Saved Project could not reopen a member");
    const auto& reloadedCue=reopened.entries().at(1).document->root();
    const auto& reloadedRef=reloadedCue.find("LIST","trkl")->children[track].find("LIST","segt")->find("LIST","lsgl")->children.front();
    require(reloadedRef.find("LIST","DMRF")->find("jzfr")->encode()==projectBinding.encode(),"Producer association bytes changed");
    require(reopened.entries().at(1).document->segment().triggers.front().events.front().reference->identity==replacement,
        "Reopened SegmentRef has the wrong GUID");
    const std::array catalog{reopened.entries().front().document->snapshot()};
    project::ContainerResolver resolver(catalog);
    auto containerSnapshot=reopened.entries().back().document->snapshot();
    require(dm::objectIdentity(resolver.alias(containerSnapshot,"linked").root())==replacement&&
        dm::objectIdentity(resolver.alias(containerSnapshot,"copied").root())==previous,"Reopened Container aliases lost link or copy semantics");
    require(session.undo(*target),"Undo after save failed");
    session.save(path);
    require(dm::inspectProject(project::Session::load(path).project().root()).references.front().objectId==previous,
        "Undo after save did not restore the persisted GUID");

    auto graph=dm::newToolGraph("Graph");
    dm::appendVelocityTool(graph,{0,1});
    dm::appendVelocityTool(graph,{4});
    dm::setToolName(graph,0,"Named Tool");
    dm::setToolChannels(graph,1,{},false);
    dm::setToolPChannelGroups(graph,{{0,1},{4}});
    graph.children.push_back(container("LIST","tglu",{leaf("chcu",{1,2})}));
    const auto initialGraph=graph.encode();
    const auto runtime=dm::runtimeToolGraph(graph);
    const auto runtimeTools=dm::inspectToolGraph(runtime);
    require(!runtime.find("LIST","tglu")&&!runtime.find("LIST","mpcg")&&
        runtimeTools.size()==1&&runtimeTools.front().channels==std::vector<std::uint32_t>{0,1}&&
        runtimeTools.front().enabled&&runtimeTools.front().name.empty()&&runtimeTools.front().index==0&&
        dm::objectIdentity(runtime)==dm::objectIdentity(graph)&&
        dm::documentVersion(runtime)==dm::initialToolGraphVersion&&graph.encode()==initialGraph,
        "Runtime ToolGraph did not preserve active Tools and leave the design unchanged");

    project::Session graphs("Graphs");
    auto graphDocument=std::make_shared<project::Document>(graph,true);
    auto graphLinks=dm::newContainer("Graph Links");
    dm::appendContainedLink(graphLinks,graph,"Graph.tgp","Reference",true);
    dm::appendContainedCopy(graphLinks,graph,"Copy");
    auto graphContainer=std::make_shared<project::Document>(graphLinks,true);
    graphs.add(graphDocument);
    graphs.add(graphContainer);
    const auto graphProject=temp.path/"Graphs.pro";
    graphs.save(graphProject);
    require(graphs.runtimeName(*graphDocument)=="Graph.tgr","Saved ToolGraph runtime name was not available");
    const auto graphRuntime=temp.path/"Rendered"/"Graph.tgr";
    require(graphs.setRuntimeDestination(*graphDocument,graphRuntime)&&
        graphs.runtimeName(*graphDocument)==graphRuntime.generic_string(),"ToolGraph runtime default could not be changed");
    const auto oldGraphGuid=dm::objectIdentity(graph);
    const auto newGraphGuid=dm::newGuid();
    const auto linkedGraphGuid=[&]{return dm::inspectContainer(graphContainer->root()).objects.front().reference->identity;};
    require(graphs.changeDocumentGuid(*graphDocument,newGraphGuid)&&linkedGraphGuid()==newGraphGuid&&
        graphs.needsCoordinatedSave(*graphContainer),"ToolGraph GUID edit did not update its Container link");
    require(graphs.undo(*graphDocument)&&linkedGraphGuid()==oldGraphGuid&&
        graphs.redo(*graphDocument)&&linkedGraphGuid()==newGraphGuid,"ToolGraph history left a stale Container link");
    graphs.save(graphProject);
    const auto reopenedGraphs=project::Session::load(graphProject);
    require(reopenedGraphs.runtimeName(*reopenedGraphs.entries().front().document)==graphRuntime.generic_string(),
        "Coordinated ToolGraph design save reset the runtime destination");
    const auto reopenedLinks=dm::inspectContainer(reopenedGraphs.entries().at(1).document->root()).objects;
    require(dm::objectIdentity(reopenedGraphs.entries().front().document->root())==newGraphGuid&&
        reopenedLinks.front().reference->identity==newGraphGuid&&dm::objectIdentity(*reopenedLinks.at(1).payload)==oldGraphGuid,
        "Reopened ToolGraph GUID edit changed an embedded copy or lost its updated link");
}
void projectSegmentCopies() {
    Temp folder;
    auto path=folder.path/"Copies.pro";
    project::Session session;
    auto target=std::make_shared<project::Document>(dm::newSegment("Target"),true);
    auto caller=std::make_shared<project::Document>(dm::newSegment("Caller"),true);
    session.add(caller);session.add(target);
    session.save(path);
    session.openSegmentIdentity(*target);
    const auto targetId=dm::objectIdentity(target->root());
    dm::SegmentTrigger cue;
    cue.logical=cue.time=768;
    auto association=Bytes(32);
    putGuid(association,0,*target->projectFileId());
    cue.reference=dm::SegmentTriggerReference{targetId,"Target.sgp","Target",association};
    caller->apply("Trigger",[&](auto& root){dm::setSegmentTrigger(root,dm::addTrack(root,dm::TrackType::segmentRefs),{},cue);});
    session.save(path);
    const auto savedTarget=readFile(target->path()),savedCaller=readFile(caller->path()),savedProject=readFile(path);
    target->apply("Subject",[](auto& root){dm::setSegmentInfo(root,"USBJ","Draft");});
    const auto copyPath=folder.path/"Local.sgp";
    const auto copy=session.saveSegmentCopy(*target,copyPath);
    require(copy&&std::filesystem::equivalent(copy->path(),copyPath)&&dm::objectIdentity(copy->root())==targetId&&
        dm::segmentInfo(copy->root(),"USBJ")=="Draft"&&target->dirty()&&readFile(target->path())==savedTarget&&
        readFile(caller->path())==savedCaller&&readFile(path)==savedProject,"Local Save As replaced the source or rewrote the old reference");
    const auto exported=folder.path/"external";
    std::filesystem::create_directory(exported);
    require(!session.saveSegmentCopy(*caller,exported/"Caller.sgp")&&session.entries().size()==3,
        "An external copy joined the Project");
    const auto external=project::Document::load(exported/"Caller.sgp");
    require(external.segment().triggers.front().events.front().reference->filename=="..\\Target.sgp",
        "The external copy lost its relative dependency");
    rejects([&]{session.saveSegmentCopy(*target,copyPath);},"A racing Save As overwrote an existing file");
    require(session.canSaveSelectedDocuments()&&session.hasCommittedFileChanges(),"A published copy disabled individual closes");
    session.saveSelectedDocuments({});
    require(readFile(target->path())==savedTarget&&readFile(caller->path())==savedCaller,
        "Saving the Project's copy list wrote an unselected edit");
    auto reopened=project::Session::load(path);
    const auto a=reopened.entries()[0].document,b=reopened.entries()[1].document,c=reopened.entries()[2].document;
    require(a&&b&&c&&b->projectFileId()!=c->projectFileId(),"Two files sharing an on-disk GUID did not load");
    const auto copyBytes=readFile(c->path());
    require(!reopened.openSegmentIdentity(*c)&&reopened.openSegmentIdentity(*b)&&
        dm::objectIdentity(c->root())==targetId&&dm::objectIdentity(b->root())!=targetId&&b->dirty()&&
        reopened.segmentTriggerTarget(*a,a->segment().triggers.front().events.front())==b,
        "Opening the second duplicate lost the first GUID or reassigned a bound trigger");
    reopened.discardDocumentChanges(*b);
    require(!b->dirty()&&readFile(b->path())==savedTarget&&readFile(c->path())==copyBytes,
        "Discard persisted an in-memory repaired GUID");
    copy->renameSegment("CopyLogical");
    session.saveDocument(*copy,copy->path());
    require(dm::objectIdentity(project::Document::load(copyPath).root())!=targetId&&
        readFile(caller->path())==savedCaller&&readFile(target->path())==savedTarget,
        "Saving the copy did not establish an independent GUID");
}
void projectSegmentReplacement() {
    Temp folder;
    const auto projectPath=folder.path/"Replacement.pro";
    project::Session seed;
    const auto caller=std::make_shared<project::Document>(dm::newSegment("Caller"),true);
    const auto source=std::make_shared<project::Document>(dm::newSegment("Source"),true);
    const auto resident=std::make_shared<project::Document>(dm::newSegment("Resident"),true);
    seed.add(caller);seed.add(source);seed.add(resident);
    seed.save(projectPath);
    const auto oldId=dm::objectIdentity(resident->root()),sourceId=dm::objectIdentity(source->root());
    const auto residentFileId=resident->projectFileId();
    dm::SegmentTrigger cue;
    cue.logical=cue.time=3072;
    auto association=Bytes(32);
    putGuid(association,0,*residentFileId);
    cue.reference=dm::SegmentTriggerReference{oldId,"Resident.sgp","Resident",association};
    caller->apply("Trigger",[&](auto& root){dm::setSegmentTrigger(root,dm::addTrack(root,dm::TrackType::segmentRefs),{},cue);});
    seed.save(projectPath);
    const auto sourceBytes=readFile(source->path()),callerBytes=readFile(caller->path());
    const auto prepare=[&](const char* label){
        const auto dir=folder.path/label;
        std::filesystem::create_directory(dir);
        const auto path=dir/projectPath.filename();
        for(const auto& member:{projectPath,caller->path(),source->path(),resident->path()})
            std::filesystem::copy_file(member,dir/member.filename());
        return project::Session::load(path);
    };
    const auto edit=[](project::Document& document,const char* subject) {
        document.apply("Subject",[subject](auto& root){dm::setSegmentInfo(root,"USBJ",subject);});
    };
    const auto savedSubject=[](const std::filesystem::path& path){
        return dm::segmentInfo(project::Document::load(path).root(),"USBJ");
    };

    auto unloaded=prepare("unloaded");
    const auto& entries=unloaded.entries();
    const auto a=entries[0].document,b=entries[1].document,c=entries[2].document;
    unloaded.openSegmentIdentity(*b);
    edit(*b,"Incoming");
    const auto beforeOverwriting=readFile(unloaded.project().path());
    require(unloaded.saveSegmentCopy(*b,c->path(),true)==c&&c->name()=="Source"&&
        c->projectFileId()==residentFileId&&unloaded.openSegmentIdentity(*c)&&c->dirty(),
        "An unloaded destination did not become the copied Segment under the original file ID");
    require(!b->dirty()&&dm::segmentInfo(b->root(),"USBJ")=="Incoming"&&readFile(b->path())==sourceBytes&&
        readFile(a->path())==callerBytes&&readFile(unloaded.project().path())==beforeOverwriting&&
        savedSubject(c->path())=="Incoming","Overwriting the destination wrote other Project files");
    unloaded.saveSelectedDocuments({});
    auto reopened=project::Session::load(unloaded.project().path());
    const auto ra=reopened.entries()[0].document,rb=reopened.entries()[1].document,rc=reopened.entries()[2].document;
    require(ra&&rb&&rc&&!reopened.openSegmentIdentity(*rc)&&reopened.openSegmentIdentity(*rb)&&
        dm::objectIdentity(rc->root())==sourceId&&!reopened.segmentTriggerTarget(*ra,ra->segment().triggers.front().events.front()),
        "Reopening picked the wrong duplicate or treated the overwritten GUID as the old reference");
    require(readFile(ra->path())==callerBytes&&readFile(rb->path())==sourceBytes,"Closing without saving wrote an unselected Segment");

    for(const auto dirty:{false,true}){
        auto loaded=prepare(dirty?"dirty":"clean");
        const auto src=loaded.entries()[1].document,dst=loaded.entries()[2].document;
        loaded.openSegmentIdentity(*dst);
        loaded.openSegmentIdentity(*src);
        edit(*src,"Incoming");
        if(dirty)edit(*dst,"ResidentDraft");
        require(!loaded.saveSegmentCopy(*src,dst->path(),true)&&dst->name()=="Resident"&&dst->dirty()==dirty&&
            savedSubject(dst->path())=="Incoming"&&loaded.segmentTriggerTarget(*loaded.entries()[0].document,cue)==dst,
            "Overwriting an open target replaced the live editor or lost its old reference");
        if(dirty){
            require(loaded.undo(*dst)&&loaded.redo(*dst)&&dm::segmentInfo(dst->root(),"USBJ")=="ResidentDraft",
                "Overwrite changed the loaded destination's undo history");
            const std::array<const project::Document*,1> chosen{dst.get()};
            loaded.saveSelectedDocuments(chosen);
        }else loaded.saveSelectedDocuments({});
        const auto restored=project::Session::load(loaded.project().path()).entries()[2].document;
        require(restored&&restored->projectFileId()==residentFileId&&
            dm::objectIdentity(restored->root())==(dirty?oldId:sourceId)&&
            savedSubject(dst->path())==(dirty?"ResidentDraft":"Incoming")&&readFile(src->path())==sourceBytes,
            "Closing saved the wrong version of the resident Segment");
        if(!dirty)require(loaded.reloadReplacedSegment(*dst)&&dst->name()=="Source"&&!dst->dirty()&&!loaded.dirty(),
            "Reopening a clean editor used the obsolete loaded Segment");
    }

    auto external=prepare("external");
    const auto src=external.entries()[1].document;
    const auto outside=folder.path/"Outside.sgp";
    edit(*src,"External");
    rejects([&]{external.saveSegmentCopy(*src,outside,true);},"Replace created a vanished destination");
    require(src->dirty()&&readFile(src->path())==sourceBytes,"Failed Save As consumed the draft");
    std::filesystem::copy_file(resident->path(),outside);
    require(!external.saveSegmentCopy(*src,outside,true)&&!src->dirty()&&src->canUndo()&&
        external.entries().size()==3&&savedSubject(outside)=="External"&&readFile(src->path())==sourceBytes,
        "Retrying Save As to an external file changed the Project or its source");
    require(external.undo(*src)&&!src->dirty()&&external.redo(*src)&&!src->dirty(),
        "Undo or Redo made an unedited Save As checkpoint ask for a save");
    edit(*src,"Self");
    require(!external.saveSegmentCopy(*src,src->path(),true)&&!src->dirty()&&savedSubject(src->path())=="Self",
        "Replacing the source itself did not behave as an in-place save");
}
void projectSegmentReferenceRecovery() {
    Temp folder;
    const auto projectPath=folder.path/"Reference.pro";
    project::Session initial;
    const auto caller=std::make_shared<project::Document>(dm::newSegment("Caller"),true);
    const auto target=std::make_shared<project::Document>(dm::newSegment("Target"),true);
    initial.add(caller);initial.add(target);
    initial.save(projectPath);
    dm::SegmentTrigger cue;
    cue.time=cue.logical=3072;
    cue.reference=initial.segmentTriggerReferenceFor(*caller,*target);
    caller->apply("Trigger",[&](auto& root){dm::setSegmentTrigger(root,dm::addTrack(root,dm::TrackType::segmentRefs),{},cue);});
    initial.save(projectPath);
    const auto aPath=caller->path(),bPath=target->path();
    const auto original=readFile(aPath),chosen=readFile(bPath),catalog=readFile(projectPath);
    const auto event=[](const project::Document& document)->const dm::SegmentTrigger& {
        return document.segment().triggers.front().events.front();
    };
    const auto renamed=folder.path/"Renamed.sgp";
    std::filesystem::rename(bPath,renamed);
    auto rename=project::Session::load(projectPath);
    const auto a=rename.entries()[0].document,c=rename.entries()[1].document;
    require(c&&rename.segmentTriggerTarget(*a,event(*a))==c&&c->path().filename()=="Renamed.sgp"&&
        c->projectFileId()==target->projectFileId()&&rename.hasCommittedFileChanges(),
        "A unique same-folder rename did not preserve the Project file ID");
    rename.saveDocument(*a,aPath);
    require(event(*a).reference->filename=="Renamed.sgp"&&readFile(projectPath)==catalog&&readFile(renamed)==chosen,
        "Saving the Caller changed the Target or prematurely rewrote the Project");
    rename.saveSelectedDocuments({});
    require(project::Session::load(projectPath).entries()[1].storedReference=="Renamed.sgp",
        "The renamed path was lost at Project close");

    const auto external=folder.path/"external";
    std::filesystem::create_directory(external);
    const auto outside=external/"Picked.sgp";
    std::filesystem::rename(renamed,outside);
    writeFileAtomic(aPath,original);
    writeFileAtomic(projectPath,catalog);
    auto missing=project::Session::load(projectPath);
    const auto owner=missing.entries()[0].document;
    require(!missing.entries()[1].document&&!missing.segmentTriggerTarget(*owner,event(*owner)),
        "A missing Target resolved without a file");
    missing.declineSegmentReference(*owner,*event(*owner).reference);
    require(!missing.dirty()&&readFile(aPath)==original&&readFile(projectPath)==catalog,
        "Declining a missing Target changed the saved Project");
    missing.saveDocument(*owner,aPath);
    require(!event(*owner).reference&&event(*owner).time==3072&&event(*owner).playFlags==cue.playFlags&&
        missing.undo(*owner)&&event(*owner).reference==cue.reference&&missing.redo(*owner)&&!event(*owner).reference,
        "Saving an Empty trigger did not preserve its timing and undo history");
    auto afterSave=project::Session::load(projectPath);
    const auto savedCaller=afterSave.entries()[0].document;
    require(!event(*savedCaller).reference,"Reopening the saved Empty restored an old link");
    const auto occupied=folder.path/"Picked.sgp";
    writeFileAtomic(occupied,Bytes{1,2,3});
    const auto reopened=afterSave.recoverSegmentFile(outside);
    require(reopened->path().filename()=="Picked 2.sgp"&&reopened->projectFileId()==target->projectFileId()&&
        afterSave.entries().size()==2&&readFile(reopened->path())==chosen&&readFile(outside)==chosen&&
        readFile(occupied)==Bytes({1,2,3}),"Recovery replaced an existing file or changed the external source");
    auto restored=event(*savedCaller);
    restored.reference=afterSave.segmentTriggerReferenceFor(*savedCaller,*reopened);
    savedCaller->apply("Choose Segment",[&](auto& root){
        dm::setSegmentTrigger(root,savedCaller->segment().triggers.front().index,0,restored);
    });
    afterSave.save(projectPath);
    std::filesystem::remove(outside);
    auto cold=project::Session::load(projectPath);
    const auto saved=cold.entries()[0].document;
    require(cold.segmentTriggerTarget(*saved,event(*saved))==cold.entries()[1].document&&
        event(*saved).reference->filename=="Picked 2.sgp","The recovered reference depended on the original external file");

    const auto other=std::make_shared<project::Document>(dm::newSegment("Target"),true);
    cold.add(other);
    cold.save(projectPath);
    auto unmatched=*event(*saved).reference;
    formats::putGuid(unmatched.projectAssociation,0,dm::newGuid());
    unmatched.filename=other->path().filename().string();
    auto probe=event(*saved);probe.reference=unmatched;
    require(cold.segmentTriggerTarget(*saved,probe)==other,"A same-name path match did not win over a GUID match");
    unmatched.name="Different logical name";
    probe.reference=unmatched;
    require(!cold.segmentTriggerTarget(*saved,probe),"A filename or GUID alone bypassed the recovery picker");
}
void sequenceArticulations(){
    using Mode=music::ArticulationMode;
    auto segment=dm::newSegment("Articulations",false);
    dm::setSegmentSettings(segment,{1536,0,384,1152,1});
    const auto initial=dm::inspectSegment(segment);
    const auto track=dm::inspectSequenceParts(segment,initial).front().track;
    const auto bandTrack=initial.bands.front().address.track;
    const dm::HalionProgramReference clarinet{dm::HalionProgramSource::localFile,"Clarinet","User","Voices/Clarinet.vstpreset"};
    const dm::BandInstrument first{.patch=71,.pchannel=0,.flags=1,.halionProgram=clarinet};
    auto band=dm::newBand("First",false);
    dm::insertBandInstrument(band,first);
    dm::setBandEvent(segment,bandTrack,initial.bands.front().address.event,0,0,band);
    auto second=band;
    dm::changeBandInstrument(second,0,{.patch=74,.pchannel=0,.flags=1});
    dm::setBandEvent(segment,bandTrack,{},768,768,second);
    dm::insertNote(segment,track,{0,192,0,60,88});
    dm::insertNote(segment,track,{384,192,0,60,88});
    dm::insertNote(segment,track,{768,192,0,60,88});
    const auto original=segment.encode();
    const dm::SequenceArticulations lane{
        {{0,71,clarinet,"レガート",Mode::heldKey,20,96},
         {0,74,{},"Staccato",Mode::controller,18,31}},
        {{0,0,false},{768,0,false},{768,1,false}}};
    dm::setSequenceArticulations(segment,track,lane);
    auto reopened=Chunk::parse(segment.encode());
    auto view=dm::inspectSegment(reopened);
    require(view.articulations.size()==1&&view.articulations.front().articulations==lane,
        "Sequence articulation definitions or positions did not round-trip");
    const auto saved=reopened.encode();
    auto invalid=lane;
    invalid.points.back().release=true;
    rejects([&]{dm::setSequenceArticulations(reopened,track,invalid);},"A non-held articulation accepted a key release");
    require(saved==reopened.encode(),"An invalid articulation changed the Segment");
    require(dm::rewriteHalionProgramFiles(reopened,[](const auto& location){return "../Moved/"+location;}),
        "Articulation Program references were not eligible for Project relocation");
    view=dm::inspectSegment(reopened);
    auto midi=dm::sequenceArticulationMidi(view.articulations);
    require(midi.size()==3&&midi.front().message.instrumentProgram==dm::bandProgramKey(view.bands[0].band.instruments[0]),
        "The relocated articulation no longer matches its Band");
    dm::setSequenceArticulations(segment,track,{});
    require(segment.encode()==original,"Removing the last mapping changed unrelated Sequence data");

    engine::SegmentPlayback playback;
    playback.length=view.length;
    playback.settings.loopStart=view.loopStart;
    playback.settings.loopEnd=view.loopEnd;
    playback.settings.repeats=view.repeats;
    for(const auto& note:view.notes)playback.notes.push_back(note.note);
    playback.midi=view.midi;
    playback.midi.insert(playback.midi.end(),midi.begin(),midi.end());
    class Capture final : public engine::InstrumentRack {
    public:
        struct Item {std::uint64_t frame;music::MidiMessage midi;};
        std::vector<Item> events;
        Capture(){events.reserve(256);}
        bool assigned(std::uint32_t) const noexcept override{return true;}
        void prepare(double,int) override{}
        void mix(float*,float*,int,std::uint64_t,engine::OutputStatus*,engine::InstrumentBusCapture*,int) noexcept override{}
        bool failed() const noexcept override{return false;}
        std::string_view failureReason() const noexcept override{return {};}
        void message(engine::PerformanceMidiSource,std::uint64_t frame,music::MidiMessage midi,bool,std::size_t) noexcept override{
            events.push_back({frame,midi});
        }
        void reset(engine::PerformanceMidiSource,std::uint64_t) noexcept override{}
        void clock(unsigned,std::uint64_t,engine::PerformanceMidiClock) noexcept override{}
        void endBlock(std::uint64_t) noexcept override{}
        void outputStopped() noexcept override{}
    } rack,exported;
    auto renderer=std::make_unique<engine::Renderer>();
    engine::PerformanceMidiRouter router(&exported,&rack);
    renderer->setPlan(playback.compile(48000));
    renderer->start();
    renderer->render(nullptr,nullptr,65000,{},nullptr,nullptr,{.performanceMidi=&router,.instruments=&rack});
    const auto firstProgram=std::ranges::find_if(rack.events,[](const auto& event){return event.midi.status==0xc0;});
    const auto firstArticulation=std::ranges::find_if(rack.events,[](const auto& event){
        return event.midi.articulation!=Mode::none;
    });
    const auto firstNote=std::ranges::find_if(rack.events,[](const auto& event){
        return event.midi.status==0x90&&event.midi.articulation==Mode::none;
    });
    require(firstProgram<firstArticulation&&firstArticulation<firstNote&&firstNote!=rack.events.end()&&firstNote->frame==0,
        "The articulation did not follow the Band and precede the simultaneous note");
    require(std::ranges::count_if(rack.events,[](const auto& event){return event.midi.articulation==Mode::heldKey;})==2&&
        std::ranges::count_if(rack.events,[](const auto& event){return event.midi.articulation==Mode::controller;})==2,
        "The loop failed to chase the held articulation, or a stale Program received an articulation");
    require(std::ranges::none_of(exported.events,[](const auto& event){return event.midi.articulation!=Mode::none;}),
        "An authored host articulation leaked into performance MIDI capture");
    rack.events.clear();exported.events.clear();
    renderer->start(music::TempoMap{}.sample(384,48000));
    renderer->render(nullptr,nullptr,128,{},nullptr,nullptr,{.outputFrameBase=0,.performanceMidi=&router,.instruments=&rack});
    require(std::ranges::any_of(rack.events,[](const auto& event){
        return event.frame==0&&event.midi.articulation==Mode::heldKey&&event.midi.data1==20;
    }),"Mid-score playback did not chase the selected articulation");
}

void noteExpressionPlayback(){
    using Type=music::NoteExpressionType;
    struct Capture final : engine::InstrumentRack {
        struct Item {std::uint64_t frame;std::size_t id;std::optional<Type> type;double value;bool on;};
        std::vector<Item> events;
        Capture(){events.reserve(256);}
        bool assigned(std::uint32_t) const noexcept override{return true;}
        void prepare(double,int) override{}
        void mix(float*,float*,int,std::uint64_t,engine::OutputStatus*,engine::InstrumentBusCapture*,int) noexcept override{}
        bool failed() const noexcept override{return false;}
        std::string_view failureReason() const noexcept override{return {};}
        void message(engine::PerformanceMidiSource,std::uint64_t frame,music::MidiMessage midi,bool,std::size_t id) noexcept override{
            if(midi.status==0x90&&midi.noteExpression)events.push_back({frame,id,{},0,true});
        }
        void expressNote(engine::PerformanceMidiSource,std::uint64_t frame,std::size_t id,Type type,double value) noexcept override{
            events.push_back({frame,id,type,value,false});
        }
        void reset(engine::PerformanceMidiSource,std::uint64_t) noexcept override{}
        void clock(unsigned,std::uint64_t,engine::PerformanceMidiClock) noexcept override{}
        void endBlock(std::uint64_t) noexcept override{}
        void outputStopped() noexcept override{}
    } rack,midi;
    engine::SegmentPlayback playback;
    playback.notes={{0,1536,0,60,90},{384,1152,0,60,90}};
    playback.noteExpressions={
        {0,{{0,Type::volume,.25},{192,Type::pan,.75},{1152,Type::volume,0}}},
        {1,{{0,Type::pan,.25},{768,Type::volume,.1}}}};
    playback.length=2304;
    playback.settings.loopStart=768;
    playback.settings.loopEnd=1536;
    playback.settings.repeats=1;
    auto plan=playback.compile(48000);
    auto renderer=std::make_unique<engine::Renderer>();
    engine::PerformanceMidiRouter router(&midi,&rack);
    const engine::RenderTiming timing{.outputFrameBase=0,.performanceMidi=&router,.instruments=&rack};
    const auto playbackStartsWith=[&](std::uint64_t frame,std::size_t id,Type type,double value){
        const auto onset=std::ranges::find_if(rack.events,[&](const auto& e){return e.frame==frame&&e.id==id&&e.on;});
        const auto change=std::ranges::find_if(rack.events,[&](const auto& e){return e.frame==frame&&e.id==id&&e.type==type&&e.value==value;});
        return onset!=rack.events.end()&&change!=rack.events.end()&&onset<change;
    };
    renderer->setPlan(std::move(plan));
    renderer->start();
    renderer->render(nullptr,nullptr,60000,{},nullptr,nullptr,timing);
    require(playbackStartsWith(0,0,Type::volume,.25)&&playbackStartsWith(12000,1,Type::pan,.25),
        "Same-frame expressions must follow their own onsets");
    require(playbackStartsWith(48000,0,Type::pan,.75)&&playbackStartsWith(48000,1,Type::pan,.25),
        "Loop did not restore both overlapping note expressions");
    require(std::ranges::none_of(midi.events,[](const auto& event){return event.type.has_value();}),
        "Note Expression leaked into performance MIDI capture");
    rack.events.clear();
    renderer->start(24000);
    renderer->render(nullptr,nullptr,128,{},nullptr,nullptr,timing);
    require(playbackStartsWith(0,0,Type::pan,.75)&&playbackStartsWith(0,1,Type::pan,.25),
        "Starting inside two notes failed to restore their own expression values");
}
}
int main(int argc, char** argv) {
    const std::map<std::string,std::function<void()>> cases{
        {"riff_reference_roundtrip",riffRoundtrip},{"riff_opaque_padding",riffOpaque},{"riff_malformed",riffMalformed},
        {"unicode",unicode},{"guid",guid},{"tempo_map",tempo},{"segment_read",segment},{"sequence_edit",sequence},
        {"sequence_articulations",sequenceArticulations},{"sequence_note_expression",sequenceNoteExpression},
        {"note_expression_playback",noteExpressionPlayback},
        {"dls_pcm",dls},{"session_history",history},{"save_failure",saveFailure},{"render_timing",renderTiming},
        {"render_stop",renderStop},{"render_dls",renderDls},{"project_references",projectReferences},{"project_session",projectSession},
        {"project_duplicate_rename",projectDuplicateRename},
        {"halion_project_paths",halionProjectPaths},
        {"project_tree_paths",projectTreePaths},
        {"project_reference_recovery",projectReferenceRecovery},
        {"document_text_validation",documentTextValidation},{"segment_version",segmentVersion},{"project_segment_guid",projectSegmentGuid},
        {"project_save_as_close",projectSaveAsClose},{"project_segment_copies",projectSegmentCopies},
        {"project_segment_replacement",projectSegmentReplacement},
        {"project_segment_reference_recovery",projectSegmentReferenceRecovery},
        {"project_script_import",projectScriptImport}};
    try {
        if (argc == 2) { cases.at(argv[1])(); std::cout << "PASS " << argv[1] << '\n'; }
        else for (const auto& [name,run] : cases) { run(); std::cout << "PASS " << name << '\n'; }
        return 0;
    } catch (const std::exception& error) { std::cerr << "FAIL: " << error.what() << '\n'; return 1; }
}
