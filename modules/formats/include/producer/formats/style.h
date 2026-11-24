#pragma once

#include <producer/formats/directmusic.h>
#include <functional>

namespace producer::formats::directmusic {
inline constexpr std::uint16_t styleMotif=0x10;
inline constexpr std::uint32_t patternTrackClass=0xd2ac2897;
inline constexpr std::uint8_t stylePlayFixed=0,stylePlayScale=6,stylePlayChordScale=14,stylePlayFromPart=16;

struct StyleMeter {
    unsigned beats=4,denominator=4,grids=4;
    bool operator==(const StyleMeter&) const=default;
};
struct StyleSettings {StyleMeter meter;double tempo=120;};
struct StylePatternSettings {
    StyleMeter meter;
    unsigned measures=1,grooveLow=0,grooveHigh=100;
    std::uint16_t embellishment=0;
};
struct StyleMotifSettings {
    std::uint32_t repeats=0;
    music::Tick start=0,loopStart=0,loopEnd=0;
    std::uint32_t resolution=1;
};
struct StyleNoteColours {
    std::uint32_t unselected=0x0a0aff;
    std::uint32_t selected=0xff0000;
};
enum class StyleNoteColour { unselected, selected };
struct StylePartDisplay {
    std::uint32_t variations=UINT32_MAX;
    StyleNoteColours noteColours;
    bool expanded=false;
    bool controllerLanesExpanded=false;
    std::vector<music::Controller> controllerLanes={};
};
struct StylePartRef {
    std::size_t part;
    std::uint16_t logicalPart;
    std::optional<std::uint32_t> pchannel;
    std::uint8_t variationLock,subChordLevel,variationMode;
    std::optional<std::string> name={};
    StyleNoteColours noteColours={};
    std::vector<StylePartDisplay> displays={};
    bool editLinked=false;
};
struct StylePattern {
    std::string name;
    StylePatternSettings settings;
    std::vector<StylePartRef> parts;
    std::optional<StyleMotifSettings> motif;
    bool hasBand=false;
    std::optional<std::pair<unsigned,unsigned>> destinationGroove;
    bool resetVariationOnPlay=true;
    bool isMotif() const noexcept{return (settings.embellishment&styleMotif)!=0;}
};
struct StyleNote {
    std::int32_t grid=0,duration=384;
    std::uint32_t variations=1;
    std::int16_t offset=0;
    std::uint16_t musicValue=60;
    std::uint8_t velocity=96,playMode=stylePlayFromPart;
    std::uint8_t inversionGroup=0;
};
struct StyleInversionSettings {
    music::InversionRange range;
    bool automatic=false;
    bool operator==(const StyleInversionSettings&) const=default;
};
struct StyleCurve {
    music::Curve curve;
    std::uint32_t variations=1;
};
struct StyleSwitchPoint {
    std::int32_t grid=0;
    std::uint32_t enter=0,exit=0,enterChord=0,exitChord=0;
    std::uint32_t variations() const noexcept {return enter|exit;}
    bool operator==(const StyleSwitchPoint&) const=default;
};
struct PatternExtraBars {
    unsigned extension=0;
    bool pickup=false;
    bool operator==(const PatternExtraBars&) const=default;
};
struct StylePart {
    Guid identity;
    std::string name;
    StyleMeter meter;
    unsigned measures;
    std::array<std::uint32_t,32> variationChoices;
    std::uint8_t playMode;
    std::vector<StyleNote> notes;
    bool hasCurves=false;
    StyleInversionSettings inversion={};
    std::uint32_t disabledVariations=0;
    std::vector<music::Controller> controllers={};
    std::vector<StyleCurve> curves={};
    std::vector<StyleSwitchPoint> switchPoints={};
    PatternExtraBars extraBars={};
};
struct StylePartSettings {std::string name;StyleMeter meter;unsigned measures=1;std::uint8_t playMode=stylePlayFixed;};
struct StyleBand {BandAddress address;std::string name;};
struct StyleView {
    StyleSettings settings;
    std::vector<StylePattern> patterns;
    std::vector<StylePart> parts;
};

Chunk newStyle(const std::string& name);
Chunk newAuthoringStyle(const std::string& name);
Chunk newPatternTrack(StyleSettings);
const Chunk& patternTrackAt(const Chunk& segment,std::size_t track);
Chunk& patternTrackAt(Chunk& segment,std::size_t track);
void deletePatternTrack(Chunk& segment,std::size_t track);
StyleView inspectStyle(const Chunk&);
void changeStyleTiming(Chunk&,StyleSettings);
void changeStyleSettings(Chunk&,const std::string& name,StyleSettings);
const Chunk& stylePatternAt(const Chunk&,std::size_t pattern);
music::Tick stylePatternLength(StyleMeter,unsigned measures);
music::Tick styleGridTime(StyleMeter,std::int32_t grid);
std::optional<std::uint8_t> styleNotePitch(const StylePart&,const StyleNote&,unsigned level,const music::HarmonyTimeline&);
const music::HarmonyTimeline& stylePatternCompositionHarmony();
std::int32_t nearestStyleGrid(StyleMeter,music::Tick);

std::size_t addStylePattern(Chunk&,const std::string& name,std::uint32_t pchannel,bool motif=false);
std::size_t duplicateStylePattern(Chunk&,std::size_t pattern,const std::string& name);
Chunk copyStyleMotif(const Chunk&,std::size_t pattern);
std::size_t pasteStyleMotif(Chunk&,const Chunk& source,const std::string& name);
void changeStylePattern(Chunk&,std::size_t pattern,const std::string& name,StylePatternSettings);
void deleteStylePattern(Chunk&,std::size_t pattern);
bool unshareStylePart(Chunk&,std::size_t pattern,std::size_t partRef);
std::size_t addEmbeddedPatternPart(Chunk&,std::uint32_t pchannel);
std::size_t linkEmbeddedPatternPart(Chunk&,std::size_t sourceRef,std::uint32_t pchannel);
void unlinkEmbeddedPatternPart(Chunk&,std::size_t partRef);
void editEmbeddedPatternPart(Chunk&,std::size_t partRef,const std::function<void(Chunk&,std::size_t)>&);
void setEmbeddedPatternPartLength(Chunk&,std::size_t part,unsigned measures,PatternExtraBars);
void resizeEmbeddedPatternWithSegment(Chunk&,music::Tick oldLength,music::Tick newLength);
void stripEmbeddedPatternDesign(Chunk&);
void addEmbeddedPatternDisplay(Chunk&,std::size_t partRef,std::uint32_t existingVariations);
void deleteEmbeddedPatternDisplay(Chunk&,std::size_t partRef,std::size_t display);
void setEmbeddedPatternDisplayVariations(Chunk&,std::size_t partRef,std::uint32_t mask,
                                         std::optional<std::size_t> display={});
void setEmbeddedPatternDisplayExpanded(Chunk&,std::size_t partRef,std::size_t display,bool expanded);
void setEmbeddedPatternControllerLanesExpanded(Chunk&,std::size_t partRef,std::size_t display,bool expanded);
std::size_t insertStyleCurve(Chunk&,std::size_t part,const StyleCurve&);
void changeStyleCurve(Chunk&,std::size_t part,std::size_t index,const StyleCurve&);
void setStyleSwitchPoint(Chunk&,std::size_t part,const StyleSwitchPoint&);
void setEmbeddedPatternVariationsEnabled(Chunk&,std::size_t part,std::uint32_t variations,bool enabled);
void setEmbeddedPatternVariationChoices(Chunk&,std::size_t part,std::uint32_t rows,
    const std::array<std::uint32_t,32>& words);
void deleteEmbeddedPatternPart(Chunk&,std::size_t partRef);
void renameEmbeddedPatternPartRef(Chunk&,std::size_t reference,const std::string& name);
void changeStylePart(Chunk&,std::size_t part,StylePartSettings);
void setStylePartPlayMode(Chunk&,std::size_t part,std::uint8_t mode);
void changeEmbeddedPatternPartPlayMode(Chunk&,std::size_t reference,std::uint8_t mode,
    const music::HarmonyTimeline&);
void changeEmbeddedPatternPartChordLevel(Chunk&,std::size_t reference,std::uint8_t level,
    const music::HarmonyTimeline&);
void setStylePartInversion(Chunk&,std::size_t part,StyleInversionSettings,
    const music::HarmonyTimeline* harmony=nullptr,unsigned level=0);
void refreshAutomaticStylePartInversion(Chunk&,std::size_t part,
    const music::HarmonyTimeline* harmony=nullptr,unsigned level=0);
void changeStylePartRef(Chunk&,std::size_t pattern,std::size_t reference,const StylePartRef&);
void setStylePartNoteColour(Chunk&,std::size_t pattern,std::size_t reference,StyleNoteColour,std::uint32_t rgb,
    std::size_t display=0);
void changeStyleMotifSettings(Chunk&,std::size_t pattern,StyleMotifSettings);
void setStyleVariationReset(Chunk&,std::size_t pattern,bool reset);
std::uint32_t motifPlaybackResolution(std::uint32_t motifFlags,std::uint32_t hostFlags);
void setStylePartVariation(Chunk&,std::size_t part,std::size_t variation,std::uint32_t choices);
void changeStyleNote(Chunk&,std::size_t part,std::size_t note,const StyleNote&);
std::size_t insertStyleNote(Chunk&,std::size_t part,const StyleNote&,std::optional<std::size_t> clone={});
void deleteStyleNote(Chunk&,std::size_t part,std::size_t note);

std::vector<StyleBand> inspectStyleBands(const Chunk&);
BandAddress addStyleBand(Chunk&,const std::string& name,bool defaultChannels=false);
void setDefaultStyleBand(Chunk&,BandAddress);
BandAddress setStyleMotifBand(Chunk&,std::size_t pattern,const Chunk& band);
void deleteStyleBand(Chunk&,BandAddress);
}
