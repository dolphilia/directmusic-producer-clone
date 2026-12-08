#pragma once

#include <producer/formats/sequence_note_expression.h>

namespace producer::formats::directmusic {
using SequenceExpressions=std::vector<SequenceNoteExpression>;

SequenceExpressions readSequenceExpressions(const Chunk& parts,std::size_t track=0);
void writeSequenceExpressions(Chunk& parts,const SequenceExpressions&);
void checkSequenceExpressionPoints(std::span<const music::NoteExpressionPoint>,music::Tick duration);
}
