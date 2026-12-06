#pragma once

#include "../sequence/SequenceRaster.h"

#include <array>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

struct SynthStatusReadouts {
    std::array<std::string, 4> text;
    std::string latencyHelp;
    bool canReset = false;
};

class NativeSynthStatus {
public:
    static constexpr int contentWidth = 714;

    explicit NativeSynthStatus(std::function<void()> reset);
    ~NativeSynthStatus();

    void attach(void* host, sequence::Rect frame, sequence::Rect clip, bool insideHost = false);
    void detach();
    void clearCpu();
    void update(SynthStatusReadouts);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
