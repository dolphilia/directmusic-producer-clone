#include <producer/formats/pcm_wave_output.h>

#include <cmath>
#include <stdexcept>

namespace producer::formats {
namespace {

std::uint32_t checkedRate(double rate) {
    if (!std::isfinite(rate) || rate < 8000 || rate > 384000 || std::floor(rate) != rate)
        throw std::runtime_error("WAV output requires an integer sample rate from 8000 to 384000 Hz");
    return static_cast<std::uint32_t>(rate);
}

auto waveHeader(std::uint32_t rate, std::uint32_t bytes) {
    std::array<std::uint8_t, PRODUCER_PCM_WAVE_HEADER_BYTES> header;
    producer_pcm_wave_write_header(rate, bytes, header.data());
    return header;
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
    producer_pcm_wave_encode_stereo(left.data(), right.data(), left.size(), pcm_.data());
    file_.append({pcm_.data(), left.size() * PRODUCER_PCM_WAVE_FRAME_BYTES});
    frames_ += left.size();
}

void PcmWaveOutput::seal() {
    if (frames_ == 0) throw std::runtime_error("No audio frames were recorded");
    file_.rewritePrefix(waveHeader(sampleRate_, static_cast<std::uint32_t>(frames_ * PRODUCER_PCM_WAVE_FRAME_BYTES)));
    file_.seal();
}

void PcmWaveOutput::publishNewGroup(std::span<const std::unique_ptr<PcmWaveOutput>> files) {
    std::size_t published=0;
    try {
        for(;published<files.size();++published)files[published]->publishNew();
    } catch (...) {
        while(published)files[--published]->rollbackNew();
        throw;
    }
}

}
