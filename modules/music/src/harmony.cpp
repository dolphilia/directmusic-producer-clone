#include <producer/music/harmony.h>
#include <producer/music/harmony_variation.h>
#include <producer/music/music_value.h>
#include <algorithm>
#include <bit>

namespace producer::music {
namespace {
ProducerMusicValueHarmony musicValueHarmony(std::uint8_t mode,unsigned level,
    const ChordKey& key,const Harmony& harmony) {
    ProducerMusicValueHarmony context{};
    context.key_scale=key.scale;
    context.key_root=key.root;
    context.silent=(harmony.flags&silentChord)!=0;
    if(mode<=1||context.silent)return context;
    if(const auto selected=subChordForLevel(harmony,level)) {
        const auto& sub=harmony.subChords[*selected];
        context.chord=sub.chord;
        context.scale=sub.scale;
        context.inversions=sub.inversions;
        context.chord_root=sub.root;
        context.scale_root=sub.scaleRoot;
        context.has_subchord=true;
    }
    return context;
}
}

const Harmony& HarmonyTimeline::at(Tick time) const {
    const auto next=std::upper_bound(changes.begin(),changes.end(),time,
        [](Tick tick,const auto& change){return tick<change.time;});
    static const Harmony fallback{0,{{0x91,majorScale,0,UINT32_MAX,0,0}}};
    return next==changes.begin()?fallback:std::prev(next)->harmony;
}
bool supportsMusicValueMode(std::uint8_t mode) noexcept {return producer_music_value_supports_mode(mode);}

std::optional<std::size_t> subChordForLevel(const Harmony& harmony,unsigned level) {
    if(level>=32)return {};
    std::optional<std::size_t> found;
    for(std::size_t i=0;i<harmony.subChords.size();++i) {
        if(!(harmony.subChords[i].levels&(std::uint32_t{1}<<level)))continue;
        if(found)return {};
        found=i;
    }
    return found;
}

std::uint32_t variationChordFlags(const ChordKey& key,const Harmony& harmony,unsigned level) noexcept {
    const auto layer=subChordForLevel(harmony,level);
    if(!layer)return 0;
    const auto& sub=harmony.subChords[*layer];
    return producer_chord_variation_flags(key.scale,key.root,sub.chord,sub.root);
}

std::optional<std::uint64_t> chordTones(const SubChord& sub) {
    if(sub.root>23||sub.chord>harmonyPatternMask)return {};
    return std::uint64_t{sub.chord}<<sub.root;
}

std::vector<ChordInversion> chordInversions(const SubChord& sub) {
    const auto original=chordTones(sub);
    if(!original||!*original)return {};
    std::vector<ChordInversion> result{{*original,0}};
    const bool oneOctave=sub.chord<0x1000;
    unsigned previousBass=0;
    bool previousUsesUpperPoint=false;
    for(auto cuts=sub.chord&(sub.chord-1);cuts;cuts&=cuts-1) {
        const auto bass=static_cast<unsigned>(std::countr_zero(cuts));
        std::uint64_t voiced=0;
        for(auto remaining=sub.chord;remaining;remaining&=remaining-1) {
            auto tone=static_cast<unsigned>(std::countr_zero(remaining));
            while(tone<bass||(voiced&(std::uint64_t{1}<<tone)))tone+=12;
            voiced|=std::uint64_t{1}<<tone;
        }
        const auto highPoint=std::uint32_t{1}<<bass;
        const auto lowPoint=std::uint32_t{1}<<previousBass;
        const auto intervalPoints=highPoint-lowPoint;
        auto enabled=intervalPoints;
        auto disabled=intervalPoints|highPoint;
        // A point shared with a neighboring candidate does not check both boxes.
        auto points=previousBass?intervalPoints&~lowPoint:intervalPoints;
        if(oneOctave){
            if(previousUsesUpperPoint){
                enabled&=~lowPoint;
                disabled&=~lowPoint;
            }
            // Adjacent tones have no interior point. Keep their upper point independent.
            previousUsesUpperPoint=!points;
            if(previousUsesUpperPoint)enabled=points=highPoint;
            points|=points<<12;
            enabled|=enabled<<12;
            disabled|=disabled<<12;
        }else{
            points=enabled=disabled=previousBass?disabled&~lowPoint:disabled;
        }
        const auto octave=std::bit_width(voiced)+sub.root>64?sub.root-12:sub.root;
        result.push_back({voiced<<octave,points,enabled,disabled});
        previousBass=bass;
    }
    return result;
}

std::optional<std::uint16_t> scalePitchClasses(ChordKey key) {
    if(key.root>23||key.scale>harmonyPatternMask)return {};
    std::uint16_t result=0;
    for(unsigned step=0;step<24;++step)
        if(key.scale&(std::uint32_t{1}<<step))result|=std::uint16_t{1}<<((step+key.root)%12);
    return result;
}

std::optional<SubChord> toggleChordTone(SubChord sub,unsigned note,bool fixedRoot) {
    const auto old=chordTones(sub);
    if(!old||note>=48)return {};
    const auto tones=*old^(std::uint64_t{1}<<note);
    if(!tones)return {};
    const auto lowest=static_cast<unsigned>(std::countr_zero(tones));
    const auto root=fixedRoot?sub.root:lowest;
    if(root>23||lowest<root||(tones>>root)>harmonyPatternMask)return {};
    sub.root=static_cast<std::uint8_t>(root);
    sub.chord=static_cast<std::uint32_t>(tones>>root);
    return sub;
}

std::optional<ChordKey> toggleScaleTone(ChordKey key,unsigned pitchClass) {
    if(pitchClass>=12||key.root>23||key.scale>harmonyPatternMask)return {};
    const auto interval=(pitchClass+12-key.root%12)%12;
    const auto lower=std::uint32_t{1}<<interval;
    const auto both=lower|(lower<<12);
    key.scale=key.scale&both?key.scale&~both:key.scale|lower;
    return key;
}

bool transposeHarmony(Harmony& harmony,int semitones,bool keepScaleRoot) {
    const auto valid=[semitones](unsigned root){
        const auto shifted=static_cast<std::int64_t>(root)+semitones;
        return root<=23&&shifted>=0&&shifted<=23;
    };
    if(harmony.subChords.empty()||!std::all_of(harmony.subChords.begin(),harmony.subChords.end(),
        [&](const auto& sub){return valid(sub.root)&&(keepScaleRoot||valid(sub.scaleRoot));}))return false;
    for(auto& sub:harmony.subChords) {
        sub.root=static_cast<std::uint8_t>(sub.root+semitones);
        if(!keepScaleRoot)sub.scaleRoot=static_cast<std::uint8_t>(sub.scaleRoot+semitones);
    }
    return true;
}

std::optional<std::uint8_t> musicValuePitch(std::uint16_t value,std::uint8_t mode,
    unsigned level,const ChordKey& key,const Harmony& harmony,InversionRange range,InversionPolicy policy) {
    const auto context=musicValueHarmony(mode,level,key,harmony);
    const ProducerMusicValueRange bounds{range.low,range.high,policy==InversionPolicy::chordPermissions};
    std::uint8_t pitch;
    if(!producer_music_value_to_pitch(value,mode,&context,bounds,&pitch))return {};
    return pitch;
}

std::optional<std::uint16_t> pitchMusicValue(std::uint8_t pitch,std::uint8_t mode,
    unsigned level,const ChordKey& key,const Harmony& harmony,std::optional<std::uint16_t> previous) {
    const auto context=musicValueHarmony(mode,level,key,harmony);
    std::uint16_t value;
    if(!producer_pitch_to_music_value(pitch,mode,&context,previous?&*previous:nullptr,&value))return {};
    return value;
}
}
