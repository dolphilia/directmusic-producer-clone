#pragma once

#include <producer/formats/riff.h>
#include <producer/music/parameter.h>
#include <optional>

namespace producer::formats::directmusic {
inline constexpr Guid paramTrackIdentity{0x7b,0x53,0xe0,0x4b,0x19,0x5c,0xd3,0x11,0x8b,0xdc,0,0x60,8,0x93,0xb1,0xb6};
inline constexpr std::uint32_t paramTrackClass=0x4be0537b;
inline constexpr Guid paramTimeMusic{0x9d,0xc4,0x74,0x05,0x04,0x5b,0x15,0x4b,0xa5,0x42,0xae,0x28,0x20,0x30,0x11,0x7b};
inline constexpr Guid paramTimeReference{0x2b,0x71,0xad,0x93,0xa0,0xda,0xfe,0x4f,0xbc,0x81,0xb0,0xce,0x50,0x0f,0xcd,0xd9};
inline constexpr Guid velocityToolClass{0x33,0x89,0x7b,0x36,0x0b,0xf1,0xce,0x4d,0xa5,0xc5,0x7d,0x09,0x5c,0xc8,0xec,0x35};
inline constexpr std::uint32_t paramAllChannels=0xfffffffbu,paramSegmentTool=0x1300,paramAudioPathTool=0x2300;
inline constexpr std::uint32_t paramBufferDmo=0x6100;
inline constexpr std::uint32_t paramVst3Instrument=0x80000001u;
inline constexpr float echoParameterMaximum=100.0f;

struct SegmentView;
struct ToolInstance;
struct AudioPathView;
struct AudioPathEffect;
struct ParamTarget {
    Guid timeFormat=paramTimeMusic,objectClass=velocityToolClass;
    std::uint32_t channel=0,stage=paramAudioPathTool,buffer=0,index=0,flags=0;
    bool operator==(const ParamTarget&) const=default;
};
struct ParamLane {std::uint32_t index=0,flags=0;std::vector<music::ParameterCurve> curves;std::string name={};};
struct ParamObject {ParamTarget target;std::vector<ParamLane> parameters;bool expanded=false;};
struct ParamTrack {std::size_t index;std::vector<ParamObject> objects;std::string issue;};
struct ParamAddress {
    std::size_t track,object=SIZE_MAX,parameter=SIZE_MAX;
    bool operator==(const ParamAddress&) const=default;
};
struct EchoAutomation {ParamTarget target;ParamLane lane;bool clockTime;};
struct ParamPlayback {
    std::vector<music::VelocityTool> tools;
    std::vector<std::string> notices;
    std::vector<EchoAutomation> echo;
    std::vector<music::InstrumentParameterLane> instruments;
};
ParamTrack inspectParamTrack(const Chunk&,std::size_t track);
bool velocityParameter(const ParamTarget&,const ParamLane&) noexcept;
bool velocityCurve(const music::ParameterCurve&) noexcept;
bool instrumentParameter(const ParamTarget&,const ParamLane&) noexcept;
ParamAddress addInstrumentParameter(Chunk&,std::size_t track,const music::InstrumentParameter&);
ParamAddress addVelocityTarget(Chunk&,std::size_t track,std::uint32_t channel);
ParamAddress addVelocityParameter(Chunk&,std::size_t track,std::uint32_t stage,std::size_t tool,
    std::uint32_t channel,const Chunk* defaultAudioPath=nullptr);
const AudioPathEffect* parameterBufferEffect(const AudioPathView&,const ParamTarget&);
ParamAddress addEchoParameter(Chunk&,std::size_t track,const ParamTarget&,std::uint32_t parameter);
void setParamObjectExpanded(Chunk&,std::size_t track,std::size_t object,bool expanded);
std::optional<ParamTarget> standardWavesReverbTarget(const AudioPathView&);
ParamAddress addPerformanceWavesInGain(Chunk&,std::size_t track,const ParamTarget&,const Chunk* activeAudioPath);
std::size_t setParamCurve(Chunk&,ParamAddress,std::optional<std::size_t>,const music::ParameterCurve&);
void applyInstrumentParameterTake(Chunk&,ParamAddress,std::span<const music::ParameterCurve>,
    std::span<const std::size_t> replace);
bool echoParameter(const ParamTarget&,const ParamLane&) noexcept;
bool editableEchoCurve(const music::ParameterCurve&) noexcept;
bool canEditEchoParamCurveGroup(const ParamTarget&,const ParamLane&,std::span<const std::size_t> indices={}) noexcept;
void sortReferenceEchoCurvesByStart(Chunk& track,const ParamTrack&);
struct ParamCurveMove {music::Tick ticks=0;double value=0;};
ParamCurveMove clampEchoParamMove(std::span<const music::ParameterCurve>,ParamCurveMove) noexcept;
music::ParameterCurve shiftedParamCurve(music::ParameterCurve,ParamCurveMove) noexcept;
void moveEchoParamCurves(Chunk&,ParamAddress,ParamCurveMove,std::span<const std::size_t> indices={},bool copy=false);
void flipEchoParamCurvesVertically(Chunk&,ParamAddress,std::span<const std::size_t> indices={});
void setEchoParamStartFromCurrent(Chunk&,ParamAddress,std::span<const std::size_t> indices,bool enabled);
void deleteParamCurve(Chunk&,ParamAddress,std::size_t index);
void deleteParamLane(Chunk&,ParamAddress);
void deleteParamTrack(Chunk&,std::size_t track);
void remapToolTargets(Chunk& segment,std::uint32_t stage,std::span<const ToolInstance> previous,
    std::span<const ToolInstance> current,std::span<const std::size_t> oldIndexInCurrentOrder);
ParamPlayback parameterPlayback(const Chunk& segment,const SegmentView&,const Chunk* defaultAudioPath=nullptr);
}
