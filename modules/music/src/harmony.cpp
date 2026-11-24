#include <producer/music/harmony.h>
#include <algorithm>
#include <bit>
#include <cstdlib>
#include <limits>

namespace producer::music {
namespace {
int positiveModulo(int value,int modulus) {
    const auto residue=value%modulus;
    return residue<0?residue+modulus:residue;
}
std::optional<int> interval(std::uint32_t pattern,unsigned degree) {
    for(int step=0;step<24;++step) {
        if(!(pattern&(std::uint32_t{1}<<step)))continue;
        if(degree==0)return step;
        --degree;
    }
    return {};
}
std::optional<int> scalePitch(int pitch,unsigned degree,std::uint32_t pattern,int root) {
    if(degree==0)return pitch;
    pattern&=harmonyPatternMask;
    if(!pattern)return {};
    if(pattern<=0xfff)pattern|=pattern<<12;
    while(degree>0) {
        ++pitch;
        const auto step=positiveModulo(pitch-root,24);
        if(pattern&(std::uint32_t{1}<<step))--degree;
    }
    return pitch;
}
std::uint8_t foldOctave(int pitch,InversionRange range) {
    if(range.high>127||int(range.high)-range.low<12)range={};
    while(pitch<range.low)pitch+=12;
    while(pitch>range.high)pitch-=12;
    return static_cast<std::uint8_t>(pitch);
}
bool canInvert(int pitch,InversionRange range,const SubChord& sub) {
    const auto allowed=sub.inversions&harmonyPatternMask;
    if(!allowed)return false;
    auto cuts=sub.chord&(sub.chord-1);
    if(!cuts)return true;
    const bool down=pitch>range.high;
    const auto pitchClass=positiveModulo(pitch-sub.root,12);
    const auto upperRoot=int(range.high)-positiveModulo(int(range.high)-sub.root,12);
    const auto first=static_cast<int>(std::countr_zero(cuts));
    // The observed upper voicing keeps the first inversion's restriction in
    // higher octaves. Later tones can fold into range if any inversion is legal.
    if(down&&pitch>=upperRoot+12&&pitchClass>first)return true;
    unsigned previous=0;
    for(;cuts;cuts&=cuts-1){
        const auto next=static_cast<unsigned>(std::countr_zero(cuts));
        if((down?pitchClass<=static_cast<int>(next):pitchClass<static_cast<int>(next))||
           !(cuts&(cuts-1))){
            const auto end=std::uint32_t{1}<<next;
            const auto start=std::uint32_t{1}<<previous;
            const auto interior=previous?end-2*start:end-start;
            const auto points=interior?interior:end;
            return (allowed&(points|(points<<12)))!=0;
        }
        previous=next;
    }
    return true;
}
struct RelativePitch {
    int root,scaleRoot;
    std::uint32_t scale,chord;
};
std::optional<RelativePitch> relativePitch(std::uint8_t mode,unsigned level,
    const ChordKey& key,const Harmony& harmony) {
    if(harmony.flags&silentChord)return {};
    if(mode==1) {
        if(key.root>23)return {};
        return RelativePitch{key.root,key.root,key.scale,0};
    }
    const auto selected=subChordForLevel(harmony,level);
    if(!selected)return {};
    const auto& sub=harmony.subChords[*selected];
    const bool keyBased=(mode&1)!=0;
    const int root=keyBased?key.root:sub.root;
    const int scaleRoot=keyBased?key.root:sub.scaleRoot;
    if(root>23||(mode!=2&&scaleRoot>23))return {};
    return RelativePitch{root,scaleRoot,keyBased?key.scale:sub.scale,sub.chord};
}
bool packedMode(std::uint8_t mode) {return mode==5||mode==6||mode==9||mode==10||mode==13||mode==14;}
std::optional<int> packedPitch(std::uint16_t value,std::uint8_t mode,const RelativePitch& context) {
    const int octave=value>>12;
    int base=12*(octave>=14?octave-16:octave)+context.root;
    const unsigned chordDegree=(value>>8)&15,scaleDegree=(value>>4)&15;
    const int accidental=value&15;
    std::optional<int> pitch;
    if(mode&8) {
        if(const auto step=interval(context.chord,chordDegree))
            pitch=scalePitch(base+*step,mode==9?0:scaleDegree,context.scale,context.scaleRoot);
        if(!pitch&&!(mode&4))return {};
    }
    if(!pitch) {
        if(mode==6&&(context.root-context.scaleRoot)%12!=0){
            auto scale=context.scale;
            if(scale<=0xfff)scale|=scale<<12;
            const auto step=positiveModulo(base-context.scaleRoot,24);
            if(scale&&!(scale&(std::uint32_t{1}<<step))){
                if(const auto aligned=scalePitch(base,1,scale,context.scaleRoot))base=*aligned;
            }
        }
        const auto degree=scaleDegree+((mode&8)?chordDegree:0);
        pitch=scalePitch(base,degree,context.scale,context.scaleRoot);
    }
    if(!pitch)return {};
    return *pitch+(accidental>=8?accidental-16:accidental);
}
}

const Harmony& HarmonyTimeline::at(Tick time) const {
    const auto next=std::upper_bound(changes.begin(),changes.end(),time,
        [](Tick tick,const auto& change){return tick<change.time;});
    static const Harmony fallback{0,{{0x91,majorScale,0,UINT32_MAX,0,0}}};
    return next==changes.begin()?fallback:std::prev(next)->harmony;
}
bool supportsMusicValueMode(std::uint8_t mode) noexcept {return mode<=2||packedMode(mode);}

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
    const auto pitches=[](std::uint32_t pattern){return (pattern|(pattern>>12))&0xfff;};
    auto scale=pitches(key.scale);
    if(std::popcount(scale)!=7)scale=majorScale;
    const auto relative=(sub.root+24-key.root%12)%12;
    auto degreeRoot=relative;
    std::uint32_t position=0x00200000u;
    if(!(scale&(1u<<relative))){
        const auto lower=(relative+11)%12,upper=(relative+1)%12;
        degreeRoot=lower;
        position=0x00800000u;
        if(!(scale&(1u<<lower))){degreeRoot=upper;position=0x00400000u;}
    }
    const auto degree=std::min(6,std::popcount(scale&((1u<<degreeRoot)-1)));
    const auto tones=pitches(sub.chord);
    const bool major=(tones&0x90)==0x90&&!(tones&8),minor=(tones&0x88)==0x88&&!(tones&16);
    const auto chordBit=1u<<(degree+(major?0:minor?7:14));
    const auto count=std::popcount(tones);
    const std::uint32_t complexity=count<=3?0x01000000u:count==4?0x02000000u:0x04000000u;
    return chordBit|position|complexity;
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
    if(mode==0) {
        if(value>127)return {};
        return static_cast<std::uint8_t>(value);
    }
    const auto context=relativePitch(mode,level,key,harmony);
    if(!context)return {};
    if(mode==1||mode==2)return value<=127?std::optional(foldOctave(value+context->root%12,range)):std::nullopt;
    if(!packedMode(mode))return {};
    const auto pitch=packedPitch(value,mode,*context);
    if(!pitch)return {};
    if(policy==InversionPolicy::chordPermissions&&range!=InversionRange{}&&
       (*pitch<range.low||*pitch>range.high)){
        if(const auto layer=subChordForLevel(harmony,level);layer&&!canInvert(*pitch,range,harmony.subChords[*layer]))
            return foldOctave(*pitch,{});
    }
    return foldOctave(*pitch,range);
}

std::optional<std::uint16_t> pitchMusicValue(std::uint8_t pitch,std::uint8_t mode,
    unsigned level,const ChordKey& key,const Harmony& harmony,std::optional<std::uint16_t> previous) {
    if(pitch>127)return {};
    if(previous&&musicValuePitch(*previous,mode,level,key,harmony)==pitch)return previous;
    if(mode==0)return pitch;
    const auto context=relativePitch(mode,level,key,harmony);
    if(!context)return {};
    if(mode==1||mode==2) {
        const int value=pitch-context->root%12;
        return value>=0?std::optional(static_cast<std::uint16_t>(value)):std::nullopt;
    }
    if(!packedMode(mode))return {};
    if(previous) {
        const auto before=packedPitch(*previous,mode,*context);
        if(before&&(int(pitch)-*before)%12==0) {
            const int encoded=*previous>>12;
            const int octave=(encoded>=14?encoded-16:encoded)+(int(pitch)-*before)/12;
            if(octave>=-2&&octave<14)return static_cast<std::uint16_t>(((octave+16)%16<<12)|(*previous&0xfff));
        }
    }
    // Prefer a chord tone or scale tone, then the smallest signed accidental.
    // A pitch outside the pattern's 16 octave encodings has no inverse.
    const unsigned chordDegrees=mode&8?16:1,scaleDegrees=mode==9?1:16;
    int score=std::numeric_limits<int>::max();
    std::optional<std::uint16_t> best;
    for(unsigned octave=0;octave<16;++octave)for(unsigned degree=0;degree<chordDegrees;++degree)
        for(unsigned scale=0;scale<scaleDegrees;++scale) {
            const auto value=static_cast<std::uint16_t>((octave<<12)|(degree<<8)|(scale<<4));
            const auto base=packedPitch(value,mode,*context);
            if(!base)continue;
            const int accidental=pitch-*base;
            if(accidental< -8||accidental>7)continue;
            const int cost=std::abs(accidental)*1024+static_cast<int>(scale)*32+static_cast<int>(degree);
            if(cost<score){score=cost;best=static_cast<std::uint16_t>(value|((accidental+16)%16));}
            if(score==0)return best;
        }
    return best;
}
}
