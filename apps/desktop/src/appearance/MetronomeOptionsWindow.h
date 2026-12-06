#pragma once

#include <producer/engine/audio_player.h>
#include <functional>
#include <memory>

namespace desktop {

struct MetronomeOptions {
    producer::engine::MetronomeSound sound;
    unsigned bars = 0;
    bool recordOnly = true, enabled = false;
};

class MetronomeOptionsWindow {
public:
    using Apply = std::function<void(const MetronomeOptions&)>;

    explicit MetronomeOptionsWindow(MetronomeOptions options);
    ~MetronomeOptionsWindow();

    bool show(void* owner, Apply apply);
    static bool snapshotChoices(const char* path);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
