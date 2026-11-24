#pragma once

#include <producer/formats/directmusic.h>
#include <producer/music/variation.h>

namespace producer::formats::directmusic {
inline constexpr std::uint32_t styleTrackClass=0xd2ac288d,chordMapTrackClass=0xd2ac2896;
struct StylePlayerSource {
    std::optional<Guid> identity;
    std::string filename,name;
    bool operator==(const StylePlayerSource&) const=default;
    bool assigned() const noexcept{return identity.has_value()||!filename.empty();}
};
struct TimedStyleReference {
    std::size_t track,index;
    music::Tick time;
    std::uint32_t groups;
    Kind kind;
    StylePlayerSource source;
    std::optional<Guid> segmentBand;
};
struct StyleSeed {
    bool enabled=false;
    std::uint32_t value=1;
    bool native=false;
};
enum class StyleShape : std::uint8_t {falling,level,loopable,loud,quiet,peaking,random,rising,song};
struct StylePlayerSettings {
    std::uint32_t seed=0;
    std::uint16_t measures=4;
    StyleShape shape=StyleShape::rising;
    std::uint8_t activity=1,variation=0;
    bool intro=false,ending=false;
    std::optional<std::size_t> band,motif;
    std::uint16_t motifMeasure=2;
    bool operator==(const StylePlayerSettings&) const=default;
};
inline constexpr std::uint32_t stylePlayerRuleVersion=1;
struct StylePlayerRecipe {
    std::uint32_t rule=stylePlayerRuleVersion;
    StylePlayerSettings settings;
    StylePlayerSource style;
    std::optional<StylePlayerSource> chordMap,segment;
    std::vector<music::VariationSnapshot> variations={};
};

void validateStylePlayerSettings(const StylePlayerSettings&);
std::optional<StylePlayerRecipe> stylePlayerRecipe(const Chunk&);
void setStylePlayerRecipe(Chunk&,const StylePlayerRecipe&);
StylePlayerSource stylePlayerSource(const Chunk&,std::string filename={});
std::vector<TimedStyleReference> inspectStyleReferences(const Chunk& segment,std::optional<Kind> kind={});
void addStyleReference(Chunk& segment,Kind,const StylePlayerSource&,music::Tick time=0,std::uint32_t groups=1);
std::size_t insertStyleReference(Chunk& segment,std::size_t track,music::Tick time);
std::size_t setStyleReference(Chunk& segment,std::size_t track,const StylePlayerSource&,music::Tick time,std::optional<std::size_t> index={});
std::size_t assignStyleReference(Chunk& segment,std::size_t track,const StylePlayerSource&,music::Tick time,
    std::optional<std::size_t> index,double tempo,std::optional<Chunk> band);
StyleSeed styleTrackSeed(const Chunk&,std::size_t track);
void setStyleTrackSeed(Chunk&,std::size_t track,StyleSeed);
void moveStyleReference(Chunk& segment,std::size_t track,std::size_t index,music::Tick time);
void exchangeStyleReferences(Chunk&,std::size_t track,std::size_t first,std::size_t second);
std::size_t copyStyleReference(Chunk& segment,std::size_t track,std::size_t index,music::Tick time);
void deleteStyleReference(Chunk& segment,std::size_t track,std::size_t index);
std::size_t insertChordMapReference(Chunk& segment,std::size_t track);
void setChordMapReference(Chunk& segment,std::size_t track,std::size_t index,const StylePlayerSource&);
void deleteChordMapReference(Chunk& segment,std::size_t track,std::size_t index);
}
