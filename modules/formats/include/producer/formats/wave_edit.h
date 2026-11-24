#pragma once
#include <producer/formats/directmusic.h>

namespace producer::formats::directmusic {
struct PcmInfo {
    std::uint32_t sampleRate=0;
    std::uint16_t channels=0,bits=0,blockAlign=0;
    std::size_t frames=0;
};
// Edits keep interleaved channels and the original integer representation.
PcmInfo inspectPcm(const Chunk&);
struct PcmAudio {std::uint32_t sampleRate=0;std::vector<float> left,right;};
PcmAudio decodePcmAudio(const Chunk&); // mono or stereo, without downmixing
struct WaveStreaming {
    std::int64_t readAhead=5000000; // 100 ns
    bool enabled=false,noPreroll=false;
};
WaveStreaming waveStreaming(const Chunk&);
void setWaveStreaming(Chunk&,const WaveStreaming&);
Chunk makeWaveDocument(const Chunk& source,const std::string& name);
void setPcmWaveSample(Chunk&,const Region&,std::optional<std::uint32_t> options={});
void setPcmWaveLoop(Chunk&,std::size_t begin,std::size_t end);
std::size_t nearestPcmZeroFrame(const Chunk&,std::size_t frame);
std::size_t snapWaveSelectionFrame(const Chunk&,std::size_t frame);
std::size_t bestPcmLoopEnd(const Chunk&,std::size_t begin,std::size_t end);
// Search inclusive selection bounds and return the exclusive loop end.
std::size_t bestWaveLoopEnd(const Chunk&,std::size_t first,std::size_t last);
void clonePcmWaveLoop(Chunk&,std::size_t sourceFrames);
void scalePcmWave(Chunk&,unsigned percent);
// Keep [begin,end), in sample frames. Cue positions clamp to the retained
// boundaries; loops intersect the retained range, and empty loops disappear.
void trimPcmWave(Chunk&,std::size_t begin,std::size_t end);
// Also used for explicit Region WSMP overrides when their pool Wave is trimmed.
// Update in place on the command's working copy, before adopting edited PCM.
void trimWavePositions(Chunk&,std::size_t begin,std::size_t end,std::size_t sourceFrames);
bool matchingPcmFormats(const PcmInfo&,const PcmInfo&) noexcept;
// The clipboard carries interleaved PCM and its fmt chunk.
Chunk copyPcmFrames(const Chunk&,std::size_t begin,std::size_t end);
void erasePcmFrames(Chunk&,std::size_t begin,std::size_t end);
void insertPcmFrames(Chunk&,std::size_t at,const Chunk& clipboard);
// Apply a deletion or insertion to position metadata on a working copy.
void spliceWavePositions(Chunk&,std::size_t begin,std::size_t end,std::size_t inserted,std::size_t sourceFrames);
}
