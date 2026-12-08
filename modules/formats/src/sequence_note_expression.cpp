#include "sequence_note_expression.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <ranges>
#include <set>
#include <stdexcept>
#include <tuple>

namespace producer::formats::directmusic {
namespace {
constexpr auto expressionChunk="nexp";
constexpr std::size_t headerSize=8, noteSize=16, pointSize=16;
constexpr std::size_t maximumNotePoints=4096;

template<class C> auto* expressionField(C& parts) {
    if(std::ranges::count(parts.children,expressionChunk,&Chunk::id)>1)
        throw std::runtime_error("Duplicate Sequence Note Expression chunk");
    return parts.find(expressionChunk);
}

auto pointKey(const music::NoteExpressionPoint& point) {
    return std::pair{point.offset,point.type};
}
}

void checkSequenceExpressionPoints(std::span<const music::NoteExpressionPoint> points,music::Tick duration) {
    using Type=music::NoteExpressionType;
    if(points.size()>maximumNotePoints)throw std::runtime_error("Too many Note Expression points on one note");
    for(std::size_t i=0;i<points.size();++i){
        const auto& point=points[i];
        if(point.offset<0||point.offset>=duration||point.offset>INT32_MAX||
            (point.type!=Type::volume&&point.type!=Type::pan)||!std::isfinite(point.value)||
            point.value<0||point.value>1||(i&&pointKey(points[i-1])>=pointKey(point)))
            throw std::runtime_error("Invalid or duplicate Note Expression point");
    }
}

SequenceExpressions readSequenceExpressions(const Chunk& parts,std::size_t track) {
    const auto* stored=expressionField(parts);
    if(!stored)return {};
    const auto& bytes=stored->data;
    if(bytes.size()<headerSize||read32(bytes,0)!=1)
        throw std::runtime_error("Unsupported Sequence Note Expression version");
    const auto count=read32(bytes,4);
    if(count>(bytes.size()-headerSize)/(noteSize+pointSize))
        throw std::runtime_error("Invalid Sequence Note Expression note count");

    SequenceExpressions result;
    result.reserve(count);
    std::set<std::uint64_t> identities;
    std::size_t at=headerSize;
    for(std::size_t i=0;i<count;++i){
        if(bytes.size()-at<noteSize)throw std::runtime_error("Truncated Sequence Note Expression note");
        const auto index=read32(bytes,at), points=read32(bytes,at+4);
        const auto identity=read64(bytes,at+8);
        at+=noteSize;
        if(!points||points>maximumNotePoints||points>(bytes.size()-at)/pointSize||!identity||
            !identities.insert(identity).second||(!result.empty()&&index<=result.back().index))
            throw std::runtime_error("Invalid Sequence Note Expression note");
        auto& note=result.emplace_back(SequenceNoteExpression{track,index,identity,{}});
        note.points.reserve(points);
        for(std::size_t n=0;n<points;++n,at+=pointSize){
            const auto type=read32(bytes,at+4);
            if(type>static_cast<unsigned>(music::NoteExpressionType::pan))
                throw std::runtime_error("Unknown Note Expression type");
            note.points.push_back({readSigned32(bytes,at),static_cast<music::NoteExpressionType>(type),readDouble(bytes,at+8)});
        }
        checkSequenceExpressionPoints(note.points,music::Tick{INT32_MAX}+1);
    }
    if(at!=bytes.size())throw std::runtime_error("Trailing Sequence Note Expression data");
    return result;
}

void writeSequenceExpressions(Chunk& parts,const SequenceExpressions& expressions) {
    auto* stored=expressionField(parts);
    if(expressions.empty()){
        if(stored)parts.children.erase(parts.children.begin()+(stored-parts.children.data()));
        return;
    }
    std::size_t size=headerSize;
    for(const auto& note:expressions){
        size+=noteSize+pointSize*note.points.size();
        if(size>maxRiffBytes||note.index>UINT32_MAX)throw std::runtime_error("Sequence Note Expression data is too large");
    }
    Bytes bytes(size);
    put32(bytes,0,1);
    put32(bytes,4,static_cast<std::uint32_t>(expressions.size()));
    std::size_t at=headerSize;
    for(const auto& note:expressions){
        put32(bytes,at,static_cast<std::uint32_t>(note.index));
        put32(bytes,at+4,static_cast<std::uint32_t>(note.points.size()));
        put64(bytes,at+8,note.identity);
        at+=noteSize;
        for(const auto& point:note.points){
            put32(bytes,at,static_cast<std::uint32_t>(point.offset));
            put32(bytes,at+4,static_cast<std::uint32_t>(point.type));
            putDouble(bytes,at+8,point.value);
            at+=pointSize;
        }
    }
    if(stored)stored->data=std::move(bytes);
    else parts.children.push_back(leaf(expressionChunk,std::move(bytes)));
}
}
