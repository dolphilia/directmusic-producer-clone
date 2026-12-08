#pragma once

#include <producer/music/time.h>

namespace producer::music {
enum class NoteExpressionType : std::uint8_t { volume, pan };

struct NoteExpressionPoint {
    Tick offset=0;
    NoteExpressionType type=NoteExpressionType::volume;
    double value=0.25;
    bool operator==(const NoteExpressionPoint&) const=default;
};
}
