#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>

namespace producer::engine {

struct WaveFrame {float left=0,right=0;};

// Immutable 8/16-bit mono/stereo PCM in a private temporary file. The
// preparation and offline methods belong to non-audio threads.
class WaveStream {
public:
    WaveStream(std::span<const std::uint8_t> pcm,unsigned channels,unsigned bits,
               std::size_t readAheadFrames,bool noPreroll);
    ~WaveStream();
    WaveStream(const WaveStream&)=delete;
    WaveStream& operator=(const WaveStream&)=delete;

    std::size_t frames() const noexcept;
    std::size_t cacheFrames() const noexcept;
    std::size_t cachePcmBytes() const noexcept;
    void prime(std::size_t frame) const noexcept;
    // The caller keeps one previous page per voice. Request a new window
    // only when crossing into another page.
    void prefetch(std::size_t frame,std::size_t loopBegin,std::size_t loopEnd,
                  std::size_t& previousPage) const noexcept;
    bool read(std::size_t frame,WaveFrame&,bool offline) const noexcept;

private:
    struct Storage;
    struct Worker;
    static Worker& worker();
    std::unique_ptr<Storage> storage_;
};

}
