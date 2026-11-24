#pragma once

#include <producer/music/time.h>
#include <optional>

namespace producer::music {
inline constexpr std::uint32_t harmonyPatternMask = 0xffffff;
inline constexpr std::uint32_t majorScale = 0xab5;
inline constexpr std::uint8_t silentChord = 1;

struct ChordKey {
    std::uint8_t root = 0;
    std::uint32_t scale = majorScale;
};
struct SubChord {
    std::uint32_t chord = 0x91, scale = majorScale, inversions = 0, levels = 15;
    std::uint8_t root = 0, scaleRoot = 0;
    bool operator==(const SubChord&) const = default;
};
struct ChordInversion {
    std::uint64_t tones;
    std::uint32_t points; // Interior points determine whether the candidate is checked.
    std::uint32_t enablePoints = 0, disablePoints = 0;
    bool isLegal(std::uint32_t allowed) const {return !points||(allowed&points)!=0;}
    std::uint32_t withLegal(std::uint32_t allowed,bool legal) const {
        return legal?allowed|enablePoints:allowed&~disablePoints;
    }
};
struct Harmony {
    std::uint8_t flags = 0;
    std::vector<SubChord> subChords{SubChord{}};
};
struct HarmonyChange {
    Tick time;
    Harmony harmony;
};
struct HarmonyTimeline {
    ChordKey key;
    std::vector<HarmonyChange> changes; // Ordered by logical time.
    const Harmony& at(Tick) const;
};
struct GroupedHarmony {std::uint32_t groups=1;HarmonyTimeline timeline;};
struct InversionRange {
    std::uint8_t low=0,high=127;
    bool operator==(const InversionRange&) const=default;
};
enum class InversionPolicy : std::uint8_t {rangeOnly,chordPermissions};
bool supportsMusicValueMode(std::uint8_t) noexcept;

std::optional<std::size_t> subChordForLevel(const Harmony&,unsigned level);
inline constexpr std::uint32_t chordFunctionBits=0x001fffffu;
std::uint32_t variationChordFlags(const ChordKey&,const Harmony&,unsigned level) noexcept;
std::optional<std::uint64_t> chordTones(const SubChord&);
std::vector<ChordInversion> chordInversions(const SubChord&);
std::optional<std::uint16_t> scalePitchClasses(ChordKey);
std::optional<SubChord> toggleChordTone(SubChord,unsigned note,bool fixedRoot=false);
std::optional<ChordKey> toggleScaleTone(ChordKey,unsigned pitchClass);
bool transposeHarmony(Harmony&,int semitones,bool keepScaleRoot=false);
std::optional<std::uint8_t> musicValuePitch(std::uint16_t value,std::uint8_t mode,
    unsigned level,const ChordKey&,const Harmony&,InversionRange={},InversionPolicy=InversionPolicy::rangeOnly);
std::optional<std::uint16_t> pitchMusicValue(std::uint8_t pitch,std::uint8_t mode,
    unsigned level,const ChordKey&,const Harmony&,std::optional<std::uint16_t> previous={});
}
