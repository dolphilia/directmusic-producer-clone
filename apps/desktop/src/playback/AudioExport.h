#pragma once

#include "WavePlayback.h"

#include <atomic>
#include <exception>
#include <functional>
#include <thread>

namespace desktop {

using ExportProgress = std::function<bool(std::int64_t completed, std::int64_t total)>;

// Either callback can decline to publish. The last gate runs after the
// temporary file has been flushed, immediately before replacing the target.
bool writeAudioWave(producer::engine::RenderPlan, std::int64_t beginFrame, std::int64_t endFrame,
                    const std::filesystem::path&, const ExportProgress& = {},
                    const std::function<bool()>& beforePublish = {});

struct AudioExportRequest {
    producer::project::DocumentSnapshot source;
    std::vector<producer::project::DocumentSnapshot> catalog;
    producer::music::Tick begin, end;
    double sampleRate;
    std::filesystem::path destination;
    WaveVariations waveVariations{};
    std::optional<producer::formats::Chunk> defaultAudioPath{};
    ReferencePlaybackCatalogs referenceProjects{};
    std::shared_ptr<const producer::engine::SoundFontBank> soundFont{};
    std::shared_ptr<producer::engine::InstrumentRack> instruments{};
    bool splitInstrumentOutputs=false;
};

bool exportAudio(const AudioExportRequest&, const ExportProgress& = {},
                 const std::function<bool()>& beforePublish = {});
std::vector<std::filesystem::path> audioExportDestinations(const AudioExportRequest&);

class AudioExportJob {
public:
    enum class Stage { preparing, rendering, cancelling, publishing, succeeded, cancelled, failed };

    explicit AudioExportJob(AudioExportRequest);
    ~AudioExportJob();
    bool cancel() noexcept;
    Stage stage() const noexcept { return stage_.load(std::memory_order_acquire); }
    double fraction() const noexcept;
    void rethrowFailure() const;

private:
    std::atomic<Stage> stage_{Stage::preparing};
    std::atomic<std::int64_t> total_{0}, completed_{0};
    std::exception_ptr failure_;
    std::shared_ptr<producer::engine::InstrumentRack> instruments_;
    std::thread worker_;
};

}
