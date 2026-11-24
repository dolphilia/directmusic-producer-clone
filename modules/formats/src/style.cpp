#include <producer/formats/style.h>
#include <producer/music/variation.h>
#include <algorithm>
#include <bit>
#include <cmath>
#include <map>
#include <set>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
constexpr std::uint32_t persistPatternControl=1;
constexpr std::size_t inversionUpperOffset=151,inversionLowerOffset=152,automaticInversionOffset=132;
constexpr std::size_t unselectedNoteColourOffset=4,selectedNoteColourOffset=8;
constexpr std::size_t pianoRollViewOffset=32;
constexpr std::size_t partFlagsOffset=156,markerRecordSize=10;
constexpr std::uint16_t markerEnter=1,markerExit=2,markerChordChange=4;
constexpr std::uint32_t partUsesMarkers=1;
constexpr std::uint32_t rgbMask=0xffffff;
constexpr std::uint32_t variationChoiceMode=0xa0000000u;
constexpr std::size_t savedVariationChoicesOffset=4;
constexpr std::uint32_t swapRedBlue(std::uint32_t colour) {
    return ((colour&0xff)<<16)|(colour&0xff00)|((colour>>16)&0xff);
}
StyleNoteColours readDisplayColours(const Bytes& data) {
    StyleNoteColours colours;
    if(data.size()>=unselectedNoteColourOffset+4)
        colours.unselected=swapRedBlue(read32(data,unselectedNoteColourOffset));
    if(data.size()>=selectedNoteColourOffset+4)
        colours.selected=swapRedBlue(read32(data,selectedNoteColourOffset));
    return colours;
}
StyleNoteColours readNoteColours(const Chunk& ref) {
    if(const auto* roll=ref.find("LIST","pprl"))
        if(const auto* display=roll->find("pprc"))return readDisplayColours(display->data);
    return {};
}
Bytes defaultPianoRollDesign() {
    // Producer's pprc defaults, including the viewport fields in a design file.
    constexpr StyleNoteColours colours;
    Bytes data(72);
    put32(data,0,1);
    put32(data,unselectedNoteColourOffset,swapRedBlue(colours.unselected));
    put32(data,selectedNoteColourOffset,swapRedBlue(colours.selected));
    putDouble(data,16,0.1);
    put32(data,28,200);
    put32(data,pianoRollViewOffset,1);
    put32(data,36,192);
    put32(data,52,0x800080);
    put32(data,56,0x23a01e);
    return data;
}
template<class C>auto* optional(C& parent,const std::string& id,const std::string& form="") {
    if(std::count_if(parent.children.begin(),parent.children.end(),[&](const auto& c){return c.id==id&&(form.empty()||c.type==form);})>1)
        throw std::runtime_error("Ambiguous Style field: "+id+form);
    return parent.find(id,form);
}
template<class C>auto& required(C& parent,const std::string& id,const std::string& form="") {
    auto* child=optional(parent,id,form);
    if(!child)throw std::runtime_error("Missing Style field: "+id+form);
    return *child;
}
bool isPatternTrack(const Chunk& root) {return root.id=="RIFF"&&root.type=="DMPT";}
constexpr Guid patternBarsDesign{0xd3,0xd6,0xda,0x14,0x7c,0x84,0x4d,0x3c,0x9b,0x7b,0x45,0x58,0x42,0x41,0x52,0x31};
bool patternBarsChunk(const Chunk& child) {
    return child.id=="pbar"&&child.data.size()>=24&&readGuid(child.data,0)==patternBarsDesign;
}
template<class C>auto& partOwner(C& root) {
    return isPatternTrack(root)?required(root,"LIST","pttn"):root;
}
template<class C>auto& nth(C& root,const std::string& form,std::size_t index) {
    if(kind(root)!=Kind::style&&!isPatternTrack(root))throw std::runtime_error("Expected Style or Pattern Track owner");
    auto& owner=form=="part"?partOwner(root):root;
    for(auto& c:owner.children)if(c.id=="LIST"&&c.type==form&&index--==0)return c;
    throw std::runtime_error("Stale Style selection");
}
void validateMeter(StyleMeter meter) {
    if(!meter.beats||meter.beats>255||!meter.denominator||meter.denominator>256
        ||(meter.denominator&(meter.denominator-1))||!meter.grids||meter.grids>UINT16_MAX)
        throw std::runtime_error("Invalid Style time signature");
}
StyleMeter readMeter(ByteView data) {
    if(data.size()<4)throw std::runtime_error("Truncated Style time signature");
    StyleMeter result{data[0],data[1]?unsigned(data[1]):256u,read16(data,2)};
    validateMeter(result);return result;
}
void writeMeter(Bytes& data,StyleMeter meter) {
    validateMeter(meter);
    data[0]=static_cast<std::uint8_t>(meter.beats);
    data[1]=static_cast<std::uint8_t>(meter.denominator==256?0:meter.denominator);
    put16(data,2,static_cast<std::uint16_t>(meter.grids));
}
void validateName(const std::string& name) {
    if(name.empty()||name.find('\0')!=std::string::npos||utf16le(name).size()>512)
        throw std::runtime_error("Style names need 1 to 255 UTF-16 characters");
}
void renewBandIdentity(Chunk& band) {
    const auto id=newGuid();
    if(auto* identity=optional(band,"guid"))identity->data.assign(id.begin(),id.end());
    else band.children.push_back(leaf("guid",Bytes(id.begin(),id.end())));
}
std::size_t tempoOffset(ByteView data) {
    if(data.size()!=12&&data.size()<16)throw std::runtime_error("Unsupported Style header layout");
    return data.size()==12?4:8;
}
void validatePattern(StylePatternSettings value) {
    (void)stylePatternLength(value.meter,value.measures);
    if(value.grooveLow>100||value.grooveHigh>100||value.grooveLow>value.grooveHigh)
        throw std::runtime_error("Pattern groove range must be between 0 and 100");
}
StylePatternSettings readPattern(ByteView data) {
    if(data.size()<10)throw std::runtime_error("Truncated Pattern header");
    StylePatternSettings result{readMeter(data),read16(data,8),data[4],data[5],read16(data,6)};
    validatePattern(result);return result;
}
void validateMotif(StyleMotifSettings value,music::Tick length) {
    if(value.start<0||value.start>=length||value.start>INT32_MAX||value.loopStart<0||value.loopStart>INT32_MAX
        ||value.loopEnd<0||value.loopEnd>INT32_MAX
        ||(value.loopEnd&&(value.loopStart>=value.loopEnd||value.loopEnd>length))
        ||(value.repeats&&value.loopStart>=(value.loopEnd?value.loopEnd:length)))
        throw std::runtime_error("Motif playback bounds are outside the Pattern");
}
StyleMotifSettings readMotif(ByteView data) {
    if(data.size()<20)throw std::runtime_error("Truncated Motif settings");
    return {read32(data,0),readSigned32(data,4),readSigned32(data,8),readSigned32(data,12),read32(data,16)};
}
std::size_t noteStride(ByteView data) {
    const auto stride=read32(data,0);
    if(stride<22||(data.size()-4)%stride)throw std::runtime_error("Unsupported Style note array");
    return stride;
}
std::vector<StyleNote> readNotes(const Chunk& part) {
    std::vector<StyleNote> result;
    const auto* notes=optional(part,"note");if(!notes)return result;
    const auto& data=notes->data;
    const auto stride=noteStride(data);
    result.reserve((data.size()-4)/stride);
    for(std::size_t at=4;at<data.size();at+=stride)
        result.push_back({readSigned32(data,at),readSigned32(data,at+8),read32(data,at+4),
            readSigned16(data,at+12),read16(data,at+14),data[at+16],data[at+21],data[at+20]});
    return result;
}
std::size_t curveStride(const Chunk& chunk) {
    if(chunk.id!="crve"||chunk.data.size()<4)return 0;
    const auto stride=read32(chunk.data,0);
    return stride>=28&&(chunk.data.size()-4)%stride==0?stride:0;
}
constexpr int pitchBendCentre=8192;
constexpr std::array<std::size_t,3> curveValueOffsets{18,20,22};
constexpr const char* pitchBendEncodingChunk="pben";
std::optional<int> partPitchBendBias(const Chunk& part) {
    if(const auto* encoding=part.find(pitchBendEncodingChunk);
        encoding&&encoding->data.size()==1&&encoding->data[0]==1)return pitchBendCentre;
    bool hasBend=false;
    for(const auto& chunk:part.children)if(const auto stride=curveStride(chunk)){
        for(std::size_t at=4;at<chunk.data.size();at+=stride){
            if(chunk.data[at+24]!=3)continue;
            hasBend=true;
            for(const auto offset:curveValueOffsets){
                const auto raw=read16(chunk.data,at+offset);
                if(raw>=pitchBendCentre&&raw<2*pitchBendCentre)return pitchBendCentre;
            }
        }
    }
    return hasBend?std::optional(0):std::nullopt;
}
int curvePitchBendBias(ByteView data,std::size_t at,int partBias) {
    if(data[at+24]!=3)return 0;
    // A previous Mac build could append a signed bend to a native Part.
    for(const auto offset:curveValueOffsets)if(readSigned16(data,at+offset)<0)return 0;
    return partBias;
}
void retainPitchBendEncoding(Chunk& part,int bias) {
    // New unsigned bends entirely below centre can look like older signed
    // values. Leave an explicit encoding marker only when the fields overlap.
    if(bias==pitchBendCentre&&partPitchBendBias(part)==0&&!part.find(pitchBendEncodingChunk))
        part.children.push_back(leaf(pitchBendEncodingChunk,{1}));
}
std::size_t markerStride(const Chunk& chunk) {
    if(chunk.id!="mrkr"||chunk.data.size()<4)return 0;
    const auto stride=read32(chunk.data,0);
    return stride>=markerRecordSize&&(chunk.data.size()-4)%stride==0?stride:0;
}
bool supportedMarkerFlags(std::uint16_t flags) {
    return (flags&(markerEnter|markerExit))&&(flags&~(markerEnter|markerExit|markerChordChange))==0;
}
std::vector<StyleSwitchPoint> readSwitchPoints(const Chunk& part) {
    std::map<std::int32_t,StyleSwitchPoint> grouped;
    for(const auto& chunk:part.children)if(const auto stride=markerStride(chunk)){
        for(std::size_t at=4;at<chunk.data.size();at+=stride){
            const auto mask=read32(chunk.data,at+4);
            const auto flags=read16(chunk.data,at+8);
            if(!mask||!supportedMarkerFlags(flags))continue;
            const auto grid=readSigned32(chunk.data,at);
            auto& point=grouped[grid];point.grid=grid;
            if(flags&markerEnter){
                point.enter|=mask;
                if(flags&markerChordChange)point.enterChord|=mask;
            }
            if(flags&markerExit){
                point.exit|=mask;
                if(flags&markerChordChange)point.exitChord|=mask;
            }
        }
    }
    std::vector<StyleSwitchPoint> points;
    points.reserve(grouped.size());
    for(const auto& [grid,point]:grouped)points.push_back(point);
    return points;
}
void readPartCurves(const Chunk& part,StylePart& result) {
    const auto partBias=partPitchBendBias(part).value_or(0);
    for(const auto& chunk:part.children)if(const auto stride=curveStride(chunk)){
        const auto& data=chunk.data;
        for(std::size_t at=4;at<data.size();at+=stride){
            const auto type=data[at+24];
            const music::Controller controller{type,type==4||type==6?data[at+26]:std::uint8_t{0},
                (type==7||type==8)&&stride>=30?read16(data,at+28):std::uint16_t{0}};
            if(type>=3&&type<=8&&std::ranges::find(result.controllers,controller)==result.controllers.end())
                result.controllers.push_back(controller);
            music::Curve curve;
            curve.offset=readSigned16(data,at+16);
            curve.time=styleGridTime(result.meter,readSigned32(data,at))+curve.offset;
            curve.duration=readSigned32(data,at+8);
            curve.resetDuration=readSigned32(data,at+12);
            const auto bias=curvePitchBendBias(data,at,partBias);
            curve.start=static_cast<std::int16_t>(readSigned16(data,at+18)-bias);
            curve.end=static_cast<std::int16_t>(readSigned16(data,at+20)-bias);
            curve.reset=static_cast<std::int16_t>(readSigned16(data,at+22)-bias);
            curve.controller=controller;
            curve.shape=data[at+25];
            curve.flags=data[at+27];
            if(stride>=32)curve.merge=read16(data,at+30);
            result.curves.push_back({curve,read32(data,at+4)});
        }
    }
}
void writeStyleCurve(Bytes& data,std::size_t at,std::size_t stride,StyleMeter meter,const StyleCurve& value,int bias) {
    const auto& curve=value.curve;
    auto validated=curve;
    if(validated.controller.type==6)validated.controller.data=0;
    if(!music::supportedCurve(validated)||
        (curve.controller.parameter&&stride<30)||(curve.merge&&stride<32))
        throw std::runtime_error("Invalid Style curve");
    const auto originalBase=curve.time-curve.offset;
    auto grid=nearestStyleGrid(meter,originalBase);
    if(styleGridTime(meter,grid)!=originalBase){
        grid=nearestStyleGrid(meter,curve.time);
        if(grid>INT32_MIN&&styleGridTime(meter,grid)>curve.time)--grid;
    }
    const auto offset=curve.time-styleGridTime(meter,grid);
    if(offset<INT16_MIN||offset>INT16_MAX)throw std::runtime_error("Style curve offset is out of range");
    put32(data,at,static_cast<std::uint32_t>(grid));
    put32(data,at+4,value.variations);
    put32(data,at+8,static_cast<std::uint32_t>(curve.duration));
    put32(data,at+12,static_cast<std::uint32_t>(curve.resetDuration));
    put16(data,at+16,static_cast<std::uint16_t>(offset));
    put16(data,at+18,static_cast<std::uint16_t>(curve.start+bias));
    put16(data,at+20,static_cast<std::uint16_t>(curve.end+bias));
    put16(data,at+22,static_cast<std::uint16_t>(curve.reset+bias));
    data[at+24]=curve.controller.type;
    data[at+25]=curve.shape;
    if(curve.controller.type==4||curve.controller.type==6)data[at+26]=curve.controller.data;
    data[at+27]=curve.flags;
    if(stride>=30&&(curve.controller.type==7||curve.controller.type==8))
        put16(data,at+28,curve.controller.parameter);
    if(stride>=32)put16(data,at+30,curve.merge);
}
StyleInversionSettings readPartInversion(const Chunk& part,ByteView header) {
    StyleInversionSettings result;
    if(header.size()>inversionLowerOffset){
        const auto low=header[inversionLowerOffset],high=header[inversionUpperOffset];
        if(high<=127&&int(high)-low>=12)result.range={low,high};
    }
    if(const auto* design=part.find("pptd");design&&design->data.size()>automaticInversionOffset)
        result.automatic=design->data[automaticInversionOffset]!=0;
    return result;
}
music::InversionRange automaticPartInversion(const Chunk& root,const Chunk& part,ByteView header,
    const music::HarmonyTimeline* harmony,unsigned level) {
    static const music::HarmonyTimeline reference;
    const auto partId=readGuid(header,132);
    const auto inStylePattern=!isPatternTrack(root)&&std::ranges::any_of(root.children,[&](const auto& pattern){
        if(pattern.id!="LIST"||pattern.type!="pttn"||(read16(required(pattern,"ptnh").data,6)&styleMotif))return false;
        return std::ranges::any_of(pattern.children,[&](const auto& ref){
            return ref.id=="LIST"&&ref.type=="pref"&&readGuid(required(ref,"prfc").data,0)==partId;
        });
    });
    const auto& composition=harmony?*harmony:inStylePattern?stylePatternCompositionHarmony():reference;
    const auto defaultMode=header.size()>150?header[150]:stylePlayFromPart;
    const auto meter=harmony?readMeter(header):StyleMeter{};
    int low=127,high=-1;
    for(const auto& note:readNotes(part)){
        const auto mode=note.playMode==stylePlayFromPart?defaultMode:note.playMode;
        const auto at=harmony?styleGridTime(meter,note.grid):0;
        if(const auto pitch=music::musicValuePitch(note.musicValue,mode,level,composition.key,composition.at(at))){
            low=std::min(low,int(*pitch));
            high=std::max(high,int(*pitch));
        }
    }
    if(high<0)return {};
    low=std::clamp(low-1,0,115);
    return {static_cast<std::uint8_t>(low),static_cast<std::uint8_t>(std::clamp(high+1,low+12,127))};
}
void writePartInversionRange(Bytes& header,music::InversionRange value) {
    if(header.size()<=inversionLowerOffset){
        if(value==music::InversionRange{})return;
        const bool legacy=header.size()<=150;
        header.resize(160);
        if(legacy)header[150]=stylePlayFromPart;
    }
    header[inversionUpperOffset]=value.high;
    header[inversionLowerOffset]=value.low;
}
void writeNote(Bytes& data,std::size_t at,const StyleNote& value) {
    if(value.duration<=0||!value.velocity||value.velocity>127)throw std::runtime_error("Style notes need a positive duration and velocity 1 to 127");
    put32(data,at,static_cast<std::uint32_t>(value.grid));put32(data,at+4,value.variations);
    put32(data,at+8,static_cast<std::uint32_t>(value.duration));put16(data,at+12,static_cast<std::uint16_t>(value.offset));
    put16(data,at+14,value.musicValue);data.at(at+16)=value.velocity;data.at(at+21)=value.playMode;
}
auto patternIterator(Chunk& root,std::size_t index) {
    auto& pattern=nth(root,"pttn",index);
    return root.children.begin()+(&pattern-root.children.data());
}
music::Tick gridTick(StyleMeter meter,std::int32_t grid) {
    const auto numerator=static_cast<music::Tick>(grid)*(music::clocksPerQuarter*4/meter.denominator);
    return numerator/meter.grids-(numerator%meter.grids<0?1:0);
}
}

music::Tick stylePatternLength(StyleMeter meter,unsigned measures) {
    validateMeter(meter);
    if(!measures||measures>UINT16_MAX)throw std::runtime_error("Pattern length must be 1 to 65535 measures");
    return static_cast<music::Tick>(measures)*meter.beats*music::clocksPerQuarter*4/meter.denominator;
}
music::Tick styleGridTime(StyleMeter meter,std::int32_t grid) {
    validateMeter(meter);
    return gridTick(meter,grid);
}
std::optional<std::uint8_t> styleNotePitch(const StylePart& part,const StyleNote& note,unsigned level,
    const music::HarmonyTimeline& harmony) {
    const auto mode=note.playMode==stylePlayFromPart?part.playMode:note.playMode;
    const auto at=styleGridTime(part.meter,note.grid);
    return music::musicValuePitch(note.musicValue,mode,level,harmony.key,harmony.at(at));
}
const music::HarmonyTimeline& stylePatternCompositionHarmony() {
    // The standalone Pattern editor uses 2CM7 as its default composition chord.
    static const music::HarmonyTimeline composition{{},{{0,{0,{{0x891,music::majorScale,0,UINT32_MAX,12,12}}}}}};
    return composition;
}
std::int32_t nearestStyleGrid(StyleMeter meter,music::Tick tick) {
    validateMeter(meter);
    const auto first=gridTick(meter,INT32_MIN),last=gridTick(meter,INT32_MAX);
    if(tick<=first)return INT32_MIN;
    if(tick>=last)return INT32_MAX;
    const auto beat=music::clocksPerQuarter*4/meter.denominator;
    const auto numerator=tick*meter.grids;
    const auto floor=numerator/beat-(numerator%beat<0?1:0);
    const auto left=static_cast<std::int32_t>(floor),right=static_cast<std::int32_t>(floor+1);
    return tick-gridTick(meter,left)<=gridTick(meter,right)-tick?left:right;
}
const Chunk& stylePatternAt(const Chunk& root,std::size_t index){return nth(root,"pttn",index);}
Chunk newStyle(const std::string& name) {
    validateName(name);
    Bytes header(12);writeMeter(header,{});putDouble(header,4,120);
    const auto id=newGuid();
    auto root=container("RIFF","DMST",{leaf("styh",header),leaf("guid",Bytes(id.begin(),id.end())),leaf("vers",Bytes(8))});
    setDocumentName(root,name);return root;
}
Chunk newAuthoringStyle(const std::string& name) {
    auto root=newStyle(name);
    const auto index=addStylePattern(root,"Pattern1",0);
    auto& pattern=nth(root,"pttn",index);
    auto& header=required(pattern,"ptnh").data;
    header[4]=header[10]=1;
    put32(required(pattern,"rhtm").data,0,1);
    addStyleBand(root,"Band1",true);
    return root;
}
Chunk newPatternTrack(StyleSettings settings) {
    auto style=newStyle("Pattern");
    changeStyleSettings(style,"Pattern",settings);
    addStylePattern(style,"Pattern",0);
    auto pattern=std::move(required(style,"LIST","pttn"));
    required(required(pattern,"LIST","pref"),"prfc").data[21]=static_cast<std::uint8_t>(music::VariationMode::random);
    auto ref=std::find_if(pattern.children.begin(),pattern.children.end(),[](const auto& chunk){
        return chunk.id=="LIST"&&chunk.type=="pref";
    });
    pattern.children.insert(ref,std::move(required(style,"LIST","part")));
    put32(required(pattern,"rhtm").data,0,1);
    return container("RIFF","DMPT",{std::move(required(style,"styh")),std::move(pattern)});
}
namespace {
template<class C>auto& segmentPattern(C& segment,std::size_t index) {
    if(kind(segment)!=Kind::segment)throw std::runtime_error("Expected Segment owner");
    auto& track=required(segment,"LIST","trkl").children.at(index);
    if(track.id!="RIFF"||track.type!="DMTK"||read32(required(track,"trkh").data,0)!=patternTrackClass)
        throw std::runtime_error("Select a Pattern Track");
    return required(track,"RIFF","DMPT");
}
}
const Chunk& patternTrackAt(const Chunk& root,std::size_t track) {return segmentPattern(root,track);}
Chunk& patternTrackAt(Chunk& root,std::size_t track) {return segmentPattern(root,track);}
void deletePatternTrack(Chunk& root,std::size_t track){
    (void)patternTrackAt(root,track);
    auto& tracks=required(root,"LIST","trkl").children;
    tracks.erase(tracks.begin()+static_cast<std::ptrdiff_t>(track));
}
namespace {
void setPartReferenceLinked(Chunk& ref,bool linked) {
    auto* design=ref.find("ppfd");
    if(!design){
        if(!linked)return;
        ref.children.push_back(leaf("ppfd",Bytes(4)));
        design=&ref.children.back();
    }
    if(design->data.size()<4)design->data.resize(4);
    const auto flags=read32(design->data,0);
    put32(design->data,0,linked?flags|1u:flags&~1u);
}
Chunk newEmbeddedPatternReference(const Guid& identity,std::uint32_t pchannel,const std::string& name,bool linked) {
    Bytes header(28);
    putGuid(header,0,identity);
    put16(header,16,static_cast<std::uint16_t>(pchannel));
    header[20]=100;
    header[21]=static_cast<std::uint8_t>(music::VariationMode::random);
    put32(header,24,pchannel);
    auto ref=container("LIST","pref",{leaf("prfc",std::move(header)),leaf("ppfd",Bytes(4))});
    if(linked)setPartReferenceLinked(ref,true);
    setDocumentName(ref,name);
    auto display=defaultPianoRollDesign();
    put32(display,0,linked?1u:UINT32_MAX);
    put32(display,pianoRollViewOffset,0);
    ref.children.push_back(container("LIST","pprl",{leaf("pprc",std::move(display))}));
    return ref;
}
}
std::size_t addEmbeddedPatternPart(Chunk& root,std::uint32_t pchannel){
    if(!isPatternTrack(root)||pchannel>=0xfffffffcu)throw std::runtime_error("Invalid Pattern Track or PChannel");
    const auto view=inspectStyle(root);
    const auto& pattern=view.patterns.at(0);
    if(view.parts.size()>=1000||pattern.parts.size()>=1000)
        throw std::runtime_error("Pattern Track part capacity exceeded");
    const auto name=pattern.name.empty()?"Pattern":pattern.name;
    auto source=newPatternTrack(view.settings);
    changeStylePart(source,0,{name,pattern.settings.meter,pattern.settings.measures,
        pchannel%16==9?stylePlayFixed:stylePlayChordScale});
    auto& sourcePattern=partOwner(source);
    auto part=std::move(required(sourcePattern,"LIST","part"));
    auto& partHeader=required(part,"prth").data;
    for(std::size_t i=0;i<32;++i)put32(partHeader,4+i*4,0x7fffffffu);
    auto ref=newEmbeddedPatternReference(readGuid(partHeader,132),pchannel,name,false);
    part.children.push_back(leaf("pptd",Bytes(152)));
    auto& children=partOwner(root).children;
    children.reserve(children.size()+2);
    const auto firstRef=std::ranges::find_if(children,[](const auto& c){return c.id=="LIST"&&c.type=="pref";});
    children.insert(firstRef,std::move(part));
    children.push_back(std::move(ref));
    return pattern.parts.size();
}
static Chunk& partReferenceAt(Chunk& root,std::size_t pattern,std::size_t index);

namespace {
void clearEmbeddedEditLink(Chunk& root,const std::vector<StylePartRef>& refs,std::size_t reference) {
    const auto& selected=refs.at(reference);
    if(!selected.editLinked)return;
    setPartReferenceLinked(partReferenceAt(root,0,reference),false);
    std::optional<std::size_t> peer;
    for(std::size_t i=0;i<refs.size();++i){
        if(i==reference||refs[i].part!=selected.part||!refs[i].editLinked)continue;
        if(peer)return;
        peer=i;
    }
    if(peer)setPartReferenceLinked(partReferenceAt(root,0,*peer),false);
}
}

std::size_t linkEmbeddedPatternPart(Chunk& root,std::size_t sourceRef,std::uint32_t pchannel) {
    if(!isPatternTrack(root)||pchannel>=0xfffffffcu)throw std::runtime_error("Invalid Pattern Track or PChannel");
    const auto view=inspectStyle(root);
    const auto& pattern=view.patterns.at(0);
    if(pattern.parts.size()>=1000)throw std::runtime_error("Pattern Track part capacity exceeded");
    const auto& source=pattern.parts.at(sourceRef);
    if(!source.editLinked)unshareStylePart(root,0,sourceRef);
    auto& sourceChunk=partReferenceAt(root,0,sourceRef);
    auto ref=newEmbeddedPatternReference(readGuid(required(sourceChunk,"prfc").data,0),pchannel,
        pattern.name.empty()?"Pattern":pattern.name,true);
    setPartReferenceLinked(sourceChunk,true);
    auto& children=partOwner(root).children;
    children.push_back(std::move(ref));
    return pattern.parts.size();
}

void unlinkEmbeddedPatternPart(Chunk& root,std::size_t reference) {
    if(!isPatternTrack(root))throw std::runtime_error("Expected Pattern Track");
    const auto view=inspectStyle(root);
    clearEmbeddedEditLink(root,view.patterns.at(0).parts,reference);
}

void editEmbeddedPatternPart(Chunk& root,std::size_t reference,const std::function<void(Chunk&,std::size_t)>& edit) {
    if(!isPatternTrack(root))throw std::runtime_error("Expected Pattern Track");
    const auto view=inspectStyle(root);
    const auto& refs=view.patterns.at(0).parts;
    const auto& selected=refs.at(reference);
    const auto part=selected.part;
    std::vector<std::size_t> editedRefs;
    bool hasOtherOwners=false;
    for(std::size_t i=0;i<refs.size();++i){
        if(refs[i].part!=part)continue;
        if(i==reference||(selected.editLinked&&refs[i].editLinked))editedRefs.push_back(i);
        else hasOtherOwners=true;
    }
    if(!hasOtherOwners){
        edit(root,part);
        return;
    }
    // Independent references can retain the same native Part until a content edit.
    auto staged=root;
    edit(staged,part);
    auto& modified=nth(staged,"part",part);
    const auto& original=nth(root,"part",part);
    if(modified.encode()==original.encode())return;
    if(view.parts.size()>=1000)throw std::runtime_error("Style Part capacity exceeded");
    auto copy=std::move(modified);
    modified=original;
    const auto id=newGuid();
    putGuid(required(copy,"prth").data,132,id);
    for(const auto index:editedRefs)putGuid(required(partReferenceAt(staged,0,index),"prfc").data,0,id);
    auto& children=partOwner(staged).children;
    const auto firstRef=std::ranges::find_if(children,[](const auto& child){return child.id=="LIST"&&child.type=="pref";});
    children.insert(firstRef,std::move(copy));
    root=std::move(staged);
}

void setEmbeddedPatternDisplayVariations(Chunk& root,std::size_t reference,std::uint32_t mask,
                                         std::optional<std::size_t> display) {
    if(!isPatternTrack(root))throw std::runtime_error("Expected Pattern Track");
    auto& ref=partReferenceAt(root,0,reference);
    if(!ref.find("LIST","pprl")){
        if(display.value_or(0)!=0)throw std::out_of_range("Pattern display");
        ref.children.push_back(container("LIST","pprl",{}));
    }
    std::size_t index=0;
    for(auto& roll:ref.children)if(roll.id=="LIST"&&roll.type=="pprl"){
        if(display&&index++!=*display)continue;
        auto* design=roll.find("pprc");
        if(!design){
            roll.children.insert(roll.children.begin(),leaf("pprc",defaultPianoRollDesign()));
            design=&roll.children.front();
        }
        if(design->data.size()<4)design->data.resize(4);
        put32(design->data,0,mask);
        if(display)return;
    }
    if(display)throw std::out_of_range("Pattern display");
}

static void setPianoRollExpanded(Chunk& roll,bool expanded){
    auto* design=roll.find("pprc");
    const bool hasView=design&&design->data.size()>=pianoRollViewOffset+4;
    const bool wasExpanded=hasView&&read32(design->data,pianoRollViewOffset)==0;
    if(wasExpanded==expanded)return;
    if(!hasView){
        auto data=defaultPianoRollDesign();
        if(design)std::ranges::copy(design->data,data.begin());
        if(!design||design->data.size()<4)put32(data,0,UINT32_MAX);
        if(!design){
            roll.children.insert(roll.children.begin(),leaf("pprc",std::move(data)));
            design=&roll.children.front();
        }else design->data=std::move(data);
    }
    put32(design->data,pianoRollViewOffset,expanded?0:1);
}

void setEmbeddedPatternDisplayExpanded(Chunk& root,std::size_t reference,std::size_t display,bool expanded) {
    if(!isPatternTrack(root))throw std::runtime_error("Expected Pattern Track");
    auto& ref=partReferenceAt(root,0,reference);
    std::size_t index=0;
    for(auto& roll:ref.children)if(roll.id=="LIST"&&roll.type=="pprl"&&index++==display){
        setPianoRollExpanded(roll,expanded);
        return;
    }
    if(index||display)throw std::out_of_range("Pattern display");
    if(!expanded)return;
    ref.children.push_back(container("LIST","pprl",{}));
    setPianoRollExpanded(ref.children.back(),true);
}

void setEmbeddedPatternControllerLanesExpanded(Chunk& root,std::size_t reference,std::size_t display,bool expanded) {
    if(!isPatternTrack(root))throw std::runtime_error("Expected Pattern Track");
    auto& ref=partReferenceAt(root,0,reference);
    std::size_t index=0;
    for(auto& roll:ref.children)if(roll.id=="LIST"&&roll.type=="pprl"&&index++==display){
        auto* design=roll.find("cvau");
        if(!design){
            if(expanded)roll.children.push_back(leaf("cvau",Bytes(4)));
        }else{
            if(design->data.size()<4)design->data.resize(4);
            put32(design->data,0,expanded?0:1);
        }
        return;
    }
    if(index||display)throw std::out_of_range("Pattern display");
    if(expanded)ref.children.push_back(container("LIST","pprl",{leaf("cvau",Bytes(4))}));
}

void addEmbeddedPatternDisplay(Chunk& root,std::size_t reference,std::uint32_t existingVariations) {
    if(!isPatternTrack(root))throw std::runtime_error("Expected Pattern Track");
    auto& ref=partReferenceAt(root,0,reference);
    if(!ref.find("LIST","pprl"))setEmbeddedPatternDisplayVariations(root,reference,existingVariations);
    ref.children.push_back(container("LIST","pprl",{leaf("pprc",defaultPianoRollDesign())}));
    for(auto& roll:ref.children)if(roll.id=="LIST"&&roll.type=="pprl")setPianoRollExpanded(roll,true);
}
void deleteEmbeddedPatternDisplay(Chunk& root,std::size_t reference,std::size_t display) {
    if(!isPatternTrack(root))throw std::runtime_error("Expected Pattern Track");
    auto& ref=partReferenceAt(root,0,reference);
    const auto isRoll=[](const auto& chunk){return chunk.id=="LIST"&&chunk.type=="pprl";};
    if(std::ranges::count_if(ref.children,isRoll)<=1){
        if(display!=0)throw std::out_of_range("Pattern display");
        deleteEmbeddedPatternPart(root,reference);
        return;
    }
    const auto found=std::ranges::find_if(ref.children,[&](const auto& chunk){return isRoll(chunk)&&display--==0;});
    if(found==ref.children.end())throw std::out_of_range("Pattern display");
    ref.children.erase(found);
}
void deleteEmbeddedPatternPart(Chunk& root,std::size_t reference){
    if(!isPatternTrack(root))throw std::runtime_error("Expected Pattern Track");
    const auto view=inspectStyle(root);
    const auto& refs=view.patterns.at(0).parts;
    const auto part=refs.at(reference).part;
    const auto count=std::ranges::count(refs,part,&StylePartRef::part);
    clearEmbeddedEditLink(root,refs,reference);
    auto& children=partOwner(root).children;
    const auto selected=std::ranges::find_if(children,[&](const auto& c){
        return c.id=="LIST"&&c.type=="pref"&&reference--==0;
    });
    children.erase(selected);
    if(count==1){
        const auto& chunk=nth(root,"part",part);
        children.erase(children.begin()+(&chunk-children.data()));
    }
}
StyleView inspectStyle(const Chunk& root) {
    const bool embedded=isPatternTrack(root);
    if(kind(root)!=Kind::style&&!embedded)throw std::runtime_error("Expected DMST Style or DMPT Pattern Track");
    StyleView view;
    const auto& header=required(root,"styh").data;
    view.settings={readMeter(header),readDouble(header,tempoOffset(header))};
    if(!std::isfinite(view.settings.tempo)||view.settings.tempo<=0)throw std::runtime_error("Invalid Style tempo");
    if(const auto* id=optional(root,"guid");id&&id->data.size()!=16)throw std::runtime_error("Invalid Style identity");
    std::map<Guid,std::size_t> parts;
    for(const auto& child:partOwner(root).children)if(child.id=="LIST"&&child.type=="part") {
        const auto& data=required(child,"prth").data;
        if(data.size()<150)throw std::runtime_error("Truncated Style Part header");
        StylePart part;part.identity=readGuid(data,132);part.name=documentName(child);
        part.meter=readMeter(data);part.measures=read16(data,148);
        (void)stylePatternLength(part.meter,part.measures);
        for(std::size_t i=0;i<32;++i)part.variationChoices[i]=read32(data,4+i*4);
        if(embedded)for(std::size_t i=0;i<32;++i)
            if((part.variationChoices[i]&~variationChoiceMode)==0)part.disabledVariations|=std::uint32_t{1}<<i;
        part.playMode=data.size()>150?data[150]:stylePlayFromPart;
        part.inversion=readPartInversion(child,data);
        part.notes=readNotes(child);
        if(embedded){
            if(const auto bars=std::ranges::find_if(child.children,patternBarsChunk);bars!=child.children.end()){
                part.extraBars.extension=std::min(read32(bars->data,16),maxSequenceExtensionBars);
                part.extraBars.pickup=read32(bars->data,20)!=0;
            }else{
                // Runtime and older files can carry signed note offsets without design settings.
                const auto bar=stylePatternLength(part.meter,1);
                const auto end=stylePatternLength(part.meter,part.measures);
                for(const auto& note:part.notes){
                    const auto start=styleGridTime(part.meter,note.grid)+note.offset;
                    part.extraBars.pickup|=start<0;
                    if(start>=end)part.extraBars.extension=std::max(part.extraBars.extension,
                        static_cast<unsigned>(std::min<music::Tick>((start-end)/bar+1,maxSequenceExtensionBars)));
                }
            }
        }
        part.hasCurves=std::ranges::any_of(child.children,[](const auto& c){return c.id=="crve"&&c.data.size()>4;});
        if(embedded&&part.hasCurves)readPartCurves(child,part);
        if(embedded)part.switchPoints=readSwitchPoints(child);
        if(!parts.emplace(part.identity,view.parts.size()).second)throw std::runtime_error("Duplicate Style Part identity");
        view.parts.push_back(std::move(part));
    }
    for(const auto& child:root.children)if(child.id=="LIST"&&child.type=="pttn") {
        StylePattern pattern;pattern.name=documentName(child);
        const auto& header=required(child,"ptnh").data;
        pattern.settings=readPattern(header);
        if(header.size()>=12)pattern.destinationGroove=std::pair<unsigned,unsigned>{header[10],header[11]};
        if(header.size()>=16)pattern.resetVariationOnPlay=(read32(header,12)&persistPatternControl)==0;
        if(const auto* motif=optional(child,"mtfs"))pattern.motif=readMotif(motif->data);
        pattern.hasBand=optional(child,"RIFF","DMBD")!=nullptr;
        for(const auto& ref:child.children)if(ref.id=="LIST"&&ref.type=="pref") {
            const auto& data=required(ref,"prfc").data;
            if(data.size()<20)throw std::runtime_error("Truncated Style Part reference");
            const auto found=parts.find(readGuid(data,0));
            if(found==parts.end())throw std::runtime_error("Unresolved Style Part identity");
            pattern.parts.push_back({found->second,read16(data,16),data.size()>=28?std::optional(read32(data,24)):std::nullopt,
                data[18],data[19],data.size()>=22?data[21]:std::uint8_t{0},{},readNoteColours(ref)});
            if(embedded)for(const auto& roll:ref.children)if(roll.id=="LIST"&&roll.type=="pprl"){
                StylePartDisplay display;
                if(const auto* design=roll.find("pprc")){
                    const auto& bytes=design->data;
                    if(bytes.size()>=4)display.variations=read32(bytes,0);
                    display.noteColours=readDisplayColours(bytes);
                    display.expanded=bytes.size()>=pianoRollViewOffset+4&&read32(bytes,pianoRollViewOffset)==0;
                }
                // The native cvau mode 1 shows the summary; mode 0 shows the individual controller strips.
                if(const auto* control=roll.find("cvau"))
                    display.controllerLanesExpanded=control->data.size()>=4&&read32(control->data,0)==0;
                for(const auto& strip:roll.children){
                    if(strip.id!="cvsu"||strip.data.size()!=16)continue;
                    const auto code=read32(strip.data,4);
                    if(code>129)continue;
                    const music::Controller controller{static_cast<std::uint8_t>(code==128?3:code==129?5:4),
                        static_cast<std::uint8_t>(code<128?code:0),0};
                    if(music::supportedController(controller)&&std::ranges::find(display.controllerLanes,controller)==display.controllerLanes.end())
                        display.controllerLanes.push_back(controller);
                }
                pattern.parts.back().displays.push_back(display);
            }
            if(embedded)if(const auto* design=ref.find("ppfd");design&&design->data.size()>=4)
                pattern.parts.back().editLinked=(read32(design->data,0)&1u)!=0;
            if(embedded)if(const auto* info=optional(ref,"LIST","UNFO"))
                if(const auto* name=optional(*info,"UNAM"))try{
                    pattern.parts.back().name=decodeUtf16le(name->data);
                }catch(const std::runtime_error&){}
        }
        view.patterns.push_back(std::move(pattern));
    }
    if(embedded){
        if(const auto* band=optional(partOwner(root),"RIFF","DMBD"))(void)inspectBand(*band);
    }else for(const auto& band:inspectStyleBands(root))(void)inspectBand(bandAt(root,band.address));
    return view;
}
void changeStyleTiming(Chunk& root,StyleSettings settings) {
    validateMeter(settings.meter);
    if(!std::isfinite(settings.tempo)||settings.tempo<1||settings.tempo>1000)throw std::runtime_error("Style tempo must be 1 to 1000 BPM");
    (void)inspectStyle(root);
    auto& data=required(root,"styh").data;
    writeMeter(data,settings.meter);putDouble(data,tempoOffset(data),settings.tempo);
}
void changeStyleSettings(Chunk& root,const std::string& name,StyleSettings settings) {
    validateName(name);
    changeStyleTiming(root,settings);
    setDocumentName(root,name);
}
std::size_t addStylePattern(Chunk& root,const std::string& name,std::uint32_t pchannel,bool motif) {
    if(kind(root)!=Kind::style)throw std::runtime_error("A Pattern Track owns one Pattern");
    validateName(name);const auto view=inspectStyle(root);
    if(pchannel>=0xfffffffcu)throw std::runtime_error("Invalid Style PChannel");
    if(view.patterns.size()>=1000||view.parts.size()>=1000)throw std::runtime_error("Style authoring capacity exceeded");
    const auto id=newGuid();
    Bytes ph(160),pt(16),ref(28),notes(4);
    writeMeter(ph,view.settings.meter);writeMeter(pt,view.settings.meter);
    for(std::size_t i=0;i<32;++i)put32(ph,4+i*4,UINT32_MAX);
    putGuid(ph,132,id);put16(ph,148,1);ph[150]=stylePlayFixed;ph[151]=127;
    pt[5]=100;pt[11]=100;put16(pt,8,1);put16(pt,6,motif?styleMotif:0);
    putGuid(ref,0,id);ref[20]=128;put32(ref,24,pchannel);put32(notes,0,24);
    auto part=container("LIST","part",{leaf("prth",ph),leaf("note",notes)});
    setDocumentName(part,name+" Part");
    auto pattern=container("LIST","pttn",{leaf("ptnh",pt),leaf("rhtm",Bytes(4)),container("LIST","pref",{leaf("prfc",ref)})});
    setDocumentName(pattern,name);
    if(motif){Bytes settings(20);put32(settings,16,1);pattern.children.push_back(leaf("mtfs",settings));}
    root.children.reserve(root.children.size()+2);
    root.children.push_back(std::move(part));root.children.push_back(std::move(pattern));
    return view.patterns.size();
}
std::size_t duplicateStylePattern(Chunk& root,std::size_t index,const std::string& name) {
    if(kind(root)!=Kind::style)throw std::runtime_error("A Pattern Track owns one Pattern");
    validateName(name);const auto view=inspectStyle(root);
    if(view.patterns.size()>=1000)throw std::runtime_error("Style authoring capacity exceeded");
    auto pattern=nth(root,"pttn",index);setDocumentName(pattern,name);
    root.children.push_back(std::move(pattern));return view.patterns.size();
}
Chunk copyStyleMotif(const Chunk& root,std::size_t index) {
    const auto view=inspectStyle(root);
    const auto& motif=view.patterns.at(index);
    if(!motif.isMotif())throw std::runtime_error("Select a Motif to copy");
    std::set<std::size_t> referenced;
    for(const auto& ref:motif.parts)referenced.insert(ref.part);
    std::vector<Chunk> chunks{required(root,"styh")};
    for(const auto part:referenced)chunks.push_back(nth(root,"part",part));
    chunks.push_back(nth(root,"pttn",index));
    return container("RIFF","DMST",std::move(chunks));
}
std::size_t pasteStyleMotif(Chunk& root,const Chunk& source,const std::string& name) {
    if(kind(root)!=Kind::style)throw std::runtime_error("Select a Style for the Motif");
    validateName(name);
    const auto target=inspectStyle(root);
    const auto copy=inspectStyle(source);
    if(copy.patterns.size()!=1||!copy.patterns.front().isMotif())
        throw std::runtime_error("Expected one copied Motif");
    if(target.patterns.size()>=1000||target.parts.size()+copy.parts.size()>1000)
        throw std::runtime_error("Style authoring capacity exceeded");

    std::map<Guid,Guid> identities;
    std::vector<Chunk> parts;
    parts.reserve(copy.parts.size());
    for(std::size_t i=0;i<copy.parts.size();++i){
        auto part=nth(source,"part",i);
        const auto id=newGuid();
        identities.emplace(copy.parts[i].identity,id);
        putGuid(required(part,"prth").data,132,id);
        parts.push_back(std::move(part));
    }
    auto motif=nth(source,"pttn",0);
    for(auto& child:motif.children)if(child.id=="LIST"&&child.type=="pref"){
        auto& data=required(child,"prfc").data;
        putGuid(data,0,identities.at(readGuid(data,0)));
    }
    if(auto* band=optional(motif,"RIFF","DMBD"))renewBandIdentity(*band);
    setDocumentName(motif,name);
    root.children.reserve(root.children.size()+parts.size()+1);
    for(auto& part:parts)root.children.push_back(std::move(part));
    root.children.push_back(std::move(motif));
    return target.patterns.size();
}
void changeStylePattern(Chunk& root,std::size_t index,const std::string& name,StylePatternSettings value) {
    validateName(name);validatePattern(value);
    const auto view=inspectStyle(root);const auto& old=view.patterns.at(index).settings;
    if((old.embellishment&styleMotif)!=(value.embellishment&styleMotif))throw std::runtime_error("Use New Pattern or New Motif to choose the document kind");
    auto& pattern=nth(root,"pttn",index);
    const bool layout=old.meter!=value.meter||old.measures!=value.measures;
    if(layout){
        auto& rhythm=required(pattern,"rhtm").data;
        if(rhythm.size()!=old.measures*4u)throw std::runtime_error("Pattern rhythm size differs from its length");
        if(const auto* motif=optional(pattern,"mtfs"))validateMotif(readMotif(motif->data),stylePatternLength(value.meter,value.measures));
        rhythm.resize(value.measures*4u,0);
    }
    auto& data=required(pattern,"ptnh").data;
    writeMeter(data,value.meter);data[4]=static_cast<std::uint8_t>(value.grooveLow);data[5]=static_cast<std::uint8_t>(value.grooveHigh);
    put16(data,6,value.embellishment);put16(data,8,static_cast<std::uint16_t>(value.measures));
    if(view.patterns[index].name!=name)setDocumentName(pattern,name);
}
void deleteStylePattern(Chunk& root,std::size_t index) {
    if(kind(root)!=Kind::style)throw std::runtime_error("A Pattern Track owns one Pattern");
    const auto view=inspectStyle(root);const auto& removed=view.patterns.at(index);
    std::set<Guid> candidates,retained;
    for(const auto& ref:removed.parts)candidates.insert(view.parts[ref.part].identity);
    for(std::size_t i=0;i<view.patterns.size();++i)if(i!=index)
        for(const auto& ref:view.patterns[i].parts)retained.insert(view.parts[ref.part].identity);
    root.children.erase(patternIterator(root,index));
    std::erase_if(root.children,[&](const auto& child){
        if(child.id!="LIST"||child.type!="part")return false;
        const auto id=readGuid(required(child,"prth").data,132);
        return candidates.contains(id)&&!retained.contains(id);
    });
}
bool unshareStylePart(Chunk& root,std::size_t pattern,std::size_t reference) {
    const auto view=inspectStyle(root);const auto selected=view.patterns.at(pattern).parts.at(reference).part;
    std::size_t count=0;
    for(const auto& p:view.patterns)for(const auto& ref:p.parts)if(ref.part==selected)++count;
    if(count<2)return false;
    if(view.parts.size()>=1000)throw std::runtime_error("Style Part capacity exceeded");
    auto copy=nth(root,"part",selected);const auto id=newGuid();putGuid(required(copy,"prth").data,132,id);
    auto& p=nth(root,"pttn",pattern);
    std::size_t index=0;
    for(auto& ref:p.children)if(ref.id=="LIST"&&ref.type=="pref"&&index++==reference){putGuid(required(ref,"prfc").data,0,id);break;}
    if(isPatternTrack(root)){
        clearEmbeddedEditLink(root,view.patterns.at(pattern).parts,reference);
        const auto firstRef=std::find_if(p.children.begin(),p.children.end(),[](const auto& child){
            return child.id=="LIST"&&child.type=="pref";
        });
        p.children.insert(firstRef,std::move(copy));
    }
    else root.children.insert(patternIterator(root,pattern),std::move(copy));
    return true;
}
static void writePartPlayMode(Bytes& header,std::uint8_t mode) {
    if(header.size()<150)throw std::runtime_error("Truncated Style Part header");
    if(header.size()<151){
        if(mode==stylePlayFromPart)return;
        header.resize(160);
        header[inversionUpperOffset]=127;
    }
    header[150]=mode;
}
void setStylePartPlayMode(Chunk& root,std::size_t index,std::uint8_t mode) {
    auto& part=nth(root,"part",index);
    auto& header=required(part,"prth").data;
    const auto previous=header.size()>150?header[150]:stylePlayFromPart;
    writePartPlayMode(header,mode);
    if(mode!=previous)refreshAutomaticStylePartInversion(root,index);
}
void changeEmbeddedPatternPartPlayMode(Chunk& root,std::size_t reference,std::uint8_t mode,
    const music::HarmonyTimeline& harmony) {
    if(!isPatternTrack(root))throw std::runtime_error("Expected Pattern Track");
    const auto view=inspectStyle(root);
    const auto& ref=view.patterns.at(0).parts.at(reference);
    const auto& part=view.parts.at(ref.part);
    const auto previous=part.playMode;
    if(mode==previous)return;
    const auto level=ref.subChordLevel;
    const bool reencode=(previous<=2||mode<=2)&&music::supportsMusicValueMode(previous)&&
        music::supportsMusicValueMode(mode);
    std::vector<std::pair<std::size_t,std::uint16_t>> replacements;
    if(reencode)for(std::size_t i=0;i<part.notes.size();++i){
        const auto& note=part.notes[i];
        if(note.playMode!=stylePlayFromPart)continue;
        const auto pitch=styleNotePitch(part,note,level,harmony);
        const auto at=styleGridTime(part.meter,note.grid);
        const auto value=pitch?music::pitchMusicValue(*pitch,mode,level,harmony.key,harmony.at(at)):std::nullopt;
        if(!value)throw std::runtime_error("The new Play Mode cannot preserve a Pattern note at its current pitch");
        if(*value!=note.musicValue)replacements.emplace_back(i,*value);
    }
    editEmbeddedPatternPart(root,reference,[&](auto& payload,auto index){
        auto& edited=nth(payload,"part",index);
        if(!replacements.empty()){
            auto& records=required(edited,"note").data;
            const auto stride=noteStride(records);
            for(const auto& [i,value]:replacements)put16(records,4+i*stride+14,value);
        }
        writePartPlayMode(required(edited,"prth").data,mode);
        refreshAutomaticStylePartInversion(payload,index,&harmony,level);
    });
}
void changeEmbeddedPatternPartChordLevel(Chunk& root,std::size_t reference,std::uint8_t level,
    const music::HarmonyTimeline& harmony) {
    if(!isPatternTrack(root))throw std::runtime_error("Expected Pattern Track");
    const auto view=inspectStyle(root);
    auto ref=view.patterns.at(0).parts.at(reference);
    if(ref.subChordLevel==level)return;
    const auto& part=view.parts.at(ref.part);
    std::vector<std::pair<std::size_t,std::uint16_t>> replacements;
    for(std::size_t i=0;i<part.notes.size();++i){
        const auto& note=part.notes[i];
        const auto oldPitch=styleNotePitch(part,note,ref.subChordLevel,harmony);
        const auto newPitch=styleNotePitch(part,note,level,harmony);
        if(!oldPitch||!newPitch||oldPitch==newPitch)continue;
        const auto mode=note.playMode==stylePlayFromPart?part.playMode:note.playMode;
        const auto& chord=harmony.at(styleGridTime(part.meter,note.grid));
        const auto previous=note.musicValue;
        auto accidental=static_cast<int>(previous&15u);
        if(accidental>=8)accidental-=16;
        accidental+=int(*oldPitch)-*newPitch;
        std::optional<std::uint16_t> value;
        // Keep the note on the same chord degree if a new accidental suffices.
        if((mode&8)&&accidental>=-8&&accidental<=7){
            const auto candidate=static_cast<std::uint16_t>((previous&0xfff0u)|((accidental+16)%16));
            if(music::musicValuePitch(candidate,mode,level,harmony.key,chord)==oldPitch)value=candidate;
        }
        if(!value)value=music::pitchMusicValue(*oldPitch,mode,level,harmony.key,chord,previous);
        if(!value)throw std::runtime_error("The new Chord Level cannot preserve a Pattern note at its current pitch");
        replacements.emplace_back(i,*value);
    }
    if(!replacements.empty()){
        unshareStylePart(root,0,reference);
        ref=inspectStyle(root).patterns.at(0).parts.at(reference);
        auto& edited=nth(root,"part",ref.part);
        auto& records=required(edited,"note").data;
        const auto stride=noteStride(records);
        for(const auto& [i,value]:replacements)put16(records,4+i*stride+14,value);
        refreshAutomaticStylePartInversion(root,ref.part,&harmony,level);
    }
    ref.subChordLevel=level;
    changeStylePartRef(root,0,reference,ref);
}
void setStylePartInversion(Chunk& root,std::size_t index,StyleInversionSettings value,
    const music::HarmonyTimeline* harmony,unsigned level) {
    auto& part=nth(root,"part",index);
    auto& header=required(part,"prth").data;
    const auto previous=readPartInversion(part,header);
    if(value.automatic)value.range=automaticPartInversion(root,part,header,harmony,level);
    if(value.range.high>127||int(value.range.high)-value.range.low<12)
        throw std::runtime_error("Inversion boundaries must span at least one octave");
    if(value.range!=previous.range)writePartInversionRange(header,value.range);
    if(value.automatic==previous.automatic)return;
    auto* design=part.find("pptd");
    if(!design){
        part.children.push_back(leaf("pptd",Bytes(152)));
        design=&part.children.back();
    }
    if(design->data.size()<=automaticInversionOffset)design->data.resize(152);
    design->data[automaticInversionOffset]=static_cast<std::uint8_t>(value.automatic);
}
void refreshAutomaticStylePartInversion(Chunk& root,std::size_t index,
    const music::HarmonyTimeline* harmony,unsigned level) {
    auto& part=nth(root,"part",index);
    auto& header=required(part,"prth").data;
    const auto inversion=readPartInversion(part,header);
    if(!inversion.automatic)return;
    const auto range=automaticPartInversion(root,part,header,harmony,level);
    if(range!=inversion.range)writePartInversionRange(header,range);
}
void changeStylePart(Chunk& root,std::size_t index,StylePartSettings value) {
    validateName(value.name);(void)stylePatternLength(value.meter,value.measures);
    auto& part=nth(root,"part",index);auto& header=required(part,"prth").data;
    setStylePartPlayMode(root,index,value.playMode);
    writeMeter(header,value.meter);put16(header,148,static_cast<std::uint16_t>(value.measures));
    if(documentName(part)!=value.name)setDocumentName(part,value.name);
}
void setEmbeddedPatternPartLength(Chunk& root,std::size_t index,unsigned measures,PatternExtraBars bars){
    if(!isPatternTrack(root))throw std::runtime_error("Expected Pattern Track");
    if(!measures||measures>UINT16_MAX||bars.extension>maxSequenceExtensionBars)
        throw std::runtime_error("Invalid Pattern Part length or extension");
    auto& part=nth(root,"part",index);
    auto& header=required(part,"prth").data;
    put16(header,148,static_cast<std::uint16_t>(measures));
    auto design=std::ranges::find_if(part.children,patternBarsChunk);
    if(design==part.children.end()){
        part.children.push_back(leaf("pbar",Bytes(24)));
        design=std::prev(part.children.end());
        putGuid(design->data,0,patternBarsDesign);
    }
    put32(design->data,16,bars.extension);
    put32(design->data,20,bars.pickup?1:0);
}
void resizeEmbeddedPatternWithSegment(Chunk& root,music::Tick oldLength,music::Tick newLength){
    const auto style=inspectStyle(root);
    const auto& pattern=style.patterns.at(0);
    const auto bar=stylePatternLength(pattern.settings.meter,1);
    if(oldLength!=bar*pattern.settings.measures||newLength==oldLength||
       newLength%bar||newLength/bar>UINT16_MAX||newLength<bar)return;
    auto settings=pattern.settings;
    settings.measures=static_cast<unsigned>(newLength/bar);
    changeStylePattern(root,0,pattern.name,settings);
    for(std::size_t i=0;i<style.parts.size();++i){
        const auto& part=style.parts[i];
        const auto partBar=stylePatternLength(part.meter,1);
        if(oldLength!=partBar*part.measures||newLength%partBar||newLength/partBar>UINT16_MAX)continue;
        const auto measures=static_cast<std::uint16_t>(newLength/partBar);
        if(part.extraBars==PatternExtraBars{})put16(required(nth(root,"part",i),"prth").data,148,measures);
        else setEmbeddedPatternPartLength(root,i,measures,part.extraBars);
    }
}
void stripEmbeddedPatternDesign(Chunk& root){
    auto* pattern=root.find("LIST","pttn");
    if(!pattern)return;
    std::erase_if(pattern->children,[](auto& child){
        if(child.id!="LIST")return false;
        if(child.type=="ppnd")return true;
        if(child.type=="part")std::erase_if(child.children,[](const auto& field){
            return field.id=="pptd"||patternBarsChunk(field);
        });
        if(child.type=="pref")std::erase_if(child.children,[](const auto& field){
            return field.id=="LIST"&&field.type=="pprl";
        });
        return false;
    });
}
static Chunk& partReferenceAt(Chunk& root,std::size_t pattern,std::size_t index) {
    for(auto& ref:nth(root,"pttn",pattern).children)
        if(ref.id=="LIST"&&ref.type=="pref"&&index--==0)return ref;
    throw std::runtime_error("Stale Style Part reference");
}
void renameEmbeddedPatternPartRef(Chunk& root,std::size_t reference,const std::string& name) {
    if(!isPatternTrack(root))throw std::runtime_error("Expected Pattern Track");
    validateName(name);
    setDocumentName(partReferenceAt(root,0,reference),name);
}
void changeStylePartRef(Chunk& root,std::size_t pattern,std::size_t index,const StylePartRef& value) {
    const auto view=inspectStyle(root);const auto& previous=view.patterns.at(pattern).parts.at(index);
    const auto& part=view.parts.at(value.part);
    if(value.pchannel&&value.pchannel!=previous.pchannel&&*value.pchannel>=0xfffffffcu)
        throw std::runtime_error("Invalid Style PChannel");
    auto& header=required(partReferenceAt(root,pattern,index),"prfc").data;
    if(header.size()<22&&value.variationMode!=previous.variationMode)header.resize(22);
    if(value.pchannel&&header.size()<28)header.resize(28);
    putGuid(header,0,part.identity);put16(header,16,value.logicalPart);
    header[18]=value.variationLock;header[19]=value.subChordLevel;
    if(header.size()>=22)header[21]=value.variationMode;
    if(header.size()>=28&&value.pchannel)put32(header,24,*value.pchannel);
}
void setStylePartNoteColour(Chunk& root,std::size_t pattern,std::size_t index,StyleNoteColour target,std::uint32_t rgb,
    std::size_t displayIndex) {
    if(rgb>rgbMask)throw std::runtime_error("Invalid Style note colour");
    auto& ref=partReferenceAt(root,pattern,index);
    Chunk* roll=nullptr;
    std::size_t count=0;
    for(auto& child:ref.children)if(child.id=="LIST"&&child.type=="pprl"&&count++==displayIndex){
        roll=&child;
        break;
    }
    if(!roll&&displayIndex!=0)throw std::out_of_range("Pattern display");
    auto* display=roll?roll->find("pprc"):nullptr;
    const auto colours=display?readDisplayColours(display->data):StyleNoteColours{};
    const bool selected=target==StyleNoteColour::selected;
    if(rgb==(selected?colours.selected:colours.unselected))return;
    if(!roll){
        ref.children.push_back(container("LIST","pprl",{}));
        roll=&ref.children.back();
    }
    if(!display){
        roll->children.insert(roll->children.begin(),leaf("pprc",defaultPianoRollDesign()));
        display=&roll->children.front();
    }
    auto& data=display->data;
    if(data.size()<selectedNoteColourOffset+4){
        const auto defaults=defaultPianoRollDesign();
        const auto previousSize=data.size();
        data.insert(data.end(),defaults.begin()+static_cast<std::ptrdiff_t>(data.size()),defaults.end());
        if(previousSize<unselectedNoteColourOffset+4)
            put32(data,unselectedNoteColourOffset,swapRedBlue(colours.unselected));
        put32(data,selectedNoteColourOffset,swapRedBlue(colours.selected));
    }
    const auto offset=selected?selectedNoteColourOffset:unselectedNoteColourOffset;
    put32(data,offset,(read32(data,offset)&~rgbMask)|swapRedBlue(rgb));
}
void changeStyleMotifSettings(Chunk& root,std::size_t index,StyleMotifSettings value) {
    const auto view=inspectStyle(root);const auto& pattern=view.patterns.at(index);
    if(!pattern.isMotif())throw std::runtime_error("Select a Motif");
    validateMotif(value,stylePatternLength(pattern.settings.meter,pattern.settings.measures));
    auto& target=nth(root,"pttn",index);auto* settings=optional(target,"mtfs");
    if(!settings){target.children.push_back(leaf("mtfs",Bytes(20)));settings=&target.children.back();}
    if(settings->data.size()<20)throw std::runtime_error("Truncated Motif settings");
    auto& data=settings->data;
    put32(data,0,value.repeats);put32(data,4,static_cast<std::uint32_t>(value.start));
    put32(data,8,static_cast<std::uint32_t>(value.loopStart));put32(data,12,static_cast<std::uint32_t>(value.loopEnd));put32(data,16,value.resolution);
}
void setStyleVariationReset(Chunk& root,std::size_t index,bool reset) {
    auto& header=required(nth(root,"pttn",index),"ptnh").data;
    (void)readPattern(header);
    if(header.size()<16){
        if(reset)return;
        const bool missingRange=header.size()<12;
        header.resize(16);
        if(missingRange)header[11]=100;
    }
    const auto flags=read32(header,12);
    put32(header,12,reset?flags&~persistPatternControl:flags|persistPatternControl);
}
std::uint32_t motifPlaybackResolution(std::uint32_t motifFlags,std::uint32_t hostFlags) {
    if(!(motifFlags&triggerDefault))return motifFlags;
    constexpr auto boundary=segmentBoundaryMask|triggerAlign|validStartMask;
    return (motifFlags&~(boundary|triggerDefault))|(hostFlags&(boundary|triggerMarker));
}
void setStylePartVariation(Chunk& root,std::size_t part,std::size_t variation,std::uint32_t choices) {
    if(variation>=32)throw std::runtime_error("Variation must be 1 to 32");
    auto& data=required(nth(root,"part",part),"prth").data;
    if(data.size()<150)throw std::runtime_error("Truncated Style Part header");
    put32(data,4+variation*4,choices);
}
void setEmbeddedPatternVariationChoices(Chunk& root,std::size_t index,std::uint32_t rows,
    const std::array<std::uint32_t,32>& words) {
    if(!isPatternTrack(root))throw std::runtime_error("Expected Pattern Track");
    auto& part=nth(root,"part",index);
    auto& header=required(part,"prth").data;
    if(header.size()<150)throw std::runtime_error("Truncated Style Part header");
    std::uint32_t before=0,after=0;
    for(std::size_t row=0;row<words.size();++row){
        const auto bit=std::uint32_t{1}<<row;
        const auto offset=4+row*4;
        const auto previous=read32(header,offset);
        const auto word=rows&bit?words[row]:previous;
        if(!(previous&~variationChoiceMode))before|=bit;
        if(!(word&~variationChoiceMode))after|=bit;
        if(word!=previous)put32(header,offset,word);
    }
    const auto replaced=rows&(before|after);
    if(!replaced)return;
    auto* design=part.find("pptd");
    if(!design){
        if(before==after)return;
        part.children.push_back(leaf("pptd",Bytes(152)));
        design=&part.children.back();
    }
    constexpr auto minimumDesignSize=savedVariationChoicesOffset+32*4;
    if(design->data.size()<minimumDesignSize)design->data.resize(152);
    put32(design->data,0,after);
    // Editing criteria or pasting a row replaces any saved pre-disable word.
    for(std::size_t row=0;row<words.size();++row){
        const auto bit=std::uint32_t{1}<<row;
        if(replaced&bit)put32(design->data,savedVariationChoicesOffset+row*4,after&bit?words[row]:0);
    }
}
void setEmbeddedPatternVariationsEnabled(Chunk& root,std::size_t index,std::uint32_t variations,bool enabled) {
    if(!isPatternTrack(root))throw std::runtime_error("Expected Pattern Track");
    const auto style=inspectStyle(root);
    const auto& current=style.parts.at(index);
    auto disabled=enabled?current.disabledVariations&~variations:current.disabledVariations|variations;
    if(!enabled&&disabled==UINT32_MAX){
        const auto activeEnabled=variations&~current.disabledVariations;
        if(activeEnabled)disabled&=~(std::uint32_t{1}<<std::countr_zero(activeEnabled));
    }
    const auto changed=disabled^current.disabledVariations;
    if(!changed)return;
    auto& part=nth(root,"part",index);
    auto* design=part.find("pptd");
    if(!design){
        part.children.push_back(leaf("pptd",Bytes(152)));
        design=&part.children.back();
    }
    constexpr auto minimumDesignSize=savedVariationChoicesOffset+32*4;
    if(design->data.size()<minimumDesignSize)design->data.resize(152);
    put32(design->data,0,disabled);
    for(std::size_t i=0;i<32;++i){
        const auto bit=std::uint32_t{1}<<i;
        if(!(changed&bit))continue;
        const auto offset=savedVariationChoicesOffset+i*4;
        const auto word=current.variationChoices[i];
        if(disabled&bit){
            put32(design->data,offset,word);
            setStylePartVariation(root,index,i,word&variationChoiceMode);
        }else{
            auto restored=read32(design->data,offset);
            if(!(restored&~variationChoiceMode)){
                const auto mode=word&variationChoiceMode;
                restored=mode|(mode?0x5fffffffu:0x7fffu);
            }
            setStylePartVariation(root,index,i,restored);
            put32(design->data,offset,0);
        }
    }
}
void changeStyleNote(Chunk& root,std::size_t part,std::size_t index,const StyleNote& value) {
    auto& data=required(nth(root,"part",part),"note").data;const auto stride=noteStride(data);
    if(index>=(data.size()-4)/stride)throw std::runtime_error("Stale Style note selection");
    writeNote(data,4+index*stride,value);
}
std::size_t insertStyleNote(Chunk& root,std::size_t part,const StyleNote& value,std::optional<std::size_t> clone) {
    auto& target=nth(root,"part",part);
    auto* notes=optional(target,"note");
    const auto stride=notes?noteStride(notes->data):24;
    const auto count=notes?(notes->data.size()-4)/stride:0;
    if(clone&&*clone>=count)throw std::runtime_error("Stale Style note selection");
    if(stride>maxRiffBytes-4||(notes&&notes->data.size()>maxRiffBytes-stride))throw std::runtime_error("Style note capacity exceeded");
    Bytes record(stride);
    if(clone)std::copy_n(notes->data.begin()+static_cast<std::ptrdiff_t>(4+*clone*stride),stride,record.begin());
    writeNote(record,0,value);
    if(!notes){Bytes header(4);put32(header,0,24);target.children.push_back(leaf("note",header));notes=&target.children.back();}
    const auto position=clone?*clone+1:count;
    notes->data.insert(notes->data.begin()+static_cast<std::ptrdiff_t>(4+position*stride),record.begin(),record.end());
    return position;
}
void deleteStyleNote(Chunk& root,std::size_t part,std::size_t index) {
    auto& data=required(nth(root,"part",part),"note").data;const auto stride=noteStride(data);
    if(index>=(data.size()-4)/stride)throw std::runtime_error("Stale Style note selection");
    const auto begin=data.begin()+static_cast<std::ptrdiff_t>(4+index*stride);data.erase(begin,begin+stride);
}
std::size_t insertStyleCurve(Chunk& root,std::size_t part,const StyleCurve& value) {
    auto& target=nth(root,"part",part);
    const auto meter=readMeter(required(target,"prth").data);
    Chunk* last=nullptr;
    std::size_t count=0;
    for(auto& chunk:target.children)if(const auto stride=curveStride(chunk)){
        count+=(chunk.data.size()-4)/stride;
        last=&chunk;
    }
    const auto storedStride=last?curveStride(*last):0;
    const bool append=storedStride>=32&&storedStride<=maxRiffBytes-4;
    const auto stride=append?curveStride(*last):std::size_t{32};
    if(append&&last->data.size()>maxRiffBytes-stride)throw std::runtime_error("Style curve capacity exceeded");
    Bytes bytes(stride);
    const auto bias=value.curve.controller.type==3?partPitchBendBias(target).value_or(pitchBendCentre):0;
    writeStyleCurve(bytes,0,stride,meter,value,bias);
    if(append)last->data.insert(last->data.end(),bytes.begin(),bytes.end());
    else{
        Bytes data(4);
        put32(data,0,32);
        data.insert(data.end(),bytes.begin(),bytes.end());
        target.children.push_back(leaf("crve",std::move(data)));
    }
    retainPitchBendEncoding(target,bias);
    return count;
}
void changeStyleCurve(Chunk& root,std::size_t part,std::size_t index,const StyleCurve& value) {
    auto& target=nth(root,"part",part);
    for(auto& chunk:target.children)if(const auto stride=curveStride(chunk)){
        const auto count=(chunk.data.size()-4)/stride;
        if(index<count){
            const auto at=4+index*stride;
            const bool wasBend=chunk.data[at+24]==3;
            const bool isBend=value.curve.controller.type==3;
            const auto partBias=(wasBend||isBend)?partPitchBendBias(target).value_or(pitchBendCentre):0;
            const auto bias=isBend?(wasBend?curvePitchBendBias(chunk.data,at,partBias):partBias):0;
            writeStyleCurve(chunk.data,at,stride,readMeter(required(target,"prth").data),value,bias);
            retainPitchBendEncoding(target,partBias);
            return;
        }
        index-=count;
    }
    throw std::runtime_error("Stale Style curve selection");
}
void setStyleSwitchPoint(Chunk& root,std::size_t index,const StyleSwitchPoint& point) {
    if((point.enterChord&~point.enter)||(point.exitChord&~point.exit))
        throw std::runtime_error("A chord trigger needs an Enter or Exit switch point");
    auto& part=nth(root,"part",index);
    const auto points=readSwitchPoints(part);
    const auto found=std::ranges::find(points,point.grid,&StyleSwitchPoint::grid);
    if(found==points.end()?!point.variations():*found==point)return;

    Chunk* destination=nullptr;
    for(auto& chunk:part.children)if(const auto stride=markerStride(chunk)){
        // Preserve opaque flags and records at other grid positions, including their full stride.
        Bytes remaining(chunk.data.begin(),chunk.data.begin()+4);
        for(std::size_t at=4;at<chunk.data.size();at+=stride){
            if(readSigned32(chunk.data,at)==point.grid&&supportedMarkerFlags(read16(chunk.data,at+8)))continue;
            remaining.insert(remaining.end(),chunk.data.begin()+static_cast<std::ptrdiff_t>(at),
                chunk.data.begin()+static_cast<std::ptrdiff_t>(at+stride));
        }
        chunk.data.swap(remaining);
        if(stride==markerRecordSize)destination=&chunk;
    }
    if(point.variations()){
        if(!destination){
            Bytes header(4);put32(header,0,markerRecordSize);
            const auto design=std::ranges::find(part.children,"pptd",&Chunk::id);
            destination=&*part.children.insert(design,leaf("mrkr",std::move(header)));
        }
        auto& data=destination->data;
        std::size_t at=4;
        while(at<data.size()&&readSigned32(data,at)<=point.grid)at+=markerRecordSize;
        const auto insert=[&](std::uint32_t mask,std::uint16_t flags){
            if(!mask)return;
            if(data.size()>maxRiffBytes-markerRecordSize)throw std::runtime_error("Style marker capacity exceeded");
            data.insert(data.begin()+static_cast<std::ptrdiff_t>(at),markerRecordSize,0);
            put32(data,at,static_cast<std::uint32_t>(point.grid));put32(data,at+4,mask);put16(data,at+8,flags);
            at+=markerRecordSize;
        };
        insert(point.enter&~point.enterChord,markerEnter);
        insert(point.enterChord,markerEnter|markerChordChange);
        insert(point.exit&~point.exitChord,markerExit);
        insert(point.exitChord,markerExit|markerChordChange);
    }
    const auto hasMarkers=std::ranges::any_of(part.children,[](const auto& chunk){
        return markerStride(chunk)&&chunk.data.size()>4;
    });
    auto& header=required(part,"prth").data;
    if(hasMarkers&&header.size()<partFlagsOffset+4){
        if(header.size()<=150){header.resize(151);header[150]=stylePlayFromPart;}
        header.resize(partFlagsOffset+4);
    }
    if(header.size()>=partFlagsOffset+4){
        const auto flags=read32(header,partFlagsOffset);
        put32(header,partFlagsOffset,hasMarkers?flags|partUsesMarkers:flags&~partUsesMarkers);
    }
}
std::vector<StyleBand> inspectStyleBands(const Chunk& root) {
    if(kind(root)!=Kind::style)throw std::runtime_error("Expected Style owner");
    std::vector<StyleBand> result;std::size_t band=0,pattern=0;
    for(const auto& child:root.children){
        if(kind(child)==Kind::band)result.push_back({BandAddress::styleBand(band++),documentName(child)});
        if(child.id=="LIST"&&child.type=="pttn"){
            if(const auto* owned=optional(child,"RIFF","DMBD"))result.push_back({BandAddress::motifBand(pattern),documentName(*owned)});
            ++pattern;
        }
    }
    return result;
}
BandAddress addStyleBand(Chunk& root,const std::string& name,bool defaults) {
    validateName(name);(void)inspectStyle(root);
    const auto index=static_cast<std::size_t>(std::count_if(root.children.begin(),root.children.end(),[](const auto& c){return kind(c)==Kind::band;}));
    root.children.push_back(newBand(name,defaults));return BandAddress::styleBand(index);
}
void setDefaultStyleBand(Chunk& root,BandAddress at) {
    if(at.scope!=BandScope::style)throw std::runtime_error("Select a Style-owned Band");
    (void)bandAt(root,at);
    std::vector<Chunk*> bands;
    for(auto& child:root.children)if(kind(child)==Kind::band)bands.push_back(&child);
    for(std::size_t i=at.event;i>0;--i)std::swap(*bands[i],*bands[i-1]);
}
BandAddress setStyleMotifBand(Chunk& root,std::size_t index,const Chunk& band) {
    (void)inspectBand(band);
    const auto view=inspectStyle(root);
    if(!view.patterns.at(index).isMotif())throw std::runtime_error("Select a Motif to own the Band");
    auto copy=band;renewBandIdentity(copy);
    auto& pattern=nth(root,"pttn",index);
    if(auto* owned=optional(pattern,"RIFF","DMBD"))*owned=std::move(copy);
    else pattern.children.push_back(std::move(copy));
    return BandAddress::motifBand(index);
}
void deleteStyleBand(Chunk& root,BandAddress address) {
    (void)bandAt(root,address);
    if(address.scope==BandScope::style){
        std::size_t index=0;
        std::erase_if(root.children,[&](const auto& c){return kind(c)==Kind::band&&index++==address.event;});
    }else if(address.scope==BandScope::motif){
        auto& pattern=nth(root,"pttn",address.track);
        std::erase_if(pattern.children,[](const auto& c){return kind(c)==Kind::band;});
    }else throw std::runtime_error("Expected a Style-owned Band");
}
}
