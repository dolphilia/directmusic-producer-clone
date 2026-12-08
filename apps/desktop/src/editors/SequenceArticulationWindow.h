#pragma once

#include <producer/formats/sequence_articulation.h>
#include <functional>
#include <memory>

namespace desktop {
class SequenceArticulationWindow {
public:
    using Articulations=producer::formats::directmusic::SequenceArticulations;
    using Definition=producer::formats::directmusic::SequenceArticulation;
    using Tick=producer::music::Tick;
    struct Context {
        std::uint32_t pchannel;
        std::optional<Definition> currentProgram;
        std::string programName;
        Tick position,limit;
        bool milliseconds;
        std::function<bool(const Definition&,Tick)> matchesProgram;
    };
    using Complete=std::function<void(Articulations)>;
    SequenceArticulationWindow(Articulations,Context);
    ~SequenceArticulationWindow();
    bool active() const;
    bool show(void* owner,Complete);

private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};
}
