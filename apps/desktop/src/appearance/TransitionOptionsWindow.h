#pragma once

#include <producer/engine/audio_player.h>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

struct TransitionOptions {
    enum class Boundary { immediate, grid, beat, barline, alignBeat, alignBarline, alignEnd, end, queue };
    static constexpr bool isAligned(Boundary value) noexcept {
        return value >= Boundary::alignBeat && value <= Boundary::alignEnd;
    }
    Boundary boundary = Boundary::barline;
    producer::engine::ValidStart validStart = producer::engine::ValidStart::tick;
    producer::engine::LaunchInvalidation cut = producer::engine::LaunchInvalidation::cutAll;
    bool useDefault = true, marker = false, prepare = false;
};

class TransitionOptionsWindow {
public:
    using Translate = std::function<std::string(const char*)>;
    using Finish = std::function<void(TransitionOptions, int)>;

    TransitionOptionsWindow(TransitionOptions, std::vector<std::string> bridges, int bridgeId, const Translate&);
    ~TransitionOptionsWindow();

    bool show(void* owner, Finish);
    bool isVisible() const;
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
