#include "HalionPresetCatalog.h"

#include <juce_core/juce_core.h>
#include <sqlite3.h>

#include <algorithm>
#include <memory>
#include <stdexcept>

namespace desktop {
namespace {
constexpr char fullClass[]="3B63D74130B34AE397AF92A9659137D5";
constexpr char sonicClass[]="8070628D8A894713A7FF69E89507DAEA";
constexpr char sonicSeClass[]="5B6D6402C5F74C35B3BE88ADF7FC7D27";

std::string text(sqlite3_stmt* query,int index){
    const auto* value=reinterpret_cast<const char*>(sqlite3_column_text(query,index));
    return value?std::string(value,static_cast<std::size_t>(sqlite3_column_bytes(query,index))):std::string{};
}

std::string childLabel(std::string label,const std::string& parent){
    if(label.starts_with(parent+"|"))label.erase(0,parent.size()+1);
    return label;
}

bool isHalionLayerPreset(std::string_view info){
    if(info.starts_with("\xef\xbb\xbf"))info.remove_prefix(3);
    const auto metadata=juce::parseXML(juce::String::fromUTF8(info.data(),static_cast<int>(info.size())));
    if(!metadata||!metadata->hasTagName("MetaInfo"))return false;
    for(const auto* attribute:metadata->getChildWithTagNameIterator("Attribute"))
        if(attribute->getStringAttribute("id")=="VST3UnitTypePath"&&
            attribute->getStringAttribute("value")=="program/layer")return true;
    return false;
}
}

std::vector<HalionFactoryPreset> readHalionFactoryPresets(HalionProduct product,bool programsOnly){
    const auto file=juce::File::getSpecialLocation(juce::File::userHomeDirectory)
        .getChildFile("Library/Preferences/Steinberg MediaBay Server/mediabay3.db");
    return readHalionFactoryPresets(std::filesystem::path(file.getFullPathName().toRawUTF8()),product,programsOnly);
}

std::vector<HalionFactoryPreset> readHalionFactoryPresets(const std::filesystem::path& file,
        HalionProduct product,bool programsOnly){
    sqlite3* raw=nullptr;
    const auto opened=sqlite3_open_v2(file.c_str(),&raw,SQLITE_OPEN_READONLY,nullptr);
    const std::unique_ptr<sqlite3,decltype(&sqlite3_close)> database(raw,sqlite3_close);
    if(opened!=SQLITE_OK)throw std::runtime_error("Open HALion and let MediaBay index the installed HALion libraries");
    sqlite3_busy_timeout(raw,250);

    sqlite3_stmt* rawQuery=nullptr;
    const auto compiled=sqlite3_prepare_v2(raw,
        "SELECT DISTINCT url,FileName,MediaLibraryName,MusicalCategory,MusicalInstrument,MusicalStyle,MusicalSubStyle,MusicalGmSound,VST3UnitTypePath "
        "FROM media WHERE (VST3UnitTypePath='program' OR (?1=0 AND (VST3UnitTypePath IN ('program/layer','multi') "
        "OR (COALESCE(VST3UnitTypePath,'')='' AND url LIKE '%/Multi/%.vstpreset')))) "
        "AND FileName LIKE '%.vstpreset' "
        "AND (VST3UniqueID COLLATE NOCASE IN (?2,?3) OR (?4 AND PlugInName LIKE 'HALion%')) "
        "AND url LIKE 'vstsound://%' "
        "ORDER BY FileName COLLATE NOCASE, MediaLibraryName, url",
        -1,&rawQuery,nullptr);
    const std::unique_ptr<sqlite3_stmt,decltype(&sqlite3_finalize)> query(rawQuery,sqlite3_finalize);
    if(compiled!=SQLITE_OK)throw std::runtime_error("The installed MediaBay index does not expose HALion Program metadata");
    sqlite3_bind_int(query.get(),1,programsOnly);
    sqlite3_bind_text(query.get(),2,sonicClass,-1,SQLITE_STATIC);
    sqlite3_bind_text(query.get(),3,sonicSeClass,-1,SQLITE_STATIC);
    sqlite3_bind_int(query.get(),4,product==HalionProduct::full);

    constexpr std::size_t suffixLength=10; // .vstpreset
    std::vector<HalionFactoryPreset> results;
    int step=SQLITE_OK;
    while((step=sqlite3_step(query.get()))==SQLITE_ROW){
        auto uri=text(query.get(),0);
        auto filename=text(query.get(),1);
        if(!uri.starts_with("vstsound://")||uri.find_first_of("\r\n")!=std::string::npos||
            uri.find('\0')!=std::string::npos||filename.size()<=suffixLength)continue;
        filename.resize(filename.size()-suffixLength);
        auto category=text(query.get(),3);
        auto style=text(query.get(),5);
        auto subCategory=childLabel(text(query.get(),4),category);
        auto subStyle=childLabel(text(query.get(),6),style);
        const auto gm=sqlite3_column_int(query.get(),7);
        const auto type=text(query.get(),8);
        const auto kind=type=="program/layer"?HalionPresetKind::layer:
            type=="program"?HalionPresetKind::program:HalionPresetKind::multi;
        results.push_back({std::move(uri),std::move(filename),text(query.get(),2),
            std::move(category),std::move(subCategory),std::move(style),std::move(subStyle),
            gm>=1&&gm<=135?gm:0,kind});
    }
    if(step!=SQLITE_DONE)throw std::runtime_error("Could not read the HALion Program index");
    return results;
}

const HalionFactoryPreset* findHalionFactoryProgram(std::span<const HalionFactoryPreset> catalog,
        const producer::formats::directmusic::HalionProgramReference& reference){
    const auto exact=std::ranges::find(catalog,reference.location,&HalionFactoryPreset::uri);
    if(exact!=catalog.end())return &*exact;
    const HalionFactoryPreset* named=nullptr;
    for(const auto& preset:catalog){
        if(preset.name!=reference.name||preset.library!=reference.library)continue;
        if(named&&named->uri!=preset.uri)return nullptr;
        named=&preset;
    }
    return named;
}

producer::formats::Bytes readHalionProgramFile(const std::filesystem::path& path,HalionProduct product){
    namespace riff=producer::formats;
    constexpr std::size_t maximumPresetBytes=16*1024*1024;
    const std::string_view halionClass=product==HalionProduct::sonic?sonicClass:fullClass;
    const auto chooseMessage=product==HalionProduct::sonic?"Choose a single Program preset exported for HALion Sonic 7":
        "Choose a single Program preset exported for HALion 7";
    auto data=riff::readFile(path,maximumPresetBytes);
    if(data.size()<48)throw std::runtime_error(chooseMessage);
    const std::string_view bytes(reinterpret_cast<const char*>(data.data()),data.size());
    if(!bytes.starts_with("VST3")||bytes.substr(8,32)!=halionClass)
        throw std::runtime_error(chooseMessage);
    const auto listOffset=riff::read64(data,40);
    if(listOffset<48||listOffset>bytes.size()-8||bytes.substr(listOffset,4)!="List")
        throw std::runtime_error("Invalid HALion Program preset");
    const auto count=riff::read32(data,listOffset+4);
    if(count>(bytes.size()-listOffset-8)/20)throw std::runtime_error("Truncated HALion Program preset");
    bool program=false,layer=false;
    for(std::size_t i=0;i<count;++i){
        const auto chunk=listOffset+8+i*20;
        const auto id=bytes.substr(chunk,4);
        const auto start=riff::read64(data,chunk+4);
        const auto size=riff::read64(data,chunk+12);
        if(start<48||start>listOffset||size>listOffset-start)
            throw std::runtime_error("Invalid HALion preset chunk range");
        if(id=="Comp"||id=="Cont")throw std::runtime_error("Load this Multi from Plug-in Instruments");
        if(id=="Prog"&&size>4)program=true;
        if(id=="Info")layer|=isHalionLayerPreset(bytes.substr(start,size));
    }
    if(!program)throw std::runtime_error("The file contains no HALion Program");
    if(layer)throw std::runtime_error("This preset contains a Layer. Save it as a Program in HALion before selecting it in Producer.");
    return data;
}
}
