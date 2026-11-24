#include "WaveCapture.h"
#include <producer/formats/pcm_wave_output.h>

#include <algorithm>
#include <chrono>
#include <stdexcept>

namespace desktop {

WaveCapture::FileOutputStartError::FileOutputStartError(const std::filesystem::path& path,const char* detail)
    : std::runtime_error(detail), destination(path) {}

WaveCapture::WaveCapture(std::filesystem::path destination,double sampleRate)
    : WaveCapture({std::move(destination)},sampleRate,std::nullopt) {}

WaveCapture::WaveCapture(std::vector<std::filesystem::path> destinations,double sampleRate,
                         std::optional<std::uint64_t> pathKey)
    : destinations_(std::move(destinations)), pathKey_(pathKey), capacity_(pathKey?65536:262144),
      left_(capacity_*destinations_.size()), right_(left_.size()),
      taps_(pathKey?callbackFrames*destinations_.size():0) {
    // Stage every FileOutput before registering the audio callback. A failed
    // open discards all staging files through PcmWaveOutput's ownership.
    auto files=pathKey_?openOutputs(sampleRate):Outputs{};
    worker_=std::thread([this,sampleRate,files=std::move(files)]() mutable {run(sampleRate,std::move(files));});
}

WaveCapture::~WaveCapture() {
    cancel();
    worker_.join();
}

producer::engine::FileOutputBlock* WaveCapture::fileOutputBlock(int count) noexcept {
    if (!pathKey_ || count<=0 || stage_.load(std::memory_order_relaxed)!=Stage::recording) return nullptr;
    const auto frames=static_cast<std::size_t>(count);
    if (frames>callbackFrames) {overrun();return nullptr;}
    auto samples=std::span(taps_).first(frames*destinations_.size());
    std::fill(samples.begin(),samples.end(),producer::engine::detail::Stereo{});
    block_={*pathKey_,frames,samples};
    return &block_;
}

void WaveCapture::push(const float* left, const float* right, int count, std::uint64_t firstFrame) noexcept {
    if (count <= 0 || stage_.load(std::memory_order_relaxed) != Stage::recording) return;
    if (!left && !right) { outputStopped(); return; }
    if (!left) left = right;
    if (!right) right = left;
    const auto write = written_.load(std::memory_order_relaxed);
    const auto length = static_cast<std::size_t>(count);
    if (length > capacity_ - (write - read_.load(std::memory_order_acquire))) {
        overrun();
        return;
    }
    if (write == 0) startFrame_.store(firstFrame, std::memory_order_relaxed);
    const auto offset = static_cast<std::size_t>(write % capacity_);
    const auto first = std::min(length, capacity_ - offset);
    if (pathKey_) {
        for (std::size_t track=0;track<destinations_.size();++track) {
            const auto ring=track*capacity_;
            const auto* samples=taps_.data()+track*length;
            const auto copy=[&](std::size_t target,std::size_t source,std::size_t frames){
                for (std::size_t i=0;i<frames;++i) {
                    left_[ring+target+i]=samples[source+i].left;
                    right_[ring+target+i]=samples[source+i].right;
                }
            };
            copy(offset,0,first);
            copy(0,first,length-first);
        }
    } else {
        std::copy_n(left, first, left_.data() + offset);
        std::copy_n(right, first, right_.data() + offset);
        std::copy_n(left + first, length - first, left_.data());
        std::copy_n(right + first, length - first, right_.data());
    }
    written_.store(write + length, std::memory_order_release);
}

void WaveCapture::overrun() noexcept {
    auto expected=Stage::recording;
    stage_.compare_exchange_strong(expected,Stage::overrun);
}

void WaveCapture::outputStopped() noexcept {
    auto expected = Stage::recording;
    stage_.compare_exchange_strong(expected, Stage::interrupted);
}

void WaveCapture::finish() noexcept {
    auto expected = Stage::recording;
    stage_.compare_exchange_strong(expected, Stage::finishing);
}

bool WaveCapture::cancel() noexcept {
    auto expected = stage();
    while (expected == Stage::recording || expected == Stage::finishing)
        if (stage_.compare_exchange_weak(expected, Stage::cancelling)) return true;
    return false;
}

void WaveCapture::rethrowFailure() const {
    if (stage() == Stage::failed) std::rethrow_exception(failure_);
}

WaveCapture::Outputs WaveCapture::openOutputs(double sampleRate) const {
    Outputs files;
    for(const auto& destination:destinations_){
        try{
            files.push_back(std::make_unique<producer::formats::PcmWaveOutput>(destination,sampleRate));
        }catch(const std::exception& e){
            if(pathKey_)throw FileOutputStartError(destination,e.what());
            throw;
        }
    }
    return files;
}

void WaveCapture::run(double sampleRate,Outputs files) noexcept {
    try {
        using producer::formats::PcmWaveOutput;
        if(!pathKey_)files=openOutputs(sampleRate);
        while (true) {
            const auto state = stage();
            if (state == Stage::cancelling) break;
            if (state == Stage::interrupted) throw std::runtime_error("The audio output stopped or changed during WAV capture");
            if (state == Stage::overrun) throw std::runtime_error("The WAV writer fell behind the audio output");
            const auto read = read_.load(std::memory_order_relaxed);
            const auto available = written_.load(std::memory_order_acquire) - read;
            if (available == 0) {
                if (state == Stage::finishing) {
                    for(const auto& file:files)file->seal();
                    auto expected = Stage::finishing;
                    if (!stage_.compare_exchange_strong(expected, Stage::publishing)) break;
                    if(pathKey_){
                        std::size_t published=0;
                        try {
                            for(;published<files.size();++published)files[published]->publishNew();
                        } catch (...) {
                            while(published)files[--published]->rollbackNew();
                            throw;
                        }
                    }else files.front()->publish();
                    stage_.store(Stage::succeeded, std::memory_order_release);
                    return;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(4));
                continue;
            }
            const auto offset = static_cast<std::size_t>(read % capacity_);
            const auto count = std::min({static_cast<std::size_t>(available), capacity_ - offset, PcmWaveOutput::blockFrames});
            for(std::size_t track=0;track<files.size();++track){
                const auto at=track*capacity_+offset;
                files[track]->append({left_.data()+at,count},{right_.data()+at,count});
            }
            read_.store(read + count, std::memory_order_release);
        }
    } catch (...) {
        files.clear();
        failure_ = std::current_exception();
        auto expected = stage();
        while (expected != Stage::cancelling)
            if (stage_.compare_exchange_weak(expected, Stage::failed)) return;
    }
    files.clear();
    stage_.store(Stage::cancelled, std::memory_order_release);
}

}
