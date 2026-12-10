#include "HalionReferenceAudit.h"

#include <juce_core/juce_core.h>

#include <algorithm>
#include <set>
#include <stdexcept>

namespace desktop {
namespace {
namespace dm=producer::formats::directmusic;
namespace fs=std::filesystem;
namespace project=producer::project;

std::string gmLabel(unsigned number){
    return "GM "+juce::String(number).paddedLeft('0',3).toStdString();
}

std::string localStatus(const fs::path& path,HalionProduct product){
    if(path.empty())return "Save the Project to resolve this path";
    std::error_code error;
    if(!fs::is_regular_file(path,error)){
        if(error&&error!=std::errc::no_such_file_or_directory&&error!=std::errc::not_a_directory)
            return "Cannot access file";
        return "Missing file";
    }
    try{readHalionProgramFile(path,product);}
    catch(const std::exception&){return "Unreadable or incompatible Program";}
    return "Available";
}

std::string factoryStatus(const std::optional<std::vector<HalionFactoryPreset>>& catalog,
        const dm::HalionProgramReference& reference){
    if(!catalog)return "MediaBay index unavailable";
    const auto* match=findHalionFactoryProgram(*catalog,reference);
    if(!match){
        const bool ambiguous=std::ranges::any_of(*catalog,[&](const auto& preset){
            return preset.name==reference.name&&preset.library==reference.library;
        });
        return ambiguous?"Ambiguous factory Program":"Missing factory Program or library";
    }
    return match->uri==reference.location?"Indexed by MediaBay":"Indexed by name and library";
}

std::string normalizedFilename(const fs::path& file){
    return juce::String(file.filename().string()).toLowerCase().toStdString();
}
}

bool HalionReferenceRow::relinkable() const noexcept {
    return reference&&reference->source==dm::HalionProgramSource::localFile;
}
std::string HalionReferenceRow::filename() const {
    return relinkable()?fs::path(reference->location).filename().string():std::string{};
}

HalionReferenceAudit::HalionReferenceAudit(std::shared_ptr<project::Session> session,HalionProduct product,
        std::bitset<16> routed,const GmNames& gm,const std::optional<std::vector<HalionFactoryPreset>>& catalog)
    :session_(std::move(session)),projectFile_(session_->project().path()),product_(product){
    std::map<fs::path,std::string> verifiedFiles;
    for(const auto& entry:session_->entries()){
        const auto& document=entry.document;
        if(!document)continue;
        std::vector<std::size_t> path;
        const auto collect=[&](auto&& visit,const producer::formats::Chunk& chunk)->void{
            if(dm::kind(chunk)!=dm::Kind::band){
                for(std::size_t i=0;i<chunk.children.size();++i)if(chunk.children[i].container()){
                    path.push_back(i);
                    visit(visit,chunk.children[i]);
                    path.pop_back();
                }
                return;
            }
            const auto band=dm::inspectBand(chunk);
            for(std::size_t index=0;index<band.instruments.size();++index){
                const auto& part=band.instruments[index];
                const auto channel=part.pchannel;
                const bool sonic=product==HalionProduct::sonic;
                const bool playable=channel<routed.size()&&routed[channel]&&(part.flags&1u)&&!part.collection;
                const auto number=static_cast<std::uint8_t>(part.patch&127u);
                const bool drums=sonic&&channel==9;
                const bool gmNumber=(part.patch&~127u)==0;
                const bool gmKit=drums&&(part.patch&0x80000000u);
                if(!part.halionProgram&&!(sonic&&playable&&(gmNumber||gmKit)))continue;
                HalionReferenceRow row;
                row.document=document;
                row.revision=document->revision();
                row.bandPath=path;
                row.instrument=index;
                row.pchannel=channel;
                row.band=band.name;
                row.reference=part.halionProgram;
                if(row.relinkable()){
                    row.sound=row.reference->name;
                    row.source=fs::path(row.reference->location).is_absolute()?"Local · absolute":"Local · Project relative";
                    row.resolved=project::resolveHalionProgramPath(projectFile_,row.reference->location);
                    auto [check,first]=verifiedFiles.try_emplace(row.resolved);
                    if(first)check->second=localStatus(row.resolved,product_);
                    row.status=check->second;
                    if(drums)row.status+=" · Sonic GM drum Slot";
                }else if(!sonic){
                    row.sound=row.reference->name;
                    row.source=row.reference->library;
                    row.status=factoryStatus(catalog,*row.reference);
                }else{
                    const auto registered=gm.find(number);
                    const bool registeredGm=gmNumber&&!drums&&registered!=gm.end()&&(!row.reference||
                        (registered->second==row.reference->name&&
                            (row.reference->location.empty()||row.reference->library=="Sonic Selection")));
                    const bool registeredKit=gmKit&&(!row.reference||row.reference->name=="[GM 129] Stereo GM Kit");
                    if(row.reference&&row.reference->location.starts_with("vstsound://")&&!registeredGm&&!registeredKit){
                        row.sound=row.reference->name;
                        row.source=row.reference->library;
                        row.status=factoryStatus(catalog,*row.reference);
                        if(drums)row.status+=" · Sonic GM drum Slot";
                    }else{
                        row.source=gmKit?gmLabel(129):gmNumber&&!drums?gmLabel(static_cast<unsigned>(number)+1):"Sonic GM";
                        row.sound=row.reference?row.reference->name:
                            gmKit?"Stereo GM Kit":registered==gm.end()?row.source:registered->second;
                        if(row.reference){
                            row.source+=" · "+row.reference->library;
                            row.status=factoryStatus(catalog,*row.reference)+" · ";
                        }
                        if(registeredKit)row.status+="GM drum kit";
                        else if(registeredGm)row.status+="Registered";
                        else row.status+="GM name not registered";
                    }
                }
                if(!playable)row.status+=" · Inactive";
                rows_.push_back(std::move(row));
            }
        };
        collect(collect,document->root());
    }
}

HalionReferenceAudit::Candidates HalionReferenceAudit::findCandidates(const fs::path& directory,
        std::span<const std::string> filenames,HalionProduct product,const std::atomic_bool* cancelled){
    std::map<std::string,std::vector<std::string>> requested;
    for(const auto& filename:filenames)if(!filename.empty())
        requested[normalizedFilename(filename)].push_back(filename);
    Candidates result;
    if(requested.empty())return result;
    const auto root=fs::canonical(directory);
    for(fs::recursive_directory_iterator it(root,fs::directory_options::skip_permission_denied),end;it!=end;++it){
        if(cancelled&&cancelled->load(std::memory_order_relaxed))return {};
        const auto& path=it->path();
        const auto names=requested.find(normalizedFilename(path));
        if(names==requested.end())continue;
        std::error_code error;
        if(!it->is_regular_file(error))continue;
        try{readHalionProgramFile(path,product);}
        catch(const std::exception&){continue;}
        for(const auto& name:names->second)result[name].push_back(path);
    }
    for(auto& [name,paths]:result){
        std::ranges::sort(paths);
        paths.erase(std::unique(paths.begin(),paths.end()),paths.end());
    }
    return result;
}

std::size_t HalionReferenceAudit::apply(const Relinks& choices){
    if(session_->project().path()!=projectFile_)throw std::runtime_error("The Project location changed. Reopen HALion Program References.");
    std::map<project::Document*,std::vector<std::pair<const HalionReferenceRow*,std::string>>> changes;
    std::set<fs::path> checked;
    for(const auto& [index,path]:choices){
        const auto& row=rows_.at(index);
        if(!row.relinkable())throw std::runtime_error("Select a local HALion Program to relink.");
        if(row.document->revision()!=row.revision||std::ranges::none_of(session_->entries(),[&](const auto& entry){
            return entry.document==row.document;
        }))throw std::runtime_error("A selected document changed. Reopen HALion Program References.");
        auto stored=project::storeHalionProgramPath(projectFile_,path);
        if(checked.insert(path).second)readHalionProgramFile(path,product_);
        if(stored!=row.reference->location)
            changes[row.document.get()].emplace_back(&row,std::move(stored));
    }
    std::vector<std::pair<project::Document*,project::Document>> prepared;
    for(const auto& [document,edits]:changes){
        auto copy=*document;
        copy.apply("Relink HALion Programs",[&](auto& root){
            for(const auto& [row,stored]:edits){
                auto* band=&root;
                for(const auto child:row->bandPath)band=&band->children.at(child);
                auto part=dm::inspectBand(*band).instruments.at(row->instrument);
                if(part.halionProgram!=row->reference)
                    throw std::runtime_error("A selected Band changed. Reopen HALion Program References.");
                part.halionProgram->location=stored;
                dm::changeBandInstrument(*band,row->instrument,part);
            }
        });
        prepared.emplace_back(document,std::move(copy));
    }
    for(auto& [document,copy]:prepared)*document=std::move(copy);
    return prepared.size();
}
}
