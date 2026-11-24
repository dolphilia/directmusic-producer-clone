#pragma once

#include <producer/formats/riff.h>
#include <optional>

namespace producer::formats::directmusic {
inline constexpr Guid stereoBufferId{0x45,0xc5,0x6c,0x18,0x29,0xdb,0xd3,0x11,0x9b,0xd1,0,0x80,0xc7,0x15,0x0a,0x74};
inline constexpr Guid monoBufferId{0x47,0xc5,0x6c,0x18,0x29,0xdb,0xd3,0x11,0x9b,0xd1,0,0x80,0xc7,0x15,0x0a,0x74};
inline constexpr Guid dry3dBufferId{0x46,0xc5,0x6c,0x18,0x29,0xdb,0xd3,0x11,0x9b,0xd1,0,0x80,0xc7,0x15,0x0a,0x74};
inline constexpr Guid reverbBufferId{0x41,0xc5,0x6c,0x18,0x29,0xdb,0xd3,0x11,0x9b,0xd1,0,0x80,0xc7,0x15,0x0a,0x74};
inline constexpr Guid environmentalBufferId{0x42,0xc5,0x6c,0x18,0x29,0xdb,0xd3,0x11,0x9b,0xd1,0,0x80,0xc7,0x15,0x0a,0x74};
inline constexpr Guid audioSendClass{0x76,0x21,0x60,0xef,0xbb,0xbc,0xe0,0x49,0x8c,0xca,0xe0,0x9a,0x5a,0x15,0x2b,0x33};
inline constexpr Guid wavesReverbClass{0x68,0x02,0xfc,0x87,0x55,0x9a,0x60,0x43,0x95,0xaa,0,0x4a,0x1d,0x9d,0xe2,0x6c};
inline constexpr Guid echoEffectClass{0x2c,0x93,0x3e,0xef,0x0b,0xd4,0x51,0x4f,0x8c,0xcf,0x3f,0x98,0xf1,0xb2,0x9d,0x5d};
inline constexpr Guid fileOutputClass{0x11,0x14,0x6d,0x2d,0xd7,0xdc,0xe7,0x45,0xad,0xde,0xac,0xac,0x85,0xa2,0x42,0x5d};
inline constexpr std::uint32_t audioBufferPredefined=2,audioBufferMixIn=8;
inline constexpr std::uint32_t audioBuffer3d=0x10,audioBufferPan=0x40,audioBufferVolume=0x80,audioBufferEffects=0x200;
inline constexpr std::uint32_t audioBusLeft=0,audioBusRight=1,audioBusReverbSend=64,audioBusChorusSend=65;

struct AudioPathEcho {
    float wetDryMix,feedback,leftDelayMs,rightDelayMs;
};
struct AudioPathEffect {
    Guid classId,sendTo;
    std::uint32_t flags=0;
    std::optional<std::int32_t> attenuation;
    bool nativeState=false;
    std::string name;
    std::optional<AudioPathEcho> echo={};
};
struct AudioPathBuffer {
    Guid id;
    std::optional<std::size_t> port;
    std::string name;
    std::uint32_t flags=0,capabilities=0;
    unsigned channels=0;
    std::int32_t volume=0,pan=0;
    std::vector<std::uint32_t> buses;
    std::vector<AudioPathEffect> effects;
    bool mixIn() const noexcept {return flags&audioBufferMixIn;}
};
struct AudioPathRoute {
    std::uint32_t base=0,count=0,flags=0;
    std::vector<std::size_t> buffers;
};
struct AudioPathPort {
    std::uint32_t base=0,count=0,flags=0;
    std::vector<AudioPathRoute> routes;
};
struct AudioPathView {std::vector<AudioPathPort> ports;std::vector<AudioPathBuffer> buffers;};

Chunk newAudioPath(const std::string& name);
enum class StandardAudioPath { dry3d, mono, stereoReverb };
Chunk standardAudioPath(StandardAudioPath,const std::string& name);
AudioPathView inspectAudioPath(const Chunk&);
const Chunk* embeddedAudioPath(const Chunk& segment);
const Chunk* enabledEmbeddedAudioPath(const Chunk& segment);
void setEmbeddedAudioPath(Chunk& segment,const Chunk* audioPath);
void setEmbeddedAudioPathEnabled(Chunk& segment,bool enabled);
std::optional<std::size_t> audioPathDestination(const AudioPathView&,std::size_t source,const Guid&);
bool audioPathCanSend(const AudioPathView&,std::size_t source,std::size_t destination);

std::size_t addAudioPathPort(Chunk&,std::uint32_t base,std::uint32_t count);
void setAudioPathPortRange(Chunk&,std::size_t port,std::uint32_t base,std::uint32_t count);
std::size_t setAudioPathRoute(Chunk&,std::size_t port,std::optional<std::size_t>,const AudioPathRoute&);
void deleteAudioPathRoute(Chunk&,std::size_t port,std::size_t route);
std::size_t addAudioPathBuffer(Chunk&,unsigned channels,bool mixIn);
std::size_t addEnvironmentalAudioBuffer(Chunk&);
void deleteAudioPathBuffer(Chunk&,std::size_t);
void setAudioPathBufferLevels(Chunk&,std::size_t,std::int32_t volume,std::int32_t pan);
std::vector<std::uint32_t> audioPathInputBuses(const AudioPathBuffer&);
bool validAudioPathInputBuses(unsigned channels,const std::vector<std::uint32_t>&) noexcept;
void setAudioPathBufferBuses(Chunk&,std::size_t,unsigned channels,const std::vector<std::uint32_t>&);
std::size_t addAudioPathReverb(Chunk&,std::size_t buffer);
std::size_t insertAudioPathEffect(Chunk&,std::size_t buffer,std::size_t position,const Guid&,const std::string& name);
void setAudioPathEffectName(Chunk&,std::size_t buffer,std::size_t effect,const std::string&);
std::size_t addAudioPathSend(Chunk&,std::size_t buffer,std::size_t destination,std::int32_t attenuation);
void setAudioPathSend(Chunk&,std::size_t buffer,std::size_t effect,std::size_t destination,std::int32_t attenuation);
void moveAudioPathEffect(Chunk&,std::size_t buffer,std::size_t effect,std::size_t destination);
void deleteAudioPathEffect(Chunk&,std::size_t buffer,std::size_t effect);
}
