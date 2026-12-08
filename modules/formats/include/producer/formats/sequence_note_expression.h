#pragma once

#include <producer/formats/riff.h>
#include <producer/music/note_expression.h>

namespace producer::formats::directmusic {
struct SequenceNoteExpression {
    std::size_t track,index;
    std::uint64_t identity;
    std::vector<music::NoteExpressionPoint> points;
    bool operator==(const SequenceNoteExpression&) const=default;
};

void setSequenceNoteExpression(Chunk& segment,std::size_t track,std::size_t index,
    std::span<const music::NoteExpressionPoint> points);
}
