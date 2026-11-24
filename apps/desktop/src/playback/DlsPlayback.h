#pragma once
#include "PlaybackSources.h"
#include <producer/engine/renderer.h>
#include <span>
namespace desktop {
struct DlsPlayback {std::vector<producer::engine::Sample> samples;std::vector<std::string> notices;std::vector<producer::engine::SamplerRoute> routes;std::vector<std::filesystem::path> externalFiles;};
producer::formats::directmusic::DlsQueries softwareDlsQueries(double sampleRate=0);
DlsPlayback segmentDls(const producer::project::Document&,const std::vector<std::shared_ptr<producer::project::Document>>& catalog);
DlsPlayback segmentDls(const producer::formats::directmusic::SegmentView&,const std::filesystem::path& owner,PlaybackCatalog,
    const ScopedLookup& = {},const producer::formats::directmusic::DlsQueries* queries=nullptr);
std::vector<producer::engine::Sample> auditionDls(const producer::formats::Chunk&,std::size_t instrument,
    std::optional<std::size_t> region={},const producer::formats::directmusic::DlsQueries* audition=nullptr);
std::vector<producer::engine::Sample> auditionDlsWave(const producer::formats::Chunk&,std::size_t wave);
producer::engine::SegmentPlayback sequenceAudition(const producer::project::Document&,PlaybackCatalog,
    std::uint32_t channel,std::uint32_t groups,std::span<const std::uint8_t> pitches,producer::music::Tick cursor,
    const producer::formats::directmusic::DlsQueries* audition=nullptr,std::vector<std::string>* notices=nullptr,
    std::uint8_t velocity=96);
producer::engine::SegmentPlayback sequenceKeyAudition(const producer::project::Document&,PlaybackCatalog,
    std::uint32_t channel,std::uint32_t groups,std::uint8_t pitch,producer::music::Tick cursor,
    const producer::formats::directmusic::DlsQueries* audition=nullptr,std::vector<std::string>* notices=nullptr);
}
