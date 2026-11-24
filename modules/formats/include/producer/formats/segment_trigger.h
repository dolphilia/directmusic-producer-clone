#pragma once

#include <producer/formats/riff.h>
#include <producer/music/time.h>
#include <optional>
#include <span>

namespace producer::formats::directmusic {
inline constexpr Guid segmentTriggerIdentity{0x65,0xd6,0xe4,0xba,0xa1,0x4e,0xd3,0x11,0x8b,0xda,0,0x60,8,0x93,0xb1,0xb6};
inline constexpr std::uint32_t segmentTriggerClass=0xbae4d665;
inline constexpr std::uint32_t triggerSecondary=0x80,triggerGrid=0x800,triggerBeat=0x1000,triggerBar=0x2000,triggerMarker=0x01000000;
inline constexpr std::uint32_t triggerControl=0x200,triggerUseAudioPath=0x04000000;
inline constexpr std::uint32_t triggerAfterPrepare=0x400,triggerDefault=0x4000,triggerSegmentEnd=0x00800000;
inline constexpr std::uint32_t triggerQueue=0x100,triggerAlign=0x10000;
inline constexpr std::uint32_t triggerNoInvalidate=0x8000,triggerInvalidatePrimary=0x10000000;
inline constexpr std::uint32_t segmentInvalidationMask=triggerNoInvalidate|triggerInvalidatePrimary;
inline constexpr std::uint32_t triggerValidBeat=0x20000,triggerValidGrid=0x40000,triggerValidTick=0x80000,triggerValidBar=0x08000000;
inline constexpr std::uint32_t validStartMask=triggerValidBeat|triggerValidGrid|triggerValidTick|triggerValidBar;
inline constexpr std::uint32_t segmentBoundaryMask=triggerGrid|triggerBeat|triggerBar|triggerSegmentEnd|triggerQueue;
inline constexpr std::uint32_t segmentTimingMask=segmentBoundaryMask|triggerMarker|triggerAfterPrepare|triggerAlign|validStartMask;
inline constexpr std::uint32_t unsupportedSegmentBoundaryMask=triggerDefault;
inline constexpr std::uint32_t supportedTriggerPlayFlags=triggerSecondary|triggerControl|segmentTimingMask|triggerDefault|triggerUseAudioPath|segmentInvalidationMask;
enum class SegmentInvalidation { cutAll, cutPrimary, preserve };
constexpr std::optional<SegmentInvalidation> segmentInvalidation(std::uint32_t flags) noexcept {
    switch(flags&segmentInvalidationMask){
        case 0:return SegmentInvalidation::cutAll;
        case triggerInvalidatePrimary:return SegmentInvalidation::cutPrimary;
        case triggerNoInvalidate:return SegmentInvalidation::preserve;
        default:return {};
    }
}
constexpr bool validQueueTiming(std::uint32_t flags) noexcept {
    constexpr auto conflicts=(segmentBoundaryMask&~triggerQueue)|triggerMarker|triggerAlign|validStartMask|triggerDefault;
    return !(flags&triggerQueue)||!(flags&conflicts);
}
inline constexpr std::uint32_t triggerMotif=1;
struct SegmentTriggerReference {
    std::optional<Guid> identity;
    std::string filename,name;
    Bytes projectAssociation{};
    std::optional<Guid> projectFileId() const;
    bool operator==(const SegmentTriggerReference&) const=default;
};
struct SegmentTrigger {
    music::Tick logical=0,time=0;
    std::uint32_t playFlags=triggerSecondary,itemFlags=0;
    std::optional<SegmentTriggerReference> reference;
    std::string motif,issue;
    bool operator==(const SegmentTrigger&) const=default;
};
struct SegmentTriggerTrack {std::size_t index;std::vector<SegmentTrigger> events;std::uint32_t flags=0;std::string issue;};
SegmentTriggerTrack inspectSegmentTriggerTrack(const Chunk&,std::size_t track);
std::size_t setSegmentTrigger(Chunk&,std::size_t track,std::optional<std::size_t>,const SegmentTrigger&);
std::vector<std::size_t> moveSegmentTriggers(Chunk&,std::size_t track,std::span<const std::size_t>,music::Tick delta,bool copy);
void deleteSegmentTrigger(Chunk&,std::size_t track,std::size_t index);
void deleteSegmentTriggerTrack(Chunk&,std::size_t track);
}
