#include "../apps/desktop/src/editors/HalionReferenceAudit.h"

#include <producer/formats/style.h>
#include <sqlite3.h>

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <unistd.h>

namespace {
namespace dm=producer::formats::directmusic;
namespace fs=std::filesystem;
namespace pf=producer::formats;
namespace project=producer::project;
using desktop::HalionProduct;
using desktop::HalionReferenceAudit;

void require(bool condition,const char* reason){
    if(!condition)throw std::runtime_error(reason);
}
template<class Action>void rejects(Action action,const char* reason){
    try{action();}
    catch(const std::exception&){return;}
    throw std::runtime_error(reason);
}
struct Temp {
    fs::path path=fs::weakly_canonical(fs::temp_directory_path())/("producer-halion-references-"+std::to_string(::getpid()));
    Temp(){fs::create_directory(path);}
    ~Temp(){std::error_code ignored;fs::remove_all(path,ignored);}
};
void writePreset(const fs::path& path,HalionProduct product,std::uint8_t marker,std::string_view unitType={}){
    const auto metadata=unitType.empty()?std::string{}:
        "\xef\xbb\xbf<MetaInfo><Attribute id=\"VST3UnitTypePath\" value=\""+std::string(unitType)+"\"/></MetaInfo>";
    const auto directory=56+metadata.size();
    pf::Bytes bytes(directory+28+(metadata.empty()?0:20));
    const auto write=[&](std::size_t at,std::string_view text){
        std::ranges::copy(text,bytes.begin()+static_cast<std::ptrdiff_t>(at));
    };
    write(0,"VST3");
    write(8,product==HalionProduct::full?"3B63D74130B34AE397AF92A9659137D5":"8070628D8A894713A7FF69E89507DAEA");
    pf::put64(bytes,40,directory);
    bytes[48]=marker;
    write(56,metadata);
    write(directory,"List");
    pf::put32(bytes,directory+4,metadata.empty()?1:2);
    write(directory+8,"Prog");
    pf::put64(bytes,directory+12,48);
    pf::put64(bytes,directory+20,8);
    if(!metadata.empty()){
        write(directory+28,"Info");
        pf::put64(bytes,directory+32,56);
        pf::put64(bytes,directory+40,metadata.size());
    }
    fs::create_directories(path.parent_path());
    pf::writeFileAtomic(path,bytes);
}
void referenceAudit(){
    Temp temp;
    const auto session=std::make_shared<project::Session>("Relink");
    const auto projectFile=temp.path/"Relink.pro";
    const dm::HalionProgramReference local{dm::HalionProgramSource::localFile,"Voice","Local Presets","Original/Voice.vstpreset"};
    const dm::HalionProgramReference factory{dm::HalionProgramSource::factory,"Piano","Sonic Selection","vstsound://old/Piano"};
    dm::BandInstrument part;
    part.flags|=1u;
    part.halionProgram=local;
    auto band=dm::newBand("Main Band",false);
    dm::insertBandInstrument(band,part);
    auto main=std::make_shared<project::Document>(band,true);
    auto other=std::make_shared<project::Document>(band,true);
    other->apply("New Band identity",[](auto& root){
        const auto id=dm::newGuid();
        root.find("guid")->data.assign(id.begin(),id.end());
        dm::setDocumentName(root,"Other Band");
    });
    auto song=dm::newSegment("Song");
    const auto address=dm::inspectBands(song).front().address;
    auto& owned=dm::bandAt(song,address);
    auto first=dm::inspectBand(owned).instruments.front();
    first.flags|=1u;
    first.patch=0;
    first.halionProgram=factory;
    dm::changeBandInstrument(owned,0,first);
    auto sequence=std::make_shared<project::Document>(std::move(song),true);
    auto style=dm::newStyle("Style");
    const auto motif=dm::addStylePattern(style,"Motif",0,true);
    dm::setStyleMotifBand(style,motif,band);
    auto styleDoc=std::make_shared<project::Document>(std::move(style),true);
    for(const auto& document:{main,other,sequence,styleDoc})session->add(document);
    session->save(projectFile);

    const auto a=temp.path/"Recovery"/"A"/"Voice.vstpreset";
    const auto b=temp.path/"Recovery"/"B"/"Voice.vstpreset";
    const auto incompatible=temp.path/"Recovery"/"C"/"Voice.vstpreset";
    const auto layer=temp.path/"Recovery"/"D"/"Voice.vstpreset";
    writePreset(a,HalionProduct::full,1);
    writePreset(b,HalionProduct::full,2,"program");
    writePreset(incompatible,HalionProduct::sonic,3);
    writePreset(layer,HalionProduct::full,4,"program/layer");
    const std::vector<desktop::HalionFactoryPreset> catalog{{.uri="vstsound://current/Piano",.name="Piano",.library="Sonic Selection"}};
    const std::bitset<16> routed(0xffff);
    HalionReferenceAudit audit(session,HalionProduct::full,routed,{},catalog);
    const auto rowFor=[&](const std::shared_ptr<project::Document>& document){
        return static_cast<std::size_t>(std::ranges::find(audit.rows(),document,&desktop::HalionReferenceRow::document)-audit.rows().begin());
    };
    const auto m=rowFor(main),s=rowFor(styleDoc),g=rowFor(sequence);
    require(audit.rows().size()==4&&audit.rows().at(m).status=="Missing file"&&
        audit.rows().at(g).status=="Indexed by name and library","Missing and factory status did not agree with the stored references");
    require(audit.rows().at(m).resolved==temp.path/"Original"/"Voice.vstpreset","Expected path is not Project relative");
    const auto candidates=HalionReferenceAudit::findCandidates(temp.path/"Recovery",std::array{std::string("Voice.vstpreset")},HalionProduct::full);
    require(candidates.at("Voice.vstpreset")==std::vector{a,b},"The search must offer both Program variants and filter out Sonic and Layer files");
    require(!session->dirty(),"Inspecting and previewing candidates changed a document");
    const auto originalMain=main->bytes(),originalStyle=styleDoc->bytes(),originalOther=other->bytes();
    rejects([&]{audit.apply({{m,a},{s,incompatible}});},"Relink accepted an incompatible file");
    rejects([&]{audit.apply({{m,a},{s,layer}});},"Relink accepted a HALion 7 Layer as a Program");
    require(main->bytes()==originalMain&&styleDoc->bytes()==originalStyle&&!session->dirty(),"A failed batch changed some documents");
    require(audit.apply({{m,b},{s,a}})==2,"Selected documents were not updated in one batch");
    require(dm::inspectBand(main->root()).instruments.front().halionProgram->location=="Recovery/B/Voice.vstpreset"&&
        other->bytes()==originalOther&&main->canUndo()&&styleDoc->canUndo(),"Relink did not preserve candidate identity, scope, or Undo");
    rejects([&]{audit.apply({{m,a}});},"An outdated audit still changed a document");
    session->save(projectFile);
    const auto saved=project::Session::load(projectFile);
    require(dm::inspectBand(saved.entries().front().document->root()).instruments.front().halionProgram->location==
        "Recovery/B/Voice.vstpreset"&&saved.entries().at(1).document->bytes()==originalOther,
        "Relink did not restore the explicit candidate and document scope");
    auto ambiguous=catalog;
    ambiguous.push_back({.uri="vstsound://duplicate/Piano",.name="Piano",.library="Sonic Selection"});
    HalionReferenceAudit unavailable(session,HalionProduct::full,routed,{},ambiguous);
    require(std::ranges::any_of(unavailable.rows(),[](const auto& row){return row.status=="Ambiguous factory Program";}),
        "Same-name factory sources were silently confused");
    HalionReferenceAudit missing(session,HalionProduct::full,routed,{},std::vector<desktop::HalionFactoryPreset>{});
    require(std::ranges::any_of(missing.rows(),[](const auto& row){return row.status=="Missing factory Program or library";}),
        "A factory Program absent from MediaBay was not reported missing");
    HalionReferenceAudit sonic(session,HalionProduct::sonic,routed,{{0,"Piano"}},catalog);
    require(std::ranges::any_of(sonic.rows(),[](const auto& row){
        return row.sound=="Piano"&&row.source.starts_with("GM 001")&&row.status.ends_with("Registered");
    }),"Sonic GM registration and Program name are missing");
    HalionReferenceAudit sonicFactory(session,HalionProduct::sonic,routed,{},catalog);
    require(std::ranges::any_of(sonicFactory.rows(),[](const auto& row){
        return row.sound=="Piano"&&row.source=="Sonic Selection"&&row.status=="Indexed by name and library";
    }),"Unregistered factory Program was reported as a GM number");
}

void factoryCatalog(){
    Temp temp;
    const auto path=temp.path/"mediabay3.db";
    sqlite3* raw=nullptr;
    const auto open=sqlite3_open(path.c_str(),&raw);
    const std::unique_ptr<sqlite3,decltype(&sqlite3_close)> database(raw,sqlite3_close);
    require(open==SQLITE_OK,"Could not create MediaBay test index");
    const auto exec=[&](const char* sql){require(sqlite3_exec(raw,sql,nullptr,nullptr,nullptr)==SQLITE_OK,"MediaBay test SQL failed");};
    exec(R"sql(
        CREATE TABLE media(url, FileName, MediaLibraryName, MusicalCategory, MusicalInstrument,
            MusicalStyle, MusicalSubStyle, MusicalGmSound, VST3UnitTypePath, PlugInName, VST3UniqueID);
        INSERT INTO media VALUES
            ('vstsound://full/Voice','Voice.vstpreset','FM Lab','Synth','Synth|FM','','',0,'program',
                'HALion 4','3B63D74130B34AE397AF92A9659137D5'),
            ('vstsound://sonic/Voice','Voice.vstpreset','Carrier8','Synth','Synth|FM','Electronic','Electronic|Ambient',0,'program',
                'HALion Sonic','8070628d8a894713a7ff69e89507daea'),
            ('vstsound://legacy/Voice','Voice.vstpreset','Model C','Organ','Organ|Electric','','',0,'program',
                'HALion Sonic SE','5B6D6402C5F74C35B3BE88ADF7FC7D27'),
            ('vstsound://legacy/Layer','Layer.vstpreset','Model C','','','','',0,'program/layer',
                'HALion Sonic SE','5B6D6402C5F74C35B3BE88ADF7FC7D27'),
            ('vstsound://legacy/Multi/Kit.vstpreset','Kit.vstpreset','Model C','','','','',0,'',
                'HALion Sonic SE','5B6D6402C5F74C35B3BE88ADF7FC7D27'),
            ('vstsound://drums/Kit','Kit.vstpreset','Drums','','','','',0,'program','Groove Agent',''),
            ('file:///Local.vstpreset','Local.vstpreset','User','','','','',0,'program',
                'HALion Sonic','8070628D8A894713A7FF69E89507DAEA');
    )sql");
    const auto full=desktop::readHalionFactoryPresets(path,HalionProduct::full);
    const auto sonic=desktop::readHalionFactoryPresets(path,HalionProduct::sonic);
    require(full.size()==3&&sonic.size()==2&&sonic[0].library=="Carrier8"&&sonic[1].library=="Model C",
        "Factory catalog did not distinguish modern and legacy Sonic programs from HALion-only, local or unrelated presets");
    require(sonic[0].subCategory=="FM"&&sonic[0].subStyle=="Ambient"&&sonic[0].uri!=sonic[1].uri,
        "Catalog lost sound classifications or distinct sources with the same name");
    const auto all=desktop::readHalionFactoryPresets(path,HalionProduct::sonic,false);
    require(all.size()==4&&all[0].kind==desktop::HalionPresetKind::multi&&all[1].kind==desktop::HalionPresetKind::layer,
        "Sonic catalog did not preserve Layer and Multi types");
    exec(R"sql(INSERT INTO media VALUES ('vstsound://new/Grand','Grand.vstpreset','New Library','','','','',0,'program',
        'HALion Sonic','8070628D8A894713A7FF69E89507DAEA'))sql");
    require(desktop::readHalionFactoryPresets(path,HalionProduct::sonic).size()==3,
        "New installed content did not appear when the MediaBay index was reopened");
}
}

int main(){
    try{referenceAudit();factoryCatalog();}
    catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
