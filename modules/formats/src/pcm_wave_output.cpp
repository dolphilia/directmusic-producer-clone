#include <producer/formats/pcm_wave_output.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace producer::formats {
namespace {

std::uint32_t checkedRate(double rate) {
    if (!std::isfinite(rate) || rate < 8000 || rate > 384000 || std::floor(rate) != rate)
        throw std::runtime_error("WAV output requires an integer sample rate from 8000 to 384000 Hz");
    return static_cast<std::uint32_t>(rate);
}

Bytes waveHeader(std::uint32_t rate, std::uint32_t bytes) {
    Bytes header{'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,
        1,0,2,0,0,0,0,0,0,0,0,0,4,0,16,0,'d','a','t','a',0,0,0,0};
    put32(header, 4, 36 + bytes);
    put32(header, 24, rate);
    put32(header, 28, rate * 4);
    put32(header, 40, bytes);
    return header;
}

std::uint16_t quantize(float value) {
    if (!std::isfinite(value)) return 0;
    return static_cast<std::uint16_t>(std::lround(std::clamp(double(value), -1.0, 32767.0 / 32768) * 32768));
}

}

PcmWaveOutput::PcmWaveOutput(const std::filesystem::path& destination, double sampleRate)
    : sampleRate_(checkedRate(sampleRate)), file_(destination) {
    file_.append(waveHeader(sampleRate_, 0));
}

void PcmWaveOutput::append(std::span<const float> left, std::span<const float> right) {
    if (left.size() != right.size() || left.size() > blockFrames)
        throw std::logic_error("Invalid WAV output block");
    if (left.size() > maximumFrames - frames_)
        throw std::runtime_error("The audio exceeds the RIFF WAV size limit");
    for (std::size_t i = 0; i < left.size(); ++i) {
        const auto l = quantize(left[i]);
        const auto r = quantize(right[i]);
        pcm_[i * 4] = static_cast<std::uint8_t>(l);
        pcm_[i * 4 + 1] = static_cast<std::uint8_t>(l >> 8);
        pcm_[i * 4 + 2] = static_cast<std::uint8_t>(r);
        pcm_[i * 4 + 3] = static_cast<std::uint8_t>(r >> 8);
    }
    file_.append({pcm_.data(), left.size() * 4});
    frames_ += left.size();
}

void PcmWaveOutput::seal() {
    if (frames_ == 0) throw std::runtime_error("No audio frames were recorded");
    file_.rewritePrefix(waveHeader(sampleRate_, static_cast<std::uint32_t>(frames_ * 4)));
    file_.seal();
}

}
